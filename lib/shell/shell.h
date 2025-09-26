#ifndef SHELL_H
#define SHELL_H

#define SHELL_MAX_LINE_LENGTH 255
#define SHELL_MAX_COMMANDS 8

#include <uart.h>

typedef void (*ShellCmdHandler)(void *params[]);

typedef struct {
    const char *prefix;
    const char *format;
    ShellCmdHandler handler;
    uint8_t num_params;
} ShellCommand;

void shell_init(UART_Driver *uart_drv);

uint8_t shell_register(const char *prefix, const char *format, ShellCmdHandler handler, uint8_t num_params);

void shell_update(void);

#endif //SHELL_H
