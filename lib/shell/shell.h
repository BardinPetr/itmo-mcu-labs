#ifndef SHELL_H
#define SHELL_H

#define SHELL_MAX_LINE_LENGTH 255
#define SHELL_MAX_PREFIX 255
#define SHELL_MAX_DESC 255
#define SHELL_MAX_COMMANDS 8
#define SHELL_MAX_ARGS 8
#define SHELL_MAX_ARG_LEN 32


#include <uart.h>

typedef int8_t (*ShellCmdHandler)(uint8_t argc, char *argv[]);

typedef struct {
    char prefix[SHELL_MAX_PREFIX];
    char description[SHELL_MAX_DESC];
    uint8_t prefix_len;
    ShellCmdHandler handler;
} ShellCommand;

void shell_init(UART_Driver *uart_drv);

uint8_t shell_register(const char *prefix, const char *description, ShellCmdHandler handler);

void shell_update(void);

#endif //SHELL_H
