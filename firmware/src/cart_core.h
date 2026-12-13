// cart_core -- what the cartridge DOES, apart from the pins: paging, the results log, the +5V.
//
// Moved out of main.c unchanged (2026-10-18) so that the same code runs in two places: on the
// Pico, where main.c serves the bus with PIO + DMA and supplies the cart_hal_* functions below,
// and in the board-level simulator (sim/c64hw/), which supplies them from its own clock, a RAM
// flash and a set +5V. Nothing here touches a pin.

#pragma once
#include <stdbool.h>
#include <stdint.h>

#define CART_FLASH_PAGE   256u          // = the SDK's FLASH_PAGE_SIZE (main.c checks)
#define CART_FLASH_SECTOR 4096u         // = FLASH_SECTOR_SIZE
#define CART_LOG_BYTES    (1u << 20)    // the last 1 MB of flash

// ---- supplied by the platform
uint32_t cart_hal_ms(void);                                     // ms since power-on
int cart_hal_psu_cv(void);                                      // the C64 +5V, centivolts
const uint8_t *cart_hal_log(void);                              // the log region, readable
void cart_hal_log_erase(uint32_t off);                          // one sector, off in the region
void cart_hal_log_program(uint32_t off, const uint8_t *page);   // one CART_FLASH_PAGE
void cart_hal_barrier(void);                                    // table writes land in order
bool cart_hal_reset_c64(void);                                  // pulse the C64's RESET#; false: cannot (Rev A)

// THE HANG WATCH (Carl, 2026-10-18). While testing (page 0 served), psu_watch reads $9E20+phase
// on every tick and every second of the RETENTION wait. No heartbeat for this long: a LOG_MSG_HANG
// record, and -- where the board can (Rev B, Q1) -- a reset, at most CART_HANG_RESETS a power-on,
// so testing carries on and the next start screen says where it stopped.
#define CART_HANG_MS     20000u
#define CART_HANG_RESETS 3

// ---- the core
// ⚠ TWO STEPS, IN THIS ORDER. cart_load copies the image into table, the 16 KB the bus is
// served from, and must come BEFORE serving starts: the C64 boots from it at once. cart_begin
// then opens the log (log_ok: the firmware ends below the log region), takes the first +5V
// reading and builds the start screen, while DRAMscope is already running its boot copy.
void cart_load(uint8_t *table);
void cart_begin(bool log_ok);
void cart_feed(uint32_t a14);           // one captured read of $9E00-$9FFF, A13..A0
void cart_poll(void);                   // the +5V and the status line; call every few ms
