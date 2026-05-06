#include "menu.h"
#include "hw_config.h"
#include "hw_init.h"
#include <driver/gpio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>

static const char *TAG = "MENU";

// Textos do menu (baseado no original)
static const char *menu_texts[][2] = {
    {"   e-PAC v4.0   ", "<    TESTES    >"},     // MENU_MAIN
    {"    DEV POR:    ", "ANDRE CRESCENZO "},     // MENU_DEV
    {"N00000 000:00:00", "A0C0+000.0000000"},    // MENU_RUN
    {"   e-PAC v4.0   ", "<   CALIBRAR   >"},     // MENU_CALIBRATE
    {"    DESLIGAR    ", "<SIM>      <NAO>"},     // MENU_SHUTDOWN
    {"    CALIBRAR    ", "<  4..20 LOOP  >"},    // MENU_CAL_LOOP
    {"    CALIBRAR    ", "<   VOLTAGEM   >"},    // MENU_CAL_VOLT
    {" ATENCAO! PARE O", "DATALOG P/ CALIB"}      // MENU_CAL_WARNING
};

// Tabela de navegação do menu (simplificada)
static const uint8_t menu_nav[8][8] = {
    // Estados: 0=main, 1=dev, 2=run, 3=cal, 4=shutdown, 5=cal_loop, 6=cal_volt, 7=warning
    // Botões: none, dir(1), fun(2), esq(4), hold_dir(1+8), hold_fun(2+8), hold_esq(4+8)
    {0, 3, 2, 3, 3, 0, 0, 2},  // MENU_MAIN
    {1, 1, 0, 1, 1, 0, 1, 2},  // MENU_DEV
    {2, 2, 2, 2, 2, 0, 2, 2},  // MENU_RUN
    {3, 0, 5, 3, 0, 3, 3, 2},  // MENU_CALIBRATE
    {4, 1, 4, 4, 0, 0, 4, 2},  // MENU_SHUTDOWN
    {5, 6, 7, 5, 4, 3, 5, 2},  // MENU_CAL_LOOP
    {6, 4, 7, 6, 5, 3, 6, 2},  // MENU_CAL_VOLT
    {7, 7, 3, 7, 7, 3, 7, 2}   // MENU_CAL_WARNING
};

// Variáveis globais
uint8_t menu_state = MENU_MAIN;
uint8_t button_state = BTN_NONE;
bool button_hold = false;
uint8_t button_timer = 0;

/**
 * @brief Lê o estado atual dos botões GPIO
 * @return Estado dos botões (bits: 4=esq, 2=fun, 1=dir)
 */
static uint8_t read_buttons(void)
{
    uint8_t state = BTN_NONE;

    if (gpio_get_level(BUTTON_ESQ_PIN) == 0) {
        state |= BTN_ESQ;
    }
    if (gpio_get_level(BUTTON_FUN_PIN) == 0) {
        state |= BTN_FUN;
    }
    if (gpio_get_level(BUTTON_DIR_PIN) == 0) {
        state |= BTN_DIR;
    }

    return state;
}

esp_err_t menu_init(void)
{
    menu_state = MENU_MAIN;
    button_state = BTN_NONE;
    button_hold = false;
    button_timer = 0;

    ESP_LOGI(TAG, "Menu inicializado");
    return ESP_OK;
}

void menu_update_buttons(void)
{
    uint8_t new_state = read_buttons();

    if (button_state == new_state) {
        // Mesmo estado, incrementar timer se botão pressionado
        if (new_state != BTN_NONE && button_timer < BTN_HOLD_TIME) {
            button_timer++;
            if (button_timer >= BTN_HOLD_TIME) {
                button_hold = true;
            }
        }
    } else {
        // Estado mudou
        if (button_state != BTN_NONE && new_state == BTN_NONE) {
            // Botão foi solto, processar navegação
            menu_navigate();
        }

        button_state = new_state;
        button_timer = 0;
        button_hold = false;
    }
}

void menu_navigate(void)
{
    uint8_t nav_index = button_state;
    if (button_hold) {
        nav_index += 8;  // Hold buttons
    }

    if (nav_index < 8) {
        uint8_t new_state = menu_nav[menu_state][nav_index];
        if (new_state != menu_state) {
            ESP_LOGI(TAG, "Menu: %d -> %d (btn=%d, hold=%d)",
                     menu_state, new_state, button_state, button_hold);
            menu_state = new_state;
            menu_refresh_display();
        }
    }
}

void menu_refresh_display(void)
{
    if (menu_state >= sizeof(menu_texts) / sizeof(menu_texts[0])) {
        ESP_LOGE(TAG, "Estado de menu inválido: %d", menu_state);
        return;
    }

    // Para MENU_RUN, mostrar dados simulados por enquanto
    if (menu_state == MENU_RUN) {
        // Simular dados de execução
        char line0[17];
        char line1[17];
        static uint32_t run_counter = 0;
        run_counter++;

        snprintf(line0, sizeof(line0), "N%05lu 000:00:00", run_counter % 100000);
        snprintf(line1, sizeof(line1), "A0C0+000.0000000");

        // Enviar para LCD (implementar função no hw_init.c)
        extern esp_err_t lcd_set_cursor(uint8_t row, uint8_t col);
        extern esp_err_t lcd_print(const char *text);

        lcd_set_cursor(0, 0);
        lcd_print(line0);
        lcd_set_cursor(1, 0);
        lcd_print(line1);
    } else {
        // Menu normal
        extern esp_err_t lcd_set_cursor(uint8_t row, uint8_t col);
        extern esp_err_t lcd_print(const char *text);

        lcd_set_cursor(0, 0);
        lcd_print(menu_texts[menu_state][0]);
        lcd_set_cursor(1, 0);
        lcd_print(menu_texts[menu_state][1]);
    }
}

void menu_process_serial_input(char input)
{
    // Processa entrada serial 0-7 como botões
    uint8_t simulated_button = BTN_NONE;
    bool simulated_hold = false;

    switch (input) {
        case '0': simulated_button = BTN_NONE; break;
        case '1': simulated_button = BTN_DIR; break;
        case '2': simulated_button = BTN_FUN; break;
        case '4': simulated_button = BTN_ESQ; break;
        case '3': simulated_button = BTN_DIR; simulated_hold = true; break;  // DIR + hold
        case '5': simulated_button = BTN_FUN; simulated_hold = true; break;  // FUN + hold
        case '6': simulated_button = BTN_ESQ; simulated_hold = true; break;  // ESQ + hold
        case '7': simulated_button = BTN_DIR | BTN_FUN | BTN_ESQ; break;      // Todos
        default:
            ESP_LOGW(TAG, "Entrada serial inválida: %c", input);
            return;
    }

    // Simular pressão e soltura do botão
    button_state = simulated_button;
    button_hold = simulated_hold;
    button_timer = simulated_hold ? BTN_HOLD_TIME : 0;

    ESP_LOGI(TAG, "Serial input: %c -> btn=%d, hold=%d", input, button_state, button_hold);

    // Processar navegação
    menu_navigate();

    // Reset para próximo input
    button_state = BTN_NONE;
    button_hold = false;
    button_timer = 0;
}

/* ===== TASK DO MENU ===== */
void menu_task(void *pvParameters) {
    while (1) {
        menu_update_buttons();
        vTaskDelay(pdMS_TO_TICKS(100));  // 10Hz
    }
}