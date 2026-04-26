/**
    Copyright (C) 2025 The Sistemas Empotrados subject at UPV
    
    @file    sensores.c
    @author  Roberto Noguera
    @version V0.4
    @date    2025-02-27
    @brief   This file is a template for C implementation files
          
    Bla, ... here you can write more explanation about your C module file
    Put your definitions, code, etc. in the provided subsection
*/

/* Includes ------------------------------------------------------------------*/
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "rom/ets_sys.h"
#include "sensores.h"

/* Typedef -------------------------------------------------------------------*/
typedef struct {
    float temperature;
    float distance;
    float light;
} sensor_data_t;
/* Private define ------------------------------------------------------------*/
// -- Ultrasonidos --
#define PIN_TRIG GPIO_NUM_4
#define PIN_ECHO GPIO_NUM_5
// -- NTC --
#define NTC_ADC_CHAN ADC_CHANNEL_0
// -- LDR --
#define LDR_ADC_CHAN ADC_CHANNEL_1
/* Private macro -------------------------------------------------------------*/
/* Variables -----------------------------------------------------------------*/
static const char *TAG = "SENSORS";
static float current_temperature = 0.0f;
static float current_distance = 0.0f;
static float current_light = 0.0f;

static SemaphoreHandle_t sensors_mutex = NULL;

static SemaphoreHandle_t echo_sem = NULL;
static volatile int64_t start_time = 0;
static volatile int64_t echo_time = 0;

static adc_oneshot_unit_handle_t adc1_handle;

QueueHandle_t sensor_data_queue;
/* Private function prototypes -----------------------------------------------*/
/* Functions -----------------------------------------------------------------*/
static void IRAM_ATTR echo_handler_isr(void* arg)
{
    if(gpio_get_level(PIN_ECHO) == 1)
    {
        start_time = esp_timer_get_time();
    }
    else
    {
        echo_time = esp_timer_get_time() - start_time;

        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(echo_sem, &xHigherPriorityTaskWoken);
        if (xHigherPriorityTaskWoken) 
        {
            portYIELD_FROM_ISR();
        }
    }
}

void sensors_init(void)
{
    sensors_mutex = xSemaphoreCreateMutex();
    echo_sem = xSemaphoreCreateBinary();

    gpio_config_t io_conf = {};

    //TRIG
    io_conf.pin_bit_mask = 1ULL << PIN_TRIG;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;   
    io_conf.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&io_conf);
    gpio_set_level(PIN_TRIG, 0);

    //ECHO
    io_conf.pin_bit_mask = 1ULL << PIN_ECHO;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;   
    io_conf.intr_type = GPIO_INTR_ANYEDGE;
    gpio_config(&io_conf);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_ECHO, echo_handler_isr, NULL);

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    adc_oneshot_new_unit(&init_config1, &adc1_handle);

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12, 
    };
    adc_oneshot_config_channel(adc1_handle, NTC_ADC_CHAN, &config);
    adc_oneshot_config_channel(adc1_handle, LDR_ADC_CHAN, &config);

    sensor_data_queue = xQueueCreate(10, sizeof(sensor_data_t));
    if (sensor_data_queue == NULL) {
        ESP_LOGI(TAG, "Error: No hay memoria para la cola");
    }
}

void sensors_task(void *pvParameters)
{
    for(;;)
    {
        //Variables aux
        float temp_local = 0.0f;
        float dist_local = 0.0f;
        float light_local = 0.0f;

        //Activa el disparo
        gpio_set_level(PIN_TRIG, 1);
        ets_delay_us(10);
        gpio_set_level(PIN_TRIG, 0);

        if(xSemaphoreTake(echo_sem, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            dist_local = (float)echo_time / 58.0f;
        }
        else
        {
            dist_local = -1.0f;
        }

        int raw_ntc = 0;
        int raw_ldr = 0;

        adc_oneshot_read(adc1_handle, NTC_ADC_CHAN, &raw_ntc);
        adc_oneshot_read(adc1_handle, LDR_ADC_CHAN, &raw_ldr);

        if (raw_ntc > 0) 
        {
            float v_out = (float)raw_ntc * 3.3f / 4095.0f;
            float r_ntc = 10000.0f * (3.3f / v_out - 1.0f);
            float temp_k = 1.0f / (1.0f / 298.15f + (1.0f / 3950.0f) * log(r_ntc / 10000.0f));
            temp_local = temp_k - 273.15f; 
        } 
        else 
        {
            temp_local = -99.0f; // Valor de error si no hay lectura
        }

        light_local = (1.0f - ((float)raw_ldr / 4095.0f)) * 100.0f;

        sensor_data_t message;
        message.temperature = temp_local;
        message.distance = dist_local;
        message.light = light_local;

        if(xSemaphoreTake(sensors_mutex, portMAX_DELAY) == pdTRUE)
        {
            current_temperature = temp_local;
            current_distance = dist_local;
            current_light = light_local;
            xSemaphoreGive(sensors_mutex);
        }
        xQueueSend(sensor_data_queue, &message, 0);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

float get_current_temperature(void)
{
    float temp = 0.0f;
    if(xSemaphoreTake(sensors_mutex, portMAX_DELAY) == pdTRUE)
    {
        temp = current_temperature;
        xSemaphoreGive(sensors_mutex);
    }
    return temp;
}

float get_current_distance(void)
{
    float dist = 0.0f;
    if(xSemaphoreTake(sensors_mutex, portMAX_DELAY) == pdTRUE)
    {
        dist = current_distance;
        xSemaphoreGive(sensors_mutex);
    }
    return dist;
}

float get_current_light(void)
{
    float light = 0.0f;
    if(xSemaphoreTake(sensors_mutex, portMAX_DELAY) == pdTRUE)
    {
        light = current_light;
        xSemaphoreGive(sensors_mutex);
    }
    return light;
}
/* End of file ****************************************************************/

