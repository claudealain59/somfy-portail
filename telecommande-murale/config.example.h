#ifndef CONFIG_EXAMPLE_H
#define CONFIG_EXAMPLE_H

// ╔══════════════════════════════════════════════════════════════════╗
// ║  EXEMPLE DE CONFIGURATION — Télécommande Murale                ║
// ║  Copier vers config.h et remplacer les valeurs                 ║
// ╚══════════════════════════════════════════════════════════════════╝

// ─── WiFi ─────────────────────────────────────────────────────
#define WIFI_SSID        "MonReseauWiFi"       // ← À MODIFIER
#define WIFI_PASSWORD    "MonMotDePasse123"    // ← À MODIFIER

// ─── ESPSomfy-RTS (ESP32) ─────────────────────────────────────
#define ESPSOMFY_IP      "192.168.1.X"         // ← À MODIFIER
#define ESPSOMFY_PORT    8081
#define SHADE_ID         1

// ─── Réglages ─────────────────────────────────────────────────
#define ACTION_DISPLAY_MS  3000   // Durée affichage action (ms)

#endif // CONFIG_EXAMPLE_H
