# Testing

This page is the evidence. The test code itself is not published.

## On hardware

A Rev B cartridge in a real C64, after 1,134 runs: no bad bytes, ALL TESTS PASSED, and the
status line `+5V 4.9V ROMS OK SID OK CIA OK TOD OK`, from DRAMscope 1.9.

![A Rev B cartridge after 1,134 runs](img/revB-1134-runs.jpg)

The reset-button fix below (case 19) was also confirmed on a Rev B cartridge.

## DRAMscope's test suite

The cartridge carries DRAMscope v1.9 plus one patch (`firmware/patches/01-results-log.patch`).
`firmware/build.sh` runs DRAMscope's public test suite on that patched build, and refuses to
build the firmware if it fails. It passed for the image in this repository.

## Board-level simulation

The cartridge's firmware logic was run against a pin-level simulation of a C64 250407 board
(antirez's [c64-hw-simulator](https://github.com/antirez/c64-hw-simulator), which models bwack's
KiCad replica of that board), with the C64 booting DRAMscope from the simulated cartridge.
Faults were injected on named chip pins. **The expected result of every case was written down
before the case was run,** from what the manual claims, not from the code.

### Stuck lines, missing chips and the supply

| Case | Fault | Result |
|---|---|---|
| H | none | Run 1 passed, 0 bad bytes |
| H2 | none, second power-on | The start screen showed the saved session from H |
| 1 | PLA /CASRAM stuck high: no RAM selected | Border white, then red and black alternating, as the manual describes |
| 2 | VA6 stuck low (A6 and A14 lost) | Border white, then purple, no screen: the manual's "screen memory unusable" |
| 3, 4 | KERNAL or BASIC ROM not selected | NOT KNOWN: KERNAL / BASIC; ROMS ?? in the status line; the test still passed |
| 5 | Character ROM pulled | The text is noise; the border colours still report |
| 6 | Colour RAM never written | COLOUR RAM X, "COLOUR RAM BAD - A SEPARATE CHIP. NOT A DRAM." |
| 7 | CIA1 pulled | CIA1 TIMERS FAULT; testing started on its own |
| 8 | CIA2 pulled | CIA2 FAULT on the start screen (case 8s) |
| 9 | SID pulled | SID FAULT; status SID X |
| 10 | A keyboard row stuck low | A KEY READS AS HELD - NOT WAITING; testing started on its own |
| 11a–c | A keyboard column stuck low, keys held | A key still chose a board; SPACE on the stuck column was ignored as a joystick |
| 12 | Supply rises to 5.6 V mid-test | The halt screen: +5V SUPPLY TOO HIGH, testing stopped |
| 13 | Supply 5.6 V from power-on | The halt screen in place of the start screen |
| 14 | Supply 4.6 V | +5V LOW, ABOUT 4.6 V; testing carried on |

### The hang watch, the keyboard test, RESTORE and reset

| Case | Fault | Result |
|---|---|---|
| 15a | D0 shorted to ground for 1 s mid-test | The C64 crashed; the cartridge reset it 20 s later, and the start screen said HUNG: LAST SEEN IN ROW/COLUMN, RUN 1 |
| 16 | none, the start screen | SID OK  CIA1 OK  CIA2 OK  PAL |
| 17a | Keyboard test: a key, then RESTORE | The key lit up; RESTORE counted, no crash |
| 17b | RUN/STOP held in the keyboard test | Back on the start screen, counting down |
| 17c | RESTORE mid-test after the keyboard test | No effect, no reset |
| 18 | RESTORE pressed during a test | Crashed DRAMscope 1.8 (the hang watch caught it and recorded it). Fixed in DRAMscope 1.9: no effect |
| 19a–c | The reset button on the start screen, in the keyboard test, and mid-test | Before the fix, a blank screen in the first two. After it, the start screen in all three (19c was already right) |

The heartbeat DRAMscope sends during a test was measured first, on a healthy board: the longest
gap was 1.9 s, against the hang watch's 20 s.

**Limits of the simulation.** The simulator's CIA has no time-of-day clock, so TOD reads X in
every simulated run and is tested only on hardware. It has no time inside a clock cycle, so the
Pico's bus timing is tested only on hardware too. The runs above are from 2026-10-18 to
2026-11-01; after the last firmware change, cases H, 12, 15a, 16, 17b and 19a–c were rerun.

## Reproducible files

Everything built in this repository was rebuilt from its own sources and compared:

| File | Rebuilt with | Result |
|---|---|---|
| `firmware/dramscope_cart.uf2` (MD5 `3e5b0a1cd4a49995e1c4e554620dd019`) | `firmware/build.sh` (Pico SDK, Arm GNU toolchain 14.2.rel1, DRAMscope v1.9), with `SOURCE_DATE_EPOCH` set to 1 November 2026 | Byte-identical. Without it, only the build date the Pico SDK stamps into the image differs |
| `hardware/jlcpcb-revb/dramscope-cart-revB-gerbers.zip` | KiCad 9.0.8 from `hardware/dramscope-cart.kicad_pcb` | Every Gerber and drill file identical apart from its creation date |
| `case/stl/*.stl`, `hardware/jig/*.stl` | OpenSCAD from the `.scad` files | The same triangles |

## The Pico jig against the board

`hardware/jig/pico-jig.stl` was placed on a 3D export of the board from KiCad 9.0.8, with every
part's 3D model including the Pico, and the two were intersected in OpenSCAD. In place, the jig
and the board share no volume. Moving the jig 0.3 mm forward, back or sideways, or 0.1 mm down
into the board, makes them overlap, so the check would catch a jig that was off. Only SW1 had no
3D model, and the jig does not reach the corner where SW1 sits.
