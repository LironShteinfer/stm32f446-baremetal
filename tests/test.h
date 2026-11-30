/*
 * test.h - A tiny test framework: one macro and two counters.
 *
 * These tests run on the PC, not on the board. They check the parts of the
 * firmware that are pure logic (no registers), so they build with a normal
 * gcc and run in a second.
 */
#ifndef TEST_H_
#define TEST_H_

#include <stdio.h>

extern int g_checks;
extern int g_failures;

/* CHECK(cond): count it, and if it is false print where it failed.
 * Results go to stderr, because the CLI under test prints to stdout. */
#define CHECK(cond)                                                     \
    do {                                                                \
        g_checks++;                                                     \
        if (!(cond)) {                                                  \
            g_failures++;                                               \
            fprintf(stderr, "  FAIL %s:%d: %s\n",                       \
                    __FILE__, __LINE__, #cond);                         \
        }                                                               \
    } while (0)

/* RUN(test_fn): print the test name, then run it */
#define RUN(fn)                                                         \
    do {                                                                \
        fprintf(stderr, "%s\n", #fn);                                   \
        fn();                                                           \
    } while (0)

void test_ringbuf_all(void);
void test_cli_all(void);

#endif /* TEST_H_ */
