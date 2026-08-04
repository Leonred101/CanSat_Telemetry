#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "mpu6050.h"

static const char *TAG = "MAIN_TEST";

void mpu6050_task(void *pvParameters) {
    // 1. Inicialización del MPU6050
    if (mpu6050_init() != ESP_OK) {
        ESP_LOGE(TAG, "Error crítico: No se pudo inicializar el MPU6050. Abortando tarea.");
        vTaskDelete(NULL);
        return;
    }

    mpu6050_data_t sensor_data;

    // 2. Bucle principal de lectura
    while (1) {
        if (mpu6050_read_data(&sensor_data) == ESP_OK) {
            ESP_LOGI(TAG, "Aceleración [g] -> X: %6.2f | Y: %6.2f | Z: %6.2f",
                     sensor_data.accel_x_g,
                     sensor_data.accel_y_g,
                     sensor_data.accel_z_g);

            ESP_LOGI(TAG, "Giroscopio [°/s]-> X: %6.1f | Y: %6.1f | Z: %6.1f | Temp: %.1f °C",
                     sensor_data.gyro_x_dps,
                     sensor_data.gyro_y_dps,
                     sensor_data.gyro_z_dps,
                     sensor_data.temp_c);

            ESP_LOGI(TAG, "---------------------------------------------------------");
        } else {
            ESP_LOGW(TAG, "Fallo en la lectura de datos del bus I2C");
        }

        // Muestreo cada 500 ms (2 Hz) para la prueba inicial
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Iniciando prueba de lectura básica del MPU6050...");

    // Creamos la tarea asignada explícitamente al Núcleo 1 (APP_CPU)
    xTaskCreatePinnedToCore(
        mpu6050_task,       // Función que implementa la tarea
        "mpu6050_task",     // Nombre textual para depuración
        4096,               // Tamaño de la pila en bytes
        NULL,               // Parámetros de entrada
        5,                  // Prioridad de la tarea
        NULL,               // Handle de la tarea
        1                   // Núcleo 1 (APP_CPU)
    );
}