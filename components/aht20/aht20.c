#include "aht20.h"
#include <stddef.h>
#include <string.h>

static uint8_t crc8 (const uint8_t *data, uint32_t len);

aht20_err_t aht20_init(struct aht20_dev *ctx)
{

    if (ctx == NULL || ctx->read == NULL || ctx->write == NULL || ctx->delay_ms == NULL)
        return AHT20_E_NULL_PTR;

    ctx->calibrated = 0;
    const uint8_t cmd = AHT20_CMD_STATUS_GET;
    uint8_t status = 0;

    ctx->intf_rslt = ctx->write(
        &cmd,
        sizeof(cmd),
        ctx->intf_ptr);

    if (ctx->intf_rslt != AHT20_INTF_RET_SUCCESS)
    {
        ctx->delay_ms(AHT20_PWR_ON_DELAY_MS, ctx->intf_ptr);

        ctx->intf_rslt = ctx->write(
            &cmd,
            sizeof(cmd),
            ctx->intf_ptr);

        if (ctx->intf_rslt != AHT20_INTF_RET_SUCCESS)
            return AHT20_E_COMM_FAIL;
    }

    ctx->intf_rslt = ctx->read(
        &status,
        sizeof(status),
        ctx->intf_ptr);

    if (ctx->intf_rslt != AHT20_INTF_RET_SUCCESS)
        return AHT20_E_COMM_FAIL;

    if ((status & AHT20_STATUS_RDY_MSK) != AHT20_STATUS_RDY_MSK)
    {
        ctx->delay_ms(AHT20_PWR_ON_DELAY_MS, ctx->intf_ptr);

        ctx->intf_rslt = ctx->write(
            &cmd,
            sizeof(cmd),
            ctx->intf_ptr);

        if (ctx->intf_rslt != AHT20_INTF_RET_SUCCESS)
            return AHT20_E_COMM_FAIL;

        ctx->intf_rslt = ctx->read(
            &status,
            sizeof(status),
            ctx->intf_ptr);

        if (ctx->intf_rslt != AHT20_INTF_RET_SUCCESS)
            return AHT20_E_COMM_FAIL;

        if ((status & AHT20_STATUS_RDY_MSK) != AHT20_STATUS_RDY_MSK)
            return AHT20_E_INIT_FAIL;
    }

    ctx->calibrated = 1;

    ctx->delay_ms(AHT20_AFT_INIT_DELAY_MS, ctx->intf_ptr);

    return AHT20_OK;
}

aht20_err_t aht20_get_measurement(struct aht20_dev *dev, struct aht20_raw_data *raw)
{
    if (dev == NULL || raw == NULL)
        return AHT20_E_NULL_PTR;

    if (dev->calibrated == 0)
        return AHT20_E_INIT_FAIL;

    const uint8_t cmd[3] = {
        AHT20_CMD_TRIG_MEAS,
        AHT20_CMD_TRIG_MEAS_PARAM1,
        AHT20_CMD_TRIG_MEAS_PARAM2};

    dev->intf_rslt = dev->write(
        cmd,
        sizeof(cmd),
        dev->intf_ptr);

    if (dev->intf_rslt != AHT20_INTF_RET_SUCCESS)
        return AHT20_E_COMM_FAIL;

    dev->delay_ms(AHT20_MEAS_DELAY_MS, dev->intf_ptr);

    uint8_t rbuf[7];
    memset(rbuf, 0, sizeof(rbuf));

    dev->intf_rslt = dev->read(
        rbuf,
        sizeof(rbuf),
        dev->intf_ptr);

    if (dev->intf_rslt != AHT20_INTF_RET_SUCCESS)
        return AHT20_E_COMM_FAIL;

    if (rbuf[0] & AHT20_STATUS_BSY_MSK)
    {
        dev->delay_ms(2 * AHT20_AFT_INIT_DELAY_MS, dev->intf_ptr);
        memset(rbuf, 0, sizeof(rbuf));

        dev->intf_rslt = dev->write(
            cmd,
            sizeof(cmd),
            dev->intf_ptr);

        if (dev->intf_rslt != AHT20_INTF_RET_SUCCESS)
            return AHT20_E_COMM_FAIL;

        dev->intf_rslt = dev->read(
            rbuf,
            sizeof(rbuf),
            dev->intf_ptr);

        if (dev->intf_rslt != AHT20_INTF_RET_SUCCESS)
            return AHT20_E_COMM_FAIL;

        if (rbuf[0] & AHT20_STATUS_BSY_MSK)
            return AHT20_E_TIMEOUT;
    }

    if ((rbuf[0] & AHT20_STATUS_RDY_MSK) != AHT20_STATUS_RDY_MSK)
        return AHT20_E_INIT_FAIL;

    raw->humidity = (rbuf[1] << 12) | (rbuf[2] << 4) | (rbuf[3] >> 4);
    raw->temperature = ((rbuf[3] & 0x0F) << 16) | (rbuf[4] << 8) | rbuf[5];

    if(crc8(rbuf, 6) != rbuf[6])
        return AHT20_E_CRC;

    raw->humidity &= 0xFFFFF;
    raw->temperature &= 0xFFFFF;

    return AHT20_OK;
}

aht20_err_t aht20_convert_raw(const struct aht20_raw_data *raw, float *humidity_rh, float *temperature_c)
{
    if (raw == NULL || temperature_c == NULL || humidity_rh == NULL)
        return AHT20_E_NULL_PTR;

    *humidity_rh = ((float)(raw->humidity) * 100.0f) / 1048576.0f;
    *temperature_c = (((float)(raw->temperature) * 200.0f) / 1048576.0f) - 50.0f;

    return AHT20_OK;
}

static uint8_t crc8 (const uint8_t *data, uint32_t len)
{
    uint8_t crc = 0xFF;
    for (uint32_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x31;
            else
                crc <<= 1;
        }
    }
    return crc;
}
