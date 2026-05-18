/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    
    @file    ota_engine.c
          
    Modulo C que contiene las definiciones de las funciones que permiten usar la pantalla LCD.
*/

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "cJSON.h"
#include "ota_engine.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_system.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h" // AÑADIDO PARA LEER PARTICIONES
/* Typedef -------------------------------------------------------------------*/
/* Define --------------------------------------------------------------------*/
#define CHECK_VERSION_URL "http://172.20.10.4:8000/check_version"
/* Private macro -------------------------------------------------------------*/
/* Variables -----------------------------------------------------------------*/
static const char *TAG = "OTA_ENGINE";
/* Private function ---------- -----------------------------------------------*/
static char last_failed_version[32] = {0}; // Guardamos la versión que ha fallado
static char last_detected_version[32] = {0}; // Guardamos la última leída del JSON

static bool check_update_available(char *out_url, size_t max_url_len)
{
    bool update_needed = false;
    char local_buffer[256] = {0};

    ESP_LOGI(TAG, "Comprobando si hay acutalizaciones en el servidor...");

    esp_http_client_config_t http_client_config = 
    {
        .url = CHECK_VERSION_URL,
    };
    esp_http_client_handle_t client = esp_http_client_init(&http_client_config);

    esp_err_t err = esp_http_client_open(client, 0);
    if(err == ESP_OK)
    {
        esp_http_client_fetch_headers(client);
        int data_read = esp_http_client_read(
        client,
        local_buffer,
        sizeof(local_buffer));

        if(data_read >= 0)
        {
            local_buffer[data_read] = '\0';
        }
        else
        {
            ESP_LOGE(TAG, "Error leyendo los datos del servidor HTTP");
        }
    }
    else
    {
        ESP_LOGE(TAG, "Fallo al abrir la conexión con el servidor");
    }

    esp_http_client_cleanup(client);

    if (strlen(local_buffer) > 0) {
        ESP_LOGI(TAG, "JSON recibido: %s", local_buffer);
        
        cJSON *json = cJSON_Parse(local_buffer);
        if (json != NULL) 
        {
            cJSON *version_item = cJSON_GetObjectItem(json, "version");
            cJSON *url_item = cJSON_GetObjectItem(json, "file_url");

            if (version_item && url_item && cJSON_IsString(version_item) && cJSON_IsString(url_item)) 
            {
                const esp_app_desc_t *app_desc = esp_app_get_description();
                
                // Comprobar la memoria Flash persistente para ver si esa versión reventó en el pasado
                bool is_blacklisted = false;
                const esp_partition_t *invalid_part = esp_ota_get_last_invalid_partition();
                if (invalid_part != NULL) {
                    esp_app_desc_t invalid_desc;
                    if (esp_ota_get_partition_description(invalid_part, &invalid_desc) == ESP_OK) {
                        if (strcmp(version_item->valuestring, invalid_desc.version) == 0) {
                            ESP_LOGW(TAG, "La version [%s] falló previamente y está bloqueada por el Anti-Rollback.", invalid_desc.version);
                            is_blacklisted = true;
                        }
                    }
                }
                
                // Guardarlo para saber qué versión estamos intentando instalar
                strncpy(last_detected_version, version_item->valuestring, sizeof(last_detected_version) - 1);
                
                // Solo procedemos si la versión del JSON es diferente a nuestra aplicación actual
                // Y TAMBIÉN no está en la memoria temporal ni en la memoria de particiones inválidas
                if(strcmp(version_item->valuestring, app_desc->version) != 0 && 
                   strcmp(version_item->valuestring, last_failed_version) != 0 && 
                   !is_blacklisted)
                {
                    update_needed = true;
                    strncpy(out_url, url_item -> valuestring, max_url_len - 1);
                    out_url[max_url_len - 1] = '\0';
                }
            }
            cJSON_Delete(json); 
        }
    } 
    else 
    {
        ESP_LOGE(TAG, "No se pudo leer el JSON del servidor");
    }

    return update_needed;
}

static void ota_task(void *pvParameter)
{
    char download_url[256] = {0};
    ota_config_t *config = (ota_config_t *)pvParameter;
    ESP_LOGI(TAG, "Motor OTA iniciado. Esperando conexion Wi-Fi...");
    xEventGroupWaitBits(
        config -> wifi_ev_group,
        config -> wifi_conn_bit, 
        pdFALSE,
        pdTRUE,
        portMAX_DELAY);

    ESP_LOGI(TAG, "Conexión detectada. Iniciando proceso OTA...");

    while(1)
    {
        if(check_update_available(download_url, sizeof(download_url)))
        {
            esp_http_client_config_t http_config = 
            {
                .url = download_url,
                .keep_alive_enable = false,
            };

            esp_https_ota_config_t ota_config = 
            {
                .http_config = &http_config,
            };

            ESP_LOGI(TAG, "Descargando actualizacion desde: %s", http_config.url);

            esp_err_t ret = esp_https_ota(&ota_config);
            if(ret == ESP_OK)
            {
                ESP_LOGI(TAG, "¡Actualizacion OTA completada con exito!");
                ESP_LOGI(TAG, "Reiniciando sistema en 3 segundos...");
                vTaskDelay(pdMS_TO_TICKS(3000));
                esp_restart();
            }
            else
            {
                ESP_LOGE(TAG, "Fallo en la actualizacion OTA. Codigo de error: %s", esp_err_to_name(ret));
                ESP_LOGW(TAG, "El firmware falló o fue rechazado por el Anti-Rollback.");
                
                // METER LA VERSIÓN EN LA LISTA NEGRA
                ESP_LOGW(TAG, "Marcando la versión [%s] como defectuosa para ignorarla en el futuro.", last_detected_version);
                strncpy(last_failed_version, last_detected_version, sizeof(last_failed_version) - 1);
            }
        }
        else
        {
            ESP_LOGI(TAG, "El sistema ya esta en la ultima version");
        }
        
        vTaskDelay(pdMS_TO_TICKS(10000)); // Esperar 10 segundos
    }
    
    ESP_LOGI(TAG, "Finalizando tarea OTA...");
    vTaskDelete(NULL);
}

void ota_engine_init(ota_config_t *config)
{
    if(config == NULL || config -> wifi_ev_group == NULL)
    {
        ESP_LOGE(TAG, "Error: Configuracion OTA invalida.");
        return;
    }
    xTaskCreatePinnedToCore(ota_task, "ota_task", 8192, config, 5, NULL, 1);
}

/* End of file ****************************************************************/


