#include <stdarg.h>
#include "jnu.h"

int kstreq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
size_t kstrlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
void kstrlcpy(char *d, const char *s, size_t n) {
    if (!n) return;
    while (--n && *s) *d++ = *s++;
    *d = 0;
}

void kputs(const char *s) { while (*s) hal_putc(*s++); }

static void kputu(uint32_t v, unsigned base, int width, char pad) {
    char buf[12]; int i = 0;
    do { buf[i++] = "0123456789abcdef"[v % base]; v /= base; } while (v);
    while (i < width) buf[i++] = pad;
    while (i) hal_putc(buf[--i]);
}

/* minimalny printf: %s %c %d %u %x %%, szerokość np. %3d / %08x */
void kprintf(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt != '%') { hal_putc(*fmt); continue; }
        fmt++;
        char pad = ' '; int width = 0;
        if (*fmt == '0') { pad = '0'; fmt++; }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        switch (*fmt) {
        case 's': { const char *s = va_arg(ap, const char *);
                    int l = (int)kstrlen(s); kputs(s);
                    while (l++ < width) hal_putc(' ');
                    break; }
        case 'c': hal_putc((char)va_arg(ap, int)); break;
        case 'd': { int v = va_arg(ap, int);
                    if (v < 0) { hal_putc('-'); v = -v; }
                    kputu((uint32_t)v, 10, width, pad); break; }
        case 'u': kputu(va_arg(ap, uint32_t), 10, width, pad); break;
        case 'x': kputu(va_arg(ap, uint32_t), 16, width, pad); break;
        case '%': hal_putc('%'); break;
        default:  hal_putc('?'); break;
        }
    }
    va_end(ap);
}

void kreadline(char *buf, size_t max) {
    size_t n = 0;
    for (;;) {
        int c = hal_getc();
        if (c == '\r' || c == '\n') { kputs("\n"); buf[n] = 0; return; }
        if (c == '\b' || c == 0x7f) {
            if (n) { n--; kputs("\b \b"); }
            continue;
        }
        if (n + 1 < max && c >= ' ' && c < 0x7f) { buf[n++] = (char)c; hal_putc((char)c); }
    }
}
