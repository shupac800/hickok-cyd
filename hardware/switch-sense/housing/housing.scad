// Hickok 539A push-button bank: glue-on housing for eight emitter/detector pairs.
// It sits on the back face of the bar. Each flag rises into its own chimney and
// breaks a beam that runs along the bar between an emitter pocket and a detector
// pocket. The parts drop in from the top with their leads pointing away from the
// bar, into a long thin PCB that lies on top of the housing.
//
// Light sealing: the chimneys run right through the housing. The PCB is their
// lid, and the bar closes their base: a skirt round each chimney comes down
// onto the crowns at the glue gap, so glue (or the close fit alone) shuts the
// gap between housing and bar there. The PCB therefore needs solid copper on
// its housing side over the chimneys and pockets, and must seat flat.
//
// Build:  openscad -o housing.stl housing.scad
//         openscad -D "show=\"pcb\"" -o pcb.stl housing.scad      (board mockup)
//         openscad -D coupon_flags=2 -o housing_coupon_p1p2.stl housing.scad   (P1 and P2 only)
//         openscad -D "show=\"clash\"" -o clash.stl housing.scad   (must come out empty)
//
// Coordinates are those of bar.scad: X along the bar from its centre, +X toward
// P7; Y across; the centre strip of the bar's back face is at Z = bar_t.
// Heights named *_above are measured from that centre strip.
//
// Print it upside down, PCB face on the bed. The only overhangs are the zip-tie
// tunnels, which carry their own break-out posts (knock them out before fitting ties).

include <bar_dims.scad>
use <bar.scad>

show = "housing";        // "housing", "pcb" (board mockup), "assembly" (bar, housing, board) or "clash"
coupon_flags = 0;        // if above zero, keep only this many flags of the housing, from the P1 end

// ---- flag travel -----------------------------------------------------------
flag_rest_above    = flag_rest;     // flag tip at rest (bar_dims)
flag_latched_above = flag_pressed;  // flag tip fully pressed (bar_dims)
overtravel         = 1.5;   // allowance above the pressed height

// ---- optics ----------------------------------------------------------------
beam_above   = 3.5;      // beam axis above the centre strip
// The aperture is a square on its corner (a diamond), corner to corner
// aperture_d both along the flag's travel and across the bar. Every face is at
// 45 degrees, so it prints without a bridge whichever way up the housing is
// printed; the first coupon's flat-topped 1.0 x 2.0 slit strung across. At 2.3
// it clears the whole lens (about 1.5 mm) with the lens anywhere in its
// tolerance, and its side corners stay just inside the 2.4 mm lens channel.
aperture_d   = 2.3;      // diamond aperture, corner to corner
aperture_margin = 1.0;   // least distance from the aperture to the flag tip at rest and fully pressed

// ---- emitter and detector package (side-looking, leads up) ------------------
// Lite-On LTE-302 emitter and LTR-301 phototransistor. The two packages are
// identical, so one pocket shape serves both. Figures are the largest permitted
// dimensions from the Lite-On sheets (LTE-302 DS-50-92-0009 rev B, LTR-301
// DS-50-93-0013 rev D): body 4.40 +/-0.2 wide, 1.50 +/-0.2 thick, 5.72 +/-0.2
// tall, with a dome lens standing 0.75 +/-0.1 proud of the front face, its
// centre 1.22 +/-0.1 from the tip and 2.20 (+/-0.25, general tolerance) from
// the side. The flat body sits in a slot; the dome slides down a channel in
// the slit wall, and the body's front face closes that channel. The part
// rests on the pocket floor; the floor sets the beam height, not the PCB.
// Neither sheet dimensions the lens diameter (it scales to about 1.5 mm) or
// where the leads sit across the body thickness (drawn centred).
// The earlier onsemi QEE113/QSE113 pocket is in the git history.
part_w       = 4.60;     // across the bar
part_t       = 1.70;     // flat body, along the bar
part_t_nom   = 1.50;     // nominal body thickness, for placing the leads
part_h       = 5.92;     // along the leads
part_axis    = 1.22;     // optical axis above the tip of the body (the end away from the leads)
part_lead    = 0.75;     // lead centre from the back face of the body (taken as mid-thickness)
part_fit     = 0.15;     // total clearance added to part_w and part_t (the largest permitted part)
lens_proud   = 0.85;     // dome height above the front face
lens_fit     = 0.10;     // clearance beyond the dome in the channel depth
lens_ch_w    = 2.4;      // channel width: 1.7 mm dome, +/-0.25 lens position, a little air

// ---- housing body ----------------------------------------------------------
chimney_fit  = 0.5;      // total clearance of the flag in its chimney, along the bar
chimney_l    = flag_t + chimney_fit;  // flag chimney along the bar (flag_t is 0.060 inch)
chimney_w    = 5.0;      // flag chimney across the bar (flag is flag_w)
plate        = 0.8;      // what is left of the slit wall behind the lens channel; the slit goes through it
open_top     = true;     // chimneys run through to the PCB seat and the PCB is their lid
roof         = 0.6;      // open_top: extra flag headroom below the PCB; otherwise a printed roof this thick
skirt_margin = 1.0;      // skirt round each chimney base, this far beyond the chimney along the bar
end_wall     = 1.2 + 0.1 * 25.4;   // each end lengthened 0.1 inch on 9 December 2026 (was 1.2)
tongue_fit   = 0.2;      // total clearance of the tongue between the crowns
wing_gap     = 0.2;      // glue gap between the saddles and the crowns, all round the curve
peg_fit      = 0.2;      // total clearance of each locating peg in its pocket
// Pegs raised 0.8 mm (1.2 to 2.0) on 9 December 2026 at David's request. bar_dims gives the
// pockets as 1.5 mm blind, not a measured depth; if that is right the pegs now hold the
// housing 0.5 mm off the strip (show="clash" is no longer empty). Check the seat on the rail.
peg_h        = 2.0;
glue_pad_l   = 8.0;      // length of each glue land on the crowns, centred in a gap
relief       = 0.6;      // extra air under the wings between lands and skirts, a break for wicking glue
strip_gaps   = [2, 5];   // gap indices (0 = P1-P2) left without glue lands: steel strips sit there

// ---- PCB screws ------------------------------------------------------------
// #6-19 x 3/8 inch (9.525 mm nominal under-head) plastic thread-rolling. David measured
// 0.1375 inch (3.49 mm) across the threads, 9 December 2026.
// Stack: a 2.0 mm printed spacer UNDER EACH HEAD (screw_spacers_snap4.scad), on the PCB,
// PCB flush on its optical seat. Do not raise the PCB off the seat.
// Pilot: a thread-forming bore about 83 % of the thread diameter (prints about 2.9 mm),
// then a long cone so the last pilot_cone of travel forms threads into a narrowing hole.
// The hole bottoms where a nominal 3/8 inch screw ends through PCB and spacer.
screw_gaps   = [0, 2, 4, 6];
screw_od     = 0.1375 * 25.4;   // 3.49 mm, measured
pilot_d      = 3.0;      // modelled; a 0.2 mm nozzle prints small holes about 0.1 mm under
pilot_tip_d  = 2.0;      // diameter at the bottom of the cone
pilot_cone   = 1.5;      // cone length at the bottom of the pilot
pilot_lead   = 0.25;
screw_len    = 9.525;
screw_len_tol = 0.762;   // conservative +.030 inch generic length allowance
spacer_t     = 2.0;
spacer_od    = 0.250 * 25.4;
spacer_id    = 0.148 * 25.4;

// ---- zip-tie tunnels ---------------------------------------------------------
// Transverse tunnels between optical groups 2-3, 4-5 and 6-7 (P2-P3, the two P4 halves,
// P5-P6), between the screw gaps. A tie goes through, down both sides and under the
// bar. Each tunnel carries a row of thin posts so its roof prints; knock them out.
tie_gaps     = [1, 3, 5];
tie_w        = 2.85;     // along the bar: snug on 0.100 in (2.54 mm) ties; prints about 2.75,
                         // about 0.1 mm a side, so the housing cannot slide along the rail once tied
tie_h        = 1.8;      // tunnel height: 1.0-1.2 mm thick ties
// Tunnel floor above the centre strip, per tunnel. Where a gap has a glue land the
// saddle sits under the floor; a strip gap has only the upper block (from
// crown_h + wing_gap + relief = 1.3 mm), so its floor is raised to keep about 1.2 mm
// of plastic over the open gap (6-7 raised 1.8 -> 2.5 on 9 December 2026).
tie_land_z   = 1.8;      // floor where a glue land is under the tunnel
tie_strip_t  = 1.2;      // plastic under the floor at a strip gap
function tie_z(i) = len(search(i, strip_gaps)) == 0 ? tie_land_z : crown_h + wing_gap + relief + tie_strip_t;
tie_post     = 0.8;      // break-out post, square
tie_post_y   = [-3.75, -1.25, 1.25, 3.75];

// ---- PCB mockup ------------------------------------------------------------
// A stand-in for the board, for checking the stack: same outline as the
// housing, clearance holes for the screws and a hole for every lead.
pcb_t        = 0.063 * 25.4;  // 1.6 mm board
pcb_screw_d  = 4.5;      // #6 loose clearance (hand-etch board, 9 December 2026); threads grip plastic only
pcb_lead_d   = 0.9;      // for a 0.5 mm square lead

pilot_depth  = screw_len - pcb_t - spacer_t;   // 5.925 mm: nominal screw tip at the cone bottom

eps = 0.01;
$fn = 48;

chimney_above = flag_latched_above + overtravel;
top_above     = chimney_above + roof;            // PCB seat
pk_l          = part_t + part_fit;
pk_w          = part_w + part_fit;
pk_floor      = beam_above - part_axis;          // pocket floor above the centre strip
lens_ch_d     = lens_proud + lens_fit;           // lens channel depth into the slit wall
wall          = lens_ch_d + plate;               // whole slit wall, chimney to body slot
pk_off        = chimney_l / 2 + wall;            // body slot near face, from the flag centre
half_len      = flag_x[7] + pk_off + pk_l + end_wall;
tongue_w      = bar_w - 2 * crown_w - tongue_fit;
gap_x         = [for (i = [0 : 6]) (flag_x[i] + flag_x[i + 1]) / 2];
lead_off      = pk_off + part_t_nom - part_lead;  // lead row from the flag centre, nominal body pushed against the slit wall

screw_x       = [for (i = screw_gaps) gap_x[i]];

assert(top_above - pk_floor >= part_h, "part body would stand proud of the PCB seat");
assert(aperture_d <= lens_ch_w && lens_ch_w + 2 <= pk_w, "lens channel must be at least as wide as the aperture and leave lands for the body face");
assert(aperture_d + 1.5 <= flag_w, "aperture is too wide for the flag to cover with overlap each side");
assert(beam_above - aperture_d / 2 >= flag_rest_above + aperture_margin, "flag at rest is too close to the aperture");
assert(beam_above + aperture_d / 2 <= flag_latched_above - aperture_margin, "pressed flag does not clear the top of the aperture by enough");
assert(beam_above - aperture_d / 2 >= pk_floor, "aperture reaches below the lens channel floor");
echo(str("aperture: diamond ", aperture_d, " mm corner to corner, ", beam_above - aperture_d / 2, " to ", beam_above + aperture_d / 2, " mm above the centre strip, area ", aperture_d * aperture_d / 2, " mm2"));
assert(top_above - pilot_depth >= 2, "pilot hole leaves too little material under it");
assert(pitch / 2 - pk_off - pk_l - pilot_d / 2 >= 2, "pilot hole is too close to a part pocket");
assert(pilot_d < screw_od && pilot_tip_d < pilot_d && pilot_cone < pilot_depth);
assert(top_above - (screw_len + screw_len_tol - pcb_t - spacer_t) >= 1.5,
       "a long screw leaves too little plastic above the bar");
assert(pitch / 2 - pk_off - pk_l - tie_w / 2 >= 2, "tie tunnel is too close to a part pocket");
for (i = tie_gaps) assert(tie_z(i) >= crown_h + wing_gap + relief && tie_z(i) + tie_h <= top_above - 2, "tie tunnel outside the solid band");
echo(str("PCB screw holes at X = ", screw_x, " mm, Y = 0"));
echo(str("#6 pilot ", pilot_d, " mm (", pilot_d / screw_od * 100, " % of the measured thread) x ", pilot_depth,
         " deep, last ", pilot_cone, " mm a cone to ", pilot_tip_d, " mm; floor above the bar ",
         top_above - pilot_depth, " mm nominal, ", top_above - pilot_depth - screw_len_tol, " mm with a long screw"));
echo(str("zip-tie tunnels at X = ", [for (i = tie_gaps) gap_x[i]], " mm, ", tie_w, " x ", tie_h,
         " mm, floors ", [for (i = tie_gaps) tie_z(i)], " mm above the centre strip"));
echo(str("housing length ", 2 * half_len, " mm, PCB seat ", top_above, " mm above the centre strip"));
echo(str("pocket ", pk_l, " x ", pk_w, " mm, floor ", pk_floor, " mm above the centre strip"));
echo(str("lead rows at +/-", lead_off, " mm from each flag centre, leads at Y = +/-1.27 mm"));

// Cross-section of the two saddles, in (Y, Z) above the centre strip: the space
// under the wings, less the crown profile of bar.scad grown by the glue gap.
module saddles() {
    for (s = [-1, 1]) scale([s, 1])
        difference() {
            translate([tongue_w / 2 - eps, 0])
                square([bar_w / 2 - tongue_w / 2 + eps, crown_h + wing_gap + relief + eps]);
            translate([(bar_w - crown_w) / 2, 0])
                scale([crown_w / 2 + wing_gap, crown_h + wing_gap]) circle(1, $fn = 96);
        }
}

module body() {
    // Upper block, clear of the crowns everywhere.
    translate([-half_len, -bar_w / 2, crown_h + wing_gap + relief])
        cube([2 * half_len, bar_w, top_above - crown_h - wing_gap - relief]);
    // Tongue that seats on the centre strip between the crowns.
    translate([-half_len, -tongue_w / 2, 0])
        cube([2 * half_len, tongue_w, crown_h + wing_gap + relief + eps]);
    // Glue lands: mid-gap only, the wings come down as saddles that follow the
    // rounded crowns at a constant glue gap.
    for (i = [0 : 6])
        if (len(search(i, strip_gaps)) == 0)
            translate([gap_x[i], 0, 0])
                rotate([90, 0, 90]) linear_extrude(glue_pad_l, center = true) saddles();
    // Skirts: the same saddle section round the base of every chimney, so the
    // chimney is closed down to the crowns on both sides.
    for (x = flag_x)
        translate([x, 0, 0])
            rotate([90, 0, 90]) linear_extrude(chimney_l + 2 * skirt_margin, center = true) saddles();
    // Locating pegs.
    for (x = pocket_x)
        translate([x - (pocket_l - peg_fit) / 2, -(pocket_w - peg_fit) / 2, -peg_h])
            cube([pocket_l - peg_fit, pocket_w - peg_fit, peg_h + eps]);
}

module cuts() {
    for (i = [0 : 7]) {
        x = flag_x[i];
        // Flag chimney, open at the bottom, and at the top too if open_top.
        translate([x - chimney_l / 2, -chimney_w / 2, -eps])
            cube([chimney_l, chimney_w, (open_top ? top_above + eps : chimney_above) + eps]);
        for (s = [-1, 1]) {
            // Part pocket, open at the top.
            translate([s > 0 ? x + pk_off : x - pk_off - pk_l, -pk_w / 2, pk_floor])
                cube([pk_l, pk_w, top_above]);
            // Lens channel in the slit wall, open at the top so the dome can slide down.
            translate([s > 0 ? x + chimney_l / 2 + plate : x - pk_off - eps, -lens_ch_w / 2, pk_floor])
                cube([lens_ch_d + eps, lens_ch_w, top_above]);
            // Diamond aperture through the plate between lens channel and chimney.
            translate([s > 0 ? x + chimney_l / 2 - eps : x - chimney_l / 2 - plate - eps, 0, beam_above])
                rotate([90, 0, 90]) linear_extrude(plate + 2 * eps)
                    polygon([[aperture_d / 2, 0], [0, aperture_d / 2], [-aperture_d / 2, 0], [0, -aperture_d / 2]]);
        }
    }
    // Pilot holes for the PCB screws, down from the PCB seat, with a conical bottom.
    for (x = screw_x)
        translate([x, 0, top_above - pilot_depth]) pilot();
    // Zip-tie tunnels, right across the housing.
    for (i = tie_gaps)
        translate([gap_x[i] - tie_w / 2, -bar_w / 2 - 1, tie_z(i)]) cube([tie_w, bar_w + 2, tie_h]);
}

module pilot() {
    translate([0, 0, pilot_cone - eps]) cylinder(d = pilot_d, h = pilot_depth - pilot_cone + 2 * eps);
    cylinder(d1 = pilot_tip_d, d2 = pilot_d, h = pilot_cone);
    translate([0, 0, pilot_depth - pilot_lead])
        cylinder(d1 = pilot_d, d2 = pilot_d + 2 * pilot_lead, h = pilot_lead + eps);
}

// Break-out posts inside each tie tunnel, fused to floor and roof.
module tie_posts()
    for (i = tie_gaps, y = tie_post_y)
        translate([gap_x[i] - tie_post / 2, y - tie_post / 2, tie_z(i) - eps])
            cube([tie_post, tie_post, tie_h + 2 * eps]);

module housing() {
    // A coupon is cut through the solid beyond the last kept flag's outer pocket.
    cut_x = coupon_flags > 0 ? flag_x[coupon_flags - 1] + pk_off + pk_l + end_wall : half_len + 1;
    intersection() {
        translate([0, 0, bar_t]) union() { difference() { body(); cuts(); } tie_posts(); }
        translate([-half_len - 1, -bar_w, -5]) cube([cut_x + half_len + 1, 2 * bar_w, top_above + 20]);
    }
}

module pcb() {
    translate([0, 0, bar_t + top_above]) difference() {
        translate([-half_len, -bar_w / 2, 0]) cube([2 * half_len, bar_w, pcb_t]);
        for (x = screw_x)
            translate([x, 0, -eps]) cylinder(d = pcb_screw_d, h = pcb_t + 2 * eps);
        for (x = flag_x, s = [-1, 1], y = [-1.27, 1.27])
            translate([x + s * lead_off, y, -eps]) cylinder(d = pcb_lead_d, h = pcb_t + 2 * eps);
    }
}

if (show == "housing") housing();
if (show == "pcb") pcb();
if (show == "assembly") { housing(); color("silver") bar(); color("green") pcb(); }
if (show == "clash") intersection() { housing(); bar(); }

// Separate optional fit parts; the spacer sits on the PCB under the head.
module screw_spacer() difference() {
    cylinder(d=spacer_od,h=spacer_t);
    translate([0,0,-eps]) cylinder(d=spacer_id,h=spacer_t+2*eps);
}
// Three pilots, 0.1 mm below, at and above pilot_d, left to right, each with the cone bottom.
module screw_test_coupon() difference() {
    cube([54, 14, top_above]);
    for (i = [0 : 2]) translate([9 + 18 * i, 7, top_above - pilot_depth])
        let(d = pilot_d - 0.1 + 0.1 * i) {
            translate([0, 0, pilot_cone - eps]) cylinder(d = d, h = pilot_depth - pilot_cone + 2 * eps);
            cylinder(d1 = pilot_tip_d, d2 = d, h = pilot_cone);
            translate([0, 0, pilot_depth - pilot_lead])
                cylinder(d1 = d, d2 = d + 2 * pilot_lead, h = pilot_lead + eps);
        }
}
if(show=="spacer") screw_spacer();
if(show=="screw-coupon") screw_test_coupon();
