#include "uart.h"

#include <string.h>

static UART_Driver *uart_drivers[MAX_UART_INSTANCES];
static uint8_t uart_driver_count = 0;

void UART_init(UART_Driver *self, UART_HandleTypeDef *huart, UART_Mode mode, UARTCallback cb) {
    self->huart = huart;
    self->mode = mode;
    self->receive_callback = cb;

    CB_init(&self->rx_buf, self->rx_mem, UART_BUFFER_SIZE);
    CB_init(&self->tx_buf, self->tx_mem, UART_BUFFER_SIZE);

    if (uart_driver_count < MAX_UART_INSTANCES)
        uart_drivers[uart_driver_count++] = self;

    UART_mode(self, mode);
}

static void schedule_rx(UART_Driver *self) {
    HAL_UART_Receive_IT(self->huart, &self->tmp_buf[0], 1);
}

static void schedule_tx(UART_Driver *self) {
    if (CB_empty(&self->tx_buf)) return;
    CB_pop(&self->tx_buf, &self->tmp_buf[1]);
    HAL_UART_Transmit_IT(self->huart, &self->tmp_buf[1], 1);
}

void UART_mode(UART_Driver *self, UART_Mode mode) {
    if (mode == UART_MODE_IRQ) {
        __HAL_UART_ENABLE_IT(self->huart, UART_IT_TC);
        schedule_rx(self);
        schedule_tx(self);
    } else {
        __HAL_UART_DISABLE_IT(self->huart, UART_IT_TC);
    }
}

void UART_update(UART_Driver *self) {
    if (self->mode == UART_MODE_POLLING) {
        uint8_t receivedByte;

        while (__HAL_UART_GET_FLAG(self->huart, UART_FLAG_RXNE)) {
            HAL_UART_Receive(self->huart, &receivedByte, 1, 10);
            CB_push(&self->rx_buf, receivedByte);
        }

        while (!CB_empty(&self->tx_buf)) {
            uint8_t x;
            CB_pop(&self->tx_buf, &x);
            HAL_UART_Transmit(self->huart, &x, 1, 10);
        }
    }

    uint32_t avail = UART_avail(self);
    if (avail && self->receive_callback) self->receive_callback(avail);
}


// WRITE PART

void UART_write(UART_Driver *self, const char *str) {
    while (*str) UART_putc(self, *str++);
}

void UART_putc(UART_Driver *self, char c) {
    CB_push(&self->tx_buf, c);
    schedule_tx(self);
}

// READ PART

uint32_t UART_avail(UART_Driver *self) {
    return CB_avail(&self->rx_buf);
}

uint8_t UART_read(UART_Driver *self) {
    uint8_t ch;
    if (CB_pop(&self->rx_buf, &ch)) return ch;
    return 0;
}

void UART_IRQHandler(UART_Driver *self) {
    HAL_UART_IRQHandler(self->huart);
}

static UART_Driver *get_by_uart(UART_HandleTypeDef *huart) {
    for (uint8_t i = 0; i < uart_driver_count; i++)
        if (uart_drivers[i]->huart == huart)
            return uart_drivers[i];
    return NULL;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    UART_Driver *drv = get_by_uart(huart);
    if (drv == NULL) return;
    CB_push(&drv->rx_buf, drv->tmp_buf[0]);
    schedule_rx(drv);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    UART_Driver *drv = get_by_uart(huart);
    if (drv == NULL) return;
    schedule_tx(drv);
}

