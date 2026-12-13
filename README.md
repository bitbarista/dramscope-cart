# DRAMscope Cartridge — a C64 diagnostic cartridge you can build

<div align="center">

![License: hardware](https://img.shields.io/badge/hardware-CERN--OHL--W%202.0-blue)
![License: code](https://img.shields.io/badge/code-GPL--3.0--only-blue)
![License: docs](https://img.shields.io/badge/docs-CC%20BY--SA%204.0-blue)
![Platform](https://img.shields.io/badge/platform-Commodore%2064-4a3aff)
![MCU](https://img.shields.io/badge/MCU-RP2350%20(Pico%202)-0369a1)
![Board](https://img.shields.io/badge/board-Rev%20B-8b5cf6)
<a href="https://ko-fi.com/bitbarista" target="_blank"><img src="https://img.shields.io/badge/Ko--fi-Support%20the%20Project-FF5E5B?logo=ko-fi&logoColor=white" alt="Support on Ko-fi"></a>

</div>

The DRAMscope Cartridge is a dedicated hardware cartridge for
**[DRAMscope](https://github.com/bitbarista/dramscope)**, the Commodore 64 memory tester. Plug it
in, switch on and read the screen. It needs no working RAM, no working KERNAL, no disk and no
keyboard, and no Ultimate II+ or Kung Fu Flash set up beforehand. A Raspberry Pi Pico 2 serves
the program to the C64. The cartridge also checks more of the machine than DRAMscope can on its
own, and it keeps a record of every test.

> **Free for private and commercial use.** The DRAMscope Cartridge is a hobby project, given to
> the community. Build one, sell them, improve them; if you change it, share your changes under
> the same terms (see [Licence](#licence)). If it's useful to you, please consider
> [supporting it on Ko-fi](https://ko-fi.com/bitbarista). It funds the prototypes and test hardware.
>
> **Ordering boards?** Signing up to JLCPCB through [this referral link](https://jlcpcb.com/?from=PBTJYEXOJNFQR) costs you nothing
> extra and earns the project a small credit towards new prototypes.

<div align="center">
  <img src="docs/img/board-revB.png" alt="The Rev B board: a Raspberry Pi Pico 2, three 74LVC245 buffers, a 74HCT00, the reset button and the edge connector" width="480">
  <img src="docs/img/start.png" alt="The start screen: this C64's +5 V, SID, CIA and ROM checks at the top, the last saved test below, and the board prompt" width="480">
</div>

## What it does

Everything DRAMscope does: every byte of RAM the CPU can reach and the colour RAM, with the
failing data bit named and, on the five C64 boards it knows, the chip that likely carries it.
The cartridge adds:

- **The rest of the machine.** It checks the SID, both CIAs (timers, registers and time-of-day
  clocks) and PAL or NTSC, and it recognises the BASIC, KERNAL and character ROMs, including
  JiffyDOS and Dolphin DOS.
- **The keyboard and joysticks.** Press K on the start screen for a keyboard test that lights each
  key, RESTORE and both joystick ports as they are used.
- **The +5 V supply, measured all the time.** A supply running high can destroy a C64. If it
  does, the cartridge stops testing and tells you to switch off.
- **A hang watch.** If the C64 stops part-way through a test, the cartridge notices within about
  20 seconds. It saves where testing was last seen, restarts the C64 and carries on, so a fault
  that crashes the machine overnight is recorded, not lost.
- **A memory of its own.** Every run is saved on the cartridge. At the next switch-on the start
  screen shows what the last session found, and it can show it as a QR code for your phone.
- **No keyboard needed.** The start screen's countdown always ends and testing starts by itself.

The [user manual (PDF)](docs/DRAMscope-Cartridge-Manual.pdf) covers all of it, screen by screen.

## Tested

- **On a real C64.** A Rev B cartridge after 1,134 test runs with no bad bytes, its status line
  reading the supply, ROMs, SID, CIAs and time-of-day clock as OK (photo below).
- **DRAMscope's own test suite** passes on the cartridge's build of DRAMscope, which is the
  published release plus the cartridge patch in `firmware/patches/`. `firmware/build.sh` runs
  it once for each DRAMscope release and patch set, and stops if it fails.
- **Board-level simulation.** The cartridge's firmware was run against a pin-level simulation of
  a C64 250407 board, with faults injected: chips pulled, lines stuck, the supply high or low,
  the reset button, RESTORE and a hung test. The expected result of each case was written
  down before it was run. Two real faults turned up (RESTORE pressed during a test, and the reset
  button on the start screen); both were fixed and the cases rerun. The results are in [docs/TESTING.md](docs/TESTING.md).
- **Reproducible.** The firmware image, the Gerbers and the case STLs in this repository were
  rebuilt from its sources and came out identical (see [docs/TESTING.md](docs/TESTING.md)).

![A Rev B cartridge after 1,134 runs: ALL TESTS PASSED, with the status line +5V 4.9V ROMS OK SID OK CIA OK TOD OK](docs/img/revB-1134-runs.jpg)

What isn't covered yet is in [docs/KNOWN-ISSUES.md](docs/KNOWN-ISSUES.md).

## How it works

- **The bus.** The C64 boots from the cartridge in Ultimax mode, with the cartridge's own reset
  vector. A 74HCT00 decodes ROM reads and holds the mode latch, which switches to 8K mode on
  DRAMscope's first IO1 access. Three 74LVC245A buffers sit between the 5 V bus and the Pico's
  3.3 V pins.
- **Serving with no CPU.** The Pico's PIO samples the address, DMA looks the byte up in SRAM,
  and a PIO drives it onto the bus. The technique comes from Piers Finlayson's
  [One ROM](https://github.com/piersfinlayson/one-rom) (MIT) and is described in
  `firmware/src/cart.pio`.
- **Talking back.** DRAMscope reports by reading addresses in a window of its own ROM. The Pico
  captures those reads, parses them and saves the results to its flash. It also swaps pages into
  the ROM for the start screen, the machine checks and the keyboard test.
- **The program.** The cartridge carries the published DRAMscope release named in
  `firmware/dramscope.pin`, plus `firmware/patches/`. `firmware/build.sh` checks out that
  release, applies the patches and runs DRAMscope's test suite before it builds the firmware.

## Building one

1. **Order the boards** from JLCPCB ([referral link](https://jlcpcb.com/?from=PBTJYEXOJNFQR)) with
   the files in [`hardware/jlcpcb-revb/`](hardware/jlcpcb-revb/). Its
   [ORDERING.md](hardware/jlcpcb-revb/ORDERING.md) lists the settings: gold fingers, ENIG,
   1.6 mm, and the assembly options.
2. **Fit the parts JLCPCB doesn't**: the Raspberry Pi Pico 2, soldered by its castellated edge,
   and the reset button SW1 ([assembly](docs/ASSEMBLY.md)).
3. **Flash the firmware**, [`firmware/dramscope_cart.uf2`](firmware/dramscope_cart.uf2), over USB
   with the cartridge out of the C64 ([usage and updates](docs/USAGE.md)).
4. **Print the case** from [`case/stl/`](case/stl/) (the Rev B top, bottom and reset cap). A
   label to print is in [`case/Label/`](case/Label/).

## What's here

| Folder | What |
|---|---|
| [`hardware/`](hardware/) | KiCad 9 project (schematic, PCB, footprints), the schematic as a PDF, the JLCPCB order files, a jig that positions the Pico for soldering, and a jig for cutting the light pipe |
| [`firmware/`](firmware/) | The Pico 2 firmware source, the patches to DRAMscope, the build script and the built image |
| [`case/`](case/) | The OpenSCAD case model, the Rev B STLs and the label |
| [`docs/`](docs/) | The user manual, [assembly](docs/ASSEMBLY.md), [usage and updates](docs/USAGE.md), [testing](docs/TESTING.md) and [known issues](docs/KNOWN-ISSUES.md) |

The KiCad files were generated by scripts that are not published here. They open and edit in
KiCad as normal.

### Building the firmware from source

Run `firmware/build.sh`. It needs the Raspberry Pi Pico SDK, the Arm GNU toolchain, and a clone of
the [DRAMscope repository](https://github.com/bitbarista/dramscope) (set `DRAMSCOPE_REPO` to its
path) with DRAMscope's own build tools. The output is `firmware/build/dramscope_cart.uf2`.
`picotool info -a` shows the DRAMscope release, the patches and the image checksums it was built
from.
To reproduce the published image byte for byte, set `SOURCE_DATE_EPOCH=$(date -d '2026-11-01 12:00 UTC' +%s)`
first: the Pico SDK stamps the build date into the image.

## Related projects

- [**DRAMscope**](https://github.com/bitbarista/dramscope): the C64 memory tester this cartridge
  carries. It also runs from an Ultimate II+, Kung Fu Flash or other EasyFlash-capable cartridge.
- [**DRAMa Free 64**](https://github.com/bitbarista/drama-free-64): replaces all eight 4164 DRAM
  chips of a C64 with one small FPGA board.
- [**MOSaic**](https://github.com/bitbarista/mosaic): an FPGA replacement for the 6510 CPU.

## Support the project

The DRAMscope Cartridge took months of design work and several rounds of prototype boards. If you
build one, or it found the dead chip in your C64, a coffee on Ko-fi is very welcome:

<a href="https://ko-fi.com/bitbarista" target="_blank"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support on Ko-fi"></a>

New to JLCPCB? Signing up through [this referral link](https://jlcpcb.com/?from=PBTJYEXOJNFQR) also helps: it earns the project
a small credit towards new prototypes, at no cost to you.

## Disclaimer

The DRAMscope Cartridge is a hobby project, provided as is, without warranty of any kind.
Building it, using it and repairing a C64 with its help are at your own risk. The author accepts
no responsibility for damage to your C64, its expansion port, other hardware or data, for
personal injury, or for any other loss.

- **Always switch the C64 off** before plugging the cartridge in or taking it out. The expansion
  port is not designed for live insertion.
- **Never connect USB while the cartridge is in the C64.** USB is for firmware updates only.
- **The diagnosis is guidance, not a guarantee.** The failing data bit is a measurement. The chip
  it names is a suggestion: a dry joint, a worn socket, a broken track, the PLA or the CPU can
  look exactly like a bad RAM chip. Deciding what to replace, and doing the work, is yours.

The full terms are in the licences below.

## Licence

© 2026 Carl Leach. Free for private and commercial use. **Modifications must be shared under the
same terms**: if you distribute a changed design, firmware or document, its source goes with it
under the same licence.

- **Hardware design** (`hardware/`): [CERN-OHL-W v2](LICENSES/CERN-OHL-W-2.0.txt)
- **Firmware and tools** (`firmware/`): [GPL-3.0-only](LICENSES/GPL-3.0.txt)
- **Manual and documentation:** [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt)
- **Case model** (`case/`): CC BY-SA 4.0, as an adaptation of Laurence Gonsalves'
  `c64-cartridge.scad`. See [case/LICENSE.md](case/LICENSE.md).

Third-party code keeps its own licence: DRAMscope (MIT), QR Code generator by Project Nayuki
(MIT, `firmware/third_party/qrcodegen/`) and the Raspberry Pi Pico SDK (BSD-3-Clause, not
included). [LICENSE.md](LICENSE.md) says which licence covers which folder.

*Not affiliated with, or endorsed by, any holder of the Commodore trademarks, or Raspberry Pi Ltd.*
