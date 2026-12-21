
#pragma once

// I2C - LCD1602
constexpr int PIN_I2C_SDA   = 8;
constexpr int PIN_I2C_SCL   = 9;
constexpr uint8_t LCD_ADDR  = 0x27;

// Dzojstik (ADC1 - radi bez konflikta sa Wi-Fi)
constexpr int PIN_JOY_X     = 4;
constexpr int PIN_JOY_Y     = 5;  // opciono
constexpr int PIN_JOY_SW    = 6;

// RGB LED (zajednicka katoda, preko 220 oma)
constexpr int PIN_RGB_R     = 10;
constexpr int PIN_RGB_G     = 11;
constexpr int PIN_RGB_B     = 12;

// Shift registar 74HC595N + LED bar graf (8 segmenata)
constexpr int PIN_SR_DATA   = 13; // DS / SER (pin 14)
constexpr int PIN_SR_CLOCK  = 14; // SHCP / SRCLK (pin 11)
constexpr int PIN_SR_LATCH  = 15; // STCP / RCLK (pin 12)

// Aktivni buzzer
constexpr int PIN_BUZZER    = 16;
