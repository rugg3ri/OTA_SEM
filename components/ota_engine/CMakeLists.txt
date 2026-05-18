idf_component_register(SRCS "ota_engine.c"
                    INCLUDE_DIRS "include" "."
                    REQUIRES esp_http_client esp_https_ota json freertos esp_system app_update)
