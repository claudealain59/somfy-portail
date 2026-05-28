bx = 33.5; bL = 66.5; bz = 33;
paroi = 2.5;

difference() {
  cube([bx, bL, bz]);
  // Cylindre sur la face droite
  translate([bx - paroi/2, 8, 10])
    rotate([0, 90, 0])
      cylinder(d=13, h=paroi+2, center=true);
}
