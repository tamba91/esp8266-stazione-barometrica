#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_event.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/event_groups.h"

#include "measure_task.h"
#include "wifi_task.h"

QueueHandle_t env_data_queue;
EventGroupHandle_t sys_event_group;

static esp_err_t i2c_master_init(i2c_port_t i2c_port, gpio_num_t sda_io, gpio_num_t scl_io);

void app_main(void)
{
    esp_err_t i2c_ret = i2c_master_init(I2C_NUM_0, GPIO_NUM_0, GPIO_NUM_2);
    if (i2c_ret != ESP_OK)
    {
        ESP_LOGE("app_main", "Failed to initialize I2C master");
        esp_restart();
    }

    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        nvs_flash_erase();
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK)
    {
        ESP_LOGE("app_main", "Critical NVS flash initialization failed");
        esp_restart();
    }

    if ((esp_event_loop_create_default()) != ESP_OK)
    {
        ESP_LOGE("app_main", "Failed to create default event loop");
        esp_restart();
    }

    if ((env_data_queue = xQueueCreate(10, sizeof(struct environment_data))) == NULL)
    {
        ESP_LOGE("app_main", "Failed to create environment data queue");
        esp_restart();
    }

    if ((sys_event_group = xEventGroupCreate()) == NULL)
    {
        ESP_LOGE("app_main", "Failed to create system event group");
        esp_restart();
    }

    if (xTaskCreate(measure_task, "measure_task", 4096, (void *)env_data_queue, 1, NULL) != pdPASS)
    {
        ESP_LOGE("app_main", "Failed to create measure task");
        esp_restart();
    }
    if (xTaskCreate(wifi_task, "wifi_task", 4096, (void *)sys_event_group, 1, NULL) != pdPASS)
    {
        ESP_LOGE("app_main", "Failed to create WiFi task");
        esp_restart();
    }
}

static esp_err_t i2c_master_init(i2c_port_t i2c_port, gpio_num_t sda_io, gpio_num_t scl_io)
{

    esp_err_t i2c_ret;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda_io,
        .scl_io_num = scl_io,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .clk_stretch_tick = 300};

    if ((i2c_ret = i2c_driver_install(i2c_port, conf.mode)) != ESP_OK)
    {
        return i2c_ret;
    }

    if ((i2c_ret = i2c_param_config(i2c_port, &conf)) != ESP_OK)
    {
        return i2c_ret;
    }

    return i2c_ret;
}