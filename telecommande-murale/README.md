# Télécommande Murale ESP8266 pour Portail Somfy

Contrôle mural physique pour portail Somfy Exavia 500, avec écran OLED et 3 boutons.

## Matériel

| Composant | Référence |
|-----------|-----------|
| Microcontrôleur | **ESP8266MOD Ideaspark 0.96" OLED VR:2.1** |
| Boutons poussoirs | 3x (normalement ouvert, momentané) |
| Câbles Dupont | Femelle-femelle |

## ⚠️ Pinout Ideaspark VR:2.1 — attention !

Le pinout de ce module est **trompeur** ! Le document fourni avec la carte indique :
- SDA = GPIO4 (D2), SCL = GPIO5 (D1) → **FAUX !**

En réalité, l'OLED utilise les pins **SPI matérielles** de l'ESP8266 :
- ✅ **SDA = GPIO12 (D6)**
- ✅ **SCL = GPIO14 (D5)**

### OLED intégré

| Signal | GPIO | Pin |
|--------|------|-----|
| SDA | **GPIO12** | **D6** |
| SCL | **GPIO14** | **D5** |
| Alimentation | 3.3V (direct) | — |
| Adresse I2C | 0x3C | — |

### Boutons poussoirs

Chaque bouton se connecte entre le GPIO et **GND** (`INPUT_PULLUP` → appui = LOW).

| Bouton | GPIO | Pin |
|--------|------|-----|
| **OUVRIR** | **GPIO13** | **D7** |
| **STOP** | **GPIO4** | **D2** |
| **FERMER** | **GPIO5** | **D1** |

> ⚠️ Les pins D5 et D6 ne sont **PAS** disponibles pour les boutons car utilisés par l'OLED.
> ⚠️ Les pins S0/SK/SC sont les lignes de la mémoire flash — ne pas y connecter de boutons.

### Schéma de câblage

```
ESP8266 IDEASPARK VR:2.1
┌──────────────────────────────────────┐
│                                      │
│  [D7]──┬─────┤ OUVRIR ├─────────────╮│
│  [D2]──┬─────┤ STOP   ├─────────────╴│ GND
│  [D1]──┬─────┤ FERMER ├─────────────╯│
│                                      │
│  OLED integre : SDA=D6  SCL=D5       │
│  (I2C 0x3C, alimente directement)    │
│                                      │
│  Alimentation : USB (5V)             │
└──────────────────────────────────────┘
```

## Initialisation OLED (code correct)

```cpp
Wire.begin(12, 14);  // SDA=GPIO12(D6), SCL=GPIO14(D5) ← crucial !
Adafruit_SSD1306 display(128, 64, &Wire, -1);
display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
```

> ❌ Pas besoin de GPIO16 pour l'alimentation.
> ❌ Pas besoin de parametres `false, false` dans begin().
> ❌ Ne pas utiliser GPIO4/GPIO5 pour l'I2C (ne fonctionne pas sur ce modele).

## Bibliothèques Arduino requises

| Bibliothèque | Installation |
|-------------|-------------|
| **Adafruit GFX** | Gestionnaire de bibliothèques |
| **Adafruit SSD1306** | Gestionnaire de bibliothèques |
| **NTPClient** | Gestionnaire de bibliothèques |

## Installation

1. Ouvrir `telecommande-murale.ino` dans Arduino IDE
2. Carte : **Generic ESP8266 Module** ou **NodeMCU 1.0 (ESP-12E Module)**
3. Flash Size : **4MB (FS:2MB OTA:~1019KB)**
4. Configurer `config.h` (WiFi, IP ESP32)
5. Compiler et téléverser

## Utilisation

| Bouton | Action | API |
|--------|--------|-----|
| **OUVRIR** (D7) | ❯ Ouvrir le portail | `command=up` |
| **STOP** (D2) | ■ Stop intermédiaire | `command=my` |
| **FERMER** (D1) | ❮ Fermer le portail | `command=down` |

### Affichage OLED

- **Veille** : heure NTP + date en français
- **Appui** : action affichée 3 secondes + confirmation OK/ERR/TIMEOUT
- **3 retries automatiques** en cas de timeout de l'ESP32

## Architecture

```
Boutons (D7/D2/D1) ─┐
                     ├──→ ESP8266 ──HTTP──→ ESP32 (192.168.1.15:8081)
OLED I2C (D6/D5)   ─┘                              │
                                              RF 433 MHz
                                                   │
                                           Portail Somfy Exavia 500
```
