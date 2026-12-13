// DRAMscope cartridge -- cutting jig for the light pipe (1.75 mm clear PETG filament).
//
// The jig follows the case's light pipe: lp_len() and lp_tilt() come from case/dramscope-case.scad by
// `use`, and both ends are cut HORIZONTAL in the case (the bottom flat over the LED, the top flush with
// the case), so each cut is at lp_tilt() to the strand and the two are PARALLEL.
//   * Rev B (this branch): the pipe is VERTICAL, so the cuts are square and the piece is 7.81 mm.
//   * Rev A: the pipe leant back at 55 deg -- angled cuts, 9.53 mm on the centreline. Render this file
//     against Rev A's case for those.
//
// The blade is GUIDED BEFORE IT CUTS (Carl, 2026-10-24: the strand used to lie at the top face, so the
// blade met it as it entered the slot, with nothing to square it). Only a GUIDE BLOCK either side of the
// slot is tall: the slot runs from its top down past the strand, so the blade is GUIDE deep between the
// slot's walls before it touches the strand -- a 0.2 blade in the 0.5 slot is held within
// atan(0.3 / GUIDE) = +-1.4 deg of upright, at 6 mm. Everywhere else the jig is low and the strand stands
// PROUD of its groove, so a finger can press it down and push it to the stop. The groove stays open at
// the top through the guide block, so the strand drops in from above along its whole length.
//
// USE (blade 0.2 mm, in a 0.5 mm slot -- any blade: the slot crosses the whole block):
//   1. Lay the filament in the groove from the FEED end, through the guide block, past the slot. Press it
//      down beside the guide block, put the blade in the slot and cut down to the floor: this makes the
//      first end. Throw the offcut away.
//   2. Slide the strand on until its new end sits flat on the STOP (angled cuts: WITHOUT ROLLING IT).
//   3. Cut again, KEEPING THE BLADE AGAINST THE SLOT FACE NEAREST THE STOP: that face is
//      lp_len() from the stop, and the kerf comes off the stock, not the piece.
//   4. Lift the piece out past the guide block (or turn the jig over). Repeat 2-3 for the next one.
//   In the case, the top end lies flush (angled cuts: turn the piece until it does); the bottom end is
//   then flat over the LED, LP_TIP_Z - LP_LED_TOP = 1.5 mm above it (clear of it as the top half slides on).
//
// Printed as modelled (flat, top up): the slot, the groove and the stop are vertical walls, no overhangs.
use <../../case/dramscope-case.scad>

$fn = 48;
L = lp_len();
CUT = 90 - lp_tilt();       // the cut plane, turned this far from square to the strand
FIL = 1.75;
GROOVE_W = 2.0;             // 1.75 filament; FDM grooves print narrow
GROOVE_D = 1.4;             // the low parts: the strand stands 0.35 proud, under a fingertip
SLOT_W = 0.5;               // 0.2 blade; slots under ~0.5 close up on a 0.4 nozzle
GUIDE = 6;                  // the blade's depth in the slot before it reaches the strand
CHEEK = 4;                  // the guide block's thickness either side of the slot (square to it)
UNDER = 0.5;                // the slot runs on below the groove's floor, so the blade cuts right through
BASE = 3;                   // solid under the slot: the slot crosses the whole width, so this holds the
                            // two ends together
FLOOR = BASE + UNDER;       // the groove's floor
LOW = FLOOR + GROOVE_D;     // the low top face, 4.9
H = FLOOR + FIL + GUIDE;    // the guide block's top, 11.25
W = 22;                     // across the groove
FEED = 18;                  // groove before the slot
AFTER = 12;                 // block past the stop (10 left the angled guide block's corner at the L label)

// a vertical half-space bounded by the plane through (x, 0) turned CUT from square, on +x side
module beyond(x) {
    translate([x, 0, -1]) rotate([0, 0, CUT]) translate([0, -50, 0]) cube([100, 100, H + 2]);
}
module jig() {
    difference() {
        union() {
            translate([-FEED, -W/2, 0]) cube([FEED + L + AFTER, W, LOW]);
            // the guide block, straddling the slot and turned with it; trimmed to the body
            intersection() {
                rotate([0, 0, CUT]) translate([-SLOT_W - CHEEK, -50, 0]) cube([2*CHEEK + SLOT_W, 100, H]);
                translate([-FEED, -W/2, 0]) cube([FEED + L + AFTER, W, H]);
            }
        }
        // the groove, open at the top (through the guide block too) and at the FEED end, to the stop
        difference() {
            translate([-FEED - 1, -GROOVE_W/2, FLOOR]) cube([FEED + L + 20, GROOVE_W, H]);
            beyond(L);
        }
        // the blade slot: its +x face passes through x = 0 on the groove's centreline
        rotate([0, 0, CUT]) translate([-SLOT_W, -50, BASE]) cube([SLOT_W, 100, H]);
        // labels, on the low face, on the sides the turned guide block leans away from
        translate([-FEED/2 - 3, -(W/2 - 3.5), LOW - 0.6]) linear_extrude(1)
            text("FEED", size = 2.6, halign = "center", valign = "center");
        for (t = [["STOP", W/2 - 3.5], [str("L ", round(L * 100) / 100), -(W/2 - 3.5)]])
            translate([L + AFTER/2 + 1, t[1], LOW - 0.6]) linear_extrude(1)
                text(t[0], size = 2.6, halign = "center", valign = "center");
    }
}
jig();
