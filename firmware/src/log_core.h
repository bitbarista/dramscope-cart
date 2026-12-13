// DRAMscope cartridge -- results log, the part with no hardware in it.
//
// DRAMscope (patched: firmware/patches/01-results-log.patch) reports by READING its own
// cartridge ROM: one read of $9E00+type starts a message, then one read of $9F00+byte per
// payload byte. The Pico's log_reads PIO pushes only reads in that window, as A13..A0:
// $9E00+t arrives as 0x1E00+t, $9F00+b as 0x1F00+b.
//
// log_feed() turns that stream into records; log_record() lays one out for flash. Both
// are plain C so firmware/test/log_core_test.c can run them on the PC.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define LOG_MSG_SESSION 1           // DRAMscope started (payload 0)
#define LOG_MSG_FAULT   2           // the first bad byte (payload 5)
#define LOG_MSG_RUN     3           // end of a run (payload 13)
#define LOG_MSG_NEW     4           // a new bad byte: where, bits, count, run (payload 7)
#define LOG_MSG_SYS     6           // the machine checks that failed: 1 SID, 2 CIA1 timers,
                                    // 8 TOD clocks (payload 1; sys_checks / tod_check)
#define LOG_MSG_ROM     7           // the ROM sums: BASIC, KERNAL, CHAR -- sum lo, hi, XOR (9)
#define LOG_MSG_PSU     5           // written BY THE PICO, never sent by the C64: the C64 +5 V
                                    // estimate, session min / max / now, centivolts u16 LE (6)
#define LOG_MSG_ACK     8           // a key was pressed on the start screen: header only from
                                    // the C64 ($9E08); the PICO logs it with the session it
                                    // showed, u16 LE (2) -- that session is now REVIEWED
#define LOG_MSG_HANG    9           // written BY THE PICO: testing stopped -- no heartbeat for
                                    // CART_HANG_MS. The phase LAST SEEN (some send no heartbeat), the
                                    // runs completed u16 LE,
                                    // and whether the Pico reset the C64 (1) (payload 4)
#define LOG_MSG_VID     10          // the video standard (page 3, cart_checks.asm): 1 PAL, 2 NTSC,
                                    // 3 NTSC with the old VIC (262 lines), 0 not known (payload 1)
#define LOG_MSG_BEAT0   0x20        // 0x20-0x2F: the heartbeat, "+ phase" (psu_watch, every page and
                                    // every second of the RETENTION wait) -- header only, NEVER logged
#define LOG_MSG_PAGE0   0x10        // 0x10-0x1F: "serve page n" (CARTRIDGE-SPEC §1.5c) --
                                    // whole on the header, NEVER written to the log
#define LOG_PAYLOAD_MAX 13

// One flash record: 32 bytes, so 8 to a 256-byte flash page and 128 to a 4 KB sector.
// ⚠ seq is first and 0xFFFFFFFF means EMPTY -- erased flash reads all ones.
// ⚠ check is the XOR of bytes 0..30: a record half-written when the power went is
// recognised, and skipped, rather than read as data.
typedef struct {
    uint32_t seq;                   // 0, 1, 2 ... across all sessions
    uint32_t ms;                    // since THIS power-on -- the Pico has no clock of the
                                    // day, only its crystal (Carl, 2026-10-14)
    uint16_t session;               // one per power-on
    uint8_t  type;                  // LOG_MSG_*
    uint8_t  len;
    uint8_t  payload[LOG_PAYLOAD_MAX];
    uint8_t  pad[5];                // 0xFF
    uint8_t  reserved;              // 0xFF
    uint8_t  check;
} log_record_t;
_Static_assert(sizeof(log_record_t) == 32, "log record must be 32 bytes");

typedef struct {
    uint8_t type, want, got;        // the message being assembled; type 0 = none
    uint8_t payload[LOG_PAYLOAD_MAX];
    uint32_t dropped;               // partial messages abandoned
} log_parser_t;

// Feed one captured address (A13..A0). Returns true when a whole message is ready in
// p->type / p->payload / p->want; the caller takes it before the next call.
bool log_feed(log_parser_t *p, uint32_t addr);

// The payload length of a message type, or -1 if the type is unknown.
int log_msg_len(uint8_t type);

// Fill a record (all fields, pad and check included).
void log_record(log_record_t *r, uint32_t seq, uint32_t ms, uint16_t session,
                uint8_t type, const uint8_t *payload, uint8_t len);

// Is this record whole? (Not empty, check byte right.)
bool log_record_ok(const log_record_t *r);

// How many slots to skip from slot i: a whole sector (128 slots) when i starts one and
// its first slot is erased, else 1. ⚠ Valid because writing fills a sector from its
// first slot (log_append: a sector is erased only when entered at slot 0), so an erased
// first slot means an erased sector. Reading 1 MB of flash several times would race the
// C64 to the LAST SESSION screen at power-on.
#define LOG_SLOTS_PER_SECTOR 128
static inline unsigned log_step(const log_record_t *recs, unsigned i) {
    return (i % LOG_SLOTS_PER_SECTOR == 0 && recs[i].seq == 0xFFFFFFFFu) ? LOG_SLOTS_PER_SECTOR : 1;
}
