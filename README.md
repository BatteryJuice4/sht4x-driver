# sht4x-driver

A small, MCU-independent C driver for the **Sensirion SHT4x** humidity and temperature
sensors (SHT40, SHT41, SHT43, SHT45) on I²C. Written from the SHT4x datasheet
(Version 6.4, November 2023).

- **No platform code.** You give it one I²C callback and a microsecond delay; the same
  code runs on a PC (the unit test) and any microcontroller.
- **Blocking or not:** `sht4x_measure()` waits for the result; `sht4x_start()` +
  `sht4x_fetch()` let a program with a user interface use a timer instead.
- Results in milli-units (21500 = 21.5 °C, 45250 = 45.25 %RH), humidity clipped to
  0–100 % as the datasheet advises. CRC-checked. Serial number and soft reset.
- No allocation, C11, MIT licence.

## Status

> ⚠️ **Untested on real hardware.** Checked against a fake sensor written from the
> datasheet (and the test was itself checked by breaking the driver on purpose).

**Not included:** the heater commands (Table 8; easy to add with `sht4x_start`-style
code).

## Using it

```c
#include "sht4x.h"

static const sht4x_bus_t bus = {NULL, my_i2c_xfer, my_delay_us};
static sht4x_t sht = {&bus, SHT4X_ADDR_A};

int32_t t, rh;
if (sht4x_measure(&sht, SHT4X_HIGH, &t, &rh) == SHT4X_OK) {
    printf("%ld.%03ld C, %ld.%03ld %%RH\n", t / 1000, labs(t % 1000), rh / 1000, rh % 1000);
}
```

`my_i2c_xfer(ctx, addr, tx, ntx, rx, nrx)` does one transaction: write `tx` if `ntx > 0`,
read into `rx` if `nrx > 0`, then STOP; return 0, or negative on a NACK.

## Building and testing

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build
```

Used by [Almanac](https://github.com/BatteryJuice4/Almanac), a handheld PDA.
