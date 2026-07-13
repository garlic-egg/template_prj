#include "gd32f30x.h"
#include "gd32f307c.h"
#include "dma_serial.h"
#include "circ_buf.h"
#include "systick.h"

static uint8_t test_pattern_1[] = {
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3                          /* 20 bytes */
};
dma_serial_t s;
int main(void)
{  
   systick_config();
   dma_serial_init(&s, COM0);
   circ_buf_produce(&(s.tx_ring),12);
   circ_buf_consume(&(s.tx_ring),10);
   int len = 20;
   int a =  dma_serial_write(COM0, test_pattern_1, len);
   while(a!=len){
        //delay_1ms(100);
        a = a + dma_serial_write(&s, test_pattern_1+a, 20-a);
   }
   while(1);
   return 0;
}
