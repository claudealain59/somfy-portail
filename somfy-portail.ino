/**
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║         Controle Portail Somfy Exavia 500 via CC1101            ║
 * ║         ESP32-WROOM-32D + CC1101 - Interface Web + Telegram    ║
 * ╚══════════════════════════════════════════════════════════════════╝
 */

#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <Preferences.h>

#include "config.h"
#include "SomfyRTS.h"

// ─── Inclusion conditionnelle de Telegram ─────────────────────────
// Note : la vérification de la longueur du token se fait à l'exécution
#ifdef TELEGRAM_BOT_TOKEN
  #define USE_TELEGRAM
  #include <UniversalTelegramBot.h>
  #include <WiFiClientSecure.h>
#endif

// ═══════════════════════════════════════════════════════════════════
//  INSTANCES GLOBALES
// ═══════════════════════════════════════════════════════════════════

SomfyRTS somfy(REMOTE_ADDRESS, INITIAL_ROLLING_CODE, PIN_CSN);
WebServer server(WEB_SERVER_PORT);

#ifdef USE_TELEGRAM
  WiFiClientSecure telegramClient;
  UniversalTelegramBot bot(TELEGRAM_BOT_TOKEN, telegramClient);
  unsigned long lastTelegramCheck = 0;
  const unsigned long TELEGRAM_CHECK_INTERVAL = 1500; // ms
#endif

// ─── GPIO pour LED de statut ───────────────────────────────────
#define LED_BUILTIN 2  // ESP32 : LED sur GPIO2 (LOW = allumee)
#define PIN_BUTTON  0  // GPIO0 pour bouton physique (optionnel)

// ─── État du système ─────────────────────────────────────────────
String lastCommand = "Aucune";
String systemStatus = "Initialisation...";
unsigned long lastCommandTime = 0;
Preferences prefs; // Stockage persistant (rolling code)

// ─── Journal des logs (ring buffer) ────────────────────────────
#define MAX_LOG_LINES 50
String logBuffer[MAX_LOG_LINES];
int logIndex = 0;
int logCount = 0;

void addLog(const String &msg) {
  logBuffer[logIndex] = msg;
  logIndex = (logIndex + 1) % MAX_LOG_LINES;
  if (logCount < MAX_LOG_LINES) logCount++;
  Serial.println(msg);
}

// ═══════════════════════════════════════════════════════════════════
//  DÉCLARATIONS ANTICIPÉES
// ═══════════════════════════════════════════════════════════════════

void handleRoot();
void handleCommand();
void handleStatus();
void initCC1101();
void connectWiFi();
void sendSomfyCommand(uint8_t command, const String &name);
String getCommandName(uint8_t command);
void setupTelegram();
void checkTelegramMessages();
void processTelegramCommand(const String &chatId, const String &text);
void setupAccessPoint();
void addLog(const String &msg);
void handleLogs();

// ═══════════════════════════════════════════════════════════════════
//  PAGE HTML INTÉGRÉE
// ═══════════════════════════════════════════════════════════════════

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Somfy Portail</title>
<style>
  * { margin: 0; padding: 0; box-sizing: border-box; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
    background: linear-gradient(135deg, #1a1a2e 0%, #16213e 50%, #0f3460 100%);
    min-height: 100vh;
    display: flex;
    justify-content: center;
    align-items: center;
    color: #fff;
    padding: 16px;
  }
  .container {
    max-width: 420px;
    width: 100%;
    background: rgba(255,255,255,0.08);
    backdrop-filter: blur(12px);
    border-radius: 24px;
    padding: 32px 24px;
    box-shadow: 0 8px 32px rgba(0,0,0,0.3);
    border: 1px solid rgba(255,255,255,0.1);
  }
  h1 {
    text-align: center;
    font-size: 1.5em;
    margin-bottom: 8px;
    background: linear-gradient(90deg, #00d2ff, #3a7bd5);
    -webkit-background-clip: text;
    -webkit-text-fill-color: transparent;
  }
  .subtitle {
    text-align: center;
    color: rgba(255,255,255,0.5);
    font-size: 0.85em;
    margin-bottom: 24px;
  }
  .btn-group {
    display: flex;
    flex-direction: column;
    gap: 12px;
    margin-bottom: 20px;
  }
  .btn {
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 10px;
    padding: 16px;
    border: none;
    border-radius: 14px;
    font-size: 1.1em;
    font-weight: 600;
    cursor: pointer;
    transition: all 0.2s ease;
    text-decoration: none;
    color: #fff;
    text-transform: uppercase;
    letter-spacing: 1px;
  }
  .btn:active { transform: scale(0.96); }
  .btn-portail {
    background: linear-gradient(135deg, #00b894, #00cec9);
    box-shadow: 0 4px 15px rgba(0,206,201,0.4);
    font-size: 1.3em;
    padding: 20px;
  }
  .btn-portail:hover { box-shadow: 0 6px 20px rgba(0,206,201,0.6); }
  .btn-prog {
    background: linear-gradient(135deg, #fdcb6e, #e17055);
    box-shadow: 0 4px 15px rgba(225,112,85,0.3);
    font-size: 0.9em;
    padding: 12px;
  }
  .status-card {
    background: rgba(255,255,255,0.06);
    border-radius: 12px;
    padding: 16px;
    margin-top: 16px;
  }
  .status-item {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 6px 0;
    font-size: 0.9em;
  }
  .status-label { color: rgba(255,255,255,0.6); }
  .status-value { font-weight: 500; }
  .status-value.ok { color: #00b894; }
  .log-box {
    background: rgba(0,0,0,0.4);
    border-radius: 10px;
    padding: 10px;
    margin-top: 8px;
    font-family: 'Courier New', monospace;
    font-size: 0.75em;
    color: #0f0;
    height: 180px;
    overflow-y: auto;
    line-height: 1.4;
  }
  .icon { font-size: 1.3em; }
  @media (max-width: 480px) {
    .container { padding: 24px 16px; }
    .btn { padding: 14px; font-size: 1em; }
  }
</style>
</head>
<body>
<div class="container">
  <h1>🏠 Contrôle Portail</h1>
  <p class="subtitle">Somfy Exavia 500 — CC1101</p>

  <div class="btn-group">
    <button class="btn btn-portail" onclick="sendCmd('toggle')">
      <span class="icon">🔛</span> PORTAIL
    </button>
    <button class="btn btn-prog" onclick="sendCmd('prog')">
      <span class="icon">⚙️</span> APPAIRAGE
    </button>
  </div>

  <div class="status-card" id="statusCard">
    <div class="status-item">
      <span class="status-label">📡 Statut</span>
      <span class="status-value ok" id="sysStatus">Prêt</span>
    </div>
    <div class="status-item">
      <span class="status-label">📋 Dernière commande</span>
      <span class="status-value" id="lastCmd">Aucune</span>
    </div>
  </div>

  <h2 style="color:rgba(255,255,255,0.6);font-size:0.9em;margin:20px 0 8px;">📜 Logs</h2>
  <div class="log-box" id="logBox">En attente...</div>
</div>

<script>
  function sendCmd(cmd) {
    fetch('/command?cmd=' + cmd)
      .then(r => r.json())
      .then(d => {
        document.getElementById('sysStatus').textContent = d.status;
        document.getElementById('lastCmd').textContent = d.command;
      })
      .catch(() => {
        document.getElementById('sysStatus').textContent = '❌ Erreur';
      });
  }

  setInterval(() => {
    fetch('/status')
      .then(r => r.json())
      .then(d => {
        document.getElementById('sysStatus').textContent = d.status;
        document.getElementById('lastCmd').textContent = d.lastCommand;
      });
  }, 3000);

  let lastCount = 0;
  setInterval(() => {
    fetch('/logs')
      .then(r => r.json())
      .then(d => {
        const box = document.getElementById('logBox');
        if (d.count != lastCount) {
          let html = '';
          for (let i = 0; i < d.lines.length; i++) {
            html += d.lines[i] + '<br>';
          }
          box.innerHTML = html;
          box.scrollTop = box.scrollHeight;
          lastCount = d.count;
        }
      });
  }, 1000);
</script>
</body>
</html>
)rawliteral";

// ═══════════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("╔══════════════════════════════════════╗"));
  Serial.println(F("║   Somfy Portail - ESP8266 + CC1101  ║"));
  Serial.println(F("╚══════════════════════════════════════╝"));

  // LED de statut
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // Éteinte

  // Restaurer le rolling code depuis la mémoire persistante
  prefs.begin("somfy", false);
  uint16_t savedCode = prefs.getUShort("rollingCode", INITIAL_ROLLING_CODE);
  somfy.setRollingCode(savedCode);
  addLog("Rolling code restore: " + String(savedCode));

  // Connexion WiFi
  connectWiFi();

  // Initialisation CC1101
  initCC1101();

  // Configuration du serveur web
  server.on("/", handleRoot);
  server.on("/command", handleCommand);
  server.on("/status", handleStatus);
  server.on("/logs", handleLogs);
  server.begin();
  Serial.println(F("🌐 Serveur web démarré"));

  // Configuration Telegram (si activé)
  #ifdef USE_TELEGRAM
    setupTelegram();
  #endif

  systemStatus = "Prêt";
  digitalWrite(LED_BUILTIN, LOW); // LED allumée = système OK
  Serial.println(F("✅ Système prêt !"));
  Serial.print(F("🌐 Adresse IP : "));
  Serial.println(WiFi.localIP());
  addLog("Systeme pret - IP: " + WiFi.localIP().toString());
}

// ═══════════════════════════════════════════════════════════════════
//  LOOP PRINCIPALE
// ═══════════════════════════════════════════════════════════════════

void loop() {
  server.handleClient();

  #ifdef USE_TELEGRAM
    checkTelegramMessages();
  #endif

  // Petit délai pour économiser le CPU
  delay(5);
}

// ═══════════════════════════════════════════════════════════════════
//  CONNEXION WiFi
// ═══════════════════════════════════════════════════════════════════

void connectWiFi() {
  Serial.print(F("📡 Connexion WiFi à "));
  Serial.print(WIFI_SSID);
  Serial.print(F("..."));

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setAutoReconnect(true);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println(F("✅ WiFi connecté !"));
    Serial.print(F("   Adresse IP : "));
    Serial.println(WiFi.localIP());
    systemStatus = "Connecté";
    addLog("WiFi OK - IP: " + WiFi.localIP().toString());
  } else {
    Serial.println();
    Serial.println(F("⚠️ WiFi non connecté - Passage en mode AP"));
    setupAccessPoint();
  }
}

void setupAccessPoint() {
  WiFi.mode(WIFI_AP);
  String apName = "SomfyPortal-" + String((uint32_t)(ESP.getEfuseMac() >> 24), HEX);
  WiFi.softAP(apName.c_str(), "12345678");
  Serial.print(F("📡 Point d'accès : "));
  Serial.println(apName);
  Serial.print(F("   IP : "));
  Serial.println(WiFi.softAPIP());
  systemStatus = "Mode AP: " + apName;
}

// ═══════════════════════════════════════════════════════════════════
//  INITIALISATION CC1101
// ═══════════════════════════════════════════════════════════════════

void initCC1101() {
  Serial.print(F("📻 Initialisation CC1101..."));

  // Configuration des pins SPI (ESP32 : SPI.begin() accepte des pins perso)
  ELECHOUSE_cc1101.setSpiPin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CSN);

  // Initialisation du CC1101
  ELECHOUSE_cc1101.Init();
  Serial.println(F("✅ Initialisé"));
  addLog("CC1101 initialise");

  // Vérifier le CC1101 par lecture SPI directe (contourne WaitMiso)
  bool detected = false;
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_CSN, LOW);
  delayMicroseconds(10);
  SPI.transfer(0x31 | 0x80); // Read burst + VERSION register
  byte version = SPI.transfer(0x00);
  digitalWrite(PIN_CSN, HIGH);
  SPI.endTransaction();
  detected = (version > 0 && version < 255);
  
  Serial.print(F("   Version CC1101 : 0x"));
  Serial.print(version, HEX);
  Serial.print(F(" - "));
  Serial.println(detected ? F("OK") : F("⚠️ PAS OK"));
  addLog(String("CC1101 version: 0x") + String(version, HEX) + (detected ? " OK" : " PAS OK"));

  // Configuration
  ELECHOUSE_cc1101.setCCMode(1);          // Mode 1 = 868/915 MHz compatible
  ELECHOUSE_cc1101.setModulation(2);      // 2 = ASK/OOK
  ELECHOUSE_cc1101.setMHZ(RF_FREQUENCY);  // 433.42 MHz pour Somfy
  ELECHOUSE_cc1101.setPA(CC1101_POWER);   // Puissance d'émission

  // Configuration supplémentaire pour l'OOK par PATABLE :
  // Forcer le CC1101 à rester en mode TX même si le FIFO est vide
  // (TXOFF_MODE = 10 dans MCSM1 registre 0x14)
  // Sans ça, le CC1101 sort du mode TX dès que le FIFO est vide
  // et nos écritures PATABLE n'auraient aucun effet.
  ELECHOUSE_cc1101.SpiWriteReg(CC1101_MCSM1, 0x20); // MCSM1: TXOFF_MODE=10 (stay in TX)

  // Initialiser la PATABLE (utilisée quand on entre en mode TX)
  // Entrée 0 = puissance max pour les pulses ON
  uint8_t patable[8] = {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  ELECHOUSE_cc1101.SpiWriteBurstReg(0x3E, patable, 8);

  ELECHOUSE_cc1101.SetTx();               // Mode émission (test)
  delay(10);
  ELECHOUSE_cc1101.SetRx();               // Puis mode réception par défaut

  Serial.println(F("✅ OK"));
  Serial.print(F("   Fréquence : "));
  Serial.println(RF_FREQUENCY);
  Serial.print(F("   Modulation : ASK/OOK"));
  Serial.println();
  addLog("CC1101 OK - " + String(RF_FREQUENCY) + "MHz ASK/OOK");
}

// ═══════════════════════════════════════════════════════════════════
//  ENVOI D'UNE COMMANDE SOMFY
// ═══════════════════════════════════════════════════════════════════

void sendSomfyCommand(uint8_t command, const String &name) {
  String logMsg = "📤 Envoi: " + name;
  addLog(logMsg);

  digitalWrite(LED_BUILTIN, HIGH);
  systemStatus = "Envoi " + name + "...";

  // Debug : clignoter la LED 4x vite pour signal visuel
  for (int i = 0; i < 4; i++) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(30);
  }

  somfy.sendCommand(command);

  // Lire la trame claire pour debug
  uint8_t frame[7];
  somfy.getLastClearFrame(frame);
  String cmdName = getCommandName(command);
  addLog("📻 Cmd=" + cmdName + " Roll=" + String(somfy.getRollingCode()));
  char hex[30];
  sprintf(hex, "   Addr=%02X%02X%02X Frame=%02X%02X%02X%02X%02X%02X%02X",
    frame[4], frame[5], frame[6],
    frame[0], frame[1], frame[2], frame[3], frame[4], frame[5], frame[6]);
  addLog(String(hex));

  lastCommand = name;
  lastCommandTime = millis();
  systemStatus = "✅ " + name + " envoyee";
  digitalWrite(LED_BUILTIN, LOW);

  // Sauvegarder le rolling code (flash lente ~1-2s, on évite à chaque fois)
  static int saveCounter = 0;
  saveCounter++;
  if (saveCounter >= 10 || command == CMD_PROG) {
    prefs.putUShort("rollingCode", somfy.getRollingCode());
    if (command != CMD_PROG) saveCounter = 0;
    addLog("💾 Rolling code sauvegarde");
  }

  String okMsg = "✅ " + name + " envoyee (roll=" + String(somfy.getRollingCode()) + ")";
  Serial.println(okMsg);
  addLog(okMsg);
}

String getCommandName(uint8_t command) {
  switch (command) {
    case CMD_UP:    return "Monter";
    case CMD_DOWN:  return "Descendre";
    case CMD_MY:    return "Portail";
    case CMD_PROG:  return "Appairage";
    default:        return "Inconnue";
  }
}

// ═══════════════════════════════════════════════════════════════════
//  ROUTES WEB
// ═══════════════════════════════════════════════════════════════════

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleCommand() {
  if (!server.hasArg("cmd")) {
    server.send(400, "application/json", "{\"error\":\"Paramètre cmd manquant\"}");
    return;
  }

  String cmd = server.arg("cmd");
  uint8_t somfyCmd;

  if (cmd == "toggle")     somfyCmd = CMD_MY;
  else if (cmd == "prog")  somfyCmd = CMD_PROG;
  else {
    server.send(400, "application/json", "{\"error\":\"Commande inconnue\"}");
    return;
  }

  String name = getCommandName(somfyCmd);
  sendSomfyCommand(somfyCmd, name);

  String json = "{\"command\":\"" + name + "\",\"status\":\"✅ " + name + " envoyée\"}";
  server.send(200, "application/json; charset=utf-8", json);
}

void handleStatus() {
  String json = "{";
  json += "\"status\":\"" + systemStatus + "\",";
  json += "\"lastCommand\":\"" + lastCommand + "\",";
  json += "\"address\":\"0x" + String(REMOTE_ADDRESS, HEX) + "\",";
  json += "\"rollingCode\":" + String(somfy.getRollingCode());
  json += "}";
  server.send(200, "application/json; charset=utf-8", json);
}

// ═══════════════════════════════════════════════════════════════════
//  LOGS JSON
// ═══════════════════════════════════════════════════════════════════

void handleLogs() {
  String json = "{";
  json += "\"count\":" + String(logCount) + ",";
  json += "\"lines\":[";
  int start = logIndex - logCount;
  if (start < 0) start += MAX_LOG_LINES;
  for (int i = 0; i < logCount; i++) {
    int idx = (start + i) % MAX_LOG_LINES;
    if (i > 0) json += ",";
    String s = logBuffer[idx];
    s.replace("\"", "'");
    s.replace("\\", "/");
    json += "\"" + s + "\"";
  }
  json += "]}";
  server.send(200, "application/json; charset=utf-8", json);
}

// ═══════════════════════════════════════════════════════════════════
//  TELEGRAM BOT
// ═══════════════════════════════════════════════════════════════════

#ifdef USE_TELEGRAM

void setupTelegram() {
  if (strlen(TELEGRAM_BOT_TOKEN) == 0) {
    Serial.println(F("⚠️ Token Telegram vide, bot désactivé"));
    return;
  }
  telegramClient.setInsecure(); // Évite les soucis de certificat
  Serial.println(F("🤖 Bot Telegram configuré"));

  // Envoyer un message de démarrage aux utilisateurs autorisés
  String msg = "🚀 *Portail Somfy prêt !*\n";
  msg += "🌐 IP : " + WiFi.localIP().toString() + "\n";
  msg += "\nCommandes disponibles :\n";
  msg += "/portail - Ouvrir/Fermer/Stop (inversion)\n";
  msg += "/appairer - Appairage\n";
  msg += "/statut - Statut du système\n";
  msg += "/aide - Cette aide";

  // Envoyer aux utilisateurs autorisés
  if (strlen(TELEGRAM_BOT_TOKEN) > 0) {
    String ids = String(TELEGRAM_ALLOWED_IDS);
    int start = 0;
    int comma;
    do {
      comma = ids.indexOf(',', start);
      String id = (comma > 0) ? ids.substring(start, comma) : ids.substring(start);
      id.trim();
      if (id.length() > 0) {
        bot.sendMessage(id, msg, "Markdown");
      }
      start = comma + 1;
    } while (comma > 0);
  }
}

void checkTelegramMessages() {
  if (millis() - lastTelegramCheck < TELEGRAM_CHECK_INTERVAL) return;
  lastTelegramCheck = millis();

  if (WiFi.status() != WL_CONNECTED) return;

  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  if (numNewMessages == 0) return;

  for (int i = 0; i < numNewMessages; i++) {
    String chatId = String(bot.messages[i].chat_id);
    String text = bot.messages[i].text;
    text.toLowerCase();
    text.trim();

    // Vérifier si l'utilisateur est autorisé
    String ids = String(TELEGRAM_ALLOWED_IDS);
    if (ids.length() > 0 && ids.indexOf(chatId) < 0) {
      bot.sendMessage(chatId, "⛔ Vous n'êtes pas autorisé à utiliser ce bot.", "");
      continue;
    }

    processTelegramCommand(chatId, text);
  }
}

void processTelegramCommand(const String &chatId, const String &text) {
  if (text == "/start" || text == "/aide" || text == "/help") {
    String msg = "🤖 *Portail Somfy - Aide*\n\n";
    msg += "Commandes :\n";
    msg += "/portail - Inversion Ouvrir/Fermer/Stop\n";
    msg += "/appairer - Mode appairage\n";
    msg += "/statut - Infos système\n";
    bot.sendMessage(chatId, msg, "Markdown");
  }
  else if (text == "/portail" || text == "/my" || text == "/toggle") {
    sendSomfyCommand(CMD_MY, "Portail");
    bot.sendMessage(chatId, "✅ Commande *Portail* envoyee !", "Markdown");
  }
  else if (text == "/appairer" || text == "/prog" || text == "/programmer") {
    sendSomfyCommand(CMD_PROG, "Appairage");
    bot.sendMessage(chatId, "✅ Commande *Appairage* envoyée !\nLe portail est maintenant en mode apprentissage.", "Markdown");
  }
  else if (text == "/statut") {
    String msg = "📊 *Statut du système*\n\n";
    msg += "📡 WiFi : Connecté\n";
    msg += "🌐 IP : " + WiFi.localIP().toString() + "\n";
    msg += "📻 CC1101 : OK\n";
    msg += "🔑 Adresse : 0x" + String(REMOTE_ADDRESS, HEX) + "\n";
    msg += "🔢 Code tournant : " + String(somfy.getRollingCode()) + "\n";
    msg += "📋 Dernière commande : " + lastCommand + "\n";
    bot.sendMessage(chatId, msg, "Markdown");
  }
  else {
    bot.sendMessage(chatId, "❓ Commande inconnue. Tapez /aide pour voir les commandes disponibles.", "");
  }
}

#endif // USE_TELEGRAM
