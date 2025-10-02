#ifndef CBUFFER_H
#define CBUFFER_H


#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t* buffer;
    uint32_t size;
    volatile uint32_t head;
    volatile uint32_t tail;
} CircularBuffer;

void CB_init(CircularBuffer* cb, uint8_t* buffer, uint32_t size);

bool CB_push(CircularBuffer* cb, uint8_t item);

bool CB_pop(CircularBuffer* cb, uint8_t* item);

uint8_t CB_peek(CircularBuffer *cb);

uint32_t CB_avail(CircularBuffer* cb);

bool CB_empty(CircularBuffer* cb);

bool CB_IsFull(CircularBuffer* cb);

#endif //CBUFFER_H
