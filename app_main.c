#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "ultrasonic.h"

// --- BIBLIOTECAS PARA MQTT E REDE ---
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "mqtt_client.h"
#include "protocol_examples_common.h"


// --- CONFIGURAÇÕES DA LIXEIRA ---
static const char *TAG = "LIXEIRA_INTELIGENTE_V4";
#define TRIGGER_GPIO                 32
#define ECHO_GPIO                    35
#define LED_BUILTIN_GPIO             2
#define MAX_DISTANCE_CM              500 
#define DISTANCIA_LIXEIRA_CHEIA_CM   10

// --- TÓPICO MQTT ---
#define MQTT_TOPIC_STATUS            "lixeira/01/status" 


// --- VARIÁVEIS GLOBAIS ---
static esp_mqtt_client_handle_t client = NULL;


void medidor_lixo_task(void *pvParameters)
{
    ultrasonic_sensor_t sensor = {
        .trigger_pin = TRIGGER_GPIO,
        .echo_pin = ECHO_GPIO
    };
    ultrasonic_init(&sensor);

    // --- VARIÁVEIS DE CONTROLE DA LÓGICA ---
    bool estado_confirmado_cheia = false; 
    int leituras_consecutivas_cheia = 0;
    int leituras_consecutivas_vazia = 0;
    const int leituras_necessarias = 3;

    while(true) {
        float distance_m, distance_cm;
        esp_err_t res = ultrasonic_measure(&sensor, MAX_DISTANCE_CM, &distance_m);

        if (res != ESP_OK) {
            ESP_LOGE(TAG, "Falha ao ler o sensor! Resetando contadores.");
            leituras_consecutivas_cheia = 0;
            leituras_consecutivas_vazia = 0;
            vTaskDelay(pdMS_TO_TICKS(15000));
            continue;
        }
        
        distance_cm = distance_m * 100;
        bool leitura_atual_cheia = (distance_cm < DISTANCIA_LIXEIRA_CHEIA_CM);

        // --- LÓGICA DE DECISÃO ---

        // CASO 1: A lixeira está confirmada como CHEIA.
        if (estado_confirmado_cheia) {
            if (!leitura_atual_cheia) { // Se a leitura atual for "vazia"...
                leituras_consecutivas_vazia++;
                leituras_consecutivas_cheia = 0;
            } else { // Se continuar cheia...
                leituras_consecutivas_vazia = 0; // Apenas zera o contador oposto
            }
        } 
        // CASO 2: A lixeira está confirmada como VAZIA.
        else {
            if (leitura_atual_cheia) { // Se a leitura atual for "cheia"...
                leituras_consecutivas_cheia++;
                leituras_consecutivas_vazia = 0;
            } else { // Se continuar vazia...
                leituras_consecutivas_cheia = 0; // Apenas zera o contador oposto
            }
        }

        // --- LÓGICA DE PUBLICAÇÃO ---

        // Se confirmou o estado CHEIA e o último estado era VAZIA
        if (leituras_consecutivas_cheia >= leituras_necessarias && !estado_confirmado_cheia) {
            ESP_LOGE(TAG, "CONFIRMADO: Lixeira CHEIA. Publicando...");
            esp_mqtt_client_publish(client, MQTT_TOPIC_STATUS, "CHEIA", 0, 1, 0);
            estado_confirmado_cheia = true;
            leituras_consecutivas_cheia = 0; // Zera para o próximo ciclo
        }
        // Se confirmou o estado VAZIA e o último estado era CHEIA
        else if (leituras_consecutivas_vazia >= leituras_necessarias && estado_confirmado_cheia) {
            ESP_LOGW(TAG, "CONFIRMADO: Lixeira VAZIA. Publicando...");
            esp_mqtt_client_publish(client, MQTT_TOPIC_STATUS, "OK", 0, 1, 0);
            estado_confirmado_cheia = false;
            leituras_consecutivas_vazia = 0; // Zera para o próximo ciclo
        }

        // --- LÓGICA DO TEMPO DE ESPERA ---
        
        int proximo_delay_ms = 15000; // Padrão é 15 segundos (ocioso)
        // Se estiver no meio de uma transição (contadores > 0), muda para 5 segundos
        if (leituras_consecutivas_cheia > 0 || leituras_consecutivas_vazia > 0) {
            proximo_delay_ms = 5000;
        }

        ESP_LOGI(TAG, "Dist: %.2fcm | Estado: %s | Próximo ciclo em %dms",
                 distance_cm, estado_confirmado_cheia ? "CHEIA" : "OK", proximo_delay_ms);

        vTaskDelay(pdMS_TO_TICKS(proximo_delay_ms));
    }
}


// --- GERENCIADOR MQTT: RECEBE O ESTADO E CONTROLA O LED ---
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT conectado. Se inscrevendo no tópico de status...");
        esp_mqtt_client_subscribe(client, MQTT_TOPIC_STATUS, 0);
        break;

    case MQTT_EVENT_DATA:
        if (strncmp(event->topic, MQTT_TOPIC_STATUS, event->topic_len) == 0) {
            if (strncmp(event->data, "CHEIA", event->data_len) == 0) {
                ESP_LOGW(TAG, "ESTADO RECEBIDO DA REDE: CHEIA. Ligando LED de alerta.");
                gpio_set_level(LED_BUILTIN_GPIO, 1);
            } else if (strncmp(event->data, "OK", event->data_len) == 0) {
                ESP_LOGI(TAG, "ESTADO RECEBIDO DA REDE: OK. Desligando LED.");
                gpio_set_level(LED_BUILTIN_GPIO, 0);
            }
        }
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT desconectado");
        break;
    
    default:
        ESP_LOGD(TAG, "Outro evento MQTT id:%d", event->event_id);
        break;
    }
}

// --- FUNÇÃO DE INICIALIZAÇÃO DO MQTT ---
static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_BROKER_URL,
    };
    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

// --- app_main: INICIALIZA TUDO ---
void app_main(void)
{
    ESP_LOGI(TAG, "Inicializando sistema da Lixeira Inteligente v4...");
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(example_connect());

    gpio_reset_pin(LED_BUILTIN_GPIO);
    gpio_set_direction(LED_BUILTIN_GPIO, GPIO_MODE_OUTPUT);

    mqtt_app_start();
    xTaskCreate(medidor_lixo_task, "medidor_lixo_task", 1024 * 4, NULL, 5, NULL);
}