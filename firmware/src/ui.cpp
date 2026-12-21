
#include "ui.h"
#include "Arduino.h"
#include "esp32-hal-adc.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "pins.h"
#include "stats.h"
#include "settings.h"
#include <Wire.h>
#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <cstdint>
#include <cstdio>

static LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

static const int SCREEN_COUNT = 4;
static const int JOY_MARGIN = 900;
static const uint32_t JOY_LOCK_MS = 220;
static const uint32_t SW_LOCK_MS = 350;
static const uint32_t BLOCK_FLASH_MS = 150;
static const uint32_t ALARM_MS = 80;
static const uint32_t LOAD_WINDOW_MS = 5000;
static const int LOAD_MAX = 32;

static int screen = 0;
static int center_x = 2048;
static uint32_t joy_unlock_at = 0;
static uint32_t sw_unlock_at = 0;
static bool sw_was_down = false;

static volatile uint32_t flash_until = 0;
static volatile uint32_t beep_until = 0;

static uint32_t query_times[LOAD_MAX];
static int query_head = 0;
static int query_count = 0;
static uint32_t seen_queries = 0;

static volatile bool pause_requested = false;

static void set_rgb(bool r, bool g, bool b)
{
    digitalWrite(PIN_RGB_R, r ? HIGH : LOW);
    digitalWrite(PIN_RGB_G, g ? HIGH : LOW);
    digitalWrite(PIN_RGB_B, b ? HIGH : LOW);
}

static void set_led_bar(int count)
{
    if (count < 0) count = 0;
    if (count > 8) count = 8;

    uint8_t mask = 0;
    if (count > 0) mask = (uint8_t) ((1U << count) - 1U);

    digitalWrite(PIN_SR_LATCH, LOW);
    shiftOut(PIN_SR_DATA, PIN_SR_CLOCK, MSBFIRST, mask);
    digitalWrite(PIN_SR_LATCH, HIGH);
}

static void print_line(int row, const char *text)
{
    char line[17];
    int i = 0;

    while (i < 16 && text[i] != '\0') {
        line[i] = text[i];
        i++;
    }

    while (i < 16) {
        line[i] = ' ';
        i++;
    }

    line[16] = '\0';

    lcd.setCursor(0, row);
    lcd.print(line);
}

static void remember_queries()
{
    uint32_t now_count = stats_queries();

    while (seen_queries < now_count) {
        query_times[query_head] = millis();
        query_head = (query_head + 1) % LOAD_MAX;

        if (query_count < LOAD_MAX) query_count++;

        seen_queries++;
    }
}

static int load_level()
{
    uint32_t now = millis();
    int recent = 0;

    for (int i = 0; i < query_count; i++) {
        if (now - query_times[i] <= LOAD_WINDOW_MS) recent++;
    }

    if (recent > 8) return 8;

    return recent;
}

static void draw_screen()
{
    char line[17];

    if (screen == 0) {
        snprintf(line, sizeof(line), "Queries: %lu", (unsigned long) stats_queries());
        print_line(0, line);
        snprintf(line, sizeof(line), "Block: %lu", (unsigned long) stats_blocked_count());
        print_line(1, line);
    } else if (screen == 1) {
        print_line(0, "IP Address");
        print_line(1, WiFi.localIP().toString().c_str());
    } else if (screen == 2) {
        print_line(0, "Last blocked");
        char name[256];
        stats_last_blocked_copy(name, sizeof(name));

        if (name[0] == '\0') print_line(1, "-");
        else print_line(1, name);
    } else {
        print_line(0, "Pause");
        print_line(1, settings_paused() ? "YES" : "NO");
    }
}

void ui_begin()
{
    pinMode(PIN_JOY_SW, INPUT_PULLUP);
    pinMode(PIN_RGB_R, OUTPUT);
    pinMode(PIN_RGB_G, OUTPUT);
    pinMode(PIN_RGB_B, OUTPUT);
    pinMode(PIN_SR_DATA, OUTPUT);
    pinMode(PIN_SR_CLOCK, OUTPUT);
    pinMode(PIN_SR_LATCH, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
    set_rgb(false, false, false);
    set_led_bar(0);

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    lcd.init();
    lcd.backlight();

    long sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += analogRead(PIN_JOY_X);
        delay(10);
    }
    center_x = sum / 16;

    draw_screen();
}

void ui_notify_blocked()
{
    flash_until = millis() + BLOCK_FLASH_MS;
}

void ui_notify_alarm()
{
    beep_until = millis() + ALARM_MS;
}

void ui_poll()
{
    uint32_t now = millis();

    remember_queries();
    set_led_bar(load_level());

    if (flash_until != 0 && (int32_t) (now - flash_until) >= 0) flash_until = 0;

    if (flash_until != 0) set_rgb(true, false, false);
    else if (settings_paused()) set_rgb(true, true, false);
    else set_rgb(false, true, false);

    if (beep_until != 0 && (int32_t) (now - beep_until) < 0) {
        digitalWrite(PIN_BUZZER, HIGH); 
    } else {
        digitalWrite(PIN_BUZZER, LOW);
        beep_until = 0;
    }

    int x = analogRead(PIN_JOY_X);
    if ((int32_t) (now - joy_unlock_at) >= 0) {
        if (x < center_x - JOY_MARGIN) {
            screen = (screen + SCREEN_COUNT - 1) % SCREEN_COUNT;
            joy_unlock_at = now + JOY_LOCK_MS;
        } else if (x > center_x + JOY_MARGIN) {
            screen = (screen + 1) % SCREEN_COUNT;
            joy_unlock_at = now + JOY_LOCK_MS;
        }
    }

    bool down = digitalRead(PIN_JOY_SW) == LOW;
    if (down && !sw_was_down && (int32_t) (now - sw_unlock_at) >= 0) {
        if (screen == 3) pause_requested = true;
        sw_unlock_at = now + SW_LOCK_MS;
    }

    sw_was_down = down;

    draw_screen();
}

bool ui_take_pause_request()
{
    if (!pause_requested) return false;

    pause_requested = false;

    return true;
}
