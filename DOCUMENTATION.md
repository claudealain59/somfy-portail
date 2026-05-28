# 📖 Documentation complète — Contrôle Portail Somfy Exavia 500

Ce projet permet de piloter un **portail Somfy Exavia 500** (433,42 MHz) avec un **ESP32 + CC1101**,
avec ou sans **télécommande murale ESP8266** optionnelle.

Deux options sont disponibles :

| Option | Description | Complexité |
|--------|-------------|:----------:|
| **A — Firmware personnalisé** | ESP32 + CC1101 avec interface web intégrée + Telegram optionnel. Tout-en-un. | ⭐ |
| **B — ESPSomfy-RTS** | Utilise le firmware open-source ESPSomfy-RTS + Raspberry Pi pour le bot Telegram. | ⭐⭐⭐ |

---

## 1. Matériel nécessaire

| Composant | Quantité | Détail |
|-----------|:--------:|--------|
| ESP32 DevKitC v4 (38 pins) | 1 | ESP32-WROOM-32D |
| Module CC1101 433 MHz | 1 | Avec antenne quart d'onde (~17.3 cm) |
| Câbles Dupont FF | 8 | Pour les connexions |
| Condensateur 100 µF | 1 | Optionnel mais conseillé |
| (Optionnel) ESP8266 + OLED | 1 | Idéaspark VR:2.1 ou équivalent |
| (Option B) Raspberry Pi | 1 | Pour le bot Telegram |

---

## 2. Câblage CC1101 → ESP32 DevKitC v4

### Brochage

| Pin CC1101 | Couleur | GPIO ESP32 | Signal |
|:----------:|:-------:|:----------:|--------|
| 1 | Jaune | GND | Masse |
| 2 | Gris  | 3.3V | Alimentation |
| 3 | Vert  | GPIO13 | GDO0 (TX) |
| 4 | Blanc | GPIO5 | CSN (Chip Select) |
| 5 | Bleu  | GPIO18 | SCK (Horloge SPI) |
| 6 | Noir  | GPIO23 | MOSI (SPI Master Out) |
| 7 | Violet | GPIO19 | MISO (SPI Master In) |
| 8 | Marron | GPIO4 | GDO2 (RX) |

> ⚠️ **Erreur fréquente** : le MISO (pin 7) doit aller sur **GPIO19**, PAS sur GND !  
> ⚠️ GPIO12 est un strapping pin (tiré à l'état haut au boot) — l'utiliser peut empêcher le flash. Utiliser GPIO4 pour GDO2.

### Schéma

```
┌──────────────────┐       ┌──────────────────┐
│     ESP32        │       │     CC1101       │
│                  │       │                  │
│  3.3V ───────────┼───────┼── VCC  (pin 2)  │
│  GND  ───────────┼───────┼── GND  (pin 1)  │
│                  │       │                  │
│  GPIO5 (CSN) ────┼───────┼── CSN  (pin 4)  │
│  GPIO18 (SCK) ───┼───────┼── SCK  (pin 5)  │
│  GPIO23 (MOSI) ──┼───────┼── MOSI (pin 6)  │
│  GPIO19 (MISO) ──┼───────┼── MISO (pin 7)  │
│                  │       │                  │
│  GPIO13 ─────────┼───────┼── GDO0 (pin 3)  │
│  GPIO4  ─────────┼───────┼── GDO2 (pin 8)  │
└──────────────────┘       └──────────────────┘
```

### Brochage alternatif ESP8266 (si utilisé comme contrôleur principal)

| CC1101 | ESP8266MOD |
|--------|:----------:|
| VCC | 3.3V |
| GND | GND |
| CSN | GPIO5 (D1) |
| SCK | GPIO14 (D5) |
| MOSI | GPIO13 (D7) |
| MISO | GPIO12 (D6) |
| GDO0 | GPIO4 (D2) |

---

## 3. Installation du firmware

Deux options sont disponibles. **L'option A est recommandée** car tout est intégré dans l'ESP32.

### 3A. Firmware personnalisé (recommandé) ⭐

Firmware sur mesure avec interface web + commandes RF + Telegram intégré.

#### 3A.1 Prérequis

- **Arduino IDE 2.x**
- **Core ESP32 version 2.0.17**
  - Menu Outils → Gestionnaire de cartes → rechercher `esp32` → Espressif → version 2.0.17
- **Bibliothèques** (Gestionnaire de bibliothèques) :

| Bibliothèque | Installation |
|-------------|--------------|
| `ELECHOUSE_CC1101_SRC_DRV` | Gestionnaire de bibliothèques |
| `UniversalTelegramBot` | Gestionnaire de bibliothèques |
| `ArduinoJson` | Gestionnaire de bibliothèques |

#### 3A.2 Configuration

1. Copier `config.example.h` vers `config.h`
2. Modifier `config.h` :

```cpp
#define WIFI_SSID        "MonReseau"       // Votre SSID WiFi
#define WIFI_PASSWORD    "MonMotDePasse"   // Votre mot de passe WiFi
#define REMOTE_ADDRESS   0xABCD            // Adresse unique de télécommande (1-65535, valeur aléatoire)
#define TELEGRAM_BOT_TOKEN  ""             // Token Telegram (optionnel, laisser vide pour désactiver)
```

> ⚠️ **REMOTE_ADDRESS** : choisissez une valeur aléatoire. Si vous la changez après appairage, il faudra ré-appairer.

#### 3A.3 Compilation

1. Ouvrir `somfy-portail.ino`
2. Sélectionner la carte : **ESP32 Dev Module**
3. **Flash Size** : `4MB`
4. **Partition Scheme** : `Default 4MB with SPIFFS` (ou `Default`)
5. Compiler et téléverser (Ctrl+U)

#### 3A.4 Premier démarrage

1. Ouvrir le moniteur série (115200 bauds)
2. L'ESP32 se connecte au WiFi
3. Si le WiFi échoue, il crée un point d'accès `SomfyPortal-XXXX`
4. Noter l'adresse IP affichée
5. Ouvrir un navigateur sur `http://<IP_ESP32>`

#### 3A.5 Interface web

Deux boutons :
- **🔛 PORTAIL** — commande My (stop / ouverture / fermeture)
- **⚙️ APPAIRAGE** — commande Prog (pour l'appairage)

Les logs temps réel s'affichent dans la console.

---

### 3B. Firmware ESPSomfy-RTS (alternatif) ⭐⭐⭐

#### 3B.1 Téléchargement

Télécharger ESPSomfy-RTS v2.4.7 depuis :
- https://github.com/ObiKuehl/ESPSomfy-RTS/releases/
- Décompresser dans votre dossier Arduino

#### 3B.2 Prérequis Arduino IDE

- **Arduino IDE 2.x**
- **Core ESP32 version 2.0.17** (⚠️ pas la 3.x — incompatible)
- **Bibliothèques** (Gestionnaire de bibliothèques) :
  - `PubSubClient` by Nick O'Leary
  - `ArduinoJson` by Benoit Blanchon

#### 3B.3 Compilation et flash

1. Ouvrir `SomfyController/SomfyController.ino`
2. Sélectionner la carte : **ESP32 Dev Module**
3. Compiler et téléverser (Ctrl+U)

#### 3B.4 Flash du filesystem LittleFS

Le firmware seul ne suffit pas — les fichiers web sont stockés séparément :

```powershell
esptool.exe --chip esp32 --port COM9 --baud 921600 `
  write_flash 0x290000 `
  "SomfyController\SomfyController.littlefs.bin"
```

> L'offset **0x290000** correspond au schéma de partition `default.csv` (4MB flash).

#### 3B.5 Configuration initiale

1. Au premier démarrage, l'ESP32 crée un point d'accès `ESPSomfy-RTS-XXXX`
2. Se connecter à ce WiFi
3. Ouvrir `http://192.168.4.1`
4. Aller dans **Network** → configurer le WiFi domestique
5. L'ESP redémarre et se connecte au réseau local

#### 3B.6 Configuration radio

| Paramètre | Valeur |
|-----------|--------|
| Enable Radio | ✅ coché |
| Base Frequency | 433.420 MHz |
| SCLK | GPIO-18 |
| CSN | GPIO-05 |
| MOSI | GPIO-23 |
| MISO | GPIO-19 |
| TX (GDO0) | GPIO-13 |
| RX (GDO2) | GPIO-04 |
| TX Power | 10 dBm |

Cliquer **SAVE RADIO**.

---

## 4. Protocole Somfy RTS

Le portail utilise le protocole **Somfy RTS (Radio Technology Somfy)** en **433,42 MHz**, modulation **OOK (On-Off Keying)**.

### Trame RTS (56 bits = 7 octets)

| Octet | Nom | Description |
|:-----:|-----|-------------|
| 0 | `enc_key` | Clé de chiffrement dérivée du code tournant |
| 1 | `ctrl` | Commande (0x1=My, 0x2=Up, 0x4=Down, 0x8=Prog) |
| 2 | `roll_hi` | Code tournant (poids fort) |
| 3 | `roll_lo` | Code tournant (poids faible) |
| 4 | `addr_hi` | Adresse télécommande (poids fort) |
| 5 | `addr_lo` | Adresse télécommande (poids faible) |
| 6 | `checksum` | XOR des octets 0 à 5 |

### Commandes

| Commande | Code | Usage |
|:--------:|:----:|-------|
| `My` | 0x1 | Stop / Position intermédiaire |
| `Up` | 0x2 | Monter / Ouvrir |
| `Down` | 0x4 | Descendre / Fermer |
| `Prog` | 0x8 | Appairage |

### Code tournant (rolling code)

Le code tournant est un compteur 16 bits qui s'incrémente à chaque envoi.
Il est stocké en mémoire persistante (NVS) sur l'ESP32 et restauré au démarrage.
Le portail rejette les codes déjà utilisés pour éviter le rejeu.

---

## 5. Appairage avec le portail Somfy Exavia 500

> ⚠️ **Partie la plus délicate du projet** — L'appairage peut nécessiter plusieurs tentatives.

### Méthode A — Depuis l'interface web du firmware personnalisé

1. Allumer l'ESP32, attendre qu'il soit prêt (LED allumée)
2. Ouvrir l'interface web : `http://<IP_ESP32>`
3. **Préparer le portail Exavia 500** :

   Ouvrir le capot du portail pour accéder à la carte mère. Le **bouton d'apprentissage** se trouve sur la carte électronique :

   ```
   ┌──────────────────────────────────┐
   │        CARTE EXAVIA 500         │
   │                                  │
   │   ┌────────────────────────┐    │
   │   │                        │    │
   │   │   (Bouton apprendre)   │◄── │  Ce petit bouton noir
   │   │   [PROG]               │    │  ou bleu, près des
   │   │                        │    │  borniers de connexion
   │   └────────────────────────┘    │
   │                                  │
   │   Borniers moteur et alim        │
   └──────────────────────────────────┘
   ```

4. **Procédure d'appairage** :
   - Dans l'interface web, cliquer **⚙️ APPAIRAGE** (la LED de l'ESP32 clignote)
   - **Immédiatement** (dans les 5 secondes), appuyer brièvement (1 seconde) sur le bouton PROG du portail
   - Le portail doit **effectuer un petit mouvement de va-et-vient** (jog) : l'appairage est réussi

5. **Si ça ne marche pas** (cas fréquent) :
   - Attendre 30 secondes et réessayer
   - Essayer de maintenir le bouton PROG du portail **pendant** que vous cliquez sur APPAIRAGE
   - Certains modèles nécessitent d'**appuyer 2 fois** sur le bouton PROG : une pression courte pour dévérouiller, une seconde pour valider l'appairage
   - Vérifier que l'ESP32 émet bien en regardant la LED clignoter pendant l'envoi

### Méthode B — Avec la télécommande d'origine (transfert d'appairage)

Si vous avez une télécommande Somfy déjà appairée :

1. Sur la télécommande **déjà appairée**, appuyer sur le bouton **PROG** (souvent un petit bouton sur le côté, ou un trombone à insérer dans un trou) pendant 5 secondes
2. La télécommande émet une **salve d'appairage**
3. **Immédiatement après**, dans l'interface web ESP32, cliquer **⚙️ APPAIRAGE**
4. Le portail associe la nouvelle télécommande

### Méthode C — Depuis ESPSomfy-RTS (option B)

1. Aller dans **Somfy → Shades → Add Shade**
2. Remplir :
   - **Name** : `Portail`
   - **Type** : Roller Shade
   - **Up Time / Down Time** : 20000 ms (à ajuster)
3. Cliquer **ADD SHADE**
4. Activer le mode apprentissage sur l'Exavia 500 (bouton PROG sur la carte mère)
5. Dans l'interface ESPSomfy-RTS : cliquer **PAIR SHADE**
6. Le portail effectue un jog = appairage réussi

### Vérification

Une fois appairé, cliquer sur **🔛 PORTAIL** dans l'interface web.
Le portail doit s'ouvrir ou se fermer (selon sa position).

### Dépannage appairage

| Symptôme | Cause probable | Solution |
|----------|---------------|----------|
| Pas de jog après PAIR | Problème RF (câblage, antenne, fréquence) | Vérifier câblage CC1101, souder antenne |
| L'ESP32 ne détecte pas le CC1101 | Câblage SPI incorrect | Vérifier MISO/MOSI/SCK/CSN |
| Le portail joge mais ne répond plus ensuite | Le rolling code est désynchronisé | Ré-appairer (l'appairage réinitialise le code) |
| Le portail ne réagit qu'à la télécommande d'origine | Problème de rolling code ou d'adresse | Changer REMOTE_ADDRESS et ré-appairer |
| Le CC1101 est détecté mais rien ne se passe | Puissance trop faible | Mettre CC1101_POWER à 12 |

---

## 6. Bot Telegram

Deux options pour le bot Telegram :

### 6A. Bot intégré à l'ESP32 (firmware personnalisé)

Le bot Telegram est **optionnellement intégré directement dans l'ESP32** (pas de Raspberry Pi nécessaire).

#### Configuration

Dans `config.h` :

```cpp
#define TELEGRAM_BOT_TOKEN  "123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11"
#define TELEGRAM_ALLOWED_IDS  "123456789"
```

1. Créer un bot via [@BotFather](https://t.me/BotFather) sur Telegram
2. Copier le token
3. Obtenir votre chat ID via [@userinfobot](https://t.me/userinfobot)
4. Mettre à jour `config.h`
5. Recompiler et flasher l'ESP32

#### Commandes Telegram

| Commande | Action |
|----------|--------|
| `/portail` | Ouvrir/Fermer/Stop (inversion) |
| `/appairer` | Mode appairage |
| `/statut` | Infos (IP, rolling code, dernière commande) |
| `/aide` | Liste des commandes |

Au démarrage, l'ESP32 envoie un message de bienvenue aux utilisateurs autorisés.

### 6B. Bot Python sur Raspberry Pi (option B)

Pour une installation avec ESPSomfy-RTS, le bot tourne sur un Raspberry Pi.

#### Architecture

```
Telegram ←→ Raspberry Pi (serveur)
                    ↓ HTTP local
             ESP32 (ESPSomfy-RTS)
                    ↓ RF 433.42 MHz
             Portail Somfy Exavia 500
```

#### Installation

```bash
# Copier le script
scp telegram_bot.py pi@<IP_RPI>:/home/pi/portail_bot.py

# Créer le service systemd
sudo nano /etc/systemd/system/portail-bot.service
```

```ini
[Unit]
Description=Bot Telegram Portail Somfy
After=network-online.target
Wants=network-online.target

[Service]
ExecStart=/usr/bin/python3 /home/pi/portail_bot.py
Restart=always
RestartSec=10
User=pi

[Install]
WantedBy=multi-user.target
```

```bash
sudo systemctl daemon-reload
sudo systemctl enable portail-bot
sudo systemctl start portail-bot
```

### 6C. Bot Python autonome (sans Raspberry Pi)

Le script `telegram_bot.example.py` peut aussi tourner sur n'importe quelle machine
du réseau (PC, NAS, serveur) — pas forcément un Raspberry Pi.

---

## 7. Télécommande murale ESP8266

Un projet complémentaire pour une télécommande physique avec écran OLED et 3 boutons.

👉 **[Voir le README dédié →](telecommande-murale/README.md)**

### Caractéristiques

- **Module** : Ideaspark ESP8266MOD 0.96" OLED VR:2.1
- **Écran** : OLED 128×64, affichage de l'heure NTP en veille
- **Boutons** : OUVRIR (D7), STOP (D2), FERMER (D1)
- **Communication** : HTTP vers l'ESP32 (ESPSomfy-RTS)
- **Gestion automatique de l'heure d'été** (CET/CEST)

### Installation

1. Copier `telecommande-murale/config.example.h` → `telecommande-murale/config.h`
2. Configurer le WiFi et l'IP de l'ESP32
3. Ouvrir `telecommande-murale/telecommande-murale.ino` dans Arduino IDE
4. Carte : **Generic ESP8266 Module** ou **NodeMCU 1.0**
5. Compiler et flasher

---

## 8. API REST

### Firmware personnalisé (port 80)

| Endpoint | Méthode | Paramètres | Description |
|----------|:-------:|------------|-------------|
| `/` | GET | — | Interface web |
| `/command?cmd=toggle` | GET | `cmd`: toggle, prog | Envoyer commande |
| `/status` | GET | — | Statut JSON |
| `/logs` | GET | — | Logs temps réel |

### ESPSomfy-RTS (port 8081)

| Endpoint | Paramètres | Description |
|----------|-----------|-------------|
| `/shadeCommand` | `shadeId=1&command=up/down/my` | Commande volet |
| `/shades` | — | Liste des volets |

---

## 9. Prototype et boîtier

Un fichier OpenSCAD est fourni pour imprimer un boîtier pour la télécommande murale :
📐 `telecommande-murale/boitier.scad`

---

## 📋 Annexe : Dépendances logicielles

| Composant | Logiciel / Bibliothèque |
|-----------|------------------------|
| ESP32 (option A) | Core ESP32 2.0.17, ELECHOUSE_CC1101_SRC_DRV, UniversalTelegramBot, ArduinoJson |
| ESP32 (option B) | Core ESP32 2.0.17, ESPSomfy-RTS v2.4.7, PubSubClient, ArduinoJson |
| ESP8266 mural | Core ESP8266 3.1.2, Adafruit GFX, Adafruit SSD1306, NTPClient |
| Raspberry Pi | Python 3, requests |

```

```bash
sudo systemctl daemon-reload
sudo systemctl enable portail-bot
sudo systemctl start portail-bot
```

### 7.3 Commandes Telegram

| Commande | Action |
|----------|--------|
| `/ouvrir` | Ouvre le portail |
| `/fermer` | Ferme le portail |
| `/stop` | Stop / position intermédiaire |
| `/statut` | État du système |
| `/aide` | Liste des commandes |

---

## 8. Maintenance

### Vérifier le bot Telegram
```bash
sudo systemctl status portail-bot
sudo journalctl -u portail-bot -f
```

### Redémarrer le bot
```bash
sudo systemctl restart portail-bot
```

### Redémarrer l'ESP32
Aller dans l'interface web → **System → Reboot**

### Mettre à jour le firmware ESPSomfy-RTS
L'interface web propose une mise à jour OTA via **System → Download Firmware**.

---

## 9. Dépannage

| Problème | Cause probable | Solution |
|----------|---------------|----------|
| "Radio not initialized" | Radio non activée | Onglet Radio → cocher Enable Radio |
| Le portail ne réagit pas | GDO0/GDO2 non branchés | Vérifier câblage GPIO13 et GPIO4 |
| "Error opening file" | LittleFS non flashé | Reflasher avec esptool à l'offset 0x290000 |
| Bot Telegram ne répond pas | Service arrêté | `sudo systemctl restart portail-bot` |
| ESP32 introuvable sur réseau | DHCP changé | Chercher dans la box ou utiliser `arp -a` |
