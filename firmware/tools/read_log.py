#!/usr/bin/env python3
"""
Print the cartridge's results log.

    Cartridge OUT of the C64, USB in (it opens the BOOTSEL drive), then:
      picotool save -r 0x10300000 0x10400000 log.bin
      python3 firmware/tools/read_log.py log.bin          # what changed
      python3 firmware/tools/read_log.py --all log.bin    # every record

Records are firmware/src/log_core.h's log_record_t: 32 bytes, little-endian. Times are
since that session's POWER-ON: the Pico has a crystal, not a clock of the day.
"""
import struct
import sys

FMT = "<IIHBB13s5sBB"                    # seq ms session type len payload pad reserved check
SIZE = struct.calcsize(FMT)
assert SIZE == 32
# Phase index -> name, as DRAMscope's phstrl table orders them (bit n of the
# "ever failed" field is phase n).
PHASES = ["DATA LINES", "ADDR LINES", "MARCH B", "MARCH LR", "ROW/COLUMN",
          "LOW MEMORY", "OWN MEMORY", "RETENTION", "COLOUR RAM"]


def records(blob):
    out, torn = [], 0
    for off in range(0, len(blob) - SIZE + 1, SIZE):
        raw = blob[off:off + SIZE]
        seq, ms, session, typ, ln, payload, _, _, check = struct.unpack(FMT, raw)
        if seq == 0xFFFFFFFF:
            continue                     # erased
        x = 0
        for b in raw[:-1]:
            x ^= b
        if x != check:
            torn += 1                    # half-written when the power went
            continue
        out.append((seq, ms, session, typ, payload[:ln]))
    return sorted(out), torn


def elapsed(ms):
    s = ms // 1000
    return f"+{s // 3600}h{s % 3600 // 60:02d}m{s % 60:02d}s"


def bits(mask, prefix):
    return ",".join(f"{prefix}{b}" for b in range(7, -1, -1) if mask >> b & 1) or "none"


def describe(typ, p):
    if typ == 1:
        return "DRAMscope started"
    if typ == 9 and len(p) == 4:          # written by the Pico: no heartbeat (the hang watch)
        ph = PHASES[p[0]] if p[0] < len(PHASES) else f"phase {p[0]}"
        return (f"HUNG: last seen in {ph}, run {(p[1] | p[2] << 8) + 1}"
                + ("; the cartridge reset the C64" if p[3] else ""))
    if typ == 8 and len(p) == 2:          # written by the Pico: a key on the start screen
        return f"start screen: session {p[0] | p[1] << 8} REVIEWED (a key was pressed while it was shown)"
    if typ == 2 and len(p) == 5:
        return (f"FIRST FAULT: bad byte at ${p[0] | p[1] << 8:04X}, bits {bits(p[2], 'D')}, "
                f"during run {(p[3] | p[4] << 8) + 1}")
    if typ == 4 and len(p) == 7:
        a = p[0] | p[1] << 8
        where = (f"at ${a:04X}, bits {bits(p[2], 'D')}" if a != 0xFFFF else
                 "address not recorded (LOW MEMORY or OWN MEMORY test)")
        return (f"NEW bad byte {where}, {p[3] | p[4] << 8} in total, "
                f"during run {(p[5] | p[6] << 8) + 1}")
    if typ == 3 and len(p) == 13:
        runs, errs = p[0] | p[1] << 8, p[2] | p[3] << 8
        line = f"run {runs}: {errs} bad bytes"
        if errs:
            line += f", first at ${p[4] | p[5] << 8:04X}, bits {bits(p[6], 'D')}"
        if p[7]:
            line += f"; DATA LINES {bits(p[7], 'D')}"
        lines = p[8] | p[9] << 8          # A7..A0, then A15..A8
        if lines:
            line += "; ADDRESS LINES " + ",".join(
                f"A{b}" for b in range(15, -1, -1) if lines >> b & 1)
        failed = p[10] | p[11] << 8
        if failed:
            line += "; failed so far: " + ", ".join(
                PHASES[b] for b in range(len(PHASES)) if failed >> b & 1)
        if p[12]:
            line += "; COLOUR RAM BAD"
        return line
    return f"unknown record type {typ}, {p.hex()}"


def state(p):
    """What a RUN record says, without the run number: two runs that agree on this
    had nothing new happen between them."""
    return p[2:]


def summary(recs):
    """Each session: when it started, every fault event, and runs that changed
    nothing folded into one line."""
    by_session = {}
    for r in recs:
        by_session.setdefault(r[2], []).append(r)
    for sess, rs in by_session.items():
        print(f"session {sess}")
        quiet, prev, last_run, seen = [], None, None, set()
        def fold():
            if quiet:
                a, b = quiet[0], quiet[-1]
                what = "no faults" if prev is None or not (prev[0] | prev[1] << 8) else "nothing new"
                span = f"run {a}" if a == b else f"runs {a}-{b}"
                print(f"  {'':>14}  {span}: {what}")
                quiet.clear()
        for seq, ms, _, typ, p in rs:
            if typ == 3 and len(p) == 13:
                last_run = (ms, p)
                if prev is not None and state(p) == prev or prev is None and not any(p[2:]):
                    quiet.append(p[0] | p[1] << 8)
                    prev = state(p)
                    continue
                fold()
                prev = state(p)
            else:
                fold()
            line = describe(typ, p)
            if typ in (2, 4) and len(p) >= 2:
                a = p[0] | p[1] << 8
                # ⚠ DRAMscope's "bad bytes" counts failed READS: one bad cell caught
                # by several march elements counts several times. Say so.
                if typ == 4 and a in seen:
                    line = line.replace(f"NEW bad byte at ${a:04X}", f"${a:04X} failed AGAIN")
                if a != 0xFFFF:
                    seen.add(a)
            print(f"  {elapsed(ms):>14}  {line}")
        fold()
        if last_run:
            ms, p = last_run
            print(f"  {'':>14}  ended after run {p[0] | p[1] << 8}, {elapsed(ms)[1:]}: "
                  + describe(3, p).split(": ", 1)[1])


def main():
    every = "--all" in sys.argv[1:]
    blob = open([a for a in sys.argv[1:] if a != "--all"][0], "rb").read()
    recs, torn = records(blob)
    if not recs:
        print("no records")
    if not every:
        summary(recs)
    session = None
    for seq, ms, sess, typ, payload in (recs if every else []):
        if sess != session:
            session = sess
            print(f"session {sess}")
        print(f"  {elapsed(ms):>14}  {describe(typ, payload)}")
    if torn:
        print(f"({torn} half-written record(s) skipped -- power lost mid-write)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
