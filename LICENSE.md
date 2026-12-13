# Licences

Copyright © 2026 Carl Leach.

The DRAMscope Cartridge is free for **private and commercial** use: build it, sell it, change
it. **Changes must be shared under the same terms.** If you modify the design, the firmware or
the documents and distribute the result (boards, kits, programmed cartridges, files), you must
make your modified source available under the same licence. The project uses one licence
written for hardware, one for code and one for documents, all with that rule.

| What | Where | Licence |
|---|---|---|
| Hardware design: schematic, PCB, footprints, order files, light-pipe jig | [`hardware/`](hardware/) | [CERN-OHL-W v2](LICENSES/CERN-OHL-W-2.0.txt) |
| Firmware, the built firmware image and tools | [`firmware/`](firmware/) (except `firmware/third_party/` and `firmware/patches/`, below) | [GPL-3.0-only](LICENSES/GPL-3.0.txt) |
| The patches to DRAMscope | [`firmware/patches/`](firmware/patches/) | GPL-3.0-only for the new code; the DRAMscope code they change stays MIT |
| QR Code generator (Project Nayuki) | [`firmware/third_party/qrcodegen/`](firmware/third_party/qrcodegen/) | MIT; the notice is in its files |
| Manual, documentation and pictures | [`docs/`](docs/), the `*.md` files unless they say otherwise | [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt) |
| Case model, STLs and label | [`case/`](case/) | CC BY-SA 4.0, as an adaptation of Laurence Gonsalves' `c64-cartridge.scad`; see [case/LICENSE.md](case/LICENSE.md) |
| Footprints taken from KiCad's library and embedded in the board file (the passives, D1, Q1, the IC packages and SW1) | [`hardware/dramscope-cart.kicad_pcb`](hardware/dramscope-cart.kicad_pcb) | CC BY-SA 4.0 with the KiCad library exception (KiCad Libraries Team) |

The firmware image (`firmware/dramscope_cart.uf2`) is built from the GPL sources in this
repository, so anyone who distributes it, in a cartridge or as a file, must also offer that
source.

**Not in this repository, with their own licences or owners:**
- DRAMscope itself (MIT, https://github.com/bitbarista/dramscope), which the firmware build
  checks out at a pinned release and embeds.
- The Raspberry Pi Pico SDK (BSD-3-Clause), used to build the firmware.
- The datasheets the design was checked against. They belong to their makers.
- C64 ROMs. None is included: the firmware recognises ROMs by checksum only.

**Why these three.** CERN-OHL-W is the weakly reciprocal CERN licence: changes to this design
must stay open, but the cartridge can be used alongside, or built into, other hardware without
that hardware coming under the licence. GPL-3.0 is stronger for the code: anyone who
distributes the firmware, changed or not, in a cartridge or as a file, must make its complete
source available under GPL-3.0. "Only" means version 3, not any later version the FSF may
publish, so the terms cannot change without the author. CC BY-SA 4.0 is the share-alike
Creative Commons licence, for the documents; the case already has to use it.

Source location (CERN-OHL-W v2, section 4.3.d): https://github.com/bitbarista/dramscope-cart
