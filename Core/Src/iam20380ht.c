#include "iam20380ht.h"


/* ============================================================
 * GET GYRO SENSITIVITY
 * ============================================================ */

static float IAM20380HT_GetSensitivity(
        IAM_GyroFullScale_t fs)
{
    switch (fs)
    {
        case IAM_GYRO_FS_250DPS:
            return 131.0f;

        case IAM_GYRO_FS_500DPS:
            return 65.5f;

        case IAM_GYRO_FS_1000DPS:
            return 32.8f;

        case IAM_GYRO_FS_2000DPS:
            return 16.4f;

        default:
            return 131.0f;
    }
}


/* ============================================================
 * CS LOW
 * ============================================================ */

static void IAM20380HT_CS_Low(
        IAM20380HT_t *dev)
{
    HAL_GPIO_WritePin(
        dev->cs_port,
        dev->cs_pin,
        GPIO_PIN_RESET);
}


/* ============================================================
 * CS HIGH
 * ============================================================ */

static void IAM20380HT_CS_High(
        IAM20380HT_t *dev)
{
    HAL_GPIO_WritePin(
        dev->cs_port,
        dev->cs_pin,
        GPIO_PIN_SET);
}


/* ============================================================
 * WRITE REGISTER
 *
 * SPI:
 *
 * Bit 7 = 0 -> WRITE
 * Bits 6:0 = register address
 *
 * Then one data byte.
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_WriteReg(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t data)
{
    HAL_StatusTypeDef status;

    uint8_t tx[2];


    tx[0] = reg & 0x7FU;
    tx[1] = data;


    IAM20380HT_CS_Low(dev);


    status = HAL_SPI_Transmit(
                dev->hspi,
                tx,
                2U,
                100U);


    IAM20380HT_CS_High(dev);


    return status;
}


/* ============================================================
 * READ ONE REGISTER
 *
 * Bit 7 = 1 -> READ
 *
 * FIX (previous bug):
 * The address byte (reg | 0x80) was being overwritten with
 * 0x00 before it was ever transmitted, so every "read" was
 * actually sending 0x00,0x00 on the bus (a write to
 * SELF_TEST_X) instead of addressing the requested register.
 *
 * Correct sequence:
 *   1) Clock out (reg | 0x80) -> discard the byte shifted in.
 *   2) Clock out a dummy 0x00 -> capture the real register value.
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadReg(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t *data)
{
    HAL_StatusTypeDef status;

    uint8_t tx;
    uint8_t rx_dummy;


    if (data == NULL)
    {
        return HAL_ERROR;
    }


    tx = reg | 0x80U;


    IAM20380HT_CS_Low(dev);


    /*
     * Send register address (read bit set).
     *
     * The byte received during address transmission is
     * meaningless and must be discarded, NOT stored into
     * *data.
     */

    status = HAL_SPI_TransmitReceive(
                dev->hspi,
                &tx,
                &rx_dummy,
                1U,
                100U);

    if (status != HAL_OK)
    {
        IAM20380HT_CS_High(dev);
        return status;
    }


    /*
     * Clock the actual register data out.
     */

    tx = 0x00U;

    status = HAL_SPI_TransmitReceive(
                dev->hspi,
                &tx,
                data,
                1U,
                100U);


    IAM20380HT_CS_High(dev);


    return status;
}


/* ============================================================
 * READ MULTIPLE REGISTERS
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadRegs(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t *data,
        uint16_t len)
{
    HAL_StatusTypeDef status;

    uint8_t tx;


    if ((data == NULL) || (len == 0U))
    {
        return HAL_ERROR;
    }


    tx = reg | 0x80U;


    IAM20380HT_CS_Low(dev);


    /*
     * Send register address.
     */

    status = HAL_SPI_Transmit(
                dev->hspi,
                &tx,
                1U,
                100U);

    if (status != HAL_OK)
    {
        IAM20380HT_CS_High(dev);
        return status;
    }


    /*
     * Read requested number of bytes.
     */

    status = HAL_SPI_Receive(
                dev->hspi,
                data,
                len,
                100U);


    IAM20380HT_CS_High(dev);


    return status;
}


/* ============================================================
 * READ WHO AM I
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadWhoAmI(
        IAM20380HT_t *dev,
        uint8_t *whoami)
{
    return IAM20380HT_ReadReg(
                dev,
                IAM_REG_WHO_AM_I,
                whoami);
}


/* ============================================================
 * SET FULL SCALE
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_SetFullScale(
        IAM20380HT_t *dev,
        IAM_GyroFullScale_t fs)
{
    uint8_t value;


    /*
     * GYRO_CONFIG
     *
     * FS_SEL[1:0] = bits 4:3
     */

    value = ((uint8_t)fs << 3);


    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_GYRO_CONFIG,
            value) != HAL_OK)
    {
        return HAL_ERROR;
    }


    dev->full_scale = fs;

    dev->sensitivity =
        IAM20380HT_GetSensitivity(fs);


    return HAL_OK;
}


/* ============================================================
 * INITIALIZE SENSOR
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_Init(
        IAM20380HT_t *dev)
{
    uint8_t whoami;


    if (dev == NULL)
    {
        return HAL_ERROR;
    }


    /* CS must be HIGH while idle */

    IAM20380HT_CS_High(dev);


    /*
     * Allow sensor to start.
     */

    HAL_Delay(100);


    /* ========================================================
     * READ WHO AM I
     * ======================================================== */

    if (IAM20380HT_ReadWhoAmI(
            dev,
            &whoami) != HAL_OK)
    {
        return HAL_ERROR;
    }


    if (whoami != IAM_WHO_AM_I_VALUE)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * SENSOR RESET
     *
     * PWR_MGMT_1 bit 7 = DEVICE_RESET
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_PWR_MGMT_1,
            0x80U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    HAL_Delay(100);


    /* ========================================================
     * WAKE SENSOR
     *
     * CLKSEL = 1
     * SLEEP = 0
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_PWR_MGMT_1,
            0x01U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * DISABLE I2C INTERFACE
     *
     * USER_CTRL bit 4 = I2C_IF_DIS
     *
     * IMPORTANT:
     * This is AFTER reset.
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_USER_CTRL,
            IAM_USERCTRL_I2C_IF_DIS) != HAL_OK)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * ENABLE X/Y/Z GYRO
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_PWR_MGMT_2,
            0x00U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * SAMPLE RATE
     *
     * SMPLRT_DIV = 9
     *
     * Approximately 100 Hz with 1 kHz gyro base rate.
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_SMPLRT_DIV,
            9U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * DIGITAL LOW PASS FILTER
     * ======================================================== */

    if (IAM20380HT_WriteReg(
            dev,
            IAM_REG_CONFIG,
            0x03U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    /* ========================================================
     * GYRO RANGE
     *
     * Default = +/-250 dps
     * ======================================================== */

    if (IAM20380HT_SetFullScale(
            dev,
            IAM_GYRO_FS_250DPS) != HAL_OK)
    {
        return HAL_ERROR;
    }


    return HAL_OK;
}


/* ============================================================
 * READ RAW GYRO
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadRaw(
        IAM20380HT_t *dev,
        IAM_GyroRaw_t *gyro)
{
    uint8_t buffer[6];

    HAL_StatusTypeDef status;


    if ((dev == NULL) || (gyro == NULL))
    {
        return HAL_ERROR;
    }


    status = IAM20380HT_ReadRegs(
                dev,
                IAM_REG_GYRO_XOUT_H,
                buffer,
                6U);


    if (status != HAL_OK)
    {
        return status;
    }


    /* X axis */

    gyro->x =
        (int16_t)(
            ((uint16_t)buffer[0] << 8) |
            buffer[1]
        );


    /* Y axis */

    gyro->y =
        (int16_t)(
            ((uint16_t)buffer[2] << 8) |
            buffer[3]
        );


    /* Z axis */

    gyro->z =
        (int16_t)(
            ((uint16_t)buffer[4] << 8) |
            buffer[5]
        );


    return HAL_OK;
}


/* ============================================================
 * READ GYRO IN DEG/SECOND
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadDPS(
        IAM20380HT_t *dev,
        IAM_GyroDPS_t *gyro)
{
    IAM_GyroRaw_t raw;

    HAL_StatusTypeDef status;


    if ((dev == NULL) || (gyro == NULL))
    {
        return HAL_ERROR;
    }


    status = IAM20380HT_ReadRaw(
                dev,
                &raw);


    if (status != HAL_OK)
    {
        return status;
    }


    gyro->x =
        (float)raw.x /
        dev->sensitivity;


    gyro->y =
        (float)raw.y /
        dev->sensitivity;


    gyro->z =
        (float)raw.z /
        dev->sensitivity;


    return HAL_OK;
}


/* ============================================================
 * READ TEMPERATURE
 * ============================================================ */

HAL_StatusTypeDef IAM20380HT_ReadTemperature(
        IAM20380HT_t *dev,
        float *temperature)
{
    uint8_t buffer[2];

    int16_t raw_temp;


    if ((dev == NULL) || (temperature == NULL))
    {
        return HAL_ERROR;
    }


    if (IAM20380HT_ReadRegs(
            dev,
            IAM_REG_TEMP_H,
            buffer,
            2U) != HAL_OK)
    {
        return HAL_ERROR;
    }


    raw_temp =
        (int16_t)(
            ((uint16_t)buffer[0] << 8) |
            buffer[1]
        );


    /*
     * Temperature conversion.
     *
     * Use the exact datasheet/calibration equation for
     * production temperature measurements.
     */

    *temperature =
        ((float)raw_temp / 326.8f) + 25.0f;


    return HAL_OK;
}


/* ============================================================
 * DATA READY
 * ============================================================ */

uint8_t IAM20380HT_DataReady(
        IAM20380HT_t *dev)
{
    uint8_t status;


    if (dev == NULL)
    {
        return 0U;
    }


    if (IAM20380HT_ReadReg(
            dev,
            IAM_REG_INT_STATUS,
            &status) != HAL_OK)
    {
        return 0U;
    }


    if ((status & 0x01U) != 0U)
    {
        return 1U;
    }


    return 0U;
}
