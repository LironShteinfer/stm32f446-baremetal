/*
 * cli.c - Small command line: collects a line, splits it, runs a command.
 */
#include "cli.h"
#include <stdio.h>
#include <string.h>

#define KEY_DELETE  0x7F    

static const cli_command_t *s_commands;
static int  s_count;
static char s_line[CLI_LINE_MAX];
static int  s_len;

static void prompt(void)
{
    printf("> ");
    fflush(stdout);        
}

void cli_init(const cli_command_t *commands, int count)
{
    s_commands = commands;
    s_count = count;
    s_len = 0;
    prompt();
}

static void run_line(void)
{
    char *argv[CLI_ARGS_MAX];
    int   argc = 0;

    /* Split in place: every space becomes '\0', argv[] points at the words */
    char *word = strtok(s_line, " ");
    while ((word != NULL) && (argc < CLI_ARGS_MAX)) {
        argv[argc] = word;
        argc++;
        word = strtok(NULL, " ");
    }

    if (argc == 0) {
        return;                        
    }

    if (strcmp(argv[CLI_CMD], "help") == 0) {
        for (int i = 0; i < s_count; i++) {
            printf("  %-8s %s\r\n", s_commands[i].name, s_commands[i].help);
        }
        return;
    }

    for (int i = 0; i < s_count; i++) {
        if (strcmp(argv[CLI_CMD], s_commands[i].name) == 0) {
            s_commands[i].handler(argc, argv);
            return;
        }
    }

    printf("unknown command: %s (try: help)\r\n", argv[CLI_CMD]);
}

void cli_process_char(char c)
{
    if ((c == '\r') || (c == '\n')) {              
        printf("\r\n");
        s_line[s_len] = '\0';
        run_line();
        s_len = 0;
        prompt();
    } else if ((c == '\b') || (c == KEY_DELETE)) { 
        if (s_len > 0) {
            s_len--;
            printf("\b \b");                       
            fflush(stdout);
        }
    } else if ((c >= ' ') && (s_len < (CLI_LINE_MAX - 1))) {
        s_line[s_len] = c;
        s_len++;
        putchar(c);                                 
        fflush(stdout);
    } else {
        
    }
}