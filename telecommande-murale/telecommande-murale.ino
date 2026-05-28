/**
 * Telecommande Murale ESP8266 + OLED pour Portail Somfy
 * Module : Ideaspark ESP8266MOD 0.96" OLED VR:2.1
 * 3 boutons API ESPSomfy-RTS (ESP32)
 * Afficheur : heure en veille, action en cours sur appui
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"

// ─── PINOUT Ideaspark VR:2.1 ──────────────────────────────────────
// OLED : SDA = GPIO12 (D6), SCL = GPIO14 (D5)
// Boutons : OUVRIR=D7(GPIO13), STOP=D2(GPIO4), FERMER=D1(GPIO5)

#define OLED_SDA         12     // D6
#define OLED_SCL         14     // D5
#define SCREEN_WIDTH     128
#define SCREEN_HEIGHT    64

#define BTN_OPEN         13     // D7
#define BTN_STOP         4      // D2
#define BTN_CLOSE        5      // D1

#define LED_BUILTIN_ESP  2
// ─── Instances globales ─────────────────────────────────────────
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "europe.pool.ntp.org", 3600, 60000); // offset initial CET

// ─── Fonctions ─────────────────────────────────────────────────
int getTimeOffset(); // DST-aware offset (forward decl)

// ─── Etats ──────────────────────────────────────────────────────
enum DisplayMode { MODE_HEURE, MODE_ACTION, MODE_ERREUR };
DisplayMode mode = MODE_HEURE;
String actionTexte = "";
unsigned long actionChrono = 0;

unsigned long lastRebond[3] = {0, 0, 0};
const unsigned long DELAI_REBOND = 50;
unsigned long lastNTP = 0;

bool oledOK = false;
uint8_t oledAddr = 0x3C;

// ─── Prototypes ─────────────────────────────────────────────────
void connecterWiFi();
void envoyerCommande(const String &cmd, const String &label);
void afficherHeure();
void afficherAction(const String &texte);
void afficherSplash();
bool lireBouton(int pin, int idx);
void centrerTexte(const String &texte, int y, int taille);
bool initOLED();

// ═══════════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Telecommande Murale Portail Somfy ===");

  // ─── Boutons ─────────────────────────────────────────────
  pinMode(BTN_OPEN,  INPUT_PULLUP);
  pinMode(BTN_STOP,  INPUT_PULLUP);
  pinMode(BTN_CLOSE, INPUT_PULLUP);

  // ─── LED ─────────────────────────────────────────────────
  pinMode(LED_BUILTIN_ESP, OUTPUT);
  digitalWrite(LED_BUILTIN_ESP, HIGH);

  // ─── Etape 1 : WiFi d'abord (evite les interruptions I2C) ─
  connecterWiFi();

  // ─── Etape 2 : Initialisation OLED ────────────────────────
  oledOK = initOLED();

  if (oledOK) {
    Serial.println("OLED OK");
    afficherSplash();
  } else {
    Serial.println("OLED non detecte - mode aveugle");
  }

  // ─── Etape 4 : NTP ────────────────────────────────────────
  timeClient.begin();
  timeClient.setTimeOffset(getTimeOffset());
  if (timeClient.update()) {
    timeClient.setTimeOffset(getTimeOffset()); // rafraichit apres synchro
    Serial.println("Heure NTP synchronisee");
  } else {
    Serial.println("Echec NTP au demarrage");
  }

  Serial.println("Pret !");
}

// ═══════════════════════════════════════════════════════════════════
//  INIT OLED avec detection 0x3C et 0x3D
// ═══════════════════════════════════════════════════════════════════

bool initOLED() {
  uint8_t addrs[] = {0x3C, 0x3D};
  for (int i = 0; i < 2; i++) {
    Serial.print("Tentative OLED sur 0x");
    Serial.println(addrs[i], HEX);
    Wire.begin(OLED_SDA, OLED_SCL);
    delay(50);
    if (display.begin(SSD1306_SWITCHCAPVCC, addrs[i])) {
      oledAddr = addrs[i];
      Serial.print("-> SUCCES ! OLED trouve a 0x");
      Serial.println(oledAddr, HEX);
      display.clearDisplay();
      display.display();
      delay(50);
      return true;
    }
    delay(100);
  }
  return false;
}

// ═══════════════════════════════════════════════════════════════════
//  LOOP
// ═══════════════════════════════════════════════════════════════════

void loop() {
  if (millis() - lastNTP > 60000) {
    timeClient.update();
    timeClient.setTimeOffset(getTimeOffset()); // recalcule DST
    lastNTP = millis();
  }

  if (lireBouton(BTN_OPEN,  0)) envoyerCommande("up",   "OUVRIR");
  if (lireBouton(BTN_STOP,  1)) envoyerCommande("my",   "STOP");
  if (lireBouton(BTN_CLOSE, 2)) envoyerCommande("down", "FERMER");

  if (mode == MODE_ACTION && millis() - actionChrono >= ACTION_DISPLAY_MS) {
    mode = MODE_HEURE;
  }

  if (mode == MODE_HEURE) afficherHeure();

  delay(50);
}

// ═══════════════════════════════════════════════════════════════════
//  FONCTIONS
// ═══════════════════════════════════════════════════════════════════

bool lireBouton(int pin, int idx) {
  if (digitalRead(pin) == LOW) {
    if ((millis() - lastRebond[idx]) > DELAI_REBOND) {
      lastRebond[idx] = millis();
      while (digitalRead(pin) == LOW) delay(10);
      return true;
    }
  } else {
    lastRebond[idx] = millis();
  }
  return false;
}

void connecterWiFi() {
  if (oledOK) {
    display.clearDisplay();
    centrerTexte("Connexion", 10, 1);
    centrerTexte("WiFi...", 30, 1);
    display.display();
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connexion WiFi");
  int t = 0;
  while (WiFi.status() != WL_CONNECTED && t < 40) {
    delay(500); Serial.print("."); t++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnecte, IP: " + WiFi.localIP().toString());
    if (oledOK) {
      display.clearDisplay();
      centrerTexte("Connecte !", 5, 1);
      centrerTexte(WiFi.localIP().toString(), 25, 1);
      centrerTexte(WiFi.SSID(), 45, 1);
      display.display();
      delay(2000);
    }
  } else {
    Serial.println("\nEchec WiFi !");
    if (oledOK) {
      display.clearDisplay();
      centrerTexte("WiFi", 5, 2);
      centrerTexte("ECHEC !", 30, 2);
      display.display();
    }
    mode = MODE_ERREUR;
  }
}

void envoyerCommande(const String &cmd, const String &label) {
  digitalWrite(LED_BUILTIN_ESP, LOW);  // LED ON
  WiFiClient client;
  HTTPClient http;

  String url = "http://" + String(ESPSOMFY_IP) + ":" + String(ESPSOMFY_PORT)
    + "/shadeCommand?shadeId=" + String(SHADE_ID) + "&command=" + cmd;

  Serial.println("-> " + label);
  actionTexte = label + "...";
  mode = MODE_ACTION;
  actionChrono = millis();
  afficherAction(actionTexte);

  // 3 tentatives avec timeout plus long
  int code = -1;
  for (int retry = 0; retry < 3 && code != 200; retry++) {
    if (retry > 0) {
      Serial.print("  retry ");
      Serial.println(retry);
      delay(500);
    }
    http.setTimeout(4000);
    http.begin(client, url);
    code = http.GET();
    if (code != 200) http.end();
  }
  String reponse = (code == 200) ? http.getString() : "";
  http.end();

  digitalWrite(LED_BUILTIN_ESP, HIGH); // LED OFF
  mode = MODE_ACTION;
  actionChrono = millis();

  if (code == 200) {
    Serial.println("  OK");
    afficherAction(label + "  OK");
  } else if (code > 0) {
    Serial.println("  Erreur " + String(code));
    afficherAction(label + "  ERR" + String(code));
  } else {
    Serial.println("  Timeout");
    afficherAction(label + "  TIMEOUT");
  }
}

// ═══════════════════════════════════════════════════════════════════
//  Gestion automatique de l'heure d'été (CEST) / hiver (CET)
//  Règle EU : dernier dimanche de mars à 01:00 UTC → CEST (UTC+2)
//             dernier dimanche d'octobre à 01:00 UTC → CET  (UTC+1)
// ═══════════════════════════════════════════════════════════════════

int getTimeOffset() {
  unsigned long epoch = timeClient.getEpochTime();
  if (epoch < 100000) return 3600; // pas encore synchronisé → CET

  int d  = epoch / 86400;        // jours depuis epoch
  int y  = 1970;
  while (true) {
    int diy = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
    if (d < diy) break;
    d -= diy;
    y++;
  }
  // d = jour de l'année (0-indexed)

  bool leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
  int jan1_dow = ((epoch / 86400) - d + 4) % 7; // jour de la semaine du 1er janv (0=dim)
  unsigned long tod = epoch % 86400;             // secondes écoulées aujourd'hui

  // 1er mars (jour 59 non-bis, 60 bis)
  int mar1 = 31 + 28 + (leap ? 1 : 0);

  // 31 mars
  int mar31     = mar1 + 30;
  int mar31_dow = (jan1_dow + mar31) % 7;
  int lastSunMar = mar31 - mar31_dow; // dernier dimanche de mars

  // 1er octobre = mar1 + 214 (31+30+31+30+31+31+30)
  int oct1  = mar1 + 214;
  int oct31 = oct1 + 30;
  int oct31_dow = (jan1_dow + oct31) % 7;
  int lastSunOct = oct31 - oct31_dow; // dernier dimanche d'octobre

  // DST active entre le dernier dimanche de mars et le dernier dimanche d'octobre
  if      (d > lastSunMar && d < lastSunOct) return 7200;            // plein été
  else if (d == lastSunMar) return (tod >= 3600) ? 7200 : 3600;     // bascule été 01:00 UTC
  else if (d == lastSunOct) return (tod  < 3600) ? 7200 : 3600;     // bascule hiver 01:00 UTC
  return 3600; // hiver
}

void afficherHeure() {
  if (!oledOK) return;
  static unsigned long t = 0;
  if (millis() - t < 1000) return;
  t = millis();
  timeClient.update();

  display.clearDisplay();
  char buf[6];
  sprintf(buf, "%02d:%02d", timeClient.getHours(), timeClient.getMinutes());

  display.setTextSize(4);
  display.setTextColor(SSD1306_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 2);
  display.println(buf);

  display.setTextSize(1);
  const char* jours[] = {"DIMANCHE","LUNDI","MARDI","MERCREDI","JEUDI","VENDREDI","SAMEDI"};
  unsigned long epoch = timeClient.getEpochTime();
  if (epoch > 100000) {
    int jrs = epoch / 86400L;
    int an = 1970;
    while (true) {
      int ja = (an % 4 == 0 && (an % 100 != 0 || an % 400 == 0)) ? 366 : 365;
      if (jrs < ja) break;
      jrs -= ja; an++;
    }
    int jm[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (an % 4 == 0 && (an % 100 != 0 || an % 400 == 0)) jm[1] = 29;
    int mo = 0;
    while (jrs >= jm[mo]) { jrs -= jm[mo]; mo++; }
    String d = String(jours[timeClient.getDay()]) + " " + String(jrs+1) + "/" + String(mo+1) + "/" + String(an);
    display.getTextBounds(d, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((SCREEN_WIDTH - w) / 2, 52);
    display.println(d);
    display.drawFastHLine(20, 48, SCREEN_WIDTH - 40, SSD1306_WHITE);
  }
  display.display();
}

void afficherAction(const String &texte) {
  if (!oledOK) return;
  display.clearDisplay();
  int sz = (texte.length() > 8) ? 1 : 2;
  display.setTextSize(sz);
  display.setTextColor(SSD1306_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(texte, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, (SCREEN_HEIGHT - h) / 2);
  display.println(texte);
  display.display();
}

void afficherSplash() {
  if (!oledOK) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 5); display.println(F("Telecommande"));
  display.setCursor(8, 18); display.println(F("Portail Somfy"));
  display.drawFastHLine(10, 32, 108, SSD1306_WHITE);
  display.setCursor(20, 38); display.println(F("Ideaspark"));
  display.setCursor(28, 50); display.println(F("VR:2.1"));
  display.display();
}

void centrerTexte(const String &texte, int y, int taille) {
  display.setTextSize(taille);
  display.setTextColor(SSD1306_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(texte, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.println(texte);
}
