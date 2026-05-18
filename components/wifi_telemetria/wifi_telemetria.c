/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    
    @file    wifi_telemetria.c
          
    Modulo C que contiene las definiciones de las funciones que permiten usar la pantalla LCD.
*/

/* Includes ------------------------------------------------------------------*/
#include "wifi_telemetria.h"
#include "sensores.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "freertos/task.h"
#include "esp_http_client.h"
#include "cJSON.h"
/* Typedef -------------------------------------------------------------------*/
/* Define --------------------------------------------------------------------*/
#define ESP_WIFI_SSID      "iPhoneR"
#define ESP_WIFI_PASS      "12345678"
#define TELEMETRY_URL "http://172.20.10.4:8000/telemetria"
/* Private macro -------------------------------------------------------------*/
/* Variables -----------------------------------------------------------------*/
static const char *TAG = "WIFI_TELEMETRIA";
static EventGroupHandle_t s_wifi_event_group;
/* Private function ---------- -----------------------------------------------*/
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Conexión Wi-Fi perdida. Reintentando...");
        esp_wifi_connect(); // Bucle infinito de reconexión
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT); // Bajamos la bandera
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "¡Conectado! IP asignada: " IPSTR, IP2STR(&event->ip_info.ip));
        
        // Levantamos la bandera para despertar al motor OTA
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT); 
    }
}

EventGroupHandle_t wifi_get_event_group(void)
{
    return s_wifi_event_group;
}

static void telemetry_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Tarea de telemetría iniciada. Esperando Wi-Fi...");

    // ESPERAR AL WI-FI
    // Usa xEventGroupWaitBits para esperar al WIFI_CONNECTED_BIT igual que hicimos en el OTA.
    xEventGroupWaitBits(
        s_wifi_event_group,
        WIFI_CONNECTED_BIT, 
        pdFALSE,
        pdTRUE,
        portMAX_DELAY);

    ESP_LOGI(TAG, "Wi-Fi listo. Iniciando bucle de telemetría...");

    ESP_LOGI(TAG, "Wi-Fi listo. Dando 2 segundos a los sensores para estabilizarse...");
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1) {
        // LEER SENSORES (Protegidos por Mutex)
        float temp = get_current_temperature();
        float dist = get_current_distance();
        float light = get_current_light();
        
        // CREAR EL JSON
        cJSON *root = cJSON_CreateObject();
        cJSON_AddNumberToObject(root, "temperatura", temp);
        cJSON_AddNumberToObject(root, "distancia", dist);
        cJSON_AddNumberToObject(root, "luz", light);

        char *post_data = cJSON_PrintUnformatted(root);
        ESP_LOGI(TAG, "Enviando datos: %s", post_data);

        // CONFIGURAR EL CLIENTE HTTP
        esp_http_client_config_t config = 
        {
            .url = TELEMETRY_URL,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
        esp_http_client_set_method(client, HTTP_METHOD_POST);
        esp_http_client_set_header(client, "Content-Type", "application/json");
        esp_http_client_set_post_field(client, post_data, strlen(post_data));

        // ENVIAR Y LIMPIAR
        esp_err_t err = esp_http_client_perform(client);
        if(err == ESP_OK)
        {
            ESP_LOGI(TAG, "Telemetría enviada con éxito (Status = %d)", esp_http_client_get_status_code(client));
        }
        else
        {
            ESP_LOGE(TAG, "Fallo al enviar la telemetría: %s", esp_err_to_name(err));
        }

        esp_http_client_cleanup(client);
        cJSON_Delete(root);
        free(post_data);

        ESP_LOGI(TAG, "Datos enviados. Esperando 5 segundos...");

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

void wifi_telemetry_init(void)
{
    // Inicializar la memoria NVS
    esp_err_t ret = nvs_flash_init();
    if(ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Crear el Event Group
    s_wifi_event_group = xEventGroupCreate();

    // Inicialización del stack TCP/IP y el bucle de eventos
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // Inicializar el driver Wi-Fi con la configuración por defecto
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Registrar nuestro "event_handler" para que escuche los eventos de Wi-Fi e IP
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL));

    wifi_config_t wifi_config = 
    {
        .sta = 
        {
            .ssid = ESP_WIFI_SSID,
            .password = ESP_WIFI_PASS,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    xTaskCreatePinnedToCore(telemetry_task, "telemetry_task", 4096, NULL, 5, NULL, 1);

    ESP_LOGI(TAG, "Proceso de inicialización Wi-Fi completado.");
}

/* End of file ****************************************************************/


