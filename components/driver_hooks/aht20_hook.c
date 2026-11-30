#include "aht20_hook.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"

AHT20_INTF_RET_TYPE i2c_aht20_write(const uint8_t *wbuf, uint32_t len, const struct i2c_aht20_hook_intf *intf_ptr)
{
    AHT20_INTF_RET_TYPE ret;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (intf_ptr->addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, (uint8_t *)wbuf, len, true);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(intf_ptr->port, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return (AHT20_INTF_RET_TYPE)ret;
}

AHT20_INTF_RET_TYPE i2c_aht20_read(uint8_t *rbuf, uint32_t len, const struct i2c_aht20_hook_intf *intf_ptr)
{
    AHT20_INTF_RET_TYPE ret;

    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (intf_ptr->addr << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd, rbuf, len, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(intf_ptr->port, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);

    return (AHT20_INTF_RET_TYPE)ret;
}

void delay_aht20_ms(uint32_t ms, void *intf_ptr)
{
    (void)intf_ptr;
    
    uint32_t ticks = ms / portTICK_PERIOD_MS;

    if (ticks == 0 && ms > 0)
    {
        ticks = 1;
    }
    
    vTaskDelay(ticks);
}