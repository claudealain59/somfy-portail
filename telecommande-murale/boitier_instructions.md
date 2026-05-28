# Boitier 3D - Télécommande Portail Somfy

## Dimensions Ideaspark VR:2.1
- **PCB** : 28 × 61 × 1.6 mm
- **Fenêtre OLED active** : 21.7 × 10.9 mm (centrée à X=14, Y=14) avec chanfrein 45°
- **Passage USB** : 11 × 6.5 mm (centré Z=21 mm du fond)
- **Boîtier final** : 33.5 × 66.5 × 33 mm (avec parois de 2.5 mm)

## Boutons sur le couvercle (dessus)
| Bouton | Diamètre | Position X | Position Y |
|--------|----------|-----------|-----------|
| FLASH  | 4 mm     | 8 mm      | 55 mm     |
| RST    | 4 mm     | 20 mm     | 55 mm     |

## Boutons externes (face latérale droite)
| Bouton | Diamètre | Position Y | Centre Z |
|--------|----------|-----------|----------|
| OUVRIR (B1) | 13 mm | 8 mm  | 9 mm (15mm sous PCB) |
| FERMER (B2) | 13 mm | 22 mm | 9 mm (15mm sous PCB) |
| STOP (B3)   | 8 mm  | 44 mm | 9 mm (15mm sous PCB) |

Tous les boutons sont centrés à Z=9 mm du fond, soit 15 mm sous la face inférieure du PCB (lui-même à Z=24 mm).

## Structure
- **Intérieur creux** de bas en haut pour laisser passer les connecteurs (pins du PCB)
- **2 glissières latérales** (1.7 × 61.5 × 2.2 mm) à Z=24 mm pour supporter le PCB
- Le PCB repose sur les glissières, ses connecteurs pendent librement dans le creux
- Les boutons traversent la paroi droite dans la zone creuse (Z=9 mm)

## OpenSCAD
1. Ouvrir `boitier.scad`
2. **F5** prévisualisation → **F6** rendu → **F7** export STL
3. Pour exporter séparément, commenter `dessous()` ou `dessus()` en bas du fichier

## Impression
- PLA ou PETG, couche 0.2 mm, remplissage 15%
- Aucun support nécessaire
- Jeu de 0.4 mm intégré
