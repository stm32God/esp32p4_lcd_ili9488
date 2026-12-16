#ifndef __UART_H_
#define	__UART_H_
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "cJSON.h"
#include <stdbool.h>
#include "driver/uart.h"
#include "shared.h"
extern void dtu_send_string(const char *str);
#define UART_DTU_NUM        UART_NUM_2
#define UART_DTU_TX_PIN     17//这里搞很久
#define UART_DTU_RX_PIN     16
#define UART_DTU_BAUD       115200
#define UART_BUF_SIZE         1024

void dtu_receive_task(void *arg);
void uart_dtu_init(void);
#endif



