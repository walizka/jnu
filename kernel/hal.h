/* JNU HAL: the only thing you need to write to port JNU to new hardware. */
#pragma once
#include <stdint.h>
#include <stddef.h>

void        hal_start(void);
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
int         hal_rows(void);          /* screen height in characters */
#define KEY_BTN_A 0x0E               /* hardware buttons arrive as these key codes */
#define KEY_BTN_B 0x0F
int         hal_trygetc(void);       /* a character if one is waiting, else -1 */
const char *hal_bundle(size_t *len);      /* apps shipped with the boot image (live USB), or NULL */
void        hal_link_puts(const char *s); /* write to the host link only (serial), not the screen */
/* persistent storage (key -> blob). Return -1 if the board has none. */
int         hal_store_save(const char *key, const void *data, size_t len);
int         hal_store_load(const char *key, void *buf, size_t max);  /* bytes read, -2 if missing, -1 if no storage */
/* network. hal_net_get returns bytes read, or: -1 no network, -404 not found, -2 other error */
int         hal_net_get(const char *url, char *buf, size_t max);
void        hal_wifi_cmd(char *args);
/* hosted systems (yadwOS PC): run the system's own programs and packages. -1 = not available here */
int         hal_system(const char *name, const char *line);   /* run 'line' if program 'name' exists */
int         hal_sys_pkg(const char *name);                    /* install a system package */    /* the 'wifi' shell command (board specific) */
void        hal_net_ping(const char *host, int count);   /* prints results; Ctrl+C stops */
