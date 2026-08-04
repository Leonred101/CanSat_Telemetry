#ifndef MPU6050_H
#define MPU6050_H

#include "esp_err.h"
#include <stdint.h>

// Dirección I2C predeterminada (AD0 a GND)
#define MPU6050_I2C_ADDR         0x68

// Registros Principales
#define MPU6050_REG_SMPLRT_DIV   0x19
#define MPU6050_REG_CONFIG       0x1A
#define MPU6050_REG_GYRO_CONFIG  0x1B
#define MPU6050_REG_ACCEL_CONFIG 0x1C
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_WHO_AM_I     0x75

// Estructura de datos crudos (Raw)
typedef struct {
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t temp;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
} mpu6050_raw_data_t;

// Estructura de datos procesados (Unidades físicas)
typedef struct {
    float accel_x_g;    // En fuerzas 'g'
    float accel_y_g;
    float accel_z_g;
    float temp_c;       // En °C
    float gyro_x_dps;   // En °/s
    float gyro_y_dps;
    float gyro_z_dps;
} mpu6050_data_t;

// API Pública
esp_err_t mpu6050_init(void);
esp_err_t mpu6050_read_raw(mpu6050_raw_data_t *raw_data);
esp_err_t mpu6050_read_data(mpu6050_data_t *data);

#endif // MPU6050_H