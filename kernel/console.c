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

void kmemmove(void *d, const void *s, size_t n) {
    char *dp = d; const char *sp = s;
    if (dp < sp) while (n--) *dp++ = *sp++;
    else { dp += n; sp += n; while (n--) *--dp = *--sp; }
}

int katoi(const char *s, int *ok) {
    int neg = 0, v = 0, any = 0;
    while (*s == ' ') s++;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s++ - '0'); any = 1; }
    while (*s == ' ') s++;
    if (ok) *ok = any && !*s;
    return neg ? -v : v;
}

void kputs(const char *s) { while (*s) hal_putc(*s++); }

/* one key of push-back, so polling for Ctrl+C does not eat typed keys */
static int pending = -1;
int kgetc(void) {
    if (pending >= 0) { int c = pending; pending = -1; return c; }
    return hal_getc();
}
int kpoll(void) {
    if (pending >= 0) { int c = pending; pending = -1; return c; }
    return hal_trygetc();
}

int kbreak(void) {
    if (pending >= 0) return 0;
    int c = hal_trygetc();
    if (c == 3) return 1;
    if (c >= 0) pending = c;
    return 0;
}

static void kputu(uint32_t v, unsigned base, int width, char pad) {
    char buf[12]; int i = 0;
    do { buf[i++] = "0123456789abcdef"[v % base]; v /= base; } while (v);
    while (i < width) buf[i++] = pad;
    while (i) hal_putc(buf[--i]);
}

/* tiny printf: %s %c %d %u %x %%, with width, e.g. %3d / %08x / %-10s style via %10s */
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
                    if (v >= 0) { kputu((uint32_t)v, 10, width, pad); break; }
                    uint32_t u = -(uint32_t)v; int digits = 1;
                    for (uint32_t t = u; t >= 10; t /= 10) digits++;
                    for (int i = digits + 1; i < width; i++) hal_putc(' ');
                    hal_putc('-');
                    kputu(u, 10, 0, ' '); break; }
        case 'u': kputu(va_arg(ap, uint32_t), 10, width, pad); break;
        case 'x': kputu(va_arg(ap, uint32_t), 16, width, pad); break;
        case '%': hal_putc('%'); break;
        default:  hal_putc('?'); break;
        }
    }
    va_end(ap);
}

/* ---------- line editor with history (Up/Down arrows) ---------- */
#define HIST 8
#define LINE 128
static char history[HIST][LINE];
static int hist_count;

static void replace_line(char *buf, size_t *n, const char *with, size_t max) {
    while (*n) { kputs("\b \b"); (*n)--; }
    kstrlcpy(buf, with, max);
    *n = kstrlen(buf);
    kputs(buf);
}

static int secret_mode;

void kreadline_secret(char *buf, size_t max) {
    secret_mode = 1;
    kreadline(buf, max);
    secret_mode = 0;
}

void kreadline(char *buf, size_t max) {
    size_t n = 0;
    int hpos = hist_count;          /* hist_count = "the new line being typed" */
    int esc = 0;
    buf[0] = 0;
    for (;;) {
        int c = kgetc();
        if (esc == 1) { esc = (c == '[') ? 2 : 0; continue; }
        if (esc == 2) {
            esc = 0;
            int oldest = hist_count > HIST ? hist_count - HIST : 0;
            if (c == 'A' && hpos > oldest) {
                hpos--; replace_line(buf, &n, history[hpos % HIST], max);
            } else if (c == 'B' && hpos < hist_count) {
                hpos++; replace_line(buf, &n, hpos == hist_count ? "" : history[hpos % HIST], max);
            }
            continue;
        }
        if (c == 033) { esc = 1; continue; }
        if (c == '\r' || c == '\n') {
            kputs("\n"); buf[n] = 0;
            if (n && !secret_mode && (hist_count == 0 || !kstreq(history[(hist_count - 1) % HIST], buf)))
                kstrlcpy(history[hist_count++ % HIST], buf, LINE);
            return;
        }
        if (c == 3) { kputs("^C\n"); n = 0; buf[0] = 0; return; }   /* Ctrl+C */
        if ((c == KEY_BTN_A || c == KEY_BTN_B) && n == 0) {       /* hardware buttons */
            kstrlcpy(buf, c == KEY_BTN_A ? "neofetch" : "clear", max);
            kputs(buf); kputs("\n");
            return;
        }
        if (c == 0x0c) { hal_clear(); return; }                     /* Ctrl+L */
        if (c == '\b' || c == 0x7f) {
            if (n) { n--; buf[n] = 0; kputs("\b \b"); }
            continue;
        }
        if (n + 1 < max && c >= ' ' && c < 0x7f) { buf[n++] = (char)c; buf[n] = 0; hal_putc(secret_mode ? '*' : (char)c); }
    }
}
