#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "sensores.h"
#include "interfaz_usuario.h" 

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "Arrancando sistema y configurando hardware...");

    // 2. Inicializamos el hardware, Mutex y Colas
    sensors_init();
    ui_manager_init(); // Inicializa botón, LED de presencia y cola de UI

    // 3. Lanzamos la tarea de sensores (Lectura de datos)
    // Core 1, Prioridad 5
    xTaskCreatePinnedToCore(sensors_task, "sensors_task", 4096, NULL, 5, NULL, 1);

    // 4. Lanzamos la tarea de la Interfaz (Consumidor de datos y botón)
    // Le ponemos prioridad 2 (menor que los sensores) y la mandamos al Core 0 
    // para repartir el trabajo entre los dos núcleos del ESP32-S3.
    xTaskCreatePinnedToCore(ui_task, "ui_task", 4096, NULL, 2, NULL, 0);

    ESP_LOGI(TAG, "Todas las tareas lanzadas. app_main finaliza aquí.");
    
    // Al llegar aquí y no haber un bucle for(;;), la tarea app_main 
    // se elimina automáticamente y el SO le cede todo el control 
    // a sensors_task y ui_task.
}