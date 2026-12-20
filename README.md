# JNU: Jadwiga is Not Unix

The next macOS. For now: the kernel (not a cwernel).

Mega lightweight: the whole x86 kernel, with a script language and a package manager, is **~17 KB of code**, and the same core runs on an **ESP32** (tested on an M5StickC Plus2, with its own on-screen console).

```
     _ _   _ _   _    jadwiga@jnu
    | | \ | | | | |   OS:     JNU 0.1 (i686)
 _  | |  \| | | | |   CPU:    QEMU Virtual CPU version 2.5+
| |_| | |\  | |_| |   Memory: 130559 KB
 \___/|_| \_|\___/    Uptime: 0h 0m 2s
```

## Features

- Portable core in plain C: no libc, no malloc
- **Package manager** (`pkg`): install apps over the USB/serial link, from this repo or straight from GitHub
- **JNU Script**: a tiny language for apps (see [packages/README.md](packages/README.md))
- Shell with command history (Up/Down), Ctrl+C and Ctrl+L
- Commands: `help`, `neofetch`, `pkg`, `ls`, `cat`, `write`, `rm`, `run`, `wipe`, `echo`, `uptime`, `mem`, `uname`, `about`, `clear`, `reboot`, `halt`, `cwernel`
- Filesystem: files and apps saved to flash on ESP32 (RAM only on x86)
- ANSI colors everywhere, including VGA and the M5Stick screen
- x86: own GDT/IDT, PIC, 100 Hz PIT timer, interrupt-driven keyboard, `hlt` when idle (0% CPU), VGA + COM1 console, kernel panic on CPU exceptions
- ESP32: serial console, plus on the M5StickC Plus2 a 40x12 color console on the screen and two buttons (A = `neofetch`, B = `clear`)

## Quick start

### On a PC (QEMU)

You need `gcc` with `-m32` support and `qemu`.

```bash
make run          # QEMU window + jnu-term in your terminal (packages work)
make run-serial   # terminal only, no package server
```

### On an ESP32 / M5StickC Plus2

See [arch/esp32/README.md](arch/esp32/README.md) to build and flash. Then type commands from your computer:

```bash
tools/jnu-term
```

`jnu-term` finds the board by itself. Quit with `Ctrl+]`.

## Packages

```
jadwiga@jnu:~$ pkg list
  calc         calculator. type things like (2+3)*4
  countdown    countdown timer. try: countdown 10
  fortune      prints a random fortune
  guess        guess the number from 1 to 100
  hello        says hello. try: hello Jadwiga
  moo          a cow says something. try: moo hello
  rps          rock, paper, scissors against JNU
jadwiga@jnu:~$ pkg install moo
Downloading moo...
Installed moo (390 B). Type 'moo' to run it.
jadwiga@jnu:~$ moo hello
```

| command | what it does |
|---|---|
| `pkg list` | packages you can install |
| `pkg install <name> [...]` | download and install |
| `pkg remove <name>` | uninstall |
| `pkg installed` | what is installed |

Packages come through `jnu-term`: it serves them from `packages/` in this repo, and downloads any it doesn't have from GitHub.

On ESP32, installed apps and your files are saved to flash and survive reboots and power-offs. On x86 they live in RAM only (no disk driver yet). `wipe` deletes everything.

Want to write your own? See [packages/README.md](packages/README.md).

## Layout

```
kernel/       the core, shared by every platform
  hal.h       15 functions: all you need to write to port JNU
arch/x86/     PC / QEMU (Multiboot)
arch/esp32/   ESP32 via ESP-IDF
packages/     apps you can install with pkg
tools/        jnu-term (terminal + package server), genfont.py (screen font generator)
```

## Porting

Implement the 15 functions in `kernel/hal.h` (print a character, read a character, clear the screen, a millisecond clock, and so on), call `hal_init()` and then `jnu_main()`.

## Roadmap

- [x] on-screen console for the M5StickC Plus2
- [ ] multitasking (scheduler)
- [ ] paging and a memory allocator
- [x] package manager and a script language for apps
- [x] files and apps survive reboots (ESP32)
- [ ] a disk driver for x86
- [ ] Wi-Fi on ESP32: install packages without a computer
- [ ] graphics, windows, a dock and the rest of "macOS"

## Credits

The ESP32 screen font is generated from Liberation Mono (SIL Open Font License 1.1) by `tools/genfont.py`.
