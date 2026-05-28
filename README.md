# 🏠 Contrôle Portail Somfy Exavia 500

Pilotez votre **portail Somfy Exavia 500** (433,42 MHz) avec un ESP32 + module CC1101, avec télécommande murale ESP8266 optionnelle.

> 📖 **Documentation complète → [`DOCUMENTATION.md`](DOCUMENTATION.md)**  
> 🖥️ **Télécommande murale → [`telecommande-murale/README.md`](telecommande-murale/README.md)**

## 🎯 Fonctionnalités

- **Commande RF directe** via CC1101 (pas besoin de télécommande d'origine)
- **Interface web** intégrée sur l'ESP32
- **Bot Telegram** optionnel intégré directement sur l'ESP32 (pas de Raspberry Pi nécessaire)
- **Télécommande murale** ESP8266 avec écran OLED et 3 boutons
- **Code tournant** (rolling code) stocké en mémoire persistante

## 📦 Contenu du projet

| Fichier | Description |
|---------|-------------|
| `somfy-portail.ino` | **Firmware principal ESP32** — Web + CC1101 + Telegram |
| `SomfyRTS.cpp` / `.h` | Bibliothèque protocole Somfy RTS (génération de trames) |
| `config.example.h` | Modèle de configuration (à copier vers `config.h`) |
| `telecommande-murale/` | **Projet télécommande** ESP8266 + OLED + 3 boutons |
| `telegram_bot.example.py` | Bot Telegram Python (pour installation sur serveur) |
| `DOCUMENTATION.md` | Documentation complète |

## 🚀 Démarrage rapide

### 1. Câbler le CC1101 à l'ESP32

| CC1101 | ESP32 DevKitC v4 |
|--------|:----------------:|
| VCC | 3.3V |
| GND | GND |
| SCK (pin 5) | GPIO18 |
| MISO (pin 7) | GPIO19 |
| MOSI (pin 6) | GPIO23 |
| CSN (pin 4) | GPIO5 |
| GDO0 (pin 3) | GPIO13 (optionnel) |

### 2. Configurer

```bash
cp config.example.h config.h
# Puis éditer config.h : WiFi SSID, mot de passe, token Telegram (optionnel)
```

### 3. Compiler & flasher

| Option | Description | Détails |
|--------|-------------|---------|
| **A — Firmware personnalisé** | Web + Telegram intégré, sans Raspberry Pi | Voir [§3A](DOCUMENTATION.md#3a-firmware-personnalisé-recommandé) |
| **B — ESPSomfy-RTS** | Utilise le firmware open-source ESPSomfy-RTS | Voir [§3B](DOCUMENTATION.md#3b-firmware-espsomfy-rts-alternatif) |

### 4. Contrôler le portail

- 🌐 **Interface web** : `http://<IP_ESP32>`
- 🤖 **Telegram** : envoyer `/portail` au bot
- 🖥️ **Télécommande murale** : appuyer sur Ouvrir / Stop / Fermer

## 🔧 Problème d'appairage ?

L'appairage avec l'Exavia 500 est la partie la plus délicate du projet.
👉 **[Guide d'appairage détaillé →](DOCUMENTATION.md#5-appairage-avec-le-portail-somfy-exavia-500)**

## ⚙️ Options

- **Télécommande murale** ESP8266 avec OLED — projet séparé dans `telecommande-murale/`
- **Bot Telegram sur Raspberry Pi** — script Python fourni (`telegram_bot.example.py`)
- **Modèle 3D du boîtier** — fichier OpenSCAD dans `telecommande-murale/boitier.scad`

## 📚 Documentation

| Sujet | Lien |
|-------|------|
| Documentation complète | [`DOCUMENTATION.md`](DOCUMENTATION.md) |
| Câblage CC1101 → ESP32 | [§2](DOCUMENTATION.md#2-c%C3%A2blage-cc1101--esp32) |
| Installation firmware | [§3](DOCUMENTATION.md#3-installation-du-firmware) |
| Appairage Exavia 500 | [§5](DOCUMENTATION.md#5-appairage-avec-le-portail-somfy-exavia-500) |
| Bot Telegram | [§6](DOCUMENTATION.md#6-bot-telegram) |
| Télécommande murale | [`telecommande-murale/README.md`](telecommande-murale/README.md) |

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
