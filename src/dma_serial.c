#include "dma_serial.h"
#include "gd32f307c.h"
#include <string.h>

static dma_serial_t *device[2];

static uint32_t _dma_rx_current_addr(dma_serial_t *s)
{
    return 0;
}

static bool _dma_tx_is_idle(dma_serial_t *s){
    return true;
}

void dma_serial_init(dma_serial_t *s,uint32_t com){
    s->id = com;
    if(com == COM0){
        device[0] = s;
    }
    else if(com == COM1){
        device[1] = s;
    }
    /* 初始化 USART */
    gd_com_init(com);
    /* 初始化缓冲区 */
    circ_buf_init(&s->tx_ring, s->tx_buf_storage, TX_BUF_SIZE);//TX 缓冲区
    circ_buf_init(&s->rx_ring, s->rx_buf_storage, RX_BUF_SIZE);//RX 缓冲区
    /* 初始化 USART 对应的 DMA */
    gd_com_dma_init(com);
    
}

uint32_t dma_serial_write(dma_serial_t *s, const uint8_t *data, uint32_t len)
{
    uint32_t space;
    uint32_t to_copy;

    space = circ_buf_space(&s->tx_ring);
    if(space == 0){
        return 0;
    }

    to_copy = (len < space) ? len :space;

    uint32_t head_idx = s->tx_ring.head & (s->tx_ring.size - 1);
    uint32_t first_chunk = circ_buf_space_to_end(&s->tx_ring);

    if(to_copy <= first_chunk){
        memcpy(s->tx_ring.buf + head_idx, data, to_copy);
    }else {
        memcpy(s->tx_ring.buf + head_idx, data, first_chunk);
        memcpy(s->tx_ring.buf, data + first_chunk, to_copy - first_chunk);
    }

    circ_buf_produce(&s->tx_ring, to_copy);

    if(s->tx_dma_state == DMA_IDLE){
        uint32_t tail_idx = s->tx_ring.tail & (s->tx_ring.size - 1);
        uint32_t chunk = circ_buf_count_to_end(&s->tx_ring);

        dma_tx_start(s->id, s->tx_ring.buf + tail_idx, chunk);
        s->tx_dma_state = DMA_BUSY;
        s->tx_dma_remaining = chunk;
    }
    return to_copy;
}

void dma_serial_tx_irq_handler(uint32_t com){
    dma_tx_irq_clear(com);
    dma_serial_t *s;
    if(com == COM0){
        s = device[0];
    }
    else if(com == COM1){
        s = device[1];
    }
    circ_buf_consume(&s->tx_ring, s->tx_dma_remaining);
    if(circ_buf_count(&s->tx_ring)){
        uint32_t tail_idx = s->tx_ring.tail & (s->tx_ring.size - 1);
        uint32_t chunk = circ_buf_count_to_end(&s->tx_ring);
        dma_tx_start(s->id, s->tx_ring.buf + tail_idx, chunk);
        s->tx_dma_remaining = chunk;
    }else{
        s->tx_dma_state = DMA_IDLE;
        s->tx_dma_remaining = 0;
    }
}