/* Wi-Fi and HTTPS for JNU on ESP32. The Wi-Fi network is remembered by ESP-IDF
 * (in the default nvs partition) and joined again at boot. */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "jnu.h"

#define GOT_IP BIT0
static EventGroupHandle_t ev;
static esp_netif_t *netif;
static int want_connected, started;

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(ev, GOT_IP);
        if (want_connected) esp_wifi_connect();              /* keep trying */
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(ev, GOT_IP);
    }
}

void net_init(void) {
    ev = xEventGroupCreate();
    esp_netif_init();
    esp_event_loop_create_default();
    netif = esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&cfg) != ESP_OK) return;
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();
    started = 1;
    wifi_config_t wc;
    if (esp_wifi_get_config(WIFI_IF_STA, &wc) == ESP_OK && wc.sta.ssid[0]) {   /* remembered network */
        want_connected = 1;
        esp_wifi_connect();
    }
}

static int online(void) { return started && (xEventGroupGetBits(ev) & GOT_IP); }

static void print_ip(void) {
    esp_netif_ip_info_t ip;
    if (esp_netif_get_ip_info(netif, &ip) == ESP_OK) {
        uint32_t a = ip.ip.addr;
        kprintf("%u.%u.%u.%u", a & 255, (a >> 8) & 255, (a >> 16) & 255, a >> 24);
    }
}

static void wifi_connect(char *args) {
    char ssid[33], pass[65];
    char *sp = args;
    while (*sp && *sp != ' ') sp++;
    if (*args) {                                   /* wifi connect <ssid> [password] */
        if (*sp) *sp++ = 0;
        kstrlcpy(ssid, args, sizeof ssid);
        kstrlcpy(pass, sp, sizeof pass);
    } else {                                       /* ask (works for names with spaces) */
        kputs("Network name: ");
        kreadline(ssid, sizeof ssid);
        if (!ssid[0]) { kputs("Cancelled.\n"); return; }
        kputs("Password (empty if open): ");
        kreadline_secret(pass, sizeof pass);
    }
    wifi_config_t wc = {0};
    memcpy(wc.sta.ssid, ssid, strlen(ssid));
    memcpy(wc.sta.password, pass, strlen(pass));
    wc.sta.threshold.authmode = pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
    want_connected = 0;
    esp_wifi_disconnect();
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    want_connected = 1;
    esp_wifi_connect();
    kprintf("Connecting to %s", ssid);
    for (int i = 0; i < 30 && !online(); i++) {
        if (kbreak()) break;
        vTaskDelay(pdMS_TO_TICKS(500));
        kputs(".");
    }
    if (online()) { kputs(" \033[1;32mconnected\033[0m, IP "); print_ip(); kputs("\n"); }
    else kputs(" \033[1;31mfailed\033[0m. Check the name and password ('wifi scan' lists networks).\n");
}

static void wifi_scan(void) {
    kputs("Scanning...\n");
    wifi_scan_config_t sc = {0};
    if (esp_wifi_scan_start(&sc, true) != ESP_OK) { kputs("wifi: scan failed\n"); return; }
    uint16_t n = 16;
    static wifi_ap_record_t aps[16];
    esp_wifi_scan_get_ap_records(&n, aps);
    if (!n) kputs("  (no networks found)\n");
    for (int i = 0; i < n; i++)
        kprintf("  %4d dBm  %s%s\n", aps[i].rssi, (char *)aps[i].ssid, aps[i].authmode == WIFI_AUTH_OPEN ? "  (open)" : "");
}

static void wifi_status(void) {
    wifi_config_t wc;
    int saved = esp_wifi_get_config(WIFI_IF_STA, &wc) == ESP_OK && wc.sta.ssid[0];
    if (online()) {
        wifi_ap_record_t ap;
        esp_wifi_sta_get_ap_info(&ap);
        kprintf("Connected to %s, IP ", (char *)wc.sta.ssid); print_ip(); kprintf(", signal %d dBm\n", ap.rssi);
    } else if (saved) kprintf("Not connected (trying %s)\n", (char *)wc.sta.ssid);
    else kputs("Not connected. Use 'wifi connect'.\n");
}

void hal_wifi_cmd(char *args) {
    if (!started) { kputs("wifi: Wi-Fi did not start\n"); return; }
    while (*args == ' ') args++;
    char *sub = args;
    while (*args && *args != ' ') args++;
    if (*args) *args++ = 0;
    while (*args == ' ') args++;

    if (kstreq(sub, "connect"))      wifi_connect(args);
    else if (kstreq(sub, "scan"))    wifi_scan();
    else if (kstreq(sub, "status") || !*sub) wifi_status();
    else if (kstreq(sub, "forget") || kstreq(sub, "off")) {
        want_connected = 0;
        esp_wifi_disconnect();
        wifi_config_t wc = {0};
        esp_wifi_set_config(WIFI_IF_STA, &wc);
        kputs("Disconnected and forgot the network.\n");
    } else
        kputs("usage:\n"
              "  wifi                  status\n"
              "  wifi scan             list networks\n"
              "  wifi connect          join a network (asks for name and password)\n"
              "  wifi connect <name> <password>\n"
              "  wifi forget           disconnect and forget\n");
}

int hal_net_get(const char *url, char *buf, size_t max) {
    if (!online()) return -1;
    esp_http_client_config_t cfg = { .url = url, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 10000 };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return -2;
    int r = -2;
    if (esp_http_client_open(c, 0) == ESP_OK) {
        esp_http_client_fetch_headers(c);
        int status = esp_http_client_get_status_code(c);
        if (status == 404) r = -404;
        else if (status == 200) {
            size_t n = 0;
            int k;
            while (n < max && (k = esp_http_client_read(c, buf + n, max - n)) > 0) n += k;
            r = (int)n;
        }
    }
    esp_http_client_cleanup(c);
    return r;
}
