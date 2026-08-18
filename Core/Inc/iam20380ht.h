#ifndef IAM20380HT_H
#define IAM20380HT_H

#include "main.h"
#include <stdint.h>

/* ============================================================
 * IAM-20380HT REGISTER MAP
 * ============================================================ */
#define IAM_REG_SELF_TEST_X       0x00U
#define IAM_REG_SELF_TEST_Y       0x01U
#define IAM_REG_SELF_TEST_Z       0x02U
#define IAM_REG_SMPLRT_DIV        0x19U
#define IAM_REG_CONFIG            0x1AU
#define IAM_REG_GYRO_CONFIG       0x1BU
#define IAM_REG_INT_STATUS        0x3AU
#define IAM_REG_TEMP_H            0x41U
#define IAM_REG_TEMP_L            0x42U
#define IAM_REG_GYRO_XOUT_H       0x43U
#define IAM_REG_GYRO_XOUT_L       0x44U
#define IAM_REG_GYRO_YOUT_H       0x45U
#define IAM_REG_GYRO_YOUT_L       0x46U
#define IAM_REG_GYRO_ZOUT_H       0x47U
#define IAM_REG_GYRO_ZOUT_L       0x48U
#define IAM_REG_USER_CTRL         0x6AU
#define IAM_REG_PWR_MGMT_1        0x6BU
#define IAM_REG_PWR_MGMT_2        0x6CU
#define IAM_REG_WHO_AM_I          0x75U

/* ============================================================
 * WHO AM I
 * ============================================================ */
#define IAM_WHO_AM_I_VALUE 0xFDU

/* ============================================================
 * USER CONTROL
 * ============================================================ */
#define IAM_USERCTRL_I2C_IF_DIS   0x10U

/* ============================================================
 * GYRO FULL SCALE
 * ============================================================ */
typedef enum
{
    IAM_GYRO_FS_250DPS = 0,
    IAM_GYRO_FS_500DPS,
    IAM_GYRO_FS_1000DPS,
    IAM_GYRO_FS_2000DPS
} IAM_GyroFullScale_t;

/* ============================================================
 * RAW GYRO DATA
 * ============================================================ */
typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} IAM_GyroRaw_t;

/* ============================================================
 * GYRO DATA IN DEG/SEC
 * ============================================================ */
typedef struct
{
    float x;
    float y;
    float z;
} IAM_GyroDPS_t;

/* ============================================================
 * IAM-20380HT DEVICE
 *
 * IMPORTANT:
 * Do NOT name these members CS_Pin / CS_Port because
 * STM32CubeMX normally generates macros with those names.
 * ============================================================ */
typedef struct
{
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    IAM_GyroFullScale_t full_scale;
    float sensitivity;
} IAM20380HT_t;

/* ============================================================
 * FUNCTIONS
 * ============================================================ */
HAL_StatusTypeDef IAM20380HT_Init(
        IAM20380HT_t *dev);

HAL_StatusTypeDef IAM20380HT_WriteReg(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t data);

HAL_StatusTypeDef IAM20380HT_ReadReg(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t *data);

HAL_StatusTypeDef IAM20380HT_ReadRegs(
        IAM20380HT_t *dev,
        uint8_t reg,
        uint8_t *data,
        uint16_t len);

HAL_StatusTypeDef IAM20380HT_ReadWhoAmI(
        IAM20380HT_t *dev,
        uint8_t *whoami);

HAL_StatusTypeDef IAM20380HT_SetFullScale(
        IAM20380HT_t *dev,
        IAM_GyroFullScale_t fs);

HAL_StatusTypeDef IAM20380HT_ReadRaw(
        IAM20380HT_t *dev,
        IAM_GyroRaw_t *gyro);

HAL_StatusTypeDef IAM20380HT_ReadDPS(
        IAM20380HT_t *dev,
        IAM_GyroDPS_t *gyro);

HAL_StatusTypeDef IAM20380HT_ReadTemperature(
        IAM20380HT_t *dev,
        float *temperature);

uint8_t IAM20380HT_DataReady(
        IAM20380HT_t *dev);

#endif /* IAM20380HT_H */
