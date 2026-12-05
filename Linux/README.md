# DeepNova Stream for Linux Mint

Streams the selected Linux desktop monitor to the ESP32-S3 + ST7735 (160x128) over USB CDC.
This is a user-space capture/transport client, not a Linux kernel graphics driver.

## Install

```bash
cd Linux
./install_mint.sh
```

If the serial port is not accessible:

```bash
sudo usermod -aG dialout "$USER"
```

Log out and back in. Close DeepNova Studio and turn off the legacy Serial Mirror before using the stream client.

## Run

```bash
cd Linux
source .venv/bin/activate
python deepnova_stream.py
```

Select `/dev/ttyACM0` or `/dev/ttyUSB0`, connect, then Start streaming. The app captures the chosen monitor with `mss`, scales/rotates to 160x128, converts to RGB565, and sends rows with CRC-16/CCITT-FALSE. The ESP32 assembles a complete frame before pushing it to the TFT.

## Protocol DNFR v1

Each packet is `D3 4E | seq:u16le | row:u8 | len:u16le | payload | crc16:u16le`. CRC covers `seq..payload` (CCITT-FALSE, init `FFFF`, poly `1021`). Rows 0..127 contain 320 bytes of RGB565 little-endian. `row=FE,len=0` commits the frame; `row=FF,len=0` exits stream mode. A frame is committed only after all 128 rows pass CRC.

The host uses USB CDC at a nominal 2,000,000 baud setting. On native USB CDC hardware the baud value may be advisory; actual throughput depends on the ESP32 USB implementation and host driver. Start at 5–10 FPS and increase gradually.

The client waits for the firmware's `DN_STREAM;READY;160;128;RGB565;1` acknowledgement before it starts capturing. If the device does not acknowledge, check that the updated 1.5 firmware is flashed and the legacy mirror is off.
