#ifndef CIRC_BUF_H
#define CIRC_BUF_H
#include<stdint.h>
#include<stddef.h>
#include<stdbool.h>
typedef struct {
    uint8_t *buf;
    uint32_t size;
    volatile uint32_t head;
    volatile uint32_t tail;
} circ_buf_t;

static inline void circ_buf_init(circ_buf_t *cb, uint8_t *storage, uint32_t size){
    cb->buf = storage;
    cb->size = size;
    cb->head = 0;
    cb->tail = 0;
}

static inline uint32_t circ_buf_count(const circ_buf_t *cb)
{
    return (cb->head - cb->tail) & (cb->size - 1);
}

static inline uint32_t circ_buf_space(const circ_buf_t *cb)
{
    return (cb->tail - (cb->head + 1)) & (cb->size - 1);
}

static inline bool circ_buf_empty(const circ_buf_t *cb)
{
    return cb->head == cb->tail;
}

static inline bool circ_buf_full(const circ_buf_t *cb)
{
    return circ_buf_space(cb) == 0;
}
/*
* @brief 从 head 到数组末尾有多少连续空间
*/
static inline uint32_t circ_buf_space_to_end(const circ_buf_t *cb)
{
    uint32_t end = cb->size - (cb->head & (cb->size - 1 ));
    uint32_t n = (cb->tail - cb->head - 1) & (cb->size - 1);

    return (n <= end) ? n : end;
}
/*
* @brief 从 tail 到数组末尾有多少连续可读数据
*/
static inline uint32_t circ_buf_count_to_end(const circ_buf_t *cb){
    uint32_t end = cb->size - (cb->tail & (cb->size - 1));
    uint32_t n = (cb->head - cb->tail) & (cb->size - 1);

    return (n <= end) ? n : end;
}

static inline void circ_buf_produce(circ_buf_t *cb, uint32_t bytes){
    cb->head = (cb->head + bytes) & (cb->size - 1);
}

static inline void circ_buf_consume(circ_buf_t *cb, uint32_t bytes){
    cb->tail = (cb->tail+bytes) & (cb->size - 1);
} 
#endif