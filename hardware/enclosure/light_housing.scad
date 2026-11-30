$fn = 96;

// ════════════════════════════════════════════════════════════════════════
//  Start-light housing for one 5-LED neopixel strip (print 2: one per side)
//
//  Parts, selected with `part`:
//    "housing"  — black light bar, print FACE-DOWN (front face on the bed, goodface)
//    "diffuser" — cups, print 5 per housing, face down
//    "template" — drilling template for the bridge mounting holes, print flat
//    "assembly" — preview only, not for export
//
//  No back cover (v1 cover was flimsy): the open back of the bar sits flat on
//  the Dunlop bridge and is held by two M2 screws driven from behind the
//  bridge into blind pilot holes in the solid ends, near the bottom edge.
//  The bridge face closes the back. The strip wires are soldered to the back
//  of the PCB, run in the wire gap behind the strip, and leave through a slot
//  cut in the bridge (big enough to feed the whole strip through).
//
//  Z axis of the housing = depth, z = 0 is the user-facing front face.
//  Stack from the front:  open aperture → cup face → air gap inside the cup → LED → PCB
//                         → wire gap → bridge
//  Seen from the front with the mounting holes at the bottom, the wired end
//  (x = 0) is on the right; set `wired_end` to flip it.
// ════════════════════════════════════════════════════════════════════════

part = "assembly";
wired_end = "right";     // wired end seen from the front, holes at the bottom: "right" | "left"

// ════════════════════════════════════════════════════════════════════════
//  PARAMETERS
// ════════════════════════════════════════════════════════════════════════

// Neopixel strip (60 LED/m WS2812B, cut to 5 LEDs)
strip_len    = 84.0;
led_mid_to_wired = 43.6; // centre of the middle LED to the wired end — the strip
                         // is not symmetric, so the far end gets a spacer block
strip_w      = 10.0;
strip_t      = 3.0;      // total thickness, back of PCB to crown of silicone

// Silicone face profile (IP65 poured coating), across the strip: curved over
// the whole width, steepest at the edges. Two pieces, joined with matching slope:
//   crown    — parabola from strip_t at the centre to shoulder_t at shoulder_in
//   shoulder — (1 - t)^a falloff to edge_t, vertical at the very edge
// CHECK: edge thickness is a guess; shoulder point is measured.
profile_shoulder_in = 2.0;   // distance in from the edge of the measured point
profile_shoulder_t  = 2.3;   // thickness there
profile_edge_t      = 1.2;   // thickness at the very edge (back of PCB to silicone)
profile_steps       = 60;
led_count    = 5;
led_pitch    = 1000 / 60;  // 16.67 mm

// Light apertures
aperture_d   = 10.0;

// Diffuser cups — a hollow cylinder with a thin closed front face, open end on
// the LED. Pushed in from the back through a straight seat bore, stopping on a
// ledge diffuser_recess behind the front face. The cup wall reflects light forward
// onto the face; the rim is cut to the silicone profile so it seats on the
// strip. The dark black bore in front shades the face so the lights look dark
// when off.
// (v1 was a 1.2 mm flat disc: it could not be fitted — the lands and the
// 10.4 mm channel blocked it from the back — and it blocked too much light.)
diffuser_t      = 0.6;   // front face: 0.2 first layer + one 0.4 layer
diffuser_recess = 3.5;   // cup front face behind the outer face
seat_d          = aperture_d + 1.4;  // straight bore, back to the ledge (0.7 mm ledge per side)
diffuser_clr    = 0.7;   // diameter clearance: cup = seat_d - this. Printed cups measured
                         // 11.08 for 11.0 modelled, and printed holes run small.
                         // 0.4 (11.0 cup) was too tight in the printed 11.4 seat: layer lines
                         // on cup and bore interlocked, one cup broke. 0.7 → 10.7 cup (PETG, fits).
cup_wall        = 1.3;   // ≥ 2 beads at 0.6 (0.67 line width)
cup_chamfer     = 0.4;   // 45° on the face edge: goodface first-layer squish
                         // flared an unchamfered 11.0 cup to 11.70 at the face

// Face back to silicone crown, inside the cup — spreads the 5 mm chip over the face
air_gap      = 3.5;

// Fit / walls
strip_clr    = 0.4;      // channel clearance on strip length and width
wall_min     = 2.0;      // thinnest long-side wall, incl. beside the seat bores —
                         // thinner walls let the bores show through the outer face
end_wall     = 5.5;      // solid end at the wired end, holds a mounting screw
                         // (the far end is longer: it also takes the spacer block)

// Wires soldered to the back of the PCB run behind the strip to the bridge hole.
// The open channel behind the strip is this deep (v3 had 1.0 here, filled by the
// cover lip); the bridge face closes it.
wire_gap     = 2.0;

// Mounting: M2 self-tappers from behind the bridge into blind pilot holes in the
// solid ends, from the back face. Centred end_wall/2 from each end, so the pair is
// symmetric about the middle LED.
mount_pilot_d = 1.6;     // M2 self-tapper into PLA
mount_depth   = 8.0;     // pilot depth from the back face (stays clear of the front)
mount_edge    = 3.0;     // hole centre from the bottom edge

// Drilling template for the Dunlop bridge: a circular segment matching the bridge
// panel (straight bottom edge + arc through both ends and a point arc_rise above the
// middle). The bar is centred on the bottom edge, its bottom edge on the template's.
// Holes are drill guides for the M2 clearance holes in the bridge. No engraving,
// so it prints fast.
tpl_chord    = 168.0;
tpl_rise     = 22.5;
tpl_t        = 2.0;
tpl_hole_d   = 2.2;      // drill guide / M2 clearance

// Cable slot through the bridge, lined up with the wire notches of the control
// box, which is centred in the walkway — so the slot is off the bridge centre by
// cable_slot_x, toward the box's USB end (taken from control_box.scad). The slot
// lies along the bar and is big enough to feed the whole strip (10 x 3, wires
// already soldered) end-on through the bridge, plain end first, so both ends can
// be soldered and tested on the bench. The wires then run along the wire gap
// from the wired end to it. Must stay clear of the bottom cable_clear_bottom of
// the bar and be hidden behind the bar, and must open into the wire channel.
// Cut it by drilling cable_slot_h at each end of the template slot and filing
// out the web between.
use <control_box.scad>
cable_clear_bottom = 7.0;
cable_slot_len = 13.0;    // along the bar: strip 10 wide + clearance for the rounded ends
cable_slot_h   = 5.0;     // across: strip 3 thick + solder joints on the back
cable_slot_y   = cable_clear_bottom + cable_slot_h / 2;     // centre, from the bar's bottom edge
cable_slot_x   = cable_hole_offset();                       // from the bridge centre, toward USB
// The two panels face opposite ways, so the template is used face up on one and
// face down on the other. With no markings, orient it by the slot: it is always
// on the side toward the box's USB end.

// ════════════════════════════════════════════════════════════════════════
//  DERIVED
// ════════════════════════════════════════════════════════════════════════

chan_len   = strip_len + strip_clr;          // pocket starts at the wired end (x = end_wall)
prof_w     = strip_w + strip_clr;            // silicone-profile pocket width (locates the strip)
chan_w     = max(prof_w, seat_d);            // open channel at the back: cups must pass through it
cup_d      = seat_d - diffuser_clr;
outer_len  = 2 * (end_wall + strip_clr / 2 + led_mid_to_wired);  // middle LED centred
outer_w    = chan_w + 2 * wall_min;
side_wall  = (outer_w - chan_w) / 2;

z_diff     = diffuser_recess;              // diffuser front face (= seat ledge)
z_face     = z_diff + diffuser_t + air_gap;  // silicone crown — profile rests on the lands
z_strip_bk = z_face + strip_t;               // back of the strip
z_back     = z_strip_bk + wire_gap;          // back face of the housing (against the bridge)
outer_d    = z_back;

led_x0     = outer_len / 2 - (led_count - 1) / 2 * led_pitch;
function led_x(i) = led_x0 + i * led_pitch;

// Bottom edge: y = 0 puts the wired end (x = 0) on the right seen from the front
mount_y    = (wired_end == "right") ? mount_edge : outer_w - mount_edge;
mount_xs   = [end_wall / 2, outer_len - end_wall / 2];

assert(mount_xs[0] + mount_pilot_d / 2 < end_wall, "mount hole breaks into the strip channel");
assert(mount_depth < outer_d - 1.5, "mount hole too close to the front face");

assert(cable_slot_y + cable_slot_h / 2 <= side_wall + chan_w, "cable slot runs past the top of the wire channel");
assert(outer_len / 2 - abs(cable_slot_x) - cable_slot_len / 2 >= end_wall + strip_clr / 2
       && outer_len / 2 + abs(cable_slot_x) + cable_slot_len / 2 <= end_wall + chan_len,
       "cable slot falls outside the wire channel along the bar");
// Rounded ends: the strip's corners (incl. 1.5 of solder joints) must clear them
assert(sqrt(pow(cable_slot_h / 2, 2) - pow(strip_w / 2 - (cable_slot_len - cable_slot_h) / 2, 2))
       >= (strip_t + 1.5) / 2, "cable slot too short for the strip's corners");

echo(str("Housing ", outer_len, " x ", outer_w, " x ", outer_d, " mm"));
echo(str("Mount holes ", mount_xs[1] - mount_xs[0], " mm apart, ",
         mount_edge, " mm up from the bottom edge, ",
         mount_xs[0], " mm in from each end"));

// ════════════════════════════════════════════════════════════════════════
//  MODULES
// ════════════════════════════════════════════════════════════════════════

// Strip cross-section in (y across the strip, d toward the front), d = 0 at
// the back of the strip.
prof_half  = prof_w / 2;
prof_ys    = prof_half - profile_shoulder_in;                 // crown/shoulder join
prof_slope = 2 * (strip_t - profile_shoulder_t) / prof_ys;    // crown slope at the join
prof_a     = prof_slope * profile_shoulder_in
           / (profile_shoulder_t - profile_edge_t);           // shoulder exponent (slope match)

function profile_d(y) =
    let (ay = abs(y))
    ay <= prof_ys
        ? strip_t - (strip_t - profile_shoulder_t) * pow(ay / prof_ys, 2)
        : profile_edge_t + (profile_shoulder_t - profile_edge_t)
            * pow(max(0, 1 - (ay - prof_ys) / profile_shoulder_in), prof_a);

module strip_profile_2d() {
    polygon(concat(
        [[-prof_half, 0], [prof_half, 0]],
        [for (k = [profile_steps : -1 : 0])
            let (y = (2 * k / profile_steps - 1) * prof_half)
                [y, profile_d(y)]]
    ));
}

// Silicone-profile solid along x from x0, length len, centred on y = 0,
// back of the strip at z = z_strip_bk, crown pointing toward z = 0
module strip_solid(x0, len) {
    // extrusion (X, Y, Z) → housing (x = Z, y = -X, z = -Y)
    translate([x0, 0, z_strip_bk])
        multmatrix([[0, 0, 1, 0], [-1, 0, 0, 0], [0, -1, 0, 0]])
            linear_extrude(len) strip_profile_2d();
}

// Strip pocket shaped to the silicone face, pointing toward z = 0
module strip_pocket() {
    translate([0, outer_w / 2, 0]) strip_solid(end_wall, chan_len);
}

module housing() {
    difference() {
        cube([outer_len, outer_w, outer_d]);

        // Strip pocket matching the silicone profile, plus the wire gap
        // behind it, open at the back
        strip_pocket();
        translate([end_wall, side_wall, z_strip_bk - 0.01])
            cube([chan_len, chan_w, outer_d]);

        // Light bores: aperture_d from the front face to the seat ledge, then
        // seat_d straight out the back so the cups go in from behind.
        // The profiled solid between bores are the light baffles and the
        // lands that locate the strip between the cups.
        for (i = [0 : led_count - 1])
            translate([led_x(i), outer_w / 2, 0]) {
                translate([0, 0, -1]) cylinder(d = aperture_d, h = z_diff + 1.01);
                translate([0, 0, z_diff]) cylinder(d = seat_d, h = outer_d);
            }

        // Blind mounting pilots from the back face
        for (x = mount_xs)
            translate([x, mount_y, outer_d - mount_depth]) cylinder(d = mount_pilot_d, h = mount_depth + 1);
    }
}

// Cup in housing coordinates, centred on its LED (x = y = 0): face at z_diff,
// rim cut to the silicone so it rests on the strip, and flat at the silicone's
// edge height outside the strip (no thin slivers beside the strip edges).
// Rim saddle runs along x = along the strip.
module diffuser_installed() {
    difference() {
        translate([0, 0, z_diff]) cylinder(d = cup_d, h = z_strip_bk - profile_edge_t - z_diff);
        translate([0, 0, z_diff + diffuser_t]) cylinder(d = cup_d - 2 * cup_wall, h = outer_d);
        strip_solid(-cup_d, 2 * cup_d);
        // Face-edge chamfer (elephant-foot relief)
        translate([0, 0, z_diff - 0.01]) difference() {
            cylinder(d = cup_d + 1, h = cup_chamfer + 0.01);
            cylinder(d1 = cup_d - 2 * cup_chamfer - 0.02, d2 = cup_d + 0.02, h = cup_chamfer + 0.01);
        }
    }
}

// Print orientation: face on the bed, open end up
module diffuser() {
    translate([0, 0, -z_diff]) diffuser_installed();
}

module diffuser_set() {
    for (i = [0 : led_count - 1])
        translate([i * (cup_d + 3), 0, 0]) diffuser();
}

// Template in its own frame: bottom edge on y = 0, centred on x = 0, the box's
// USB end toward +x.
tpl_r = (pow(tpl_chord / 2, 2) + pow(tpl_rise, 2)) / (2 * tpl_rise);

module template() {
    bar_x0 = -outer_len / 2;
    difference() {
        linear_extrude(tpl_t) intersection() {
            translate([0, tpl_rise - tpl_r]) circle(r = tpl_r, $fn = 720);
            translate([-tpl_chord, 0]) square([2 * tpl_chord, tpl_rise + 1]);
        }
        for (x = mount_xs)
            translate([bar_x0 + x, mount_edge, -1]) cylinder(d = tpl_hole_d, h = tpl_t + 2);
        // Cable slot: drill cable_slot_h at each rounded end, file out between
        translate([cable_slot_x, cable_slot_y, -1]) linear_extrude(tpl_t + 2) hull()
            for (s = [-1, 1]) translate([s * (cable_slot_len - cable_slot_h) / 2, 0])
                circle(d = cable_slot_h);
    }
}

echo(str("Template ", tpl_chord, " x ", tpl_rise, " (arc r = ", tpl_r, "), holes ",
         mount_xs[1] - mount_xs[0], " apart, ", mount_edge, " up; cable slot ",
         cable_slot_len, " x ", cable_slot_h, ", ", cable_slot_y - cable_slot_h / 2, "-",
         cable_slot_y + cable_slot_h / 2, " up, ", cable_slot_x, " mm off centre toward the USB end"));

// ════════════════════════════════════════════════════════════════════════
//  OUTPUT
// ════════════════════════════════════════════════════════════════════════

if (part == "housing")  housing();
if (part == "diffuser") diffuser_set();
if (part == "template") template();

if (part == "assembly") {
    color("dimgray") housing();
    for (i = [0 : led_count - 1])
        color("white") translate([led_x(i), outer_w / 2, 0]) diffuser_installed();
}
