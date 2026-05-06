#ifndef MENU_H
#define MENU_H

#include "hw_config.h"
#include "esp_err.h"

/* ===== ESTRUTURA DO MENU ===== */

/**
 * @brief Estado atual do menu
 */
extern uint8_t menu_state;

/**
 * @brief Estado dos botões (bits: 4=esq, 2=fun, 1=dir)
 */
extern uint8_t button_state;

/**
 * @brief Flag de hold (botão pressionado por tempo longo)
 */
extern bool button_hold;

/**
 * @brief Contador de tempo do botão pressionado
 */
extern uint8_t button_timer;

/**
 * @brief Inicializa o sistema de menu
 * @return ESP_OK se sucesso
 */
esp_err_t menu_init(void);

/**
 * @brief Atualiza leitura dos botões
 */
void menu_update_buttons(void);

/**
 * @brief Processa navegação do menu baseada nos botões
 */
void menu_navigate(void);

/**
 * @brief Atualiza exibição do LCD com o menu atual
 */
void menu_refresh_display(void);

/**
 * @brief Processa entrada serial para controle do menu (0-7)
 */
void menu_process_serial_input(char input);

/**
 * @brief Task do menu que atualiza botões periodicamente
 * @param pvParameters Parâmetros da task (não usado)
 */
void menu_task(void *pvParameters);

#endif // MENU_H