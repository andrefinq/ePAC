#ifndef HW_INIT_H
#define HW_INIT_H

#include "hw_config.h"
#include "esp_err.h"

/* ===== INICIALIZAÇÕES DE HARDWARE ===== */

/**
 * @brief Inicializa o barramento I2C (I2C0)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_i2c(void);

/**
 * @brief Inicializa o barramento SPI (SPI2/HSPI)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_spi(void);

/**
 * @brief Inicializa GPIO gerais (botões, LED, etc)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_gpio(void);

/**
 * @brief Inicializa LCD via I2C
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_lcd(void);

/**
 * @brief Inicializa módulo de relés (PCF8574) via I2C
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_reles(void);

/**
 * @brief Inicializa RTC (DS3231) via I2C
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_rtc(void);

/**
 * @brief Inicializa conversor ADS1115 via I2C (com múltiplos endereços)
 * @param addr Endereço I2C (0x48, 0x49, 0x4A, 0x4B)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_ads1115(uint8_t addr);

/**
 * @brief Inicializa conversor ADS1256 via SPI
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_ads1256(void);

/**
 * @brief Inicializa SD Card via SPI
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_sdcard(void);

/**
 * @brief Inicializa displays GFX (U8G2) via SPI/I2C
 * @param gfx_id ID do display (0, 1 ou 2)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_gfx(uint8_t gfx_id);

/**
 * @brief Configura interrupção de falha de energia
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_power_fail_interrupt(void);

/**
 * @brief Configura Hardware Watchdog (TWDT)
 * @param timeout_ms Timeout em milissegundos
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_watchdog(uint32_t timeout_ms);

/* ===== FUNÇÕES LCD PÚBLICAS ===== */

/**
 * @brief Posiciona cursor do LCD
 * @param row Linha (0 ou 1)
 * @param col Coluna (0-15)
 * @return ESP_OK se sucesso
 */
esp_err_t lcd_set_cursor(uint8_t row, uint8_t col);

/**
 * @brief Imprime texto no LCD a partir da posição atual
 * @param text Texto a imprimir
 * @return ESP_OK se sucesso
 */
esp_err_t lcd_print(const char *text);

/**
 * @brief Inicializa todo o hardware do sistema (função principal)
 * @return ESP_OK se sucesso, ESP_FAIL caso contrário
 */
esp_err_t hw_init_all(void);

#endif // HW_INIT_H
