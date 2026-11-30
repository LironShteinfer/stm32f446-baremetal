/*
 * test_cli.c - Tests for Src/cli.c
 *
 * The CLI only needs two things from the outside world:
 *   1. characters in   -> we call cli_process_char() ourselves ("typing")
 *   2. text out        -> printf(), which we send to a file and read back
 * Instead of the real led/uptime commands we register FAKE commands that
 * only record how they were called. So the test sees exactly what the
 * CLI decided, without any hardware.
 */
#include <string.h>
#include "test.h"
#include "cli.h"

#define OUT_FILE    "cli_output.txt"

/* ---------- fake commands: remember the last call ---------- */

static int  s_calls;
static int  s_argc;
static char s_argv[CLI_ARGS_MAX][CLI_LINE_MAX];

static void fake_handler(int argc, char *argv[])
{
    s_calls++;
    s_argc = argc;
    for (int i = 0; i < argc; i++) {
        /* copy: argv points into the CLI's line buffer, which gets reused */
        strncpy(s_argv[i], argv[i], CLI_LINE_MAX - 1);
        s_argv[i][CLI_LINE_MAX - 1] = '\0';
    }
}

static const cli_command_t s_cmds[] = {
    { "led",    "fake led",    fake_handler },
    { "uptime", "fake uptime", fake_handler },
};

/* ---------- helpers ---------- */

static long s_mark;
static char s_out[4096];

/* Start a test: reset the CLI and the fake, remember where output begins */
static void fresh(void)
{
    cli_init(s_cmds, (int)(sizeof(s_cmds) / sizeof(s_cmds[0])));
    s_calls = 0;
    s_argc  = 0;
    memset(s_argv, 0, sizeof(s_argv));
    fflush(stdout);
    s_mark = ftell(stdout);
}

/* "Type" a string, one character at a time, like the UART would deliver it */
static void type(const char *s)
{
    while (*s != '\0') {
        cli_process_char(*s);
        s++;
    }
}

/* Everything the CLI printed since fresh() */
static const char *output(void)
{
    size_t n = 0;
    FILE  *f;

    fflush(stdout);
    f = fopen(OUT_FILE, "rb");
    if (f != NULL) {
        (void)fseek(f, s_mark, SEEK_SET);
        n = fread(s_out, 1, sizeof(s_out) - 1U, f);
        fclose(f);
    }
    s_out[n] = '\0';
    return s_out;
}

/* ---------- tests ---------- */

static void test_command_with_argument(void)
{
    fresh();
    type("led fast\r");
    CHECK(s_calls == 1);
    CHECK(s_argc == 2);
    CHECK(strcmp(s_argv[CLI_CMD],  "led")  == 0);
    CHECK(strcmp(s_argv[CLI_ARG1], "fast") == 0);
}

/* Nothing runs until Enter */
static void test_waits_for_enter(void)
{
    fresh();
    type("led fast");
    CHECK(s_calls == 0);
    type("\r");
    CHECK(s_calls == 1);
}

/* Extra spaces at the start, middle and end are ignored */
static void test_extra_spaces(void)
{
    fresh();
    type("   led    slow   \r");
    CHECK(s_calls == 1);
    CHECK(s_argc == 2);
    CHECK(strcmp(s_argv[CLI_ARG1], "slow") == 0);
}

/* Terminals often send "\r\n". The command must run once, not twice. */
static void test_crlf_runs_once(void)
{
    fresh();
    type("uptime\r\n");
    CHECK(s_calls == 1);
}

/* An empty line does nothing (but still prints a new prompt) */
static void test_empty_line(void)
{
    fresh();
    type("\r");
    CHECK(s_calls == 0);
    CHECK(strstr(output(), "> ") != NULL);
}

static void test_unknown_command(void)
{
    fresh();
    type("blink\r");
    CHECK(s_calls == 0);
    CHECK(strstr(output(), "unknown command: blink") != NULL);
}

/* help is built in: it lists every registered command */
static void test_help_lists_commands(void)
{
    fresh();
    type("help\r");
    CHECK(s_calls == 0);
    CHECK(strstr(output(), "led") != NULL);
    CHECK(strstr(output(), "uptime") != NULL);
}

/* Backspace (0x08) and Delete (0x7F, what PuTTY sends) both erase */
static void test_backspace(void)
{
    fresh();
    type("lex\bd\r");                   /* "lex", erase x, "d" -> "led" */
    CHECK(s_calls == 1);
    CHECK(strcmp(s_argv[CLI_CMD], "led") == 0);

    fresh();
    type("lex\x7F" "d\r");
    CHECK(s_calls == 1);
    CHECK(strcmp(s_argv[CLI_CMD], "led") == 0);
}

/* Backspace on an empty line must not go below zero
 * and must not erase the prompt on the screen */
static void test_backspace_on_empty_line(void)
{
    fresh();
    type("\b\b\b");
    CHECK(strstr(output(), "\b \b") == NULL);
    type("led\r");
    CHECK(s_calls == 1);
    CHECK(strcmp(s_argv[CLI_CMD], "led") == 0);
}

/* Other control characters (Tab, Ctrl+A, Esc...) are ignored */
static void test_ignores_control_chars(void)
{
    fresh();
    type("l\x01" "e\t" "d\x1B\r");
    CHECK(s_calls == 1);
    CHECK(strcmp(s_argv[CLI_CMD], "led") == 0);
}

/* More words than CLI_ARGS_MAX: the extra ones are dropped, no overflow */
static void test_too_many_words(void)
{
    fresh();
    type("led a b c d e f\r");
    CHECK(s_calls == 1);
    CHECK(s_argc == CLI_ARGS_MAX);
}

/* A line longer than the buffer: extra characters are dropped,
 * no overflow, and the line still ends with '\0' */
static void test_line_too_long(void)
{
    fresh();
    type("led ");
    for (int i = 0; i < 100; i++) {
        type("x");
    }
    type("\r");
    CHECK(s_calls == 1);
    /* 63 chars fit (one byte is kept for '\0'): "led " + 59 x */
    CHECK(strlen(s_argv[CLI_ARG1]) == (size_t)(CLI_LINE_MAX - 1 - 4));
}

/* After a long line, the next command works normally */
static void test_recovers_after_long_line(void)
{
    fresh();
    for (int i = 0; i < 100; i++) {
        type("z");
    }
    type("\r");
    type("led on\r");
    CHECK(s_calls == 1);
    CHECK(strcmp(s_argv[CLI_ARG1], "on") == 0);
}

void test_cli_all(void)
{
    /* The CLI prints with printf -> send stdout to a file we can read back.
     * Binary mode, so Windows does not turn "\n" into "\r\n". */
    if (freopen(OUT_FILE, "wb", stdout) == NULL) {
        fprintf(stderr, "cannot open %s\n", OUT_FILE);
        g_failures++;
        return;
    }

    RUN(test_command_with_argument);
    RUN(test_waits_for_enter);
    RUN(test_extra_spaces);
    RUN(test_crlf_runs_once);
    RUN(test_empty_line);
    RUN(test_unknown_command);
    RUN(test_help_lists_commands);
    RUN(test_backspace);
    RUN(test_backspace_on_empty_line);
    RUN(test_ignores_control_chars);
    RUN(test_too_many_words);
    RUN(test_line_too_long);
    RUN(test_recovers_after_long_line);
}
