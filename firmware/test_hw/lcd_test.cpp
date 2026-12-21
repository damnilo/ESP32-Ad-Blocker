#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

constexpr uint8_t I2C_SDA = 8;
constexpr uint8_t I2C_SCL = 9;

LiquidCrystal_I2C* lcd = nullptr;

uint8_t scanI2C() {
  for (uint8_t addr = 0x08; addr < 0x78; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Pronadjen I2C uredjaj na adresi: 0x%02X\n", addr);
      return addr;
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(I2C_SDA, I2C_SCL);
  uint8_t addr = scanI2C();

  if (addr == 0) {
    Serial.println("I2C LCD nije pronadjen! Proveri SDA (8), SCL (9), 5V i GND.");
    return;
  }

  lcd = new LiquidCrystal_I2C(addr, 16, 2);
  lcd->init();
  lcd->backlight();
  lcd->setCursor(0, 0);
  lcd->print("ESP32 Ad-Blocker");
  lcd->setCursor(0, 1);
  lcd->printf("LCD OK (0x%02X)", addr);
  Serial.println("Tekst ispisan na LCD!");
}

void loop() {
  if (!lcd) return;
  static uint32_t sec = 0;
  lcd->setCursor(13, 1);
  lcd->printf("%3lu", sec++ % 1000);
  delay(1000);
}
