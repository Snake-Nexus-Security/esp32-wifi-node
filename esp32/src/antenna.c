#include "antenna.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void antenna_init(void)
{
    uart_config_t config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT
    };

    ESP_ERROR_CHECK(uart_driver_install(
        UART_NUM_2, 256, 0, 0, NULL, 0));

    ESP_ERROR_CHECK(uart_param_config(
        UART_NUM_2, &config));

    ESP_ERROR_CHECK(uart_set_pin(
        UART_NUM_2, 17,
        UART_PIN_NO_CHANGE,
        UART_PIN_NO_CHANGE,
        UART_PIN_NO_CHANGE));

    ESP_LOGI("ANTENNA", "Controller initialized");
}

void antenna_move(int angle)
{
    if (angle < 30 || angle > 150)
        return;

    unsigned char command = angle;

    uart_write_bytes(UART_NUM_2, &command, 1);

    ESP_LOGI("ANTENNA", "Command sent: %d degrees", angle);
}

void antenna_test(void)
{
    antenna_move(60);
    vTaskDelay(pdMS_TO_TICKS(2500));

    antenna_move(120);
    vTaskDelay(pdMS_TO_TICKS(2500));

    antenna_move(90);
}
