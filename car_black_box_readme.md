# Car Black Box (PIC16F877A)

![Language](https://img.shields.io/badge/Language-Embedded%20C-blue.svg)
[![Compiler](https://img.shields.io/badge/Compiler-MPLAB%20XC8-green.svg)](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers)
[![MCU](https://img.shields.io/badge/MCU-PIC16F877A-orange.svg)](https://www.microchip.com/en-us/product/pic16f877a)
[![Simulator](https://img.shields.io/badge/Simulator-PICSimLab%20%7C%20PICGenios-lightgrey.svg)](https://lcgamboa.github.io/picsimlab_docs/stable/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

An embedded **Car Black Box / Event Data Recorder (EDR)** built on the **PIC16F877A** microcontroller using **MPLAB X IDE + XC8** and simulated on **PICSimLab (PICGenios)**. The system displays live RTC time, vehicle event/gear state, and ADC-based speed on a 16x2 Character LCD, logs events to external I2C EEPROM, and provides a password-protected menu for viewing/clearing logs and changing the password.

## Table of Contents

* [Features](#features)
* [Hardware & Pin Configuration](#hardware--pin-configuration)
* [Project Structure](#project-structure)
* [User Interface & Controls](#user-interface--controls)
* [EEPROM Memory Map](#eeprom-memory-map)
* [Build & Simulation](#build--simulation)

## Features

* **Live Dashboard:** Displays current RTC time (`HH:MM:SS`), current event (`ON`, `G1`–`G4`, `GN`, `GR`, `C `), and vehicle speed (`00`–`99`) read from the `AN0` potentiometer.
* **Event Logging:** Captures gear shifts (`SW1`/`SW2`) and collision (`SW3`) events with timestamps and speed into external EEPROM (`AT24C04`), holding up to 10 rolling entries.
* **Password Protection:**
  * 4-digit binary password entered via `SW4` (`1`) and `SW5` (`0`) with masked `*` feedback and underline cursor.
  * Default password is `"1100"` (persisted in external EEPROM and preserved across resets).
  * Timer2-driven **5-second** per-key timeout returns to the dashboard.
  * **3 failed attempts** lock entry for **120 seconds** with a live countdown.
* **Admin Menu:**
  * **View Log (`view log`):** Scroll through recorded events stored in external EEPROM.
  * **Clear Log (`clear log`):** Resets the recorded log count and write index.
  * **Download Log (`Download log`):** Placeholder screen (returns to menu on `SW5`; UART export not yet implemented).
  * **Set Time (`set time`):** Placeholder screen (returns to menu on `SW5`; RTC editing not yet implemented).
  * **Change Password (`change pwd`):** Two-step enter & confirm flow that saves the new password to external EEPROM.

## Hardware & Pin Configuration

| Peripheral | Component / Port | Pins / Configuration | Purpose |
| :--- | :--- | :--- | :--- |
| **MCU** | `PIC16F877A` | 20 MHz crystal (`WDTE = OFF`) | Main controller |
| **CLCD (4-bit)** | `HD44780` 16x2 | Data: `PORTD` (`RD4–RD7`), `RS = RE2`, `EN = RE1` | Display UI |
| **Keypad** | Digital Switches | `PORTB` (`RB0–RB4`, active-low) | `SW1`–`SW5` input |
| **Speed Sensor** | Potentiometer (`P1-AN0`) | `RA0` / `AN0` (`ADCON1 = 0x82`, `ADCON0 = 0x81`) | Speed (`00`–`99`) |
| **RTC** | `DS1307` | MSSP I2C (`RC3 = SCL`, `RC4 = SDA`, 100 kHz) | Timekeeping |
| **EEPROM** | `AT24C04` | MSSP I2C (`RC3 = SCL`, `RC4 = SDA`, 100 kHz) | Logs & password |
| **Timeout Timer** | `Timer2` | `PR2 = 250` (20,000 ticks = 1 sec) | Password timeout & lock countdown |

### Switch Mapping (`PORTB`)
* **`SW1` (`RB0`):** Gear Up (`G1` → `G2` → `G3` → `G4` → `GN` → `GR`)
* **`SW2` (`RB1`):** Gear Down
* **`SW3` (`RB2`):** Collision (`C `)
* **`SW4` (`RB3`):** Open Password / Digit `'1'` / Menu Up / Long-press Enter / View Log Previous
* **`SW5` (`RB4`):** Open Password / Digit `'0'` / Menu Down / Long-press Exit / View Log Next

## Project Structure

```text
Car_Black_box.X/
├── main.c              # Initialization, keypad handling, screen state machine
├── car_black_box.c     # Dashboard, event logging, password check/change, menu, view log
├── car_black_box.h     # Screen/reset/status macros & function prototypes
├── clcd.c / clcd.h     # 4-bit HD44780 LCD driver
├── digital_keypad.c/.h # Level & state-change keypad driver
├── adc.c / adc.h       # 10-bit ADC driver (configures RE0-RE2 as digital)
├── i2c.c / i2c.h       # MSSP I2C master driver (100 kHz @ 20 MHz)
├── ds1307.c / ds1307.h # DS1307 RTC read/write driver
├── external_eeprom.c/.h# AT24C04 external EEPROM read/write driver
├── timer.c / timer.h   # Timer0/1/2 configuration (Timer2 used for 1s ticks)
└── isr.c               # Timer2 ISR updating return_time and sec counters
```

## User Interface & Controls

1. **Dashboard (`DASHBOARD_SCREEN`):**
   ```text
   TIME     EV  SP
   12:00:14 ON  38
   ```
   * Press `SW1` / `SW2` / `SW3` to log gear or collision events.
   * Press `SW4` or `SW5` to open the password prompt.

2. **Password Entry (`PASSWORD_SCREEN`):**
   ```text
   ENTER  PASSWORD
         *_
   ```
   * Enter 4 digits (`SW4` = `1`, `SW5` = `0`; default `"1100"`).
   * Returns to Dashboard after 5 seconds of inactivity; locks for 120 seconds after 3 wrong attempts.

3. **Main Menu (`MAIN_MENU_SCREEN`):**
   5 items: `view log`, `clear log`, `Download log`, `set time`, `change pwd`
   ```text
   *view log
    clear log
   ```
   * **Short press `SW4` / `SW5`:** Scroll Up / Down.
   * **Long press `SW4` (~1s):** Open highlighted option.
   * **Long press `SW5` (~1s):** Exit to Dashboard.

4. **View Log (`VIEW_LOG_SCREEN`):**
   ```text
   # TIME     EV SP
   0 12:00:14 GN 38
   ```
   * **Short press `SW4` / `SW5`:** Previous / Next log.
   * **Long press `SW4` or `SW5` (~1s):** Return to Main Menu.

5. **Change Password (`CHANGE_PASSWORD_SCREEN`):**
   * Prompts `Enter New Pwd` (4 digits) then `Re-enter New Pwd` (4 digits).
   * If both match, saves the new password to external EEPROM (`0x70`) and returns to the Main Menu.

## EEPROM Memory Map (`AT24C04`)

| Address Range | Size | Contents |
| :--- | :--- | :--- |
| `0x00` – `0x63` | 100 bytes (10 × 10 bytes) | Rolling car event logs (`HHMMSS` + `EV` + `SP`) |
| `0x70` – `0x73` | 4 bytes | Stored 4-digit system password (defaults to `"1100"`) |

## Build & Simulation

1. Open `Car_Black_box.X` in **MPLAB X IDE** (configured for `PIC16F877A` and **XC8 v4.00**) and run **Clean and Build**.
2. In **PICSimLab**, select board **PICGenios** (`PIC16F877A`, **20 MHz** clock).
3. Ensure the `LCD`, `SCK`, `SDA`, `RTC`, and `P1` DIP switches are **ON**.
4. Load `dist/default/production/Car_Black_box.X.production.hex`.

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
