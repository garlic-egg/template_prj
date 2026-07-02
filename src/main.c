#include "gd32f30x.h"
#include "systick.h"

int main(void)
{
    // 使能 GPIOC 时钟（GD32F307C 评估板 LED2 接 PC0）
    rcu_periph_clock_enable(RCU_GPIOC);

    // 配置 PC0 为推挽输出
    gpio_init(GPIOC, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0);

    // 配置 SysTick 作为延时（定义在 systick.c 中）
    systick_config();

    while (1) {
        // 翻转 PC0
        gpio_port_write(GPIOC, gpio_output_port_get(GPIOC) ^ GPIO_PIN_0);
        delay_1ms(500);
    }
}
