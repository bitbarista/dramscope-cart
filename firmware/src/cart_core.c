// cart_core -- see cart_core.h.
// Moved from main.c (2026-10-18) unchanged but for the cart_hal_* calls.

#include <assert.h>
#include <string.h>
#include "cart_core.h"
#include "log_core.h"
#include "start.h"
#include "cart_layout.h"           // generated: page 1's code and where things live
#include "rom_image.h"            // generated from the DRAMscope build: rom_image[16384]

static_assert(sizeof(rom_image) == 16384, "rom_image must be ROML+ROMH = 16384 bytes");

// ---------------------------------------------------------------------------- the log
#define LOG_SLOTS  (CART_LOG_BYTES / sizeof(log_record_t))
#define SLOTS_PER_PAGE   (CART_FLASH_PAGE / sizeof(log_record_t))      // 8
#define SLOTS_PER_SECTOR (CART_FLASH_SECTOR / sizeof(log_record_t))    // 128

static uint8_t *rom_table;                              // the platform's, from cart_init
static log_parser_t log_parser;
static bool log_on;                                     // false: no room, or no flash
static uint32_t log_slot, log_seq;
static uint16_t log_session;

static const log_record_t *slot_at(uint32_t slot) {
    return (const log_record_t *) (cart_hal_log() + slot * sizeof(log_record_t));
}

static bool blank(const void *p, uint32_t n) {
    const uint32_t *w = p;
    for (uint32_t i = 0; i < n / 4; i++) if (w[i] != 0xFFFFFFFFu) return false;
    return true;
}

// Where to append, and which session this is: after the highest sequence number.
static void log_open(void) {
    bool any = false;
    uint32_t best = 0;
    for (uint32_t s = 0; s < LOG_SLOTS; s += log_step(slot_at(0), s)) {
        const log_record_t *r = slot_at(s);
        if (log_record_ok(r) && (!any || r->seq > slot_at(best)->seq)) { best = s; any = true; }
    }
    if (any) {
        log_slot = (best + 1) % LOG_SLOTS;
        log_seq = slot_at(best)->seq + 1;
        log_session = slot_at(best)->session + 1;
    } else {
        log_slot = 0;
        log_seq = 0;
        log_session = 1;
    }
    log_on = true;
}

// Append one record. On the Pico, interrupts are off for the flash operation (up to a sector
// erase, tens of ms); captures keep landing in the DMA ring meanwhile (main.c).
static void log_append(uint8_t type, const uint8_t *payload, uint8_t len) {
    log_record_t r;
    log_record(&r, log_seq, cart_hal_ms(), log_session, type, payload, len);
    for (uint32_t tries = 0; tries <= SLOTS_PER_SECTOR; tries++) {
        log_slot %= LOG_SLOTS;
        // entering a sector that still holds an old session (the log has wrapped): erase it
        if (log_slot % SLOTS_PER_SECTOR == 0 && !blank(slot_at(log_slot), CART_FLASH_SECTOR)) {
            cart_hal_log_erase(log_slot * sizeof r);
        }
        // a slot half-written when the power went cannot be written over: skip it
        if (!blank(slot_at(log_slot), sizeof r)) { log_slot++; continue; }
        // NOR flash only clears bits: a page of 0xFF with this record in it leaves the
        // page's other records as they were
        static uint8_t page[CART_FLASH_PAGE];
        memset(page, 0xFF, sizeof page);
        memcpy(page + (log_slot % SLOTS_PER_PAGE) * sizeof r, &r, sizeof r);
        cart_hal_log_program((log_slot / SLOTS_PER_PAGE) * CART_FLASH_PAGE, page);
        log_slot++;
        log_seq++;
        return;
    }
}

// ---------------------------------------------------------------------------- paging
// CARTRIDGE-SPEC §1.5c. Between the boot copy and P1 the engine image's 4 KB in ROML is
// not needed, so page 1 (the start screen) is served there; page 0 puts the engine image
// back. ⚠ The TAG is written LAST: DRAMscope waits for it before touching the region.
static start_t start;
static unsigned page_now = 0;           // the page being served
static bool psu_high(void);
static int psu_now_cv(void);
static int psu_max_cv(void);
// Page 2 is the HALT (ov_halt, the +5V high mid-test): page 1's code with the halt screen.
// Page 1 is the halt too when the +5V is already high -- no start screen, no countdown.
static void page_serve(unsigned page) {
    uint8_t *region = rom_table + ENG_SRC_OFF;
    if (page == 3 || page == 4) {       // the machine checks, the keyboard test: served whole
        memset(region, 0xFF, 4096);
        if (page == 3) memcpy(region, page3_code, PAGE3_LEN);
        else memcpy(region, page4_code, PAGE4_LEN);
    } else if (page == 1 || page == 2) {
        if (page == 2 || psu_high()) start_halt(&start, psu_now_cv(), psu_max_cv());
        memset(region, 0xFF, 4096);
        memcpy(region, page1_code, PAGE1_CODE_LEN);
        memcpy(rom_table + ST_SCR1_OFF, start.scr1, sizeof start.scr1);
        memcpy(rom_table + ST_SCR2_OFF, start.scr2, sizeof start.scr2);
        memcpy(rom_table + ST_INFO_OFF, start.info, sizeof start.info);
    } else {
        memcpy(region, rom_image + ENG_SRC_OFF, 4096);    // the engine image, as built
        page = 0;
    }
    page_now = page;
    cart_hal_barrier();
    rom_table[PG_TAG_OFF] = (uint8_t) page;
}
// The +5V went high WHILE page 1 is up (the start screen, running from this region): the halt
// screen over ST_SCR1, then the bit page 1 looks at every frame. ⚠ NOT page_serve: its memset
// would pull the code out from under the 6502. The bit is written LAST.
static void page_halt_live(void) {
    if (page_now != 1 || rom_table[ST_INFO_OFF] & START_INFO_HALT) return;
    start_halt(&start, psu_now_cv(), psu_max_cv());
    memcpy(rom_table + ST_SCR1_OFF, start.scr1, sizeof start.scr1);
    cart_hal_barrier();
    rom_table[ST_INFO_OFF] = start.info[0];
}

// ---- THE C64 +5 V: the reading is the platform's (main.c: the Pico 2's ADC3, VSYS/3, plus D1's
// drop; good to roughly +-0.15 V).
static int psu_boot = -1;
static int psu_min = 0, psu_max = 0, psu_now = 0, psu_lmin = 0, psu_lmax = 0, psu_logs = 0;
static uint32_t psu_next_ms = 0;
static int sys_now = -1;                // THIS machine's LOG_MSG_SYS byte; -1 until it comes
static int vid_now = 0;                 // its LOG_MSG_VID byte: 0 not known (yet)
// what start.c takes: the SYS byte, the video standard in bits 8-9; -1 while SYS has not come
static int sys_vid(void) { return sys_now < 0 ? -1 : sys_now | vid_now << 8; }
static uint8_t rom_now[9];
static bool rom_have = false;
static int psu_now_cv(void) { return psu_now ? psu_now : psu_boot; }
static int psu_max_cv(void) { return psu_max > psu_boot ? psu_max : psu_boot; }
static bool psu_high(void) { return rom_table[SYS_TAG_OFF] & 1; }
// every 250 ms from the main loop: the session range, the sticky flag the 6502 reads (sys_tag:
// 1 high, 2 low -- the SYS cell), and a PSU log record at 10 s and whenever the range moves
// by 0.05 V or more (at most 24 a session: the log is flash).
static void psu_poll(void);
static void hang_poll(void);
void cart_poll(void) {
    psu_poll();
    hang_poll();
}
static void psu_poll(void) {
    uint32_t ms = cart_hal_ms();
    if (ms < psu_next_ms) return;
    psu_next_ms = ms + 250;
    psu_now = cart_hal_psu_cv();
    // row 24 of the test screen (stat_show): THIS machine's +5V, ROMs, SID, CIA1 -- every poll
    uint8_t line[38];
    start_status(line, psu_now, psu_min, rom_have ? rom_now : NULL, sys_vid());
    memcpy(rom_table + STAT_BUF_OFF + 1, line, sizeof line);
    if (ms < 2000) return;                                     // let the supply settle
    if (!psu_max || psu_now < psu_min) psu_min = psu_now;
    if (psu_now > psu_max) psu_max = psu_now;
    if (psu_max > PSU_HIGH_CV) {                               // ⚠ the HALT: ov_halt / page 1
        rom_table[SYS_TAG_OFF] |= 1;
        page_halt_live();
    }
    if (psu_min < PSU_LOW_CV) rom_table[SYS_TAG_OFF] |= 2;
    if (!log_on || ms < 10000 || psu_logs >= 24) return;
    if (psu_logs && psu_min > psu_lmin - 5 && psu_max < psu_lmax + 5) return;
    uint8_t p[6] = {(uint8_t) psu_min, (uint8_t) (psu_min >> 8), (uint8_t) psu_max,
                    (uint8_t) (psu_max >> 8), (uint8_t) psu_now, (uint8_t) (psu_now >> 8)};
    log_append(LOG_MSG_PSU, p, 6);
    psu_lmin = psu_min; psu_lmax = psu_max; psu_logs++;
}

// ---- THE HANG WATCH (cart_core.h)
static bool hang_armed;                 // a heartbeat seen since page 0 was served
static uint32_t hang_beat_ms;
static uint8_t hang_phase;
static unsigned hang_runs;              // runs completed, from the last RUN message
static unsigned hang_resets;            // this power-on
static void hang_poll(void) {
    if (!hang_armed || page_now != 0 || cart_hal_ms() - hang_beat_ms < CART_HANG_MS) return;
    hang_armed = false;                 // once per hang: the next heartbeat re-arms it
    bool reset = hang_resets < CART_HANG_RESETS && cart_hal_reset_c64();
    if (reset) hang_resets++;
    uint8_t p[4] = {hang_phase, (uint8_t) hang_runs, (uint8_t) (hang_runs >> 8), reset};
    if (log_on) log_append(LOG_MSG_HANG, p, 4);
}

// One captured read of $9E00-$9FFF, through the parser.
void cart_feed(uint32_t a14) {
    {
        if (log_feed(&log_parser, a14)) {
            if (log_parser.type >= LOG_MSG_BEAT0 && log_parser.type < LOG_MSG_BEAT0 + 16) {
                hang_armed = page_now == 0;
                hang_beat_ms = cart_hal_ms();
                hang_phase = (uint8_t) (log_parser.type - LOG_MSG_BEAT0);
            } else if (log_parser.type >= LOG_MSG_PAGE0) {
                page_serve(log_parser.type - LOG_MSG_PAGE0);
                // page 0: testing starts -- armed now, so a hang before the first heartbeat counts too
                // (DATA LINES and ADDR LINES send none); any other page: none to expect
                hang_armed = page_now == 0;
                hang_beat_ms = cart_hal_ms();
                hang_phase = 0;
            }
            else if (log_parser.type == LOG_MSG_ACK) {
                // a key on the start screen: the session it showed is REVIEWED -- logged once
                static uint16_t acked = 0;
                if (log_on && start.shown && start.shown != acked) {
                    uint8_t p[2] = {(uint8_t) start.shown, (uint8_t) (start.shown >> 8)};
                    log_append(LOG_MSG_ACK, p, 2);
                    acked = start.shown;
                }
            } else {
                // THE SYS BYTE and THE ROM SUMS arrive before the start-screen request
                // (cart_start): redraw the start screen with each, so page 1 shows THIS machine.
                if (log_parser.type == LOG_MSG_SYS) sys_now = log_parser.payload[0];
                if (log_parser.type == LOG_MSG_VID) vid_now = log_parser.payload[0] & 3;
                if (log_parser.type == LOG_MSG_RUN) hang_runs = log_parser.payload[0] | log_parser.payload[1] << 8;
                if (log_parser.type == LOG_MSG_SESSION) { hang_runs = 0; hang_armed = false; }
                if (log_parser.type == LOG_MSG_ROM) { memcpy(rom_now, log_parser.payload, 9); rom_have = true; }
                // ⚠ BEFORE the append: this session's own records must not change the choice
                if (log_parser.type == LOG_MSG_SYS || log_parser.type == LOG_MSG_ROM || log_parser.type == LOG_MSG_VID)
                    start_build(log_on ? slot_at(0) : NULL, log_on ? LOG_SLOTS : 0, &start, psu_now_cv(),
                                rom_have ? rom_now : NULL, sys_vid());
                if (log_on) log_append(log_parser.type, log_parser.payload, log_parser.want);
            }
        }
    }
}

void cart_load(uint8_t *table) {
    rom_table = table;
    memcpy(rom_table, rom_image, sizeof rom_image);
}

void cart_begin(bool log_ok) {
    if (log_ok) log_open();
    psu_boot = cart_hal_psu_cv();
    if (psu_boot > PSU_HIGH_CV) rom_table[SYS_TAG_OFF] |= 1;   // high from the first reading: halt
    start_build(log_on ? slot_at(0) : NULL, log_on ? LOG_SLOTS : 0, &start, psu_boot, NULL, -1);
}
