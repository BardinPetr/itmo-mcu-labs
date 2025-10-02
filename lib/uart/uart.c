#include "uart.h"

#include <board.h>
#include <stdio.h>
#include <string.h>

// for irq to find driver

static UART_Driver *uart_drivers[MAX_UART_INSTANCES];
static uint8_t uart_driver_count = 0;

static UART_Driver *get_by_uart(UART_HandleTypeDef *huart) {
    for (uint8_t i = 0; i < uart_driver_count; i++)
        if (uart_drivers[i]->huart == huart)
            return uart_drivers[i];
    return NULL;
}

// setup

void UART_init(UART_Driver *self, UART_HandleTypeDef *huart, UART_Mode mode, UARTCallback cb) {
    self->huart = huart;
    self->receive_callback = cb;
    self->tx_busy = 0;

    CB_init(&self->rx_buf, self->rx_mem, UART_BUFFER_SIZE);
    CB_init(&self->tx_buf, self->tx_mem, UART_BUFFER_SIZE);

    if (uart_driver_count < MAX_UART_INSTANCES)
        uart_drivers[uart_driver_count++] = self;

    UART_mode(self, mode);
}

// for irq

static void schedule_rx(UART_Driver *self) {
    if (self->mode == UART_MODE_POLL) return;
    HAL_UART_Receive_IT(self->huart, &self->tmp_buf[0], 1);
}

static void schedule_tx(UART_Driver *self) {
    if (self->mode == UART_MODE_POLL) return;
    if (CB_empty(&self->tx_buf) || self->tx_busy) return;
    CB_pop(&self->tx_buf, &self->tmp_buf[1]);
    HAL_UART_Transmit_IT(self->huart, &self->tmp_buf[1], 1);
    self->tx_busy = 1;
}

void UART_mode(UART_Driver *self, UART_Mode mode) {
    printf("uart mode set to %s\n", mode == UART_MODE_POLL ? "POLLING" : "INTERRUPT");
    self->mode = mode;
    self->tx_busy = 0;
    if (mode == UART_MODE_INT) {
        HAL_NVIC_EnableIRQ(BRD_UART_IRQ);
        schedule_rx(self);
        schedule_tx(self);
    } else {
        HAL_UART_AbortReceive_IT(self->huart);
        HAL_UART_AbortTransmit_IT(self->huart);
        HAL_NVIC_DisableIRQ(BRD_UART_IRQ);
    }
}

// pooling

void UART_update(UART_Driver *self) {
    if (self->mode == UART_MODE_POLL) {
        uint8_t receivedByte;
        while (HAL_UART_Receive(self->huart, &receivedByte, 1, 10) == HAL_OK)
            CB_push(&self->rx_buf, receivedByte);

        while (!CB_empty(&self->tx_buf)) {
            uint8_t x = CB_peek(&self->tx_buf);
            if (HAL_UART_Transmit(self->huart, &x, 1, 1) == HAL_OK)
                CB_pop(&self->tx_buf, &x);
            else
                break;
        }
    }

    uint32_t avail = UART_avail(self);
    if (avail && self->receive_callback) self->receive_callback(avail);
}


// write part

void UART_write(UART_Driver *self, const char *str) {
    while (*str) UART_putc(self, *str++);
}

void UART_putc(UART_Driver *self, char c) {
    CB_push(&self->tx_buf, c);
    schedule_tx(self);
}

// read part

uint32_t UART_avail(UART_Driver *self) {
    return CB_avail(&self->rx_buf);
}

uint8_t UART_read(UART_Driver *self) {
    uint8_t ch;
    if (CB_pop(&self->rx_buf, &ch)) return ch;
    return 0;
}

uint8_t UART_read_blocking(UART_Driver *self) {
    while (!UART_avail(self));
    return UART_read(self);
}

// irq

void UART_IRQHandler(UART_Driver *self) {
    HAL_UART_IRQHandler(self->huart);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    UART_Driver *drv = get_by_uart(huart);
    if (drv == NULL) return;
    if (drv->mode == UART_MODE_POLL) return;
    CB_push(&drv->rx_buf, drv->tmp_buf[0]);
    schedule_rx(drv);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    UART_Driver *drv = get_by_uart(huart);
    if (drv == NULL) return;
    if (drv->mode == UART_MODE_POLL) return;
    drv->tx_busy = 0;
    schedule_tx(drv);
}

// for printf

int _write(int file, char *ptr, int len) {
    for (uint32_t i = 0; i < len; i++) UART_putc(uart_drivers[0], *ptr++);
    return len;
}
