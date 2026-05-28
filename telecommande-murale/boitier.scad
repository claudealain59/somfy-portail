/**
 * BOITIER PORTAL SOMFY - Ideaspark VR:2.1
 * Boitier horizontal : ecran OLED + Flash/RST sur le dessus,
 * 3 boutons externes (2x Ø13 + 1x Ø8) sur la face droite.
 *
 * Regle les chiffres ci-dessous, puis F5 pour voir le rendu !
 */

// ══════════ A REGLER ══════════

// --- Carte PCB ---
carte_l  = 28;      // largeur PCB (mm)
carte_L  = 61;      // longueur PCB (mm)
carte_ep = 1.6;     // epaisseur PCB (mm)

// --- Parois ---
paroi    = 2.5;     // epaisseur des parois
dessus_h = 2.5;     // epaisseur du couvercle
jeu      = 0.5;     // jeu autour de la carte

// --- Position du PCB ---
pcb_z    = 24;      // dessous du PCB depuis le fond du boitier (mm)
composants_h = 5;   // espace libre au-dessus du PCB pour OLED/ESP (mm)

// --- Fenetre OLED (zone active) ---
ol_l = 21.7;        // largeur zone active (mm)
ol_h = 10.9;        // hauteur zone active (mm)
ol_x = 14;          // centre X (milieu des 28mm)
ol_y = 14;          // centre Y (distance depuis bord USB)
ol_c = dessus_h;    // chanfrein 45° (= epaisseur couvercle)

// --- Boutons Flash/RST sur le couvercle (trou Ø4mm) ---
flash_x = 8;   flash_y = 55;
rst_x   = 20;  rst_y   = 55;

// --- Boutons externes sur la face droite (X = bx) ---
// Centre Z : 15mm sous la surface inférieure du PCB
bouton_z = pcb_z - 15;   // = 9mm depuis le fond

b1_y = 8;   b1_d = 13;  // OUVRIR  - gros bouton Ø13
b2_y = 22;  b2_d = 13;  // FERMER  - gros bouton Ø13
b3_y = 44;  b3_d = 8;   // STOP    - petit bouton Ø8

// --- USB (face avant, Y=0) ---
us_z = 21;          // centre Z du passage USB (mm)
us_l = 11;          // largeur passage USB (mm)
us_h = 6.5;         // hauteur passage USB (mm)

// ══════════ CALCULS (ne pas toucher) ══════════

cavite_h = carte_ep + composants_h;   // hauteur de la cavite PCB
bx = carte_l + jeu + paroi*2;         // largeur externe boitier
bL = carte_L + jeu + paroi*2;         // longueur externe boitier
bz = pcb_z + cavite_h + dessus_h;     // hauteur totale boitier
$fn = 30;

// ══════════ DESSOUS (corps principal) ══════════

module dessous() {
  difference() {
    // Boitier plein
    cube([bx, bL, bz]);

    // Cavite INTERIEURE TOTALE (du fond jusqu'en haut)
    // pour laisser passer les connecteurs/Pines sous le PCB
    translate([paroi, paroi, 0])
      cube([carte_l+jeu, carte_L+jeu, bz + 1]);

    // Passage USB (face avant, Y=0)
    translate([(bx-us_l)/2, -0.1, us_z - us_h/2])
      cube([us_l, paroi+1, us_h]);

    // --- Trous boutons externes (face droite, X = bx) ---
    // Cylindres centres dans l'epaisseur de la paroi, orientes en X
    // Bouton 1 (OUVRIR) - Ø13
    translate([bx - paroi/2, b1_y, bouton_z])
      rotate([0, 90, 0])
        cylinder(d=b1_d, h=paroi+2, center=true);

    // Bouton 2 (FERMER) - Ø13
    translate([bx - paroi/2, b2_y, bouton_z])
      rotate([0, 90, 0])
        cylinder(d=b2_d, h=paroi+2, center=true);

    // Bouton 3 (STOP) - Ø8
    translate([bx - paroi/2, b3_y, bouton_z])
      rotate([0, 90, 0])
        cylinder(d=b3_d, h=paroi+2, center=true);
  }

  // ─── Glissieres laterales pour supporter le PCB ───
  translate([paroi, paroi, pcb_z])
    cube([1.7, carte_L+jeu, 2.2]);

  translate([bx - paroi - 1.7, paroi, pcb_z])
    cube([1.7, carte_L+jeu, 2.2]);
}

// ══════════ DESSUS (couvercle) ══════════

module dessus() {
  difference() {
    cube([bx, bL, dessus_h]);

    // Fenetre OLED avec chanfrein 45°
    // La zone active (21.7x10.9) est en bas, le chanfrein elargit vers le haut
    hull() {
      translate([ol_x-ol_l/2, ol_y-ol_h/2, -0.1])
        cube([ol_l, ol_h, 0.1]);
      translate([ol_x-(ol_l+2*ol_c)/2, ol_y-(ol_h+2*ol_c)/2, dessus_h+0.1])
        cube([ol_l+2*ol_c, ol_h+2*ol_c, 0.1]);
    }

    // Bouton Flash
    translate([flash_x, flash_y, -0.1])
      cylinder(d=4, h=dessus_h+1);

    // Bouton RST
    translate([rst_x, rst_y, -0.1])
      cylinder(d=4, h=dessus_h+1);
  }
}

// ══════════ RENDU ══════════

// Commente/decommente selon la partie a exporter
dessous();
translate([bx+5, 0, 0]) dessus();
