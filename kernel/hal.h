/* JNU HAL: the only thing you need to write to port JNU to new hardware. */
#pragma once
#include <stdint.h>
#include <stddef.h>

void        hal_init(void);
void        hal_putc(char c);        /* print one character */
int         hal_getc(void);          /* wait for a character (cheaply: hlt / sleep) */
void        hal_clear(void);         /* clear the screen */
uint32_t    hal_millis(void);        /* milliseconds since boot */
void        hal_reboot(void);
void        hal_halt(void);
const char *hal_arch(void);          /* e.g. "i686", "esp32" */
const char *hal_cpu(void);
uint32_t    hal_mem_kb(void);        /* available memory in KB */
int         hal_cols(void);          /* screen width in characters */
int         hal_trygetc(void);       /* a character if one is waiting, else -1 */
void        hal_link_puts(const char *s); /* write to the host link only (serial), not the screen */
