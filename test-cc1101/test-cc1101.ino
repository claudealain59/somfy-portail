/**
 * Test CC1101 — Lecture directe du registre VERSION
 * 
 * CÂBLAGE (carte AZ-DELIVERY ESP8266MOD 12-F) :
 *   🔵 SCK  (pin⑤) → GPIO14 (HSCLK) = D5
 *   🟣 MISO (pin⑦) → GPIO12 (HMISO) = D6
 *   ⚫ MOSI (pin⑥) → GPIO13 (HMOSI) = D7
 *   ⚪ CSN  (pin④) → GPIO15 (HCS)   = D8
 *   ⚪ VCC  (pin②) → 3.3V
 *   🟡 GND  (pin①) → GND
 */
#include <SPI.h>

// Pins en GPIO (= ce qui est écrit sur la carte)
#define PIN_CSN  15   // GPIO15 (HCS)   = D8
#define PIN_SCK  14   // GPIO14 (HSCLK) = D5
#define PIN_MISO 12   // GPIO12 (HMISO) = D6
#define PIN_MOSI 13   // GPIO13 (HMOSI) = D7

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== TEST CC1101 ===");

  pinMode(PIN_CSN, OUTPUT);
  digitalWrite(PIN_CSN, HIGH);

  SPI.begin();
  SPI.setDataMode(SPI_MODE0);
  SPI.setFrequency(1000000);

  Serial.println("Lecture du registre VERSION (0x31)...");
  
  delay(100);
  
  digitalWrite(PIN_CSN, LOW);
  delayMicroseconds(10);
  
  // Read status register: 0x31 | 0x80 (read burst) = 0xB1
  byte version = SPI.transfer(0x31 | 0x80);
  version = SPI.transfer(0x00);
  
  digitalWrite(PIN_CSN, HIGH);

  Serial.print("Valeur lue : 0x");
  Serial.println(version, HEX);

  if (version > 0 && version < 255) {
    Serial.println("✅ CC1101 DÉTECTÉ !");
  } else {
    Serial.println("⚠️ CC1101 NON DÉTECTÉ");
    Serial.println("Vérifie le câblage et l'alimentation.");
  }

  Serial.println("\nTest PATABLE...");
  digitalWrite(PIN_CSN, LOW);
  delayMicroseconds(10);
  SPI.transfer(0x3E | 0x40); // Write burst to PATABLE
  SPI.transfer(0xC0);        // Puissance max
  for (int i = 1; i < 8; i++) SPI.transfer(0x00);
  digitalWrite(PIN_CSN, HIGH);
  delay(100);

  digitalWrite(PIN_CSN, LOW);
  delayMicroseconds(10);
  version = SPI.transfer(0x31 | 0x80);
  version = SPI.transfer(0x00);
  digitalWrite(PIN_CSN, HIGH);
  
  Serial.print("Valeur après écriture : 0x");
  Serial.println(version, HEX);
  
  if (version > 0 && version < 255) {
    Serial.println("✅ OK - Module opérationnel");
  } else {
    Serial.println("⚠️ Le module ne répond toujours pas");
  }
  
  Serial.println("\n=== FIN TEST ===");
}

void loop() {}
