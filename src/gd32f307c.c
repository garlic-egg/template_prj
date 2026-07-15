#include "gd32f307c.h"
#include "gd32f30x.h"

static rcu_periph_enum COM_CLK[COMn] = {COM0_CLK, COM1_CLK};
static uint32_t COM_TX_PIN[COMn] = {COM0_TX_PIN, COM1_TX_PIN};
static uint32_t COM_RX_PIN[COMn] = {COM0_RX_PIN, COM1_RX_PIN};
static uint32_t COM_GPIO_PORT[COMn] = {COM0_GPIO_PORT, COM1_GPIO_PORT};
static rcu_periph_enum COM_GPIO_CLK[COMn] = {COM0_GPIO_CLK, COM1_GPIO_CLK};
static uint32_t COM_DATA_ADDR[COMn] = {COM0_DATA_ADDR, COM1_DATA_ADDR};
static IRQn_Type COM_RX_IRQn = {COM0_DMA_RX_IRQn, COM1_DMA_RX_IRQn};
static uint32_t COM_DMA[COMn] = {COM0_DMA, COM1_DMA};
static uint32_t COM_DMA_CLK[COMn] = {COM0_DMA_CLK, COM1_DMA_CLK};
static uint32_t COM_DMA_TX_CH[COMn] = {COM0_DMA_TX_CH, COM1_DMA_TX_CH};
static uint32_t COM_DMA_RX_CH[COMn] = {COM0_DMA_RX_CH, COM1_DMA_RX_CH};
static IRQn_Type COM_DMA_TX_IRQn[COMn] = {COM0_DMA_TX_IRQn, COM1_DMA_TX_IRQn};
static IRQn_Type COM_DMA_RX_IRQn[COMn] = {COM0_DMA_RX_IRQn, COM1_DMA_RX_IRQn};

static uint32_t _com_to_comid(uint32_t com)
{
    uint32_t com_id = 0U;
    if(COM0 == com){
        com_id = 0U;
    }else if(COM1 == com){
        com_id = 1U;
    }
    return com_id;
}

void gd_com_init(uint32_t com)
{
    uint32_t com_id = _com_to_comid(com);
    
    /* enable GPIO clock */
    rcu_periph_clock_enable(COM_GPIO_CLK[com_id]);

    /* enable USART clock */
    rcu_periph_clock_enable(COM_CLK[com_id]);

    /* connect port to USARTx_Tx */
    gpio_init(COM_GPIO_PORT[com_id], GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, COM_TX_PIN[com_id]);

    /* connect port to USARTx_Rx */
    gpio_init(COM_GPIO_PORT[com_id], GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, COM_RX_PIN[com_id]);

    /* USART configure */
    usart_deinit(com);
    usart_baudrate_set(com, 115200U);
    usart_receive_config(com, USART_RECEIVE_ENABLE);
    usart_transmit_config(com, USART_TRANSMIT_ENABLE);
    usart_enable(com);
}

void gd_com_idle_irq_enable(uint32_t com){
    uint32_t com_id = _com_to_comid(com);
    usart_interrupt_enable(com, USART_INT_IDLE);
    NVIC_SetPriority(COM_DMA_RX_IRQn[com_id],0x01U);
    NVIC_EnableIRQ(COM_DMA_RX_IRQn[com_id]);
}

/* USART DMA初始化 
 * TX 传输地址，数据长度运行时动态配置
 * RX 接收地址为接收缓冲区地址，数据长度为缓冲区长度，循环模式
 */
void gd_com_dma_init(uint32_t com){
    uint32_t com_id = _com_to_comid(com);

    dma_parameter_struct dma_init_struct;

    rcu_periph_clock_enable(COM_DMA_CLK[com_id]);
    /* 配置DMA传输通道 */
    dma_deinit(COM_DMA[com_id],COM_DMA_TX_CH[com_id]);

    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
    dma_init_struct.memory_addr = 0;//运行时动态配置
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_init_struct.number = 0;//运行时动态配置
    dma_init_struct.periph_addr = COM_DATA_ADDR[com_id];
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    
    dma_init(COM_DMA[com_id],COM_DMA_TX_CH[com_id],&dma_init_struct);

    dma_circulation_disable(COM_DMA[com_id],COM_DMA_TX_CH[com_id]);
    dma_memory_to_memory_disable(COM_DMA[com_id],COM_DMA_TX_CH[com_id]);
    /* 使能全传输完成中断 + NVIC */
    dma_interrupt_enable(COM_DMA[com_id],COM_DMA_TX_CH[com_id],DMA_INT_FTF);
    NVIC_SetPriority(COM_DMA_TX_IRQn[com_id],0);
    NVIC_EnableIRQ(COM_DMA_TX_IRQn[com_id]);

    dma_deinit(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);

    dma_init_struct.direction    = DMA_PERIPHERAL_TO_MEMORY;
    //dma_init_struct.memory_addr  = (uint32_t)rx_buf->buf;
    //dma_init_struct.number       = rx_buf->size;             /* 循环模式，填满绕回 */
    dma_init(COM_DMA[com_id], COM_DMA_RX_CH[com_id], &dma_init_struct);

    /* ★ 关键：使能循环模式 */
    dma_circulation_enable(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);
    dma_memory_to_memory_disable(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);
    /* 使能全满中断，半满中断 */
    dma_interrupt_enable(COM_DMA[com_id], COM_DMA_RX_CH[com_id],DMA_INT_FTF);
    dma_interrupt_enable(COM_DMA[com_id], COM_DMA_RX_CH[com_id],DMA_INT_HTF);
    NVIC_SetPriority(COM_DMA_RX_IRQn[com_id],0x01U);
    NVIC_EnableIRQ(COM_DMA_RX_IRQn[com_id]);
}

void dma_tx_start(uint32_t com,const uint8_t *src, uint32_t len){
    uint32_t com_id = _com_to_comid(com);
    dma_channel_disable(COM_DMA[com_id], COM_DMA_TX_CH[com_id]);
    DMA_CHMADDR(COM_DMA[com_id], COM_DMA_TX_CH[com_id]) = (uint32_t)src;
    DMA_CHCNT(COM_DMA[com_id], COM_DMA_TX_CH[com_id]) = len;
    dma_channel_enable(COM_DMA[com_id], COM_DMA_TX_CH[com_id]);

    usart_dma_transmit_config(com,USART_TRANSMIT_DMA_ENABLE);
}

void dma_rx_circ_start(uint32_t com, const uint8_t *src, uint32_t len){
    uint32_t com_id = _com_to_comid(com);
    dma_channel_disable(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);
    DMA_CHMADDR(COM_DMA[com_id], COM_DMA_RX_CH[com_id]) = (uint32_t)src;
    DMA_CHCNT(COM_DMA[com_id], COM_DMA_RX_CH[com_id]) = len;
    dma_channel_enable(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);

    usart_dma_receive_config(com,USART_RECEIVE_DMA_ENABLE );
}

void dma_tx_irq_clear(uint32_t com){
    uint32_t com_id = _com_to_comid(com);
    dma_interrupt_flag_clear(COM_DMA[com_id], COM_DMA_TX_CH[com_id], DMA_INT_FTF);
}

uint32_t dma_rx_cnt(uint32_t com){
    uint32_t com_id = _com_to_comid(com);
    return DMA_CHCNT(COM_DMA[com_id], COM_DMA_RX_CH[com_id]);
}