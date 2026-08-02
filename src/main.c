#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "joystick_adc.h"

static const char *TAG = "MAIN_SYSTEM";

// Tarea consumidora de eventos del Joystick en Core 1
void control_consumer_task(void *pvParameters) {
    QueueHandle_t xJoyQueue = joystick_adc_get_queue();
    joystick_data_t joy_data;

    ESP_LOGI(TAG, "Tarea Consumidora lista en Core %d", xPortGetCoreID());

    while (1) {
        // Espera de forma asíncrona hasta recibir datos nuevos de la cola
        if (xJoyQueue != NULL && xQueueReceive(xJoyQueue, &joy_data, pdMS_TO_TICKS(100))) {
            ESP_LOGI(TAG, "Joystick -> X: %4d | Y: %4d | Boton: %s",
                     joy_data.raw_x,
                     joy_data.raw_y,
                     joy_data.btn_pressed ? "PRESIONADO" : "SUELTO");
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // Frecuencia de procesamiento/control
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "--- Inicializando Sistema Multinúcleo CanSat ---");

    // 1. Inicializar Hardware del Módulo ADC + ISR
    ESP_ERROR_CHECK(joystick_adc_init());

    // 2. Iniciar la tarea del Joystick en Core 1 con prioridad 5
    ESP_ERROR_CHECK(joystick_adc_start_task(5, 1));

    // 3. Iniciar tarea consumidora de control en Core 1
    xTaskCreatePinnedToCore(control_consumer_task, "control_task", 3072, NULL, 4, NULL, 1);

    ESP_LOGI(TAG, "Sistema inicializado en modo Event-Driven con FreeRTOS.");
}