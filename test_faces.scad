bx = 33.5; bL = 66.5; bz = 33;
paroi = 2.5; pcb_z = 24; bouton_z = 9;
b1_y=8; b1_d=13; b2_y=22; b2_d=13; b3_y=35; b3_d=8;

difference() {
  cube([bx, bL, bz]);
  translate([paroi, paroi, pcb_z])
    cube([28.5, 61.5, 10]);
  translate([(bx-11)/2, -0.1, 21-3.25])
    cube([11, 3.5, 6.5]);
  // B1 sur face DROITE (X=bx)
  translate([bx - paroi/2, b1_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b1_d, h=paroi+2, center=true);
  translate([bx - paroi/2, b2_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b2_d, h=paroi+2, center=true);
  translate([bx - paroi/2, b3_y, bouton_z])
    rotate([0, 90, 0])
      cylinder(d=b3_d, h=paroi+2, center=true);
}

// Marqueurs de face
color("red") translate([bx/2, bL/2, bz]) cube([0.5,0.5,5]);  // HAUT
color("blue") translate([bx, bL/2, bz/2]) cube([5,0.5,0.5]);  // DROITE
color("green") translate([0, bL/2, bz/2]) cube([5,0.5,0.5]);  // GAUCHE
