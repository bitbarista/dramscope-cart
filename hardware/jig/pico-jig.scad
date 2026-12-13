// DRAMscope cartridge, Rev B -- Pico 2 positioning jig.
//
// WHY: the Pico 2 is hand-soldered flat by its castellations, so it can slide on its pads
// before the first joint holds it. This holds it where the board puts it, to +-JIG_C.
//
// SHAPE: an L. Every surface-mount part on Rev B sits at board x < 25.2 (KiCad x < 125.2), and
// the band from board y 55.2 to the fingers has no parts across the whole width. So the plate
// covers the Pico's side of the board and that band only. It lies flat on bare board, with a lip
// on all four board edges, and fits with the surface-mount parts and SW1 fitted or not.
//
// USE: board flat on the bench, top up; jig over it, lips round the board edges; drop the Pico
// into the pocket, USB socket into the notch at the board's back edge; hold it flat and tack
// pins 1 and 21 through the two windows (diagonally opposite corners, so it cannot rotate);
// lift the jig off; solder the rest; then re-check pins 1 and 21.
//
// Printed as modelled: the plate's top face on the bed, the lips pointing up. No overhangs.
//
// COORDINATES: board frame, origin at the board's back-left corner (KiCad 100,100), x along
// the 57.10 edge, y towards the fingers (72.00). From hardware/dramscope-cart.kicad_pcb (Rev B):
// Edge.Cuts 100..157.1 x 100..172 (0.5 x 3 mm chamfers at the finger corners); A1 at
// (143.9, 125.55), 0 deg: the Pico runs along y, USB end flush with the back edge, its USB
// socket (8.1 wide on the footprint's F.Fab) 1.3 past it. Pins 1-20 at KiCad x 134.21,
// pins 21-40 at x 153.59; pin 1 at y 101.42, pin 21 at y 149.68 (pad centres, 3.2 x 1.6).
//
// KiCad's y runs DOWN the page (towards the fingers); OpenSCAD's +y runs UP. The features are
// written in the board frame above and MIRRORED in y once (board_frame()), so the model seen
// from +z is the board seen from above, fingers at y 0.
$fn = 48;
BOARD = [57.10, 72.00];
BOARD_T = 1.6;
PICO_C = [43.90, 25.55];            // Pico centre, board frame
// Length measured on a Pico 2, not the datasheet's 51.0: 51.44 at its longest (the panel
// break-off nubs on the ends). Width: datasheet.
PICO = [21.0, 51.44];               // across x, along y (USB at -y, the back edge)
USB_W = 8.1; USB_OUT = 1.3;
JIG_C = 0.15;                       // pocket clearance a side
EDGE_C = 0.15;                      // lip clearance round the board
PLATE_T = 2.0;
LIP_W = 2.0;
// part-free regions (board frame): the Pico's side, and the band in front of U1 and C3
PARTS_X = 25.7;                     // R1's courtyard ends at 25.20, U2-U4's at 24.64
BAND_Y  = 55.2;                     // U1's courtyard ends at 54.62
// tack windows over pins 1-2 (left row, back end) and 21-22 (right row, front end)
WIN_L = 6.0; WIN_D = 4.0;
P1  = [34.21,  1.42];               // pin 1 pad centre
P21 = [53.59, 49.68];               // pin 21 pad centre

// board frame (KiCad, y towards the fingers) -> model frame seen from above (fingers at y 0)
module board_frame() { translate([0, BOARD[1], 0]) mirror([0, 1, 0]) children(); }

module outline() {                  // the plate's footprint, lips included
    o = EDGE_C + LIP_W;
    translate([PARTS_X, -o]) square([BOARD[0] + o - PARTS_X, BOARD[1] + 2*o]);
    translate([-o, BAND_Y]) square([BOARD[0] + 2*o, BOARD[1] + o - BAND_Y]);
}

module plate() {
    difference() {
      board_frame() difference() {
        translate([0, 0, -BOARD_T]) linear_extrude(BOARD_T + PLATE_T) outline();
        // the board
        translate([-EDGE_C, -EDGE_C, -BOARD_T - 1]) cube([BOARD[0] + 2*EDGE_C, BOARD[1] + 2*EDGE_C, BOARD_T + 1]);
        // the Pico pocket, through
        translate([PICO_C[0] - PICO[0]/2 - JIG_C, PICO_C[1] - PICO[1]/2 - JIG_C, -BOARD_T - 1])
            cube([PICO[0] + 2*JIG_C, PICO[1] + 2*JIG_C, BOARD_T + PLATE_T + 2]);
        // the USB socket, past the Pico's back end and the board edge: a notch through the lip
        translate([PICO_C[0] - USB_W/2 - JIG_C, -EDGE_C - LIP_W - 1, -BOARD_T - 1])
            cube([USB_W + 2*JIG_C, EDGE_C + LIP_W + 2, BOARD_T + PLATE_T + 2]);
        // tack window, pins 1-2: outboard of the left pin row
        translate([PICO_C[0] - PICO[0]/2 - WIN_D, P1[1] + 1.27 - WIN_L/2, -1])
            cube([WIN_D + 0.01, WIN_L, PLATE_T + 2]);
        // tack window, pins 21-22: outboard of the right row, stopping short of the board edge
        // so the right lip stays whole (2.7 mm from the Pico's edge to the board's)
        translate([PICO_C[0] + PICO[0]/2 - 0.01, P21[1] - 1.27 - WIN_L/2, -1])
            cube([BOARD[0] - 0.1 - (PICO_C[0] + PICO[0]/2) + 0.01, WIN_L, PLATE_T + 2]);
      }
        // label, in the MODEL frame (not mirrored, or it reads backwards), on the band in front
        // of the parts, reading with the fingers towards you
        translate([BOARD[0]/2, BOARD[1] - 59.3, PLATE_T - 0.6]) linear_extrude(1)
            text("PICO JIG REV B  USB ^", size = 3, halign = "center", valign = "center");
    }
}
// printed face down: flip so the plate's top face is on the bed
rotate([180, 0, 0]) plate();
