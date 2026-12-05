# Firmware and software modules

The project is an Arduino-style ESP32 firmware with a header-based application layout.

## Firmware (`NovaOS/`)

| File | Responsibility |
|---|---|
| `NovaOS.ino` | Firmware entry point, app/category tables, app dispatch, settings and UI Studio app |
| `nv_core.h` | Pin definitions, display configuration, input, shared UI primitives, preferences, serial protocols |
| `nv_tools.h` | General-purpose tools |
| `nv_games.h` | Core mini-games |
| `nv_arcade.h` | Added arcade games and motion utilities |
| `nv_chip8.h` | CHIP-8 emulator |
| `nv_motion.h` | MPU6050/GY-521 driver and motion applications |
| `nv_net.h` | Network utilities and Wi-Fi functions |
| `nv_web.h` | Web file interface and storage operations |
| `nv_usb.h` | USB storage / MSC functionality |
| `nv_xgames.h` | Additional games |
| `nv_xtools.h` | Additional tools |
| `nv_xdemos.h` | Visual demos |
| `nv_nova2.h` | Additional NovaOS applications / UI functionality |

## Host applications

- `Studio/DeepNovaStudio.py`: desktop configuration utility using Python/Tkinter and USB CDC serial.
- `Linux/deepnova_stream.py`: Linux Mint desktop capture and USB frame-stream GUI.
- `Linux/dnfr_protocol.py`: host-side DNFR packet encoding and CRC implementation.
- `Linux/test_dnfr_protocol.py`: host protocol tests.

## Protocols are separate

- `NOVA_UI`: newline-delimited settings commands and response line for the Studio configurator.
- Legacy Serial Mirror: older display mirroring mechanism. Do not leave it enabled while using Studio or DNFR streaming.
- `DNFR v1`: binary RGB565 frame protocol used by the Linux streaming client. It is not the same protocol as `NOVA_UI` or Serial Mirror.

USB CDC is exclusive: only one host application/protocol should own the serial port at a time.
