/*
 * ringbuf.h - Byte ring buffer for one producer and one consumer.
 *
 */
#ifndef RINGBUF_H_
#define RINGBUF_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t          *data;
    uint16_t          mask;     /* size - 1, size must be a power of two */
    volatile uint16_t head;     /* next slot to write, owned by the producer */
    volatile uint16_t tail;     /* next slot to read, owned by the consumer  */
} ringbuf_t;

void     ringbuf_init(ringbuf_t *rb, uint8_t *storage, uint16_t size);
bool     ringbuf_put(ringbuf_t *rb, uint8_t byte);      /* false = full  */
bool     ringbuf_get(ringbuf_t *rb, uint8_t *byte);     /* false = empty */
uint16_t ringbuf_count(const ringbuf_t *rb);

#endif /* RINGBUF_H_ */