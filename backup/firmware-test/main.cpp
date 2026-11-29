#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"

static const char *TAG = "THREAD_RADIO";
static constexpr int LED_GPIO = 8;
static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;
static constexpr uint32_t LED_PULSE_MS = 100;
static constexpr uint32_t LED_RESET_US = 80;

static void send_led_color(rmt_channel_handle_t channel,
                           rmt_encoder_handle_t encoder,
                           uint8_t red, uint8_t green, uint8_t blue)
{
    const uint8_t pixel[] = {green, red, blue};
    const rmt_transmit_config_t tx_config = {
        .loop_count = 0,
    };

    ESP_ERROR_CHECK(rmt_transmit(channel, encoder, pixel, sizeof(pixel), &tx_config));
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(channel, -1));
    esp_rom_delay_us(LED_RESET_US);
}

extern "C" void app_main(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    ESP_LOGI(TAG, "================================");
    ESP_LOGI(TAG, "ESP32-C6 Thread Radio");
    ESP_LOGI(TAG, "Firmware: 0.0.1-dev");
    ESP_LOGI(TAG, "ESP-IDF: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "CPU cores: %d", chip_info.cores);
    ESP_LOGI(TAG, "Chip revision: %d", chip_info.revision);
    ESP_LOGI(TAG, "Free heap: %lu bytes",
             (unsigned long)esp_get_free_heap_size());
    ESP_LOGI(TAG, "================================");

    uint32_t counter = 0;
    rmt_channel_handle_t led_channel = nullptr;
    rmt_encoder_handle_t led_encoder = nullptr;

    const rmt_tx_channel_config_t channel_config = {
        .gpio_num = static_cast<gpio_num_t>(LED_GPIO),
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000,
        .mem_block_symbols = 64,
        .trans_queue_depth = 1,
        .flags = {
            .invert_out = false,
            .with_dma = false,
        },
    };
    ESP_ERROR_CHECK(rmt_new_tx_channel(&channel_config, &led_channel));

    const rmt_bytes_encoder_config_t encoder_config = {
        .bit0 = {
            .duration0 = 4,
            .level0 = 1,
            .duration1 = 8,
            .level1 = 0,
        },
        .bit1 = {
            .duration0 = 8,
            .level0 = 1,
            .duration1 = 4,
            .level1 = 0,
        },
        .flags = {
            .msb_first = true,
        },
    };
    ESP_ERROR_CHECK(rmt_new_bytes_encoder(&encoder_config, &led_encoder));
    ESP_ERROR_CHECK(rmt_enable(led_channel));
    send_led_color(led_channel, led_encoder, 0, 0, 0);

    while (true)
    {
        ESP_LOGI(TAG, "Heartbeat: %lu | Free heap: %lu bytes",
                 (unsigned long)counter++,
                 (unsigned long)esp_get_free_heap_size());

        send_led_color(led_channel, led_encoder, 0, 160, 255);
        vTaskDelay(pdMS_TO_TICKS(LED_PULSE_MS));
        send_led_color(led_channel, led_encoder, 0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(HEARTBEAT_INTERVAL_MS - LED_PULSE_MS));
    }
}