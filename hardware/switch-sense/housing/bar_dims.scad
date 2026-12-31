// Hickok 539A push-button bank: shared dimensions of the steel bar.
// Included by bar.scad and housing.scad so the two cannot drift apart.
// Sources and caveats are in the header of bar.scad.

bar_len     = 166;       // measured
bar_w       = 10.0;
bar_t       = 2.0;       // thickness at the centre strip
crown_w     = 2.65;      // rounded crown along each edge
crown_h     = 0.5;       // above the centre strip
pitch       = 19.05;     // 3/4 inch

flag_w      = 4.1;       // flag size across the bar
flag_t      = 0.060 * 25.4;   // 1.52 mm along the bar, calipers on the flags themselves
slot_clear  = 0.2;       // total slot clearance across the bar, split evenly
slot_clear_t = 0.1;      // total slot clearance along the bar: the real slots are a close fit on the flags
flag_rest    = 1.0;      // flag tip above the centre strip, button released
flag_pressed = 6.5;      // flag tip above the centre strip, button fully pressed
flag_len     = 10.5;     // length of the sample flag blade; it stays 2 mm proud of the front face when pressed

pocket_w    = 0.131 * 25.4;   // 3.33 mm across the bar, calipers on the mould tab
pocket_l    = 0.050 * 25.4;   // 1.27 mm along the bar, calipers on the mould tab
pocket_d    = 1.5;       // blind

rivet_d     = 0.184 * 25.4;   // 4.67 mm, nearly fills the 4.7 mm strip between the crowns
rivet_h     = 1.0;
rivet_inset = 3.0;       // dome centre from each end

// Slots for P1, P2, P3, P4 free, P4 lock, P5, P6, P7 sit at these half-pitches.
flag_x   =[for (k = [-7 : 2 : 7]) k * pitch / 2];
// Pockets: P1-P2, between the P4 halves, P4 lock-P5, P6-P7.
pocket_x = [-3 * pitch, 0, pitch, 3 * pitch];
