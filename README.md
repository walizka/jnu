# JNU — Jadwiga is Not Unix

Następny macOS. Na razie: kernel (nie cwernel).

Mega lightweight: cały kernel x86 to **~8 KB kodu**, a ten sam rdzeń chodzi na **ESP32** (przetestowane na M5StickC Plus2).

```
     _ _   _ _   _    jadwiga@jnu
    | | \ | | | | |   OS:     JNU 0.1 (i686)
 _  | |  \| | | | |   CPU:    QEMU Virtual CPU version 2.5+
| |_| | |\  | |_| |   Pamiec: 130559 KB
 \___/|_| \_|\___/    Uptime: 0h 0m 2s
```

## Co ma

- przenośny rdzeń w czystym C — zero libc, zero malloca
- shell: `help`, `neofetch`, `ls`, `cat`, `write`, `rm`, `uptime`, `mem`, `echo`, `clear`, `reboot`, `halt`, `cwernel`
- ramfs — system plików w RAM
- kolory ANSI (na VGA też, przez mini-parser)
- x86: własny GDT/IDT, PIC, timer PIT 100 Hz, klawiatura na przerwaniach, `hlt` na idle (0% CPU), konsola VGA + COM1, kernel panic na wyjątkach

## Struktura

```
kernel/       rdzeń, wspólny dla wszystkich platform
  hal.h       11 funkcji — tyle trzeba napisać, żeby przenieść JNU
arch/x86/     PC / QEMU (Multiboot)
arch/esp32/   ESP32 przez ESP-IDF
```

## Odpalanie

x86 (potrzebne `gcc` z obsługą `-m32` i `qemu`):

```bash
make run          # okno VGA + konsola w terminalu
make run-serial   # tylko terminal
```

ESP32: patrz [arch/esp32/README.md](arch/esp32/README.md). Komendy z komputera wpisujesz przez:

```bash
tools/jnu-term
```

Czcionka ekranu ESP32 jest wygenerowana z Liberation Mono (SIL OFL 1.1) przez `tools/genfont.py`.

## Co dalej

- [ ] wielozadaniowość (scheduler)
- [ ] paging i alokator pamięci
- [ ] prawdziwy system plików
- [x] konsola na ekranie M5StickC Plus2
- [ ] grafika, okienka, dock i reszta „macOS”
