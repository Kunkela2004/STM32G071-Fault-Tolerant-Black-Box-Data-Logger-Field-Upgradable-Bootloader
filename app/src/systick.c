#include "systick.h"
#include "clock.h"
#include "stm32g071xx.h"

static volatile uint32_t g_ms = 0U;


void SysTick_Handler(void){
    g_ms += 1;
}

uint32_t systick_get_ms(void){
    return g_ms;
}

void systick_init_1ms(void){
    SysTick->LOAD = (SYSCLK_HZ / 1000U) - 1U; //nạp giá trị 
    SysTick->VAL = 0 ; // bộ đếm hiện tại, xoá về 0 để tránh rác.

    /* PM0223 trang 71
    bit 2 = 1: CLKSOURCE (processor clock HCLK = 64 MHz. Bit 2 = 0 là HCLK/8 = 8 MHz.)
    bit 1 = 1: TICKINT (khi TICKINT = 1 thì bộ đếm về không, nhảy vào exception 15)
    bit 0 = 1: enable COUNTER: bắt đầ đếm ngay từ nhịp kế tiếp. 
    */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
    return;
}

void delay_ms(uint32_t ms){
    uint32_t start = g_ms;
    while ((g_ms - start) < ms){
        //không làm gì cả
    }
    return;
}

