#include "web_server.h"
#include "antenna.h"
#include "ui.h"
#include <stdio.h>
#include <stdatomic.h>
#include "esp_system.h"
#include "esp_timer.h"
#include "tft.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "wifi_config.h"

static const char *TAG = "SnakeNexusLab";
static esp_netif_t *ap_netif;
static atomic_int router_online = 0;
static atomic_int nat_active = 0;

static void wifi_event_handler(
    void *arg,
    esp_event_base_t base,
    int32_t id,
    void *data)
{
    if (base == WIFI_EVENT &&
        id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }

    if (base == WIFI_EVENT &&
        id == WIFI_EVENT_STA_DISCONNECTED) {
        atomic_store(&router_online, 0);
        atomic_store(&nat_active, 0);
        ESP_LOGW(TAG, "Router disconnected. Reconnecting...");
        esp_wifi_connect();
    }

    if (base == IP_EVENT &&
        id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = data;

        ESP_LOGI(TAG, "Router connected");
        ESP_LOGI(TAG, "IP: " IPSTR,
                 IP2STR(&event->ip_info.ip));

        esp_err_t result = esp_netif_napt_enable(ap_netif);

        if (result == ESP_OK)
            atomic_store(&nat_active, 1);

        atomic_store(&router_online, 1);
        ESP_LOGI(TAG, "NAT: %s", esp_err_to_name(result));
    }

    if (base == WIFI_EVENT &&
        id == WIFI_EVENT_AP_STACONNECTED) {
        ESP_LOGI(TAG, "Client connected");
    }

    if (base == WIFI_EVENT &&
        id == WIFI_EVENT_AP_STADISCONNECTED) {
        ESP_LOGI(TAG, "Client disconnected");
    }
}

void app_main(void)
{
    tft_init();
    ui_boot();

    ESP_LOGI(TAG, "SnakeNexusLab WiFi Node V0.3");

    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();
    ap_netif = esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID,
        wifi_event_handler, NULL));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP,
        wifi_event_handler, NULL));

    wifi_config_t sta_config = {
        .sta = {
            .ssid = ROUTER_SSID,
            .password = ROUTER_PASS
        }
    };

    wifi_config_t ap_config = {
        .ap = {
            .ssid = AP_SSID,
            .password = AP_PASS,
            .ssid_len = sizeof(AP_SSID) - 1,
            .channel = 1,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK
        }
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));

    ESP_ERROR_CHECK(esp_wifi_set_config(
        WIFI_IF_STA, &sta_config));

    ESP_ERROR_CHECK(esp_wifi_set_config(
        WIFI_IF_AP, &ap_config));


    // Configure DNS for connected clients
    ESP_ERROR_CHECK(esp_netif_dhcps_stop(ap_netif));

    esp_netif_dns_info_t dns = {0};
    dns.ip.type = ESP_IPADDR_TYPE_V4;
    dns.ip.u_addr.ip4.addr = ESP_IP4TOADDR(1, 1, 1, 1);

    ESP_ERROR_CHECK(esp_netif_set_dns_info(
        ap_netif, ESP_NETIF_DNS_MAIN, &dns));

    uint8_t offer_dns = 1;

    ESP_ERROR_CHECK(esp_netif_dhcps_option(
        ap_netif,
        ESP_NETIF_OP_SET,
        ESP_NETIF_DOMAIN_NAME_SERVER,
        &offer_dns,
        sizeof(offer_dns)));

    ESP_ERROR_CHECK(esp_netif_dhcps_start(ap_netif));

    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    ESP_LOGI(TAG, "Access point: %s", AP_SSID);

    ui_boot_ready();
    antenna_init();
    antenna_test();
    esp_err_t web_result = web_server_start();

    if (web_result != ESP_OK)
        ESP_LOGW(TAG, "Web server unavailable: %s",
                 esp_err_to_name(web_result));


    while (1) {
        wifi_ap_record_t info = {0};
        wifi_sta_list_t clients = {0};
        esp_netif_ip_info_t ap_ip = {0};
        char ip[20] = "--";

        int online = atomic_load(&router_online);
        int rssi = 0;

        if (esp_wifi_sta_get_ap_info(&info) == ESP_OK)
            rssi = info.rssi;

        esp_wifi_ap_get_sta_list(&clients);

        if (esp_netif_get_ip_info(ap_netif, &ap_ip) == ESP_OK)
            snprintf(ip, sizeof(ip), IPSTR, IP2STR(&ap_ip.ip));

        ui_dashboard(
            online,
            rssi,
            clients.num,
            online && atomic_load(&nat_active),
            (unsigned long)esp_get_free_heap_size(),
            (unsigned long)(esp_timer_get_time() / 1000000),
            ip
        );

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
