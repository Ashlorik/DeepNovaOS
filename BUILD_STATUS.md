# DeepNovaOS 1.5 — validation status

## Passed in this workspace
- Python syntax compilation: `Linux/*.py` and `Studio/DeepNovaStudio.py`.
- DNFR protocol unit tests: 3 tests covering all 128 row packets, CRC validation, frame commit, stop packet, and invalid row-size rejection.
- C++17 syntax check of the firmware DNFR receiver with hardware/API stubs (`-Wall -Wextra -Werror`).
- C++ runtime simulation of the firmware receiver using a complete generated frame: one frame committed, zero CRC/protocol errors, and all 20,480 RGB565 pixels matched the source frame.
- ZIP integrity checked after packaging.

## Not yet verified
- Full Arduino-ESP32/LovyanGFX firmware build: Arduino CLI and PlatformIO are not installed in this workspace.
- Physical ESP32-S3 + ST7735 test, actual USB CDC throughput, long-duration stability, and visual color/orientation check.
- Linux GUI runtime on a real Mint desktop session.

## Important constraints
- The Linux program is a user-space screen-capture and USB streaming application, not a Linux kernel driver.
- The stream receiver currently targets the primary ST7735 at 160x128 in landscape panel coordinates. Host-side rotation lets the captured desktop be rotated before conversion.
- OLED status display is not used as a video target.
- Start conservatively at 5–10 FPS. The actual stable rate depends on USB CDC implementation, board configuration, and panel SPI speed.
- DeepNova Studio and legacy Serial Mirror must be disconnected/off while streaming because USB CDC is exclusively owned by one protocol at a time.


## 1.6 additions in this workspace
- `Studio/DeepNovaStudio.py` passes `python -m py_compile`.
- DNFR host protocol tests retained and rerun.
- UI customization changes are source-reviewed; full Arduino firmware build and physical panel validation remain unverified because Arduino CLI/PlatformIO and the user's hardware are not available here.
