#include "dma_serial.h"
#include "gd32f307c.h"
#include <string.h>

static dma_serial_t *device[2];

static uint32_t _com_to_device_id(uint32_t com)
{   
    uint32_t device_id = 0U;
    if(com == COM0){
        device_id = 0U;
    }else if(com == COM1){
        device_id = 1U;
    }
    return device_id;
}

static void _dma_rx_update_head(dma_serial_t *s){
    uint32_t current_addr = dma_rx_current_addr(s->id);
    s->rx_ring.head = current_addr - (uint32_t)(s->rx_ring.buf);
}

static uint32_t _dma_rx_current_addr(dma_serial_t *s)
{
    return 0;
}

static bool _dma_tx_is_idle(dma_serial_t *s){
    return true;
}

void dma_serial_init(dma_serial_t *s,uint32_t com){
    s->id = com;
    device[_com_to_device_id(com)] = s;
    /* 初始化 USART */
    gd_com_init(com);
    /* 初始化缓冲区 */
    circ_buf_init(&s->tx_ring, s->tx_buf_storage, TX_BUF_SIZE);//TX 缓冲区
    circ_buf_init(&s->rx_ring, s->rx_buf_storage, RX_BUF_SIZE);//RX 缓冲区
    /* 初始化 USART 对应的 DMA */
    gd_com_dma_init(com);
    
    /* 启动RX 缓冲区s->rx_buf_storage TX在需要传输时启动,目前不启动 */
    dma_rx_circ_start(s->id, s->rx_buf_storage, s->rx_ring.size);
}

uint32_t dma_serial_write(uint32_t com, const uint8_t *data, uint32_t len)
{
    dma_serial_t *s = device[_com_to_device_id(com)];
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
    dma_serial_t *s = device[_com_to_device_id(com)];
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

void dma_serial_rx_ht_irq_handler(uint32_t com){
    dma_serial_t *s = device[_com_to_device_id(com)];
    _dma_rx_update_head(s);
}

void dma_serial_rx_tc_irq_handler(uint32_t com){
    dma_serial_t *s = device[_com_to_device_id(com)];
    _dma_rx_update_head(s);  
}

uint32_t dma_serial_read(uint32_t com, uint32_t *buf, uint32_t max_len){
    dma_serial_t *s = device[_com_to_device_id(com)];
    uint32_t available = circ_buf_count(&s->rx_ring);

    if(available == 0){
        return 0;
    }

    uint32_t to_copy = (max_len < available) ? max_len :available;

    uint32_t tail_idx = s->rx_ring.tail & (s->rx_ring.size - 1);
    uint32_t first_chunk = circ_buf_count_to_end(&s->rx_ring);

    if(to_copy <= first_chunk){
        memcpy(buf, s->rx_ring.buf+tail_idx, to_copy);
    }else{
        memcpy(buf, s->rx_ring.buf+tail_idx, first_chunk);
        memcpy(buf+first_chunk, s->rx_ring.buf, to_copy - first_chunk);
    }
    circ_buf_consume(&s->rx_ring, to_copy);
    return to_copy;
}