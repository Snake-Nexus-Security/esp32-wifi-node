idf_component_register(
    SRCS "main.c" "tft.c" "ui.c"
         "antenna.c" "web_server.c"

    INCLUDE_DIRS "." "../include"

    REQUIRES esp_wifi esp_event esp_netif nvs_flash
             esp_driver_uart esp_driver_spi esp_driver_gpio
             esp_timer esp_system
             esp_https_server esp_http_server mbedtls lwip

    EMBED_TXTFILES "../certs/server.crt"
                   "../certs/server.key"
                   "web/index.html"
)
