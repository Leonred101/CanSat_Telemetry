#ifndef BT_MANAGER_H
#define BT_MANAGER_H

#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h" // Librería de Colas de FreeRTOS

/**
 * @brief Inicializa el controlador, la pila SPP de Bluetooth y la Cola de comandos.
 * @return esp_err_t ESP_OK si la inicialización fue exitosa.
 */
esp_err_t bt_manager_init(void);

/**
 * @brief Crea la tarea de FreeRTOS para el manejo de Bluetooth en el núcleo especificado.
 * @param core_id Núcleo al que se anclará la tarea (0 para PRO_CPU).
 */
void bt_manager_start_task(UBaseType_t core_id);

/**
 * @brief Retorna el manejador de la cola de comandos recibidos por Bluetooth.
 * @return QueueHandle_t Manejador de la cola de FreeRTOS.
 */
QueueHandle_t bt_manager_get_queue(void);

#endif // BT_MANAGER_H