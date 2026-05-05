#include <stdio.h>
#include <string.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#include <esp_log.h>
#include <esp_err.h>
#include <esp_task_wdt.h>
#include <driver/gpio.h>

#include "hw_config.h"
#include "hw_init.h"

static const char *TAG = "ePAC_MAIN";

// Global system status
system_status_t sysStatus = {0};

// Semaphore para SD Card access
SemaphoreHandle_t sdMutex = NULL;

/* ===== FUNÇÃO AUXILIAR DE LOG ===== */
void log_println(const char *msg)
{
    printf("%s\n", msg);
}

void log_print(const char *msg)
{
    printf("%s", msg);
}

/* ===== FUNÇÃO DE ERRO FATAL ===== */
void fatal_error(void)
{
    ESP_LOGE(TAG, "ERRO FATAL!");
    while (1) {
        gpio_set_level(LED_BUILTIN, 1);
        vTaskDelay(pdMS_TO_TICKS(200));
        gpio_set_level(LED_BUILTIN, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

/* ===== INICIALIZAÇÃO GERAL DO HARDWARE (FASE 1) ===== */
esp_err_t hw_init_all(void)
{
    ESP_LOGI(TAG, "=== FASE 1: Inicializando Hardware ===\n");

    // 1. Inicializa GPIO básico (botões, LED, power fail)
    log_print("GPIO...");
    esp_err_t err = hw_init_gpio();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        sysStatus.reles = 0;
        return err;
    }
    log_println(" OK");

    // 2. Inicializa barramento I2C
    log_print("I2C...");
    err = hw_init_i2c();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        return err;
    }
    log_println(" OK");

    // 3. Inicializa LCD
    log_print("LCD...");
    err = hw_init_lcd();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        // LCD não é crítico, continua mesmo com erro
    } else {
        log_println(" OK");
        sysStatus.lcd = 1;
    }

    // 4. Inicializa módulo de relés
    log_print("Relés (PCF8574)...");
    err = hw_init_reles();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        // Relés não são críticos, continua mesmo com erro
    } else {
        log_println(" OK");
        sysStatus.reles = 1;
    }

    // 5. Inicializa RTC
    log_print("RTC...");
    err = hw_init_rtc();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        // RTC não é crítico, continua mesmo com erro
    } else {
        log_println(" OK");
        sysStatus.rtc = 1;
    }

    // 6. Inicializa conversores ADS1115
    log_print("ADS1115A...");
    err = hw_init_ads1115(ADS1115A_I2C_ADDR);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.a_1115A = 1;
    }

    log_print("ADS1115B...");
    err = hw_init_ads1115(ADS1115B_I2C_ADDR);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.a_1115B = 1;
    }

    log_print("ADS1115C...");
    err = hw_init_ads1115(ADS1115C_I2C_ADDR);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.a_1115C = 1;
    }

    log_print("ADS1115D...");
    err = hw_init_ads1115(ADS1115D_I2C_ADDR);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.a_1115D = 1;
    }

    // 7. Inicializa barramento SPI
    log_print("SPI...");
    err = hw_init_spi();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        return err;
    }
    log_println(" OK");

    // 8. Inicializa ADS1256 (SPI)
    log_print("ADS1256...");
    err = hw_init_ads1256();
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.a_1256 = 1;
    }

    // 9. Inicializa SD Card
    log_print("SD Card...");
    err = hw_init_sdcard();
    if (err != ESP_OK) {
        log_println(" ERRO!");
        // SD não é crítico inicialmente
    } else {
        log_println(" OK");
        sysStatus.sd_card = 1;
    }

    // 10. Inicializa displays GFX
    log_print("Display GFX[0]...");
    err = hw_init_gfx(0);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.gfx0 = 1;
    }

    log_print("Display GFX[1]...");
    err = hw_init_gfx(1);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.gfx1 = 1;
    }

    log_print("Display GFX[2]...");
    err = hw_init_gfx(2);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
        sysStatus.gfx2 = 1;
    }

    // 11. Configura interrupção de falha de energia
    log_print("Power Fail Interrupt...");
    err = hw_init_power_fail_interrupt();
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
    }

    // 12. Configura Hardware Watchdog
    log_print("Hardware Watchdog...");
    err = hw_init_watchdog(WATCHDOG_TIMEOUT_MS);
    if (err != ESP_OK) {
        log_println(" ERRO!");
    } else {
        log_println(" OK");
    }

    ESP_LOGI(TAG, "\n=== HARDWARE PRONTO ===\n");
    return ESP_OK;
}

/* ===== LOOP PRINCIPAL (PLACEHOLDER) ===== */
void app_main(void)
{
    // Cria semáforo para SD Card
    sdMutex = xSemaphoreCreateMutex();
    if (sdMutex == NULL) {
        ESP_LOGE(TAG, "Falha ao criar semáforo de SD Card");
        fatal_error();
    }

    // Inicializa hardware (Fase 1)
    esp_err_t err = hw_init_all();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha crítica na inicialização de hardware");
        fatal_error();
    }

    // LED de inicialização completa
    gpio_set_level(LED_BUILTIN, 1);
    vTaskDelay(pdMS_TO_TICKS(500));
    gpio_set_level(LED_BUILTIN, 0);

    log_println("\n=== Fase 2: I2C, LCD e relés básicos configurados ===\n");
    log_println("Próxima etapa: portar menu, navegação e lógica de captura");

    // Loop infinito de validação inicial; a lógica principal virá na Fase 2
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}