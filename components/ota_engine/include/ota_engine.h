/**
 * @file ota_engine.h
 * @brief Driver simplificado para pantalla LCD 16x2 por I2C
 */

#ifndef OTA_ENGINE_H
/* Define to prevent recursive inclusion -------------------------------------*/
#define OTA_ENGINE_H

/* Includes ------------------------------------------------------------------*/
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

/* Typedef -------------------------------------------------------------------*/
typedef struct
{
    EventGroupHandle_t wifi_ev_group;
    uint32_t wifi_conn_bit;
}ota_config_t;
/* Functions -----------------------------------------------------------------*/

/**
 * @brief Ejecución e inicialización del motor OTA.
 */
void ota_engine_init(ota_config_t *config);


#endif
