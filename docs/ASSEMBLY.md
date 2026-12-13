# Assembly

The board is Rev B, 57.10 × 72.00 mm. Every surface-mount part is on the top side. JLCPCB can
fit all of them ([ordering](../hardware/jlcpcb-revb/ORDERING.md)); the Raspberry Pi Pico 2 and the
reset button are always fitted by hand.

## Parts

| Ref | Part | Notes |
|---|---|---|
| U1 | 74HCT00 (SOIC-14) | ROM-read decode and the mode latch |
| U2, U3, U4 | 74LVC245A (SOIC-20W) | Bus buffers, 5 V bus to the Pico's 3.3 V pins. **Rotated 180° on the board** |
| Q1 | MMBT3904 (SOT-23) | Lets the firmware reset the C64 |
| D1 | SS14 (SMA) | Band = cathode, as the silkscreen shows |
| C1–C4 | 100 nF, 0805 | |
| R1, R3 | 10 k, 0805 | |
| R2 | 2k2, 0805 | R2 and R3 differ: read the silkscreen |
| A1 | Raspberry Pi Pico 2, without headers | Must be a Pico **2** (RP2350). Soldered flat by its castellated edge |
| SW1 | Omron B3F-3152 | Through-hole reset button, fitted last |

For the case:

- One M2.6 × 16 countersunk self-tapping screw.
- About 8 mm of 1.75 mm clear filament for the light pipe over the Pico's LED.
- The printed top, bottom and reset cap, and the label.

## Order of work

If you are soldering the surface-mount parts yourself, work lowest parts first:

1. U2, U3, U4 and U1: pin-1 mark to the pin-1 silkscreen. U2–U4 sit rotated 180°, so check each
   against its own silkscreen, not against its neighbour.
2. Q1, then C1–C4, R1, R3 and R2, then D1.
3. **Before the Pico:** with a meter on the bare board, check there is no short from the C64's
   +5 V to GND, or from 3V3 to GND.
4. A1, the Pico 2, flat on its pads with its USB socket at the top end of the board. The Pico
   can slide on its pads until the first joint holds it, so position it with the printed jig,
   [`hardware/jig/pico-jig.stl`](../hardware/jig/): lay the jig over the board with its lips round
   the board edges, drop the Pico into the pocket with the USB socket in the notch, and tack
   pins 1 and 21 through the two windows. Lift the jig off and solder the remaining
   castellations. The jig touches only bare board, so it fits whether the surface-mount parts
   are on or not.
5. SW1 last.

## Firmware

Flash `firmware/dramscope_cart.uf2` over USB with the cartridge **out of the C64**
([usage and updates](USAGE.md)). The Pico's LED stays off while USB is connected: that is the
cartridge's USB safety lock, not a fault.

## Case

The case is in [`case/`](../case/): print the Rev B top, bottom and reset cap from `case/stl/`.
The source is `case/dramscope-case.scad` (OpenSCAD).

- **Light pipe.** Cut a piece of 1.75 mm clear filament with the jig in
  [`hardware/jig/`](../hardware/jig/) (`filament-cut-jig.stl`; it cuts the 7.81 mm the Rev B
  case needs), and push it into the vertical bore in the top half over the Pico's LED. The
  instructions are at the top of `filament-cut-jig.scad`.
- **Reset cap.** It sits on SW1's plunger in the top half's pocket.
- **Screw.** One M2.6 × 16 countersunk self-tapping screw holds the halves together through the
  board's post hole.
- **Label.** Print `case/Label/dramscope-label-54x13.5mm.svg` (or the 600 dpi PNG) and stick it
  into the recess on the top.
