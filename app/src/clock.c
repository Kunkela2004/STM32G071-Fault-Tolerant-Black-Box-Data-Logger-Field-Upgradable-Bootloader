#include "clock.h"
#include "stm32g071xx.h"


void clock_init_64mhz(void){
    /* 
    Bước 1: Cấu hình thanh ghi FLASH_ACR (RM0444 trang 94 95) 
    Thanh ghi địa chỉ 0x4002 2000
    Có chức năng đợi 2 nhịp CPU (do tốc độ mới cao hơn, flash không trả lời kịp)
    Ghi trường LATENCY (bit 2:0) = 010, dùng macro FLASH_ACR_LATENCY_Msk và FLASH_ACR_LATENCY_1 (= 0b010)
    */
    uint32_t temp = FLASH->ACR;
    temp &= ~FLASH_ACR_LATENCY_Msk; //xoá các bit được chọn
    temp |= FLASH_ACR_LATENCY_1;
    FLASH->ACR = temp;
    while((FLASH->ACR & FLASH_ACR_LATENCY_Msk) != FLASH_ACR_LATENCY_1){
        //Đợi
    }
    /* 
    Bước 2: Nạp cấu hình cho bộ PLL
    Thanh ghi: RCC_PLLCFGR, địa chỉ 0x4002 100C, (RM0444 trang 179 180 181 182)
    Đây là các thanh ghi đã được cấu hình các bộ số M = 1, N = 8, R = 2, mở cổng R.
    Sau khi tính toàn, nó là con số hex 0x30000802
    Ở đây ta lựa chọn phương pháp ghi đè thay vì OR từng bit
    */
    RCC->PLLCFGR = 0x30000802;
    /* 
    Bước 3: Bật PLL và đợi PLL
    Thanh ghi: RCC_CR, địa chỉ 0x4002 1000. (trang 174, trang 175)
    PLLON (bit 24) = 1, macro RCC_CR_PLLON. Sau đó đợi PLLRDY (bit 25) = 1, macro RCC_CR_PLLRDY
    Do chỉ cần thao tác trên 1 bit nên chỉ cần dùng |=, không cần chép, xoá, ghi
    */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) != RCC_CR_PLLRDY){
        //đợi đến khi sẵn sàng
    } 
    /* 
    Bước 4: Chuyển đổi nguồn SYSCLK sang PLL
    Thanh ghi: RCC_CFGR, địa chỉ 0x4002 1008 (trang 176, 177, 178, 179)
    SW (bit 2:0) = 010, tức chọn PLLRCLK. Dùng macro RCC_CFGR_SW_Msk và RCC_CFGR_SW_1 (= 0b010)
    Sau đó đợi SWS (bit 5:3) = 010. Dùng macro RCC_CFGR_SWS_Msk và RCC_CFGR_SWS_1
    */
    temp = RCC->CFGR;
    temp &= ~RCC_CFGR_SW_Msk;
    temp |= RCC_CFGR_SW_1;
    RCC->CFGR = temp;
    while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_1){
        //đợi đến khi sẵn sàng
    }
    return;
}

