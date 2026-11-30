#include "bmp280_hook.h"
#include "bmp280.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"

int8_t i2c_bmp280_reg_write(uint8_t i2c_addr, uint8_t reg_addr, uint8_t *reg_data, uint16_t length)
{   
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (i2c_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);
    i2c_master_write(cmd, reg_data, length, true);
    i2c_master_stop(cmd);
    int8_t rslt = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return (rslt == ESP_OK) ? BMP280_OK : BMP280_E_COMM_FAIL;
}

int8_t i2c_bmp280_reg_read(uint8_t i2c_addr, uint8_t reg_addr, uint8_t *reg_data, uint16_t length)
{   
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (i2c_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, reg_addr, true);

    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (i2c_addr << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, reg_data, length, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);

    esp_err_t rslt = i2c_master_cmd_begin(I2C_NUM_0, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return (rslt == ESP_OK) ? BMP280_OK : BMP280_E_COMM_FAIL;
}

void delay_bmp280_ms(uint32_t period_ms)
{   
    period_ms = period_ms < 10 ? 10 : period_ms;
    vTaskDelay(period_ms / portTICK_PERIOD_MS);
}
