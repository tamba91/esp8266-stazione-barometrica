#ifndef AHT20_H
#define AHT20_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "aht20_defs.h"

    /**
     * @brief Initialize the AHT20 device structure
     *
     * This function initializes the AHT20 device and performs
     * the mandatory power-on/status checks required by the datasheet.
     *
     * @param[in,out] dev Pointer to AHT20 device structure
     *
     * @return aht20_err_t Error code:
     *         - AHT20_OK: Success
     *         - AHT20_E_NULL_PTR: dev pointer is NULL
     */
    aht20_err_t aht20_init(struct aht20_dev *dev);

    /**
     * @brief Trigger a measurement and wait for completion (blocking)
     *
     * Convenience function that triggers a measurement and waits
     * for the minimum required delay before reading the results.
     *
     * @note In bare-metal environments, this function blocks for
     *       approximately AHT20_MEASUREMENT_DELAY_MS.
     *       In RTOS environments, the delay function may yield
     *       to other tasks, making this call effectively non-blocking.
     *
     * @param[in]  dev Pointer to AHT20 device structure
     * @param[out] raw Pointer to structure where raw temperature
     *                 and humidity values will be stored
     *
     * @return aht20_err_t Error code
     */
    aht20_err_t aht20_get_measurement(struct aht20_dev *dev,
                                      struct aht20_raw_data *raw);

    /**
     * @brief Convert raw measurement data to human-readable units
     *
     * Converts the raw sensor output to temperature in °C and
     * relative humidity in %RH.
     *
     * @param[in]  raw            Pointer to raw data structure
     * @param[out] temperature_c  Pointer to float where temperature in °C will be stored
     * @param[out] humidity_rh    Pointer to float where relative humidity (%) will be stored
     *
     * @return aht20_err_t Error code:
     *         - AHT20_OK: Conversion successful
     *         - AHT20_E_NULL_PTR: Any pointer is NULL
     */
    aht20_err_t aht20_convert_raw(const struct aht20_raw_data *raw, float *humidity_rh,
                                  float *temperature_c);

#ifdef __cplusplus
}
#endif

#endif /* AHT20_H */
