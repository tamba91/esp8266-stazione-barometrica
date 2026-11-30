#ifndef MEASURE_TASK_H
#define MEASURE_TASK_H
#include <stdbool.h>

struct environment_data
{
    bool aht20_valid;
    bool bmp280_temp_valid;
    bool bmp280_press_valid;
    float aht20_temp;
    float aht20_humi;
    double bmp280_press;
    double bmp280_temp;
    bool dew_point_available;
    float dew_point;
};

void measure_task(void *pvParameters);

#endif