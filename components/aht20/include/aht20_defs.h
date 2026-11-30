#ifndef AHT20_DEFS_H
#define AHT20_DEFS_H

#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* Interface return type (bus-level)                                         */
/* ------------------------------------------------------------------------- */

/**
 * @brief Type returned by low-level bus interface functions
 *
 * This type is used for functions that perform I2C/SPI reads or writes.
 */
#define AHT20_INTF_RET_TYPE int8_t

/** @brief Success code returned by bus interface functions */
#define AHT20_INTF_RET_SUCCESS 0

/* ------------------------------------------------------------------------- */
/* API error codes (driver-level)                                            */
/* ------------------------------------------------------------------------- */

/**
 * @brief Error codes returned by AHT20 driver functions
 */
typedef enum
{
    AHT20_OK = 0,           /**< Operation successful */
    AHT20_E_NULL_PTR = -1,  /**< Null pointer passed to function */
    AHT20_E_COMM_FAIL = -2, /**< Communication failure (I2C/SPI) */
    AHT20_E_INIT_FAIL = -3, /**< Device initialization failed */
    AHT20_E_CRC = -4,      /**< CRC check failed */
    AHT20_E_TIMEOUT = -5    /**< Operation timed out */
} aht20_err_t;

/* ------------------------------------------------------------------------- */
/* Device constants                                                          */
/* ------------------------------------------------------------------------- */

/** @brief 7-bit I2C address of AHT20 */
#define AHT20_I2C_ADDR 0x38

/* Commands */
#define AHT20_CMD_TRIG_MEAS 0xAC        /**< Command to trigger measurement */
#define AHT20_CMD_TRIG_MEAS_PARAM1 0x33 /**< Parameter 1 for trigger command */
#define AHT20_CMD_TRIG_MEAS_PARAM2 0x00 /**< Parameter 2 for trigger command */
#define AHT20_CMD_STATUS_GET 0x71       /**< Command to read status register */

/* Status register masks */
#define AHT20_STATUS_BSY_MSK 0x80 /**< Busy flag mask */
#define AHT20_STATUS_RDY_MSK 0x18 /**< Ready flag mask */

/* Timing */
#define AHT20_PWR_ON_DELAY_MS 100U  /**< Typical measurement delay in ms */
#define AHT20_AFT_INIT_DELAY_MS 10U /**< Typical measurement delay in ms */
#define AHT20_MEAS_DELAY_MS 80U     /**< Typical measurement delay in ms */

/* ------------------------------------------------------------------------- */
/* Function pointer types                                                     */
/* ------------------------------------------------------------------------- */

/**
 * @brief Pointer to low-level read function
 *
 * @param[out] rbuf      Buffer to store read data
 * @param[in]  len       Number of bytes to read
 * @param[in]  intf_ptr  User-provided interface pointer
 *
 * @return AHT20_INTF_RET_TYPE Bus-level return code
 */
typedef AHT20_INTF_RET_TYPE (*aht20_read_fptr_t)(
    uint8_t *rbuf,
    uint32_t len,
    const void *intf_ptr);

/**
 * @brief Pointer to low-level write function
 *
 * @param[in] wbuf      Buffer containing data to write
 * @param[in] len       Number of bytes to write
 * @param[in] intf_ptr  User-provided interface pointer
 *
 * @return AHT20_INTF_RET_TYPE Bus-level return code
 */
typedef AHT20_INTF_RET_TYPE (*aht20_write_fptr_t)(
    const uint8_t *wbuf,
    uint32_t len,
    const void *intf_ptr);

/**
 * @brief Pointer to millisecond delay function
 *
 * @param[in] period    Delay in milliseconds
 * @param[in] intf_ptr  User-provided interface pointer
 */
typedef void (*aht20_delay_ms_fptr_t)(uint32_t period, const void *intf_ptr);

/* ------------------------------------------------------------------------- */
/* Data structures                                                           */
/* ------------------------------------------------------------------------- */

/**
 * @brief Raw measurement data from the sensor
 *
 * Temperature and humidity as raw 20-bit values (stored in 32-bit integers)
 */
struct aht20_raw_data
{
    uint32_t temperature; /**< Raw temperature value */
    uint32_t humidity;    /**< Raw humidity value */
};

/**
 * @brief Device structure for AHT20 sensor
 *
 * Contains interface pointers, function pointers, and internal state
 */
struct aht20_dev
{
    /** User-provided interface pointer for low-level functions */
    const void *intf_ptr;

    /** Last result of bus-level read/write operation */
    AHT20_INTF_RET_TYPE intf_rslt;

    /** Pointer to read function */
    aht20_read_fptr_t read;

    /** Pointer to write function */
    aht20_write_fptr_t write;

    /** Pointer to millisecond delay function */
    aht20_delay_ms_fptr_t delay_ms;

    /** Calibration state: 0 = not calibrated, 1 = calibrated */
    uint8_t calibrated;
};

#endif /* AHT20_DEFS_H */
