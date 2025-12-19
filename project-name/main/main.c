#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "esp_log.h"

/*
********************************************************************************
* DEFINES
********************************************************************************
*/

// Pinout
#define PIN_INPUT_SENSOR  GPIO_NUM_9  
#define PIN_OUTPUT_MOTOR  GPIO_NUM_13

#define GPIO_INPUT_PIN_SEL  (1ULL << PIN_INPUT_SENSOR)
#define GPIO_OUTPUT_PIN_SEL (1ULL << PIN_OUTPUT_MOTOR)

//UART Configs
#define UART_TX_PIN         GPIO_NUM_17
#define UART_RX_PIN         GPIO_NUM_16

#define UART_BAUD_RATE      115200
#define BUF_SIZE            1024
#define UART_PORT_NUM       UART_NUM_2

// Problem logic
#define MOTOR_ON_TIME_MS    10000 
#define DEBOUNCE_DELAY_MS   500
#define TAG                 "MOTOR_CONTROLLER"

/*
********************************************************************************
* Variables
********************************************************************************
*/

uint32_t motor_start_time = 0;
uint32_t last_debounce_time = 0;
bool motor_on = false;
int last_button_state = 1;

/*
********************************************************************************
* Helpers
********************************************************************************
*/


void init_uart_rs232() {
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    
    ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, BUF_SIZE, 0, 0, NULL, 0));
    ESP_LOGI(TAG, "UART2 RS232 Initilized TX=%d, RX=%d", UART_TX_PIN, UART_RX_PIN);
}

void send_rs232_msg(const char* msg) {
    uart_write_bytes(UART_PORT_NUM, msg, strlen(msg));
    uart_write_bytes(UART_PORT_NUM, "\r\n", 2);
}

uint32_t millis() {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

void turn_motor_on() {
    gpio_set_level(PIN_OUTPUT_MOTOR, 1);
    motor_on = true;
    motor_start_time = millis();
    ESP_LOGI(TAG, "Motor ON");
}

void turn_motor_off() {
    gpio_set_level(PIN_OUTPUT_MOTOR, 0);
    motor_on = false;
    ESP_LOGI(TAG, "Motor OFF");
}

/*
********************************************************************************
* Setup
********************************************************************************
*/
void setup_gpio() {
    gpio_config_t io_conf_out = {};
    io_conf_out.intr_type = GPIO_INTR_DISABLE;
    io_conf_out.mode = GPIO_MODE_OUTPUT;
    io_conf_out.pin_bit_mask = GPIO_OUTPUT_PIN_SEL;
    io_conf_out.pull_down_en = 0;
    io_conf_out.pull_up_en = 0;
    gpio_config(&io_conf_out);

    gpio_config_t io_conf_in = {};
    io_conf_in.intr_type = GPIO_INTR_DISABLE;
    io_conf_in.mode = GPIO_MODE_INPUT;
    io_conf_in.pin_bit_mask = GPIO_INPUT_PIN_SEL;
    io_conf_in.pull_down_en = 0;
    io_conf_in.pull_up_en = 0;
    gpio_config(&io_conf_in);

    gpio_set_level(PIN_OUTPUT_MOTOR, 0);
}

/*
********************************************************************************
* Main
********************************************************************************
*/
void app_main(void)
{
    setup_gpio();
    while (1) {
        int button_read = gpio_get_level(PIN_INPUT_SENSOR);

        if (button_read != last_button_state) {
            last_debounce_time = millis();
        }

        if ((millis() - last_debounce_time) > DEBOUNCE_DELAY_MS) {
            

            if (button_read == 0 && !motor_on) {
                turn_motor_on();
            }

            else if (button_read == 0 && motor_on) {
                motor_start_time = millis();
            }
        }

        last_button_state = button_read;


        if (motor_on) {
            if ((millis() - motor_start_time) >= MOTOR_ON_TIME_MS) {
                turn_motor_off();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}