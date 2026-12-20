/* JNU HAL dla ESP32 przez ESP-IDF. Konsola = UART/USB + ekran (jeśli płytka go ma).
 * Na M5StickC Plus2: ekran ST7789, przycisk A = neofetch, B = clear. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_timer.h"
#include "sdkconfig.h"
#include "jnu.h"
#include "lcd_console.h"

#define PIN_HOLD  4    /* M5StickC Plus2: trzymaj zasilanie z baterii */
#define PIN_BTN_A 37
#define PIN_BTN_B 39

void hal_init(void) {
    gpio_set_direction(PIN_HOLD, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_HOLD, 1);
    gpio_set_direction(PIN_BTN_A, GPIO_MODE_INPUT);
    gpio_set_direction(PIN_BTN_B, GPIO_MODE_INPUT);
    setvbuf(stdout, NULL, _IONBF, 0);
    lcd_console_init();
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
    snprintf(buf, sizeof buf, "%s %d rdz. rev%d", CONFIG_IDF_TARGET, ci.cores, ci.revision);
    return buf;
}

/* przycisk -> wpisana komenda */
static const char *inject;
static int btn_a_prev = 1, btn_b_prev = 1;

int hal_getc(void) {
    lcd_console_flush();
    for (;;) {
        if (inject && *inject) return *inject++;
        int c = fgetc(stdin);
        if (c != EOF) return c;
        int a = gpio_get_level(PIN_BTN_A), b = gpio_get_level(PIN_BTN_B);
        if (!a && btn_a_prev) inject = "neofetch\r";
        if (!b && btn_b_prev) inject = "clear\r";
        btn_a_prev = a; btn_b_prev = b;
        vTaskDelay(pdMS_TO_TICKS(10));   /* oddaj CPU */
    }
}

void app_main(void) {
    hal_init();
    jnu_main();
}
