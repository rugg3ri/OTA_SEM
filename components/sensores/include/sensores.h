/** 
    @file    sensores.h
    @author  Roberto Noguera
    @brief   This file is a template for C header files
          
    Gestión de sensores para el Smart Workspace Monitor.
*/

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef SENSORES_H
#define SENSORES_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Inicializa el hardware necesario (GPIOs y ADC).
 */
void sensors_init(void); 

/**
 * @brief Tarea principal de FreeRTOS para la lectura de sensores.
 */
void sensors_task(void *pvParameters);

/**
 * @brief Getters thread-safe protegidos por Mutex
 * Implementa la lógica de "lock/unlock" mediante el Mutex para evitar 
 * condiciones de carrera.
 */
float get_current_temperature(void);
float get_current_distance(void);
float get_current_light(void);

#endif
/*** End of file **************************************************************/




