#include <stdio.h>
#include <string.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#include <esp_log.h>
#include <esp_err.h>
#include <esp_task_wdt.h>
#include <driver/gpio.h>

#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_http_server.h>
#include <nvs_flash.h>

#include "hw_config.h"
#include "hw_init.h"
#include "menu.h"

static const char *TAG = "ePAC_MAIN";

// Global system status
system_status_t sysStatus = {0};

// Semaphore para SD Card access
SemaphoreHandle_t sdMutex = NULL;

// HTTP server handle
httpd_handle_t server = NULL;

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

// Handler para página principal
static esp_err_t root_handler(httpd_req_t *req)
{
    const char *html = "<!DOCTYPE html>"
        "<html><head>"
        "<title>ePAC Control</title>"
        "<meta name='viewport' content='width=device-width, initial-scale=1'>"
        "<style>"
        "body{font-family:Arial;text-align:center;margin:20px;}"
        "h1{color:#333;}"
        ".button{display:inline-block;padding:15px 30px;margin:10px;"
        "font-size:18px;border:none;border-radius:5px;cursor:pointer;}"
        ".btn-dir{background:#4CAF50;color:white;}"
        ".btn-fun{background:#2196F3;color:white;}"
        ".btn-esq{background:#f44336;color:white;}"
        ".status{margin:20px;padding:10px;border:1px solid #ccc;border-radius:5px;}"
        "</style>"
        "</head><body>"
        "<h1>ePAC v4.0 - Controle Remoto</h1>"
        "<div class='status'>Menu State: <span id='menu-state'>MAIN</span></div>"
        "<button class='button btn-dir' onclick='sendCommand(\"dir\")'>DIR</button><br>"
        "<button class='button btn-fun' onclick='sendCommand(\"fun\")'>FUN</button><br>"
        "<button class='button btn-esq' onclick='sendCommand(\"esq\")'>ESQ</button><br>"
        "<script>"
        "function sendCommand(cmd) {"
        "  fetch('/cmd/' + cmd)"
        "    .then(r => {"
        "      if (!r.ok) throw new Error('HTTP ' + r.status);"
        "      return r.text();"
        "    })"
        "    .then(data => {"
        "      document.getElementById('menu-state').textContent = data;"
        "    })"
        "    .catch(err => {"
        "      console.error('Falha comando:', err);"
        "      document.getElementById('menu-state').textContent = 'ERROR';"
        "    });"
        "}"
        "setInterval(() => {"
        "  fetch('/status')"
        "    .then(r => r.text())"
        "    .then(data => {"
        "      document.getElementById('menu-state').textContent = data;"
        "    })"
        "    .catch(err => {"
        "      console.error('Falha status:', err);"
        "    });"
        "}, 1000);"
        "</script>"
        "</body></html>";

    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html, strlen(html));
    return ESP_OK;
}

static esp_err_t cmd_common_handler(httpd_req_t *req, uint8_t simulated_button)
{
    const char *cmd_name = (simulated_button == BTN_DIR) ? "dir" :
                           (simulated_button == BTN_FUN) ? "fun" :
                           (simulated_button == BTN_ESQ) ? "esq" : "unknown";
    ESP_LOGI(TAG, "Comando recebido: %s", cmd_name);

    // Simular botão pressionado
    button_state = simulated_button;
    button_hold = false;
    button_timer = 0;

    // Processar navegação
    menu_navigate();

    // Reset para próximo comando
    button_state = BTN_NONE;

    const char *menu_names[] = {"MAIN", "DEV", "RUN", "CALIBRATE", "SHUTDOWN",
                               "CAL_LOOP", "CAL_VOLT", "CAL_WARNING"};
    const char *current_state = menu_names[menu_state];

    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, current_state, strlen(current_state));
    return ESP_OK;
}

// Handler para comando DIR
static esp_err_t cmd_dir_handler(httpd_req_t *req)
{
    return cmd_common_handler(req, BTN_DIR);
}

// Handler para comando FUN
static esp_err_t cmd_fun_handler(httpd_req_t *req)
{
    return cmd_common_handler(req, BTN_FUN);
}

// Handler para comando ESQ
static esp_err_t cmd_esq_handler(httpd_req_t *req)
{
    return cmd_common_handler(req, BTN_ESQ);
}

// Handler para status
static esp_err_t status_handler(httpd_req_t *req)
{
    const char *menu_names[] = {"MAIN", "DEV", "RUN", "CALIBRATE", "SHUTDOWN",
                               "CAL_LOOP", "CAL_VOLT", "CAL_WARNING"};
    const char *current_state = menu_names[menu_state];

    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, current_state, strlen(current_state));
    return ESP_OK;
}

/* ===== INICIALIZAÇÃO WIFI AP ===== */
esp_err_t wifi_init_ap(void)
{
    ESP_LOGI(TAG, "Inicializando WiFi AP...");

    // Criar interface de rede AP
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = "ePAC-Control",
            .ssid_len = strlen("ePAC-Control"),
            .channel = 1,
            .password = "12345678",
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi AP inicializado: SSID=ePAC-Control, PASS=12345678");
    ESP_LOGI(TAG, "IP do servidor: 192.168.4.1");

    return ESP_OK;
}

/* ===== INICIALIZAÇÃO DO SERVIDOR HTTP ===== */
esp_err_t http_server_init(void)
{
    ESP_LOGI(TAG, "Inicializando servidor HTTP...");

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 8;

    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao iniciar servidor HTTP: %s", esp_err_to_name(ret));
        return ret;
    }

    // Registrar handlers
    httpd_uri_t root_uri = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = root_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &root_uri);

    httpd_uri_t cmd_dir_uri = {
        .uri       = "/cmd/dir",
        .method    = HTTP_GET,
        .handler   = cmd_dir_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &cmd_dir_uri);

    httpd_uri_t cmd_fun_uri = {
        .uri       = "/cmd/fun",
        .method    = HTTP_GET,
        .handler   = cmd_fun_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &cmd_fun_uri);

    httpd_uri_t cmd_esq_uri = {
        .uri       = "/cmd/esq",
        .method    = HTTP_GET,
        .handler   = cmd_esq_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &cmd_esq_uri);

    httpd_uri_t status_uri = {
        .uri       = "/status",
        .method    = HTTP_GET,
        .handler   = status_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &status_uri);

    ESP_LOGI(TAG, "Servidor HTTP iniciado na porta 80");
    return ESP_OK;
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

void app_main(void)
{
    printf("=== INICIANDO ePAC v4.0 ===\n");
    ESP_LOGI(TAG, "=== INICIANDO ePAC v4.0 ===");

    esp_err_t err;

    // Inicializar NVS
    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    // Inicializar TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Cria semáforo para SD Card
    sdMutex = xSemaphoreCreateMutex();
    if (sdMutex == NULL) {
        ESP_LOGE(TAG, "Falha ao criar semáforo de SD Card");
        fatal_error();
    }

    // Inicializa hardware (Fase 1)
    err = hw_init_all();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha crítica na inicialização de hardware");
        fatal_error();
    }

    // LED de inicialização completa
    gpio_set_level(LED_BUILTIN, 1);
    vTaskDelay(pdMS_TO_TICKS(500));
    gpio_set_level(LED_BUILTIN, 0);

    ESP_LOGI(TAG, "Hardware inicializado com sucesso!");

    // Inicializar WiFi AP
    err = wifi_init_ap();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar WiFi AP");
        fatal_error();
    }

    // Inicializar HTTP server
    err = http_server_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar HTTP server");
        fatal_error();
    }

    log_println("\n=== Fase 2: WiFi AP e Web Server configurados ===");
    log_println("Conecte-se a rede WiFi 'ePAC-Control' e acesse http://192.168.4.1");
    log_println("Use os botoes na pagina web para controlar o menu.");

    // Inicializar menu
    err = menu_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar menu");
        fatal_error();
    }

    // Exibir menu inicial
    menu_refresh_display();

    // Criar task para menu (10Hz)
    xTaskCreate(menu_task, "menu_task", 2048, NULL, 5, NULL);

    // Loop principal
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));  // 1Hz
    }
}