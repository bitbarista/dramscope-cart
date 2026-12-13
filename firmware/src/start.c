// DRAMscope cartridge -- the start screen and the QR screen, rendered on the Pico.
// See start.h. One pass over the log for the facts, then two screens from them.
#include "start.h"
#include "rom_table.h"
#include <stdio.h>
#include <string.h>
#include "qrcodegen.h"

enum { WHITE = 1, CYAN = 3, LTRED = 10, DKGREY = 11, GREY = 12, LTGREY = 15 };
#define SHOW_EVENTS 5                // rows for the event list

static const char *const PHASE[9] = {"DATA LINES", "ADDR LINES", "MARCH B", "MARCH LR",
    "ROW/COLUMN", "LOW MEMORY", "OWN MEMORY", "RETENTION", "COLOUR RAM"};
// ⚠ test/chart.py's CHART, D0 first. The three 8 x 4164 boards share one mapping; the two
// 41464 boards are REVERSED relative to each other, which no rule predicts.
static const char *const CH_4164[8] = {"U21", "U9", "U22", "U10", "U23", "U11", "U24", "U12"};
static const char *const CH_466[8]  = {"U10", "U10", "U10", "U10", "U9", "U9", "U9", "U9"};
static const char *const CH_469[8]  = {"U10", "U10", "U10", "U10", "U11", "U11", "U11", "U11"};

// The lower/upper case set ($D018 = $16): a-z $01-$1A, A-Z $41-$5A, the rest as ASCII.
static uint8_t sc(char c) {
    if (c >= 'a' && c <= 'z') return (uint8_t) (c - 'a' + 1);
    return (uint8_t) c;
}

typedef struct { uint8_t *scr; int limit; } screen_t;
// ⚠ Rows at or past the limit are DROPPED, never written past the buffer.
static void put(screen_t *s, int row, int col, const char *t) {
    if (row < 0 || row >= s->limit) return;
    uint8_t *r = s->scr + 25 + row * 40;
    for (; *t && col < 40; t++, col++) r[col] = sc(*t);
}
static void colour(screen_t *s, int row, uint8_t c) {
    if (row >= 0 && row < s->limit) s->scr[row] = c;
}
static void rule(screen_t *s, int row) {
    memset(s->scr + 25 + row * 40, '-', 40);
    colour(s, row, DKGREY);
}
static void blank(uint8_t *scr, uint8_t c) {
    memset(scr, c, 25);
    memset(scr + 25, ' ', 1000);
}

static unsigned u16(const uint8_t *p) { return p[0] | p[1] << 8; }
static void hm(char *b, size_t n, uint32_t ms) {
    uint32_t m = ms / 60000;
    snprintf(b, n, "%uH%02uM", (unsigned) (m / 60), (unsigned) (m % 60));
}
static void bitlist(char *b, size_t n, unsigned mask, char p, int top, const char *sep) {
    size_t k = 0;
    b[0] = 0;
    for (int i = top; i >= 0; i--)
        if (mask >> i & 1) k += (size_t) snprintf(b + k, n - k, "%s%c%d", k ? sep : "", p, i);
}

// ---- the QR text: QR ALPHANUMERIC MODE only (0-9 A-Z space $ % * + - . / :) --------------
// About 40% denser than bytes, which is what fits 25 rows. Parts are kept BY PRIORITY --
// what to replace before how often it happened -- and printed in reading order; a part that
// does not fit is left out whole rather than cut.
enum { QP_HEAD, QP_HANG, QP_FIRST, QP_CHIPS, QP_FAILED, QP_DATA, QP_ADDR, QP_COLOUR, QP_LAST, QP_COUNT, QP_PSU, QP_SYS,
       QP_N };
typedef struct { char t[QP_N][112]; } qparts_t;
static void qr_part(qparts_t *qp, int pri, const char *part) {
    char *d = qp->t[pri];
    size_t i = 0;
    for (; part[i] && i < sizeof qp->t[0] - 1; i++) {
        char c = part[i];
        if (c >= 'a' && c <= 'z') c = (char) (c - 32);
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || strchr(" $%*+-./:", c))) c = ' ';
        d[i] = c;
    }
    d[i] = 0;
}
// the reading order: head, first, last, counts, failed, chips, lines, colour
static const int QR_ORDER[QP_N] = {QP_HEAD, QP_HANG, QP_FIRST, QP_LAST, QP_COUNT, QP_FAILED, QP_CHIPS,
                                   QP_DATA, QP_ADDR, QP_COLOUR, QP_PSU, QP_SYS};
static void qr_join(const qparts_t *qp, char *q) {
    int keep[QP_N] = {0};
    size_t len = 0;
    for (int pri = 0; pri < QP_N; pri++) {                  // most important first
        size_t l = strlen(qp->t[pri]);
        if (l && len + l <= START_QR_MAX) { keep[pri] = 1; len += l; }
    }
    q[0] = 0;
    for (int i = 0; i < QP_N; i++)
        if (keep[QR_ORDER[i]]) strcat(q, qp->t[QR_ORDER[i]]);
}

typedef struct { uint32_t seq, ms; uint8_t type; uint8_t p[7]; } event_t;
typedef struct {
    const log_record_t *last;               // the session's last RUN
    uint32_t last_ms, nev, ev_runs;
    event_t first[3], tail[2];
    uint32_t e_sessions, e_runs, e_faulty;  // the sessions before it
    int psu_min, psu_max;                   // the session's +5 V range, centivolts; 0 = none
    int sys_seen, sys_bad;                  // the machine checks: reported?, which failed
    int unreviewed;                         // chosen as unreviewed and worth reading
    uint32_t hangs;                         // LOG_MSG_HANG records: testing stopped
    uint8_t hang_phase;                     // the last one's phase
    unsigned hang_runs;                     // and the runs completed before it
    uint32_t hang_seq;
    uint16_t id;
} facts_t;

static int scan(const log_record_t *recs, size_t n, facts_t *f) {
    memset(f, 0, sizeof *f);
    // 1. which session (2026-10-18): the newest UNREVIEWED one worth reading, else the newest
    //    with a finished run. Reviewed = a key was pressed while it was shown (LOG_MSG_ACK).
    //    ⚠ TWO PASSES, not one per candidate: the log is 1 MB of flash, read at start-up while
    //    DRAMscope waits ~1 s for page 1. Only the newest 64 sessions are candidates.
    enum { WIN = 64 };
    uint8_t run[WIN] = {0}, worth[WIN] = {0}, acked[WIN] = {0};
    uint16_t top = 0, target = 0;
    int any = 0;
    for (size_t i = 0; i < n; i += log_step(recs, (unsigned) i))
        if (log_record_ok(&recs[i]) && recs[i].session > top) top = recs[i].session;
    for (size_t i = 0; i < n; i += log_step(recs, (unsigned) i)) {
        const log_record_t *r = &recs[i];
        if (!log_record_ok(r)) continue;
        if (r->type == LOG_MSG_ACK && u16(r->payload) <= top && top - u16(r->payload) < WIN) acked[top - u16(r->payload)] = 1;
        if (top - r->session >= WIN) continue;
        unsigned k = top - r->session;
        run[k] |= r->type == LOG_MSG_RUN || r->type == LOG_MSG_HANG;     // a hang in run 1 has no RUN
        if (r->type == LOG_MSG_HANG || r->type == LOG_MSG_FAULT || r->type == LOG_MSG_NEW || r->ms >= START_WORTH_MS
            || (r->type == LOG_MSG_SYS && r->payload[0])
            || (r->type == LOG_MSG_RUN && u16(r->payload + 2))
            || (r->type == LOG_MSG_PSU && (u16(r->payload) < PSU_LOW_CV || u16(r->payload + 2) > PSU_HIGH_CV)))
            worth[k] = 1;
    }
    for (unsigned k = 0; k < WIN && k <= top; k++) {
        if (!run[k]) continue;
        if (!any) { target = (uint16_t) (top - k); any = 1; }     // the fallback: the newest
        if (worth[k] && !acked[k]) { target = (uint16_t) (top - k); f->unreviewed = 1; break; }
    }
    // a newest session older than the window (64 power-ons with no finished run): as before
    if (!any) {
        for (size_t i = 0; i < n; i += log_step(recs, (unsigned) i)) {
            const log_record_t *r = &recs[i];
            if (log_record_ok(r) && (r->type == LOG_MSG_RUN || r->type == LOG_MSG_HANG) && (!any || r->session > target)) {
                target = r->session;
                any = 1;
            }
        }
    }
    if (!any) return 0;
    f->id = target;
    // 2. its last RUN and record, its fault events (the first three, the last two, how
    //    many), and the sessions before it
    for (size_t i = 0; i < n; i += log_step(recs, (unsigned) i)) {
        const log_record_t *r = &recs[i];
        if (!log_record_ok(r)) continue;
        if (r->session < target) {
            f->e_sessions += r->type == LOG_MSG_SESSION;
            f->e_runs += r->type == LOG_MSG_RUN;
            f->e_faulty += r->type == LOG_MSG_FAULT;
            continue;
        }
        if (r->session != target) continue;
        if (r->ms > f->last_ms) f->last_ms = r->ms;
        if (r->type == LOG_MSG_RUN && (!f->last || r->seq > f->last->seq)) f->last = r;
        if (r->type == LOG_MSG_SYS) { f->sys_seen = 1; f->sys_bad |= r->payload[0]; }
        if (r->type == LOG_MSG_HANG && (!f->hangs++ || r->seq > f->hang_seq)) {      // the LAST by seq: the log wraps
            f->hang_seq = r->seq; f->hang_phase = r->payload[0]; f->hang_runs = u16(r->payload + 1);
        }
        if (r->type == LOG_MSG_PSU) {           // the newest PSU record holds the range so far
            int lo = r->payload[0] | r->payload[1] << 8, hi = r->payload[2] | r->payload[3] << 8;
            if (!f->psu_max || lo < f->psu_min) f->psu_min = lo;
            if (hi > f->psu_max) f->psu_max = hi;
        }
        if (r->type == LOG_MSG_FAULT || r->type == LOG_MSG_NEW) {
            event_t e = {r->seq, r->ms, r->type, {0}};
            memcpy(e.p, r->payload, r->type == LOG_MSG_FAULT ? 5 : 7);
            uint32_t nev = ++f->nev;
            int k3 = nev < 3 ? (int) nev - 1 : 2;
            if (nev <= 3 || e.seq < f->first[2].seq) {
                int j = k3;
                while (j > 0 && e.seq < f->first[j - 1].seq) { f->first[j] = f->first[j - 1]; j--; }
                f->first[j] = e;
            }
            int k2 = nev < 2 ? (int) nev - 1 : 1;
            if (nev <= 2 || e.seq > f->tail[1].seq) {
                int j = k2;
                while (j > 0 && e.seq > f->tail[j - 1].seq) { f->tail[j] = f->tail[j - 1]; j--; }
                f->tail[j] = e;
            }
        }
    }
    // 3. runs in which bad bytes appeared: distinct run numbers of the events (the log is
    //    written in run order within a session)
    uint32_t prev = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i += log_step(recs, (unsigned) i)) {
        const log_record_t *r = &recs[i];
        if (!log_record_ok(r) || r->session != target) continue;
        uint32_t run = r->type == LOG_MSG_FAULT ? u16(r->payload + 3)
                     : r->type == LOG_MSG_NEW   ? u16(r->payload + 5) : 0xFFFFFFFFu;
        if (run == 0xFFFFFFFFu || run == prev) continue;
        f->ev_runs++;
        prev = run;
    }
    return 1;
}

static unsigned ev_addr(const event_t *e) { return u16(e->p); }
static unsigned ev_run(const event_t *e) {
    return 1 + (e->type == LOG_MSG_FAULT ? u16(e->p + 3) : u16(e->p + 5));
}

// The session, from row `base` to the screen's limit, and the QR text alongside.
static void session(screen_t *s, const facts_t *f, char *q, int base) {
    char b[112], t[16], bb[48];         // put() clips every line at 40 columns
    static qparts_t qp;
    memset(&qp, 0, sizeof qp);
    static const uint8_t no_run[13];            // hung in its first run: no RUN record yet
    const uint8_t *p = f->last ? f->last->payload : no_run;
    unsigned runs = u16(p), errs = u16(p + 2), bits = p[6], db = p[7];
    unsigned lines = p[8] | p[9] << 8, failed = p[10] | p[11] << 8, col = p[12];
    // ⚠ For a repairer the last test is usually ANOTHER C64 (Carl): say so in words a
    // stranger reads (Carl, 2026-10-15: "MAY BE ANOTHER C64" read as nothing), and keep
    // it grey -- red would read as this machine, now.
    put(s, base, 1, "LAST TEST SAVED ON THIS CARTRIDGE");
    put(s, base + 1, 1, "IT MAY HAVE BEEN ON A DIFFERENT C64.");
    colour(s, base + 1, GREY);
    // one line for runs and time, so the caveat costs no row: the worst case fills 18
    hm(t, sizeof t, f->last_ms);
    snprintf(b, sizeof b, "%u RUN%s COMPLETED IN AT LEAST %s", runs, runs == 1 ? "" : "S", t);
    put(s, base + 2, 1, b);
    if (!errs) snprintf(b, sizeof b, "NO BAD BYTES");
    else snprintf(b, sizeof b, "%u BAD BYTE%s, IN %u OF THE %u RUNS", errs, errs == 1 ? "" : "S",
                  (unsigned) f->ev_runs, runs);
    put(s, base + 3, 1, b);
    snprintf(b, sizeof b, "DRAMSCOPE LAST SESSION: %s %u RUNS %u BAD", t, runs, errs);
    qr_part(&qp, QP_HEAD, b);
    int row = base + 4;
    // IT HUNG (the Pico's hang watch, 2026-10-18): where testing stopped -- the most useful thing a
    // night's run of an intermittent fault can leave. ⚠ "LAST SEEN", not "IN": the heartbeat comes
    // from tick and the RETENTION wait, and DATA LINES, ADDR LINES, LOW MEMORY, OWN MEMORY and
    // COLOUR RAM send none (measured on the simulated board: they run in under 2 s between ROW/COLUMN
    // and RETENTION). A hang in one of them reads as the phase before. ⚠ Columns 1-38: longest 38.
    if (f->hangs) {
        const char *ph = f->hang_phase < 9 ? PHASE[f->hang_phase] : "?";
        if (f->hangs == 1) {
            snprintf(b, sizeof b, "HUNG: LAST SEEN IN %s, RUN %u", ph, f->hang_runs + 1);
            if (strlen(b) > 38) snprintf(b, sizeof b, "HUNG: LAST SEEN IN %s", ph);    // runs past 999
        } else snprintf(b, sizeof b, "HUNG %u TIMES: LAST SEEN IN %s", (unsigned) f->hangs, ph);
        put(s, row, 1, b);
        colour(s, row++, LTGREY);
        snprintf(b, sizeof b, " / HUNG %u: LAST SEEN %s RUN %u", (unsigned) f->hangs, ph, f->hang_runs + 1);
        qr_part(&qp, QP_HANG, b);
    }
    // ITS +5V and machine checks -- grey: they were that session's C64, maybe not this one
    {
        char pv[48] = "", sm[40] = "";
        if (f->psu_max) {
            char lo[16], hi[16];
            snprintf(lo, sizeof lo, "%d.%d", (f->psu_min + 5) / 100, (f->psu_min + 5) % 100 / 10);
            snprintf(hi, sizeof hi, "%d.%d", (f->psu_max + 5) / 100, (f->psu_max + 5) % 100 / 10);
            snprintf(pv, sizeof pv, "+5V THEN %s-%s V", lo, hi);
        }
        if (f->sys_seen) {
            if (!f->sys_bad) snprintf(sm, sizeof sm, "SYSTEM CHECKS OK");
            else snprintf(sm, sizeof sm, "SYSTEM FAULTS:%s%s%s%s", f->sys_bad & 1 ? " SID" : "",
                          f->sys_bad & SYS_CIA1 ? " CIA1" : "", f->sys_bad & SYS_CIA2 ? " CIA2" : "",
                          f->sys_bad & 8 ? " TOD" : "");
        }
        if (pv[0] && sm[0] && strlen(pv) + 2 + strlen(sm) <= 38) {
            snprintf(b, sizeof b, "%s  %s", pv, sm);
            put(s, row, 1, b);
            colour(s, row++, GREY);
        } else {
            if (pv[0]) { put(s, row, 1, pv); colour(s, row++, GREY); }
            if (sm[0]) { put(s, row, 1, sm); colour(s, row++, GREY); }
        }
    }
    // what follows the events, so the events take only the rows left
    int after = 0;
    if (failed || db || lines || col)
        after = 1 + (bits && bits != 0xFF) + !!db + !!lines + !!col;
    after += f->e_sessions ? 1 : 0;
    // a blank row before each section, while the rows allow (the worst case has none to spare)
    int ev_need = f->nev ? 1 + (f->nev < SHOW_EVENTS ? (int) f->nev : SHOW_EVENTS) : 0;
    int gaps = s->limit - row - ev_need - after;

    if (f->nev) {
        if (gaps-- > 0) row++;
        put(s, row, 1, "WHEN      RUN  ADDRESS  BITS");
        colour(s, row++, GREY);
        unsigned faddr = u16(p + 4);
        int fit = s->limit - row - after;
        if (fit > SHOW_EVENTS) fit = SHOW_EVENTS;
        if (fit < 2) fit = 2;
        event_t c[5], show[SHOW_EVENTS];
        int m = 0, k = 0;
        for (int a = 0; a < 3 && a < (int) f->nev; a++) c[m++] = f->first[a];
        for (int a = 0; a < 2 && a < (int) f->nev; a++) c[m++] = f->tail[a];
        for (int a = 0; a < m; a++) {           // first[] and tail[] overlap when nev < 5
            int dup = 0;
            for (int j = 0; j < k; j++) dup |= show[j].seq == c[a].seq;
            if (!dup) show[k++] = c[a];
        }
        for (int a = 1; a < k; a++)
            for (int j = a; j > 0 && show[j].seq < show[j - 1].seq; j--) {
                event_t x = show[j]; show[j] = show[j - 1]; show[j - 1] = x;
            }
        unsigned more = 0;
        if (f->nev > (uint32_t) fit) {          // the first ones, "... N MORE", the last ones
            int na = fit / 2, nb = fit - 1 - na;
            if (na > 3) na = 3;
            if (nb > 2) nb = 2;
            k = 0;
            for (int a = 0; a < na; a++) show[k++] = f->first[a];
            show[k++] = (event_t) {0, 0, 0, {0}};
            for (int a = nb - 1; a >= 0; a--) show[k++] = f->tail[a];
            more = (unsigned) f->nev - (unsigned) (na + nb);
        }
        for (int j = 0; j < k; j++, row++) {
            colour(s, row, LTGREY);
            if (!show[j].type) {
                snprintf(b, sizeof b, "... %u MORE", more);
                put(s, row, 1, b);
                continue;
            }
            unsigned a = ev_addr(&show[j]);
            char addr[8];
            if (a == 0xFFFF) snprintf(addr, sizeof addr, "?");
            else snprintf(addr, sizeof addr, "$%04X", a);
            bitlist(bb, sizeof bb, show[j].p[2], 'D', 7, ",");
            hm(t, sizeof t, show[j].ms);
            const char *tag = show[j].type == LOG_MSG_FAULT ? "FIRST"
                            : a == 0xFFFF ? "" : a == faddr ? "AGAIN" : "NEW";
            snprintf(b, sizeof b, "%-9s %-4u %-8s %-4s %s", t, ev_run(&show[j]), addr,
                     a == 0xFFFF ? "" : bb, tag);
            put(s, row, 1, b);
        }
        // the QR: the first fault, and the last when there is more than one
        const event_t *e0 = &f->first[0], *e1 = &f->tail[0];
        hm(t, sizeof t, e0->ms);
        bitlist(bb, sizeof bb, e0->p[2], 'D', 7, " ");
        if (ev_addr(e0) == 0xFFFF)
            snprintf(b, sizeof b, " / FIRST AT %s RUN %u ADDRESS NOT RECORDED", t, ev_run(e0));
        else
            snprintf(b, sizeof b, " / FIRST $%04X %s AT %s RUN %u", ev_addr(e0), bb, t, ev_run(e0));
        qr_part(&qp, QP_FIRST, b);
        if (f->nev > 1) {
            hm(t, sizeof t, e1->ms);
            if (ev_addr(e1) == 0xFFFF) snprintf(b, sizeof b, " / LAST AT %s RUN %u", t, ev_run(e1));
            else snprintf(b, sizeof b, " / LAST $%04X AT %s RUN %u", ev_addr(e1), t, ev_run(e1));
            qr_part(&qp, QP_LAST, b);
            snprintf(b, sizeof b, " / %u FAULT EVENTS IN %u RUNS", (unsigned) f->nev,
                     (unsigned) f->ev_runs);
            qr_part(&qp, QP_COUNT, b);
        }
    }
    if (failed || db || lines || col) {
        if (gaps-- > 0) row++;
        size_t k = (size_t) snprintf(b, sizeof b, "FAILED IN: ");
        int more = 0;
        char qf[96] = " / FAILED:";
        for (int i = 0; i < 9; i++) {
            if (!(failed >> i & 1)) continue;
            strncat(qf, " ", sizeof qf - strlen(qf) - 1);
            strncat(qf, PHASE[i], sizeof qf - strlen(qf) - 1);
            if (k + strlen(PHASE[i]) + 2 > 38) { more++; continue; }
            k += (size_t) snprintf(b + k, sizeof b - k, "%s%s", k > 11 ? ", " : "", PHASE[i]);
        }
        if (more) snprintf(b + k, sizeof b - k, " +%d", more);
        put(s, row, 1, b);
        colour(s, row++, LTGREY);
        if (failed) qr_part(&qp, QP_FAILED, qf);
        if (bits && bits != 0xFF) {
            bitlist(bb, sizeof bb, bits, 'D', 7, ",");
            // ⚠ Not "one chip": on a 41464 board four bits are ONE chip.
            if (!(bits & (bits - 1))) snprintf(b, sizeof b, "%s EVERY TIME. SEE THE CHIP CHART.", bb);
            else snprintf(b, sizeof b, "BITS %s. SEE THE CHIP CHART.", bb);
            put(s, row, 1, b);
            colour(s, row++, LTGREY);
            if (!(bits & (bits - 1))) {
                int d = 0;
                while (!(bits >> d & 1)) d++;
                snprintf(b, sizeof b, " / D%d IS %s ON 326298 250407 250425 - %s ON 250466 - %s ON 250469",
                         d, CH_4164[d], CH_466[d], CH_469[d]);
            } else {
                bitlist(bb, sizeof bb, bits, 'D', 7, " ");
                snprintf(b, sizeof b, " / BITS %s - SEE THE CHIP CHART", bb);
            }
            qr_part(&qp, QP_CHIPS, b);
        }
        if (db) {
            bitlist(t, sizeof t, db, 'D', 7, ",");
            snprintf(b, sizeof b, "DATA LINES: %s", t);
            put(s, row, 1, b);
            colour(s, row++, LTGREY);
            bitlist(t, sizeof t, db, 'D', 7, " ");
            snprintf(b, sizeof b, " / DATA LINES %s", t);
            qr_part(&qp, QP_DATA, b);
        }
        if (lines) {
            char lb[64];
            bitlist(lb, sizeof lb, lines, 'A', 15, ",");
            snprintf(b, sizeof b, "ADDRESS LINES: %.24s", lb);
            put(s, row, 1, b);
            colour(s, row++, LTGREY);
            bitlist(lb, sizeof lb, lines, 'A', 15, " ");
            snprintf(b, sizeof b, " / ADDRESS LINES %s", lb);
            qr_part(&qp, QP_ADDR, b);
        }
        if (col) {
            put(s, row, 1, "COLOUR RAM BAD - A SEPARATE CHIP");
            colour(s, row++, LTGREY);
            qr_part(&qp, QP_COLOUR, " / COLOUR RAM BAD");
        }
    }
    if (f->psu_max) {
        char lo[16], hi[16];
        snprintf(lo, sizeof lo, "%d.%d", (f->psu_min + 5) / 100, (f->psu_min + 5) % 100 / 10);
        snprintf(hi, sizeof hi, "%d.%d", (f->psu_max + 5) / 100, (f->psu_max + 5) % 100 / 10);
        snprintf(b, sizeof b, " / 5V %s-%s", lo, hi);
        qr_part(&qp, QP_PSU, b);
    }
    if (f->sys_seen) {
        snprintf(b, sizeof b, " / SYS%s%s%s%s%s", f->sys_bad ? "" : " OK", f->sys_bad & 1 ? " SID" : "",
                 f->sys_bad & SYS_CIA1 ? " CIA1" : "", f->sys_bad & SYS_CIA2 ? " CIA2" : "",
                 f->sys_bad & 8 ? " TOD" : "");
        qr_part(&qp, QP_SYS, b);
    }
    if (f->e_sessions) {
        if (gaps-- > 0) row++;
        // ⚠ COLUMNS 1-38 ONLY (DRAMscope: a marginal display eats 0 and 39). On hardware,
        // 2026-10-17: "EARLIER: 8 SESSIONS, 449 RUNS, NO FAULTS" was 40 wide and lost its last
        // letter. The verdict goes on the next row when the counts make the line too long.
        char tail[24];
        if (f->e_faulty) snprintf(tail, sizeof tail, "%u FAULTY", (unsigned) f->e_faulty);
        else snprintf(tail, sizeof tail, "NO FAULTS");
        snprintf(b, sizeof b, "EARLIER: %u SESSION%s, %u RUN%s,", (unsigned) f->e_sessions,
                 f->e_sessions == 1 ? "" : "S", (unsigned) f->e_runs, f->e_runs == 1 ? "" : "S");
        if (strlen(b) + 1 + strlen(tail) <= 38) {
            strcat(b, " ");
            strcat(b, tail);
            put(s, row, 1, b);
            colour(s, row, GREY);
        } else {
            put(s, row, 1, b);
            colour(s, row, GREY);
            row++;
            put(s, row, 10, tail);               // under the counts, after "EARLIER: "
            colour(s, row, GREY);
        }
    }
    qr_join(&qp, q);
}

// The 16 ways a character cell's four quarters can be lit, found by scanning the C64
// character ROM's lower/upper case set for glyphs whose 4x4 quarters are each all on or
// all off (2026-10-14, firmware/test/qr_cells.py re-checks it). Index: TL<<3|TR<<2|BL<<1|BR.
static const uint8_t QUARTER[16] = {0x20, 0x6C, 0x7B, 0x62, 0x7C, 0xE1, 0xFF, 0xFE,
                                    0x7E, 0x7F, 0x61, 0xFC, 0xE2, 0xFB, 0xEC, 0xA0};

static int qr_screen(uint8_t *scr, const char *text) {
    static uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(7)], tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(7)];
    if (!qrcodegen_encodeText(text, tmp, qr, qrcodegen_Ecc_LOW, 1, 7, qrcodegen_Mask_AUTO, true))
        return 0;
    int n = qrcodegen_getSize(qr), quiet = 2, size = n + 2 * quiet, cells = (size + 1) / 2;
    if (cells > 25) return 0;
    blank(scr, WHITE);
    int top = (25 - cells) / 2;
    for (int cy = 0; cy < cells; cy++)
        for (int cx = 0; cx < cells; cx++) {
            unsigned idx = 0;
            for (int q = 0; q < 4; q++) {
                int x = cx * 2 + (q & 1) - quiet, y = cy * 2 + (q >> 1) - quiet;
                // LIGHT is lit: white cells on the black screen, the modules dark
                int dark = x >= 0 && y >= 0 && x < n && y < n && qrcodegen_getModule(qr, x, y);
                idx |= (unsigned) !dark << (3 - q);
            }
            scr[25 + (top + cy) * 40 + 1 + cx] = QUARTER[idx];
        }
    screen_t s = {scr, 25};
    int x0 = 1 + cells + 1;
    static const char *const side[] = {"DRAMscope", "", "SCAN WITH A", "PHONE TO KEEP",
        "THE RESULT.", "", "NO APP OR", "INTERNET", "NEEDED.", 0};
    for (int i = 0; side[i]; i++) put(&s, 1 + i, x0, side[i]);
    // every key goes back: the board list is on the start screen, not here (Carl, 2026-10-15)
    put(&s, 22, x0, "PRESS ANY KEY");
    put(&s, 23, x0, "TO GO BACK.");
    return 1;
}

char start_debug[40];                   // a diagnostic line (row 18); empty in normal builds
static int row_empty(const screen_t *s, int row) {
    for (int c = 0; c < 40; c++) if (s->scr[25 + row * 40 + c] != sc(' ')) return 0;
    return 1;
}
static void volts(char *b, size_t n, int cv) { cv += 5; snprintf(b, n, "%d.%d", cv / 100, cv % 100 / 10); }   // rounded

// THE ROMS of THIS machine (phase 3): matched against tools/rom_table.py's known versions.
// Not known means "custom or damaged" -- JiffyDOS is legitimate -- so it is said, not judged.
static const char *const ROM_WHAT[3] = {"BASIC", "KERNAL", "CHAR"};
static const rom_known_t *rom_match(int kind, const uint8_t *p) {
    for (size_t i = 0; i < sizeof ROM_KNOWN / sizeof ROM_KNOWN[0]; i++)
        if (ROM_KNOWN[i].kind == kind && ROM_KNOWN[i].sum == (p[0] | p[1] << 8) && ROM_KNOWN[i].xr == p[2])
            return &ROM_KNOWN[i];
    return NULL;
}
// Row 4: "ROMS OK: BASIC, CHAR, JIFFYDOS 6.01" (grey), or "NOT KNOWN: KERNAL. CUSTOM OR DAMAGED?"
// (white -- said, not judged: JiffyDOS is legitimate and a custom ROM is not a fault).
static int rom_line(char *b, size_t n, const uint8_t *rom) {
    char ok[48] = "", bad[48] = "";
    for (int k = 0; k < 3; k++) {
        const rom_known_t *m = rom_match(k, rom + 3 * k);
        char *t = m ? ok : bad;
        if (!(m && k == 1)) snprintf(t + strlen(t), 48 - strlen(t), "%s%s", t[0] ? ", " : "", ROM_WHAT[k]);
    }
    // the KERNAL by name, LAST (names <= 16: column 38)
    const rom_known_t *kn = rom_match(1, rom + 3);
    if (kn) snprintf(ok + strlen(ok), sizeof ok - strlen(ok), "%s%s", ok[0] ? ", " : "", kn->name);
    if (!bad[0]) { snprintf(b, n, "ROMS OK: %s", ok); return 1; }
    snprintf(b, n, "NOT KNOWN: %s", bad);
    if (strlen(b) + 20 <= 38) strcat(b, ". CUSTOM OR DAMAGED?");
    else if (strlen(b) + 10 <= 38) strcat(b, ". DAMAGED?");
    return 0;
}

// THIS C64, NOW: rows 2-4, the only rows on this screen about the machine in front of you --
// so the only ones that may be red (Carl, 2026-10-15: red or green mean THIS machine, now).
static void this_c64(screen_t *s, int psu_cv, const uint8_t *rom, int sys_now, char *q) {
    char v[16], b[64];
    if (psu_cv >= 0) {
        volts(v, sizeof v, psu_cv);
        const char *how = psu_cv > PSU_HIGH_CV ? "HIGH, " : psu_cv < PSU_LOW_CV ? "LOW, " : "";
        snprintf(b, sizeof b, "THIS C64, NOW: +5V %sABOUT %s V", how, v);
        colour(s, 2, how[0] ? LTRED : GREY);
    } else {
        snprintf(b, sizeof b, "THIS C64, NOW:");
        colour(s, 2, GREY);
    }
    put(s, 2, 1, b);
    // sys_now: the SYS byte -- 1 SID, 2 CIA1 timers, 4 CIA2 timers, 16 CIA1 registers, 32 CIA2
    // registers (page 3, 2026-10-18) -- and the video standard in bits 8-9 (LOG_MSG_VID)
    if (sys_now >= 0) {
        static const char *const VID[4] = {"", "PAL", "NTSC", "NTSC"};
        snprintf(b, sizeof b, "SID %s  CIA1 %s  CIA2 %s", sys_now & 1 ? "FAULT" : "OK",
                 sys_now & SYS_CIA1 ? "FAULT" : "OK", sys_now & SYS_CIA2 ? "FAULT" : "OK");
        const char *vid = VID[sys_now >> 8 & 3];
        if (vid[0] && strlen(b) + 2 + strlen(vid) <= 38) { strcat(b, "  "); strcat(b, vid); }
        put(s, 3, 1, b);
        colour(s, 3, sys_now & (1 | SYS_CIA1 | SYS_CIA2) ? LTRED : GREY);
    }
    if (rom) {
        int good = rom_line(b, sizeof b, rom);
        put(s, 4, 1, b);
        colour(s, 4, good ? GREY : WHITE);
        if (q && strlen(q) + 24 < START_QR_MAX) strcat(q, good ? " / ROMS OK" : " / ROM ?");
    }
}

#define SESSION_ROW 6                   // the saved session: rows 6-19
#define SESSION_END 20                  // the prompt: rows 20-24
int start_build(const log_record_t *recs, size_t n, start_t *out, int psu_now_cv, const uint8_t *rom,
                int sys_now) {
    facts_t f;
    int have = scan(recs, n, &f);
    memset(out, 0, sizeof *out);
    blank(out->scr1, LTGREY);
    screen_t s = {out->scr1, SESSION_END};
    put(&s, 0, 1, "DRAMscope");
    colour(&s, 0, WHITE);                       // the C64 recolours "scope" cyan
    rule(&s, 1);
    rule(&s, 5);
    if (have) {
        session(&s, &f, out->qr_text, SESSION_ROW);
        out->shown = f.id;
        out->unreviewed = (uint8_t) f.unreviewed;
    } else {
        put(&s, SESSION_ROW, 1, "NO EARLIER SESSION ON THIS CARTRIDGE");
        colour(&s, SESSION_ROW, GREY);
    }
    // ⚠ AFTER the session: its QR text is started there, and ROMS OK / ROM ? is added to it
    this_c64(&s, psu_now_cv, rom, sys_now, have ? out->qr_text : NULL);
    if (start_debug[0]) { put(&s, 19, 1, start_debug); colour(&s, 19, WHITE); }   // PSU_DIAG builds
    if (row_empty(&s, 19)) rule(&s, 19);
    s.limit = 25;
    put(&s, 20, 1, "BOARD? PRESS ITS NUMBER (ON THE PCB):");
    put(&s, 21, 1, "1 326298   2 250407   3 250425");
    colour(&s, 21, WHITE);
    put(&s, 22, 1, "4 250466   5 250469   NONE: SHOW ALL");
    colour(&s, 22, WHITE);
    put(&s, 23, 1, "TESTING STARTS IN");
    put(&s, 23, 23, "K: KEYBOARD TEST");      // page 4 (2026-10-18); the digits are at 19-20
    int qr = have && qr_screen(out->scr2, out->qr_text);
    put(&s, 24, 1, qr ? "SPACE: START  Q: QR  HOLD A KEY: WAIT" : "SPACE: START NOW   HOLD A KEY: WAIT");
    colour(&s, 24, GREY);
    out->info[0] = qr ? START_INFO_QR : 0;
    out->info[1] = f.unreviewed && have ? 29 : 4;     // 30 s to read an unreviewed one, else 5 s
    return have;
}

// THE +5V HALT (Carl, 2026-10-18: "a real C64 killer ... stop the test"). The whole screen,
// served as page 1 or 2 with START_INFO_HALT; page 1 shows it on red, flashes the border and
// buzzes until the power goes. ⚠ Every line in columns 1-38.
void start_halt(start_t *out, int now_cv, int max_cv) {
    char v[16], w[16], b[64];
    blank(out->scr1, WHITE);
    screen_t s = {out->scr1, 25};
    volts(v, sizeof v, now_cv);
    volts(w, sizeof w, max_cv > now_cv ? max_cv : now_cv);
    put(&s, 2, 1, "******  +5V SUPPLY TOO HIGH  ******");
    snprintf(b, sizeof b, "THE C64'S +5V IS ABOUT %s V NOW.", v);
    put(&s, 5, 1, b);
    snprintf(b, sizeof b, "HIGHEST: %s V. SAFE MAXIMUM: 5.25 V.", w);
    put(&s, 6, 1, b);
    put(&s, 9, 1, "TESTING HAS STOPPED.");
    put(&s, 11, 1, "SWITCH THE C64 OFF NOW.");
    put(&s, 14, 1, "A SUPPLY RUNNING HIGH CAN DESTROY THE");
    put(&s, 15, 1, "C64'S CHIPS. REPAIR OR REPLACE THE");
    put(&s, 16, 1, "POWER SUPPLY BEFORE USING THE C64.");
    put(&s, 19, 1, "CHECK IT WITH A METER: THIS READING IS");
    put(&s, 20, 1, "AN ESTIMATE, GOOD TO ABOUT 0.15 V.");
    out->info[0] |= START_INFO_HALT;
}

// Row 24 of the test screen: "+5V 5.0V ROMS OK SID OK CIA OK TOD .." -- THIS machine, now.
void start_status(uint8_t out[38], int now_cv, int min_cv, const uint8_t *rom, int sys_now) {
    char t[48], v[8];
    volts(v, sizeof v, now_cv);
    int rk = -1;                                // ROMs: 1 known, 0 not, -1 not reported yet
    if (rom) {
        rk = 1;
        for (int k = 0; k < 3; k++) rk &= rom_match(k, rom + 3 * k) != NULL;
    }
    const char *rs = rk < 0 ? "--" : rk ? "OK" : "??";
    const char *ss = sys_now < 0 ? "--" : sys_now & 1 ? "X " : "OK";
    const char *cs = sys_now < 0 ? "--" : sys_now & (SYS_CIA1 | SYS_CIA2) ? "X " : "OK";
    snprintf(t, sizeof t, "+5V %.3sV ROMS %s SID %s CIA %s TOD .. ", v, rs, ss, cs);
    for (int i = 0; i < 38; i++) out[i] = sc(t[i]);
    int bad5 = now_cv > PSU_HIGH_CV || now_cv < PSU_LOW_CV || (min_cv && min_cv < PSU_LOW_CV);
    for (int i = 4; i < 8 && bad5; i++) out[i] |= 0x80;        // "5.0V"
    for (int i = 14; i < 16 && rk == 0; i++) out[i] |= 0x80;
    for (int i = 21; i < 23 && sys_now >= 0 && sys_now & 1; i++) out[i] |= 0x80;
    for (int i = 28; i < 30 && sys_now >= 0 && sys_now & (SYS_CIA1 | SYS_CIA2); i++) out[i] |= 0x80;
    out[0] = sc('+');                           // ⚠ stat_show keys on '+' in column 1
}
