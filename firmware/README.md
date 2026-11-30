# Firmware

Two Arduino sketches for the LILYGO T-Display-S3. Each one lives in a folder with the same name, because Arduino IDE needs it that way.

| Sketch | What it does | Status (30 Nov 2026) |
| --- | --- | --- |
| [`PixelCatClip`](PixelCatClip/PixelCatClip.ino) | Three cat moods, KEY = next, BOOT = previous, hold KEY 2 s = sleep, auto sleep after 3 hours | Runs on my clip |
| [`PixelCatClip_WeSurvived`](PixelCatClip_WeSurvived/PixelCatClip_WeSurvived.ino) | The same, plus a fourth screen "WE SURVIVED ANOTHER APOCALYPSE", and hold BOOT 2 s to turn the picture upside down | Drawing checked on my computer, not run on the board yet |

## Settings in Arduino IDE

- Board package: **esp32 by Espressif Systems** (I use 3.3.12)
- Library: **GFX Library for Arduino** by Moon On Our Nation (I use 1.6.9)
- Tools → Board: **esp32 → LilyGo T-Display-S3**
- Tools → Pin Numbering: **By GPIO number (legacy)**

There are no passwords or keys in these sketches: the clip doesn't use Wi-Fi.

## Pins

| What | GPIO |
| --- | --- |
| Screen data D0–D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| Screen WR, RD, DC, CS, RST | 8, 9, 7, 6, 5 |
| Backlight | 38 |
| Screen power, must be HIGH on battery | 15 |
| BOOT button | 0 |
| KEY button, wakes it from deep sleep | 14 |
