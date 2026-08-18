# IAM-20380HT SPI Driver (STM32 HAL)

A lightweight, dependency-free SPI driver for the [TDK InvenSense IAM-20380HT](https://invensense.tdk.com/products/motion-tracking/3-axis/iam-20380ht/) — an automotive-grade, 3-axis MEMS gyroscope — written against the STM32 HAL. Built and validated on an STM32 Nucleo board (SPI1) but portable to any STM32 HAL project.

## Features

- Full register-level SPI read/write (single register and burst)
- Sensor init sequence following the datasheet-recommended power-up flow (soft reset → wake → disable I2C → enable axes → configure sample rate/DLPF → set full scale)
- WHO_AM_I identity check (`0xFD`)
- Raw gyroscope reads (`int16_t` per axis)
- Converted gyroscope reads in degrees/second (`float` per axis)
- Onboard temperature sensor read
- Data-ready polling via `INT_STATUS`
- Runtime-selectable full scale: ±250 / ±500 / ±1000 / ±2000 dps

## Hardware

| | |
|---|---|
| Sensor | IAM-20380HT (3-axis gyroscope, automotive grade2, -40°C to +105°C) |
| Interface | SPI, Mode 0 (CPOL=0, CPHA=0), up to 8 MHz |
| MCU tested on | STM32 (Nucleo), HAL SPI1 |
| WHO_AM_I | `0x75` → expects `0xFD` |

### Wiring

| IAM-20380HT Pin | MCU |
|---|---|
| SPC (SCLK) | SPI SCK |
| SDI (MOSI) | SPI MOSI |
| SDO (MISO) | SPI MISO |
| CS | Any GPIO output (software NSS) |
| VDD / VDDIO | 1.71V–3.6V |
| GND | GND |

CS must idle **HIGH** and is driven low only for the duration of a transaction. `CS` low at power-up selects SPI mode; `CS` high selects I2C mode — this driver assumes SPI mode is already selected in hardware.

## File Layout

```
iam20380ht.h   # Public API, register map, types
iam20380ht.c   # Driver implementation
main.c         # Example usage (STM32CubeMX-generated, USER CODE sections show integration)
```

## Usage

```c
#include "iam20380ht.h"

IAM20380HT_t gyro;

gyro.hspi    = &hspi1;
gyro.cs_port = CS_GPIO_Port;
gyro.cs_pin  = CS_Pin;

if (IAM20380HT_Init(&gyro) != HAL_OK)
{
    /* WHO_AM_I mismatch, or a register write failed */
    Error_Handler();
}

/* Optional: change full scale after init (default is ±250 dps) */
IAM20380HT_SetFullScale(&gyro, IAM_GYRO_FS_2000DPS);

IAM_GyroDPS_t dps;

while (1)
{
    if (IAM20380HT_ReadDPS(&gyro, &dps) == HAL_OK)
    {
        printf("X=%.2f Y=%.2f Z=%.2f dps\r\n", dps.x, dps.y, dps.z);
    }

    HAL_Delay(100);
}
```

## API Reference

| Function | Description |
|---|---|
| `IAM20380HT_Init(dev)` | Resets and configures the sensor. Must be called before any other function. |
| `IAM20380HT_ReadWhoAmI(dev, *whoami)` | Reads register `0x75`. Should return `0xFD`. |
| `IAM20380HT_SetFullScale(dev, fs)` | Sets full-scale range and updates internal sensitivity used by `ReadDPS`. |
| `IAM20380HT_ReadRaw(dev, *gyro)` | Reads raw 16-bit signed gyro counts (X/Y/Z). |
| `IAM20380HT_ReadDPS(dev, *gyro)` | Reads gyro data converted to degrees/second (float). |
| `IAM20380HT_ReadTemperature(dev, *temperature)` | Reads onboard die temperature in °C. |
| `IAM20380HT_DataReady(dev)` | Returns `1` if new sensor data is available, else `0`. |
| `IAM20380HT_WriteReg(dev, reg, data)` | Low-level single-register write. |
| `IAM20380HT_ReadReg(dev, reg, *data)` | Low-level single-register read. |
| `IAM20380HT_ReadRegs(dev, reg, *data, len)` | Low-level burst read starting at `reg`. |

All functions return `HAL_StatusTypeDef` (`HAL_OK` / `HAL_ERROR`) except `DataReady`, which returns `uint8_t`.

## Full-Scale / Sensitivity Table

| `IAM_GyroFullScale_t` | Range | Sensitivity (LSB/dps) |
|---|---|---|
| `IAM_GYRO_FS_250DPS` (default) | ±250 dps | 131.0 |
| `IAM_GYRO_FS_500DPS` | ±500 dps | 65.5 |
| `IAM_GYRO_FS_1000DPS` | ±1000 dps | 32.8 |
| `IAM_GYRO_FS_2000DPS` | ±2000 dps | 16.4 |

## SPI Protocol Notes

- Address byte format: bit 7 = R/W (`1` = read, `0` = write), bits 6:0 = register address.
- Single-register **read**: send `[reg | 0x80]`, discard the byte clocked back during that transfer, then clock a dummy `0x00` byte to receive the actual register value. This two-phase sequence is required — combining it into one transfer (sending the address and immediately reusing that transfer's return byte as the data) reads back the wrong value.
- Burst **read**: send the address byte once, then clock `len` dummy bytes to receive `len` register bytes starting at that address (auto-increment).
- **Write**: send `[reg & 0x7F]` followed by the data byte, in a single transaction.

## `printf` Float Support (STM32CubeIDE)

If you use `IAM20380HT_ReadDPS()` or `IAM20380HT_ReadTemperature()` with `printf("%.2f", ...)` and see blank output where the number should be, newlib-nano's `printf` was built without float support. Fix:

**CubeIDE:** Project Properties → C/C++ Build → Settings → MCU Settings → check **"Use float with printf from newlib-nano (-u _printf_float)"**, then clean-rebuild.

**Makefile/CMake:** add `-u _printf_float` to your linker flags.

## Known Limitations

- FIFO is not implemented (register-by-register polling only).
- Interrupt-driven data-ready (via the `INT` pin/EXTI) is not implemented; `IAM20380HT_DataReady()` polls `INT_STATUS` over SPI instead.
- Gyro offset/user-calibration registers (`XG_OFFS_USR`, etc.) are not exposed by this driver.
- `IAM20380HT_ReadTemperature()` uses the datasheet's typical/untrimmed constants (326.8 LSB/°C, 25°C at 0 offset) — for production accuracy, use per-part calibration if available.

## Reference

TDK InvenSense IAM-20380HT Datasheet (DS-000521, Rev 1.0): https://invensense.tdk.com/wp-content/uploads/2022/11/DS-000521-IAM-20380HT-TYP-v1.0.pdf

## License

Add your project's license here (e.g. MIT, BSD-3-Clause — note the ST-generated `main.c` HAL init code is under STMicroelectronics' BSD 3-Clause license).
