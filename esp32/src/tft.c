#include "tft.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"

#define TFT_SCK  18
#define TFT_MOSI 23
#define TFT_DC   27
#define TFT_RST  26
#define TFT_CS   25

#define TFT_WIDTH  128
#define TFT_HEIGHT 160

static spi_device_handle_t spi;

static void send_bytes(int dc, const void *data, int len)
{
    gpio_set_level(TFT_DC, dc);

    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data
    };

    ESP_ERROR_CHECK(spi_device_polling_transmit(spi, &t));
}

static void cmd(uint8_t value)
{
    send_bytes(0, &value, 1);
}

static void data(uint8_t value)
{
    send_bytes(1, &value, 1);
}

void tft_init(void)
{
    gpio_reset_pin(GPIO_NUM_32);
    gpio_set_direction(GPIO_NUM_32, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_32, 1);

    gpio_reset_pin(TFT_DC);
    gpio_reset_pin(TFT_RST);

    gpio_set_direction(TFT_DC, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_RST, GPIO_MODE_OUTPUT);

    spi_bus_config_t bus = {
        .mosi_io_num = TFT_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = TFT_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 320
    };

    spi_device_interface_config_t dev = {
        .clock_speed_hz = 10000000,
        .mode = 0,
        .spics_io_num = TFT_CS,
        .queue_size = 1
    };

    ESP_ERROR_CHECK(spi_bus_initialize(
        SPI2_HOST, &bus, SPI_DMA_DISABLED));

    ESP_ERROR_CHECK(spi_bus_add_device(
        SPI2_HOST, &dev, &spi));

    gpio_set_level(TFT_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(TFT_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(150));

    cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(150));

    cmd(0x11);
    vTaskDelay(pdMS_TO_TICKS(150));

    cmd(0x3A);
    data(0x05);

    cmd(0x36);
    data(0x00);

    cmd(0x13);
    cmd(0x29);

    vTaskDelay(pdMS_TO_TICKS(100));
}

void tft_fill(unsigned short color)
{
    cmd(0x2A);
    data(0);
    data(0);
    data(0);
    data(TFT_WIDTH - 1);

    cmd(0x2B);
    data(0);
    data(0);
    data(0);
    data(TFT_HEIGHT - 1);

    cmd(0x2C);

    uint8_t line[TFT_WIDTH * 2];

    for (int x = 0; x < TFT_WIDTH; x++) {
        line[x * 2] = color >> 8;
        line[x * 2 + 1] = color & 0xFF;
    }

    for (int y = 0; y < TFT_HEIGHT; y++) {
        for (int x = 0; x < sizeof(line); x += 32) {
            send_bytes(1, line + x, 32);
        }
    }
}

void tft_rect(int x, int y, int w, int h, unsigned short color)
{
    if (x < 0 || y < 0 || x >= 128 || y >= 160)
        return;

    if (x + w > 128) w = 128 - x;
    if (y + h > 160) h = 160 - y;
    if (w <= 0 || h <= 0) return;

    cmd(0x2A);
    data(0);
    data(x);
    data(0);
    data(x + w - 1);

    cmd(0x2B);
    data(0);
    data(y);
    data(0);
    data(y + h - 1);

    cmd(0x2C);

    uint8_t buf[64];

    for (int i = 0; i < 64; i += 2) {
        buf[i] = color >> 8;
        buf[i + 1] = color & 0xFF;
    }

    int remaining = w * h * 2;

    while (remaining > 0) {
        int n = remaining > 64 ? 64 : remaining;
        send_bytes(1, buf, n);
        remaining -= n;
    }
}

static const uint8_t font[36][5] = {
    {0x3E,0x51,0x49,0x45,0x3E},
    {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39},
    {0x3C,0x4A,0x49,0x49,0x30},
    {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},
    {0x06,0x49,0x49,0x29,0x1E},
    {0x7E,0x11,0x11,0x11,0x7E},
    {0x7F,0x49,0x49,0x49,0x36},
    {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01},
    {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F},
    {0x7F,0x04,0x08,0x10,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E},
    {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F},
    {0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},
    {0x61,0x51,0x49,0x45,0x43}
};

void tft_text(int x, int y, const char *text,
              unsigned short color, int scale)
{
    while (*text) {
        char c = *text++;
        uint8_t glyph[5] = {0};

        if (c >= 'a' && c <= 'z') c -= 32;

        if (c >= '0' && c <= '9') {
            for (int i = 0; i < 5; i++)
                glyph[i] = font[c - '0'][i];
        } else if (c >= 'A' && c <= 'Z') {
            for (int i = 0; i < 5; i++)
                glyph[i] = font[10 + c - 'A'][i];
        } else if (c == '.') {
            glyph[2] = 0x60;
        } else if (c == ':') {
            glyph[2] = 0x36;
        } else if (c == '-') {
            glyph[1] = glyph[2] = glyph[3] = 0x08;
        } else if (c == '/') {
            glyph[0]=0x20; glyph[1]=0x10;
            glyph[2]=0x08; glyph[3]=0x04;
            glyph[4]=0x02;
        } else if (c == '_') {
            for (int i = 0; i < 5; i++)
                glyph[i] = 0x40;
        }

        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if (glyph[col] & (1 << row))
                    tft_rect(x + col * scale,
                             y + row * scale,
                             scale, scale, color);

        x += 6 * scale;
        if (x >= 128) break;
    }
}
