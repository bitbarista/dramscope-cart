# Ordering Rev B from JLCPCB

The files here are ready for JLCPCB's PCB service, with or without its assembly service. The
Raspberry Pi Pico 2 and the reset button SW1 are not in the BOM: they are fitted by hand
afterwards ([assembly](../../docs/ASSEMBLY.md)).

| File | Upload as |
|---|---|
| [`dramscope-cart-revB-gerbers.zip`](dramscope-cart-revB-gerbers.zip) | the Gerber files (copper, mask, silkscreen, outline, drill) |
| [`bom.csv`](bom.csv) | the bill of materials, with JLC part numbers (assembly only) |
| [`cpl.csv`](cpl.csv) | the placement (CPL) file (assembly only) |

[`SOURCE`](SOURCE) records which board file the order files were made from (by its MD5).

## PCB settings

| Setting | Value |
|---|---|
| Layers | 2 |
| Thickness | 1.6 mm |
| Copper | 1 oz |
| Gold fingers | **Yes**: the edge connector |
| Surface finish | **ENIG**: JLCPCB requires it with gold fingers |
| Bevel on the gold fingers | 30° is optional. It gives the edge a lead-in for the expansion port |

Everything else can stay at the default. JLCPCB reads the board size, layers and track and via
sizes from the zip.

## Assembly settings

| Setting | Value |
|---|---|
| PCB Assembly | on, top side |
| PCBA type | Standard (Economic was not offered for this board) |
| Placements | 13, in 7 BOM lines |

**Check every polarised part in JLCPCB's placement preview before paying.** The CPL angles were
worked out per footprint family, and not every one has been seen in a preview. Pin 1 of each IC
must sit at its pin-1 silkscreen mark, and D1's band at the cathode mark. U2, U3 and U4 are
rotated 180° on the board, so compare each with its own silkscreen, not with its neighbour. If
one is wrong, rotate it in the preview.

## What the files contain

- Board 57.10 × 72.00 mm, 2 layers.
- Surface-mount parts on the top side only: U1 (74HCT00), U2–U4 (74LVC245A), Q1 (MMBT3904),
  D1 (SS14), C1–C4 (100 nF), R1 and R3 (10 k), R2 (2k2).
- Not in the BOM: A1, the Raspberry Pi Pico 2 (soldered by its castellated edge), and SW1, the
  B3F-3152 reset button (through-hole).

Stock changes: check each part is available on the day you order.

New to JLCPCB? Signing up through [this referral link](https://jlcpcb.com/?from=PBTJYEXOJNFQR)
earns the project a small credit towards new prototypes, at no cost to you.
