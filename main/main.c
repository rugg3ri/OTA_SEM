/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    @file    main.c
    @brief   Orquestador principal del Smart Workspace Monitor.
*/

/* Includes -------------------------------------------------------------------*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "sensores.h"
#include "lcd1602.h"
#include "interfaz_usuario.h"
#include "wifi_telemetria.h"
#include "ota_engine.h"
#include "esp_ota_ops.h"

/* Variables -------------------------------------------------------------------*/
static const char *TAG = "MAIN_APP";

/* Funcion -------------------------------------------------------------------*/
void app_main(void)
{
    ESP_LOGI(TAG, "Iniciando Smart Workspace Monitor...");

    // Inicializar almacenamiento persistente (NVS)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Inicializar el Hardware Base (Sensores y LCD)
    sensors_init(); 
    lcd1602_init();
    ESP_LOGI(TAG, "Hardware base inicializado.");

    // Inicializar la Interfaz de Usuario
    ui_manager_init();
    ESP_LOGI(TAG, "Interfaz de usuario activa.");

    // Inicializar Conectividad (Wi-Fi y Telemetría)
    wifi_telemetry_init();

    // Configurar e Iniciar el Motor OTA
    ota_config_t ota_conf = {
        .wifi_ev_group = wifi_get_event_group(),
        .wifi_conn_bit = WIFI_CONNECTED_BIT
    };
    
    ota_engine_init(&ota_conf);

    ESP_LOGI(TAG, "Sistema totalmente orquestado y en ejecución.");
    
    // Confirmamos a la OTA que este firmware recién instalado no entra en bucle infinito y ha arrancado correctamente
    esp_ota_mark_app_valid_cancel_rollback();
}