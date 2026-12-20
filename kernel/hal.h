/* JNU HAL — jedyne, co trzeba napisać, żeby przenieść JNU na nowy sprzęt. */
#pragma once
#include <stdint.h>
#include <stddef.h>

void        hal_init(void);
void        hal_putc(char c);        /* wypisz znak */
int         hal_getc(void);          /* czekaj na znak (oszczędnie: hlt / sleep) */
void        hal_clear(void);         /* wyczyść ekran */
uint32_t    hal_millis(void);        /* ms od startu */
void        hal_reboot(void);
void        hal_halt(void);
const char *hal_arch(void);          /* np. "i686", "esp32" */
const char *hal_cpu(void);
uint32_t    hal_mem_kb(void);        /* dostępna pamięć w KB */
int         hal_cols(void);          /* szerokość ekranu w znakach */
