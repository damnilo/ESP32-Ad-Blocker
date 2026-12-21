#include <Arduino.h>

constexpr uint8_t RGB_R = 10;
constexpr uint8_t RGB_G = 11;
constexpr uint8_t RGB_B = 12;
constexpr bool RGB_COMMON_ANODE = false;

void setRGB(bool r, bool g, bool b) {
  auto lvl = [](bool on) { return (on ^ RGB_COMMON_ANODE) ? HIGH : LOW; };
  digitalWrite(RGB_R, lvl(r));
  digitalWrite(RGB_G, lvl(g));
  digitalWrite(RGB_B, lvl(b));
}

void setup() {
  Serial.begin(115200);
  pinMode(RGB_R, OUTPUT);
  pinMode(RGB_G, OUTPUT);
  pinMode(RGB_B, OUTPUT);
  Serial.println("RGB test pokrenut!");
}

void loop() {
  Serial.println("Crvena"); setRGB(true, false, false);  delay(1000);
  Serial.println("Zelena"); setRGB(false, true, false);  delay(1000);
  Serial.println("Plava");  setRGB(false, false, true);  delay(1000);
  Serial.println("Zuta");   setRGB(true, true, false);   delay(1000);
  Serial.println("Off");    setRGB(false, false, false); delay(1000);
}
