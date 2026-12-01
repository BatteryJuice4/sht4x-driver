/*
 * sht4x.c — Sensirion SHT4x driver. https://github.com/BatteryJuice4/sht4x-driver — MIT.
 * Section and table numbers refer to the SHT4x datasheet, Version 6.4 (November 2023).
 */
#include "sht4x.h"

uint8_t sht4x_crc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0xFF; /* Section 4.4: polynomial 0x31, init 0xFF, no final XOR */
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (uint8_t)(crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1);
        }
    }
    return crc;
}

static int command(sht4x_t *dev, uint8_t cmd)
{
    return dev->bus->xfer(dev->bus->ctx, dev->addr, &cmd, 1, NULL, 0) < 0 ? SHT4X_E_BUS
                                                                          : SHT4X_OK;
}

/* Reads two CRC-checked 16-bit words. */
static int read_words(sht4x_t *dev, uint16_t *w0, uint16_t *w1)
{
    uint8_t rx[6];
    if (dev->bus->xfer(dev->bus->ctx, dev->addr, NULL, 0, rx, sizeof(rx)) < 0) {
        return SHT4X_E_BUS;
    }
    if (sht4x_crc(rx, 2) != rx[2] || sht4x_crc(rx + 3, 2) != rx[5]) {
        return SHT4X_E_CRC;
    }
    *w0 = (uint16_t)(rx[0] << 8 | rx[1]);
    *w1 = (uint16_t)(rx[3] << 8 | rx[4]);
    return SHT4X_OK;
}

int sht4x_reset(sht4x_t *dev)
{
    int rc = command(dev, SHT4X_CMD_SOFT_RESET);
    if (rc == SHT4X_OK) {
        dev->bus->delay_us(dev->bus->ctx, SHT4X_WAIT_RESET_US);
    }
    return rc;
}

int sht4x_serial(sht4x_t *dev, uint32_t *serial)
{
    int rc = command(dev, SHT4X_CMD_SERIAL);
    if (rc != SHT4X_OK) {
        return rc;
    }
    dev->bus->delay_us(dev->bus->ctx, 1000); /* the datasheet gives no time; 1 ms is ample */
    uint16_t hi, lo;
    rc = read_words(dev, &hi, &lo);
    if (rc == SHT4X_OK) {
        *serial = (uint32_t)hi << 16 | lo;
    }
    return rc;
}

static const uint8_t s_cmd[] = {SHT4X_CMD_MEASURE_HIGH, SHT4X_CMD_MEASURE_MEDIUM,
                                SHT4X_CMD_MEASURE_LOW};
static const unsigned s_wait[] = {SHT4X_WAIT_HIGH_US, SHT4X_WAIT_MEDIUM_US, SHT4X_WAIT_LOW_US};

unsigned sht4x_wait_us(sht4x_precision_t p)
{
    return s_wait[(unsigned)p > SHT4X_LOW ? SHT4X_HIGH : p];
}

int sht4x_start(sht4x_t *dev, sht4x_precision_t p)
{
    return command(dev, s_cmd[(unsigned)p > SHT4X_LOW ? SHT4X_HIGH : p]);
}

int32_t sht4x_temp_mdeg_c(uint16_t raw)
{
    /* T = -45 + 175 * raw / (2^16 - 1) (Section 4.6, equation 2), in milli-degrees,
     * rounded to nearest. */
    return -45000 + (int32_t)(((int64_t)175000 * raw + 32767) / 65535);
}

int32_t sht4x_rh_mpct(uint16_t raw)
{
    /* RH = -6 + 125 * raw / (2^16 - 1) (equation 1), clipped to 0..100 %RH. */
    int32_t rh = -6000 + (int32_t)(((int64_t)125000 * raw + 32767) / 65535);
    return rh < 0 ? 0 : rh > 100000 ? 100000 : rh;
}

int sht4x_fetch(sht4x_t *dev, int32_t *t_mdeg_c, int32_t *rh_mpct)
{
    uint16_t t, rh;
    int rc = read_words(dev, &t, &rh);
    if (rc != SHT4X_OK) {
        return rc;
    }
    if (t_mdeg_c) {
        *t_mdeg_c = sht4x_temp_mdeg_c(t);
    }
    if (rh_mpct) {
        *rh_mpct = sht4x_rh_mpct(rh);
    }
    return SHT4X_OK;
}

int sht4x_measure(sht4x_t *dev, sht4x_precision_t p, int32_t *t_mdeg_c, int32_t *rh_mpct)
{
    int rc = sht4x_start(dev, p);
    if (rc != SHT4X_OK) {
        return rc;
    }
    dev->bus->delay_us(dev->bus->ctx, sht4x_wait_us(p));
    return sht4x_fetch(dev, t_mdeg_c, rh_mpct);
}
