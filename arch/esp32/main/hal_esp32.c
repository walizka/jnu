/* JNU HAL for ESP32 via ESP-IDF. Console = UART/USB + screen.
 * On M5StickC Plus2: ST7789 screen, button A = neofetch, B = clear. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "sdkconfig.h"
#include "jnu.h"
#include "lcd_console.h"

#define PIN_HOLD  4    /* M5StickC Plus2: keep battery power on */
#define PIN_BTN_A 37
#define PIN_BTN_B 39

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

void net_init(void);

void hal_start(void) {
    esp_log_level_set("*", ESP_LOG_ERROR);   /* keep ESP-IDF chatter out of the console */
    nvs_flash_init();                     /* default partition: Wi-Fi settings */
    store_init();
    gpio_set_direction(PIN_HOLD, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_HOLD, 1);
    gpio_set_direction(PIN_BTN_A, GPIO_MODE_INPUT);
    gpio_set_direction(PIN_BTN_B, GPIO_MODE_INPUT);
    /* UART driver with a 4 KB receive buffer, so package downloads don't drop bytes */
    uart_driver_install(UART_NUM_0, 4096, 0, 0, NULL, 0);
    uart_vfs_dev_use_driver(UART_NUM_0);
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
int hal_cols(void) { return 40; }

const char *hal_cpu(void) {
    static char buf[48];
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    snprintf(buf, sizeof buf, "%s, %d cores, rev%d", CONFIG_IDF_TARGET, ci.cores, ci.revision);
    return buf;
}

/* button -> typed command */
static const char *inject;
static int btn_a_prev = 1, btn_b_prev = 1;

int hal_trygetc(void) {
    uint8_t c;
    if (uart_read_bytes(UART_NUM_0, &c, 1, 0) == 1) return c;
    vTaskDelay(1);                       /* nothing waiting: yield so the watchdog stays happy */
    return -1;
}

void hal_link_puts(const char *s) { fputs(s, stdout); }   /* serial only, not the screen */

int hal_getc(void) {
    lcd_console_flush();
    for (;;) {
        if (inject && *inject) return *inject++;
        uint8_t c;
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(10)) == 1) return c;
        int a = gpio_get_level(PIN_BTN_A), b = gpio_get_level(PIN_BTN_B);
        if (!a && btn_a_prev) inject = "neofetch\r";
        if (!b && btn_b_prev) inject = "clear\r";
        btn_a_prev = a; btn_b_prev = b;
    }
}

void app_main(void) {
    hal_start();
    jnu_main();
}
