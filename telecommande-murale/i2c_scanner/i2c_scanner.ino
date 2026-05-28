// TEST U8g2 MULTI-CONSTRUCTEUR
#include <Wire.h>
#include <U8g2lib.h>

#define LED 2

// Differents constructeurs U8g2 pour SSD1306 128x64
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2_1(U8G2_R0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_2_HW_I2C u8g2_2(U8G2_R0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_VCOMH0_1_HW_I2C u8g2_3(U8G2_R0, U8X8_PIN_NONE);

bool ok = false;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== TEST U8g2 MULTI ===");
  
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
  
  // GPIO16 HIGH
  pinMode(16, OUTPUT);
  digitalWrite(16, HIGH);
  delay(500);
  
  Wire.begin(4, 5);
  Wire.setClock(100000);
  delay(200);

  // Essayer chaque constructeur
  for (int i = 1; i <= 3; i++) {
    Serial.print("Constructeur ");
    Serial.print(i);
    Serial.print("... ");
    
    bool result = false;
    switch(i) {
      case 1: result = u8g2_1.begin(); break;
      case 2: result = u8g2_2.begin(); break;
      case 3: result = u8g2_3.begin(); break;
    }
    
    if (result) {
      Serial.println("OK !");
      ok = true;
      
      switch(i) {
        case 1: u8g2_1.firstPage(); do { u8g2_1.setFont(u8g2_font_ncenB24_tr); u8g2_1.drawStr(5, 40, "OK1"); } while(u8g2_1.nextPage()); break;
        case 2: u8g2_2.firstPage(); do { u8g2_2.setFont(u8g2_font_ncenB24_tr); u8g2_2.drawStr(5, 40, "OK2"); } while(u8g2_2.nextPage()); break;
        case 3: u8g2_3.firstPage(); do { u8g2_3.setFont(u8g2_font_ncenB24_tr); u8g2_3.drawStr(5, 40, "OK3"); } while(u8g2_3.nextPage()); break;
      }
      
      Serial.print(" -> Constructeur ");
      Serial.print(i);
      Serial.println(" affiche !");
      digitalWrite(LED, LOW);
      while(1) delay(1000);
    } else {
      Serial.println("non");
    }
  }
  
  if (!ok) {
    Serial.println("AUCUN constructeur");
    while(1) {
      for(int i=0;i<3;i++) {
        digitalWrite(LED, LOW); delay(150);
        digitalWrite(LED, HIGH); delay(150);
      }
      delay(800);
    }
  }
}

void loop() {}
