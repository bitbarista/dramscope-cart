#!/usr/bin/env python3
"""Known C64 ROM versions -> src/rom_table.h: CHECKSUMS ONLY, never ROM data.
    python3 tools/rom_table.py [--verify] [ROM_DIR]     (default: VICE's ~/.local/share/vice/C64)
--verify: also recompute the sums kept below from the ROM collection in $ROM_COLLECTION.
The sum is what rom_sums (the 6502, cart patch) computes: every byte added into 16 bits, and
every byte XORed into 8. ⚠ Add a version by adding its image to the list -- the name is what
the start screen prints, so it must be the part number on the chip."""
import hashlib, os, pathlib, sys, urllib.request
VERIFY = "--verify" in sys.argv
args = [a for a in sys.argv[1:] if a != "--verify"]
D = pathlib.Path(args[0]) if args else pathlib.Path.home() / ".local/share/vice/C64"
# The author's ROM collection (2026-10-18) -- needed only for --verify. Point ROM_COLLECTION at yours.
U = pathlib.Path(os.environ.get("ROM_COLLECTION", "ROMs"))
# kind (0 BASIC, 1 KERNAL, 2 CHAR), file, the name to print. ⚠ A KERNAL's name is printed on its
# own after "ROMS OK: BASIC, CHAR, " -- 16 characters at most, or the line passes column 38.
KNOWN = [
    (0, D / "basic-901226-01.bin", "901226-01"),
    (1, D / "kernal-901227-03.bin", "KERNAL 901227-03"),
    (2, D / "chargen-901225-01.bin", "901225-01"),
]
SIZE = {0: 8192, 1: 8192, 2: 4096}

# THE ORIGINAL COMMODORE ROMS (Carl, 2026-10-18: "fix KERNALs not known for original kernals"),
# from zimmers.net -- fetched into firmware/build/roms (git-ignored: ROM DATA IS NEVER COMMITTED),
# each checked against its md5 before use. A 16 KB chip is two halves: BASIC at $A000, KERNAL at
# $E000 -- what rom_sums reads. Names are the part number on the chip (zimmers' README / index).
ZIM = "https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c64/"
ZCACHE = pathlib.Path(__file__).resolve().parents[1] / "build" / "roms"
ZIMMERS = [  # kind, file, offset, md5 of the whole file, name
    (1, "kernal.901227-01.bin", 0, "1ae0ea224f2b291dafa2c20b990bb7d4", "KERNAL 901227-01"),   # the first C64s
    (1, "kernal.901227-02.bin", 0, "7360b296d64e18b88f6cf52289fd99a1", "KERNAL 901227-02"),   # "the second most widely spread"
    (1, "kernal.4064.901246-01.bin", 0, "da92801e3a03b005b746a4dd0b639c7c", "KERNAL 901246-01"),  # 4064 / PET64 / Educator 64
    (1, "kernal.sx.251104-04.bin", 0, "187b8c713b51931e070872bd390b472a", "KERNAL 251104-04"),  # SX-64
    (1, "kernal.906145-02.bin", 0, "479553fd53346ec84054f0b1c6237397", "KERNAL 906145-02"),     # Japanese C64
    (1, "kernal.325017.swedish-02.bin", 0, "b3f80a9d41512ccd0a4288f581385103", "KERNAL 325017-02"),  # Swedish keyboard
    (1, "kernal.901227-03-DK.bin", 0, "e4aa56240fe13d8ad8d7d1dc8fec2395", "901227-03 DANISH"),  # Danish keyboard
    # C64GS: BASIC differs from 901226-01 (30 unused bytes $00, not $AA), KERNAL modified from -03
    (0, "64gs.390852-01.bin", 0, "049e657afafbdd802e8c6a4f88f3d730", "390852-01"),
    (1, "64gs.390852-01.bin", 8192, "049e657afafbdd802e8c6a4f88f3d730", "KERNAL 390852-01"),
    # C64C's 251913-01: byte-identical halves to 901226-01 and 901227-03 -- listed so the table says
    # so (the generator reports them as the same sums)
    (0, "64c.251913-01.bin", 0, "8c37b056c00a44c0725508b8cedbbefb", "251913-01"),
    (1, "64c.251913-01.bin", 8192, "8c37b056c00a44c0725508b8cedbbefb", "KERNAL 251913-01"),
    (2, "characters.325018-02.bin", 0, "7a1906cd3993ad17a0a0b2b68da9c114", "325018-02"),       # Swedish
    (2, "characters.325056-03.bin", 0, "81a1a8e6e334caeadd1b8468bb7728d3", "325056-03"),       # Spanish C64C
    (2, "characters.906143-02.bin", 0, "cf32a93c0a693ed359a4f483ef6db53d", "906143-02"),       # Japanese
    (2, "characters.901225-01-DK.bin", 0, "b3ad62b41b5f919fc56c3a40e636ec29", "901225-01 DK"),  # Danish
    # LEFT OUT: kernal.swedish-03.C2D007 (named Swedish, described Danish, no part number);
    # kernal/characters.turkish ("Teleteknik", not Commodore's); the Croatian pair (uploader's
    # own, no source); kernal-sx-64-ieee ("strange"); kernal.c64-scand / sx64-scand (matrix
    # labels, no part number); kernal.sx.ISI-AZ-001 (a modified keyboard map).
]


def zimmers(f, md5):
    path = ZCACHE / f
    if not path.exists():
        ZCACHE.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(ZIM + f, timeout=60) as r:
            path.write_bytes(r.read())
    b = path.read_bytes()
    if hashlib.md5(b).hexdigest() != md5:
        sys.exit(f"{f}: md5 {hashlib.md5(b).hexdigest()} is not the one recorded ({md5})")
    return b


# PUBLISHED, NOT COMMODORE'S: sums KEPT HERE, because the images are licensed (JiffyDOS) or live
# only on Carl's drive. Each was computed from the file named, 2026-10-18, and checked again with
# --verify the same day (all eight equal). --verify only checks: the table it writes is the same either
# way, so a regeneration without the drive (log_pipeline.sh) changes nothing.
# JiffyDOS 6.01 -- the retail images (CMD / Retro Innovations), from Carl's set. Dolphin DOS
# (freeware) -- each BYTE-IDENTICAL to the C64.org wiki's archive Kernal_ROM_all_rr.c64.org_2021-02.rar
# (ar.c64.org/wiki/DolphinDOS), names from its labels. LEFT OUT: Carl's own builds (JiffyDOS custom
# boot, his two JiffyDolphins); dolphindos2 and dd2 (not in the archive -- source unverified).
KEPT = [  # kind, sum, xor, name, file on Carl's drive
    (1, 0xA9E5, 0x7D, "JIFFYDOS 6.01", "JiffyDOS-full/JiffyDOS_C64.bin"),
    (1, 0xA9CD, 0x7F, "JIFFYDOS SX-64", "JiffyDOS-full/JiffyDOS_SX-64.bin"),
    (1, 0xAD19, 0x51, "DOLPHIN DOS 1.0", "Dolphin_DOS/kernal-10-mager.rom"),
    (1, 0xC20F, 0x89, "DOLPHIN 2.0-1", "Dolphin_DOS/kernal-20-1.rom"),
    (1, 0xC37B, 0x57, "DOLPHIN 2.0-1AU", "Dolphin_DOS/kernal-20-1_AU.rom"),
    (1, 0xC2EE, 0xDE, "DOLPHIN 2.0-2", "Dolphin_DOS/kernal-20-2.rom"),
    (1, 0xC50C, 0x9A, "DOLPHIN 2.0-3", "Dolphin_DOS/kernal-20-3.rom"),
    (1, 0xC30B, 0x41, "DOLPHIN DOS 3.0", "Dolphin_DOS/kernal-30.rom"),
]
def sums(b):
    x = 0
    for v in b: x ^= v
    return sum(b) & 0xFFFF, x
# BY RECIPE, not by file -- the image holds licensed JiffyDOS code, so only its sums are kept:
# kind, sum, xor, name, how it was made. JiffyDolphin is a PATCH (LogicDeLuxe, CSDb release 137938,
# "jiffy_dolphin_sd2iec_patch_v1.1.zip", 2015-05-31: bsdiff, BSDIFF40) applied to the RETAIL
# JiffyDOS 6.01 C64 KERNAL -- so everyone who applies it gets these bytes. Made 2026-10-18 with
# Python bsdiff4 on Carl's retail JiffyDOS_C64.bin; output checked: KERNAL vectors and JiffyDOS text.
BY_RECIPE = [
    (1, 0x710F, 0x01, "JIFFYDOLPHIN 1.1", "jiffy_dolphin_sd2iec_patch v1.1 on JiffyDOS 6.01"),
]
def sources():
    for kind, f, name in KNOWN:
        yield kind, pathlib.Path(f).read_bytes(), name, pathlib.Path(f).name
    for kind, f, off, md5, name in ZIMMERS:
        yield kind, zimmers(f, md5)[off:off + SIZE[kind]], name, f + (f" @{off}" if off else "")
rows, seen = [], {}
for kind, b, name, f in sources():
    assert len(b) == SIZE[kind], f
    s, x = sums(b)
    if (kind, s, x) in seen:
        # ⚠ A COLLISION: a different image, the same 16-bit sum and XOR (found 2026-10-18:
        # dolphindos2/kernal.rom vs Dolphin_DOS/kernal-20-2.rom -- byte changes that cancel).
        # The sums cannot tell them apart, so it reads as the first; said here, never dropped.
        print(f"  ⚠ {f} ({name}) has the same sums as {seen[(kind, s, x)]}: reads as it")
        rows.append(f'    // {f} ({name}): SAME SUMS as {seen[(kind, s, x)]} -- reads as it')
        continue
    seen[(kind, s, x)] = name
    assert kind != 1 or len(name) <= 16, name
    rows.append(f'    {{{kind}, 0x{s:04X}, 0x{x:02X}, "{name}"}},   // {f}')
for kind, s, x, name, f in KEPT:
    if VERIFY:
        assert sums((U / f).read_bytes()) == (s, x), f"{f}: the sums kept here are wrong"
    assert (kind, s, x) not in seen, f"{name} collides with {seen[(kind, s, x)]}"
    seen[(kind, s, x)] = name
    rows.append(f'    {{{kind}, 0x{s:04X}, 0x{x:02X}, "{name}"}},   // {f}')
for kind, s_, x_, name, how in BY_RECIPE:
    assert (kind, s_, x_) not in seen, f"{name} collides with {seen[(kind, s_, x_)]}"
    seen[(kind, s_, x_)] = name
    rows.append(f'    {{{kind}, 0x{s_:04X}, 0x{x_:02X}, "{name}"}},   // by recipe: {how}')
out = pathlib.Path(__file__).resolve().parents[1] / "src" / "rom_table.h"
out.write_text("// GENERATED by tools/rom_table.py -- checksums of known C64 ROMs, no ROM data.\n"
               "#pragma once\n#include <stdint.h>\n"
               "typedef struct { uint8_t kind; uint16_t sum; uint8_t xr; const char *name; } rom_known_t;\n"
               "static const rom_known_t ROM_KNOWN[] = {\n" + "\n".join(rows) + "\n};\n")
print(f"  rom_table.h: {len(seen)} known ROMs")
