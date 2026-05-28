#ifndef CONFIG_EXAMPLE_H
#define CONFIG_EXAMPLE_H

// ╔══════════════════════════════════════════════════════════════╗
// ║     EXEMPLE DE CONFIGURATION                                ║
// ║     Copier vers config.h et remplacer les valeurs           ║
// ╚══════════════════════════════════════════════════════════════╝

// ─── WiFi ─────────────────────────────────────────────────────
#define WIFI_SSID        "MonReseauWiFi"       // ← À MODIFIER
#define WIFI_PASSWORD    "MonMotDePasse123"    // ← À MODIFIER

// ─── Adresse de la télécommande virtuelle ─────────────────────
// Choisissez un nombre aléatoire entre 1 et 65535.
// Si vous changez cette valeur, il faudra ré-appairer le portail.
#define REMOTE_ADDRESS   0xABCD   // ← À MODIFIER (valeur aléatoire)

// ─── Code tournant initial ────────────────────────────────────
// Doit être ≥ 1. Sera incrémenté automatiquement à chaque envoi.
#define INITIAL_ROLLING_CODE  1

// ─── Puissance d'émission CC1101 ──────────────────────────────
// Valeurs possibles : 0 (faible) à 12 (max). 10 est recommandé.
#define CC1101_POWER     12

// ─── Fréquence (Somfy Exavia 500 = 433.42 MHz) ────────────────
#define RF_FREQUENCY     433.42

// ─── Pins SPI pour CC1101 (SPI matériel ESP32) ─────────────
#define PIN_SCK   18   // GPIO18  ← SPI SCK
#define PIN_MISO  19   // GPIO19  ← SPI MISO
#define PIN_MOSI  23   // GPIO23  ← SPI MOSI
#define PIN_CSN   5    // GPIO5   ← Chip Select

// ─── Telegram Bot (optionnel) ─────────────────────────────────
// Laisser vide pour désactiver le bot Telegram.
// Pour créer un bot : chercher @BotFather sur Telegram
#define TELEGRAM_BOT_TOKEN  ""   // ← À MODIFIER (ex: "123456:ABC-DEF1234ghIkl-zyx57W2v1u123ew11")
// Liste des chat IDs autorisés (séparés par des virgules)
// Pour obtenir votre chat ID : envoyer un message à @userinfobot sur Telegram
#define TELEGRAM_ALLOWED_IDS  ""  // ← À MODIFIER (ex: "123456789,987654321")

// ─── Port du serveur web ──────────────────────────────────────
#define WEB_SERVER_PORT  80

#endif // CONFIG_EXAMPLE_H
