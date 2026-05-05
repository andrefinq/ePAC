#include "hw_init.h"
#include "hw_config.h"

#include <driver/gpio.h>
#include <driver/i2c.h>
#include <driver/spi_master.h>
#include <esp_log.h>
#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "HW_INIT";

#define LCD_BACKLIGHT    0x08
#define LCD_ENABLE       0x04
#define LCD_RW           0x02
#define LCD_RS           0x01

static const uint8_t lcd_line_addresses[] = {0x80, 0xC0};

static esp_err_t i2c_probe_address(uint8_t address)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (address << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);
    esp_err_t err = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(cmd);
    return err;
}

static esp_err_t i2c_write_byte(uint8_t address, uint8_t value)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (address << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(cmd, value, true);
    i2c_master_stop(cmd);
    esp_err_t err = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    return err;
}

static esp_err_t lcd_write_4bits(uint8_t data)
{
    return i2c_write_byte(LCD_I2C_ADDR, data | LCD_BACKLIGHT);
}

static esp_err_t lcd_pulse(uint8_t data)
{
    esp_err_t err = lcd_write_4bits(data | LCD_ENABLE);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    err = lcd_write_4bits(data & ~LCD_ENABLE);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    return ESP_OK;
}

static esp_err_t lcd_send(uint8_t value, uint8_t mode)
{
    uint8_t high = (value & 0xF0) | mode | LCD_BACKLIGHT;
    uint8_t low = ((value << 4) & 0xF0) | mode | LCD_BACKLIGHT;
    esp_err_t err = lcd_pulse(high);
    if (err != ESP_OK) {
        return err;
    }
    return lcd_pulse(low);
}

static esp_err_t lcd_command(uint8_t cmd)
{
    return lcd_send(cmd, 0);
}

static esp_err_t lcd_write_char(char c)
{
    return lcd_send((uint8_t)c, LCD_RS);
}

static esp_err_t lcd_clear(void)
{
    esp_err_t err = lcd_command(0x01);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(2));
    return ESP_OK;
}

static esp_err_t lcd_set_cursor(uint8_t row, uint8_t col)
{
    if (row > 1) {
        return ESP_FAIL;
    }
    return lcd_command(lcd_line_addresses[row] + col);
}

static esp_err_t lcd_print(const char *text)
{
    while (*text) {
        esp_err_t err = lcd_write_char(*text++);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}

static esp_err_t i2c_bus_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_FREQ_HZ,
        .clk_flags = 0,
    };

    esp_err_t err = i2c_param_config(I2C_NUM_0, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao configurar I2C: %s", esp_err_to_name(err));
        return err;
    }

    err = i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao instalar driver I2C: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "I2C inicializado com sucesso (SDA=%d SCL=%d)", I2C_SDA_PIN, I2C_SCL_PIN);
    return ESP_OK;
}

static esp_err_t lcd_begin(void)
{
    vTaskDelay(pdMS_TO_TICKS(50));
    esp_err_t err = lcd_write_4bits(0x30);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(5));
    err = lcd_write_4bits(0x30);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(1));
    err = lcd_write_4bits(0x30);
    if (err != ESP_OK) return err;
    err = lcd_write_4bits(0x20);
    if (err != ESP_OK) return err;

    err = lcd_command(0x28); // Function set: 4-bit, 2 lines, 5x8 dots
    if (err != ESP_OK) return err;
    err = lcd_command(0x08); // Display off
    if (err != ESP_OK) return err;
    err = lcd_clear();
    if (err != ESP_OK) return err;
    err = lcd_command(0x06); // Entry mode set
    if (err != ESP_OK) return err;
    err = lcd_command(0x0C); // Display on, cursor off
    return err;
}

esp_err_t hw_init_i2c(void)
{
    return i2c_bus_init();
}

esp_err_t hw_init_spi(void)
{
    spi_bus_config_t buscfg = {
        .mosi_io_num = SPI_MOSI_PIN,
        .miso_io_num = SPI_MISO_PIN,
        .sclk_io_num = SPI_CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4094,
        .flags = SPICOMMON_BUSFLAG_MASTER,
    };

    esp_err_t err = spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar barramento SPI: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "SPI2 inicializado com sucesso");
    return ESP_OK;
}

esp_err_t hw_init_gpio(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_DIR_PIN) | (1ULL << BUTTON_FUN_PIN) |
                        (1ULL << BUTTON_ESQ_PIN) | (1ULL << POWER_FAIL_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao configurar GPIO de entrada: %s", esp_err_to_name(err));
        return err;
    }

    err = gpio_set_direction(LED_BUILTIN, GPIO_MODE_OUTPUT);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao configurar LED: %s", esp_err_to_name(err));
        return err;
    }

    gpio_set_level(LED_BUILTIN, 0);
    ESP_LOGI(TAG, "GPIO inicializado com sucesso");
    return ESP_OK;
}

esp_err_t hw_init_lcd(void)
{
    esp_err_t err = i2c_probe_address(LCD_I2C_ADDR);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LCD não encontrado no endereço 0x%02X", LCD_I2C_ADDR);
        return err;
    }

    ESP_LOGI(TAG, "LCD detectado em 0x%02X", LCD_I2C_ADDR);
    err = lcd_begin();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar LCD");
        return err;
    }

    lcd_set_cursor(0, 0);
    lcd_print("   e-PAC v3.0   ");
    lcd_set_cursor(1, 0);
    lcd_print("  Fase 2 pronto  ");
    return ESP_OK;
}

esp_err_t hw_init_reles(void)
{
    esp_err_t err = i2c_probe_address(RELES_I2C_ADDR);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Relés (PCF8574) não encontrados no endereço 0x%02X", RELES_I2C_ADDR);
        return err;
    }

    err = i2c_write_byte(RELES_I2C_ADDR, 0x00);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar estado dos relés");
        return err;
    }

    ESP_LOGI(TAG, "Relés (PCF8574) inicializados com sucesso");
    return ESP_OK;
}

esp_err_t hw_init_rtc(void)
{
    esp_err_t err = i2c_probe_address(RTC_I2C_ADDR);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "RTC não encontrado no endereço 0x%02X", RTC_I2C_ADDR);
        return err;
    }

    ESP_LOGI(TAG, "RTC detectado em 0x%02X", RTC_I2C_ADDR);
    return ESP_OK;
}

esp_err_t hw_init_ads1115(uint8_t addr)
{
    esp_err_t err = i2c_probe_address(addr);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ADS1115 não encontrado no endereço 0x%02X", addr);
        return err;
    }

    ESP_LOGI(TAG, "ADS1115 detectado em 0x%02X", addr);
    return ESP_OK;
}

esp_err_t hw_init_ads1256(void)
{
    ESP_LOGI(TAG, "ADS1256 - ainda não implementado na Fase 2");
    return ESP_OK;
}

esp_err_t hw_init_sdcard(void)
{
    ESP_LOGI(TAG, "SD Card - ainda não implementado na Fase 2");
    return ESP_OK;
}

esp_err_t hw_init_gfx(uint8_t gfx_id)
{
    ESP_LOGI(TAG, "Display GFX[%d] - ainda não implementado na Fase 2", gfx_id);
    return ESP_OK;
}

esp_err_t hw_init_power_fail_interrupt(void)
{
    ESP_LOGI(TAG, "Power Fail Interrupt - placeholder (Fase 2 futura)");
    return ESP_OK;
}

esp_err_t hw_init_watchdog(uint32_t timeout_ms)
{
    ESP_LOGI(TAG, "Hardware Watchdog - placeholder (%u ms)", timeout_ms);
    return ESP_OK;
}
