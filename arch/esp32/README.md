# yadwOS + JNU on ESP32

Built with ESP-IDF v5.x. Runs on any ESP32 (ESP32, S2, S3, C3, C6...).
On the **M5StickC Plus2** it also drives the screen and buttons. Wi-Fi works on every ESP32.

## Build and flash

```bash
. ~/esp/esp-idf/export.sh        # wherever you installed ESP-IDF
cd arch/esp32
idf.py set-target esp32          # or esp32c3, esp32s3...
idf.py build flash
```

## Use it

From the repo root:

```bash
tools/jnu-term
```

Type commands, press Enter. Output shows up in your terminal and on the M5Stick screen.
Quit with `Ctrl+]`. (`idf.py monitor` works too.)

On the M5StickC Plus2:

- button **A** (big, front) runs `neofetch`
- button **B** (side) runs `clear`
- the screen is a 40x12 color console

Wi-Fi: run `wifi connect` once. The network is remembered, and `pkg` then installs apps straight
from the internet. Boards with PSRAM (like the M5StickC Plus2) use it automatically.

Files and installed apps are saved in their own 256 KB flash partition (`jnufs`, see
`partitions.csv`), so they survive reboots and power-offs. Flashing a new JNU keeps them.

## Tested on

- **M5StickC Plus2** (ESP32-PICO-V3-02)

## Linux: serial port permissions

The port belongs to the `uucp` group (Arch) or `dialout` (Debian/Ubuntu):

```bash
sudo usermod -aG uucp $USER   # then log out and back in
```

Or right away, without logging out (udev rule for CH34x/CH9102 USB bridges):

```bash
echo 'SUBSYSTEM=="tty", ATTRS{idVendor}=="1a86", MODE="0666"' | sudo tee /etc/udev/rules.d/99-jnu-esp32.rules
sudo udevadm control --reload && sudo udevadm trigger --subsystem-match=tty
```
