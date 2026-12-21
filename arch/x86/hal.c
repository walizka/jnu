/* JNU HAL for x86 (i686): VGA text or framebuffer + COM1, PS/2 keyboard on IRQ1, 100 Hz PIT on IRQ0. */
#include "../../kernel/jnu.h"

static inline void outb(uint16_t p, uint8_t v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline uint8_t inb(uint16_t p) { uint8_t v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }

/* ---------- screen: VGA text mode, or a pixel framebuffer (UEFI laptops) ----------
 * Both keep a grid of cells (character + color); only cells that change get redrawn. */
#include "font8x16.h"
#define MAXC 256
#define MAXR 128
static uint16_t cells[MAXR][MAXC];          /* attr << 8 | char, like VGA */
static int W = 80, H = 25, row, col, cursor_on = 1, cur_r = -1, cur_c = -1;
static uint8_t attr = 0x07;
static volatile uint16_t *const vga = (uint16_t *)0xB8000;

static uint8_t *fb;                         /* NULL = VGA text mode */
static uint32_t fb_pitch, fb_bpp, fb_w, fb_h, fb_scale = 1;
static const uint32_t pal[16] = {           /* VGA colors as RGB */
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF,
};

static void put_px(uint32_t x, uint32_t y, uint32_t rgb) {
    uint8_t *p = fb + y * fb_pitch + x * (fb_bpp / 8);
    if (fb_bpp == 32) *(volatile uint32_t *)p = rgb;
    else { p[0] = rgb; p[1] = rgb >> 8; p[2] = rgb >> 16; }
}
static void draw_cell(int r, int c, int with_cursor) {
    uint16_t v = cells[r][c];
    if (!fb) { vga[r * W + c] = v; return; }
    uint8_t ch = v & 0xFF, a = v >> 8;
    const uint8_t *g = (ch >= 32 && ch < 127) ? font8x16[ch - 32] : font8x16['?' - 32];
    uint32_t fg = pal[a & 15], bg = pal[a >> 4];
    uint32_t x0 = c * 8 * fb_scale, y0 = r * 16 * fb_scale;
    for (int y = 0; y < 16; y++) {
        uint8_t bits = g[y];
        if (with_cursor && y >= 14) bits = 0xFF;
        for (uint32_t sy = 0; sy < fb_scale; sy++)
            for (int x = 0; x < 8; x++)
                for (uint32_t sx = 0; sx < fb_scale; sx++)
                    put_px(x0 + x * fb_scale + sx, y0 + y * fb_scale + sy, bits & (0x80 >> x) ? fg : bg);
    }
}
static void set_cell(int r, int c, uint16_t v) {
    if (cells[r][c] == v) return;
    cells[r][c] = v;
    draw_cell(r, c, 0);
    if (r == cur_r && c == cur_c) cur_r = -1;   /* the cursor drawing was overwritten */
}
static void show_cursor(void) {
    if (!fb) {
        uint16_t pos = cursor_on ? row * W + col : 0xFFFF;
        outb(0x3D4, 14); outb(0x3D5, pos >> 8);
        outb(0x3D4, 15); outb(0x3D5, pos & 0xFF);
        return;
    }
    int r = cursor_on ? row : -1, c = col;
    if (r == cur_r && c == cur_c) return;
    if (cur_r >= 0) draw_cell(cur_r, cur_c, 0);
    if (r >= 0) draw_cell(r, c, 1);
    cur_r = r; cur_c = c;
}
static void scr_clear(void) {
    for (int r = 0; r < H; r++) for (int c = 0; c < W; c++) set_cell(r, c, (uint16_t)attr << 8 | ' ');
    row = col = 0;
}
static void scr_raw(char c) {
    if (c == '\n') { col = 0; row++; }
    else if (c == '\r') col = 0;
    else if (c == '\b') { if (col) col--; }
    else { set_cell(row, col, (uint16_t)attr << 8 | (uint8_t)c); if (++col == W) { col = 0; row++; } }
    if (row == H) {
        for (int r = 0; r < H - 1; r++) for (int x = 0; x < W; x++) set_cell(r, x, cells[r + 1][x]);
        for (int x = 0; x < W; x++) set_cell(H - 1, x, (uint16_t)attr << 8 | ' ');
        row = H - 1;
    }
}
static void scr_init(void) {
    if (fb) {
        for (uint32_t y = 0; y < fb_h; y++)
            for (uint32_t x = 0; x < fb_w; x++) put_px(x, y, 0);
    } else for (int r = 0; r < H; r++) for (int c = 0; c < W; c++) cells[r][c] = vga[r * W + c];
}

/* ANSI colors -> VGA (0=black,1=red,2=green,3=yellow,4=blue,5=magenta,6=cyan,7=white) */
static const uint8_t ansi2vga[8] = {0, 4, 2, 6, 1, 5, 3, 7};
/* ANSI escapes: ESC[...m colors, ESC[r;cH move, ESC[2J clear, ESC[K erase line, ESC[?25l/h cursor */
static int esc_state, esc_bold, esc_priv, np, par[4];
static void sgr(int v) {
    if (v == 0) { attr = 0x07; esc_bold = 0; }
    else if (v == 1) { esc_bold = 1; attr |= 8; }
    else if (v >= 30 && v <= 37) attr = (attr & 0xF0) | ansi2vga[v - 30] | (esc_bold ? 8 : 0);
}
static void scr_putc(char c) {
    if (esc_state == 0) { if (c == 033) esc_state = 1; else scr_raw(c); }
    else if (esc_state == 1) {
        esc_state = (c == '[') ? 2 : 0;
        np = 0; par[0] = 0; esc_priv = 0;
    } else {
        if (c == '?') { esc_priv = 1; return; }
        if (c >= '0' && c <= '9') { par[np] = par[np] * 10 + (c - '0'); return; }
        if (c == ';') { if (np < 3) par[++np] = 0; return; }
        np++;
        if (esc_priv) { if (par[0] == 25) cursor_on = (c == 'h'); }
        else if (c == 'm') for (int i = 0; i < np; i++) sgr(par[i]);
        else if (c == 'J') scr_clear();
        else if (c == 'H' || c == 'f') {
            int r = np > 0 && par[0] ? par[0] : 1, cc = np > 1 && par[1] ? par[1] : 1;
            row = (r > H ? H : r) - 1; col = (cc > W ? W : cc) - 1;
        }
        else if (c == 'K') for (int x = col; x < W; x++) set_cell(row, x, (uint16_t)attr << 8 | ' ');
        esc_state = 0;
    }
    show_cursor();
}

/* ---------- COM1 ---------- */
static int serial_ok;      /* most laptops have no COM1: then reads return 0xFF garbage */
static void serial_init(void) {
    outb(0x3FF, 0x5A);
    if (inb(0x3FF) != 0x5A) return;
    serial_ok = 1;
    outb(0x3F9, 0x00); outb(0x3FB, 0x80); outb(0x3F8, 0x01); outb(0x3F9, 0x00); /* 115200 */
    outb(0x3FB, 0x03); outb(0x3FA, 0xC7); outb(0x3FC, 0x0B);
}
static void serial_putc(char c) { if (!serial_ok) return; while (!(inb(0x3FD) & 0x20)) ; outb(0x3F8, (uint8_t)c); }

/* ---------- przerwania ---------- */
struct idt_entry { uint16_t lo, sel; uint8_t zero, flags; uint16_t hi; } __attribute__((packed));
static struct idt_entry idt[48];
extern uint32_t isr_table[48];

static volatile uint32_t ticks;              /* 100 Hz */
static volatile char kbuf[64];
static volatile uint8_t khead, ktail;
static int shift;

static const char keymap[58] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
    0, '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' ',
};
static const char keymap_shift[58] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~',
    0, '|','Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' ',
};

static void kpush(char c) {
    uint8_t next = (khead + 1) % sizeof kbuf;
    if (next != ktail) { kbuf[khead] = c; khead = next; }
}

static int ctrl, ext;
static void kbd_irq(void) {
    uint8_t sc = inb(0x60);
    if (sc == 0xE0) { ext = 1; return; }
    if (ext) {                                   /* extended keys: arrows */
        ext = 0;
        if (sc == 0x48) { kpush(033); kpush('['); kpush('A'); }
        else if (sc == 0x50) { kpush(033); kpush('['); kpush('B'); }
        else if (sc == 0x1D) ctrl = 1;          /* right Ctrl */
        else if (sc == 0x9D) ctrl = 0;
        return;
    }
    if (sc == 0x2A || sc == 0x36) { shift = 1; return; }
    if (sc == 0xAA || sc == 0xB6) { shift = 0; return; }
    if (sc == 0x1D) { ctrl = 1; return; }
    if (sc == 0x9D) { ctrl = 0; return; }
    if (sc & 0x80 || sc >= 58) return;
    char c = shift ? keymap_shift[sc] : keymap[sc];
    if (ctrl && c >= 'a' && c <= 'z') c &= 0x1f;  /* Ctrl+C, Ctrl+L... */
    if (c) kpush(c);
}

static const char *exc_names[] = {
    "divide by zero", "debug", "NMI", "breakpoint", "overflow", "bound",
    "invalid opcode", "no FPU", "double fault", "?", "invalid TSS", "segment not present",
    "stack fault", "general protection", "page fault",
};

void isr_dispatch(uint32_t vec, uint32_t err) {
    if (vec < 32) {
        kprintf("\n\033[1;31mKERNEL PANIC: exception %u (%s), err=%x\033[0m\n",
                vec, vec < 15 ? exc_names[vec] : "?", err);
        hal_halt();
    }
    if (vec == 32) ticks++;
    else if (vec == 33) kbd_irq();
    if (vec >= 40) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

static void idt_init(void) {
    for (int i = 0; i < 48; i++) {
        idt[i] = (struct idt_entry){ isr_table[i] & 0xFFFF, 0x08, 0, 0x8E, isr_table[i] >> 16 };
    }
    struct { uint16_t lim; uint32_t base; } __attribute__((packed)) p = { sizeof idt - 1, (uint32_t)idt };
    __asm__ volatile("lidt %0" :: "m"(p));

    /* PIC: remap IRQ0-15 to 32-47, unmask only IRQ0 and IRQ1 */
    outb(0x20, 0x11); outb(0xA0, 0x11);
    outb(0x21, 32);   outb(0xA1, 40);
    outb(0x21, 4);    outb(0xA1, 2);
    outb(0x21, 1);    outb(0xA1, 1);
    outb(0x21, 0xFC); outb(0xA1, 0xFF);

    /* PIT: 100 Hz */
    uint16_t div = 1193182 / 100;
    outb(0x43, 0x36); outb(0x40, div & 0xFF); outb(0x40, div >> 8);
    __asm__ volatile("sti");
}

/* ---------- HAL ---------- */
static uint32_t mem_kb;
static char cpu_name[49];

static void cpuid(uint32_t leaf, uint32_t r[4]) {
    __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf));
}
static void cpu_detect(void) {
    uint32_t r[4];
    cpuid(0x80000000, r);
    if (r[0] >= 0x80000004) {
        for (uint32_t i = 0; i < 3; i++) {
            cpuid(0x80000002 + i, r);
            for (int j = 0; j < 16; j++) cpu_name[i * 16 + j] = ((char *)r)[j];
        }
        cpu_name[48] = 0;
    } else {
        cpuid(0, r);
        ((uint32_t *)cpu_name)[0] = r[1]; ((uint32_t *)cpu_name)[1] = r[3]; ((uint32_t *)cpu_name)[2] = r[2];
        cpu_name[12] = 0;
    }
}

/* PS/2 controller: UEFI firmware may leave the keyboard interrupt or scancode translation off */
static void kbd_init(void) {
    for (int i = 0; i < 100000 && (inb(0x64) & 1); i++) inb(0x60);   /* drop stale bytes */
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ;
    outb(0x64, 0x20);                                             /* read config byte */
    for (int i = 0; i < 100000 && !(inb(0x64) & 1); i++) ;
    uint8_t cfg = inb(0x60);
    cfg |= 0x01 | 0x40;                                           /* IRQ1 on, translation on */
    cfg &= ~0x10;                                                 /* keyboard clock on */
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ;
    outb(0x64, 0x60);
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ;
    outb(0x60, cfg);
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ;
    outb(0x64, 0xAE);                                             /* enable the keyboard port */
}

void hal_start(void) { serial_init(); cpu_detect(); kbd_init(); idt_init(); }
void hal_putc(char c) { if (c == '\n') serial_putc('\r'); serial_putc(c); scr_putc(c); }
void hal_clear(void) { hal_putc(033); hal_putc('['); hal_putc('2'); hal_putc('J');
                       hal_putc(033); hal_putc('['); hal_putc('H'); }
uint32_t hal_millis(void) { return ticks * 10; }
const char *hal_arch(void) { return "i686"; }
const char *hal_cpu(void) { const char *p = cpu_name; while (*p == ' ') p++; return p; }
uint32_t hal_mem_kb(void) { return mem_kb; }
int hal_cols(void) { return W; }
int hal_rows(void) { return H; }

int hal_trygetc(void) {
    if (ktail != khead) { char c = kbuf[ktail]; ktail = (ktail + 1) % sizeof kbuf; return (uint8_t)c; }
    if (serial_ok && (inb(0x3FD) & 1)) return inb(0x3F8);
    return -1;
}

static const char *bundle;
static size_t bundle_len;
const char *hal_bundle(size_t *len) { *len = bundle_len; return bundle; }
void hal_link_puts(const char *s) { while (*s) serial_putc(*s++); }

/* no network card driver yet */
int hal_net_get(const char *url, char *buf, size_t max) { (void)url; (void)buf; (void)max; return -1; }
void hal_net_ping(const char *host, int count) { (void)host; (void)count; kputs("ping: no network driver in JNU on x86 yet\n"); }
int hal_system(const char *name, const char *line) { (void)name; (void)line; return -1; }
int hal_sys_pkg(const char *name) { (void)name; return -1; }
void hal_wifi_cmd(char *args) { (void)args; kputs("wifi: this computer has no Wi-Fi driver in JNU yet\n"); }

/* no disk driver yet: files live in RAM only */
int hal_store_save(const char *key, const void *data, size_t len) { (void)key; (void)data; (void)len; return -1; }
int hal_store_load(const char *key, void *buf, size_t max) { (void)key; (void)buf; (void)max; return -1; }

int hal_getc(void) {
    for (;;) {
        int c = hal_trygetc();
        if (c >= 0) return c;
        __asm__ volatile("hlt");   /* sleep until the next interrupt: 0% CPU when idle */
    }
}

void hal_reboot(void) {
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++) ;
    outb(0x64, 0xFE);                         /* keyboard controller reset */
    for (volatile int i = 0; i < 1000000; i++) ;
    outb(0xCF9, 0x02); outb(0xCF9, 0x06);     /* PCI reset (most UEFI laptops) */
    for (volatile int i = 0; i < 1000000; i++) ;
    struct { uint16_t lim; uint32_t base; } __attribute__((packed)) none = { 0, 0 };
    __asm__ volatile("lidt %0; int $3" :: "m"(none));   /* last resort: triple fault */
    hal_halt();
}
void hal_halt(void) { for (;;) __asm__ volatile("cli; hlt"); }

/* entry from boot.S */
struct mb_info {
    uint32_t flags, mem_lower, mem_upper, boot_device, cmdline, mods_count, mods_addr;
    uint32_t syms[4], mmap_length, mmap_addr, drives_length, drives_addr, config_table;
    uint32_t boot_loader_name, apm_table, vbe[4];
    uint64_t fb_addr;
    uint32_t fb_pitch, fb_width, fb_height;
    uint8_t fb_bpp, fb_type;
} __attribute__((packed));
void x86_entry(uint32_t magic, struct mb_info *mbi) {
    if (magic == 0x2BADB002) {
        if (mbi->flags & 1) mem_kb = mbi->mem_lower + mbi->mem_upper;
        if (mbi->flags & (1 << 6)) {              /* memory map: count all usable RAM below 4 GB */
            uint64_t total = 0;
            for (uint32_t p = mbi->mmap_addr; p < mbi->mmap_addr + mbi->mmap_length; ) {
                struct { uint32_t size; uint64_t base, len; uint32_t type; } __attribute__((packed)) *e = (void *)p;
                if (e->type == 1 && e->base < 0x100000000ull) total += e->len;
                p += e->size + 4;
            }
            if (total) mem_kb = (uint32_t)(total / 1024);
        }
        if ((mbi->flags & (1 << 3)) && mbi->mods_count) {  /* first module = app bundle */
            uint32_t *m = (uint32_t *)mbi->mods_addr;
            bundle = (const char *)m[0]; bundle_len = m[1] - m[0];
        }
        /* a pixel framebuffer (type 1) that 32-bit JNU can reach */
        if ((mbi->flags & (1 << 12)) && mbi->fb_type == 1 && mbi->fb_addr < 0xFFFFFFFFull &&
            (mbi->fb_bpp == 32 || mbi->fb_bpp == 24)) {
            fb = (uint8_t *)(uint32_t)mbi->fb_addr;
            fb_pitch = mbi->fb_pitch; fb_bpp = mbi->fb_bpp;
            fb_w = mbi->fb_width; fb_h = mbi->fb_height;
            fb_scale = mbi->fb_width >= 1600 ? 2 : 1;      /* readable text on big screens */
            W = mbi->fb_width / (8 * fb_scale); H = mbi->fb_height / (16 * fb_scale);
            if (W > MAXC) W = MAXC;
            if (H > MAXR) H = MAXR;
        }
    }
    scr_init();
    hal_start();
    jnu_main();
}
