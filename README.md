# DeepNovaOS 1.6

**Custom ESP32-S3 firmware, games, motion tools, UI customization and experimental USB display streaming.**

> Hardware/software project status: this repository documents the source archive as supplied. Full Arduino-ESP32 compilation and physical ESP32-S3 + ST7735 validation are not yet confirmed. See [BUILD_STATUS.md](BUILD_STATUS.md) before flashing or relying on streaming.

## Highlights

- ST7735 160×128 SPI display and optional SSD1306 OLED.
- ESP32-S3 target configuration for N8R2 (8 MB flash / 2 MB PSRAM).
- Analog joystick + ABXY controls.
- Tools, games, demos, network utilities, file browser and system settings.
- Optional GY-521 / MPU6050 motion tools and games.
- Portrait home screen; legacy applications remain landscape 160×128.
- On-device UI Studio and desktop DeepNova Studio customization.
- Experimental Linux Mint USB desktop streaming to ST7735 using DNFR v1.

## Repository map

```text
DeepNovaOS-1.6/
├── NovaOS/                 # ESP32 firmware (.ino + modules)
├── Studio/                 # Windows/Linux UI configuration app
├── Linux/                  # Linux Mint capture + DNFR streaming
├── docs/screenshots/       # Illustrative interface mockups
├── HARDWARE.md             # ESP32 target, modules and wiring
├── MODULES.md              # Firmware/software module guide
├── BUILD_STATUS.md         # Verified vs unverified checks
├── AUDIT.md                # Audit and known limitations
└── CHANGES.md              # Version history
```

## Hardware

Main target: **ESP32-S3-DevKitC-1 N8R2**. Display: **ST7735S 160×128**. Optional modules: SSD1306 I2C OLED, microSD SPI, GY-521/MPU6050 I2C, analog joystick and four buttons.

See [HARDWARE.md](HARDWARE.md) for the full GPIO table, module wiring and power cautions. Do not wire from memory: verify the exact breakout board and ESP32-S3 pinout.

## Firmware build

The source uses Arduino-ESP32 and LovyanGFX/U8g2. The archive documents this target command:

```bash
arduino-cli compile --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default,PSRAM=enabled,FlashSize=8M,PartitionScheme=default_8MB" NovaOS
```

The exact FQBN menu options depend on the installed Espressif Arduino core version. Install the ESP32 platform and required libraries first; consult [BUILD_STATUS.md](BUILD_STATUS.md). Do not treat a successful host-side syntax test as a complete firmware build.

## DeepNova Studio (desktop customization)

Python 3 + Tkinter + pyserial:

```bash
cd Studio
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python3 DeepNovaStudio.py
```

On Windows, install Python 3 with Tk support, then run `Start_DeepNovaStudio.bat` or use the commands in [Studio/README.md](Studio/README.md).

Before connecting, disable the legacy Serial Mirror. Studio and streaming use the USB serial interface exclusively; do not open the same port in two applications.

## Linux Mint desktop streaming (experimental)

```bash
cd Linux
./install_mint.sh
source .venv/bin/activate
python deepnova_stream.py
```

If serial access is denied:

```bash
sudo usermod -aG dialout "$USER"
```

Log out and back in. Select the ESP32 USB serial device (usually `/dev/ttyACM*` or `/dev/ttyUSB*`). Start conservatively at 5–10 FPS. The Linux client is a **user-space application**, not a Linux kernel graphics driver. Actual device acknowledgement, throughput and panel refresh require physical testing.

See [Linux/README.md](Linux/README.md) for the DNFR v1 packet format and troubleshooting.

## Screenshots

The images below are **illustrative mockups**, not photographs or verified captures from a running device:

### Home UI concept

![DeepNovaOS home UI mockup](docs/screenshots/home-ui-mockup.png)

### Desktop Studio concept

![DeepNova Studio mockup](docs/screenshots/studio-ui-mockup.png)

## Important limitations

- Full Arduino-ESP32 firmware build is not confirmed in the supplied build environment.
- Physical testing on ESP32-S3 + ST7735 has not been completed here.
- USB DNFR streaming is experimental; start at 5–10 FPS and expect to validate the serial acknowledgement on the actual board.
- Portrait mode is currently for the home screen. Legacy apps retain landscape geometry.
- DeepNova Studio and DNFR streaming cannot share one USB serial port simultaneously.

## Documentation

- [Hardware and wiring](HARDWARE.md)
- [Firmware/software modules](MODULES.md)
- [Build and validation status](BUILD_STATUS.md)
- [Audit and known risks](AUDIT.md)
- [Changelog](CHANGES.md)
- [Linux Mint client](Linux/README.md)
- [Desktop configurator](Studio/README.md)

## License

No open-source license is included in this source archive. Until a license is added by the repository owner, normal copyright restrictions apply; do not assume the code is public domain or freely reusable.
