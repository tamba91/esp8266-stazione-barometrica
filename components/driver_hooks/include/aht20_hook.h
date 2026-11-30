#ifndef AHT20_HOOK_H
#define AHT20_HOOK_H

#include <stdint.h>
#include "aht20.h"

struct i2c_aht20_hook_intf
{
    uint8_t addr;
    uint8_t port;
};

AHT20_INTF_RET_TYPE i2c_aht20_write(const uint8_t *wbuf, uint32_t len, const struct i2c_aht20_hook_intf *intf_ptr);
AHT20_INTF_RET_TYPE i2c_aht20_read(uint8_t *rbuf, uint32_t len, const struct i2c_aht20_hook_intf *intf_ptr);
void delay_aht20_ms(uint32_t ms, void *intf_ptr);

#endif // AHT20_HOOK_H