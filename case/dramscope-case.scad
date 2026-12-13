// Copyright ©2016 Laurence Gonsalves <laurence@xenomachina.com>
//
// Code licensed under the Creative Commons - Attribution - Share Alike license.
//
// MODIFIED for the DRAMscope cartridge, 2026, by Carl Leach -- this adapted file is
// also licensed CC BY-SA 4.0 (https://creativecommons.org/licenses/by-sa/4.0/).
// Changes from the original: parameter defaults set for the DRAMscope PCB
// (PCB_length, post_y, post_diameter); a USB plug slot added in the right-hand side
// wall (usb_slot and USB_SLOT_* below, and one subtraction in cart()); the top-end corner
// radius made equal to the side-edge radius (END_R = EDGE_R, with round_cylinder() made to
// handle that case); the debossed stripes kept on the SIDES only, not the front and back
// faces (stripes()); side and end walls thickened to SIDE_SKIN and the interlock
// tongue moved (LIP_OUT, LIP_W) so the stripes never undercut the lip; shell() replaced with an FDM-friendly version for printing each half
// outer face down -- 45 deg chamfers instead of radii on the face edges, vertical corners
// still radiused (see shell()); the label recess moved to where it is visible when plugged
// in (LABEL_Y0); side stripes off by default (side_stripes) and raised ribbed finger grips
// added (grips()); the halves slide-lock on hooked rails (rail_*), the interlock ring
// starting at them (RING_Y0); screw sized for M2.6 x 16 with a 90 deg countersink; a
// mouth-corner test piece (part = test_top / test_bottom); a light-pipe guide over the
// Pico's LED for a piece of 1.75 mm clear filament (lightpipe_*, test piece test_lightpipe).
// Nothing else.

// TODO: Fix port so it's smooth
// TODO: improve screw holes
// TODO: add heat set insert support
// TODO: add parametric hole support
// TODO: add side-bulge support (eg: REU)
// TODO: add top-bulge support (eg: 1541 Ultimate)

// Which part do you want to see? Note that Customizer's preview may time out if you choose "both".
part = "top"; // [top:Top,bottom:Bottom,both:Both,test_top:Test corner top,test_bottom:Test corner bottom,test_lightpipe:Test light pipe (top),reset_cap:Reset button cap]

/* [Appearance] */
// Would you like debossed stripes?
debossed_stripes = 1; // [1:Yes, 0:No]  DRAMscope: keeps the LABEL recess; side stripes are separate
// DRAMscope: the Commodore side stripes. Off: the raised ribbed grips replace them.
side_stripes = 0; // [1:Yes, 0:No]
// DRAMscope: raised, dished, ribbed finger grips on both sides near the top end.
side_grips = 1; // [1:Yes, 0:No]

// Would you like a hole punched out for the label?
label_hole = 0; // [1:Yes, 0:No]

// Add feet to support the back end of the cartridge? These are useful for longer or heavier cartridges.
add_feet = 0; // [1:Yes, 0:No]

/* [Internals] */
// Length of PCB (including edge connector). Adjusting this also ajusts the overall length of the case accordingly. Defaults to length used by standard Commodore cartridges.
PCB_length = 72.0; // [50: 200]  DRAMscope: finger edge to the board's far edge (Rev B; Rev A 62.47)

// Distance between edge connector and *center* of post + screw-hole. Defaults to correct distance for standard Commodore cartridges.
post_y = 40.1; // [20.00: 180.00]  DRAMscope: the PCB's post hole, on the centreline (Rev B, gen_pcb.py POST_FROM_EDGE; Rev A 43.09)

// Size of the post hole in PCB. Use 0 to remove post and screw-hole entirely.
post_diameter = 5.0; // [0 : 15]  DRAMscope: PCB hole 5.0 mm (the pin comes out 4.8, PIN_CLR)

/* [DRAMscope USB slot] */
// Cut a slot in the right-hand side wall for a micro-USB plug, moulding included?
usb_slot = 0; // [1:Yes, 0:No]  Rev A only: Rev B's USB is at the top END (usb_end below)
// Slot centre, measured along the case from the edge connector (finger edge).
USB_SLOT_Y = 25.69;
// Slot centre height above the PCB's top face (estimate: Pico 1.0 + solder + half the socket).
USB_SLOT_Z = 2.4;
// Slot size for the plug's moulding: along the case, and vertically. SIZE FROM THE REAL CABLE.
USB_SLOT_LEN = 12;
USB_SLOT_H = 8.5;
USB_SLOT_R = 1;

/* [DRAMscope Rev B: USB and reset through the END wall] */
// Rev B (2026-10-15): the Pico lies lengthwise, USB at the top end, so the plug goes in with the
// cartridge still in the C64. Socket centre x = the Pico's centre (gen_pcb.py: 15.35 right of the
// centreline); its face is 1.8 mm proud of the board (USB_PROUD), i.e. 1.1 mm into the end wall.
usb_end = 1; // [1:Yes, 0:No]
USB_END_X = 15.35;
// Same moulding-sized opening as Rev A's side slot. SIZE FROM THE REAL CABLE.
USB_END_W = 12;
USB_END_H = 8.5;
// SW1 (Omron B3F-3152, right angle): plunger 2.4 x 2.4, centre x = gen_pcb.py SW1_X + 2.25 = 22.8
// left of the centreline; centre 3.5 above the board (Omron B3F drawing, side-operated projected
// type -- READ FROM A DRAWING: check a real switch). Its tip stops RESET_TIP past the board edge
// (gen_pcb.py SW1_TIP) and is pressed by a printed CAP (part = "reset_cap"; Carl: the reset is used
// a lot, so "readily pressable"). Along the case axis, from the board edge:
//   inner wall face +0.7 | cap inner face +1.7 (0.2 clear of the tip) | flange +1.7..+2.7 in a
//   pocket in the wall | shoulder +2.7 | shaft through the wall to the outer face +4.5 | head 2 proud
// All of it is above the case split (flange flat-bottomed at z 0.4), so only the TOP half changes,
// and with the top half lowered 2.5 mm back (slide-lock fit) the cap clears the tip by 2.7.
// Fit: drop the cap into the top half's pocket (top half upside down), then fit the top half.
// Stroke: 0.2 slack + 0.25 switch travel.
reset_hole = 1; // [1:Yes, 0:No]
RESET_X = -22.8;
RESET_Z = 3.5;
RESET_TIP = 1.5;                     // = gen_pcb.py SW1_TIP
RESET_SLACK = 0.2;
RESET_FLANGE_D = 8.0;
RESET_FLANGE_T = 1.0;
RESET_SHAFT_D = 6.0;
RESET_HEAD = 2.0;                    // proud of the end face
RESET_CLR = 0.2;                     // radial, FDM
RESET_FLAT_Z = 0.4;                  // flange flat, above the split (z 0)

/* [Hidden] */

$fs=1.2;
$fa=10;
EPSILON = 1/128;

ORIGINAL_PCB_LEN = 84;
ORIGINAL_POST_Y = 43.36;
ORIGINAL_POST_DIA = 5;

// Good values for Gyruss (Parker Brothers) cart:
// post_y = 21.67
// PCB_length = 64;
// post_diameter = 9

module frustum(x, y, z, x2, y2) {
    linear_extrude(height=z, scale=[x2/x, y2/y]) {
        square([x, y], center=true);
    }
}

module torus(r1, r2) {
    rotate_extrude(convexity = 10)
    translate([r2 + r1, 0, 0])
    circle(r=r2);
}

module round_cylinder(fillet, r, h) {
    // DRAMscope: when r == fillet (END_R == EDGE_R) the original's torus gets a negative
    // radius. The shape is then a rod with spherical ends -- every edge and corner at r.
    if (r - 2*fillet <= 0) {
        hull() {
            translate([0,0,fillet]) sphere(r=fillet);
            translate([0,0,h-fillet]) sphere(r=fillet);
        }
    } else {
    for(z=[fillet, h-fillet])
        translate([0,0,z])
            torus(r-2*fillet, fillet);
    cylinder(r=r-fillet, h);
    translate([0,0,fillet]) cylinder(r=r, h=h-2*fillet);
    }
}

module partition() {
    union() {
        difference(){
            children(0);
            children(1);
        }
        intersection(){
            children(1);
            children(2);
        }
    }
}

// DRAMscope: standard hardware -- M2.6 x 16 countersunk self-tapping (Carl, 2026-10-11: the standard
// size; BOM). Head 4.1 measured; shank 2.6 in the 2.8 clearance; the 2.1 pilot (~0.8 d,
// usual for thermoplastics [A]) is the one figure the first screwed print must confirm.
// Clearance 2.8 (was 2.5: no clearance at all for 2.5 mm), pilot 2.1 in the top post,
// a true 90 deg countersink to 4.4 for the 4.1 mm head -- MEASURED by Carl on the M2.6 x 16
// screws, 2026-10-11 (was 5.0 for an assumed 4.7; the original worked out at ~72 deg). The pilot runs to 2 mm short of the top face, so a 16 mm screw seated flush
// threads ~6 mm into the top post. The PCB pin is 4.5 mm: 0.85 mm wall round 2.8.
HOLE_DEPTH = 18;
COUNTERSINK_DIAMETER = 4.4;
COUNTERSINK_TOP_DEPTH = .5;
SCREW_HEAD_DIAMETER = 4.1;
SCREW_OUTER_DIAMETER = 2.8;
SCREW_INNER_DIAMETER = 2.1;
SCREW_HEAD_HEIGHT = (SCREW_HEAD_DIAMETER - SCREW_OUTER_DIAMETER) / 2;   // = 90 deg included

PCB_WIDTH = 57.3;        // DRAMscope (Carl, 2026-10-24: the board rattled): the Rev B board's 57.1 + 0.1 a side.
                         // It sets the board's slot through the connector wall, which locates the board's front.
                         // Was the standard 58.12, 0.5 mm a side of play for this board. The C64's connector
                         // enters a separate, larger opening (CONNECTOR_MIN_WIDTH), unchanged

CART_DEPTH = 20;
CART_WIDTH = 68.38;
CART_LENGTH = PCB_length + 4.5;

PCB_THICKNESS = 1.6;     // DRAMscope: the Rev B board's (KiCad thickness 1.6); was 0.062 in, 1.5748
SKIN = 2;
EDGE_R = 2.4;
END_R = EDGE_R;   // DRAMscope: was 6 -- the top-end corners now match the side edges

COUNTERSINK_HEIGHT = (COUNTERSINK_DIAMETER - SCREW_OUTER_DIAMETER) / (SCREW_HEAD_DIAMETER - SCREW_OUTER_DIAMETER) * SCREW_HEAD_HEIGHT;

module hole() {
    $fn = 36;
    translate([0, 0, -CART_DEPTH/2])
    union() {
        cylinder(r=COUNTERSINK_DIAMETER/2, h=COUNTERSINK_TOP_DEPTH);
        translate([0, 0, COUNTERSINK_TOP_DEPTH]) {
            cylinder(r1=COUNTERSINK_DIAMETER/2, r2=SCREW_OUTER_DIAMETER/2, h=COUNTERSINK_HEIGHT);
        }
        cylinder(r=SCREW_OUTER_DIAMETER/2, h=CART_DEPTH/2);
        cylinder(r=SCREW_INNER_DIAMETER/2, h=HOLE_DEPTH);
    }
}

POST_HEIGHT = CART_DEPTH - 2*SKIN;
LEDGE_DIAMETER = post_diameter + 1;
POST_FILLET_R = EDGE_R * 2;
POST_FLEX_GAP = .2;
// DRAMscope (Carl, 2026-10-24: the board rattled): the pin was the hole less 0.5, and with OpenSCAD's
// default facets it printed 12-sided, Ø4.35 across the flats in the board's Ø5.0 hole; the gap above
// the board left the top post 0.1 clear of it. Nothing held the board. Now the pin is the hole less
// 2*PIN_CLR and round, and the gap is all BELOW the board's top face, so the top post lands on the
// board and the screw clamps it against the bottom post's shoulder.
PIN_CLR = 0.1;

module post() {
    $fn = 36;
    difference() {
    translate([0,0,-POST_HEIGHT/2])
    union() {
        cylinder(r=LEDGE_DIAMETER/2, h=POST_HEIGHT);

        // fillet top and bottom
        for(i=[0,1])
            rotate([0,180*i,0])
            translate([0,0,-POST_HEIGHT*i])
            difference() {
                cylinder(r=LEDGE_DIAMETER/2 + POST_FILLET_R, h=POST_FILLET_R);
                translate([0,0,POST_FILLET_R]) torus(LEDGE_DIAMETER/2, POST_FILLET_R);
            }
    }
    // This gap helps keep the PCB snug -- DRAMscope: all of it below z 0 (the board's top face), so
    // the top post's end is ON the board; the pin's top is POST_FLEX_GAP under it
    translate([0, 0, -POST_FLEX_GAP/2]) cube([
         LEDGE_DIAMETER + 2*POST_FILLET_R,
         LEDGE_DIAMETER + 2*POST_FILLET_R,
         POST_FLEX_GAP], center=true);
    }
}

module pcb() {
    difference() {
        translate([-PCB_WIDTH / 2, 0, -PCB_THICKNESS])
            cube([PCB_WIDTH, PCB_length, PCB_THICKNESS]);
        if (post_diameter > 0) {
            translate([0, post_y, -PCB_THICKNESS-EPSILON])
                // DRAMscope: PIN_CLR each side (was .25), and round ($fn; the default gave 12 sides)
                cylinder(r=post_diameter/2 - PIN_CLR, h=PCB_THICKNESS + 2* EPSILON, $fn = 72);
        }
    }
}

WALL_THICKNESS = 1.6;
CONNECTOR_LENGTH = 10;
DEBOSS_DEPTH = .6;

STRIPE_START = CART_LENGTH - 35.5;
STRIPE_WIDTH = 2;
STRIPE_COUNT = 6;
STRIPE_END = STRIPE_START + (STRIPE_COUNT * 2 - 1) * STRIPE_WIDTH;

LABEL_WIDTH = 54.5;
LABEL_R = STRIPE_WIDTH;

// DRAMscope: stripes on the SIDES only -- each cutter covers just the side zone, from
// where the side-edge rounding starts out to the side face, so the front and back faces
// stay plain (apart from the label recess).
module stripes() {
    for(i=[0:STRIPE_COUNT-1], side=[-1,1])
        translate([side > 0 ? CART_WIDTH/2 - EDGE_R : -CART_WIDTH/2 - EPSILON,
                   STRIPE_START + i*STRIPE_WIDTH*2, -CART_DEPTH/2-EPSILON])
            cube([EDGE_R + EPSILON, STRIPE_WIDTH, CART_DEPTH + 2*EPSILON]);
}

module round_rect(r, w, d, h) {
    union() {
        for (x=[0,w])
            for (y=[0,d])
                translate([x, y, 0]) cylinder(r=r, h=h);
        translate([-r,0,0]) cube([w + 2*r, d, h]);
        translate([0,-r,0]) cube([w, d + 2*r, h]);
    }
}

// DRAMscope: the label sits where it is SEEN with the cartridge plugged in. ~30 mm of the
// case is inside the C64 (Carl), so the recess runs LABEL_Y0 .. LABEL_Y0 + 14 = 44.5 ..
// 58.5 mm from the mouth (Rev B; Rev A 46.5 .. 60.5): fully visible. Was 35.5 .. 49.5.
LABEL_Y0 = 44.5;   // Rev B: 2 mm towards the mouth (was 46.5) so the BOOTSEL pinhole (y 59.95) clears it
LABEL_D = (STRIPE_COUNT *2 -3) * STRIPE_WIDTH - 2* LABEL_R - 2*STRIPE_WIDTH;   // 10: 14 overall

module label(y=0, h=CART_DEPTH) {
    // label indent
    translate([-LABEL_WIDTH/2+LABEL_R, LABEL_Y0 + LABEL_R, y])
        round_rect(
                   LABEL_R,
                   LABEL_WIDTH - 2* LABEL_R,
                   (STRIPE_COUNT *2 -3) * STRIPE_WIDTH - 2* LABEL_R - 2*STRIPE_WIDTH,
                   h);
}

module deboss_mask() {
    if (side_stripes) difference() {
        stripes();

        // label border
        translate([-LABEL_WIDTH/2+LABEL_R, LABEL_Y0 + LABEL_R, 0])
            round_rect(
                       STRIPE_WIDTH + LABEL_R,
                       LABEL_WIDTH - 2* LABEL_R,
                       (STRIPE_COUNT *2 -3) * STRIPE_WIDTH - 2* LABEL_R - 2*STRIPE_WIDTH,
                       CART_DEPTH);
    }
    label();
}

// DRAMscope: shell() REPLACED with an FDM-friendly version. Each half prints with its
// outer face DOWN (Carl), where the original's convex edge radii started at the bed and
// curled up into overhangs. Now:
//   * the edges where the large faces meet the sides and the top end are 45 deg CHAMFERS
//     of CHAMFER mm -- self-supporting from the first layer;
//   * the vertical corners (side meeting top end -- vertical when printed face down) keep
//     an EDGE_R radius;
//   * the mouth end stays square, as in the original.
// Built as the hull of two prisms: full outline at reduced height, and an outline inset
// by the chamfer at full height. An inward offset `inset` is applied exactly for a 45 deg
// plane (it moves by inset*sqrt(2) along the face normal), so the cavity, shell(SKIN), has
// the same wall thickness and its own 45 deg ceiling chamfers -- self-supporting too.
CHAMFER = EDGE_R;

// DRAMscope: SIDE and END walls thicker than the faces, so the debossed grip stripes
// never undercut the top half's lip. The bottom half's tongue (top_mask) sits LIP_OUT in
// from the outside and is LIP_W thick; the top half keeps an outer skin of LIP_OUT over
// it. With 0.6 mm stripes: 1.2 mm left over the lip (was 0.4, which printed as combs),
// 3.2 mm elsewhere. ⚠ The wall must CONTAIN the whole tongue: the cavity cuts away any
// tongue standing proud of it (measured: a 3.0 mm wall left a 1.2 mm tongue, and the
// original's was 1 mm). So SIDE_SKIN = LIP_OUT + LIP_W. The tongue's inner face is then
// 30.39 mm from the centreline -- 1.54 mm clear of the PCB edge plus the 0.3 mm USB socket.
LIP_OUT = 1.8;
LIP_W = 2.0;
SIDE_SKIN = LIP_OUT + LIP_W;

module shell_outline(o, mouth) {
    // 2D outline offset inward by o; back corners rounded EDGE_R, mouth end square at y=mouth
    rc = max(EDGE_R, o);
    hull() {
        translate([-CART_WIDTH/2 + o, mouth]) square([CART_WIDTH - 2*o, EPSILON]);
        for (x = [-1, 1])
            translate([x * (CART_WIDTH/2 - rc), CART_LENGTH - rc])
                circle(r = max(EDGE_R - o, EPSILON), $fn = 36);
    }
}

// inset = face (z) offset; xy = side/end offset (defaults to inset). The chamfer plane
// |z| - depth <= D/2 - CHAMFER moves in by inset*sqrt(2) along its normal.
module shell(inset, xy = -1) {
    sx = xy < 0 ? inset : xy;
    h1 = min(CART_DEPTH/2 - inset, CART_DEPTH/2 - CHAMFER - inset*sqrt(2) + sx);
    o2 = max(sx, CHAMFER + inset*sqrt(2) - inset);
    hull() {
        linear_extrude(height = 2*h1, center = true) shell_outline(sx, inset);
        linear_extrude(height = CART_DEPTH - 2*inset, center = true) shell_outline(o2, inset);
    }
}

CONNECTOR_MAX_WIDTH = 66.5;
CONNECTOR_MAX_HEIGHT = 15;
CONNECTOR_MIN_WIDTH = 64.1;
CONNECTOR_MIN_HEIGHT = 12.9;

module box() {
    union() {
        // main shell
        difference() {
            if (debossed_stripes) {
                partition() {
                    shell(0);
                    deboss_mask();
                    shell(DEBOSS_DEPTH);
                }
            } else {
                shell(0);
            }
            union() {
                difference() {
                    shell(SKIN, SIDE_SKIN);     // DRAMscope: thicker side/end walls

                    // edge connector wall
                    translate([-CART_WIDTH/2, CONNECTOR_LENGTH, -CART_DEPTH/2])
                        cube([CART_WIDTH, WALL_THICKNESS, CART_DEPTH]);
                }

                // DRAMscope: THE MOUTH KEEPS THE ORIGINAL 2 mm WALLS. The thicker side walls
                // (SIDE_SKIN 3.8, for the slide-lock rails, which start at RAIL_Y0 12) had run to
                // the mouth too and left the connector cavity 60.78 wide -- under the opening's own
                // CONNECTOR_MIN_WIDTH 64.1. Carl, 2026-10-16: the case would not go on the C64's
                // connector. Up to the connector wall the cavity is xenomachina's: shell(SKIN), 64.38.
                intersection() {
                    shell(SKIN);
                    translate([-CART_WIDTH/2, -1, -CART_DEPTH/2]) cube([CART_WIDTH, CONNECTOR_LENGTH + 1, CART_DEPTH]);
                }
                // ...and the opening's minimum section runs straight through to the connector wall:
                // the original cavity's 45 deg corner chamfers clip a 64.1 x 12.9 envelope by 0.33 mm
                // in the bottom half (case/check/fit_check.py, "C64 connector").
                translate([-CONNECTOR_MIN_WIDTH/2, -1, -PCB_THICKNESS/2 - CONNECTOR_MIN_HEIGHT/2])
                    cube([CONNECTOR_MIN_WIDTH, CONNECTOR_LENGTH + 1 - EPSILON, CONNECTOR_MIN_HEIGHT]);

                // bevelled opening
                translate([0, -EPSILON, -PCB_THICKNESS/2])
                    rotate([270, 0, 0])
                    frustum(
                            CONNECTOR_MAX_WIDTH,
                            CONNECTOR_MAX_HEIGHT,
                            SKIN + 2*EPSILON,
                            CONNECTOR_MIN_WIDTH,
                            CONNECTOR_MIN_HEIGHT);
            }
        }
    }
}

FOOT_DEPTH = 7.6;
FOOT_R = FOOT_DEPTH/2;

module foot() {
    module foot_ball() {
        rotate([0, 90, 0]) // align poles with x-axis
            sphere(r=FOOT_R);
    }
    hull() {
        foot_ball();
        translate([0, 0, FOOT_DEPTH]) foot_ball();
        translate([0, -FOOT_DEPTH, FOOT_DEPTH]) foot_ball();
    }
}

// ---------------------------------------------------------------------------------------
// DRAMscope: FINGER GRIPS. A diagnostic cartridge comes out often, against a 44-contact
// edge connector, so the sides carry a raised pad near the top end -- where a hand pinches
// it, and entirely outside the ~30 mm the C64 swallows. A shallow arc lets the fingertip
// pad seat; vertical ribs give it a face to pull against rather than friction alone.
// Printed outer face down: the pad's top/bottom faces are 45 deg, and the dish and ribs
// are prisms in the bed plane -- nothing overhangs.
GRIP_Y0 = 38;        // from the mouth: 8 mm clear of the C64 slot
GRIP_Y1 = 62;
GRIP_H = 1.5;        // stands proud of the side
GRIP_DISH = 1.0;     // depth of the finger arc at its centre
GRIP_RIB_H = 0.7;    // ribs stand this far out of the dish (stay below the pad face)
GRIP_RIB_W = 1.0;
GRIP_RIB_PITCH = 3;
GRIP_RIBS = 7;
GRIP_ZF = CART_DEPTH/2 - CHAMFER;           // the side face is flat to +/-7.6

module grip_pad() {         // +x side
    L = GRIP_Y1 - GRIP_Y0;
    R = (L/2)*(L/2) / (2*GRIP_DISH) + GRIP_DISH/2;            // arc through the pad ends
    xo = CART_WIDTH/2 + GRIP_H;
    yc = (GRIP_Y0 + GRIP_Y1)/2;
    module body() {
        intersection() {
            // 45 deg top and bottom: trapezoid in x-z, extruded along y
            translate([0, GRIP_Y0, 0]) rotate([-90, 0, 0])
                linear_extrude(height = L)
                    polygon([[CART_WIDTH/2 - 1, -GRIP_ZF], [CART_WIDTH/2, -GRIP_ZF],
                             [xo, -(GRIP_ZF - GRIP_H)], [xo, GRIP_ZF - GRIP_H],
                             [CART_WIDTH/2, GRIP_ZF], [CART_WIDTH/2 - 1, GRIP_ZF]]);
            // rounded ends in plan
            linear_extrude(height = CART_DEPTH, center = true)
                hull() for (y = [GRIP_Y0 + GRIP_H, GRIP_Y1 - GRIP_H])
                    translate([xo - GRIP_H, y]) circle(r = GRIP_H, $fn = 24);
        }
    }
    dish_c = [xo + R - GRIP_DISH, yc];
    difference() {
        body();
        translate([dish_c[0], dish_c[1], 0]) cylinder(r = R, h = CART_DEPTH + 2, center = true, $fn = 360);
    }
    // ribs: the shell of the dish cylinder between R and R - GRIP_RIB_H, in strips
    intersection() {
        body();
        difference() {
            translate([dish_c[0], dish_c[1], 0]) cylinder(r = R, h = CART_DEPTH + 2, center = true, $fn = 360);
            translate([dish_c[0], dish_c[1], 0]) cylinder(r = R - GRIP_RIB_H, h = CART_DEPTH + 4, center = true, $fn = 360);
        }
        for (k = [0 : GRIP_RIBS - 1])
            translate([0, yc + (k - (GRIP_RIBS - 1)/2) * GRIP_RIB_PITCH - GRIP_RIB_W/2, -CART_DEPTH])
                cube([CART_WIDTH, GRIP_RIB_W, 2*CART_DEPTH]);
    }
}

module grips() {
    grip_pad();
    mirror([1, 0, 0]) grip_pad();
}

// ---------------------------------------------------------------------------------------
// DRAMscope: SLIDE-LOCK RAILS (replace the mouth-end latch, 2026-10-11).
//
// WHY. The latch broke twice, the second time after it was made 2.3x bigger. Printed face
// down, the halves separate along the build direction, so anything printed that crosses the
// split is loaded across a layer line; the latch was also a cantilever, which multiplied the
// root stress ~3-4x. Carl: "What about the two halfs sliding together?"
//
// HOW. The bottom half's interlock tongue (x TI..TO, z 0..SKIN) carries short HOOKS on both
// faces; the top half has matching LEDGES (in its outer skin, and in an inner RIB added along
// the side wall), each with an ENTRY WINDOW SLIDE_D behind it. Fit: lower the top half
// SLIDE_D toward the back end, so the hooks drop through the windows; slide it forward
// SLIDE_D, so the ledges run under the hooks; screw. The tongue's back end is the forward
// stop; the screw stops it sliding back.
//
// The load is taken straight on (no cantilever) and spread along both sides, mouth to back.
// The limit: the top's ledges still hang on ~1.8 mm of wall (rib web + skin web) across layer
// lines -- far more of it than the latch had, but not immune. Only a print will tell; see
// part = "test_top" / "test_bottom" for a mouth-corner test piece.
//
// SLIDE_D IS SET BY THE PICO, NOT CHOSEN. Lowered SLIDE_D back, the top half's internal
// edge-connector wall (y 10-11.6) must stay clear of the Pico's front castellation pads,
// whose land pattern starts at y 14.45 (gen_pcb.py: pad row 25.74 - 9.69, pad 3.2 long):
// 11.6 + 2.5 = 14.1, 0.35 clear. A long continuous rail is impossible for the same reason.
TI = CART_WIDTH/2 - SIDE_SKIN;      // tongue inner face, 30.39
TO = CART_WIDTH/2 - LIP_OUT;        // tongue outer face, 32.39
SLIDE_D = 2.5;                      // drop-on offset and slide travel
HOOK_L = 2.0;                       // along y; needs SLIDE_D >= HOOK_L + 2*HOOK_C
HOOK_H = 0.6;                       // how far a hook stands off the tongue face
HOOK_Z = 1.0;                       // hook spans z HOOK_Z..HOOK_TOP; the ledge is below it
HOOK_TOP = SKIN - EPSILON;          // the ring's real top (top_mask's ring is EPSILON low): a hook
                                    // to SKIN overlapped the top half's wall by 0.008 mm
HOOK_C = 0.15;                      // clearance round a hook
SLIDE_C = 0.1;                      // side play on the tongue so it slides
HOOK_PITCH = 5;
RIB_IN = 28.85;                     // inner rib face: PCB edge 28.55 + 0.3
RAIL_Y0 = 12;                       // tongue starts here, just behind the connector wall
HOOKS_MINUS = [for (k = [0:8]) 12.5 + k*HOOK_PITCH];            // -x side: 12.5 .. 52.5
// Rev A only (usb_slot): no hooks and no inner rib on +x across the side USB slot and its socket
// (x 28.85). Rev B's USB is in the end wall, and the gap left there weakened that side: the top
// half's wall broke off over it and the halves were hard to lock (Carl, printed, 2026-10-22).
HOOKS_PLUS  = usb_slot ? [12.5, 17.5, 32.5, 37.5, 42.5, 47.5, 52.5] : HOOKS_MINUS;
USB_GAP = usb_slot ? [19.0, 32.2] : undef;
RIB_Y1 = 52.5 + HOOK_L + 2;
RING_Y0 = RAIL_Y0;                  // the interlock tongue starts at the rails

// a box from x0..x1 (|x| side +), y0..y1, z0..z1, mirrored to side sx
module sbox(sx, x0, x1, y0, y1, z0, z1) {
    translate([sx > 0 ? x0 : -x1, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}

module hooks_side(sx, ys) {
    for (a = ys) {
        // 0.05 into the tongue: the ring sits EPSILON off TI/TO (top_mask), and a hook that
        // only touched its face came out as a separate solid -- 24 of them, first build
        sbox(sx, TO - 0.05, TO + HOOK_H, a, a + HOOK_L, HOOK_Z, HOOK_TOP);   // outer face
        sbox(sx, TI - HOOK_H, TI + 0.05, a, a + HOOK_L, HOOK_Z, HOOK_TOP);   // inner face
    }
}
module rail_hooks() { hooks_side(1, HOOKS_PLUS); hooks_side(-1, HOOKS_MINUS); }

// the top half's inner rib: full height to the top skin, clear of the tongue below SKIN
module rib_side(sx) {
    spans = sx > 0 && usb_slot ? [[CONNECTOR_LENGTH, USB_GAP[0]], [USB_GAP[1], RIB_Y1]]
                   : [[CONNECTOR_LENGTH, RIB_Y1]];
    for (sp = spans) {
        sbox(sx, RIB_IN, TI - HOOK_C, sp[0], sp[1], 0, SKIN + EPSILON);
        sbox(sx, RIB_IN, TI + EPSILON, sp[0], sp[1], SKIN, CART_DEPTH/2 - SKIN + EPSILON);
    }
}
module rail_ribs() { rib_side(1); rib_side(-1); }

// cut from the top half: tongue play, the groove run forward for the drop-on, hook channels,
// and the entry windows
module rail_cuts_side(sx, ys) {
    // the play runs to the tongue's back face, not the case's: to CART_LENGTH it cut
    // four 0.1-0.15 mm slits through the back wall's outer skin (Carl saw them in print)
    y_end = CART_LENGTH - LIP_OUT;
    // play on both tongue faces, 2*EPSILON past them: the ring is EPSILON off TI/TO, and the
    // first motion check found 0.008 mm slivers of top half left against the tongue
    sbox(sx, TO - 2*EPSILON, TO + SLIDE_C, RAIL_Y0 - SLIDE_D - HOOK_C, y_end, -EPSILON, SKIN);
    sbox(sx, TI - HOOK_C, TI + 2*EPSILON, RAIL_Y0 - SLIDE_D - HOOK_C, y_end, -EPSILON, SKIN);
    sbox(sx, TI - HOOK_C, TO + SLIDE_C, RAIL_Y0 - SLIDE_D - HOOK_C, RAIL_Y0 + EPSILON, -EPSILON, SKIN);
    // channels the hooks run in (continuous: the ledges are what is left below them)
    sbox(sx, TO, TO + HOOK_H + HOOK_C, RAIL_Y0 - SLIDE_D - HOOK_C, RIB_Y1, HOOK_Z - HOOK_C, SKIN);
    sbox(sx, TI - HOOK_H - HOOK_C, TI, RAIL_Y0 - SLIDE_D - HOOK_C, RIB_Y1, HOOK_Z - HOOK_C, SKIN);
    for (a = ys) {
        w0 = a - SLIDE_D - HOOK_C;  w1 = a + HOOK_L - SLIDE_D + HOOK_C;
        sbox(sx, TO, TO + HOOK_H + HOOK_C, w0, w1, -EPSILON, HOOK_Z);
        sbox(sx, TI - HOOK_H - HOOK_C, TI, w0, w1, -EPSILON, HOOK_Z);
    }
}
module rail_cuts() { rail_cuts_side(1, HOOKS_PLUS); rail_cuts_side(-1, HOOKS_MINUS); }

// ---------------------------------------------------------------------------------------
// DRAMscope: LIGHT PIPE -- a piece of 1.75 mm clear PETG filament from the top face down to
// the Pico 2's LED (GPIO25: lit while serving, flashing in BOOTSEL), so it shows with the
// cartridge plugged in. ~30 mm of the case is inside the C64 (Carl) and the LED is at 31.4,
// so a vertical pipe would exit at the C64's housing: it is TILTED back, exiting ~36.9.
//
// WHERE THE LED IS: Raspberry Pi's Pico 2 STEP model (Pico-2-step-20240708, MIT), not
// KiCad's Pico (1) model and not the datasheet photo (which put it 3 mm out). In the Pico's
// frame: LED (avago_qsme-c194) x -6.50..-4.90, y 20.30..21.10, top z 1.59; USB socket x +-4.0,
// y 18.87..26.80, top z 3.69. Placed by gen_pcb.py (rotation 270, centre 1.5, 25.69): case
// x = 1.5 + y_pico, case y = 25.69 - x_pico, case z = z_pico + 0.1 (Pico on the board).
// ⚠ Model data "for guidance only" (its licence): measure a real Pico 2 and correct LP_X/LP_Y.
//
// ⚠ THE LED IS 0.9 mm BEHIND THE USB SOCKET, which stands 2.1 mm above it: there is no
// room for a tube round the filament down there. The guide TUBE stops above the socket
// (LP_TUBE_Z0); the last ~2 mm of filament reaches the LED bare (0.63 mm clear of the
// socket's back face). Fitting: cut a long piece flat, fit the top half, push the filament
// down the bore until it touches the LED, mark it at the top face; take the top half off,
// pull the filament 1.5 mm back up the bore, refit, and trim the top flush. Glue on the side
// of the strand only (cyanoacrylate fogs clear plastic).
// Rev B (2026-10-15): gen_pcb.py rotation 0, centre (15.35, 46.45): case x = 15.35 + x_pico,
// case y = 46.45 + y_pico. The LED is 67 mm from the mouth -- well outside the C64 -- so the pipe
// can be VERTICAL (LP_TILT 90). The socket is 0.9 mm to the LED's +x side in this orientation:
// the tube still stops above it (LP_TUBE_Z0); the bare filament clears it by ~0.8 mm.
LP_X = 15.35 - 5.7;                // LED centre, case coords (Pico x -5.7, y 20.7)
LP_Y = 46.45 + 20.7;
LP_LED_TOP = 1.69;
LP_TIP_Z = LP_LED_TOP + 1.5;       // filament tip, 1.5 mm above the LED. Was 0.5: the top half
                                   // goes on lowered SLIDE_D back and slides forward, and the
                                   // tip wiped the LED on the way (Carl, 2026-12-13)
LP_TILT = 90;                      // from horizontal. Rev A leaned back at 55 to exit outside the
                                   // C64; Rev B's LED is already outside, so straight up
LP_BORE = 2.2;                     // 1.75 filament. Was 1.95: printed, too tight to push in and turn (Carl, 2026-10-16)
LP_WALL = 0.8;
LP_TUBE_Z0 = 3.79 + 0.3;           // USB socket top (3.79) + clearance
LP_CEIL = CART_DEPTH/2 - SKIN;     // inside of the top skin

// a cylinder of diameter d along the pipe's axis, cut to z0..z1 by horizontal planes
module lp_rod(d, z0, z1) {
    intersection() {
        translate([LP_X, LP_Y, LP_TIP_Z]) rotate([-(90 - LP_TILT), 0, 0])
            translate([0, 0, -20]) cylinder(d = d, h = 60, $fn = 48);
        translate([-CART_WIDTH, -10, z0]) cube([2*CART_WIDTH, CART_LENGTH + 20, z1 - z0]);
    }
}
// for hardware/jig/filament-cut-jig.scad (`use`d there, so these read THIS file's values):
// the filament piece's length on its centreline, top face to tip, and the cut angle
function lp_len() = (CART_DEPTH/2 - LP_TIP_Z) / sin(LP_TILT);
function lp_tilt() = LP_TILT;
// DRAMscope: BOOTSEL PINHOLE (Carl, 2026-10-17) -- recovery only. Working firmware reboots
// into the USB drive by itself when USB is plugged in; BOOTSEL is needed only when the firmware
// cannot run (a bad update, a bug like 2026-10-16's start-up hang). A paperclip through the top
// half presses the Pico's BOOTSEL while USB is plugged in, with no need to open the case.
// WHERE: Raspberry Pi's Pico 2 STEP (Pico-2-step-20240708, MIT; hardware/datasheets/pico2-step),
// toneparts_tp-1221u-k9k5325 Plastic_Plunger: x -4.62..-2.38, y 13.12..13.88, top z 3.50 in the
// Pico's frame (the same resolver gives this file's LED and USB figures exactly). Rev B: case
// (15.35 + x, 46.45 + y) -> plunger centre (11.85, 59.95), top z 3.50 + 0.1. "For guidance only"
// (its licence): check against the real Pico.
// STRAIGHT DOWN, because a user pushes a paperclip straight down (Carl, 2026-10-17: a slanted
// bore "wouldn't be expected"). The label recess used to end at y 60.5, over the plunger; it moved
// 2 mm (LABEL_Y0 44.5: recess to 58.5, a 0.75 mm wall to the hole). A funnel at the top face
// helps the clip find the hole; a tube guides it to 1 mm above the plunger.
BS_X = 15.35 - 3.50;
BS_Y = 46.45 + 13.50;
BS_TOP = 3.50 + 0.1;               // plunger top, case z
BS_BORE = 1.4;                     // a paperclip is ~1.0
BS_WALL = 0.8;
BS_TUBE_Z0 = BS_TOP + 1.0;         // the tube stops 1 mm above the plunger
module bs_rod(d, z0, z1) {
    intersection() {
        translate([BS_X, BS_Y, BS_TOP - 5]) cylinder(d = d, h = 30, $fn = 32);
        translate([-CART_WIDTH, -10, z0]) cube([2*CART_WIDTH, CART_LENGTH + 20, z1 - z0]);
    }
}
module bootsel_tube() { bs_rod(BS_BORE + 2*BS_WALL, BS_TUBE_Z0, LP_CEIL + EPSILON); }
module bootsel_bore() {
    bs_rod(BS_BORE, BS_TUBE_Z0 - 1, CART_DEPTH);
    translate([BS_X, BS_Y, CART_DEPTH/2 - 0.5])                     // the funnel: 2.4 at the face
        cylinder(d1 = BS_BORE, d2 = BS_BORE + 1.0 + 0.01, h = 0.5 + 0.01, $fn = 32);
}

module lightpipe_tube() { lp_rod(LP_BORE + 2*LP_WALL, LP_TUBE_Z0, LP_CEIL + EPSILON); }
module lightpipe_bore() { lp_rod(LP_BORE, LP_TUBE_Z0 - 1, CART_DEPTH); }

// GLUE PORT (Carl, 2026-10-12): the bore is a slip fit, so the strand is held by a drop of
// UV resin or cyanoacrylate put in through a side hole in the tube -- on the strand's side,
// away from both end faces. It faces the MIDDLE of the case (-x), the open interior: with the top
// half upside down a nozzle comes in from the side. (Was "back and down": on Rev B that faced the
// end wall behind the USB socket -- Carl, 2026-10-17: "the most difficult to get glue into".) UV resin can be cured by
// shining the lamp down the light pipe itself. ⚠ Cyanoacrylate fumes fog clear plastic:
// a small drop, or a low-bloom grade.
// ✅ Printed 2026-10-12 (Carl): the strand fits well with no glue -- the port is a fallback.
LP_PORT_D = 1.2;                   // smaller closes up on FDM
LP_PORT_Z = (LP_TUBE_Z0 + LP_CEIL) / 2;    // on the axis, halfway up the tube
module lightpipe_port() {
    t = (LP_PORT_Z - LP_TIP_Z) / sin(LP_TILT);              // along the axis from the tip
    translate([LP_X, LP_Y + t * cos(LP_TILT), LP_PORT_Z])
        rotate([0, -90, 0])                                 // square to the axis, towards the
            cylinder(d = LP_PORT_D, h = LP_BORE/2 + LP_WALL + 1, $fn = 24);   // case's middle (-x)
}

module cart() {
    difference() {
        union() {
            if (post_diameter > 0) {
                translate([0, post_y, 0]) post();
            }
            if (add_feet) {
                difference() {
                    for(i=[-1,1])
                        translate([i * (CART_WIDTH/2 - EDGE_R - FOOT_R -
                        STRIPE_WIDTH),
                                  STRIPE_END - STRIPE_WIDTH - FOOT_R,
                                  -CART_DEPTH/2 - FOOT_DEPTH + FOOT_R])
                            foot();

                    translate([-CART_WIDTH/2, 0, -CART_DEPTH/2 + SKIN - EPSILON])
                        cube([CART_WIDTH, CART_LENGTH, CART_DEPTH/2]);
                }
            }
            box();
            if (side_grips) grips();
        }
        union() {
            if (post_diameter > 0) {
                translate([0, post_y, 0]) hole();
            }
            pcb();
            if (usb_slot) usb_slot_cut();
            if (usb_end) usb_end_cut();
            if (reset_hole) reset_hole_cut();
        }
    }
}

// DRAMscope Rev B: the USB opening through the END wall (+y), rounded like the side slot, and
// crossing the case split for the same reason.
module usb_end_cut() {
    hull() for (x = [-1, 1], z = [-1, 1])
        translate([USB_END_X + x * (USB_END_W/2 - USB_SLOT_R), CART_LENGTH - SIDE_SKIN - 1,
                   USB_SLOT_Z + z * (USB_END_H/2 - USB_SLOT_R)])
            rotate([-90, 0, 0]) cylinder(r = USB_SLOT_R, h = SIDE_SKIN + 2);
}
// DRAMscope Rev B: the reset button cap's pocket (flange) and hole (shaft) through the end wall.
function reset_inner() = PCB_length + RESET_TIP + RESET_SLACK;        // cap inner face, at rest
function reset_shoulder() = reset_inner() + RESET_FLANGE_T;
module d_disc(d, h, flat_off) {     // a disc on +z with its -y side cut flat flat_off below the axis
    intersection() {
        cylinder(d = d, h = h, $fn = 48);
        translate([-d, -flat_off, -1]) cube([2*d, 2*d, h + 2]);
    }
}
module reset_hole_cut() {
    // pocket: from inside the cavity to the shoulder, flange size + clearance, flat above the split
    translate([RESET_X, CART_LENGTH - SIDE_SKIN - 1, RESET_Z]) rotate([-90, 0, 0]) rotate([0, 0, 180])
        d_disc(RESET_FLANGE_D + 2*RESET_CLR, reset_shoulder() - (CART_LENGTH - SIDE_SKIN - 1),
               RESET_Z - (RESET_FLAT_Z - RESET_CLR));
    // the shaft's hole, shoulder to the outside
    translate([RESET_X, reset_shoulder() - EPSILON, RESET_Z]) rotate([-90, 0, 0])
        cylinder(d = RESET_SHAFT_D + 2*RESET_CLR, h = CART_LENGTH - reset_shoulder() + 1, $fn = 48);
}
// the cap, in its own frame: +z = outward along the button axis, z 0 = its inner face; the flat
// of the flange on -y. Print as modelled: flange on the bed, head up.
module reset_cap() {
    shaft = CART_LENGTH - reset_shoulder();
    d_disc(RESET_FLANGE_D, RESET_FLANGE_T, RESET_Z - RESET_FLAT_Z);
    translate([0, 0, RESET_FLANGE_T - EPSILON]) cylinder(d = RESET_SHAFT_D, h = shaft + EPSILON, $fn = 48);
    translate([0, 0, RESET_FLANGE_T + shaft - EPSILON]) {           // the head: rounded edge
        cylinder(d = RESET_SHAFT_D, h = RESET_HEAD - 0.8, $fn = 48);
        translate([0, 0, RESET_HEAD - 0.8]) scale([1, 1, 0.8 / (RESET_SHAFT_D/2)])
            intersection() { sphere(d = RESET_SHAFT_D, $fn = 48); translate([-5, -5, 0]) cube(10); }
    }
}
// the cap where it sits in the closed case (fit checks, renders)
module reset_cap_assembled() {
    translate([RESET_X, reset_inner(), RESET_Z]) rotate([-90, 0, 0]) rotate([0, 0, 180]) reset_cap();
}

// DRAMscope: the USB plug slot, through the right-hand (+x) wall. Rounded so it prints
// cleanly. It crosses the case split (the PCB's top face, z = 0) by design: a plug's
// moulding is taller than the socket sits above the board.
module usb_slot_cut() {
    $fn = 24;
    translate([CART_WIDTH/2 - SIDE_SKIN - 1, USB_SLOT_Y, USB_SLOT_Z])
    hull()
        for (y = [-1, 1], z = [-1, 1])
            translate([0, y * (USB_SLOT_LEN/2 - USB_SLOT_R), z * (USB_SLOT_H/2 - USB_SLOT_R)])
                rotate([0, 90, 0]) cylinder(r = USB_SLOT_R, h = SIDE_SKIN + 2);
}


module half(top) {
    module top_mask() {
        // DRAMscope: the grips stand proud of the original case width, which this mask
        // never reached -- so the top half lost its grips and the bottom half kept them
        // whole, above the split too. Two slabs extend the mask outward; the interlock
        // geometry below is untouched.
        for (sx = [-1, 1])
            translate([sx > 0 ? CART_WIDTH/2 : -CART_WIDTH/2 - 5, -EPSILON, -EPSILON])
                cube([5, CART_LENGTH + 2*EPSILON, CART_DEPTH + 2*EPSILON]);
        translate([-CART_WIDTH/2-EPSILON, -EPSILON, -EPSILON])
            difference() {
                cube([CART_WIDTH + 2*EPSILON, CART_LENGTH + 2*EPSILON, CART_DEPTH + 2*EPSILON]);

                // top/bottom interlock
                // DRAMscope: ring LIP_OUT in from the outside, LIP_W wide (was SKIN/2 and 2)
                translate([LIP_OUT, RING_Y0, 0])     // DRAMscope: starts at the slide-lock rails
                    difference() {
                        xl = CART_WIDTH - 2*LIP_OUT;
                        yl = CART_LENGTH - RING_Y0 - LIP_OUT - EPSILON;
                        zl = SKIN;
                        cube([xl, yl, zl]);
                        translate([LIP_W, -1, -1]) {
                            cube([xl - 2*LIP_W, yl - LIP_W + 1, zl + 2*1]);
                        }
                    }
            }
    }
    if (top) {
        difference() {
            union() {
                intersection() {
                    cart();
                    top_mask();
                }
                rail_ribs();            // DRAMscope
                lightpipe_tube();       // DRAMscope
                bootsel_tube();         // DRAMscope
            }
            rail_cuts();                // DRAMscope
            lightpipe_bore();           // DRAMscope
            lightpipe_port();           // DRAMscope
            bootsel_bore();             // DRAMscope
            if (label_hole) {
                label();
            }
        }

    } else {
        union() {
            difference() {
                cart();
                top_mask();
            }
            rail_hooks();               // DRAMscope
        }
    }
}

module main() {
    rotate([90, 0, 0]) // rotate so edge connector is on build-plate
    if (part == "top") {
        half(true);
    } else if (part == "bottom") {
        half(false);
    } else if (part == "reset_cap") {
        reset_cap();
    } else if (part == "test_lightpipe") {
        // DRAMscope: the top half round the light pipe -- to check the bore takes the
        // filament and how much light comes through, before printing a whole top
        intersection() {
            half(true);
            translate([LP_X - 7, LP_Y - 6, -1]) cube([14, 14, CART_DEPTH]);
        }
    } else if (part == "test_top" || part == "test_bottom") {
        // DRAMscope: the -x mouth corner only -- three hooks (y 12.5, 17.5, 22.5) and the
        // mouth -- to check fit and pry strength before printing a whole case
        intersection() {
            half(part == "test_top");
            translate([-CART_WIDTH/2 - 6, -1, -CART_DEPTH]) cube([14, 27, 2*CART_DEPTH]);
        }
    } else {
        // both
        half(true);
        translate([0, 0, -12])
            half(false);
    }
}


module mockup() {
    color([0.2,0.2,0.2,1])
    cart();

    color([.8,.8,.85,1])
    label(y=CART_DEPTH/2 - DEBOSS_DEPTH, h=DEBOSS_DEPTH);
}

main();
