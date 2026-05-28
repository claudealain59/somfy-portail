bx = 33.5; bL = 66.5; bz = 33;
paroi = 2.5;
pcb_z = 24;
bouton_z = 9;
b1_y = 8; b1_d = 13;
b2_y = 22; b2_d = 13;
b3_y = 35; b3_d = 8;

difference() {
  cube([bx, bL, bz]);
  // Cavite PCB
  translate([paroi, paroi, pcb_z])
    cube([28.5, 61.5, 10]);
  // USB
  translate([(bx-11)/2, -0.1, 21-3.25])
    cube([11, 3.5, 6.5]);
  // Bouton 1 - sur face DROITE (X=bx)
  translate([bx - paroi/2, b1_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b1_d, h=paroi+2, center=true);
  // Bouton 2
  translate([bx - paroi/2, b2_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b2_d, h=paroi+2, center=true);
  // Bouton 3
  translate([bx - paroi/2, b3_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b3_d, h=paroi+2, center=true);
}
