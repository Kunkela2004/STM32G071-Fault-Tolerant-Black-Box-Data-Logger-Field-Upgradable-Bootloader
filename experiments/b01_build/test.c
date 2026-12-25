
//day la comment
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "stm32g071xx.h" //bên trong đã #include "core_cm0plus.h"


#define LED_PIN 5
#define PCLK_HZ         64000000U
#define UART2_BAUD      115200U
#define RX_BUF_SIZE 64U //cortex M0+ không có khối chia nên bufsize cần dạng luỹ thừa củ 2
#define LINE_SIZE 32U

uint32_t counter = 3;
uint32_t ticks;
volatile uint32_t g_ms = 0;

volatile int32_t g_fast = 1;       // 1 = nháy 500 ms, -1 = nháy 100 ms
volatile uint32_t g_btn_count = 0u;  // số lần nhấn chưa xử lý

volatile uint32_t g_rx_overrun = 0U;
static uint8_t g_rx_buf[RX_BUF_SIZE] = {0};
static volatile uint32_t g_rx_head = 0U;
static volatile uint32_t g_rx_tail = 0U;
volatile uint32_t g_rx_dropped = 0U; //biến cập nhật khi buffer đầy

static char g_line[LINE_SIZE]; //các ký tự đang nhập
static uint8_t g_line_len = 0U;


static uint8_t rx_push (uint8_t byte){
    uint32_t next_index = (g_rx_head + 1) & (RX_BUF_SIZE - 1);
    if (next_index == g_rx_tail){
        //buffer đầy
        g_rx_dropped ++;
        return 0U;
    }
    g_rx_buf[g_rx_head] = byte;
    g_rx_head = next_index;
    return 1U;
}

static uint8_t rx_pop (uint8_t* out){
    if(g_rx_tail == g_rx_head){
        //bộ đệm rỗng
        return 0U;
    }
    uint32_t next_index = (g_rx_tail + 1) & (RX_BUF_SIZE - 1); 
    *out = g_rx_buf[g_rx_tail];
    g_rx_tail = next_index;
    return 1U;
}

static uint8_t line_push(void){
    uint8_t temp_byte = 0;
    while(rx_pop(&temp_byte)){
        if(temp_byte == '\r'){
            // không làm gì
        }else if(temp_byte == '\n'){
            //kết thúc chuỗi
            if(g_line_len > 0U){
                g_line[g_line_len] = '\0';
                g_line_len = 0;
                return 1U;
            }
        }else if (g_line_len < (LINE_SIZE - 1)){
            g_line[g_line_len] = temp_byte;
            g_line_len ++;
        }
    }

    //không có gì push nữa
    return 0U;

    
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

void USART2_IRQHandler(void){
    if((USART2 -> ISR & USART_ISR_ORE_Msk) != 0){
        //nếu có ORE thì phải ghi 1 vào bit ORECF của thanh ghi ICR
        USART2 -> ICR = USART_ICR_ORECF; //dùng = mà không cần |= là vì ghi 0 không sao, ghi 1 thì xoá cờ, không ảnh hưởng đến các thành phần khác
        g_rx_overrun ++;
    }

    if((USART2 -> ISR & USART_ISR_RXNE_RXFNE_Msk) != 0U){
        //nếu đã ghi xong vào RDR, thì đọc ra, cập nhật cờ và thoát
        rx_push((uint8_t)USART2->RDR);
    }
    return;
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

static void uart2_init(void){
    //b1: bật clock GPIOA, gán với chân TX, RX của USART2
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
    uint32_t afr0 = GPIOA->AFR[0];
    afr0 &= ~GPIO_AFRL_AFSEL2_Msk; //xoá 4 bit cho vị trí của PA2
    afr0 &= ~GPIO_AFRL_AFSEL3_Msk; //xoá 4 bit cho vị trí của PA3
    afr0 |= GPIO_AFRL_AFSEL2_0; //hậu tố 0 là bật bit 0 trong nhóm 4 bit, tức 0001
    afr0 |= GPIO_AFRL_AFSEL3_0;
    GPIOA->AFR[0] = afr0;

    //b2: cấu hình ở chế độ alternative
    uint32_t moder = GPIOA->MODER;
    moder &= ~GPIO_MODER_MODE2_Msk;
    moder &= ~GPIO_MODER_MODE3_Msk;
    moder |= GPIO_MODER_MODE2_1;
    moder |= GPIO_MODER_MODE3_1;
    GPIOA->MODER = moder;

    //b3: bật clock cho khối USART2 qua RCC_APBENR1
    //USART nằm trên bus ngoại vi (không nằm trên IOPORT như GPIO) APB, nên công tắc cấp clock nằm ở thanh ghi RCC_APBENR1
    RCC -> APBENR1 |= RCC_APBENR1_USART2EN;

    //b4: Cấu hình UART
    //trước khi cấu hình thì cần phải set bit UE về 0, sau đó mới set về 1
    //thực ra mặcd định thanh ghi CR1 đều bằng 0, ta có thể gán = 0U, nhưng làm thế này để hiểu rõ hơn
    USART2 -> CR1 &= ~USART_CR1_UE_Msk;
    //chọn chế độ 8 bit dữ liệu: cấu hình bit M[1:0] (bit 28 và bit 12) trong thanh ghi CR1
    USART2 -> CR1 &= ~(USART_CR1_M0_Msk | USART_CR1_M1_Msk); //M1M0 = 00: chế độ truyền 8 bit dữ liệu
    //tắt parity kiểm tra chẵn lẻ
    USART2 -> CR1 &= ~(USART_CR1_PCE_Msk); //PCE: Parity control enable
    //Oversampling by 16: chia 16 mẫu để lấy dữ liệu chính xác
    USART2 -> CR1 &= ~USART_CR1_OVER8_Msk; //chỉ có 2 chế độ 8 và 16, tắt 8 thì bật 16 và ngược lại

    //tính tốc độ baudrate (USART_BRR)
    USART2 -> BRR = (PCLK_HZ + (UART2_BAUD / 2U)) / UART2_BAUD;
    USART2 -> CR1 |= USART_CR1_TE_Msk;// transmit enable. ở đây ta chỉ cần truyền dữ liệu thôi
    USART2 -> CR1 |= USART_CR1_RE_Msk; // bài tiếp theo cần bật chế độ nhận. bit này là cho phép phần cứng nhận dữ liệu
    USART2 -> CR1 |= USART_CR1_RXNEIE_RXFNEIE_Msk; //cho phép ngoại vi phát yêu cầu ngắt
    USART2 -> CR1 |= USART_CR1_UE_Msk;
    NVIC_SetPriority(USART2_IRQn, 1u);
    NVIC_EnableIRQ(USART2_IRQn);
}

static void uart2_putc (char c){
    while ((USART2 -> ISR & USART_ISR_TXE_TXFNF_Msk) != USART_ISR_TXE_TXFNF_Msk){ //TX FIFO Not Full (trùng với TXE khi không bật fifo)
        //đợi đến khi bằng 1 thì mới được truyền giá trị (tức là đã empty)
    }
    USART2 -> TDR = (uint8_t)c;
}

static void uart2_flush (void){
    while ((USART2 -> ISR & USART_ISR_TC_Msk) != USART_ISR_TC_Msk){
        //chờ cờ TC raise lên 1 thì là xong hoàn toàn
    }
}

static void uart2_puts (const char* s){
    if (s == NULL){
        return;
    }
    while (*s != '\0'){
        uart2_putc(*s);
        s++;
    }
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
    uart2_init();

    const char* string_hello = "STM32G071 UART2 ready\r\n";
    uart2_puts(string_hello);
    while(1){
        uint32_t presses = 0U;
        __disable_irq(); //tắt ngắt
        presses = g_btn_count;
        g_btn_count = 0U;
        __enable_irq();
        if(presses % 2 == 1){
            g_fast = -g_fast;
            if (g_fast == 1){
                uart2_puts("Mode: SLOW\r\n");
            }else uart2_puts("Mode: FAST\r\n");
        }
        while (line_push() != 0U){
            if (strcmp(g_line, "fast") == 0){
                g_fast = -1;
            } else if (strcmp(g_line, "slow") == 0){
                g_fast = 1;
            } else {
                uart2_puts("Unknow command\r\n");
            }
        }
        
        blink_led(g_fast);
    }
}

