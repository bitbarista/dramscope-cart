// DRAMscope cartridge -- results log, the part with no hardware in it.
// See log_core.h.
#include "log_core.h"
#include <string.h>

#define WIN_HDR 0x1E00u             // $9E00 as A13..A0
#define WIN_DAT 0x1F00u             // $9F00

int log_msg_len(uint8_t type) {
    switch (type) {
    case LOG_MSG_SESSION: return 0;
    case LOG_MSG_FAULT:   return 5;
    case LOG_MSG_RUN:     return 13;
    case LOG_MSG_NEW:     return 7;
    case LOG_MSG_SYS:     return 1;
    case LOG_MSG_ROM:     return 9;
    case LOG_MSG_ACK:     return 0;
    case LOG_MSG_VID:     return 1;
    default:              return (type >= LOG_MSG_PAGE0 && type < LOG_MSG_PAGE0 + 16)
                              || (type >= LOG_MSG_BEAT0 && type < LOG_MSG_BEAT0 + 16) ? 0 : -1;
    }
}

bool log_feed(log_parser_t *p, uint32_t addr) {
    addr &= 0x3FFFu;
    if ((addr & 0x3F00u) == WIN_HDR) {
        // ⚠ A header always starts a new message. One that arrives mid-message means
        // the last one lost reads -- drop it, do not stitch two messages together.
        if (p->type && p->got < p->want) p->dropped++;
        int n = log_msg_len((uint8_t) addr);
        if (n < 0) { p->type = 0; p->dropped++; return false; }
        p->type = (uint8_t) addr;
        p->want = (uint8_t) n;
        p->got = 0;
        return n == 0;
    }
    if ((addr & 0x3F00u) == WIN_DAT) {
        if (!p->type || p->got >= p->want) { p->dropped++; return false; }   // no header
        p->payload[p->got++] = (uint8_t) addr;
        return p->got == p->want;
    }
    return false;                   // not the window -- the PIO filter should not send it
}

void log_record(log_record_t *r, uint32_t seq, uint32_t ms, uint16_t session,
                uint8_t type, const uint8_t *payload, uint8_t len) {
    memset(r, 0xFF, sizeof *r);
    r->seq = seq;
    r->ms = ms;
    r->session = session;
    r->type = type;
    r->len = len;
    if (len > LOG_PAYLOAD_MAX) len = LOG_PAYLOAD_MAX;
    memcpy(r->payload, payload, len);
    const uint8_t *b = (const uint8_t *) r;
    uint8_t x = 0;
    for (unsigned i = 0; i < sizeof *r - 1; i++) x ^= b[i];
    r->check = x;
}

bool log_record_ok(const log_record_t *r) {
    if (r->seq == 0xFFFFFFFFu) return false;
    const uint8_t *b = (const uint8_t *) r;
    uint8_t x = 0;
    for (unsigned i = 0; i < sizeof *r - 1; i++) x ^= b[i];
    return x == r->check;
}
