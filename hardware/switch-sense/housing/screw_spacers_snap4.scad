// Four #6 screw spacers in a 2 x 2 snap-apart set, for PETG on the Q2C (0.2 mm nozzle).
//
// Requested 9 December 2026: 2.0 mm tall (first drawn at 1.5 mm), 0.250 inch OD, bore = #6 major diameter
// (0.138 inch basic) + 0.010 inch diametral clearance = 0.148 inch.
// The housing notes call for a 3.0 mm under-head spacer (housing.scad spacer_t). At 2.0 mm a
// nominal 9.525 mm screw through 1.6 mm PCB leaves 0.575 mm at the bottom of the 6.5 mm pilot;
// a screw 0.030 inch over nominal bottoms by about 0.19 mm. Measure the screws.
//
// Each spacer joins its two neighbours by one thin tab at the bed face only, so the set
// handles as one part and each ring breaks or nips free with a small nub on its OD.

inch      = 25.4;
spacer_t  = 2.0;                    // height
spacer_od = 0.250 * inch;           // 6.350
screw_d   = 0.138 * inch;           // #6 basic major diameter, 3.505
clearance = 0.010 * inch;           // diametral, 0.254
spacer_id = screw_d + clearance;    // 0.148 inch, 3.759

gap       = 1.0;                    // clear space between neighbouring rings
tab_w     = 0.8;                    // tab width; the slicer trims 0.15 mm a side off layer 1
tab_h     = 0.3;                    // tab height: three 0.10 mm layers, bed face only
tab_in    = 0.3;                    // tab overlap into each ring wall

pitch = spacer_od + gap;
eps   = 0.01;
$fn   = 128;

assert((spacer_od - spacer_id) / 2 >= 1.0, "wall too thin for a 0.2 mm nozzle");
assert(tab_h < spacer_t);

module spacer() difference() {
    cylinder(d = spacer_od, h = spacer_t);
    translate([0, 0, -eps]) cylinder(d = spacer_id, h = spacer_t + 2 * eps);
}

// Tab from the centre of ring a to ring b, spanning only the gap plus the overlap.
module tab(a, b) {
    d   = b - a;
    len = norm(d);
    ang = atan2(d[1], d[0]);
    span = gap + 2 * tab_in;
    translate(a) rotate(ang)
        translate([spacer_od / 2 - tab_in, -tab_w / 2, 0]) cube([span, tab_w, tab_h]);
}

centres = [[0, 0], [pitch, 0], [pitch, pitch], [0, pitch]];

union() {
    for (c = centres) translate(c) spacer();
    for (i = [0 : 3]) tab(centres[i], centres[(i + 1) % 4]);
}

echo(str("spacer OD ", spacer_od, " mm, ID ", spacer_id, " mm (", spacer_id / inch,
         " in), wall ", (spacer_od - spacer_id) / 2, " mm, height ", spacer_t, " mm"));
echo(str("set footprint ", pitch + spacer_od, " mm square"));
