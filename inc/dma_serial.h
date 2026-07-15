#ifndef DMA_SERIAL_H
#define DMA_SERIAL_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "circ_buf.h"

/* 缓冲区大小必须为2的幂 */
#define TX_BUF_SIZE 16
#define RX_BUF_SIZE 8

typedef enum {
    DMA_IDLE,
    DMA_BUSY,
    DMA_ERROR
} dma_chan_state_t;

typedef struct
{
    uint32_t id;


    uint8_t tx_buf_storage[TX_BUF_SIZE];
    circ_buf_t tx_ring;
    dma_chan_state_t tx_dma_state;
    uint32_t tx_dma_remaining;

    uint8_t rx_buf_storage[RX_BUF_SIZE];
    circ_buf_t rx_ring;
    uint32_t rx_last_head;

    bool rx_ht_triggered;
    bool rx_tc_triggered;
} dma_serial_t;
void dma_serial_init(dma_serial_t *s,uint32_t com);
uint32_t dma_serial_write(uint32_t com, const uint8_t *data, uint32_t len);
void dma_serial_tx_irq_handler(uint32_t com);
void dma_serial_rx_idle_irq_handler(uint32_t com);
void dma_serial_rx_ht_irq_handler(uint32_t com);
void dma_serial_rx_tc_irq_handler(uint32_t com);
uint32_t dma_serial_read(uint32_t com, uint8_t *buf, uint32_t max_len);

#endif