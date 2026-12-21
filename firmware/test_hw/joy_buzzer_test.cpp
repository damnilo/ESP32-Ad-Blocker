#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define I2C_SDA 8
#define I2C_SCL 9
#define JOY_X   4
#define JOY_SW  6
#define BUZZER  16

LiquidCrystal_I2C lcd(0x27, 16, 2);

int centerX = 2048;
int ekran = 0;
bool blokiranjeAktivno = true;

const char* ekrani[] = {
    "Status: AKTIVAN ",
    "Blokirano: 42   ",
    "Wi-Fi: OK       ",
    "Lista: 120k dom."
};

void beep(int trajanjeMs = 40) {
    digitalWrite(BUZZER, HIGH);
    delay(trajanjeMs);
    digitalWrite(BUZZER, LOW);
}

void prikaziEkran() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ESP32 Ad-Blocker");
    lcd.setCursor(0, 1);
    if (ekran == 0) {
        lcd.print(blokiranjeAktivno ? "Status: AKTIVAN" : "Status: PAUZA");
    } else {
        lcd.print(ekrani[ekran]);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(JOY_SW, INPUT_PULLUP);
    pinMode(BUZZER, OUTPUT);
    digitalWrite(BUZZER, LOW);

    // Automatska kalibracija sredine X ose (ne diraj dzojstik pri startu)
    long suma = 0;
    for (int i = 0; i < 16; i++) {
        suma += analogRead(JOY_X);
        delay(10);
    }
    centerX = suma / 16;
    Serial.printf("Kalibrisan centerX = %d\n", centerX);

    Wire.begin(I2C_SDA, I2C_SCL);
    lcd.init();
    lcd.backlight();
    prikaziEkran();
}

void loop() {
    int x = analogRead(JOY_X);

    if (x < centerX - 900) {
        ekran = (ekran + 3) % 4;  // levo
        prikaziEkran();
        beep(35);
        Serial.printf("Levo -> ekran %d (X=%d)\n", ekran, x);
        delay(300);
    } else if (x > centerX + 900) {
        ekran = (ekran + 1) % 4;  // desno
        prikaziEkran();
        beep(35);
        Serial.printf("Desno -> ekran %d (X=%d)\n", ekran, x);
        delay(300);
    }

    if (digitalRead(JOY_SW) == LOW) {
        blokiranjeAktivno = !blokiranjeAktivno;
        ekran = 0;
        prikaziEkran();
        beep(80);
        Serial.println("Klik SW -> toggle statusa");
        delay(350);
    }

    delay(20);
}
