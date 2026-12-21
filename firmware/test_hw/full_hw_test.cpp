#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pinovi iz PINOUT.md
constexpr int PIN_I2C_SDA   = 8;
constexpr int PIN_I2C_SCL   = 9;
constexpr uint8_t LCD_ADDR  = 0x27;

constexpr int PIN_JOY_X     = 4;
constexpr int PIN_JOY_SW    = 6;

constexpr int PIN_RGB_R     = 10;
constexpr int PIN_RGB_G     = 11;
constexpr int PIN_RGB_B     = 12;

constexpr int PIN_SR_DATA   = 13; // 74HC595 pin 14 (DS)
constexpr int PIN_SR_CLOCK  = 14; // 74HC595 pin 11 (SHCP)
constexpr int PIN_SR_LATCH  = 15; // 74HC595 pin 12 (STCP)

constexpr int PIN_BUZZER    = 16;

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

int centerX = 2048;
int ledNivo = 4;   // 0..8 upaljenih LED na bar grafu
int rezim = 0;     // 0=AKTIVAN (zelena), 1=PAUZA (zuta), 2=ALARM (crvena)

void setRgb(bool r, bool g, bool b) {
    digitalWrite(PIN_RGB_R, r ? HIGH : LOW);
    digitalWrite(PIN_RGB_G, g ? HIGH : LOW);
    digitalWrite(PIN_RGB_B, b ? HIGH : LOW);
}

void setLedBar(int count) {
    count = constrain(count, 0, 8);
    uint8_t mask = (count == 0) ? 0x00 : (uint8_t)((1U << count) - 1U);
    digitalWrite(PIN_SR_LATCH, LOW);
    shiftOut(PIN_SR_DATA, PIN_SR_CLOCK, MSBFIRST, mask);
    digitalWrite(PIN_SR_LATCH, HIGH);
}

void beep(int ms = 40) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(ms);
    digitalWrite(PIN_BUZZER, LOW);
}

void osveziPrikaz() {
    const char* tekstRezima[] = {"AKTIVAN", "PAUZA  ", "ALARM  "};
    if (rezim == 0) setRgb(false, true, false);       // zelena
    else if (rezim == 1) setRgb(true, true, false);   // zuta
    else setRgb(true, false, false);                  // crvena

    setLedBar(ledNivo);

    lcd.setCursor(0, 0);
    lcd.print("Status: ");
    lcd.print(tekstRezima[rezim]);
    lcd.setCursor(0, 1);
    lcd.printf("LED bar: %d/8    ", ledNivo);
}

void setup() {
    Serial.begin(115200);

    pinMode(PIN_JOY_SW, INPUT_PULLUP);
    pinMode(PIN_RGB_R, OUTPUT);
    pinMode(PIN_RGB_G, OUTPUT);
    pinMode(PIN_RGB_B, OUTPUT);
    pinMode(PIN_SR_DATA, OUTPUT);
    pinMode(PIN_SR_CLOCK, OUTPUT);
    pinMode(PIN_SR_LATCH, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    // 1. LCD
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Full HW Test");
    lcd.setCursor(0, 1);
    lcd.print("Kalibracija...");

    // 2. Kalibracija X ose dzojstika (ne diraj palicu pri startu)
    long suma = 0;
    for (int i = 0; i < 16; i++) {
        suma += analogRead(PIN_JOY_X);
        delay(10);
    }
    centerX = suma / 16;
    Serial.printf("Kalibrisan centerX = %d\n", centerX);

    // 3. Test RGB LED (R -> G -> B)
    setRgb(true, false, false); delay(350);
    setRgb(false, true, false); delay(350);
    setRgb(false, false, true); delay(350);
    setRgb(false, false, false);

    // 4. Test 74HC595 + LED bar (0 -> 8)
    for (int i = 0; i <= 8; i++) {
        setLedBar(i);
        delay(150);
    }

    // 5. Kratki beep da je sve spremno
    beep(40);
    delay(80);
    beep(40);

    lcd.clear();
    osveziPrikaz();
    Serial.println("Spreman! Pomeraj dzojstik levo/desno za LED bar, klik za RGB/status.");
}

void loop() {
    int x = analogRead(PIN_JOY_X);

    if (x < centerX - 900 && ledNivo > 0) {
        ledNivo--;
        osveziPrikaz();
        beep(30);
        Serial.printf("Levo -> LED bar %d/8 (X=%d)\n", ledNivo, x);
        delay(220);
    } else if (x > centerX + 900 && ledNivo < 8) {
        ledNivo++;
        osveziPrikaz();
        beep(30);
        Serial.printf("Desno -> LED bar %d/8 (X=%d)\n", ledNivo, x);
        delay(220);
    }

    if (digitalRead(PIN_JOY_SW) == LOW) {
        rezim = (rezim + 1) % 3;
        osveziPrikaz();
        beep(80);
        Serial.printf("Klik SW -> rezim %d\n", rezim);
        delay(350);
    }

    delay(20);
}
