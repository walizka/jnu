# JNU na ESP32

Port przez ESP-IDF (v5.x). Działa na każdym ESP32: ESP32, S2, S3, C3, C6...

```bash
cd arch/esp32
idf.py set-target esp32      # albo esp32c3, esp32s3...
idf.py build flash monitor
```

Shell JNU pojawi się w `idf.py monitor` albo w `tools/jnu-term` (prostszy, bez ESP-IDF).

Na **M5StickC Plus2** JNU ma też konsolę na ekranie (40x12 znaków, kolory).
Przycisk **A** wpisuje `neofetch`, przycisk **B** wpisuje `clear`.

## Przetestowane

- **M5StickC Plus2** (ESP32-PICO-V3-02): `idf.py set-target esp32`, port `/dev/ttyACM0`

Na Linuksie port należy do grupy `uucp` (Arch) albo `dialout` (Debian/Ubuntu):

```bash
sudo usermod -aG uucp $USER   # potem wyloguj się i zaloguj
```

Albo od razu, bez przelogowania (reguła udev dla mostków USB CH34x/CH9102):

```bash
echo 'SUBSYSTEM=="tty", ATTRS{idVendor}=="1a86", MODE="0666"' | sudo tee /etc/udev/rules.d/99-jnu-esp32.rules
sudo udevadm control --reload && sudo udevadm trigger --subsystem-match=tty
```
