# DeepNova Studio 1.6

Windows desktop utility for tuning the DeepNovaOS display and home UI over USB CDC serial.
This is a user-space configurator, not a kernel-level USB driver.

## Start

```powershell
cd Studio
py -m pip install -r requirements.txt
py DeepNovaStudio.py
```

1. Turn off **Mirror to PC** on the ESP32 (mirror changes serial speed and uses a binary stream).
2. Connect the ESP32-S3 by USB and select its COM port.
3. Click **Connect**. Studio queries the current settings.
4. Change brightness, panel offsets, theme, accent, inversion, RGB order, portrait home layout, tile scale, spacing, menu row height, home style, wallpaper, columns, corner radius, status indicators and selection pulse. Changes are sent live.
5. Click **Save to device** to persist settings in NVS.

Firmware serial protocol (115200 baud, newline terminated):

- `NOVA_UI?` — read settings
- `NOVA_UI bright 180`
- `NOVA_UI theme 2`
- `NOVA_UI accent 1`
- `NOVA_UI offx -2`
- `NOVA_UI offy 3`
- `NOVA_UI portrait 1`
- `NOVA_UI home 92`
- `NOVA_UI gap 5`
- `NOVA_UI row 13`
- `NOVA_UI save`

The device responds with one `NOVA_UI;key=value;...` line. Portrait mode applies to the home screen; existing legacy apps continue to use their original 160x128 landscape layout and return to the selected home orientation afterward.

Additional appearance commands: `NOVA_UI style 0..2`, `wall 0..3`, `cols 2|3`, `radius 2..8`, `clock 0|1`, `battery 0|1`, `anim 0|1`.
