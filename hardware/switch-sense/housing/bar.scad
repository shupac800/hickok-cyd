// Hickok 539A push-button bank: the steel bar the flags pass through.
// Reference model for fitting the printed sensor housing. Back face is up (+Z).
//
// Build:  openscad -o bar.stl bar.scad
//         openscad -D coupon_len=40 -o bar_coupon_40.stl bar.scad
//
// Origin: X = 0 at the centre of the bar, which is the pocket between the two
// P4 halves. +X runs toward P7. Y is across the bar. Z = 0 is the front face
// (button side); the centre strip of the back face is at Z = 2.
//
// Sources: measurements taken from a putty impression of the back face,
// December 2026. Pitch is taken as 3/4 inch. Bar length is as measured; it
// may really be 6 1/2 inch (165.1 mm). The flags are 0.060 inch thick by
// calipers on the flags themselves (the mould gave 1.25 mm, which was low),
// and the real slots are a close fit on them; the clearances are chosen
// figures, not measurements. The bar itself has only the slots. Sample flags
// for fitting are separate parts: P1 at rest and P2 fully pressed. The rivet
// diameter (0.184 inch) was set after comparing the first printed coupon
// with the real bar.
//
//         openscad -D "part=\"flag_rest\"" -o flag_p1_rest.stl bar.scad
//         openscad -D "part=\"flag_pressed\"" -o flag_p2_pressed.stl bar.scad

part        = "bar";     // "bar", "flag_rest" (sample flag at P1) or "flag_pressed" (sample flag at P2)
coupon_len  = 0;         // if above zero, keep only this length from the P1 end

include <bar_dims.scad>

$fn = 96;
eps = 0.01;

module section() {
    translate([-bar_w / 2, 0]) square([bar_w, bar_t]);
    for (s = [-1, 1])
        translate([s * (bar_w - crown_w) / 2, bar_t - eps])
            intersection() {
                scale([crown_w / 2, crown_h + eps]) circle(1);
                translate([-crown_w, 0]) square([2 * crown_w, 2 * crown_h]);
            }
}

module rivet() {
    r = (pow(rivet_d / 2, 2) + pow(rivet_h, 2)) / (2 * rivet_h);
    intersection() {
        translate([0, 0, rivet_h - r]) sphere(r);
        translate([-rivet_d, -rivet_d, 0]) cube([2 * rivet_d, 2 * rivet_d, rivet_h + eps]);
    }
}

module bar() {
    slot_l = flag_t + slot_clear_t;
    slot_w = flag_w + slot_clear;
    difference() {
        union() {
            rotate([90, 0, 90]) linear_extrude(bar_len, center = true) section();
            for (s = [-1, 1])
                translate([s * (bar_len / 2 - rivet_inset), 0, bar_t - eps]) rivet();
        }
        for (x = pocket_x)
            translate([x - pocket_l / 2, -pocket_w / 2, bar_t - pocket_d])
                cube([pocket_l, pocket_w, pocket_d + 1]);
        for (x = flag_x)
            translate([x - slot_l / 2, -slot_w / 2, -1])
                cube([slot_l, slot_w, bar_t + 2]);
    }
}

// A sample flag: a plain blade through slot i, its tip `above` the centre strip.
module flag(i, above) {
    translate([flag_x[i] - flag_t / 2, -flag_w / 2, bar_t + above - flag_len])
        cube([flag_t, flag_w, flag_len]);
}

if (part == "flag_rest")
    flag(0, flag_rest);
else if (part == "flag_pressed")
    flag(1, flag_pressed);
else if (coupon_len > 0)
    intersection() {
        bar();
        translate([-bar_len / 2 - 1, -bar_w, -1]) cube([coupon_len + 1, 2 * bar_w, bar_t + 10]);
    }
else
    bar();
