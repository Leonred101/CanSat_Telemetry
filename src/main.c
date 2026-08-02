#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "bt_manager.h"

static const char *TAG = "MAIN";

void app_main(void) {
    ESP_LOGI(TAG, "Iniciando Sistema de Telemetria CanSat...");

    // 1. Inicializamos la configuración de Bluetooth
    bt_manager_init();

    // 2. Lanzamos la tarea anclada estrictamente al Core 0 (PRO_CPU)
    bt_manager_start_task(0);

    // 3. Bucle infinito para mantener vivo el Core 1 (APP_CPU)
    // ¡Aquí pondremos la lectura del Joystick (ADC) más adelante!
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}