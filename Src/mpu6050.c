#include "mpu6050.h"

#define I2C_TIMEOUT_MS  5U

static MPU_Status_t mpu_wr(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    return (HAL_I2C_Master_Transmit(hi2c, MPU_ADDR, buf, 2, I2C_TIMEOUT_MS) == HAL_OK)
           ? MPU_OK : MPU_ERR;
}

static MPU_Status_t mpu_rd(I2C_HandleTypeDef *hi2c, uint8_t reg,
                            uint8_t *buf, uint16_t len)
{
    return (HAL_I2C_Mem_Read(hi2c, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                             buf, len, I2C_TIMEOUT_MS) == HAL_OK)
           ? MPU_OK : MPU_ERR;
}

MPU_Status_t MPU6050_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t id = 0;

    if (mpu_wr(hi2c, MPU_R_PWR_MGMT_1, 0x00U) != MPU_OK) return MPU_ERR;
    HAL_Delay(10);

    if (mpu_rd(hi2c, MPU_R_WHO_AM_I, &id, 1) != MPU_OK) return MPU_ERR;
    if (id != 0x68U) return MPU_ERR;

    if (mpu_wr(hi2c, MPU_R_CONFIG,      0x03U) != MPU_OK) return MPU_ERR;
    if (mpu_wr(hi2c, MPU_R_SMPLRT_DIV,  0x00U) != MPU_OK) return MPU_ERR;
    if (mpu_wr(hi2c, MPU_R_GYRO_CFG,    0x00U) != MPU_OK) return MPU_ERR;
    if (mpu_wr(hi2c, MPU_R_ACCEL_CFG,   0x00U) != MPU_OK) return MPU_ERR;

    return MPU_OK;
}

MPU_Status_t MPU6050_ReadAll(I2C_HandleTypeDef *hi2c, MPU6050_Data_t *out)
{
    uint8_t buf[14];

    if (mpu_rd(hi2c, MPU_R_ACCEL_XOUT_H, buf, 14) != MPU_OK) return MPU_ERR;

    out->ax = (int16_t)((uint16_t)buf[0]  << 8 | buf[1]);
    out->ay = (int16_t)((uint16_t)buf[2]  << 8 | buf[3]);
    out->az = (int16_t)((uint16_t)buf[4]  << 8 | buf[5]);
    out->gx = (int16_t)((uint16_t)buf[8]  << 8 | buf[9]);
    out->gy = (int16_t)((uint16_t)buf[10] << 8 | buf[11]);
    out->gz = (int16_t)((uint16_t)buf[12] << 8 | buf[13]);

    return MPU_OK;
}
