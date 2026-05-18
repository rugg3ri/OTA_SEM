/**
 * @file wifi_telemetria.h
 * @brief Arranque de componente WIFI y obtencion del EventGroupHandle_t para pasarselo al ota_engine_init
 */

#ifndef WIFI_TELEMETRIA_H
/* Define to prevent recursive inclusion -------------------------------------*/
#define WIFI_TELEMETRIA_H
#define WIFI_CONNECTED_BIT (1 << 0)
/* Includes ------------------------------------------------------------------*/
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
/* Typedef -------------------------------------------------------------------*/
/* Functions -----------------------------------------------------------------*/
/**
 * @brief Inicializacion de todo.
 */
void wifi_telemetry_init(void);

/**
 * @brief Para que el main pueda pedir el Event Group.
 */
EventGroupHandle_t wifi_get_event_group(void);

#endif