#ifndef GD32F307C_H
#define GD32F307C_h

#include "gd32f30x.h"

#define COMn 2U

#define COM0                        USART0
#define COM0_CLK                    RCU_USART0
#define COM0_TX_PIN                 GPIO_PIN_9
#define COM0_RX_PIN                 GPIO_PIN_10
#define COM0_GPIO_PORT              GPIOA
#define COM0_GPIO_CLK               RCU_GPIOA
#define COM0_RX_IRQn                USART0_IRQn
#define COM0_DATA_ADDR              ((uint32_t)0x40013804)
#define COM0_DMA                    DMA0
#define COM0_DMA_CLK                RCU_DMA0
#define COM0_DMA_TX_CH              DMA_CH3
#define COM0_DMA_RX_CH              DMA_CH4
#define COM0_DMA_TX_IRQn            DMA0_Channel3_IRQn
#define COM0_DMA_RX_IRQn            DMA0_Channel4_IRQn

#define COM1                        USART1
#define COM1_CLK                    RCU_USART1
#define COM1_TX_PIN                 GPIO_PIN_2
#define COM1_RX_PIN                 GPIO_PIN_3
#define COM1_GPIO_PORT              GPIOA
#define COM1_GPIO_CLK               RCU_GPIOA
#define COM1_RX_IRQn                USART1_IRQn
#define COM1_DATA_ADDR              ((uint32_t)0x40004404)
#define COM1_DMA                    DMA0
#define COM1_DMA_CLK                RCU_DMA0
#define COM1_DMA_TX_CH              DMA_CH6
#define COM1_DMA_RX_CH              DMA_CH5
#define COM1_DMA_TX_IRQn            DMA0_Channel6_IRQn
#define COM1_DMA_RX_IRQn            DMA0_Channel5_IRQn


void gd_com_init(uint32_t com);
void gd_com_dma_init(uint32_t com);
void gd_com_idle_irq_enable(uint32_t com);
void dma_tx_start(uint32_t com,const uint8_t *src, uint32_t len);
void dma_rx_circ_start(uint32_t com, const uint8_t *src, uint32_t len);
void dma_tx_irq_clear(uint32_t com);
uint32_t dma_rx_cnt(uint32_t com);
#endif