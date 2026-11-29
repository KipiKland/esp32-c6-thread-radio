/*
 * SPDX-FileCopyrightText: 2021-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 *
 * OpenThread Radio Co-Processor (RCP) Example
 *
 * This example code is in the Public Domain (or CC0-1.0 licensed, at your option.)
 *
 * Unless required by applicable law or agreed to in writing, this
 * software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
 * CONDITIONS OF ANY KIND, either express or implied.
 */

#include <stdio.h>
#include <unistd.h>

#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_openthread.h"
#include "esp_ot_config.h"
#include "esp_vfs_eventfd.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


#if CONFIG_ESP_COEX_EXTERNAL_COEXIST_ENABLE
#include "ot_examples_common.h"
#endif

#if !SOC_IEEE802154_SUPPORTED
#error "RCP is only supported for the SoCs which have IEEE 802.15.4 module"
#endif

#if CONFIG_OPENTHREAD_RCP_SPINEL_CONSOLE
#include "esp_console.h"
#if CONFIG_IEEE802154_DEBUG
#include "ieee802154_debug.h"
#endif
#if CONFIG_ESP_COEX_EXTERNAL_COEXIST_ENABLE
#include "ext_coex_cmd.h"
#endif
#endif

#define TAG "ot_esp_rcp"

extern void otAppNcpInit(otInstance *instance);

static void diagnostic_task(void *arg)
{
    while (1)
    {
        ESP_LOGI(TAG, "RCP alive | Uptime: %lu seconds",
                 (unsigned long)(xTaskGetTickCount() /
                                 configTICK_RATE_HZ));

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

static void wait_for_usb_console(void)
{
    const TickType_t poll_interval = pdMS_TO_TICKS(100);
    const TickType_t timeout = pdMS_TO_TICKS(10000);
    TickType_t waited = 0;

    // Let the connection monitor confirm USB state before trusting its initial status.
    vTaskDelay(pdMS_TO_TICKS(10));

    while (!usb_serial_jtag_is_connected() && waited < timeout)
    {
        vTaskDelay(poll_interval);
        waited += poll_interval;
    }

    // USB can enumerate before the host serial monitor has reopened its COM handle.
    vTaskDelay(pdMS_TO_TICKS(2000));
}

void app_main(void)
{
    wait_for_usb_console();

    ESP_LOGI(TAG, "ESP32-C6 Thread Radio");
    ESP_LOGI(TAG, "OpenThread RCP starting");
    ESP_LOGI(TAG, "UART0: 460800 baud, RX17, TX16");
    ESP_LOGI(TAG, "Initializing radio...");
    
    // Used eventfds:
    // * ot task queue
    // * radio driver
    esp_vfs_eventfd_config_t eventfd_config = {
        .max_fds = 2,
    };

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_vfs_eventfd_register(&eventfd_config));

#if CONFIG_ESP_COEX_EXTERNAL_COEXIST_ENABLE
    ot_external_coexist_init();
#endif

    static esp_openthread_config_t config = {
        .netif_config = {0},
        .platform_config = {
            .radio_config = ESP_OPENTHREAD_DEFAULT_RADIO_CONFIG(),
            .host_config = ESP_OPENTHREAD_DEFAULT_HOST_CONFIG(),
            .port_config = ESP_OPENTHREAD_DEFAULT_PORT_CONFIG(),
        },
    };

#if CONFIG_OPENTHREAD_RCP_SPINEL_CONSOLE
    esp_console_config_t console_config = ESP_CONSOLE_CONFIG_DEFAULT();
    esp_console_init(&console_config);
    esp_console_register_help_command();
#if CONFIG_IEEE802154_DEBUG
    register_ieee802154_debug_cmd();
#endif
#if CONFIG_ESP_COEX_EXTERNAL_COEXIST_ENABLE
    register_cmd_extcoex();
#endif
#endif

    ESP_LOGI(TAG, "Starting OpenThread RCP...");

    ESP_ERROR_CHECK(esp_openthread_start(&config));

    ESP_LOGI(TAG, "OpenThread RCP initialized");

    xTaskCreate(
        diagnostic_task,
        "diagnostics",
        2048,
        NULL,
        1,
        NULL
    );
}