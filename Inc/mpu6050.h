#ifndef MPU6050_H
#define MPU6050_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

#define MPU_ADDR            (0x68U << 1)

#define MPU_R_SMPLRT_DIV    0x19U
#define MPU_R_CONFIG        0x1AU
#define MPU_R_GYRO_CFG      0x1BU
#define MPU_R_ACCEL_CFG     0x1CU
#define MPU_R_ACCEL_XOUT_H  0x3BU
#define MPU_R_PWR_MGMT_1    0x6BU
#define MPU_R_WHO_AM_I      0x75U

typedef struct {
    int16_t ax, ay, az;
    int16_t gx, gy, gz;
} MPU6050_Data_t;

typedef enum { MPU_OK = 0, MPU_ERR = 1 } MPU_Status_t;

MPU_Status_t MPU6050_Init(I2C_HandleTypeDef *hi2c);
MPU_Status_t MPU6050_ReadAll(I2C_HandleTypeDef *hi2c, MPU6050_Data_t *out);

#endif
