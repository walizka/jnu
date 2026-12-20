/* Konsola tekstowa JNU na ekranie ST7789 (M5StickC Plus2: 240x135, poziomo).
 * 40x12 znaków, czcionka 6x11, kolory ANSI, kursor. Ramka w RAM, wysyłane są
 * tylko zmienione wiersze, i to dopiero gdy system czeka na klawisz. */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "lcd_console.h"
#include "font6x11.h"

/* piny M5StickC Plus2 */
#define PIN_MOSI 15
#define PIN_SCLK 13
#define PIN_CS    5
#define PIN_DC   14
#define PIN_RST  12
#define PIN_BL   27

#define LCD_W 240
#define LCD_H 135
#define GAP_X  40
#define GAP_Y  53
#define COLS (LCD_W / FONT_W)   /* 40 */
#define ROWS (LCD_H / FONT_H)   /* 12 */

/* RGB565 z zamienionymi bajtami (ST7789 chce big-endian) */
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define SWAP(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))
static const uint16_t palette[16] = {
    RGB(0,0,0),       RGB(205,49,49),  RGB(13,188,121), RGB(229,229,16),
    RGB(36,114,200),  RGB(188,63,188), RGB(17,168,205), RGB(200,200,200),
    RGB(102,102,102), RGB(241,76,76),  RGB(35,209,139), RGB(245,245,67),
    RGB(59,142,234),  RGB(214,112,214),RGB(41,184,219), RGB(255,255,255),
};
#define BG_COLOR RGB(16,16,24)

static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t done;
static uint16_t *fb;
static struct { char ch; uint8_t fg; } cells[ROWS][COLS];
static int cx, cy, cursor_drawn;
static uint8_t fg = 7, bold;
static int dirty_y0 = LCD_H, dirty_y1 = 0;

static bool on_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *e, void *ctx) {
    BaseType_t w = pdFALSE;
    xSemaphoreGiveFromISR(done, &w);
    return w == pdTRUE;
}

static void mark(int y0, int y1) {
    if (y0 < dirty_y0) dirty_y0 = y0;
    if (y1 > dirty_y1) dirty_y1 = y1;
}

static void draw_cell(int col, int row) {
    char ch = cells[row][col].ch;
    const uint8_t *g = (ch >= 32 && ch < 127) ? font6x11[ch - 32] : font6x11[0];
    uint16_t on = SWAP(palette[cells[row][col].fg]), off = SWAP(BG_COLOR);
    for (int y = 0; y < FONT_H; y++) {
        uint16_t *p = fb + (row * FONT_H + y) * LCD_W + col * FONT_W;
        for (int x = 0; x < FONT_W; x++) p[x] = (g[y] & (0x80 >> x)) ? on : off;
    }
    mark(row * FONT_H, row * FONT_H + FONT_H);
}

static void cursor_hide(void) {
    if (cursor_drawn) { draw_cell(cx, cy); cursor_drawn = 0; }
}

static void scroll(void) {
    memmove(cells[0], cells[1], sizeof cells[0] * (ROWS - 1));
    for (int x = 0; x < COLS; x++) cells[ROWS - 1][x].ch = ' ';
    memmove(fb, fb + FONT_H * LCD_W, (ROWS - 1) * FONT_H * LCD_W * 2);
    uint16_t bg = SWAP(BG_COLOR);
    for (int i = (ROWS - 1) * FONT_H * LCD_W; i < ROWS * FONT_H * LCD_W; i++) fb[i] = bg;
    mark(0, ROWS * FONT_H);
    cy = ROWS - 1;
}

static void clear(void) {
    uint16_t bg = SWAP(BG_COLOR);
    for (int i = 0; i < LCD_W * LCD_H; i++) fb[i] = bg;
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) cells[y][x].ch = ' ';
    cx = cy = 0; cursor_drawn = 0;
    mark(0, LCD_H);
}

static void raw_putc(char c) {
    if (c == '\n') { cx = 0; cy++; }
    else if (c == '\r') cx = 0;
    else if (c == '\b') { if (cx) cx--; }
    else {
        if (cx == COLS) { cx = 0; cy++; if (cy == ROWS) scroll(); }
        cells[cy][cx].ch = c;
        cells[cy][cx].fg = fg | (bold && fg < 8 ? 8 : 0);
        draw_cell(cx, cy);
        cx++;
        return;
    }
    if (cy == ROWS) scroll();
}

/* mini-parser ANSI: ESC [ n ; n m / 2J / H */
static int esc, esc_val;
static void ansi_param(void) {
    if (esc_val == 0) { fg = 7; bold = 0; }
    else if (esc_val == 1) bold = 1;
    else if (esc_val >= 30 && esc_val <= 37) fg = esc_val - 30;
    esc_val = 0;
}

void lcd_console_putc(char c) {
    cursor_hide();
    if (esc == 0) { if (c == 033) esc = 1; else raw_putc(c); return; }
    if (esc == 1) { esc = (c == '[') ? 2 : 0; esc_val = 0; return; }
    if (c >= '0' && c <= '9') { esc_val = esc_val * 10 + (c - '0'); return; }
    if (c == ';') { ansi_param(); return; }
    if (c == 'm') ansi_param();
    else if (c == 'J') clear();
    else if (c == 'H') cx = cy = 0;
    esc = 0;
}

void lcd_console_flush(void) {
    if (!cursor_drawn && cx < COLS) {          /* kursor: kreska pod znakiem */
        uint16_t col = SWAP(palette[10]);
        for (int y = FONT_H - 2; y < FONT_H; y++)
            for (int x = 0; x < FONT_W; x++) fb[(cy * FONT_H + y) * LCD_W + cx * FONT_W + x] = col;
        cursor_drawn = 1;
        mark(cy * FONT_H, cy * FONT_H + FONT_H);
    }
    if (dirty_y0 >= dirty_y1) return;
    esp_lcd_panel_draw_bitmap(panel, 0, dirty_y0, LCD_W, dirty_y1, fb + dirty_y0 * LCD_W);
    xSemaphoreTake(done, portMAX_DELAY);
    dirty_y0 = LCD_H; dirty_y1 = 0;
}

void lcd_console_init(void) {
    done = xSemaphoreCreateBinary();
    fb = heap_caps_malloc(LCD_W * LCD_H * 2, MALLOC_CAP_DMA);

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_MOSI, .miso_io_num = -1, .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = LCD_W * LCD_H * 2 + 8,
    };
    spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);

    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = PIN_CS, .dc_gpio_num = PIN_DC, .spi_mode = 0,
        .pclk_hz = 40 * 1000 * 1000, .trans_queue_depth = 4,
        .lcd_cmd_bits = 8, .lcd_param_bits = 8, .on_color_trans_done = on_done,
    };
    esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_cfg, &io);

    esp_lcd_panel_dev_config_t pcfg = {
        .reset_gpio_num = PIN_RST, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, .bits_per_pixel = 16,
    };
    esp_lcd_new_panel_st7789(io, &pcfg, &panel);
    esp_lcd_panel_reset(panel);
    esp_lcd_panel_init(panel);
    esp_lcd_panel_invert_color(panel, true);
    esp_lcd_panel_swap_xy(panel, true);
    esp_lcd_panel_mirror(panel, false, true);
    esp_lcd_panel_set_gap(panel, GAP_X, GAP_Y);

    clear();
    lcd_console_flush();
    esp_lcd_panel_disp_on_off(panel, true);

    gpio_set_direction(PIN_BL, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_BL, 1);
}
