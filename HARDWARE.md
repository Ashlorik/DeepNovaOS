# Hardware and wiring

## Supported target

- ESP32-S3-DevKitC-1, target configuration documented for N8R2 (8 MB flash, 2 MB PSRAM).
- ST7735S TFT, 160x128, SPI.
- SSD1306 OLED, I2C, 128x64 (optional).
- MicroSD module on SPI (optional; check module logic-level compatibility).
- GY-521 / MPU6050 on the shared I2C bus (optional).
- Analog joystick and four active-low action buttons.

The repository's firmware pin assignments are defined in `NovaOS/nv_core.h`. Treat that file as authoritative if this document and a board revision ever differ.

## Pin map

| Function | ESP32-S3 GPIO | Notes |
|---|---:|---|
| TFT SCLK | 12 | SPI clock |
| TFT MOSI | 11 | SPI data to display |
| TFT MISO | 14 | SPI data from peripherals; TFT may not use it |
| TFT CS | 13 | Display chip select |
| TFT DC | 9 | Data/command |
| TFT RST | 10 | Display reset |
| TFT backlight | 15 | Backlight control |
| SD CS | 21 | Shared SPI bus |
| Joystick X | 4 | Analog input |
| Joystick Y | 5 | Analog input |
| Joystick press | 3 | Active-low, `INPUT_PULLUP` |
| Button A | 16 | Active-low, `INPUT_PULLUP` |
| Button B | 6 | Active-low, `INPUT_PULLUP` |
| Button X | 7 | Active-low, `INPUT_PULLUP` |
| Button Y | 2 | Active-low, `INPUT_PULLUP` |
| I2C SCL | 41 | OLED + MPU6050 shared bus |
| I2C SDA | 42 | OLED + MPU6050 shared bus |
| Battery sense | 8 | Divider/board-specific input; verify hardware before use |
| Analog input | 1 | Auxiliary ADC input |
| Signal output | 47 | Auxiliary output |

## I2C modules

| Module | Signal | Connection / expected address |
|---|---|---|
| SSD1306 OLED | SDA/SCL | GPIO42/GPIO41; address depends on module, commonly 0x3C or 0x3D |
| GY-521 / MPU6050 | SDA/SCL | GPIO42/GPIO41; MPU6050 address 0x68 or 0x69 |
| RTC (optional) | SDA/SCL | Same bus only if its address does not conflict |

Use a 3.3 V-compatible logic interface for ESP32-S3 GPIO. GY-521 breakout boards vary: check the exact board's regulator and pull-up arrangement. Do not assume every module's VCC pin or I2C pull-ups are safe at 5 V.

## Before powering on

1. Disconnect USB and external power before wiring.
2. Verify the exact ESP32-S3 board pin labels against its schematic.
3. Check display/SD module logic voltage and current requirements.
4. Confirm no two modules drive the same chip-select line.
5. Check I2C addresses if adding an RTC or another sensor.
6. Power the board from a suitable regulated source; do not connect a bare Li-ion cell directly to 3V3.

This is a source-level pin map, not a validated PCB design. Verify your exact modules and wiring before applying power.
