/*
 * ringbuf.c - Byte ring buffer for one producer and one consumer.
 */
#include "ringbuf.h"

void ringbuf_init(ringbuf_t *rb, uint8_t *storage, uint16_t size)
{
    rb->data = storage;
    rb->mask = (uint16_t)(size - 1U);
    rb->head = 0U;
    rb->tail = 0U;
}

bool ringbuf_put(ringbuf_t *rb, uint8_t byte)
{
    uint16_t head = rb->head;
    uint16_t next = (uint16_t)((head + 1U) & rb->mask);    /* wrap around */

    if (next == rb->tail) {
        return false;           /* full: one slot always stays empty */
    }

    rb->data[head] = byte;      /* store first...                    */
    rb->head = next;            /* ...then publish with one write    */
    return true;
}

bool ringbuf_get(ringbuf_t *rb, uint8_t *byte)
{
    uint16_t tail = rb->tail;

    if (tail == rb->head) {
        return false;           /* empty */
    }

    *byte = rb->data[tail];
    rb->tail = (uint16_t)((tail + 1U) & rb->mask);
    return true;
}

uint16_t ringbuf_count(const ringbuf_t *rb)
{
    return (uint16_t)((rb->head - rb->tail) & rb->mask);
}