/* JNU HAL dla ESP32 (każdy wariant: ESP32, S2, S3, C3, C6...) przez ESP-IDF.
 * Konsola = UART / USB-serial, czyli `idf.py monitor`. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_timer.h"
#include "sdkconfig.h"
#include "jnu.h"

void hal_init(void) { setvbuf(stdout, NULL, _IONBF, 0); }
void hal_putc(char c) { putchar(c); }
void hal_clear(void) { fputs("\033[2J\033[H", stdout); }
uint32_t hal_millis(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
void hal_reboot(void) { esp_restart(); }
void hal_halt(void) { for (;;) vTaskDelay(portMAX_DELAY); }
const char *hal_arch(void) { return CONFIG_IDF_TARGET; }
uint32_t hal_mem_kb(void) { return esp_get_free_heap_size() / 1024; }

const char *hal_cpu(void) {
    static char buf[48];
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    snprintf(buf, sizeof buf, "%s, %d rdzen(ie), rev %d", CONFIG_IDF_TARGET, ci.cores, ci.revision);
    return buf;
}

int hal_getc(void) {
    for (;;) {
        int c = fgetc(stdin);
        if (c != EOF) return c;
        vTaskDelay(pdMS_TO_TICKS(10));   /* oddaj CPU — FreeRTOS może uśpić rdzeń */
    }
}

void app_main(void) {
    hal_init();
    jnu_main();
}
