// Cord spool for the 28BYJ-48 stepper shaft (double-D, 5 mm dia, 3 mm across flats)
// Print orientation: motor-side flange on the bed, bore opening down. No supports needed.
// Measure YOUR shaft with calipers and edit the first block before printing.

part = "spool";          // "spool" or "test_fit" (short hub for checking the fit first)

// ---- Shaft (measure these) ----
shaft_d     = 5.0;       // shaft diameter
shaft_flat  = 3.0;       // distance across the two flats
shaft_len   = 8.0;       // usable shaft length sticking out of the box wall (measure!)
clearance   = 0.15;      // raise to 0.2-0.25 if the fit is too tight, lower if loose

// ---- Cord and drop ----
cord_d      = 1.5;       // cord diameter
drop_mm     = 500;       // how far the bowl must be lowered

// ---- Spool shape ----
drum_d      = 20;        // winding diameter; single layer keeps DROP_STEPS exact
flange_d    = 34;        // must be at least drum_d + 2 x (cord_d + 4)
flange_t    = 2.5;

turns       = drop_mm / (PI * drum_d);
drum_w      = ceil(turns + 1) * cord_d * 1.15 + 2;   // single layer, with a little spare room
hub_len     = shaft_len + 1;                         // blind bore: 1 mm of plastic closes the end

$fn = 96;

module bore_profile() {
    intersection() {
        circle(d = shaft_d + clearance);
        square([shaft_d + clearance + 1, shaft_flat + clearance], center = true);
    }
}

module spool() {
    difference() {
        union() {
            cylinder(d = flange_d, h = flange_t);                                  // motor-side flange
            translate([0, 0, flange_t]) cylinder(d = drum_d, h = drum_w);          // drum
            translate([0, 0, flange_t + drum_w]) cylinder(d = flange_d, h = flange_t); // front flange
            cylinder(d = drum_d, h = max(hub_len, flange_t + 1));                  // keeps hub solid around bore
        }
        translate([0, 0, -0.01]) linear_extrude(shaft_len + 0.01) bore_profile();  // double-D bore
        // cord anchor: axial hole through the front flange, knot on its outer face
        translate([(drum_d + flange_d) / 4, 0, flange_t + drum_w - 0.01])
            cylinder(d = cord_d + 0.8, h = flange_t + 0.02, $fn = 24);
    }
}

module test_fit() {
    difference() {
        cylinder(d = shaft_d + 6, h = shaft_len + 1);
        translate([0, 0, -0.01]) linear_extrude(shaft_len + 0.01) bore_profile();
    }
}

if (part == "spool") spool(); else test_fit();

echo(turns = turns, drum_width = drum_w, total_height = drum_w + 2 * flange_t);
echo(drop_steps = drop_mm / (PI * drum_d) * 4096);
