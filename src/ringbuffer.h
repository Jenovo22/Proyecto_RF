#ifndef RINGBUFFER_H
#define RINGBUFFER_H

#include <stdint.h>
#include <string.h>

// Tamaño buffer: 2^19 = 524288 muestras (~250ms a 2Msps).
// Potencia de 2 obligatoria para optimización bitwise.
#define RB_SIZE 524288 
#define RB_MASK (RB_SIZE - 1)

typedef struct {
    int8_t buffer[RB_SIZE]; // Usamos int8_t nativo de HackRF
    volatile int head;
    volatile int tail;
} RingBuffer;

void rb_init(RingBuffer *rb) {
    rb->head = 0;
    rb->tail = 0;
}

// Escritura rápida por bloques (memcpy)
int rb_write_block(RingBuffer *rb, int8_t *data, int length) {
    int available_space = (RB_SIZE + rb->tail - rb->head - 1) & RB_MASK;
    if (length > available_space) return -1; // Overflow

    int next_head = (rb->head + length) & RB_MASK;
    
    if (next_head < rb->head) {
        int first_chunk = RB_SIZE - rb->head;
        int second_chunk = length - first_chunk;
        memcpy(&rb->buffer[rb->head], data, first_chunk);
        memcpy(&rb->buffer[0], data + first_chunk, second_chunk);
    } else {
        memcpy(&rb->buffer[rb->head], data, length);
    }
    
    __sync_synchronize(); // Barrera de memoria
    rb->head = next_head;
    return 0;
}

// Lectura muestra a muestra (int8_t)
int8_t rb_read(RingBuffer *rb) {
    if (rb->head == rb->tail) return 0;
    int8_t sample = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) & RB_MASK;
    return sample;
}

int rb_available(RingBuffer *rb) {
    return (RB_SIZE + rb->head - rb->tail) & RB_MASK;
}

#endif