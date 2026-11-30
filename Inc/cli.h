/*
 * cli.h - Small command line: collects a line, splits it, runs a command.
 *
 */
#ifndef CLI_H_
#define CLI_H_

#define CLI_LINE_MAX    64
#define CLI_ARGS_MAX    4

/* Positions in argv[]: the command itself, then its arguments.
 * "argc > CLI_ARG1" means that argument 1 was given. */
enum { CLI_CMD, CLI_ARG1, CLI_ARG2 };

typedef void (*cli_handler_t)(int argc, char *argv[]);

typedef struct {
    const char    *name;
    const char    *help;
    cli_handler_t  handler;
} cli_command_t;

void cli_init(const cli_command_t *commands, int count);
void cli_process_char(char c);

#endif /* CLI_H_ */