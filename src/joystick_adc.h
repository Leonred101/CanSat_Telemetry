#ifndef JOYSTICK_ADC_H
#define JOYSTICK_ADC_H

#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Configuración de Hardware para el Joystick.
 * - Eje X: GPIO 34 (ADC1 Channel 6)
 * - Eje Y: GPIO 35 (ADC1 Channel 7)
 * - Botón (SW): GPIO 32 (Entrada Digital con Interrupción Hardware)
 */
#define JOYSTICK_ADC_UNIT        ADC_UNIT_1
#define JOYSTICK_X_CHANNEL       ADC_CHANNEL_6  // GPIO 34
#define JOYSTICK_Y_CHANNEL       ADC_CHANNEL_7  // GPIO 35
#define JOYSTICK_BUTTON_GPIO     GPIO_NUM_32    // Pin SW del Joystick

/**
 * @brief Estructura de datos completa del Joystick.
 */
typedef struct {
    int raw_x;          /**< Valor bruto eje X (0 a 4095) */
    int raw_y;          /**< Valor bruto eje Y (0 a 4095) */
    bool btn_pressed;   /**< Estado del botón (true = presionado) */
} joystick_data_t;

/**
 * @brief Inicializa la unidad ADC1, canales analógicos y la ISR del botón.
 * @return esp_err_t ESP_OK si la configuración tuvo éxito.
 */
esp_err_t joystick_adc_init(void);

/**
 * @brief Obtiene una lectura instantánea puntual de los canales.
 * @param[out] data Puntero a la estructura donde se guardará la lectura.
 */
esp_err_t joystick_adc_read(joystick_data_t *data);

/**
 * @brief Crea e inicia la Tarea de FreeRTOS dedicada al muestreo del Joystick.
 * @param priority Prioridad de la tarea en FreeRTOS.
 * @param core_id Núcleo al que se anclará la tarea (0 o 1).
 * @return esp_err_t ESP_OK si la tarea se creó correctamente.
 */
esp_err_t joystick_adc_start_task(UBaseType_t priority, UBaseType_t core_id);

/**
 * @brief Devuelve la referencia de la cola de mensajes del Joystick.
 * @return QueueHandle_t Cola que contiene la última estructura joystick_data_t.
 */
QueueHandle_t joystick_adc_get_queue(void);

/**
 * @brief Libera los recursos del módulo, interrupciones y elimina la tarea.
 */
esp_err_t joystick_adc_deinit(void);

#ifdef __cplusplus
}
#endif

#endif // JOYSTICK_ADC_H