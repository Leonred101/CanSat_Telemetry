#include "joystick_adc.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "JOYSTICK_ADC";

static adc_oneshot_unit_handle_t adc1_handle = NULL;
static QueueHandle_t xJoystickQueue = NULL;
static TaskHandle_t xJoystickTaskHandle = NULL;
static volatile bool g_button_pressed = false;

// Handler de Interrupción Hardware (ISR) para el Botón del Joystick
static void IRAM_ATTR joystick_button_isr_handler(void *arg) {
    // Lectura ultra rápida del nivel lógico del pin en la ISR
    g_button_pressed = (gpio_get_level(JOYSTICK_BUTTON_GPIO) == 0);
}

esp_err_t joystick_adc_init(void) {
    ESP_LOGI(TAG, "Inicializando Módulo Joystick (ADC1 + ISR GPIO)...");

    // 1. Crear Cola de FreeRTOS de capacidad 1 (para xQueueOverwrite)
    xJoystickQueue = xQueueCreate(1, sizeof(joystick_data_t));
    if (xJoystickQueue == NULL) {
        ESP_LOGE(TAG, "Error al crear la cola de FreeRTOS para el Joystick");
        return ESP_FAIL;
    }

    // 2. Configuración de la unidad ADC1
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = JOYSTICK_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    
    esp_err_t ret = adc_oneshot_new_unit(&init_config1, &adc1_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Error al crear la unidad ADC1: %s", esp_err_to_name(ret));
        return ret;
    }

    // 3. Configuración de Canales Analógicos (Ejes X e Y)
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT, // 12 bits (0 - 4095)
        .atten = ADC_ATTEN_DB_12,         // Rango dinámico 0V - 3.3V
    };

    ret = adc_oneshot_config_channel(adc1_handle, JOYSTICK_X_CHANNEL, &config);
    if (ret != ESP_OK) return ret;

    ret = adc_oneshot_config_channel(adc1_handle, JOYSTICK_Y_CHANNEL, &config);
    if (ret != ESP_OK) return ret;

    // 4. Configurar Entrada Digital e Interrupción por Hardware para el Botón (SW)
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << JOYSTICK_BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,      // Pull-up interna
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE         // Disparar ISR en presionado o liberado
    };
    gpio_config(&io_conf);

    // Registrar servicio de interrupciones GPIO y asociar handler
    gpio_install_isr_service(0);
    gpio_isr_handler_add(JOYSTICK_BUTTON_GPIO, joystick_button_isr_handler, NULL);

    ESP_LOGI(TAG, "Hardware de Joystick listo (ADC1 + Interrupción GPIO SW).");
    return ESP_OK;
}

esp_err_t joystick_adc_read(joystick_data_t *data) {
    if (adc1_handle == NULL || data == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = adc_oneshot_read(adc1_handle, JOYSTICK_X_CHANNEL, &data->raw_x);
    if (ret != ESP_OK) return ret;

    ret = adc_oneshot_read(adc1_handle, JOYSTICK_Y_CHANNEL, &data->raw_y);
    if (ret != ESP_OK) return ret;

    data->btn_pressed = g_button_pressed;
    return ESP_OK;
}

// Tarea periódica determinista de FreeRTOS
static void joystick_task(void *pvParameters) {
    ESP_LOGI(TAG, "Tarea de Joystick activa en Core %d", xPortGetCoreID());

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(20); // Muestreo periódico exacto a 50 Hz (20 ms)

    joystick_data_t joy_data;

    while (1) {
        // Garantiza un tiempo de muestreo constante sin desviación (jitter)
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        if (joystick_adc_read(&joy_data) == ESP_OK) {
            // Publica la lectura más reciente en la cola para los consumidores
            xQueueOverwrite(xJoystickQueue, &joy_data);
        }
    }
}

esp_err_t joystick_adc_start_task(UBaseType_t priority, UBaseType_t core_id) {
    if (xJoystickQueue == NULL) {
        ESP_LOGE(TAG, "Debe llamar a joystick_adc_init() antes de iniciar la tarea");
        return ESP_ERR_INVALID_STATE;
    }

    BaseType_t res = xTaskCreatePinnedToCore(
        joystick_task,
        "joystick_task",
        3072,
        NULL,
        priority,
        &xJoystickTaskHandle,
        core_id
    );

    return (res == pdPASS) ? ESP_OK : ESP_FAIL;
}

QueueHandle_t joystick_adc_get_queue(void) {
    return xJoystickQueue;
}

esp_err_t joystick_adc_deinit(void) {
    if (xJoystickTaskHandle != NULL) {
        vTaskDelete(xJoystickTaskHandle);
        xJoystickTaskHandle = NULL;
    }
    gpio_isr_handler_remove(JOYSTICK_BUTTON_GPIO);
    if (adc1_handle != NULL) {
        adc_oneshot_del_unit(adc1_handle);
        adc1_handle = NULL;
    }
    return ESP_OK;
}