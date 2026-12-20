# JNU na ESP32

Port przez ESP-IDF (v5.x). Działa na każdym ESP32: ESP32, S2, S3, C3, C6...

```bash
cd arch/esp32
idf.py set-target esp32      # albo esp32c3, esp32s3...
idf.py build flash monitor
```

Shell JNU pojawi się w `idf.py monitor`.

## Przetestowane

- **M5StickC Plus2** (ESP32-PICO-V3-02): `idf.py set-target esp32`, port `/dev/ttyACM0`

Na Linuksie port należy do grupy `uucp` (Arch) albo `dialout` (Debian/Ubuntu):

```bash
sudo usermod -aG uucp $USER   # potem wyloguj się i zaloguj
```
