/*
 * test_main.c - Runs every host test and reports the result.
 *
 * Exit code 0 = all passed, 1 = something failed (so a script or CI can tell).
 */
#include "test.h"

int g_checks;
int g_failures;

int main(void)
{
    test_ringbuf_all();
    test_cli_all();

    fprintf(stderr, "\n%d checks, %d failed -> %s\n",
            g_checks, g_failures, (g_failures == 0) ? "PASS" : "FAIL");

    return (g_failures == 0) ? 0 : 1;
}
