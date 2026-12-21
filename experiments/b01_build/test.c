
//day la comment
#include <stdint.h>
#include "stm32g071xx.h" //bên trong đã #include "core_cm0plus.h"


#define LED_PIN 5

uint32_t counter = 3;
uint32_t ticks;
volatile uint32_t g_ms = 0;

volatile int32_t g_fast = 1;       // 1 = nháy 500 ms, -1 = nháy 100 ms
volatile uint32_t g_btn_count = 0u;  // số lần nhấn chưa xử lý

uint32_t add (uint32_t a, uint32_t b){
    return a + b + LED_PIN;
}

static void delay_ms(uint32_t ms){
    uint32_t start = g_ms;
    while ((g_ms - start) < ms){
        //không làm gì cả
    }
    return;
}

static void button_init(void){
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

void EXTI4_15_IRQHandler(void){//hàm này phải kiểm tra cờ ngắt EXTI
    //kiểm tra EXTI_FPR1 xem có đang pending cạnh False hay không
    if((EXTI->FPR1 & EXTI_FPR1_FPIF13) != 0U){
        EXTI->FPR1 = EXTI_FPR1_FPIF13; //ghi 1 để xoá bit.
        g_btn_count++;
    }
}

void SysTick_Handler(void){
    g_ms += 1;
}

static void systick_init_1ms(void){
    SysTick->LOAD = 63999; //nạp giá trị 
    SysTick->VAL = 0 ; // bộ đếm hiện tại, xoá về 0 để tránh rác.

    /* PM0223 trang 71
    bit 2 = 1: CLKSOURCE (processor clock HCLK = 64 MHz. Bit 2 = 0 là HCLK/8 = 8 MHz.)
    bit 1 = 1: TICKINT (khi TICKINT = 1 thì bộ đếm về không, nhảy vào exception 15)
    bit 0 = 1: enable COUNTER: bắt đầ đếm ngay từ nhịp kế tiếp. 
    */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
    return;
}

static void clock_init_64mhz(void){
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

static void led_init(void){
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
    GPIOA -> BSRR = GPIO_BSRR_BS5;
}

static void blink_led(int32_t led_mode){
    if(led_mode == 1){
        delay_ms(500);
        GPIOA -> BSRR = GPIO_BSRR_BR5;
        delay_ms(500);
        GPIOA -> BSRR = GPIO_BSRR_BS5;
    }else if(led_mode == -1){
        delay_ms(100);
        GPIOA -> BSRR = GPIO_BSRR_BR5;
        delay_ms(100);
        GPIOA -> BSRR = GPIO_BSRR_BS5;
    }
}

int main(void){
    clock_init_64mhz();
    button_init();
    led_init();
    systick_init_1ms();
    while(1){
        uint32_t presses = 0U;
        __disable_irq(); //tắt ngắt
        presses = g_btn_count;
        g_btn_count = 0U;
        __enable_irq();
        if(presses % 2 == 1){
            g_fast = -g_fast;
        }
        blink_led(g_fast);
    }
}

