idf_component_register(SRCS "main.c" "hw_init.c"
                    INCLUDE_DIRS "."
                    REQUIRES "driver" "freertos" "esp_common" "esp_driver_gpio" "esp_driver_spi")
