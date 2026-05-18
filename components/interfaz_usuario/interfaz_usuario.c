/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    
    @file    interfaz_usuario.c
          
    Modulo C que implementa las funciones de inicialización y tareas de relacionadas con la interfaz de usuario (actuadores/pantalla). 
*/

/* Includes ------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "interfaz_usuario.h"
#include "sensores.h"
#include "lcd1602.h"

/* Typedef -------------------------------------------------------------------*/

/* Define --------------------------------------------------------------------*/
#define GPIO_BUTTON GPIO_NUM_11
#define GPIO_LED GPIO_NUM_12
/* Private macro -------------------------------------------------------------*/
/* Variables -----------------------------------------------------------------*/
static QueueHandle_t button_queue;
static screen_mode_t current_mode = SCREEN_VERSION;
/* Private function prototypes -----------------------------------------------*/
/* Functions -----------------------------------------------------------------*/
static void IRAM_ATTR button_isr_handler(void* arg)
{
    uint8_t event = 1;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(button_queue, &event, &xHigherPriorityTaskWoken);
    if(xHigherPriorityTaskWoken)
    {
        portYIELD_FROM_ISR();
    }
}

void ui_manager_init(void)
{
    lcd1602_init();

    gpio_config_t button_conf = {
        .pin_bit_mask = (1ULL << GPIO_BUTTON),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,  
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&button_conf);

    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << GPIO_LED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,   
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_conf);

    button_queue = xQueueCreate(5, sizeof(uint8_t));
    gpio_isr_handler_add(GPIO_BUTTON, button_isr_handler, NULL);

    xTaskCreatePinnedToCore(ui_task, "ui_task", 4096, NULL, 5, NULL, 1);
}

void ui_task(void *pvParameters)
{
    uint8_t ev;
    char line1[17];
    char line2[17];

    for(;;)
    {
        if(xQueueReceive(button_queue, &ev, pdMS_TO_TICKS(500)) == pdTRUE)
        {
            current_mode = (current_mode + 1) % SCREEN_MAX;
            lcd1602_clear();
        }

        float d = get_current_distance();

        if(d > 0.0f && d < THRESHOLD_DISTANCE)
        {
            gpio_set_level(GPIO_LED, 1);
        }
        else
        {
            gpio_set_level(GPIO_LED, 0);
        }

        switch(current_mode)
        {
            case SCREEN_VERSION:
            {
                const esp_app_desc_t *app_desc = esp_app_get_description();
                snprintf(line1, sizeof(line1), "Smart Workspace");
                snprintf(line2, sizeof(line2), "Ver: %.11s", app_desc->version);
                break;
            }
            case SCREEN_TEMP:
                snprintf(line1, sizeof(line1), "Temperatura:");
                snprintf(line2, sizeof(line2), "%.1f C", get_current_temperature());
                break;
            case SCREEN_LIGHT:
                snprintf(line1, sizeof(line1), "Luminosidad:");
                snprintf(line2, sizeof(line2), "%.1f %%", get_current_light());
                break;
            default:
                break;
        }
        lcd1602_write_lines(line1, line2);
        //printf("LCD -> [%s] [%s]\n", line1, line2);
    }
}
/* End of file ****************************************************************/

