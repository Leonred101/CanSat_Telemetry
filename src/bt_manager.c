#include "bt_manager.h"
#include <stdlib.h>
#include <string.h>
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

// Cabeceras oficiales de la pila Bluetooth de Espressif
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "esp_bt_device.h"  // Requerido para esp_bt_dev_set_device_name
#include "esp_spp_api.h"

static const char *TAG = "BT_MANAGER";
static const char *SPP_SERVER_NAME = "CANSAT_SPP_SERVER";

// Manejador de la Cola de FreeRTOS para comandos
static QueueHandle_t xServoQueue = NULL;

/**
 * @brief Callback de eventos de Bluetooth SPP
 */
static void esp_spp_cb(esp_spp_cb_event_t event, esp_spp_cb_param_t *param) {
    switch (event) {
        case ESP_SPP_INIT_EVT:
            ESP_LOGI(TAG, "Perfil SPP Inicializado. Iniciando servidor...");
            esp_spp_start_srv(ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE, 0, SPP_SERVER_NAME);
            break;

        case ESP_SPP_DATA_IND_EVT:
            ESP_LOGI(TAG, "Datos recibidos por BT (%d bytes)", param->data_ind.len);
            
            // Buffer temporal para parsear el número
            char rx_buffer[16] = {0};
            size_t copy_len = (param->data_ind.len < 15) ? param->data_ind.len : 15;
            memcpy(rx_buffer, param->data_ind.data, copy_len);
            
            uint32_t command_val = (uint32_t)atoi(rx_buffer);
            ESP_LOGI(TAG, "Comando parseado: %lu", (unsigned long)command_val);

            // Sobrescribir en la cola para latencia cero
            if (xServoQueue != NULL) {
                xQueueOverwrite(xServoQueue, &command_val);
            }
            break;

        case ESP_SPP_SRV_OPEN_EVT:
            ESP_LOGI(TAG, "¡Celular Conectado exitosamente!");
            break;

        case ESP_SPP_CLOSE_EVT:
            ESP_LOGW(TAG, "Celular Desconectado.");
            break;

        default:
            break;
    }
}

/**
 * @brief Tarea privada en Core 0 para supervisar el canal Bluetooth
 */
static void bt_telemetry_task(void *pvParameters) {
    ESP_LOGI(TAG, "Tarea de Telemetria Bluetooth activa en el Core %d", xPortGetCoreID());

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t bt_manager_init(void) {
    ESP_LOGI(TAG, "Inicializando Modulo y Cola Bluetooth...");

    xServoQueue = xQueueCreate(1, sizeof(uint32_t));
    if (xServoQueue == NULL) {
        ESP_LOGE(TAG, "Error al crear la Cola de FreeRTOS");
        return ESP_FAIL;
    }

    // NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Controlador BT
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BTDM));

    // Bluedroid
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    // SPP
    ESP_ERROR_CHECK(esp_spp_register_callback(esp_spp_cb));

    esp_spp_cfg_t bt_spp_cfg = {
        .mode = ESP_SPP_MODE_CB,
        .enable_l2cap_ertm = true,
        .tx_buffer_size = 0,
    };
    ESP_ERROR_CHECK(esp_spp_enhanced_init(&bt_spp_cfg));

    // GAP Visibilidad
    ESP_ERROR_CHECK(esp_bt_gap_set_device_name("CanSat_BT_Carlos"));
    ESP_ERROR_CHECK(esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_GENERAL_DISCOVERABLE));

    ESP_LOGI(TAG, "Inicializacion completada con exito sin errores.");
    return ESP_OK;
}

void bt_manager_start_task(UBaseType_t core_id) {
    xTaskCreatePinnedToCore(
        bt_telemetry_task,
        "bt_telemetry_task",
        4096,
        NULL,
        5,
        NULL,
        core_id
    );
}

QueueHandle_t bt_manager_get_queue(void) {
    return xServoQueue;
}