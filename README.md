# Contrôle de Portail Somfy Exavia 500 via ESP8266 + CC1101

## 📋 Description

Ce projet permet de piloter un **portail Somfy Exavia 500** (433,42 MHz) à l'aide d'un **ESP8266MOD** (ou ESP32) et d'un module **CC1101**.
Le portail peut être commandé via :
- Une **interface web** hébergée sur l'ESP
- Un **bot Telegram** (optionnel)

---

## 🔌 Branchement CC1101 → ESP8266MOD

### Brochage CC1101

```
CC1101         ESP8266MOD (GPIO)
──────         ────────────────
  VCC    ────   3.3V
  GND    ────   GND
  CSN    ────   GPIO5  (D1)
  SCK    ────   GPIO14 (D5)
  MOSI   ────   GPIO13 (D7)
  MISO   ────   GPIO12 (D6)
  GDO0   ────   GPIO4  (D2)  ← optionnel (utilisé si RX nécessaire)
  GDO2   ────   (non connecté)
```

### Schéma de câblage

```
┌──────────────────┐       ┌──────────────────┐
│                  │       │                  │
│    ESP8266MOD    │       │     CC1101       │
│                  │       │                  │
│  3.3V ───────────┼───────┼── VCC            │
│  GND  ───────────┼───────┼── GND            │
│                  │       │                  │
│  D1 (GPIO5) ─────┼───────┼── CSN  (SS)     │
│  D5 (GPIO14) ────┼───────┼── SCK  (CLK)    │
│  D7 (GPIO13) ────┼───────┼── MOSI (SI)     │
│  D6 (GPIO12) ────┼───────┼── MISO (SO)     │
│  D2 (GPIO4) ─────┼───────┼── GDO0          │
│                  │       │                  │
└──────────────────┘       └──────────────────┘
```

### ⚠️ Notes importantes

1. **Le CC1101 fonctionne en 3.3V** — ne PAS brancher sur du 5V.
2. **Alimentation** : Assurez-vous que votre alimentation peut fournir au moins **500mA** (ESP8266 + CC1101).
3. **Condensateur** : Il est conseillé de mettre un condensateur de **100µF** entre VCC et GND près du CC1101 pour stabiliser l'alimentation.
4. **Antenne** : Soudez une antenne quart d'onde de **~17,3 cm** (pour 433 MHz) sur le pad ANT du CC1101.

---

### Brochage alternatif pour ESP32

Si vous préférez utiliser un ESP32 :

```
CC1101         ESP32 (GPIO)
──────         ────────────
  VCC    ────   3.3V
  GND    ────   GND
  CSN    ────   GPIO5
  SCK    ────   GPIO18
  MOSI   ────   GPIO23
  MISO   ────   GPIO19
  GDO0   ────   GPIO4
```

---

## 🛠️ Installation du logiciel

### Bibliothèques Arduino nécessaires

Installer via le **Gestionnaire de bibliothèques** Arduino :

| Bibliothèque | Auteur | Lien |
|-------------|--------|------|
| `ELECHOUSE_CC1101_SRC_DRV` | Elechouse | Gestionnaire de bibliothèques |
| `ESP8266WebServer` | ESP8266 Community | Intégré au core ESP8266 |
| `ESP8266WiFi` | ESP8266 Community | Intégré au core ESP8266 |
| `UniversalTelegramBot` | Brian Lough | Gestionnaire de bibliothèques |
| `ArduinoJson` | Benoit Blanchon | Gestionnaire de bibliothèques |

### Configuration du core ESP8266

1. Ouvrir Arduino IDE → Fichier → Préférences
2. Dans « URL supplémentaires de gestionnaire de cartes », ajouter :
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. Outils → Type de carte → Gestionnaire de carte → Installer « esp8266 by ESP8266 Community »
4. Sélectionner la carte : **NodeMCU 1.0 (ESP-12E Module)** ou **Generic ESP8266 Module**

---

## 🔑 Protocole Somfy RTS

### Principe

Le portail Somfy Exavia 500 utilise le protocole **Somfy RTS (Radio Technology Somfy)** en **433,42 MHz** en modulation **OOK (On-Off Keying)**.

Le système utilise un **code tournant (rolling code)** qui change à chaque transmission pour des raisons de sécurité.

### Trame RTS (56 bits = 7 octets)

| Octet | Nom | Description |
|-------|-----|-------------|
| 0 | `enc_key` | Clé de chiffrement dérivée du code tournant |
| 1 | `ctrl` | Commande (0x1=My, 0x2=Up, 0x4=Down, 0x8=Prog) |
| 2 | `roll_hi` | Code tournant (poids fort) |
| 3 | `roll_lo` | Code tournant (poids faible) |
| 4 | `addr_hi` | Adresse télécommande (poids fort) |
| 5 | `addr_lo` | Adresse télécommande (poids faible) |
| 6 | `checksum` | XOR des octets 0 à 5 |

### Commandes disponibles

| Commande | Code | Action |
|----------|------|--------|
| `My` | 0x1 | Stop / Position intermédiaire |
| `Up` | 0x2 | Monter / Ouvrir |
| `Down` | 0x4 | Descendre / Fermer |
| `Prog` | 0x8 | Appairage (programmation) |

### Séquence d'envoi

```
┌──────────────────────────────────────────────────────┐
│                  SÉQUENCE COMPLÈTE                    │
├──────────────────────────────────────────────────────┤
│                                                      │
│   [Wakeup × 4]  [Trame #1]  [Pause]  [Trame #2]    │
│                  [Pause]  [Trame #3]                 │
│                                                      │
│   Wakeup : 9415 µs ON + 89565 µs OFF  (×4)          │
│   Trame  : 56 bits en Manchester (1280 µs/bit)      │
│   Pause  : 30415 µs OFF                              │
│                                                      │
└──────────────────────────────────────────────────────┘
```

### Encodage Manchester

Chaque bit est encodé sur **1280 µs** :
- **Bit '0'** : 640 µs ON → 640 µs OFF
- **Bit '1'** : 640 µs OFF → 640 µs ON

---

## 📱 Appairage (Pairing)

Pour appairer le système avec votre portail :

1. **Sur le moteur Somfy** : Appuyer sur le bouton **Prog** (programmation) situé sur le moteur jusqu'à ce qu'il fasse un **clic** (ou que le voyant clignote).
2. **Envoyer la commande Prog** via l'interface web ou le bot Telegram.
3. **Envoyer la commande My** (stop) — le portail doit réagir.
4. La télécommande est maintenant appairée.

> ⚠️ Si vous changez l'adresse de la télécommande dans `config.h`, vous devrez ré-appairer.

---

## 🌐 Interface Web

Une fois l'ESP démarré et connecté au WiFi, ouvrez un navigateur et allez à l'adresse :
```
http://<adresse_ip_esp>/
```

L'interface ressemble à ceci :

```
┌─────────────────────────────────────┐
│  ☀️ Contrôle Portail Somfy          │
│                                     │
│       ┌─────────────────────┐       │
│       │    ▲  MONTER  ▲     │       │
│       └─────────────────────┘       │
│                                     │
│       ┌─────────────────────┐       │
│       │      ■  STOP  ■     │       │
│       └─────────────────────┘       │
│                                     │
│       ┌─────────────────────┐       │
│       │    ▼  DESCENDRE ▼   │       │
│       └─────────────────────┘       │
│                                     │
│       ┌─────────────────────┐       │
│       │   ⚙️  APPAIRAGE ⚙️    │       │
│       └─────────────────────┘       │
│                                     │
│   Statut : ✅ Prêt                  │
│   Dernière commande : Monter (OK)  │
└─────────────────────────────────────┘
```

---

## 🤖 Bot Telegram (Optionnel)

### Création du bot

1. Ouvrir Telegram et rechercher **@BotFather**
2. Envoyer la commande : `/newbot`
3. Choisir un nom (ex: `Mon Portail Bot`)
4. Choisir un username (ex: `MonPortailBot`)
5. Copier le **token** fourni (ex: `1234567890:ABCdefGHIjklmNOPqrstUVWXyz`)
6. Modifier le fichier `config.h` et y coller le token

### Commandes Telegram

| Commande | Action |
|----------|--------|
| `/start` | Affiche les commandes disponibles |
| `/monter` ou `/ouvrir` | Ouvre le portail |
| `/stop` | Arrête le portail |
| `/descendre` ou `/fermer` | Ferme le portail |
| `/statut` | Statut du système |

---

## 🚀 Utilisation

### Envoi d'une commande depuis le navigateur

1. Connecter l'ESP au secteur
2. Attendre 10-15 secondes (démarrage + connexion WiFi)
3. Ouvrir un navigateur sur `http://<ip_esp>/`
4. Cliquer sur le bouton souhaité

### Envoi depuis Telegram

1. Ouvrir la conversation avec votre bot
2. Envoyer une commande (ex: `/monter`)

---

## 🔧 Dépannage

### Le portail ne réagit pas

1. Vérifier l'**antenne** du CC1101 (17,3 cm pour 433 MHz)
2. Vérifier le **câblage** SPI
3. Essayez d'augmenter la puissance d'émission dans `config.h` (`CC1101_POWER`)
4. Vérifiez que l'adresse de la télécommande est correcte
5. **Ré-appairez** le dispositif (voir section Appairage)

### Problèmes de connexion WiFi

1. Vérifier les identifiants WiFi dans `config.h`
2. L'ESP émet un réseau WiFi `SomfyPortal-XXXX` en mode fallback si le WiFi n'est pas configuré

### Le compilateur ne trouve pas la bibliothèque CC1101

Assurez-vous d'avoir installé la bibliothèque `ELECHOUSE_CC1101_SRC_DRV` via le gestionnaire de bibliothèques Arduino.
Si le nom exact diffère, cherchez "CC1101" dans le gestionnaire et installez celle d'ELECHOUSE.

---

## 📁 Structure des fichiers

```
somfy-portail/
├── README.md              ← Ce fichier
├── somfy-portail.ino      ← Sketch principal Arduino
├── SomfyRTS.h             ← Header du protocole Somfy RTS
├── SomfyRTS.cpp           ← Implémentation du protocole
├── config.h               ← Configuration WiFi / Telegram / Portail
└── data/
    └── index.html         ← Interface web (optionnel, intégré dans le .ino)
```

---

## 📜 Licence

Ce projet est fourni à titre éducatif. L'utilisation est sous votre responsabilité.
