/* JNU HAL for ESP32 via ESP-IDF. Console = serial (UART or the chip's own USB) + screen.
 * Board specifics (pins, screen, buttons, knob) are in board.h. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "sdkconfig.h"
#include "jnu.h"
#include "lcd_console.h"
#include "board.h"

/* ---------- serial console: UART bridge (M5Stick) or built-in USB (ESP32-S3) ---------- */
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
static void con_init(void) {
    usb_serial_jtag_driver_config_t c = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    c.rx_buffer_size = 4096;
    usb_serial_jtag_driver_install(&c);
    usb_serial_jtag_vfs_use_driver();
}
static int con_read(uint8_t *c, TickType_t wait) { return usb_serial_jtag_read_bytes(c, 1, wait); }
#else
#include "driver/uart.h"
#include "driver/uart_vfs.h"
static void con_init(void) {
    /* 4 KB receive buffer, so package downloads don't drop bytes */
    uart_driver_install(UART_NUM_0, 4096, 0, 0, NULL, 0);
    uart_vfs_dev_use_driver(UART_NUM_0);
}
static int con_read(uint8_t *c, TickType_t wait) { return uart_read_bytes(UART_NUM_0, c, 1, wait); }
#endif

/* ---------- storage: NVS in its own "jnufs" partition ---------- */
static nvs_handle_t store;
static int store_ok;

static void store_init(void) {
    esp_err_t e = nvs_flash_init_partition("jnufs");
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase_partition("jnufs");
        e = nvs_flash_init_partition("jnufs");
    }
    store_ok = e == ESP_OK && nvs_open_from_partition("jnufs", "jnu", NVS_READWRITE, &store) == ESP_OK;
}

int hal_store_save(const char *key, const void *data, size_t len) {
    if (!store_ok) return -1;
    if (nvs_set_blob(store, key, data, len) != ESP_OK) return -1;
    return nvs_commit(store) == ESP_OK ? 0 : -1;
}

int hal_store_load(const char *key, void *buf, size_t max) {
    if (!store_ok) return -1;
    size_t len = max;
    esp_err_t e = nvs_get_blob(store, key, buf, &len);
    if (e == ESP_ERR_NVS_NOT_FOUND) return -2;      /* storage works, key missing */
    return e == ESP_OK ? (int)len : -1;
}

/* ---------- buttons and rotary knob ---------- */
static volatile int enc_steps;               /* + = clockwise */
static void IRAM_ATTR enc_isr(void *arg) {
    static const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
    static uint8_t prev;
    static int acc;
    uint8_t now = (gpio_get_level(PIN_ENC_A) << 1) | gpio_get_level(PIN_ENC_B);
    acc += table[(prev << 2) | now];
    prev = now;
    if (acc >= 2)  { enc_steps++; acc = 0; }  /* 2 transitions per click */
    if (acc <= -2) { enc_steps--; acc = 0; }
}

static void input_pin(int pin) {
    if (pin < 0) return;
    gpio_set_direction(pin, GPIO_MODE_INPUT);
    if (BTN_PULLUP) gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
}

static void inputs_init(void) {
    input_pin(PIN_BTN_A);
    input_pin(PIN_BTN_B);
    input_pin(PIN_ENC_KEY);
    if (PIN_ENC_A >= 0) {
        input_pin(PIN_ENC_A);
        input_pin(PIN_ENC_B);
        gpio_set_intr_type(PIN_ENC_A, GPIO_INTR_ANYEDGE);
        gpio_set_intr_type(PIN_ENC_B, GPIO_INTR_ANYEDGE);
        gpio_install_isr_service(0);
        gpio_isr_handler_add(PIN_ENC_A, enc_isr, NULL);
        gpio_isr_handler_add(PIN_ENC_B, enc_isr, NULL);
    }
}

/* buttons and the knob arrive as key codes / escape sequences */
static const char *pending_seq;
static int prev_a = 1, prev_b = 1, prev_k = 1;
static int edge(int pin, int *prev) {
    if (pin < 0) return 0;
    int v = gpio_get_level(pin), hit = !v && *prev;
    *prev = v;
    return hit;
}
static int inputs(void) {
    if (pending_seq && *pending_seq) return (unsigned char)*pending_seq++;
    if (edge(PIN_BTN_A, &prev_a)) return KEY_BTN_A;
    if (edge(PIN_BTN_B, &prev_b)) return KEY_BTN_B;
    if (edge(PIN_ENC_KEY, &prev_k)) return '\r';
    int st = enc_steps;
    if (st > 0) { enc_steps--; pending_seq = "[B"; return 033; }   /* clockwise = Down */
    if (st < 0) { enc_steps++; pending_seq = "[A"; return 033; }   /* counter-clockwise = Up */
    return -1;
}

void net_init(void);

void hal_start(void) {
    esp_log_level_set("*", ESP_LOG_ERROR);   /* keep ESP-IDF chatter out of the console */
    if (PIN_HOLD >= 0) { gpio_set_direction(PIN_HOLD, GPIO_MODE_OUTPUT); gpio_set_level(PIN_HOLD, 1); }
    nvs_flash_init();                        /* default partition: Wi-Fi settings */
    store_init();
    inputs_init();
    con_init();
    setvbuf(stdout, NULL, _IONBF, 0);
    lcd_console_init();
    net_init();
}
void hal_putc(char c) { putchar(c); lcd_console_putc(c); }
void hal_clear(void) { const char *s = "\033[2J\033[H"; while (*s) hal_putc(*s++); }
uint32_t hal_millis(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
void hal_reboot(void) { lcd_console_flush(); esp_restart(); }
void hal_halt(void) { lcd_console_flush(); for (;;) vTaskDelay(portMAX_DELAY); }
const char *hal_arch(void) { return CONFIG_IDF_TARGET; }
uint32_t hal_mem_kb(void) { return esp_get_free_heap_size() / 1024; }
int hal_cols(void) { return lcd_cols(); }
int hal_rows(void) { return lcd_rows(); }

const char *hal_cpu(void) {
    static char buf[64];
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    snprintf(buf, sizeof buf, "%s, %d cores (%s)", CONFIG_IDF_TARGET, ci.cores, BOARD_NAME);
    return buf;
}

int hal_trygetc(void) {
    uint8_t c;
    lcd_console_flush();                 /* keep the screen live during animations */
    if (con_read(&c, 0) == 1) return c;
    int k = inputs();
    if (k >= 0) return k;
    vTaskDelay(1);                       /* nothing waiting: yield so the watchdog stays happy */
    return -1;
}

int hal_system(const char *name, const char *line) { (void)name; (void)line; return -1; }
int hal_sys_pkg(const char *name) { (void)name; return -1; }
const char *hal_bundle(size_t *len) { *len = 0; return NULL; }
void hal_link_puts(const char *s) { fputs(s, stdout); }   /* serial only, not the screen */

int hal_getc(void) {
    lcd_console_flush();
    for (;;) {
        uint8_t c;
        if (con_read(&c, pdMS_TO_TICKS(10)) == 1) return c;
        int k = inputs();
        if (k >= 0) return k;
    }
}

void app_main(void) {
    hal_start();
    jnu_main();
}
