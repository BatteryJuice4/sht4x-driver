/*
 * sht4x.h — Sensirion SHT4x (SHT40, SHT41, SHT43, SHT45) humidity and temperature sensor,
 * MCU-independent. https://github.com/BatteryJuice4/sht4x-driver — MIT licence.
 *
 * Written from the SHT4x datasheet (Sensirion, Version 6.4, November 2023). The sensor
 * takes one-byte commands (Table 8) on I2C at 0x44, 0x45 or 0x46 (by part number). A
 * measurement is the command, a wait (Table 5: up to 8.3 ms at high repeatability), then a
 * 6-byte read: temperature (2 bytes + CRC) and humidity (2 bytes + CRC). Each pair has a
 * CRC-8 (polynomial 0x31, init 0xFF, Section 4.4). Reading too early gets a NACK.
 *
 * Results are in milli-units (21500 = 21.5 °C, 45250 = 45.25 %RH), from Section 4.6.
 * Humidity is clipped to 0..100 %RH as the datasheet advises.
 *
 * Between measurements the sensor idles at its lowest current by itself: there is nothing
 * to turn off. No allocation, no platform code: you provide an I2C callback and a delay.
 *
 * UNTESTED ON HARDWARE: verified against the datasheet with a host unit test only.
 */
#ifndef SHT4X_H
#define SHT4X_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHT4X_ADDR_A 0x44u /* SHT4x-A... parts (the common one) */
#define SHT4X_ADDR_B 0x45u
#define SHT4X_ADDR_C 0x46u

/* Commands (Table 8). */
#define SHT4X_CMD_MEASURE_HIGH   0xFDu
#define SHT4X_CMD_MEASURE_MEDIUM 0xF6u
#define SHT4X_CMD_MEASURE_LOW    0xE0u
#define SHT4X_CMD_SERIAL         0x89u
#define SHT4X_CMD_SOFT_RESET     0x94u

/* Worst-case waits in microseconds (Table 5). */
#define SHT4X_WAIT_HIGH_US   8300u
#define SHT4X_WAIT_MEDIUM_US 4500u
#define SHT4X_WAIT_LOW_US    1600u
#define SHT4X_WAIT_RESET_US  1000u

typedef enum { SHT4X_HIGH, SHT4X_MEDIUM, SHT4X_LOW } sht4x_precision_t;

enum {
    SHT4X_OK = 0,
    SHT4X_E_BUS = -1, /* the I2C callback failed (no sensor, or a NACK: not ready yet) */
    SHT4X_E_CRC = -2, /* a CRC did not match */
};

typedef struct {
    void *ctx;
    /* One I2C transaction to 7-bit `addr`: write tx[0..ntx) if ntx > 0, then read
     * rx[0..nrx) if nrx > 0, then STOP. The driver uses write-only and read-only
     * transactions. Return 0 on success, negative on a NACK or timeout. */
    int (*xfer)(void *ctx, uint8_t addr, const uint8_t *tx, size_t ntx, uint8_t *rx, size_t nrx);
    /* Wait at least `us` microseconds. Only sht4x_measure() and sht4x_reset() wait. */
    void (*delay_us)(void *ctx, unsigned us);
} sht4x_bus_t;

typedef struct {
    const sht4x_bus_t *bus;
    uint8_t addr; /* SHT4X_ADDR_A, ... */
} sht4x_t;

/* CRC-8 of the datasheet (Section 4.4): CRC(0xBE, 0xEF) = 0x92. */
uint8_t sht4x_crc(const uint8_t *data, size_t len);

/* Soft reset (waits 1 ms). Also a way to check the sensor answers. */
int sht4x_reset(sht4x_t *dev);
/* The sensor's unique 32-bit serial number. */
int sht4x_serial(sht4x_t *dev, uint32_t *serial);

/* Split measurement, for callers that must not block: start, wait at least
 * sht4x_wait_us(p) (with a timer), then fetch. */
int sht4x_start(sht4x_t *dev, sht4x_precision_t p);
unsigned sht4x_wait_us(sht4x_precision_t p);
int sht4x_fetch(sht4x_t *dev, int32_t *t_mdeg_c, int32_t *rh_mpct);

/* Start, wait, fetch in one call. Either output may be NULL. */
int sht4x_measure(sht4x_t *dev, sht4x_precision_t p, int32_t *t_mdeg_c, int32_t *rh_mpct);

/* The conversions of Section 4.6 on raw 16-bit readings. */
int32_t sht4x_temp_mdeg_c(uint16_t raw);
int32_t sht4x_rh_mpct(uint16_t raw); /* clipped to 0..100000 */

#ifdef __cplusplus
}
#endif

#endif
