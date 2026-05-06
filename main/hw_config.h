#ifndef HW_CONFIG_H
#define HW_CONFIG_H

#include <stdint.h>

/* ===== DEFINIÇÕES DE PINOS ===== */

// I2C Devices (I2C0 - GPIO 21 SDA, GPIO 22 SCL)
#define LCD_I2C_ADDR        0x27        // LCD 16x2 via I2C
#define RELES_I2C_ADDR      0x20        // PCF8574 - Relés
#define RTC_I2C_ADDR        0x68        // DS3231 - Real Time Clock
#define ADS1115A_I2C_ADDR   0x48        // ADS1115 A (GND)
#define ADS1115B_I2C_ADDR   0x49        // ADS1115 B (VDD)
#define ADS1115C_I2C_ADDR   0x4b        // ADS1115 C (SCL)
#define ADS1115D_I2C_ADDR   0x4a        // ADS1115 D (SDA)
#define I2C_SDA_PIN         21
#define I2C_SCL_PIN         22
#define I2C_FREQ_HZ         100000      // 100 kHz

// SPI Devices (SPI2/HSPI - GPIO 13 MOSI, GPIO 12 MISO, GPIO 14 CLK)
#define SPI_MOSI_PIN        13
#define SPI_MISO_PIN        12
#define SPI_CLK_PIN         14

// SD Card (SPI2)
#define SDCARD_CS_PIN       27
#define SDCARD_SPI_FREQ     4000000     // 4 MHz

// Display GFX (SPI2)
#define GFX_T1_CS_PIN       15          // Tela SPI 1
#define GFX_T2_CS_PIN       12          // Tela SPI 2
#define GFX_T3_CS_PIN       5           // Tela SPI 3

// ADS1256 (SPI2)
#define ADS1256_CS_PIN      13
#define ADS1256_DRDY_PIN    14

// External Flash (SPI2)
#define W25Q16_CS_PIN       32
#define EXT_FLASH_SPI_FREQ  20000000    // 20 MHz

// GPIO Analógicos (para botões e sensores)
#define BUTTON_DIR_PIN      17          // Botão Direita
#define BUTTON_FUN_PIN      16          // Botão Função
#define BUTTON_ESQ_PIN      4           // Botão Esquerda
#define POWER_FAIL_PIN      25          // Falha de energia (optoacoplador)

// DAC Pins
#define DAC1_PIN            26          // GPIO26 - DAC1
#define DAC2_PIN            25          // GPIO25 - DAC2 (conflita com POWER_FAIL, veja comentário)

// Outros
#define HSPI2_PIN           33
#define LED_BUILTIN         2

/* ===== DEFINIÇÕES DO MENU ===== */

// Estados do menu
#define MENU_MAIN           0
#define MENU_DEV            1
#define MENU_RUN            2
#define MENU_CALIBRATE      3
#define MENU_SHUTDOWN       4
#define MENU_CAL_LOOP       5
#define MENU_CAL_VOLT       6
#define MENU_CAL_WARNING    7

// Botões (bits)
#define BTN_NONE            0
#define BTN_DIR             1  // Direita
#define BTN_FUN             2  // Função
#define BTN_ESQ             4  // Esquerda

// Tempo para hold (em ticks)
#define BTN_HOLD_TIME       50  // ~5 segundos em 10Hz

/* ===== CONFIGURAÇÕES FREEITOS ===== */
#define WEBSERVER_TASK_STACK_SIZE   10000
#define WEBSERVER_TASK_PRIORITY     1
#define WEBSERVER_TASK_CORE         0   // Core 0 (PRO_CPU)

/* ===== TIMEOUTS E DELAYS ===== */
#define BOOT_DELAY_MS       100
#define DUMP_SD_INTERVAL    60000       // 60 segundos
#define WATCHDOG_TIMEOUT_MS (DUMP_SD_INTERVAL * 3)

/* ===== STATUS DO SISTEMA ===== */
typedef struct {
    uint8_t lcd : 1;
    uint8_t reles : 1;
    uint8_t rtc : 1;
    uint8_t a_1115A : 1;
    uint8_t a_1115B : 1;
    uint8_t a_1115C : 1;
    uint8_t a_1115D : 1;
    uint8_t a_1256 : 1;
    uint8_t gfx0 : 1;
    uint8_t gfx1 : 1;
    uint8_t gfx2 : 1;
    uint8_t sd_card : 1;
    uint8_t state_file : 1;
    uint8_t config_file : 1;
    uint8_t int_flash : 1;           // LittleFS
    uint8_t ext_flash : 1;           // External Flash
} system_status_t;

#endif // HW_CONFIG_H
