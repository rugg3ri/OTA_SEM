idf_component_register(SRCS "wifi_telemetria.c"
                    INCLUDE_DIRS "include" "."
                    REQUIRES esp_wifi nvs_flash esp_http_client json esp_event freertos sensores)
