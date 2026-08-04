#include "mpu6050.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MPU6050";

#define I2C_MASTER_NUM        I2C_NUM_0
#define I2C_MASTER_SDA_IO     21    // GPIO 21 para SDA
#define I2C_MASTER_SCL_IO     22    // GPIO 22 para SCL
#define I2C_MASTER_FREQ_HZ    400000
#define I2C_MASTER_TIMEOUT_MS 1000

// Factores de escala para ±2g y ±250 °/s
#define ACCEL_SENSITIVITY_2G  16384.0f
#define GYRO_SENSITIVITY_250  131.0f

// Variables privadas de calibración (encapsuladas con static)
static float gyro_bias_x = 0.0f;
static float gyro_bias_y = 0.0f;
static float gyro_bias_z = 0.0f;

// Encapsulamiento privado de funciones I2C
static esp_err_t i2c_write_register(uint8_t reg_addr, uint8_t data) {
    uint8_t write_buf[2] = {reg_addr, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, MPU6050_I2C_ADDR, 
                                      write_buf, sizeof(write_buf), 
                                      pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
}

static esp_err_t i2c_read_registers(uint8_t start_reg, uint8_t *buffer, size_t length) {
    return i2c_master_write_read_device(I2C_MASTER_NUM, MPU6050_I2C_ADDR,
                                         &start_reg, 1,
                                         buffer, length,
                                         pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
}

// Rutina interna de calibración de offsets del giroscopio
static esp_err_t mpu6050_calibrate_gyro(void) {
    ESP_LOGI(TAG, "Iniciando calibracion de giroscopio. Mantenga el sensor inmovil...");
    
    const int samples = 200;
    float sum_x = 0.0f, sum_y = 0.0f, sum_z = 0.0f;
    mpu6050_raw_data_t raw;

    for (int i = 0; i < samples; i++) {
        if (mpu6050_read_raw(&raw) == ESP_OK) {
            sum_x += (float)raw.gyro_x / GYRO_SENSITIVITY_250;
            sum_y += (float)raw.gyro_y / GYRO_SENSITIVITY_250;
            sum_z += (float)raw.gyro_z / GYRO_SENSITIVITY_250;
        }
        vTaskDelay(pdMS_TO_TICKS(5)); // Muestreo cada 5 ms
    }

    gyro_bias_x = sum_x / (float)samples;
    gyro_bias_y = sum_y / (float)samples;
    gyro_bias_z = sum_z / (float)samples;

    ESP_LOGI(TAG, "Calibracion completada. Offsets [°/s] -> X: %.2f | Y: %.2f | Z: %.2f", 
             gyro_bias_x, gyro_bias_y, gyro_bias_z);

    return ESP_OK;
}

esp_err_t mpu6050_init(void) {
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;

    err = i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
    if (err != ESP_OK) return err;

    // 1. Validar presencia del sensor vía WHO_AM_I
    uint8_t who_am_i = 0;
    err = i2c_read_registers(MPU6050_REG_WHO_AM_I, &who_am_i, 1);
    if (err != ESP_OK || (who_am_i != 0x68 && who_am_i != 0x70)) {
        ESP_LOGE(TAG, "No se encontró MPU6050. WHO_AM_I retornó: 0x%02X", who_am_i);
        return ESP_FAIL;
    }

    // 2. Sacar del modo SLEEP y activar el oscilador PLL con el eje X del giroscopio (0x01)
    err = i2c_write_register(MPU6050_REG_PWR_MGMT_1, 0x01);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Fallo al despertar el sensor del modo SLEEP");
        return err;
    }

    // 3. Configurar Filtro Pasa-Bajas Digital (DLPF) a 42 Hz (Escribir 0x03 en MPU6050_REG_CONFIG)
    err = i2c_write_register(MPU6050_REG_CONFIG, 0x03);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Fallo al configurar el filtro DLPF");
        return err;
    }

    ESP_LOGI(TAG, "MPU6050 despierto y DLPF configurado a 42 Hz (WHO_AM_I = 0x%02X)", who_am_i);

    // 4. Pequeña pausa para que el oscilador y el filtro hardware se estabilicen antes de medir
    vTaskDelay(pdMS_TO_TICKS(100));

    // 5. Ejecutar la calibración automática de sesgo (Zero-Rate Offset)
    err = mpu6050_calibrate_gyro();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "No se pudo completar la calibracion de offsets");
    }

    return ESP_OK;
}

esp_err_t mpu6050_read_raw(mpu6050_raw_data_t *raw_data) {
    if (raw_data == NULL) return ESP_ERR_INVALID_ARG;

    uint8_t buffer[14];
    // Ráfaga única I2C de 14 bytes arrancando en ACCEL_XOUT_H (0x3B)
    esp_err_t err = i2c_read_registers(MPU6050_REG_ACCEL_XOUT_H, buffer, 14);
    if (err != ESP_OK) return err;

    // Ensamble de MSB y LSB (Big Endian)
    raw_data->accel_x = (int16_t)((buffer[0] << 8) | buffer[1]);
    raw_data->accel_y = (int16_t)((buffer[2] << 8) | buffer[3]);
    raw_data->accel_z = (int16_t)((buffer[4] << 8) | buffer[5]);
    raw_data->temp    = (int16_t)((buffer[6] << 8) | buffer[7]);
    raw_data->gyro_x  = (int16_t)((buffer[8] << 8) | buffer[9]);
    raw_data->gyro_y  = (int16_t)((buffer[10] << 8) | buffer[11]);
    raw_data->gyro_z  = (int16_t)((buffer[12] << 8) | buffer[13]);

    return ESP_OK;
}

esp_err_t mpu6050_read_data(mpu6050_data_t *data) {
    if (data == NULL) return ESP_ERR_INVALID_ARG;

    mpu6050_raw_data_t raw;
    esp_err_t err = mpu6050_read_raw(&raw);
    if (err != ESP_OK) return err;

    // Conversión a unidades físicas de ingeniería
    data->accel_x_g  = (float)raw.accel_x / ACCEL_SENSITIVITY_2G;
    data->accel_y_g  = (float)raw.accel_y / ACCEL_SENSITIVITY_2G;
    data->accel_z_g  = (float)raw.accel_z / ACCEL_SENSITIVITY_2G;
    
    data->temp_c     = ((float)raw.temp / 340.0f) + 36.53f;

    // Conversión restando el bias calculado durante la calibración
    data->gyro_x_dps = ((float)raw.gyro_x / GYRO_SENSITIVITY_250) - gyro_bias_x;
    data->gyro_y_dps = ((float)raw.gyro_y / GYRO_SENSITIVITY_250) - gyro_bias_y;
    data->gyro_z_dps = ((float)raw.gyro_z / GYRO_SENSITIVITY_250) - gyro_bias_z;

    return ESP_OK;
}