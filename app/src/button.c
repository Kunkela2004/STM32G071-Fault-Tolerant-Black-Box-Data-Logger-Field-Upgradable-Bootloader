#include "button.h"
#include "stm32g071xx.h"

static volatile uint32_t g_btn_count = 0U;



void EXTI4_15_IRQHandler(void){//hàm này phải kiểm tra cờ ngắt EXTI
    //kiểm tra EXTI_FPR1 xem có đang pending cạnh False hay không
    if((EXTI->FPR1 & EXTI_FPR1_FPIF13) != 0U){
        EXTI->FPR1 = EXTI_FPR1_FPIF13; //ghi 1 để xoá bit.
        g_btn_count++;
    }
}

void button_init(void){
    //bật clock GPIOC
    RCC->IOPENR |= RCC_IOPENR_GPIOCEN;
    //PC13 sang input
    uint32_t moder = GPIOC->MODER;
    moder &= ~GPIO_MODER_MODE13_Msk; //xoá bằng 00 mặc định đã là input mode.
    GPIOC->MODER = moder;
    //chọn portC trong cấu hình ngắt, thanh ghi EXTI_EXTICR4
    //quy ước 0x00 là port A, 0x01 là port B, 0x02 là port C
    uint32_t temp = EXTI->EXTICR[3];
    temp &= ~EXTI_EXTICR4_EXTI13_Msk; //cú pháp này là trỏ tới phần tử thứ 4 trong mảng (kiểu uint32_t)
    temp |= EXTI_EXTICR4_EXTI13_1;
    EXTI->EXTICR[3] = temp;
    //bắt cạnh xuống (thanh ghi EXTI_FTSR1)
    EXTI->FTSR1 |= EXTI_FTSR1_FT13; //ghi 1: bật
    //mở mặt nạ (1: cho phép)
    EXTI->IMR1 |= EXTI_IMR1_IM13;
    NVIC_SetPriority(EXTI4_15_IRQn, 3u);   // 3 → 192, mức thấp nhất
    //Cho phép NVIC tiếp nhận IRQ
    NVIC_EnableIRQ(EXTI4_15_IRQn);//Lệnh này ghi 1 vào bit 7 của thanh ghi NVIC_ISER
    //Interrupt Set-Enable Register: cho phép ngắt
}

uint32_t button_take_presses(void){
    uint32_t presses = 0U;
    __disable_irq(); //tắt ngắt
    presses = g_btn_count;
    g_btn_count = 0U;
    __enable_irq();
    return presses;
}
