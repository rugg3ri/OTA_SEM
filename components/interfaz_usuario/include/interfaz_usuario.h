/** 
    @file    interfaz_usuario.h
          
    Gestión de actuadores/pantalla para el Smart Workspace Monitor.
*/

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef INTERFAZ__USUARIO_H
#define INTERFAZ__USUARIO_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
/* Defines------- ------------------------------------------------------------*/
#define FW_VERSION "1.0.2-UPV"
#define THRESHOLD_DISTANCE 30.0f
/* Typedef -------------------------------------------------------------------*/
typedef enum {
    SCREEN_VERSION = 0,
    SCREEN_TEMP,
    SCREEN_LIGHT,
    SCREEN_MAX
} screen_mode_t;

/**
 * @brief Configura pines del boton y el LED y crea la cola.
 */
void ui_manager_init(void); 

/**
 * @brief Tarea principal de FreeRTOS para la lectura de sensores.
 */
void ui_task(void *pvParameters);

#endif
/*** End of file **************************************************************/




