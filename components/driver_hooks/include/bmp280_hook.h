#ifndef BMP280_HOOK_H
#define BMP280_HOOK_H

#include <stdint.h>
#include "bmp280.h"

int8_t i2c_bmp280_reg_write(uint8_t i2c_addr, uint8_t reg_addr, uint8_t *reg_data, uint16_t length);
int8_t i2c_bmp280_reg_read(uint8_t i2c_addr, uint8_t reg_addr, uint8_t *reg_data, uint16_t length);
void delay_bmp280_ms(uint32_t period_ms);

#endif // BMP280_HOOK_H