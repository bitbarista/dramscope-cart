// DRAMscope cartridge firmware -- Raspberry Pi Pico 2 (RP2350).
//
// Serves the DRAMscope cartridge image (ROML 8 KB + ROMH 8 KB) to the C64 expansion
// port. After setup the CPU sleeps; PIO + DMA do the work (cart.pio explains the
// technique and its origin). Pins and the reasons for them: CARTRIDGE-SPEC.md §1.2.
//
// ⚠ IT RELEASES THE DATA BUS WHILE USB IS PLUGGED IN. U1 runs from the C64's +5 V, so in
// a switched-off C64 it is dead and RD# reads LOW -- and a USB-powered Pico serving
// "a read" would drive D0-D7 into the dead machine (hardware/sim/board/static_power.py,
// scenario DEAD+USB). GPIO24 is the Pico 2's VBUS sense; while it is high, D0-D7 stay
// inputs. Updates are done with the cartridge out of the C64 anyway (CARTRIDGE-SPEC
// §1.2.2), so nothing is lost; in a powered C64 with USB in, the cartridge is inert.
//
// ⚠ AND THEN IT REBOOTS INTO THE USB DRIVE (BOOTSEL), so an update needs no button: the
// Pico's BOOTSEL switch is inside the closed case. Plug USB in, the RP2350 drive appears,
// drop the .uf2 on it. VBUS must stay high for BOOTSEL_CONFIRM_MS first -- a reboot cannot
// be taken back, so a glitch on GPIO24 in a running C64 must not cost the test. The bus is
// released at once, as before, and stays released: the boot ROM resets every pad (isolated,
// output off) before BOOTSEL (RP2350 datasheet "Prepare for Image Boot", audit/
// RP2350_datasheet.txt:26726; GPIO0.ISO resets to 1, :58292). After a UF2 is copied the new
// image boots, sees VBUS and returns to the drive: that is expected -- unplug when done.
// A blank Pico needs none of this: with no valid image the boot ROM enters BOOTSEL itself.
//
// ⚠ AND IT KEEPS A RESULTS LOG (Carl, 2026-10-14). The patched DRAMscope reports by
// reading its own ROM's window $9E00-$9FFF (firmware/patches/01-results-log.patch); the
// log_reads PIO keeps those reads only, a DMA channel rings them into SRAM, and the CPU
// parses them (log_core.c) and appends 32-byte records to the last 1 MB of flash. Read it
// back with the cartridge OUT: USB in -> BOOTSEL -> picotool save -> tools/read_log.py.
// ⚠ Flash writes stall code running from flash, NOT serving: the table is in SRAM and
// PIO + DMA serve it with no CPU. Bench: CARTRIDGE-SPEC G9 (serving margin with the log
// running) -- not simulated, no gate executes this code.
//
// What this firmware does NOT do: the Ultimax -> 8K mode switch. That is U1 (74HCT00)
// on the board, cleared by RESET# and set by IO1#, so it works whatever the firmware
// is doing (CARTRIDGE-SPEC §1.2.0). The firmware only answers reads.

#include <string.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/bootrom.h"     // rom_reset_usb_boot_extra
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/structs/bus_ctrl.h"
#include "hardware/sync.h"      // __wfi, save_and_disable_interrupts
#include "hardware/flash.h"
#include "hardware/adc.h"
#include "cart_core.h"           // paging, the log, the +5V: everything but the pins
#include "start.h"                // start_debug (PSU_DIAG)
#include "cart.pio.h"

#define PIN_D0      0             // D0-D7  = GP0-GP7
#define PIN_A0      8             // A0-A13 = GP8-GP21
#define N_ADDR      14
#define PIN_RD_N    22            // from U1: low on a read of ROML or ROMH
#define PIN_VBUS    24            // Pico 2 VBUS sense: high while USB is plugged in
#define PIN_LED     25            // Pico 2 on-board LED (GPIO25), lit while serving;
                                  // in BOOTSEL the boot ROM flashes it on USB activity
#define BOOTSEL_CONFIRM_MS 100    // VBUS high this long before the reboot into the drive

// Rev B (CART_REV=B, CMake; default): every pin behind a 74LVC245A on the Pico's 3.3 V. U4 (data)
// is enabled by RD# itself, so the BUS timing is hardware; the firmware only sets U4's DIRECTION
// (GP26: high = towards the C64; R1 holds it low = towards the Pico at power-up). D0-D7 are then
// plain outputs into U4 -- but ONLY while DIR is high: with DIR low U4 drives the Pico's pins.
// GP27 = PHI2 (via U3), GP28 = Q1's base (high resets the C64). Rev A: oe_control as before.
#ifndef CART_REV_B
#define CART_REV_B 1
#endif
#define PIN_DDIR    26            // Rev B: U4 DIR
#define PIN_PHI2    27            // Rev B: PHI2 through U3's spare channel
#define PIN_C64_RST 28            // Rev B: Q1 (MMBT3904) on RESET#: high pulls RESET# low

// The lookup table: 16 KB, aligned to 16 KB, so (base | A[13:0]) is a byte's address
// with no arithmetic -- the address sampler concatenates instead of adding.
static uint8_t rom_table[1u << N_ADDR] __attribute__((aligned(1u << N_ADDR)));

static_assert(CART_FLASH_PAGE == FLASH_PAGE_SIZE && CART_FLASH_SECTOR == FLASH_SECTOR_SIZE, "flash geometry");

// Every pin the bus touches: input enabled, NO pulls. The C64 drives these at 5 V
// (GPIO0-25 are FT -- 5 V tolerant while IOVDD is powered, RP2350 datasheet table
// 1433); an internal pull-up would source current into the C64, a pull-down would
// fight a weak driver.
static void bus_pin(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_disable_pulls(pin);
    gpio_set_input_enabled(pin, true);
}

static PIO pio = pio0;
static const uint sm_addr = 0, sm_data = 1, sm_oe = 2, sm_log = 3;
static uint oe_offset;
static pio_sm_config oe_config;

// Serving on or off is ONE thing: whether oe_control may turn D0-D7 into outputs.
// The address sampler, DMA and data_out run regardless -- they drive no pin.
// Rev B: whether U4 faces the C64. ORDER MATTERS -- U4 and the Pico must never both drive
// GP0-GP7: on = DIR high, then outputs; off = inputs, then DIR low.
static void serve(bool on) {
#if CART_REV_B
    if (on) {
        gpio_put(PIN_DDIR, 1);
        pio_sm_set_consecutive_pindirs(pio, sm_data, PIN_D0, 8, true);
    } else {
        pio_sm_set_consecutive_pindirs(pio, sm_data, PIN_D0, 8, false);
        gpio_put(PIN_DDIR, 0);
    }
    gpio_put(PIN_LED, on);
    return;
#endif
    pio_sm_set_enabled(pio, sm_oe, false);
    pio_sm_set_consecutive_pindirs(pio, sm_oe, PIN_D0, 8, false);    // released, whatever it was doing
    if (on) {
        pio_sm_init(pio, sm_oe, oe_offset, &oe_config);               // from the top: wait for RD# low
        pio_sm_set_enabled(pio, sm_oe, true);
    }
    gpio_put(PIN_LED, on);
}

// Rev B: reset the C64 from firmware (a future feature's hook; nothing calls it yet). RESET# is
// open-collector with a 1k pull-up on the C64 (a 7406): Q1 pulls it low like SW1 does.
void cart_reset_c64(uint32_t ms) {
#if CART_REV_B
    gpio_put(PIN_C64_RST, 1);
    sleep_ms(ms);
    gpio_put(PIN_C64_RST, 0);
#else
    (void) ms;                       // Rev A has no route to RESET# from the Pico
#endif
}

// The hang watch's reset (cart_core.c): Rev B pulls RESET# through Q1 like SW1 does; Rev A cannot.
// 200 ms: well past the 6510's two-cycle minimum and the CIAs' reset, short beside the 556's 0.5 s.
bool cart_hal_reset_c64(void) {
#if CART_REV_B
    cart_reset_c64(200);
    return true;
#else
    return false;
#endif
}

static alarm_id_t bootsel_alarm;      // 0 = none pending

// VBUS has been high for BOOTSEL_CONFIRM_MS: into the USB drive. Never returns. If it
// fell meanwhile (on_vbus() cancels, but the alarm may already be firing), do nothing.
static int64_t to_bootsel(alarm_id_t id, void *user) {
    (void) id; (void) user;
    bootsel_alarm = 0;
    if (gpio_get(PIN_VBUS)) rom_reset_usb_boot_extra(PIN_LED, 0, false);
    return 0;
}

// Level, not edge, decides: the events only say "look again".
static void on_vbus(uint gpio, uint32_t events) {
    (void) gpio; (void) events;
    static int serving = -1;
    int want = !gpio_get(PIN_VBUS);
    if (want != serving) serve(serving = want);      // the bus: released AT ONCE on USB
    if (!want && !bootsel_alarm) {
        alarm_id_t a = add_alarm_in_ms(BOOTSEL_CONFIRM_MS, to_bootsel, NULL, true);
        if (a > 0) bootsel_alarm = a;                // -1: no slot -- stay inert, as before
    } else if (want && bootsel_alarm) {
        cancel_alarm(bootsel_alarm);
        bootsel_alarm = 0;
    }
}

// ---------------------------------------------------------------------------- the log
// The log_reads PIO keeps the reads of $9E00-$9FFF; a DMA channel rings them into SRAM, and
// cart_feed (cart_core.c) parses them. The log itself is the last 1 MB of flash.
#define LOG_RING   256                                  // captured reads, DMA-written
#define LOG_OFFSET (PICO_FLASH_SIZE_BYTES - CART_LOG_BYTES)

static uint32_t log_ring[LOG_RING] __attribute__((aligned(LOG_RING * 4)));
static int ch_log = -1;
static uint32_t log_tail;

uint32_t cart_hal_ms(void) { return to_ms_since_boot(get_absolute_time()); }
const uint8_t *cart_hal_log(void) { return (const uint8_t *) (XIP_BASE + LOG_OFFSET); }
void cart_hal_barrier(void) { __dmb(); }
// ⚠ Interrupts off for the flash operation (up to a sector erase, tens of ms): flash writes stall
// code running from flash, NOT serving -- the table is in SRAM and PIO + DMA serve it.
void cart_hal_log_erase(uint32_t off) {
    uint32_t irqs = save_and_disable_interrupts();
    flash_range_erase(LOG_OFFSET + off, FLASH_SECTOR_SIZE);
    restore_interrupts(irqs);
}
void cart_hal_log_program(uint32_t off, const uint8_t *page) {
    uint32_t irqs = save_and_disable_interrupts();
    flash_range_program(LOG_OFFSET + off, page, FLASH_PAGE_SIZE);
    restore_interrupts(irqs);
}

// Whatever the DMA has captured since last time, through the parser.
static void log_poll(void) {
    uint32_t head = ((uintptr_t) dma_hw->ch[ch_log].write_addr - (uintptr_t) log_ring) / 4
                    % LOG_RING;
    while (log_tail != head) {
        cart_feed(log_ring[log_tail]);
        log_tail = (log_tail + 1) % LOG_RING;
    }
}

// ---- THE C64 +5 V (Carl, 2026-10-18). Pico 2 datasheet 5.3: GPIO29 is ADC3, VSYS/3; the ADC's
// reference is the SMPS 3.3 V ("accuracy ... isn't great") with a ~30 mV offset; driving GPIO23
// (the SMPS PS pin) high forces PWM mode and "can greatly reduce" the ripple on the ADC supply.
// VSYS is the C64 +5 V less D1's drop, which is ADDED BACK as a constant: [A] ~0.25 V for a
// 1N5819 (Rev A) or SS14 (Rev B) at the Pico's few tens of mA -- calibrate against a meter.
// Good to roughly +-0.15 V: shown with one decimal and "ABOUT". Plenty for a supply drifting high.
#ifndef PSU_DIAG
#define PSU_DIAG 0
#endif
#define PIN_SMPS_PS  23
#define D1_DROP_CV   25
// ⚠ SPACED, NOT BACK TO BACK, AND NOT STRAIGHT AFTER adc_init (measured 2026-10-18, Rev A,
// cassette port 4.92 V on a meter): 64 reads back to back just after starting the ADC and
// switching the SMPS to PWM averaged 1724 counts = 4.42 V; 64 reads 200 us apart, moments later,
// 1947 = 4.96 V; the 250 ms polls read 4.9 V. So: one read thrown away, 20 us between reads,
// and main() waits 10 ms after adc_init before the first measurement.
static int psu_read_cv(void) {
    uint32_t sum = 0;
    (void) adc_read();
    for (int i = 0; i < 64; i++) { sleep_us(20); sum += adc_read(); }
    return (int) (sum * 990u / (64u * 4096u)) + D1_DROP_CV;    // 3.3 V x 3 = 9.90 V full scale
}
int cart_hal_psu_cv(void) { return psu_read_cv(); }

static void log_start(void) {
    uint off = pio_add_program(pio, &log_reads_program);
    pio_sm_config c = log_reads_program_get_default_config(off);
    sm_config_set_in_pins(&c, PIN_A0);
    sm_config_set_out_shift(&c, true, false, 32);         // right: A0 out first; no autopull
    sm_config_set_in_shift(&c, false, true, N_ADDR);      // left, autopush at 14: A13..A0
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    pio_sm_init(pio, sm_log, off, &c);
    pio_sm_exec(pio, sm_log, pio_encode_set(pio_y, 15));  // A13..A9 of $9E00-$9FFF

    ch_log = dma_claim_unused_channel(true);
    dma_channel_config lc = dma_channel_get_default_config(ch_log);
    channel_config_set_transfer_data_size(&lc, DMA_SIZE_32);
    channel_config_set_read_increment(&lc, false);
    channel_config_set_write_increment(&lc, true);
    channel_config_set_ring(&lc, true, 10);                // write wraps at 1 KB: log_ring
    channel_config_set_dreq(&lc, pio_get_dreq(pio, sm_log, false));
    // ⚠ NOT high priority: the two serving channels are, and must always win.
    dma_channel_configure(ch_log, &lc, log_ring, &pio->rxf[sm_log], (0xFu << 28) | 1u, true);
    pio_sm_set_enabled(pio, sm_log, true);
}

int main(void) {
    // 1. Table into SRAM first -- serving must start fast after power-up (G11).
    cart_load(rom_table);                                 // ⚠ before anything can serve it
    for (uint p = PIN_D0; p < PIN_D0 + 8; p++) bus_pin(p);
    for (uint p = PIN_A0; p < PIN_A0 + N_ADDR; p++) bus_pin(p);
    bus_pin(PIN_RD_N);
    gpio_init(PIN_VBUS);                                  // the board's own pull-down holds it
    gpio_set_dir(PIN_VBUS, GPIO_IN);                      // at 0 V without USB (Pico 2 datasheet §4)
    gpio_init(PIN_LED);
    gpio_set_dir(PIN_LED, GPIO_OUT);
#if CART_REV_B
    gpio_init(PIN_DDIR);                                  // towards the Pico until serve(true)
    gpio_put(PIN_DDIR, 0);
    gpio_set_dir(PIN_DDIR, GPIO_OUT);
    bus_pin(PIN_PHI2);
    gpio_init(PIN_C64_RST);                               // Q1 off
    gpio_put(PIN_C64_RST, 0);
    gpio_set_dir(PIN_C64_RST, GPIO_OUT);
#endif

    // 2. data_out: owns GP0-GP7's VALUES.
    uint off = pio_add_program(pio, &data_out_program);
    pio_sm_config c = data_out_program_get_default_config(off);
    sm_config_set_out_pins(&c, PIN_D0, 8);
    sm_config_set_out_shift(&c, true, true, 8);          // shift right, autopull at 8
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);        // 8-deep TX: DMA never waits
    for (uint p = PIN_D0; p < PIN_D0 + 8; p++) pio_gpio_init(pio, p);
    pio_sm_set_consecutive_pindirs(pio, sm_data, PIN_D0, 8, false);   // released at start
    pio_sm_init(pio, sm_data, off, &c);

    // 3. oe_control: owns GP0-GP7's DIRECTIONS, follows RD#.
    oe_offset = pio_add_program(pio, &oe_control_program);
    oe_config = oe_control_program_get_default_config(oe_offset);
    sm_config_set_in_pins(&oe_config, PIN_RD_N);
    sm_config_set_out_pins(&oe_config, PIN_D0, 8);        // the group `mov pindirs` acts on
    pio_sm_init(pio, sm_oe, oe_offset, &oe_config);

    // 4. addr_sampler: A0-A13 -> SRAM address words.
    off = pio_add_program(pio, &addr_sampler_program);
    c = addr_sampler_program_get_default_config(off);
    sm_config_set_in_pins(&c, PIN_A0);
    sm_config_set_in_shift(&c, false, true, 32);          // shift left, autopush at 32
    // ⚠ Y IS LOADED THROUGH THE TX FIFO, SO THE RX JOIN COMES AFTER. Joined to RX, "the TX
    // FIFO is unavailable, and the TXFULL and TXEMPTY bits ... will both be set" (RP2350
    // datasheet 11.5.3, audit/RP2350_datasheet.txt:67243): put_blocking then waits for ever.
    // It did, on the first real Pico (Rev A, 2026-10-16): hung here, no LED, no ROM, and no
    // return to BOOTSEL with USB in. Init unjoined, load Y, then join -- set_config leaves Y.
    pio_sm_init(pio, sm_addr, off, &c);
    pio_sm_exec(pio, sm_addr, pio_encode_set(pio_y, 0));  // Y loaded below, via OSR
    pio_sm_put_blocking(pio, sm_addr, ((uint32_t) rom_table) >> N_ADDR);
    pio_sm_exec(pio, sm_addr, pio_encode_pull(false, true));
    pio_sm_exec(pio, sm_addr, pio_encode_mov(pio_y, pio_osr));
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);        // 8-deep RX: the DMA's slack
    pio_sm_set_config(pio, sm_addr, &c);
    pio_sm_clear_fifos(pio, sm_addr);

    // 5. DMA. lookup: one byte, read address set by forward's write (which triggers it),
    //    into data_out's TX FIFO. forward: endless, RX FIFO -> lookup's READ_ADDR_TRIG.
    int ch_lookup = dma_claim_unused_channel(true);
    int ch_forward = dma_claim_unused_channel(true);

    dma_channel_config lc = dma_channel_get_default_config(ch_lookup);
    channel_config_set_transfer_data_size(&lc, DMA_SIZE_8);
    channel_config_set_read_increment(&lc, false);
    channel_config_set_write_increment(&lc, false);
    channel_config_set_dreq(&lc, pio_get_dreq(pio, sm_data, true));
    channel_config_set_high_priority(&lc, true);
    dma_channel_configure(ch_lookup, &lc, &pio->txf[sm_data], rom_table, 1, false);

    dma_channel_config fc = dma_channel_get_default_config(ch_forward);
    channel_config_set_transfer_data_size(&fc, DMA_SIZE_32);
    channel_config_set_read_increment(&fc, false);
    channel_config_set_write_increment(&fc, false);
    channel_config_set_dreq(&fc, pio_get_dreq(pio, sm_addr, false));
    channel_config_set_high_priority(&fc, true);
    // TRANS_COUNT mode 0xF = ENDLESS (RP2350 datasheet §12.6.2.2): runs for ever, no CPU.
    dma_channel_configure(ch_forward, &fc, &dma_hw->ch[ch_lookup].al3_read_addr_trig,
                          &pio->rxf[sm_addr], (0xFu << 28) | 1u, false);

    // DMA ahead of the cores on the bus fabric: nothing may delay a lookup.
    bus_ctrl_hw->priority = BUSCTRL_BUS_PRIORITY_DMA_W_BITS | BUSCTRL_BUS_PRIORITY_DMA_R_BITS;

    // 6. Go: DMA armed first, then the lookup SMs; oe_control from on_vbus().
    dma_channel_start(ch_forward);
    pio_enable_sm_mask_in_sync(pio, (1u << sm_addr) | (1u << sm_data));

    // 7. The only thing left for the CPU: follow VBUS. An edge on GPIO24 runs on_vbus().
    //    ⚠ A REGISTERED HANDLER, not a bare irq_set_enabled(): an IRQ with no handler
    //    lands in the SDK's unhandled-IRQ trap and stops the core.
    //    Registered and first evaluated with interrupts off: an edge in between stays
    //    pending, fires on restore, and on_vbus() reads the level again -- idempotent.
    uint32_t irqs = save_and_disable_interrupts();
    gpio_set_irq_enabled_with_callback(PIN_VBUS, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL,
                                       true, on_vbus);
    on_vbus(PIN_VBUS, 0);        // the starting level: serve only if USB is absent,
                                 // and with USB present head for the drive
    restore_interrupts(irqs);

    // 8. The results log: capturing at once (DMA), the flash scan after serving is up.
    log_start();
    // 9. The start screen and the QR screen, rendered NOW from the log, served when
    //    DRAMscope asks for page 1 (it waits up to a second; this takes a few ms).
    gpio_init(PIN_SMPS_PS);                               // PWM mode: less ripple on the ADC
    gpio_put(PIN_SMPS_PS, 1);
    gpio_set_dir(PIN_SMPS_PS, GPIO_OUT);
    adc_init();
    adc_gpio_init(29);
    adc_select_input(3);
    sleep_ms(10);                                         // settle (see psu_read_cv)
#if PSU_DIAG
    {   // DIAGNOSTIC (2026-10-18: read 4.4 V, cassette port 4.92 V): raw ADC, back to back vs slow
        uint32_t fast = 0, slow = 0;
        for (int i = 0; i < 64; i++) fast += adc_read();
        (void) adc_read();
        for (int i = 0; i < 64; i++) { sleep_us(200); slow += adc_read(); }
        snprintf(start_debug, sizeof start_debug, "ADC FAST %u SLOW %u",
                 (unsigned) (fast / 64), (unsigned) (slow / 64));
    }
#endif
    {   // ⚠ The firmware must end below the log, or the log would erase the firmware.
        extern char __flash_binary_end;
        cart_begin((uintptr_t) &__flash_binary_end <= XIP_BASE + LOG_OFFSET);
    }
    for (;;) {
        log_poll();
        cart_poll();
        sleep_ms(2);              // a whole message is ~14 reads over ~1 ms; the ring
                                  // holds 256, so 2 ms between looks loses nothing
    }
}
