# Neopixel start lights — prompt history

## 1. Project brief (2026-11-04)

> I am creating an addition the Scalextric Dunlop bridge track accessory. It comprises 2 strips of 5 neopixels housed in a rectangular case which make the neopixels appear like 5 individual start lights. This housing will likely use black PLA for the main shell with some white PLA inserts to diffuse the light. A thin open grid in the user-facing side will make the LEDs look dark when unlit, but will allow most light through when illuminated. 2 of these housed neopixel strips will be used, one on each side of the bridge, In the centre of the footbridge section will be a separate print to house the 18650 battery, it's holder and an ESP32-C6 mini board from tenrobot. it will provide power and the brians for the lighting

## 2. Answers to design questions

> 1. 1 strip
> 2. 60/m
> 3. glued
> 4. 18650 holder 75.9 (+ space for wires), 20.9, 20.6 with battery fitted
> ESP32 26x18. It has charging built in but needs a voltage divider to detect cell low voltage levels
> 5. light housing size is based on the strip itself 84x10x2.70 with 5mm square LED chips. I want the circular light apeatures to be 10mm dia

First draft: `light_housing.scad` (housing / cover / diffuser) and `control_box.scad` (base / lid).

## 3. Recess the diffuser

> i want to diffuser to sit a little behind the grid so it is less visible, fulfilling the requirement of the lights should look dark when not illuminated

## 4. Silicone face profile

> the face where the LED strip sits needs to account for the curved-with-flattish-top profile of the silicone face of the strips

> These are marketed as the IP65 version as opposed to the IP67 version, which is the bare strip inserted into a silicone sleeve

> actually the whole surface is curved, though I suspect it is more curved at the edges. The overall thickness is approx 3mm

> poss 2.3mm thick at 2mm from the edge

> i would prefer the option to screw the back on. I have a range of small self tapping plastic screws

> put a countersink on the lid screwholes

## 5. Test print

> lets slice it for a test print with the 0.6mm nozzle. I may decide to switch to 0.4 or even 0.2 if i decide we need a finer "grid" for the light holes

> i just want to print the lightbox for now

> i anticipated the grid to be finer and only 1 layer deep

## 6. Test print 1 feedback

> observations on the print...
> The first layer is good as expected, though due to the amount of squish, the grill is approx 90% grill, 10% gap, though i would expect it to be very translucent due to the thinness. It was extremely fragile getting it off the built plate.
> The dimensions need a little adjustment because the measurements of my strip were not symettrical... the wired end had a longer end than the other end, so measuring from the center of the middle LED to the wired end of the strip is 43.6mm, so to align the strip accurately we should have allowed for a strip length of twice that.
> Print images attached. In file name order, they are: front view, front view with backlight showing transparency, side view - this is my biggest concern... it looks underextruded, and it looks like the internal structure has had an effect on the exterior face.

Changes: grid 2 layers (0.65) at 2.0 pitch; walls ≥ 2.0 everywhere (seat bores were leaving 1.4 mm); middle LED centred 43.6 mm from the wired end with a spacer at the far end.

## 7. Diffuser v1 feedback → cups

> the discs just look a bigger dia than i was expcting

> but the hole they are going in is less than 7mm. We cannot, in the current design, insert these in the front, which has a black grid over iot

> as they are, even without the front grid/grille, they are still bigger than the aperature. I was imagining cylinders inserted from the back. Testing the discs as they are in front of the LEDs, they are blocking too much light, though diffusion is good. The cylinder idea creates an internally reflexting surface in front of the LEDs before the light hits the closed bottom of the hollwo cyclinder

Changes: diffuser is now a white cup (11.0 OD, 1.3 wall, 0.6 face) inserted from the back, rim cut to the silicone profile so it seats on the strip. Seat bore 11.2 runs straight out the back; channel widened to 11.2 (housing 14.8 → 15.2 wide, 0.6 mm shallower); silicone-profile lands kept at 10.4 between the cups.

> they light up perfectly

Cup v2 confirmed on the LEDs: 0.65 mm face (goodface 0.6 nozzle: 0.2 + 0.45), 3.5 mm air gap. Housing v3 (11.2 seat bores, 15.2 wide) still to print.

> noye that the nominal dia is 11.08mm, with the squished foor being 11.70mm

Changes: seat bore 11.4 (diffuser_clr 0.4, cup still 11.0), 0.4 mm 45° chamfer on the cup face edge to absorb the goodface first-layer squish. Housing now 15.4 wide.

> the dia is 11.00 to 11.08, and the "chamfered" front is 11.18

Chamfered cups: body 11.00–11.08, face edge 11.18 (was 11.70 unchamfered). Fits the 11.4 seat with ~0.2 mm to spare even if the hole prints 0.1–0.2 small.

> note that we are now on the black pla. Schedule the print for tomorrow 8am

Added part = "plate" (housing + cover side by side). Housing v3 + cover sliced goodface / solid / 4 walls / 0.6 nozzle (51 min), scheduled 2026-11-09 08:00.

## 8. Diffuser cups v3 in PETG

> i want to print 5 individual light house diffusers, but in PETG, The last PLA ones were too tight a fit - the layer lines on both parts were interfering, I got one in the hole, and broke another, so scale them down a fraction

Changes: diffuser_clr 0.4 → 0.7 (cup 11.0 → 10.7 OD; seat bore unchanged at 11.4, since the housing is already printed). Only the diameter shrinks; face thickness and rim height are unchanged. Sliced goodface / solid / 0.6 nozzle / PETG (230 C, z_offset +0.08), about 7 min.

## 9. Housing v4 — mount on the Dunlop bridge, no cover

> the clear diffusers fit easily into the black light bar. I need to alter that black part. It will reuse the existing clear diffusers
> 1. no rear cover. it was flimsy. Instead i will mount the light bar directly to my Scalextric Dunlop bridge track accessory. It will be screwed from the rear, but the 2mm screws will need to screw in near the bottom of the light bar. Start with the center 3mm from the bottom edge, and the holes will need to be in the solid end part. The mounting screws will go through holes in the Dunlop bridge
> 2. The wires are now going to be soldered to the underside of the led strip. So we need and extra mm od depth to the light bar to allow the 3 wires to run behind the LED strip. I will drill a hole in the dunlop bridge for the cables. So we no longer need the cable routing in one end of the light bar.
> 3. I need a drilling template for the mounting holes. Pic and details to follow

Changes: cover, cover screws/countersinks and `plate` part removed. Wire gap behind the strip 1.0 → 2.0 (housing 12.6 deep). Wire notch and front solder-blob relief removed. Two blind 1.6 mm M2 pilots, 8 mm deep from the back, 2.75 mm in from each end (93.1 mm apart), 3 mm up from the bottom edge. `wired_end` picks which way round the bottom is. Diffuser cups unchanged (10.7 OD PETG). Drilling template: waiting on details.

> and the front grid lines should be removed

> remove all traces of the lines and grid in code

Changes: grid removed entirely (parameters, module, comments) — open 10 mm apertures. Cup face still 3.5 mm behind the front face (depth unchanged).

Housing v4 sliced goodface / solid / 4 walls / 0.6 nozzle / black PLA (~43 min) and printed 2026-11-15.

## 10. Drilling template

> The template is an arc with a staight bottom edge of 168mm. The arc, which i assume is circular, is symetrical with the bottom edge. THe arc touches both ends of that edge, and a point 22.5mm from the middle of the bottom edge.

> The light bar is centered horizontally (168mm edge), with the bottom edge of the light bar aligning with the 168mm bottom edge

Added `part = "template"` (`drill_template.stl`): 2 mm circular segment, 168 chord, 22.5 rise (r = 168.05). Two 2.2 mm drill guides at the bar's mount positions (93.1 apart, 3 mm up, centred), bar outline engraved 0.4 mm on the top face. Driven by the same parameters as the housing.

> the cable hole must clear the first 7mm from the bottom edge, and no part of the hole should be visible above the top of the light bar

Added a 6 mm cable hole at the wired end: spans 7–13 mm up (wire channel tops out at 13.4, bar at 15.4), centre 12.5 mm in from the bar's wired end = 36.8 mm right of the template centre seen from the front. "FRONT" engraved on the top face, since the template is no longer symmetric.

> centre the cable hole... keep the template symmetrical

Cable hole moved to the centre (still 7–13 mm up); "FRONT" marking removed. Wires run along the wire gap from the wired end to the centre.

Template printed: "The template fits perfectly." Second light bar printed from the same gcode.

## 11. Control box in the bridge walkway

> this box should fit in the walkway of the Dunlop bridge. the base of the walkway would place the bottom of the box 7mm above the bottom of the light bars. This box would then sit in between both light bars, one one either side of the gantry/walkway.

> i remeasured the width between the side panels, 27mm should do it (previous 27.8 was likely flexing of the plastic)
> usable walkway is 190mm, but shorter is better
> height is 25-48mm (it is circular). Keep the height low

Changes: holder ribs removed (the walls locate the holder) → 25.4 wide (0.8 clearance each side in the 27 walkway). Floor and lid 1.6 → 1.2, head clearance 1.5 → 1.0 → 24.0 tall with lid. End-wall cable exits replaced by a 6 mm notch in each long wall (up to 6.5 mm above the box bottom) at the holder/ESP wiring gap, which goes on the bridge centre line (89.4 mm from the battery end). Layout fixed inline (side-by-side can't fit the walkway). `show_lid` hides the lid in the preview.

> We can go up to 26mm for the width.
> The solid face will be the top facing one. Therefore without the clip on bottom cover, we do need to ensure that the batter holder is held in place, but can be removed by flexing the sides,
> The top face also needs a cutout for a small sliding power switch. I do not have it yet, but was listed as 23.5 x 7.6 x 18mm. I Suspect 25.5x7.6 is the size of the flat plate with the screwholes. Add the rectangular cutout for the switch body and 2 3mm holes for mounting. Take a best guess at the dimensions of the rectangular hole for the swoitch body, and we will adjust later

> (the esp32 board is 1.12mm)

Changes: box inverted — solid face up, open side down on the walkway floor, no lid (lid module removed). 26 wide. Two snap lips per long wall (8 mm long, 0.8 mm catch on the holder base edge, 45° lead-in) hold the holder; flex the walls to remove. Switch mounted across the top in the holder/ESP bay: body cutout 13 x 6.6 (guess), 2 × 3 mm holes at 19 mm pitch (guess). Bay widened to 9.6. Wire notches now open at the bottom edge. ESP PCB 1.12. Box 125.3 x 26 x 23.65; bay centre on the bridge centre line, 90.7 mm from the battery end.

> add clips for the ESP32 board.

> also i would like this box to be centered in the walkway, which means that the holes in the template need to be off-centre

Changes: ESP held by two flexible clip arms (one per long side of the pad, 6 mm wide, freed by 0.5 mm slots, rooted on the top face) with a 0.5 mm hook over the board edge. ESP pad raised 3 → 8 mm so the arms are long enough to flex (~1% strain). Box centred in the walkway: the bridge cable hole is now 28.05 mm off the bridge centre toward the box's USB end. `light_housing.scad` reads this from `control_box.scad` (`use` + `cable_hole_offset()`), so the template follows any box change. "USB →" arrow engraved on both template faces (it is used face up on one panel and face down on the other).

Control box v1 printed (goodface / balanced / 0.6 / black PLA 190 C, ~44 min).

> there is approximately 16mm of space between the end of the "box" which holds the esp32 and the end of the inserted battery holder. The switch cutout needs to be in the middle of this space - it is currently squashed up against the ESP32 holder. Although we don't have the actual size of the switch yet, the current design leaves no wiggle room.
> The ESP32 has some wires soldered to the underside of the board. they need an escape route in the center of the ESP32 holder's "back" wall (opposite the USB-C)

Changes: holder modelled against the battery end wall (`holder_end_gap = 0`; 17.6 mm modelled to the ESP pad vs ~16 measured). Switch and strip-wire notches now midway between the holder end and the ESP pad (5.5 mm clearance each side of the switch body; assert checks it). Cable hole offset in the template follows: 28.05 → 24.05 mm. 6 mm wire slot through the middle of the ESP pad's back wall, from the underside cavity floor up to the board.

## 12. Ornamental steps

> Can we make the entire box look ornamentally part of the Dunlop bridge. To do this we need to add steps to each end. These will be printed upside down so will need support when slicing. each step on the scalextric bridge is 4.5mm tall and 5.6mm deep, though these sizes are flexible

Changes: 4 steps at each end (5 risers floor → box top: 4.73 rise × 5.6 deep), hollow 2 mm shells open at the bottom, full box width. Box + steps 170.1 mm long (walkway 190; assert). USB-C opening carried through the USB-end steps as a tunnel. Box still centred, so the template cable-hole offset (24.05) is unchanged.

> will the opening for the usb-c connector accomodate a 11.6x6.3mm connector housing?

> yes, widen it to 12.6 x 7.0

Changes: USB opening 12.0 → 12.6 wide (7.0 high unchanged). Note: the plug housing must reach ~18 mm into the tunnel (socket ~24.7 mm in from the bottom step).

## 12. Cable slot instead of a hole

> or i cut a slot in the dunlop bridge wide enough to slide the neopixel strip through

> the led strips are 10mmx3mm, so a slot in the template would work well

Changes: the 6 mm cable hole is now a 13 x 5 rounded slot (`cable_slot_len`, `cable_slot_h`) along the bar, 7–12 mm up, still 24.05 mm off centre toward the USB end and hidden behind the bar. Both strips can be soldered and tested on the bench first, then fed end-on through the bridge, plain end first. To cut it, drill 5 mm at each end of the template slot and file out the web between. New assert checks that the strip's corners (plus 1.5 mm of solder joints) clear the rounded ends. `drill_template.stl` re-exported; the old `drill_template.gcode` is now out of date.

> remove the wording and outline of the box. Simpler will print faster

Changes: removed the engraved bar outline and the "USB →" marks (along with `tpl_engrave`, `tpl_line_w`, `tpl_mark_size` and `tpl_usb_mark`). Orient the template by the slot, which is always on the USB-end side. `drill_template.stl` re-exported.

## 13. Real switch, mounted inside; battery protection PCB

> Toggle switch 23.6x6.1 (flat flange). Fixing holes are 18.8mm apart. Body 16x7.7 (7 deep, + extra for pins and soldered wires). toggle slider 5.4 (long axis of switch) x 3.75 width and 5.2 height to peak of curved top
> I would prefer to mount the switch inside the battery box ... Extending the length of the battery box would be better so the switch fits lengthways. Since it will be mounted from the underside, we need blocks under the screwholes, with small pilot holes so that we can screw in with 2mm self tapping plastic screws from the underside. It is ok if the toggle part of the switch only just protrudes through the surface of the battery box.
> I also have a small battery protection PCB which I will glue to the flat bottom of the battery holder, which will then be placed PCB-down into our battery box. The PCB is 30x3.8 and will likely be 3.2mm thick once wires are soldered on. The inside base of the battery box ("roof" when installed switch-up) will need some standoffs to compensate for this extra depth, and the entire height of the battery box will need adjusting as well.

Changes: switch mounted inside, along the box: two 4.4 x 8 x 3 mm blocks under the top face at 18.8 mm pitch with blind 1.6 mm pilots (0.6 mm skin left on top); only a slider slot (5.4 + 3.0 travel guess + clearance, x 4.35) goes through the top. Slider stands 1.0 mm proud. Bay lengthened so the flange has 3 mm modelled clearance each end (1.4 mm real on the holder side, allowing for the 1.6 mm v1 shortfall): box 125.3 → 137.3 long, 182.1 with steps. Holder now goes in base (PCB) first onto two 3 mm rails along the walls, 3.5 mm tall (PCB 3.2 + 0.3), middle left clear for the PCB and wires. Snap lips now catch the holder's side-wall tops (`holder_wall_h`, 14 mm GUESS). Box 23.65 → 25.8 tall; steps 5.16 rise. Template cable-slot offset unchanged (24.05 — the bay grows symmetrically about it).

> the overall length needs to be the 190mm walkway minus the depth of 2 stair treads. Can this be done?

Changes: tread depth is now derived (`step_gap_treads = 2`): step_d = (190 − box length) / 10 = 5.27 (was 5.6), so box + steps = 179.46 = 190 − 2 treads. The box itself can't shrink (switch bay has only 1.4 mm to spare at the holder).

> Surely holder+battery height is the important bit at approx 21mm. The existing width of the battery box is snug enough to hold the battery holder whilst the whole thing is turned upside down, and the snap lips add extra security ... it does not need a firm and precise fit.
> The slider movement is 3.6mm

Changes: `holder_wall_h` guess removed; lips back at the open edge, just beyond the holder + cell (20.6) on its rails, as in v1. Box 25.8 → 27.15 tall (rails 3.5 + holder 20.6 + lip lead-in), steps 5.43 rise. Slider travel 3.6 → slot 9.6 x 4.35. Length unchanged (179.46).

> my screw options are m3x6 with a 4.8mm head - it just fits but is too deep, m2x4 with a 3.4mm head, which is barely bigger than the switch mounting hole. It might be worth moving the mounting holes 1mm further apart (0.5mm each side) so the screw head is guaranteed to catch on the flange

Changes: M2 x 4 chosen. Pilots at 19.8 pitch (`sw_pilot_pitch`), 0.5 outboard of the 18.8 flange holes; head now clears the switch body by 0.2 (it hit by 0.3 at 18.8). Blocks centred at ±9.6 so they stay inside the 23.6 flange (pilot 1.1 from the block end); length unchanged. Screw: 0.8 flange + 3.2 into a 3.6 deep pilot.

> actually, from a dry-fit, even the larger M3 screws cleared the body, and the screws ended up 20mm apart

Changes: `sw_pilot_pitch` 19.8 → 20.0 (measured). Blocks unchanged at ±9.6 (pilot 1.0 from the block end). Pilots still 1.6 for M2 x 4.

> the flange thickness is 0.4mm

Changes: `switch_plate_t` 0.8 → 0.4 (measured). M2 x 4 now goes 3.6 into the 3.6 deep pilot — exactly full depth, 0.6 skin left above. No geometry change.

> i want to switch to m2.3x5 since i am not confident about the tiny m2 screws having enough "grab". Make the blocks taller

Taller blocks inside would sink the slider below the top surface (every mm of grip costs a mm of slider).

> 1 and 3 ruin the good top surface. And all these options risk a screw failure pushing the entire switch into body ... Lets move the switch to the outside of the box. The flange, slider and screws stay outside and the blocks stay inside, and can be as deep as we like. A heavy handed user can then never push the switch into the cavity

> ensure the new rectangular hole in the top surface is big enough for the switch body to clear it

Changes: switch now mounted on the outside of the top face. Body cutout 16.6 x 8.3 (body 16 x 7.7, 0.3 clearance each side). M2.3 x 5 screws go down through the flange into 1.9 mm pilots that run right through the top face and 5 mm deep blocks inside (6.2 mm of plastic for 4.6 mm of thread, so they can't bottom). Pilots at 19.6 pitch (0.4 outboard of the flange holes) to leave a 0.55 mm web to the cutout; blocks run from the cutout edge to 1.2 mm past each pilot. Slider slot, blind pilots and skin removed. Box 137.6 long, 179.52 with steps (treads 5.24); template offset unchanged at 24.05.

> now the switch is on the outside, could the switch be 90degrees (sideways mounted?)

Changes: `switch_across = true` — switch long axis across the box (flange 23.6 on the 26 top, 1.2 each side; cutout 16.6 across the 22 inside). Screw blocks now merge into the side walls. All switch geometry placed through `sw_place()` so `false` restores the lengthways layout. The bay no longer needs the flange length: back to v1's 9.6 (`bay_min`, 17.6 modelled holder-to-ESP gap, for wiring room), so the box is 125.3 long again. Steps 4 → 5 per end (`step_n` 6) to fill 190 − 2 treads: 4.53 rise x 5.39 deep (bridge: 4.5 x 5.6), 179.2 total. Template offset still 24.05.

Control box v2 sliced goodface / balanced / 0.6 / black PLA 190 C, tree supports `-BuildplateOnly` (new `slice.ps1` switch), ~1 h 54 min; printed 2026-11-28.

> we didn't need supports for the snap lips

Note for reslices: even with build-plate-only supports, PrusaSlicer roots a tree on the bed through the switch body cutout and branches it to the two ESP-end snap lips. The lips print fine unsupported; next time block supports there (support blocker over the box interior, which means slicing from a 3MF rather than the STL).
