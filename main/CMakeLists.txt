idf_component_register(SRCS "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES sensores interfaz_usuario ota_engine wifi_telemetria)