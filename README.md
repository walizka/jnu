# JNU: Jadwiga is Not Unix

The next macOS. For now: the kernel (not a cwernel).

Mega lightweight: the whole x86 kernel is **~9 KB of code**, and the same core runs on an **ESP32** (tested on an M5StickC Plus2, with its own on-screen console).

```
     _ _   _ _   _    jadwiga@jnu
    | | \ | | | | |   OS:     JNU 0.1 (i686)
 _  | |  \| | | | |   CPU:    QEMU Virtual CPU version 2.5+
| |_| | |\  | |_| |   Memory: 130559 KB
 \___/|_| \_|\___/    Uptime: 0h 0m 2s
```

## Features

- Portable core in plain C: no libc, no malloc
- Shell with command history (Up/Down), Ctrl+C and Ctrl+L
- Commands: `help`, `neofetch`, `ls`, `cat`, `write`, `rm`, `echo`, `uptime`, `mem`, `uname`, `about`, `clear`, `reboot`, `halt`, `cwernel`
- ramfs: a small filesystem in RAM (contents are lost on reboot)
- ANSI colors everywhere, including VGA and the M5Stick screen
- x86: own GDT/IDT, PIC, 100 Hz PIT timer, interrupt-driven keyboard, `hlt` when idle (0% CPU), VGA + COM1 console, kernel panic on CPU exceptions
- ESP32: serial console, plus on the M5StickC Plus2 a 40x12 color console on the screen and two buttons (A = `neofetch`, B = `clear`)

## Quick start

### On a PC (QEMU)

You need `gcc` with `-m32` support and `qemu`.

```bash
make run          # VGA window + serial console in your terminal
make run-serial   # terminal only
```

### On an ESP32 / M5StickC Plus2

See [arch/esp32/README.md](arch/esp32/README.md) to build and flash. Then type commands from your computer:

```bash
tools/jnu-term
```

`jnu-term` finds the board by itself. Quit with `Ctrl+]`.

## Layout

```
kernel/       the core, shared by every platform
  hal.h       11 functions: all you need to write to port JNU
arch/x86/     PC / QEMU (Multiboot)
arch/esp32/   ESP32 via ESP-IDF
tools/        jnu-term (serial terminal), genfont.py (screen font generator)
```

## Porting

Implement the 11 functions in `kernel/hal.h` (print a character, read a character, clear the screen, a millisecond clock, and so on), call `hal_init()` and then `jnu_main()`.

## Roadmap

- [x] on-screen console for the M5StickC Plus2
- [ ] multitasking (scheduler)
- [ ] paging and a memory allocator
- [ ] a real, persistent filesystem
- [ ] graphics, windows, a dock and the rest of "macOS"

## Credits

The ESP32 screen font is generated from Liberation Mono (SIL Open Font License 1.1) by `tools/genfont.py`.
