# ESP32-S3 DNS Ad-Blocker — Raspored pinova (Pinout)

**Ploča:** ESP32-S3-WROOM-1 `N16R8` (16 MB QIO Flash, 8 MB OPI PSRAM) + GPIO extension board.

---

## 1. Zbirna tabela GPIO pinova na ESP32-S3

| ESP32-S3 pin | Makro (`pins.h`) | Komponenta | Pin na komponenti | Napomena |
| :--- | :--- | :--- | :--- | :--- |
| **GPIO 4** | `PIN_JOY_X` | Džojstik | `VRx` | `ADC1_CH3` — levo/desno u meniju (kalibriše se pri startu) |
| **GPIO 5** | `PIN_JOY_Y` | Džojstik | `VRy` | `ADC1_CH4` — opciono (ne koristi se u meniju zbog lufta na Y) |
| **GPIO 6** | `PIN_JOY_SW` | Džojstik | `SW` | `INPUT_PULLUP` — klik (`LOW` kad je pritisnuto) |
| **GPIO 8** | `PIN_I2C_SDA` | LCD1602 (I2C) | `SDA` | I2C podaci (adresa `0x27`) |
| **GPIO 9** | `PIN_I2C_SCL` | LCD1602 (I2C) | `SCL` | I2C takt |
| **GPIO 10** | `PIN_RGB_R` | RGB LED | `R` (crvena) | Preko `220 Ω` otpornika |
| **GPIO 11** | `PIN_RGB_G` | RGB LED | `G` (zelena) | Preko `220 Ω` otpornika |
| **GPIO 12** | `PIN_RGB_B` | RGB LED | `B` (plava) | Preko `220 Ω` otpornika |
| **GPIO 13** | `PIN_SR_DATA` | 74HC595N | `DS` / `SER` (pin 14) | Serijski podaci za LED bar |
| **GPIO 14** | `PIN_SR_CLOCK` | 74HC595N | `SHCP` / `SRCLK` (pin 11) | Shift takt |
| **GPIO 15** | `PIN_SR_LATCH` | 74HC595N | `STCP` / `RCLK` (pin 12) | Latch (osvežavanje izlaza) |
| **GPIO 16** | `PIN_BUZZER` | Aktivni buzzer | `+` (duža nožica) | `HIGH` = zvuk, `LOW` = tišina |

---

## 2. Detaljan pinout: `74HC595N` (DIP-16) + LED bar graf

Postavljanje na breadboard: čip ide **preko središnjeg kanala**, sa **zarezom na levoj strani**.

```text
      16   15   14   13   12   11   10   9
     VCC   Q0   DS   OE  STCP SHCP  MR  Q7'
    +-------------------------------------+
   )  74HC595N (zarez levo)               |
    +-------------------------------------+
      Q1   Q2   Q3   Q4   Q5   Q6   Q7  GND
       1    2    3    4    5    6    7    8
```

| Pin na 74HC595N | Oznaka | Povezano na | Napomena |
| :---: | :--- | :--- | :--- |
| **1** | `Q1` (`QB`) | `220 Ω` → LED bar segment 2 (`+`) | `-` strana segmenta 2 → `GND` |
| **2** | `Q2` (`QC`) | `220 Ω` → LED bar segment 3 (`+`) | `-` strana segmenta 3 → `GND` |
| **3** | `Q3` (`QD`) | `220 Ω` → LED bar segment 4 (`+`) | `-` strana segmenta 4 → `GND` |
| **4** | `Q4` (`QE`) | `220 Ω` → LED bar segment 5 (`+`) | `-` strana segmenta 5 → `GND` |
| **5** | `Q5` (`QF`) | `220 Ω` → LED bar segment 6 (`+`) | `-` strana segmenta 6 → `GND` |
| **6** | `Q6` (`QG`) | `220 Ω` → LED bar segment 7 (`+`) | `-` strana segmenta 7 → `GND` |
| **7** | `Q7` (`QH`) | `220 Ω` → LED bar segment 8 (`+`) | `-` strana segmenta 8 → `GND` |
| **8** | `GND` | **`GND`** (`-` šina) | Masa čipa |
| **9** | `Q7'` (`QH'`) | *(slobodan)* | Serijski izlaz za eventualni 2. čip |
| **10** | `MR` (`SRCLR`) | **`3V3`** (`+` šina) | Mora na `3V3` (aktivan reset na `LOW`) |
| **11** | `SHCP` (`SRCLK`) | **`GPIO 14`** (`PIN_SR_CLOCK`) | Shift takt |
| **12** | `STCP` (`RCLK`) | **`GPIO 15`** (`PIN_SR_LATCH`) | Latch takt |
| **13** | `OE` | **`GND`** (`-` šina) | Mora na `GND` da bi izlazi bili aktivni |
| **14** | `DS` (`SER`) | **`GPIO 13`** (`PIN_SR_DATA`) | Serijski ulaz podataka |
| **15** | `Q0` (`QA`) | `220 Ω` → LED bar segment 1 (`+`) | `-` strana segmenta 1 → `GND` |
| **16** | `VCC` | **`3V3`** (`+` šina) | Napajanje čipa |

*(Ako LED bar graf ima 10 segmenata, koriste se prvih 8, a segmenti 9 i 10 ostaju prazni.)*

---

## 3. Napajanje i masa za ostale komponente

| Komponenta | Napajanje | Masa (`GND`) | Dodatne veze |
| :--- | :--- | :--- | :--- |
| **LCD1602 (I2C)** | `VCC` → **`5V`** | `GND` → `GND` | Kontrast se podešava plavim potenciometrom pozadi |
| **Džojstik (KY-023)** | `+5V` / `VCC` → **`3V3`** | `GND` → `GND` | Nikako na `5V` (ESP32-S3 ADC pinovi su 3.3 V) |
| **RGB LED (zajednička katoda)** | — (preko GPIO 10–12) | Najduža nožica (`-`) → `GND` | Svaka boja preko svog `220 Ω` otpornika |
| **Aktivni buzzer** | — (preko GPIO 16) | `-` (kraća nožica) → `GND` | Po želji dodati `220 Ω` u seriju ako je preglasan |

> **Zajednička masa:** Sve `GND` linije (ESP32, `-` šina breadboard-a i sve komponente) moraju biti spojene u jednu zajedničku masu.

---

## 4. Pinovi koje NE treba koristiti na ESP32-S3 `N16R8`

- **GPIO 35, 36, 37:** Rezervisani za internu **8 MB OPI PSRAM** memoriju na `N16R8` modulu.
- **GPIO 19, 20:** Interni USB D-/D+ (`USB-OTG` / USB-CDC).
- **GPIO 43, 44:** `UART0` (`TX0`/`RX0`) za flešovanje i serijski monitor.
- **GPIO 0, 3, 45, 46:** Strapping pinovi (utiču na boot režim i napon fleša).
- **ADC2 pinovi (GPIO 11–20):** Ne koristiti za `analogRead()` dok radi Wi-Fi (zato su `JOY_X` i `JOY_Y` na **ADC1** — GPIO 4 i 5).

---

## 5. `include/pins.h` (spremno za firmware)

```cpp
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
```

---

## 6. Status testiranja komponenti

- [x] RGB LED (`GPIO 10, 11, 12`)
- [x] LCD1602 I2C (`GPIO 8, 9`, adresa `0x27`)
- [x] Aktivni buzzer (`GPIO 16`)
- [x] Džojstik `VRx` + `SW` (`GPIO 4, 6`) — `VRy` (`GPIO 5`) preskočen u meniju zbog lufta na Y potenciometru
- [x] `74HC595N` + LED bar graf (`GPIO 13, 14, 15`) [ ] `74HC595` + LED bar graf (`GPIO 13, 14, 15`)
