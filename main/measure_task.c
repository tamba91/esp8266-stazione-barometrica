#include <math.h>
#include "measure_task.h"
#include "aht20_hook.h"
#include "bmp280_hook.h"
#include "driver/i2c.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"
#include "system_events.h"

static esp_err_t calculate_dew_point(float temperature_c, float humidity_rh, float *dew_point_c)
{
    if (dew_point_c == NULL)
        return ESP_ERR_INVALID_ARG;

    if (humidity_rh <= 0.0f || humidity_rh > 100.0f)
        return ESP_ERR_INVALID_ARG;

    const float a = 17.27f;
    const float b = 237.7f;

    float alpha = ((a * temperature_c) / (b + temperature_c)) + logf(humidity_rh / 100.0f);
    *dew_point_c = (b * alpha) / (a - alpha);

    return ESP_OK;
}

void measure_task(void *pvParameters)
{
    QueueHandle_t env_dq = (QueueHandle_t)pvParameters;

    struct i2c_aht20_hook_intf aht20_intf = {
        .addr = AHT20_I2C_ADDR,
        .port = I2C_NUM_0,
    };

    struct aht20_dev aht20 = {
        .read = (aht20_read_fptr_t)i2c_aht20_read,
        .write = (aht20_write_fptr_t)i2c_aht20_write,
        .intf_ptr = &aht20_intf,
        .delay_ms = (aht20_delay_ms_fptr_t)delay_aht20_ms,
    };

    aht20_err_t aht20_ret = aht20_init(&aht20);

    if (aht20_ret != AHT20_OK)
    {
        ESP_LOGE("AHT20 Init", "AHT20 initialization failed with error code: %d\n", aht20_ret);
        esp_restart();
    }

    struct bmp280_dev bmp280 = {0};

    bmp280.intf = BMP280_I2C_INTF;
    bmp280.delay_ms = delay_bmp280_ms;
    bmp280.dev_id = BMP280_I2C_ADDR_SEC;
    bmp280.read = i2c_bmp280_reg_read;
    bmp280.write = i2c_bmp280_reg_write;

    int8_t bmp280_ret = bmp280_init(&bmp280);

    if (bmp280_ret != BMP280_OK)
    {
        ESP_LOGE("BMP280 Init", "BMP280 initialization failed with error code: %d\n", bmp280_ret);
        esp_restart();
    }

    struct bmp280_config bmp280_conf;

    bmp280_ret = bmp280_get_config(&bmp280_conf, &bmp280);

    if (bmp280_ret != BMP280_OK)
    {
        ESP_LOGE("BMP280 Init", "bmp280_get_config failed with error code: %d\n", bmp280_ret);
        esp_restart();
    }

    bmp280_conf.filter = BMP280_FILTER_COEFF_2;
    bmp280_conf.os_pres = BMP280_OS_4X;
    bmp280_conf.os_temp = BMP280_OS_4X;
    bmp280_conf.odr = BMP280_ODR_4000_MS;

    bmp280_ret = bmp280_set_config(&bmp280_conf, &bmp280);

    if (bmp280_ret != BMP280_OK)
    {
        ESP_LOGE("measure_task", "bmp280_set_config failed with error code: %d\n", bmp280_ret);
        esp_restart();
    }

    bmp280_ret = bmp280_set_power_mode(BMP280_NORMAL_MODE, &bmp280);

    if (bmp280_ret != BMP280_OK)
    {
        ESP_LOGE("measure_task", "bmp280_set_power_mode failed with error code: %d\n", bmp280_ret);
        esp_restart();
    }

    struct aht20_raw_data aht20_raw;

    struct bmp280_uncomp_data bmp280_ucomp_data;

    struct environment_data env_data = {0};

    vTaskDelay(10000 / portTICK_PERIOD_MS);

    for (;;)
    {
        env_data.aht20_valid = false;
        env_data.bmp280_temp_valid = false;
        env_data.bmp280_press_valid = false;
        env_data.dew_point_available = false;

        aht20_ret = aht20_get_measurement(&aht20, &aht20_raw);
        bmp280_ret = bmp280_get_uncomp_data(&bmp280_ucomp_data, &bmp280);

        if (aht20_ret == AHT20_OK)
        {
            if ((aht20_ret = aht20_convert_raw(&aht20_raw, &env_data.aht20_humi, &env_data.aht20_temp)) == AHT20_OK)
            {
                env_data.aht20_valid = true;
                if (calculate_dew_point(env_data.aht20_temp, env_data.aht20_humi, &env_data.dew_point) == ESP_OK)
                {
                    env_data.dew_point_available = true;
                    ESP_LOGI("measure_task", "aht20 temp: %.2f °C, aht20 humi: %.2f %%RH, dew point: %.2f °C", env_data.aht20_temp, env_data.aht20_humi, env_data.dew_point);
                }
                else
                {
                    ESP_LOGE("measure_task", "Failed to calculate dew point");
                }
            }
            else
            {
                ESP_LOGE("measure_task", "Failed to convert AHT20 raw data, error: %d", aht20_ret);
            }
        }
        else
        {
            ESP_LOGE("measure_task", "Failed to get AHT20 measurement, error: %d", aht20_ret);
        }

        if (bmp280_ret == BMP280_OK)
        {
            if ((bmp280_ret = bmp280_get_comp_temp_double(&env_data.bmp280_temp, bmp280_ucomp_data.uncomp_temp, &bmp280)) == BMP280_OK)
            {
                env_data.bmp280_temp_valid = true;
                ESP_LOGI("measure_task", "bmp280 temp: %.2f °C", env_data.bmp280_temp);

                if ((bmp280_ret = bmp280_get_comp_pres_double(&env_data.bmp280_press, bmp280_ucomp_data.uncomp_press, &bmp280)) == BMP280_OK)
                {
                    env_data.bmp280_press_valid = true;
                    ESP_LOGI("measure_task", "bmp280 press: %.2f hPa\n", env_data.bmp280_press / 100.0);
                }
                else
                {
                    ESP_LOGE("measure_task", "Failed to convert uncomp pressure data, error: %d", bmp280_ret);
                }
            }
            else
            {
                ESP_LOGE("measure_task", "Failed to convert uncomp temperature data, error: %d", bmp280_ret);
            }
        }
        else
        {
            ESP_LOGE("measure_task", "Failed to get BMP280 measurement, error: %d", bmp280_ret);
        }

        if (xQueueSend(env_dq, &env_data, 0) != pdTRUE)
        {
            ESP_LOGW("measure_task", "Failed to send environment data to queue, queue might be full. Overwriting oldest data.");    
            struct environment_data dummy;
            xQueueReceive(env_dq, &dummy, 0);
            xQueueSend(env_dq, &env_data, 0);
        }

        vTaskDelay(5000 / portTICK_PERIOD_MS);
    }
}