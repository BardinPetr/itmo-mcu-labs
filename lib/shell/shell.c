#include "shell.h"

#include <stdio.h>
#include <string.h>

static UART_Driver *sh_drv = NULL;

static void sh_write(const char *str) {
    UART_write(sh_drv, str);
}

static void sh_putc(char ch) {
    UART_putc(sh_drv, ch);
}


static ShellCommand sh_commands[SHELL_MAX_COMMANDS];
static uint8_t sh_commands_cnt = 0;

static char sh_line[SHELL_MAX_LINE_LENGTH];
static uint16_t sh_line_pos = 0;
static bool sh_first_run = true;

static void shell_exec(void);

void shell_init(UART_Driver *uart) {
    sh_drv = uart;
    sh_write("\r\nShell ready.\r\n");
}

uint8_t shell_register(const char *prefix, const char *format, ShellCmdHandler handler, uint8_t num_params) {
    if (sh_commands_cnt >= SHELL_MAX_COMMANDS || handler == NULL) return -1;

    ShellCommand *cmd = &sh_commands[sh_commands_cnt++];
    cmd->prefix = prefix;
    cmd->format = format;
    cmd->handler = handler;
    cmd->num_params = num_params;
    return 0;
}

static void shell_print_prompt(void) {
    sh_write("> ");
}

static void shell_enter() {
    sh_write("\r\n");
    sh_line[sh_line_pos] = '\0';

    shell_exec();

    sh_line_pos = 0;
    memset(sh_line, 0, SHELL_MAX_LINE_LENGTH);
    shell_print_prompt();
}

void shell_update(void) {
    if (sh_first_run) {
        sh_first_run = false;
        shell_print_prompt();
    }
    while (UART_avail(sh_drv) > 0) {
        char rx_char = UART_read(sh_drv);
        if (rx_char == '\n') {
            shell_enter();
        } else if (rx_char == 0x7F || rx_char == '\b') {
            if (sh_line_pos > 0) {
                sh_line[--sh_line_pos] = '\0';
                sh_write("\b \b");
            }
        } else if (sh_line_pos < (SHELL_MAX_LINE_LENGTH - 1) && rx_char >= 0x20) {
            sh_line[sh_line_pos++] = rx_char;
            sh_putc(rx_char);
        }
    }
}

static void shell_exec(void) {
    printf("<%s>\n", sh_line);

}
