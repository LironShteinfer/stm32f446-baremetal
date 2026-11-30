/*
 * test_ringbuf.c - Tests for Src/ringbuf.c
 *
 * Every test follows the same pattern:
 *   arrange  - create a fresh buffer
 *   act      - put / get bytes
 *   assert   - CHECK the result is what the design promises
 */
#include "test.h"
#include "ringbuf.h"

#define SIZE    8U              /* small, so it is easy to fill and wrap */

static uint8_t   s_storage[SIZE];
static ringbuf_t s_rb;

static void fresh(void)
{
    ringbuf_init(&s_rb, s_storage, SIZE);
}

/* A new buffer is empty, and get() says so instead of returning garbage */
static void test_starts_empty(void)
{
    uint8_t b = 0xAA;

    fresh();
    CHECK(ringbuf_count(&s_rb) == 0U);
    CHECK(ringbuf_get(&s_rb, &b) == false);
    CHECK(b == 0xAA);           /* get() on empty must not touch the output */
}

/* Bytes come out in the order they went in (FIFO) */
static void test_fifo_order(void)
{
    uint8_t b;

    fresh();
    CHECK(ringbuf_put(&s_rb, 1));
    CHECK(ringbuf_put(&s_rb, 2));
    CHECK(ringbuf_put(&s_rb, 3));
    CHECK(ringbuf_count(&s_rb) == 3U);

    CHECK(ringbuf_get(&s_rb, &b) && (b == 1));
    CHECK(ringbuf_get(&s_rb, &b) && (b == 2));
    CHECK(ringbuf_get(&s_rb, &b) && (b == 3));
    CHECK(ringbuf_get(&s_rb, &b) == false);
}

/* One slot always stays empty, so a buffer of 8 holds 7 bytes.
 * The 8th put() must fail and must not overwrite old data. */
static void test_full_holds_size_minus_one(void)
{
    uint8_t b;

    fresh();
    for (uint8_t i = 0; i < (SIZE - 1U); i++) {
        CHECK(ringbuf_put(&s_rb, i));
    }
    CHECK(ringbuf_count(&s_rb) == (SIZE - 1U));
    CHECK(ringbuf_put(&s_rb, 99) == false);     /* full */

    CHECK(ringbuf_get(&s_rb, &b) && (b == 0));  /* oldest byte survived */
}

/* After a get() there is room again for exactly one put() */
static void test_room_after_get(void)
{
    uint8_t b;

    fresh();
    for (uint8_t i = 0; i < (SIZE - 1U); i++) {
        (void)ringbuf_put(&s_rb, i);
    }
    (void)ringbuf_get(&s_rb, &b);
    CHECK(ringbuf_put(&s_rb, 42));
    CHECK(ringbuf_put(&s_rb, 43) == false);
}

/* The interesting case: head wraps past the end of the array and is now
 * BEHIND tail. count() and the order must still be right. */
static void test_wrap_around(void)
{
    uint8_t b;

    fresh();
    for (int round = 0; round < 5; round++) {       /* go around many times */
        for (uint8_t i = 0; i < 5U; i++) {
            CHECK(ringbuf_put(&s_rb, (uint8_t)(round * 10 + i)));
        }
        CHECK(ringbuf_count(&s_rb) == 5U);
        for (uint8_t i = 0; i < 5U; i++) {
            CHECK(ringbuf_get(&s_rb, &b) && (b == (uint8_t)(round * 10 + i)));
        }
        CHECK(ringbuf_count(&s_rb) == 0U);
    }
}

/* Count is right in every position: fill and drain one at a time */
static void test_count_every_step(void)
{
    uint8_t b;

    fresh();
    for (uint16_t i = 1; i < SIZE; i++) {
        (void)ringbuf_put(&s_rb, 0);
        CHECK(ringbuf_count(&s_rb) == i);
    }
    for (uint16_t i = SIZE - 1U; i > 0U; i--) {
        (void)ringbuf_get(&s_rb, &b);
        CHECK(ringbuf_count(&s_rb) == (uint16_t)(i - 1U));
    }
}

void test_ringbuf_all(void)
{
    RUN(test_starts_empty);
    RUN(test_fifo_order);
    RUN(test_full_holds_size_minus_one);
    RUN(test_room_after_get);
    RUN(test_wrap_around);
    RUN(test_count_every_step);
}
