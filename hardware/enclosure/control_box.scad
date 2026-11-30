$fn = 64;

// ════════════════════════════════════════════════════════════════════════
//  Control box — sits OPEN SIDE DOWN on the floor of the Dunlop bridge
//  walkway, between the two side panels (light bars on their outer faces).
//  The solid face is the top. No cover: the walkway floor closes the bottom.
//  Holds the 18650 holder and the tenrobot ESP32-C6 mini (built-in charger,
//  USB-C on one short edge), end to end, with a slide power switch screwed onto
//  the top face (its body hangs inside through a cutout).
//
//  The battery holder is pushed in from below, base first (the protection PCB is
//  glued to its base), onto two rails under the top face, past snap lips on both
//  long walls; flex the walls outward to remove it.
//
//  Strip wires come through the bridge panels in 6 mm holes centred on the
//  bridge, 0–6 mm above the walkway floor, and enter the box through notches
//  open at the bottom edge of each long wall. The notches and the switch sit in
//  the bay between the holder and the ESP, which goes on the bridge centre line.
//
//  Modelled (and printed) TOP FACE DOWN: z = 0 is the top face.
//    "base"     — the box, print as modelled (top face on the bed)
//    "assembly" — preview only, the right way up, with ghost components
// ════════════════════════════════════════════════════════════════════════

part = "assembly";

// ════════════════════════════════════════════════════════════════════════
//  PARAMETERS
// ════════════════════════════════════════════════════════════════════════

// Walkway (inside the bridge)
walkway_w     = 27.0;    // between the side panels (measured)
walkway_len   = 190.0;   // usable length
box_w_max     = 26.0;    // agreed maximum box width

// 18650 holder with cell fitted
holder_len    = 75.9;
holder_w      = 20.9;
holder_h      = 20.6;
holder_wire   = 4.0;     // space for solder tags / wires at EACH end
holder_end_gap = 0.0;    // where the holder sits: gap to the battery end wall.
                         // Printed box v1: holder inserted leaves ~16 mm to the ESP pad,
                         // i.e. it sits against the battery end (17.6 modelled)

// Battery protection PCB, glued to the flat base of the holder. The holder goes in
// PCB first (base toward the top face), so it stands off the top face on two rails,
// one along each long wall under the holder's base edges; the middle is left clear
// for the PCB and its wires.
bms_len       = 30.0;
bms_w         = 3.8;
bms_t         = 3.2;     // with wires soldered
bms_clr       = 0.3;
rail_w        = 3.0;     // under the holder edge, from the wall

// Snap lips: two per long wall, just beyond the holder's far (cell) side, with the
// lead-in ending at the open edge. Extra security only: the walls are snug enough
// to hold the holder on their own. 45° lead-in, flat catch toward the holder.
lip_catch     = 0.8;     // overlap onto the holder edge
lip_len       = 8.0;     // along the box
lip_inset     = 15.0;    // lip centre from each end of the holder
lip_flat      = 0.3;     // straight section between catch and lead-in
lip_clr       = 0.2;     // holder base to the catch face

// ESP32-C6 mini
esp_len       = 26.0;
esp_w         = 18.0;
esp_pcb_t     = 1.12;    // measured
esp_clr       = 0.3;
esp_ledge     = 1.2;     // PCB rests on this ledge; centre cleared for underside parts
esp_pad_h     = 8.0;     // raised pad height: lifts USB-C clear of the top face and
                         // gives the clip arms enough length to flex (~1% strain)
esp_usb_gap   = 0.3;     // gap between board edge and the USB end wall

// ESP clips: one flexible arm in the middle of each long side of the pad, freed
// from the pad by slots and rooted on the top face, with a hook over the board edge.
// The arms flex outward into the gap between the pad and the box wall.
esp_clip_w     = 6.0;
esp_clip_slot  = 0.5;
esp_clip_catch = 0.5;    // overlap onto the board edge (check: clear of edge pins)
esp_clip_clr   = 0.1;    // board face to the catch face
esp_clip_flat  = 0.3;

// Escape for wires soldered to the underside of the ESP board: a slot through the
// middle of the pad's back wall (opposite the USB end), from the underside cavity
// floor up to the board, so the wires can leave with the board fitted
esp_wire_slot_w = 6.0;

// USB-C opening — sized for the cable's plug overmould, not the socket
usb_hole_w    = 12.6;    // plug housing 11.6 x 6.3: ~0.5 per side for printed-hole shrink
usb_hole_h    = 7.0;
usb_socket_h  = 3.2;     // socket height above PCB face (to centre the hole)

// Slide power switch (measured), mounted OUTSIDE on the top face. Flange, slider and
// screw heads stay outside, so a heavy hand can never push the switch into the box;
// only the body passes through, in a cutout. M2.3 x 5 self-tappers go down through the
// flange and the top face into blocks inside, which can be as deep as needed.
switch_across  = true;   // true: long axis across the box (blocks merge into the side
                         // walls, short bay); false: along the box
switch_plate_l = 23.6;   // flat flange
switch_plate_w = 6.1;
switch_plate_t = 0.4;    // flange thickness (measured)
switch_hole_pitch = 18.8; // mounting hole centres
switch_body_l  = 16.0;   // body under the flange
switch_body_w  = 7.7;
switch_body_d  = 7.0;    // body depth below the flange
switch_pins_d  = 4.0;    // extra below the body for pins + soldered wires
switch_body_clr = 0.3;   // each side of the body in the top-face cutout (bed-side
                         // holes print slightly small)
switch_slider_l = 5.4;   // slider, along the switch (preview only)
switch_slider_w = 3.75;
switch_slider_h = 5.2;   // flange top face to the peak of the slider

// Screws and the blocks inside the top face they bite into. The pilots sit 0.4
// outboard of the flange holes (the screws can lean out in the holes, as the dry fit
// showed at 20 mm with M2) to leave more plastic between the pilots and the body cutout.
sw_screw_l     = 5.0;    // M2.3 x 5
sw_pilot_d     = 1.9;    // M2.3 self-tapper pilot
sw_pilot_pitch = 19.6;
sw_block_h     = 5.0;    // below the top face; pilots run right through (screws can't bottom)
sw_block_w     = 8.0;    // across the switch's long axis
sw_block_rim   = 1.2;    // plastic outboard of each pilot

// Bay between holder and ESP: switch, strip wires, divider resistors.
// The holder end and the ESP pad are both full height at the top face, so the
// switch blocks / cutout must fit between them.
sw_end_clr     = 3.0;    // modelled clearance each side of the switch, along the box
holder_shortfall = 1.6;  // v1: the fitted holder ends 1.6 nearer the ESP than modelled
                         // (15.9 measured vs 17.6 modelled), so real clearance is less
                         // on the holder side
bay_min       = 9.6;     // v1's bay (17.6 modelled holder-to-ESP gap) — wiring room

// Strip wire entries, one in each long wall, open at the bottom edge, lined up
// with the 6 mm bridge holes (0–6 mm above the walkway floor)
wire_notch_w  = 6.0;
wire_notch_h  = 6.5;

// Shell
wall          = 2.0;     // 3 lines at 0.6 mm nozzle
top_t         = 1.2;     // the solid top face
corner_r      = 2.0;

// Ornamental steps at each end, from the walkway floor up to the box top, to match
// the bridge's stairs (bridge: 4.5 tall x 5.6 deep per step — flexible). The rise is
// stretched so step_n risers meet the box top exactly. Hollow shells, open at the
// bottom like the box. Printed upside down, so the treads need SUPPORT when slicing.
// The USB-C opening is carried through the USB-end steps as a tunnel.
step_n        = 6;       // risers from the floor to the box top (step_n - 1 treads per end)
step_gap_treads = 2;     // box + steps = walkway length minus this many tread depths;
                         // the tread depth is derived from it (bridge: 5.6)
step_shell    = 2.0;     // shell thickness

// ════════════════════════════════════════════════════════════════════════
//  DERIVED
// ════════════════════════════════════════════════════════════════════════

out_w   = box_w_max;
in_w    = out_w - 2 * wall;
holder_bay_len = holder_len + 2 * holder_wire;
esp_pkt_len    = esp_len + esp_clr;
esp_pkt_w      = esp_w + esp_clr;
esp_pad_len    = esp_ledge + esp_pkt_len + esp_usb_gap;   // no ledge at the USB end
esp_pad_w      = esp_pkt_w + 2 * esp_ledge;
sw_cut_l       = switch_body_l + 2 * switch_body_clr;   // body cutout in the top face
sw_cut_w       = switch_body_w + 2 * switch_body_clr;
// blocks run from the body cutout edge out past each pilot
sw_block_in    = sw_cut_l / 2;
sw_block_out   = sw_pilot_pitch / 2 + sw_pilot_d / 2 + sw_block_rim;
sw_span        = switch_across ? max(sw_cut_w, sw_block_w)   // along the box
                               : 2 * sw_block_out;
// modelled holder-to-ESP-pad gap is 2 * holder_wire + bay_len
bay_len        = max(bay_min, sw_span + 2 * sw_end_clr - 2 * holder_wire);

rail_h  = bms_t + bms_clr;                      // holder base stands this far off the top face
holder_z = top_t + rail_h;                      // holder base face
lip_p   = (in_w - holder_w) / 2 + lip_catch;   // lip protrusion from the wall
z_catch = holder_z + holder_h + lip_clr;       // catch face (holder far side)
in_h    = rail_h + holder_h + lip_clr + lip_flat + lip_p;   // lead-in ends at the open edge

in_len  = holder_bay_len + bay_len + esp_pad_len;
out_len = in_len + 2 * wall;
out_h   = top_t + in_h;

esp_pad_x = out_len - wall - esp_pad_len;   // USB end is x = out_len
esp_pad_y = (out_w - esp_pad_w) / 2;
holder_pos_x = wall + holder_end_gap;               // battery end of the holder
holder_end_x = holder_pos_x + holder_len;           // ESP-side end of the holder

// Switch and strip-wire notches go midway between the holder and the ESP pad;
// the notches line up with the bridge cable holes
bay_mid_x = (holder_end_x + esp_pad_x) / 2;

// The box is centred in the walkway, so the bridge cable holes sit this far from
// the bridge centre, toward the USB end. light_housing.scad reads it (via `use`)
// to place the hole in the drilling template.
function cable_hole_offset() = bay_mid_x - out_len / 2;

usb_z = top_t + esp_pad_h + esp_pcb_t + usb_socket_h / 2;

step_h   = out_h / step_n;             // rise per step
// total_len = out_len + 2 (step_n - 1) step_d = walkway_len - step_gap_treads * step_d
step_d   = (walkway_len - out_len) / (2 * (step_n - 1) + step_gap_treads);
assert(step_d >= 4.0, "treads too shallow: box too long for this many steps");
step_ext = (step_n - 1) * step_d;      // how far the steps reach beyond each end wall
total_len = out_len + 2 * step_ext;

assert(out_w < walkway_w, "box too wide for the walkway");
assert(total_len <= walkway_len, "box + steps too long for the walkway");
assert(in_w >= holder_w, "holder does not fit between the walls");
assert(in_w >= esp_pad_w, "ESP pad does not fit between the walls");
assert((in_w - esp_pad_w) / 2 > esp_clip_catch, "no room for the ESP clips to flex");
sw_clr_model = bay_mid_x - sw_span / 2 - holder_end_x;   // each end, as modelled
sw_bottom_z   = switch_body_d + switch_pins_d;              // from the outer top face
sw_web        = sw_pilot_pitch / 2 - sw_pilot_d / 2 - sw_cut_l / 2;   // pilot to cutout
sw_grip       = sw_screw_l - switch_plate_t;                 // screw length in the plastic
assert((switch_across ? sw_cut_l : sw_cut_w) < in_w, "switch body wider than the inside of the box");
assert(switch_across ? switch_plate_l <= out_w - 2 : true, "switch flange overhangs the box top");
assert(switch_across ? 2 * sw_block_out < out_w - 0.8 : sw_block_w <= in_w,
       "switch blocks / pilots run out of the side walls");
assert(sw_clr_model - holder_shortfall > 0.5, "switch blocks hit the holder");
assert(sw_bottom_z < out_h, "switch body + wires hang below the open edge");
assert(sw_web >= 0.4, "pilot breaks into the body cutout");
assert(sw_pilot_pitch / 2 - switch_hole_pitch / 2 <= 0.5, "pilots too far outside the flange holes");
assert(sw_grip < top_t + sw_block_h, "screw pokes out of the bottom of the block");
echo(str("Switch blocks clearance: ", sw_clr_model - holder_shortfall, " mm to the holder (real), ",
         sw_clr_model, " mm to the ESP pad; body cutout ", sw_cut_l, " x ", sw_cut_w,
         " (body ", switch_body_l, " x ", switch_body_w, "); body + wires reach ",
         sw_bottom_z, " of ", out_h, " mm"));
echo(str("Switch screws: ", sw_grip, " mm of thread in ", top_t + sw_block_h,
         " mm of plastic; pilot-to-cutout web ", sw_web, " mm"));

echo(str("Box ", out_len, " x ", out_w, " x ", out_h, " mm; with steps ", total_len,
         " mm long (", step_n - 1, " steps per end, ", step_h, " rise x ", step_d, " deep)"));
echo(str("Switch / wire bay centre ", bay_mid_x, " mm from the battery end, ",
         out_len - bay_mid_x, " mm from the USB end, ",
         cable_hole_offset(), " mm off the box centre toward the USB end"));
echo(str("Snap lips protrude ", lip_p, " mm (", lip_catch, " mm onto the holder)"));

// ════════════════════════════════════════════════════════════════════════
//  MODULES
// ════════════════════════════════════════════════════════════════════════

module rounded_box(l, w, h, r) {
    hull()
        for (x = [r, l - r], y = [r, w - r])
            translate([x, y, 0]) cylinder(r = r, h = h);
}

esp_clip_x = esp_pad_x + esp_ledge + esp_pkt_len / 2;   // clips centred on the board
esp_face_z = top_t + esp_pad_h + esp_pcb_t;              // exposed face of the board

module esp_pad() {
    translate([esp_pad_x, esp_pad_y, top_t - 0.01])
        difference() {
            cube([esp_pad_len + 0.01, esp_pad_w, esp_pad_h + esp_pcb_t]);
            // PCB pocket, open at the USB end
            translate([esp_ledge, esp_ledge, esp_pad_h])
                cube([esp_pkt_len + esp_usb_gap + 1, esp_pkt_w, esp_pcb_t + 1]);
            // Underside clearance (leaves the ledge)
            translate([2 * esp_ledge, 2 * esp_ledge, 1.0])
                cube([esp_pkt_len - 2 * esp_ledge, esp_pkt_w - 2 * esp_ledge, esp_pad_h]);
            // Wire escape through the back wall, centred
            translate([-1, (esp_pad_w - esp_wire_slot_w) / 2, 1.0])
                cube([2 * esp_ledge + 1.01, esp_wire_slot_w, esp_pad_h + esp_pcb_t]);
        }
}

// Slots that free each clip arm from the pad (both ends and its inner face),
// down to the top face so the arm is rooted there
module esp_clip_slots() {
    for (side = [0, 1])
        translate([esp_clip_x, out_w / 2, 0]) mirror([0, side, 0])
            translate([0, -out_w / 2 + esp_pad_y, top_t]) {
                for (s = [-1, 1])
                    translate([s * (esp_clip_w + esp_clip_slot) / 2 - esp_clip_slot / 2, -1, 0])
                        cube([esp_clip_slot, esp_ledge + esp_clip_slot + 1, esp_pad_h + esp_pcb_t + 1]);
                translate([-esp_clip_w / 2 - esp_clip_slot, esp_ledge, 0])
                    cube([esp_clip_w + 2 * esp_clip_slot, esp_clip_slot, esp_pad_h + esp_pcb_t + 1]);
            }
}

// Clip arm extension above the pad plus its hook over the board edge
module esp_clips() {
    p = esp_clr / 2 + esp_clip_catch;      // hook reach from the pocket wall
    for (side = [0, 1])
        translate([esp_clip_x, out_w / 2, 0]) mirror([0, side, 0])
            translate([0, -out_w / 2 + esp_pad_y, 0]) {
                translate([-esp_clip_w / 2, 0, esp_face_z - 0.01])
                    cube([esp_clip_w, esp_ledge, esp_clip_clr + esp_clip_flat + p + 0.01]);
                translate([0, esp_ledge, 0])
                    hook(esp_clip_w, p, esp_face_z + esp_clip_clr, esp_clip_flat);
            }
}

// Hook profile in (d = distance in from the wall, z), extruded along x, centred.
// Flat catch face at zc (a small overhang when printing — prints unsupported),
// 45° lead-in toward the open side.
module hook(len, p, zc, flat) {
    rotate([90, 0, 90]) linear_extrude(len, center = true)
        polygon([[-0.01, zc], [p, zc], [p, zc + flat], [-0.01, zc + flat + p + 0.01]]);
}

// Rails the holder base rests on, one along each long wall, full holder length
module holder_rails() {
    for (y = [wall - 0.01, out_w - wall - rail_w - (in_w - holder_w) / 2])
        translate([holder_pos_x, y, top_t - 0.01])
            cube([holder_len, rail_w + (in_w - holder_w) / 2 + 0.01, rail_h + 0.01]);
}

// Switch frame: origin at the switch centre on the outer top face, x along the
// switch's long axis
module sw_place() {
    translate([bay_mid_x, out_w / 2, 0]) rotate([0, 0, switch_across ? 90 : 0]) children();
}

// Switch screw pilots, from the outside right through the top face and the blocks
module sw_pilots() {
    sw_place() for (s = [-1, 1])
        translate([s * sw_pilot_pitch / 2, 0, -1])
            cylinder(d = sw_pilot_d, h = top_t + sw_block_h + 2);
}

// Blocks under the top face that the switch screws bite into (across the box they
// run into the side walls)
module switch_blocks() {
    sw_place() for (s = [-1, 1])
        mirror([s < 0 ? 1 : 0, 0, 0])
            translate([sw_block_in, -sw_block_w / 2, top_t - 0.01])
                cube([sw_block_out - sw_block_in, sw_block_w, sw_block_h + 0.01]);
}

module snap_lips() {
    for (x = [holder_pos_x + lip_inset, holder_end_x - lip_inset]) {
        translate([x, wall, 0]) hook(lip_len, lip_p, z_catch, lip_flat);
        translate([x, out_w - wall, 0]) mirror([0, 1, 0]) hook(lip_len, lip_p, z_catch, lip_flat);
    }
}

// Stair side profile in (u = distance out from the end wall, v = height above the
// walkway floor): step k (1 .. step_n - 1) has its tread at k * step_h and reaches
// (step_n - k) * step_d out. Starts at u = -corner_r to fill the box's rounded corners.
module stair_2d(inset = 0, u0 = -corner_r) {
    for (k = [1 : step_n - 1])
        translate([u0, -1]) square([(step_n - k) * step_d - inset - u0, k * step_h - inset + 1]);
}

// Hollow steps, open at the bottom, in print coordinates (top face at z = 0).
// usb_end = true: beyond x = out_len; false: beyond x = 0 (mirrored).
module steps(usb_end) {
    m = usb_end ? [[1, 0, 0, out_len], [0, 0, 1, 0], [0, -1, 0, out_h]]
                : [[-1, 0, 0, 0],       [0, 0, 1, 0], [0, -1, 0, out_h]];
    multmatrix(m) difference() {
        intersection() {
            linear_extrude(out_w) stair_2d();
            translate([-corner_r - 1, 0, -1]) cube([step_ext + corner_r + 2, out_h, out_w + 2]);
        }
        translate([0, 0, step_shell]) linear_extrude(out_w - 2 * step_shell)
            stair_2d(step_shell, 0);
    }
}

module base() {
    difference() {
        union() {
            rounded_box(out_len, out_w, out_h, corner_r);
            steps(true);
            steps(false);
        }
        translate([wall, wall, top_t]) cube([in_len, in_w, in_h + 1]);

        // USB-C opening, centred on the board, carried through the USB-end steps
        translate([out_len - wall - 1, esp_pad_y + esp_pad_w / 2 - usb_hole_w / 2,
                   usb_z - usb_hole_h / 2])
            cube([wall + step_ext + 2, usb_hole_w, usb_hole_h]);

        // Strip wire notches through both long walls, open at the bottom edge
        translate([bay_mid_x - wire_notch_w / 2, -1, out_h - wire_notch_h])
            cube([wire_notch_w, out_w + 2, wire_notch_h + 1]);

        // Power switch: cutout for the body + screw pilots through the top face
        sw_place() cube([sw_cut_l, sw_cut_w, 3 * top_t], center = true);
        sw_pilots();
    }
    snap_lips();
    holder_rails();
    difference() {
        switch_blocks();
        sw_pilots();
    }
    difference() {
        esp_pad();
        esp_clip_slots();
    }
    esp_clips();
}

// ════════════════════════════════════════════════════════════════════════
//  OUTPUT
// ════════════════════════════════════════════════════════════════════════

if (part == "base") base();

if (part == "assembly") rotate([180, 0, 0]) {   // the right way up
    color("dimgray") base();
    %translate([holder_pos_x, (out_w - holder_w) / 2, holder_z])
        cube([holder_len, holder_w, holder_h]);
    %translate([holder_pos_x + (holder_len - bms_len) / 2, (out_w - bms_w) / 2, holder_z - bms_t])
        cube([bms_len, bms_w, bms_t]);
    %translate([esp_pad_x + esp_ledge, esp_pad_y + esp_ledge, top_t + esp_pad_h])
        cube([esp_len, esp_w, esp_pcb_t]);
    %sw_place() {                                // z = 0 is the outer top face
        translate([0, 0, -switch_plate_t / 2])
            cube([switch_plate_l, switch_plate_w, switch_plate_t], center = true);
        translate([0, 0, switch_body_d / 2])
            cube([switch_body_l, switch_body_w, switch_body_d], center = true);
        translate([0, 0, -switch_plate_t - switch_slider_h / 2])
            cube([switch_slider_l, switch_slider_w, switch_slider_h], center = true);
    }
}
