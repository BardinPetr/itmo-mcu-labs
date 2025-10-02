#include "cbuffer.h"

void CB_init(CircularBuffer *cb, uint8_t *buffer, uint32_t size) {
    cb->buffer = buffer;
    cb->size = size;
    cb->head = 0;
    cb->tail = 0;
}

bool CB_push(CircularBuffer *cb, uint8_t item) {
    if (CB_IsFull(cb)) return false;
    cb->buffer[cb->head] = item;
    cb->head = (cb->head + 1) % cb->size;
    return true;
}

bool CB_pop(CircularBuffer *cb, uint8_t *item) {
    if (CB_empty(cb)) return false;
    *item = cb->buffer[cb->tail];
    cb->tail = (cb->tail + 1) % cb->size;
    return true;
}

uint8_t CB_peek(CircularBuffer *cb) {
    if (CB_empty(cb)) return 0;
    return cb->buffer[cb->tail];
}

uint32_t CB_avail(CircularBuffer *cb) {
    return (cb->head >= cb->tail) ? (cb->head - cb->tail) : (cb->size - cb->tail + cb->head);
}

bool CB_empty(CircularBuffer *cb) {
    return cb->head == cb->tail;
}

bool CB_IsFull(CircularBuffer *cb) {
    return ((cb->head + 1) % cb->size) == cb->tail;
}
