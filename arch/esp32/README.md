# JNU na ESP32

Port przez ESP-IDF (v5.x). Działa na każdym ESP32: ESP32, S2, S3, C3, C6...

```bash
cd arch/esp32
idf.py set-target esp32      # albo esp32c3, esp32s3...
idf.py build flash monitor
```

Shell JNU pojawi się w `idf.py monitor`.
