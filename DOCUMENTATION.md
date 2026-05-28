# Contrôle Portail Somfy Exavia 500 — Documentation complète

## Vue d'ensemble

Ce projet permet de piloter un **portail Somfy Exavia 500** (433,42 MHz) depuis n'importe où dans le monde via **Telegram**, en utilisant :

- Un **ESP32-WROOM-32D** (DevKitC v4) comme émetteur RF
- Un **module CC1101** comme transceiver 433 MHz
- Le firmware **ESPSomfy-RTS v2.4.7** (open source)
- Un **bot Telegram** tournant sur Raspberry Pi

---

## 1. Matériel nécessaire

| Composant | Détail |
|-----------|--------|
| ESP32-WROOM-32D | DevKitC v4 (38 pins) |
| Module CC1101 | 433 MHz avec antenne quart d'onde |
| Raspberry Pi | N'importe quel modèle, toujours allumé |
| Câbles Dupont | Femelle-femelle pour les connexions |

---

## 2. Câblage CC1101 → ESP32 DevKitC v4

| Pin CC1101 | Signal | Couleur | GPIO ESP32 |
|-----------|--------|---------|------------|
| 1 | GND | Jaune | GND |
| 2 | VCC | Gris | 3.3V |
| 3 | GDO0 (TX) | Vert | GPIO13 |
| 4 | CSN | Blanc | GPIO5 |
| 5 | SCK | Bleu | GPIO18 |
| 6 | MOSI | Noir | GPIO23 |
| 7 | MISO | Violet | GPIO19 |
| 8 | GDO2 (RX) | Marron | GPIO4 |

> ⚠️ **Attention** : le MISO (pin 7, violet) doit aller sur GPIO19, PAS sur GND.  
> ⚠️ GPIO12 est un strapping pin à éviter — utiliser GPIO4 pour GDO2.

### Schéma de brochage ESP32 DevKitC v4 (côté gauche, de haut en bas)

```
 1  → 3V3
 2  → EN
 3  → GPIO36
 4  → GPIO39
 5  → GPIO34
 6  → GPIO35
 7  → GPIO32
 8  → GPIO33
 9  → GPIO25
10  → GPIO26
11  → GPIO27
12  → GPIO14
13  → GPIO12  (éviter — strapping pin)
14  → GND
15  → GPIO13  ← GDO0 (TX CC1101)
```

---

## 3. Installation du firmware ESPSomfy-RTS

### 3.1 Prérequis Arduino IDE

- **Arduino IDE 2.x**
- **Core ESP32 version 2.0.17** (⚠️ pas la 3.x — incompatible)
  - Menu Outils → Gestionnaire de cartes → esp32 by Espressif → version 2.0.17

### 3.2 Bibliothèques requises

Installer via le Gestionnaire de bibliothèques :
- `PubSubClient` by Nick O'Leary
- `ArduinoJson` by Benoit Blanchon

### 3.3 Compilation et flash

1. Ouvrir `SomfyController/SomfyController.ino`
2. Sélectionner la carte : **ESP32 Dev Module**
3. Compiler et téléverser (Ctrl+U)

### 3.4 Flash du filesystem LittleFS

Le firmware seul ne suffit pas — les fichiers web sont stockés séparément.

**Option recommandée — esptool direct :**

```powershell
& "C:\Users\penic\AppData\Local\Arduino15\packages\esp32\tools\esptool_py\4.5.1\esptool.exe" `
  --chip esp32 --port COM9 --baud 921600 `
  write_flash 0x290000 `
  "SomfyController\SomfyController.littlefs.bin"
```

> L'offset **0x290000** correspond au schéma de partition `default.csv` (4MB flash).

---

## 4. Configuration initiale de l'ESP32

Au premier démarrage, l'ESP32 crée un point d'accès WiFi.

1. Se connecter au réseau WiFi `ESPSomfy-RTS-XXXX`
2. Ouvrir `http://192.168.4.1`
3. Aller dans **Network** → configurer le WiFi domestique
4. L'ESP redémarre et se connecte au réseau local

### 4.1 Configuration du radio (onglet Radio)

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

## 5. Appairage avec le portail Somfy Exavia 500

1. Aller dans **Somfy → Shades → Add Shade**
2. Remplir :
   - **Name** : `Portail`
   - **Type** : Roller Shade
   - **Up Time / Down Time** : 20000 ms (à ajuster)
3. Cliquer **ADD SHADE**
4. Sur la **carte mère de l'Exavia 500** : activer le mode apprentissage
5. Dans l'interface ESPSomfy-RTS : cliquer **PAIR SHADE**
6. Le portail effectue un mouvement bref (jog) = appairage réussi

---

## 6. Accès à l'interface web

- **Local** : `http://192.168.1.15` ou `http://espsomfy.local`
- **API REST** : port 8081 — ex: `http://192.168.1.15:8081/shadeCommand?shadeId=1&command=up`

### Commandes API

| Endpoint | Paramètres | Description |
|----------|-----------|-------------|
| `/shadeCommand` | `shadeId=1&command=up` | Ouvrir |
| `/shadeCommand` | `shadeId=1&command=down` | Fermer |
| `/shadeCommand` | `shadeId=1&command=my` | Stop |
| `/shades` | — | Liste des volets |

---

## 7. Bot Telegram

### 7.1 Architecture

```
Telegram ←→ Raspberry Pi (192.168.1.14)
                    ↓ HTTP local
             ESP32 (192.168.1.15:8081)
                    ↓ RF 433.42 MHz
             Portail Somfy Exavia 500
```

Le bot tourne en service systemd sur le Raspberry Pi. Il reçoit les messages Telegram via long polling (connexion sortante uniquement — pas de port forwarding nécessaire) et appelle l'API REST locale d'ESPSomfy-RTS.

### 7.2 Installation sur le Raspberry Pi

```bash
# Copier le script
scp telegram_bot.py pi@192.168.1.14:/home/pi/portail_bot.py

# Créer le service systemd
sudo nano /etc/systemd/system/portail-bot.service
```

Contenu du service :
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
