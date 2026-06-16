/*
 * Single-producer / single-consumer float ring buffer -- Computer Engineering.
 *
 * Lock-free SPSC FIFO used to hand samples from the timer-driven sampling task
 * to the DSP task. Power-of-two capacity lets the indices wrap with a mask.
 */
#ifndef EMBERSENSE_UTIL_RINGBUF_H
#define EMBERSENSE_UTIL_RINGBUF_H

#include <stddef.h>

#define RINGBUF_CAP 64u            /* must be a power of two */
#define RINGBUF_MASK (RINGBUF_CAP - 1u)

typedef struct {
    float buf[RINGBUF_CAP];
    volatile size_t head;  /* written by producer */
    volatile size_t tail;  /* written by consumer */
} ringbuf_t;

static inline void ringbuf_init(ringbuf_t *r)
{
    r->head = 0;
    r->tail = 0;
}

static inline size_t ringbuf_count(const ringbuf_t *r)
{
    return r->head - r->tail;
}

static inline int ringbuf_full(const ringbuf_t *r)
{
    return ringbuf_count(r) >= RINGBUF_CAP;
}

static inline int ringbuf_empty(const ringbuf_t *r)
{
    return r->head == r->tail;
}

/* Push one sample. Returns 0 on success, -1 if full. */
static inline int ringbuf_push(ringbuf_t *r, float v)
{
    if (ringbuf_full(r)) {
        return -1;
    }
    r->buf[r->head & RINGBUF_MASK] = v;
    r->head++;
    return 0;
}

/* Pop one sample into *out. Returns 0 on success, -1 if empty. */
static inline int ringbuf_pop(ringbuf_t *r, float *out)
{
    if (ringbuf_empty(r)) {
        return -1;
    }
    *out = r->buf[r->tail & RINGBUF_MASK];
    r->tail++;
    return 0;
}

#endif /* EMBERSENSE_UTIL_RINGBUF_H */
