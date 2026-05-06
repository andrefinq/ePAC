idf_component_register(SRCS "main.c" "hw_init.c" "menu.c"
                    INCLUDE_DIRS "."
                    REQUIRES "driver" "freertos" "esp_common" "esp_driver_gpio" "esp_driver_spi" "esp_driver_uart" "esp_wifi" "esp_http_server" "nvs_flash")
