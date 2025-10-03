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

static char sh_args[SHELL_MAX_ARGS][SHELL_MAX_ARG_LEN];
static char sh_line[SHELL_MAX_LINE_LENGTH];
static uint16_t sh_line_pos = 0;
static bool sh_first_run = true;

static void shell_exec(void);

static int8_t cmd_help(uint8_t argc, char *argv[]);

void shell_init(UART_Driver *uart) {
    sh_drv = uart;
    sh_write("\r\nShell ready.\r\n");
    shell_register("help", "Display this help", cmd_help);
}

uint8_t shell_register(const char *prefix, const char *description, ShellCmdHandler handler) {
    if (sh_commands_cnt >= SHELL_MAX_COMMANDS || handler == NULL) return -1;

    ShellCommand *cmd = &sh_commands[sh_commands_cnt++];
    strcpy(cmd->prefix, prefix);
    strcpy(cmd->description, description);
    cmd->prefix_len = strlen(cmd->prefix);
    cmd->handler = handler;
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

static void err() {
    sh_write("Command error\n\n");
}

int parse_line(const char *sh_line, char args[SHELL_MAX_ARGS][SHELL_MAX_ARG_LEN]) {
    int arg_count = 0;
    char input[SHELL_MAX_LINE_LENGTH];
    strcpy(input, sh_line);
    char *token = strtok(input, " ");
    while (token != NULL && arg_count < SHELL_MAX_ARGS) {
        strcpy(args[arg_count++], token);
        token = strtok(NULL, " ");
    }
    return arg_count;
}

static void shell_exec(void) {
    char *argv_ptr[SHELL_MAX_ARGS];
    for (uint8_t i = 0; i < sh_commands_cnt; i++) {
        ShellCommand *cmd = &sh_commands[i];
        if (strncmp(sh_line, cmd->prefix, cmd->prefix_len) == 0) {
            uint8_t argc = parse_line(sh_line + cmd->prefix_len, sh_args);
            for (int k = 0; k < argc; k++) argv_ptr[k] = sh_args[k];
            int8_t res = cmd->handler(argc, argv_ptr);
            if (res != 0)
                printf("\nCommand error. Return code: %d.\n", res);
            else
                printf("\nCommand success.\n");
            return;
        }
    }
    err();
}

static int8_t cmd_help(uint8_t argc, char *argv[]) {
    printf("\n\nAvailable commands:\n");
    for (int i = 0; i < sh_commands_cnt; i++) {
        printf(" - %-10s | %s\n", sh_commands[i].prefix, sh_commands[i].description);
    }
    return 0;
}
