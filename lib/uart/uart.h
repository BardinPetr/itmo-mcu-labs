#ifndef UART_H
#define UART_H

#define MAX_UART_INSTANCES 8
#define UART_BUFFER_SIZE 256

#include "stm32f4xx_hal.h"
#include <cbuffer.h>

typedef enum { UART_MODE_POLLING, UART_MODE_IRQ } UART_Mode;

typedef void (*UARTCallback)(uint32_t len);

typedef struct {
    UART_HandleTypeDef *huart;
    UART_Mode mode;

    uint8_t rx_mem[UART_BUFFER_SIZE];
    uint8_t tx_mem[UART_BUFFER_SIZE];
    CircularBuffer rx_buf;
    CircularBuffer tx_buf;
    uint8_t tmp_buf[2];
    bool tx_busy;

    UARTCallback receive_callback;
} UART_Driver;

void UART_init(UART_Driver *self, UART_HandleTypeDef *huart, UART_Mode mode, UARTCallback cb);

void UART_mode(UART_Driver *self, UART_Mode mode);

void UART_update(UART_Driver *self);

void UART_putc(UART_Driver *self, char ch);

void UART_write(UART_Driver *self, const char *str);

uint8_t UART_read(UART_Driver *self);

uint8_t UART_read_blocking(UART_Driver *self);

uint32_t UART_avail(UART_Driver *self);

#endif //UART_H
