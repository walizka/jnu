# yadwOS, on the JNU kernel

**yadwOS** is a tiny operating system. **JNU** (Jadwiga is Not Unix) is its kernel.
They stack up the way Apple's do:

| Apple | here | what it is |
|---|---|---|
| macOS | *(one day: windows, a dock...)* | the full desktop system |
| Darwin | **yadwOS** | the OS: shell, package manager, script language, apps |
| XNU | **JNU** | the kernel: screen and keyboard, files, memory, hardware |

**On PCs**, yadwOS also comes as a full desktop system with X and dwm, on **JNU 1.0**, a kernel built from
the FreeBSD kernel the way XNU is built from BSD:

| repo | what |
|---|---|
| **jnu** (this) | the tiny JNU kernel + yadwOS, written from scratch: ESP32 boards, old PCs, live USB |
| [jnu-bsd](https://github.com/walizka/jnu-bsd) | JNU 1.0, the PC kernel (FreeBSD-based) |
| [yadwos-pc](https://github.com/walizka/yadwos-pc) | yadwOS PC: dwm desktop, image, QEMU launcher |
| [yadwsh](https://github.com/walizka/yadwsh) | the yadwOS shell as a normal program (FreeBSD, Linux, macOS) |
| [yadwos-packages](https://github.com/walizka/yadwos-packages) | apps for `pkg install` |

Mega lightweight: the x86 build of both is **~19 KB of code**, and the same code runs on an
**ESP32**, tested on an M5StickC Plus2 and a LilyGO T-Embed CC1101 (screen, buttons, knob, Wi-Fi).

```
 \\    //   jadwiga@yadwos
  \\  //    OS:     yadwOS 0.3
   \\//     Kernel: JNU 0.3 (esp32)
    ||      CPU:    esp32, 2 cores, rev301
    ||      Memory: 2099 KB, up 0h 0m 3s
```

## Features

**yadwOS**
- `pkg`: a package manager that installs apps from an online repository over Wi-Fi
- JNU Script: a tiny language for apps, with cursor control for games and animations
- Shell with command history (Up/Down), Ctrl+C and Ctrl+L
- Network tools: `ping`, `wget`, and `http` for apps (see the `weather` app)
- Commands: `help`, `neofetch`, `pkg`, `wifi`, `ping`, `wget`, `ls`, `cat`, `write`, `rm`, `run`, `wipe`, `echo`, `uptime`, `mem`, `uname`, `about`, `clear`, `reboot`, `halt`, `cwernel`

**JNU kernel**
- Portable core in plain C: no libc, no malloc
- A hardware layer of 18 functions (`kernel/hal.h`): all you write to port it
- Filesystem: saved to flash on ESP32 (RAM only on x86)
- Console with ANSI colors everywhere, including VGA and the M5Stick screen
- x86: own GDT/IDT, PIC, 100 Hz timer, interrupt-driven keyboard, `hlt` when idle (0% CPU), VGA + serial console, kernel panic on CPU exceptions
- ESP32: Wi-Fi + HTTPS, serial console, and a color screen console on supported boards:
  - M5StickC Plus2: 40x12, button A = `neofetch`, B = `clear`
  - LilyGO T-Embed CC1101: 53x15, knob turns = Up/Down (history), knob press = Enter, side button = `neofetch`

## Quick start

### On an ESP32 / M5StickC Plus2

Build and flash: see [arch/esp32/README.md](arch/esp32/README.md). Then, from your computer:

```bash
tools/jnu-term
```

and on the device, once:

```
wifi connect
```

It asks for the network name and password and remembers them. From then on `pkg` works with no computer at all.

### On a PC (QEMU)

You need `gcc` with `-m32` support and `qemu`.

```bash
make run          # QEMU window + jnu-term in your terminal
make run-serial   # terminal only
```

JNU has no network driver on x86 yet, so there `pkg` gets packages through `jnu-term` instead.

## Live USB (real PCs)

`make iso` builds `yadwos.iso`, a live USB image that boots on BIOS and UEFI PCs (via Limine) with
all the apps from yadwos-packages on board. Write it to a pendrive (this erases the stick):

```bash
sudo dd if=yadwos.iso of=/dev/sdX bs=4M conv=fsync
```

Boot the laptop from USB (turn Secure Boot off). Notes:
- the built-in keyboard works; on UEFI an external USB keyboard may not (no USB driver yet)
- no network or disk driver yet on PCs: files live in RAM until you reboot

## Packages

```
jadwiga@yadwos:~$ pkg list
  calc         calculator. type things like (2+3)*4
  cmatrix      the Matrix digital rain (a cmatrix port). any key quits
  countdown    countdown timer. try: countdown 10
  cowsay       a cow says what you type (a cowsay port). try: cowsay hello
  ...
  sl           a steam train drives across the screen (an sl port)
  snake        snake! arrows or wasd to steer, or buttons A/B to turn. q quits
  weather      the weather right now (needs Wi-Fi). try: weather Krakow
jadwiga@yadwos:~$ pkg install cmatrix
Downloading cmatrix...
Installed cmatrix (938 B). Type 'cmatrix' to run it.
```

| command | what it does |
|---|---|
| `pkg list` | packages you can install |
| `pkg install <name> [...]` | download and install |
| `pkg remove <name>` | uninstall |
| `pkg installed` | what is installed |
| `pkg repo [url]` | show or change the repository (`pkg repo default` resets it) |

Packages live in their own repository: **[walizka/yadwos-packages](https://github.com/walizka/yadwos-packages)**.
It's a folder of `<name>.jsh` files plus an `index.txt`, served over HTTPS, so anyone can add apps with a pull
request, or host another repository and point `pkg repo` at it.

Why not Debian or Homebrew packages? Their programs are built for Linux/macOS and need a full Unix
(libc, processes, an MMU). JNU is Not Unix, so classic tools are ported instead: `cmatrix`, `sl`, `cowsay`, `snake`...

Without Wi-Fi, `pkg` asks the computer on the USB cable instead, and `jnu-term` answers with the same packages.

Want to write your own app? The JNU Script reference is in the
[yadwos-packages README](https://github.com/walizka/yadwos-packages#readme).

## Wi-Fi (ESP32)

| command | what it does |
|---|---|
| `wifi` | status |
| `wifi scan` | list networks |
| `wifi connect` | join a network: asks for the name and password (hidden as `*`) |
| `wifi connect <name> <password>` | the same in one line |
| `wifi forget` | disconnect and forget the network |
| `ping <host> [count]` | ping a computer, e.g. `ping google.com` |
| `wget <url> [file]` | download a file (up to 8 KB) into the filesystem |

The network is remembered and joined again at every boot.

## Layout

```
kernel/       JNU, the kernel
  hal.h       18 functions: all you write to port JNU to new hardware
yadwos/       yadwOS, the OS: init, shell, pkg, JNU Script
arch/x86/     PC / QEMU (Multiboot)
arch/esp32/   ESP32 via ESP-IDF (+ board support in main/board.h)
tools/        jnu-term (terminal + offline package server), genfont.py (screen font)

yadwos-packages (separate repo)   the apps pkg installs
```

## Porting

Implement the functions in `kernel/hal.h` (print a character, read a character, a millisecond clock,
storage, network...). Any of storage or network may just return -1. Call `hal_start()` and then `jnu_main()`.

## Roadmap

- [x] on-screen console for the M5StickC Plus2
- [x] package manager and a script language for apps
- [x] files and apps survive reboots (ESP32)
- [x] Wi-Fi: install packages without a computer
- [ ] multitasking (scheduler)
- [ ] paging and a memory allocator
- [x] ping, wget, internet access for apps
- [ ] disk and network drivers for x86
- [ ] graphics, windows, a dock and the rest of "macOS"

## Credits

The ESP32 screen font is generated from Liberation Mono (SIL Open Font License 1.1) by `tools/genfont.py`.
