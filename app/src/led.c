#include "led.h"
#include "stm32g071xx.h"


void led_on(void){
    GPIOA->BSRR = GPIO_BSRR_BS5;
}

void led_off(void){
    GPIOA->BSRR = GPIO_BSRR_BR5;
}

void led_init(void){
    /* 
    *(volatile uint32_t*)0x40021034 |= 1U; //bật clock. 0x40021034 là địa chỉ của RCC_IOPENR
    //mặc định 0xEBFFFFFF muốn thành 0xEBFFF7FF (...1111 0111 1111 1111)  -> ghi thành 01 (bit 11 và 10)
    uint32_t MODER = *(volatile uint32_t*)0x50000000;
    MODER &= ~(3U << 10);//xóa bit
    MODER |= (1U << 10);
    *(volatile uint32_t*)0x50000000 = MODER; //cấu hình chân PA5 là chế độ ouput
    //mặc định là 0x00000000, muốn thành 0x00000020 (...0010 0000) -> ghi 1 vào bit 5
    *(volatile uint32_t*)0x50000018 = 1U << 5; //ghi BS5 vào BSRR
     */

    RCC -> IOPENR |= RCC_IOPENR_GPIOAEN;
    //PA5 = output: MODER bit 11:10 (MODE5[1:0]) = 01
    uint32_t moder = GPIOA -> MODER; //đọc lấy giá trị của thanh ghi MODER ra biến tạm
    moder &= ~ GPIO_MODER_MODE5_Msk; //Msk là đại diện cho bit được chọn, chọn bit nào bit đó bằng 1, còn lại bằng 0. ở đây ta muốn xoá 2 bit
    moder |= GPIO_MODER_MODE5_0; //output
    GPIOA -> MODER = moder;
    led_on();
}
