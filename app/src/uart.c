#include "uart.h"
#include "clock.h"
#include <stddef.h> //NULL
#include "stm32g071xx.h"



#define RX_BUF_SIZE 64U
static volatile uint8_t g_rx_buf[RX_BUF_SIZE] = {0};
static volatile uint32_t g_rx_overrun = 0U;
static volatile uint32_t g_rx_head = 0U;
static volatile uint32_t g_rx_tail = 0U;
static volatile uint32_t g_rx_dropped = 0U; //biến cập nhật khi buffer đầy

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

void uart2_init(void){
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

void uart2_putc (char c){
    while ((USART2 -> ISR & USART_ISR_TXE_TXFNF_Msk) != USART_ISR_TXE_TXFNF_Msk){ //TX FIFO Not Full (trùng với TXE khi không bật fifo)
        //đợi đến khi bằng 1 thì mới được truyền giá trị (tức là đã empty)
    }
    USART2 -> TDR = (uint8_t)c;
}

void uart2_flush (void){
    while ((USART2 -> ISR & USART_ISR_TC_Msk) != USART_ISR_TC_Msk){
        //chờ cờ TC raise lên 1 thì là xong hoàn toàn
    }
}

void uart2_puts (const char* s){
    if (s == NULL){
        return;
    }
    while (*s != '\0'){
        uart2_putc(*s);
        s++;
    }
}
uint8_t uart2_read_byte(uint8_t *out){
    if(g_rx_tail == g_rx_head){
        //bộ đệm rỗng
        return 0U;
    }
    uint32_t next_index = (g_rx_tail + 1) & (RX_BUF_SIZE - 1); 
    *out = g_rx_buf[g_rx_tail];
    g_rx_tail = next_index;
    return 1U;
}
