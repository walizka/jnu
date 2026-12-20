# yadwOS, on the JNU kernel

**yadwOS** is a tiny operating system. **JNU** (Jadwiga is Not Unix) is its kernel.
They stack up the way Apple's do:

| Apple | here | what it is |
|---|---|---|
| macOS | *(one day: windows, a dock...)* | the full desktop system |
| Darwin | **yadwOS** | the OS: shell, package manager, script language, apps |
| XNU | **JNU** | the kernel: screen and keyboard, files, memory, hardware |

Mega lightweight: the x86 build of both is **~19 KB of code**, and the same code runs on an
**ESP32** (tested on an M5StickC Plus2, with its own screen, buttons and Wi-Fi).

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
- JNU Script: a tiny language for apps (see [packages/README.md](packages/README.md))
- Shell with command history (Up/Down), Ctrl+C and Ctrl+L
- Network tools: `ping`, `wget`, and `http` for apps (see the `weather` app)
- Commands: `help`, `neofetch`, `pkg`, `wifi`, `ping`, `wget`, `ls`, `cat`, `write`, `rm`, `run`, `wipe`, `echo`, `uptime`, `mem`, `uname`, `about`, `clear`, `reboot`, `halt`, `cwernel`

**JNU kernel**
- Portable core in plain C: no libc, no malloc
- A hardware layer of 18 functions (`kernel/hal.h`): all you write to port it
- Filesystem: saved to flash on ESP32 (RAM only on x86)
- Console with ANSI colors everywhere, including VGA and the M5Stick screen
- x86: own GDT/IDT, PIC, 100 Hz timer, interrupt-driven keyboard, `hlt` when idle (0% CPU), VGA + serial console, kernel panic on CPU exceptions
- ESP32: Wi-Fi + HTTPS, serial console; on the M5StickC Plus2 a 40x12 color screen console and two buttons (A = `neofetch`, B = `clear`)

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

## Packages

```
jadwiga@yadwos:~$ pkg list
  calc         calculator. type things like (2+3)*4
  countdown    countdown timer. try: countdown 10
  fortune      prints a random fortune
  guess        guess the number from 1 to 100
  hello        says hello. try: hello Jadwiga
  ip           shows your public IP address (needs Wi-Fi)
  moo          a cow says something. try: moo hello
  rps          rock, paper, scissors against JNU
  weather      the weather right now (needs Wi-Fi). try: weather Krakow
jadwiga@yadwos:~$ pkg install moo
Downloading moo...
Installed moo (390 B). Type 'moo' to run it.
```

| command | what it does |
|---|---|
| `pkg list` | packages you can install |
| `pkg install <name> [...]` | download and install |
| `pkg remove <name>` | uninstall |
| `pkg installed` | what is installed |
| `pkg repo [url]` | show or change the repository (`pkg repo default` resets it) |

The repository is a folder of `<name>.jsh` files plus an `index.txt`, served over HTTPS. The default one is
[packages/](packages/) in this repo, read from GitHub. Anyone can host another one and point `pkg repo` at it.

Without Wi-Fi, `pkg` asks the computer on the USB cable instead, and `jnu-term` answers with the same packages.

Want to write your own app? See [packages/README.md](packages/README.md).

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
arch/esp32/   ESP32 via ESP-IDF (+ M5StickC Plus2 screen, buttons, Wi-Fi)
packages/     the app repository pkg installs from
tools/        jnu-term (terminal + offline package server), genfont.py (screen font)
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
