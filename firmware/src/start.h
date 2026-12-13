// DRAMscope cartridge -- the start screen and the QR screen, rendered on the Pico.
//
// At power-on the Pico reads its log and renders two whole C64 screens. When DRAMscope
// asks for page 1 (CARTRIDGE-SPEC §1.5c), they are served at ST_SCR1 / ST_SCR2 inside the
// engine image region, with ST_INFO; the page's code (cart_start.asm) shows them, counts
// down and reads the keyboard. Plain C: firmware/test runs it on the PC.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "log_core.h"

#define START_SCREEN_BYTES (25 + 25 * 40)   // 25 row colours, then 25 x 40 screen codes
#define START_INFO_QR      0x01             // info[0]: a QR screen is there
#define START_INFO_HALT    0x02             // info[0]: scr1 is the +5V HALT screen (start_halt):
                                            // page 1 shows it and stops, whatever it was doing
#define START_WORTH_MS     600000u          // a session of 10 minutes or more is worth reading
#define START_QR_MAX       220              // characters of QR text (version <= 7)

typedef struct {
    uint8_t scr1[START_SCREEN_BYTES];       // the start screen
    uint8_t scr2[START_SCREEN_BYTES];       // the QR screen (when info[0] & START_INFO_QR)
    uint8_t info[2];                        // [0] flags  [1] seconds to count, minus one
    char qr_text[START_QR_MAX + 1];         // what the QR code says (for tests)
    uint16_t shown;                         // the session on the screen (0: none) -- what a
                                            // key press marks REVIEWED (LOG_MSG_ACK)
    uint8_t unreviewed;                     // 1: shown because it is unreviewed and worth reading
} start_t;

// From the n records (any order, any sessions, invalid ones skipped). Always renders a
// start screen: THIS C64, NOW (rows 2-4) above the saved session -- the newest UNREVIEWED one
// worth reading (faults, a system fault, a +5V out of range, or 10 minutes or more: a 30 s
// countdown), else the newest that finished a run (5 s), else none (5 s).
// Returns 1 if a session was shown.
extern char start_debug[40];            // PSU_DIAG: shown on the start screen's row 18
// psu_now_cv: the C64 +5 V now, centivolts (main.c psu_read_cv); < 0 = not measured
// rom: the 9 ROM-sum bytes THIS machine sent (LOG_MSG_ROM), or NULL before they arrive
// sys_now: THIS machine's LOG_MSG_SYS byte (1 SID, 2 CIA1 timers), or < 0 before it arrives
int start_build(const log_record_t *recs, size_t n, start_t *out, int psu_now_cv,
                const uint8_t *rom, int sys_now);
// The +5V HALT screen into out->scr1, and START_INFO_HALT. now / max: centivolts.
void start_halt(start_t *out, int now_cv, int max_cv);
// Row 24 of the test screen, THIS machine: 38 screen codes for columns 1-38, bit 7 = light red.
// TOD's two cells (35-36 here, columns 36-37) are ".." -- the C64 fills them (stat_show).
void start_status(uint8_t out[38], int now_cv, int min_cv, const uint8_t *rom, int sys_now);
#define SYS_CIA1 (2 | 16)   // the SYS byte's CIA1 bits: timers (sys_checks), registers (page 3)
#define SYS_CIA2 (4 | 32)   // CIA2's: timers, registers (page 3); its TOD clock is bit 3 (8)
#define PSU_HIGH_CV 540     // over 5.40 V: HALT (spec 5 V +-5 %, plus ~0.15 V of
#define PSU_LOW_CV  470     // under 4.70 V: warn        measurement uncertainty either side)
