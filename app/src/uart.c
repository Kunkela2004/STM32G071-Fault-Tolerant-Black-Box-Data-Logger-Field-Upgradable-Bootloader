#include "uart.h"
#include "clock.h"
#include <stddef.h> //NULL
#include "stm32g071xx.h"



#define RX_BUF_SIZE 64U
#define USART2_RX_DMAMUX 52U

static volatile uint8_t g_rx_buf[RX_BUF_SIZE] = {0};

static volatile uint32_t g_rx_tail = 0U;

static volatile uint32_t g_rx_idle_count = 0U;
static volatile uint32_t g_rx_fe_count = 0U; //framing error
static volatile uint32_t g_rx_ne_count = 0U; //noise error
static volatile uint32_t g_rx_ore_count = 0U; // overrun error


void USART2_IRQHandler(void){
    //chụp 1 lần để đọc và kiểm tra, tránh đang đọc ở frame này mà lại bị phần cứng ghi đè ở frame khác
    uint32_t isr = USART2 -> ISR;
    if((isr & USART_ISR_IDLE) ==  USART_ISR_IDLE){
        USART2 -> ICR = USART_ICR_IDLECF; //ghi 1 để xoá cờ
        g_rx_idle_count ++;
    }
    if((isr & USART_ISR_ORE) ==  USART_ISR_ORE){
        USART2 -> ICR = USART_ICR_ORECF; //ghi 1 để xoá cờ
        g_rx_ore_count ++;
    }
    if((isr & USART_ISR_FE) ==  USART_ISR_FE){
        USART2 -> ICR = USART_ICR_FECF; //ghi 1 để xoá cờ
        g_rx_fe_count ++;
    }
    if((isr & USART_ISR_NE) ==  USART_ISR_NE){
        USART2 -> ICR = USART_ICR_NECF; //ghi 1 để xoá cờ
        g_rx_ne_count ++;
    }
}

static void uart2_rx_dma_init(void){
    //b1: bật clock cho khối DMA
    RCC -> AHBENR |= RCC_AHBENR_DMA1EN;

    //b2: cho biết lấy ở đâu, cất vào đâu, bao nhiêu ô. DMA1 có 7 kênh nên ta dùng kênh 1
    DMA1_Channel1 -> CPAR = (uint32_t)&(USART2 -> RDR); //peripheral address register: đọc ở đâu
    DMA1_Channel1 -> CMAR = (uint32_t)g_rx_buf;
    DMA1_Channel1 -> CNDTR = RX_BUF_SIZE;

    //b3: chọn cách chạy. đây là thanh ghi cấu hình cách DMA truyền dữ liệu
    DMA1_Channel1 -> CCR |= (DMA_CCR_MINC_Msk | DMA_CCR_CIRC); 
    //MINC: sau mỗi byte thì địa chỉ trong RAM tăng lên 1, không có thì mọi byte rơi vào ô 0
    //CIRC: hết mảng thì quay về đầu
    
    //b4: nối USART2 với kênh 1
    /*  Nhiều ngoại vi cùng muốn dùng DMA, nên trước mỗi kênh có một bộ chọn gọi là DMAMUX (DMA request multiplexer). 
    Ghi số hiệu ngoại vi vào, bộ chọn sẽ nối ngoại vi đó tới kênh DMA */
    //ở đây USART2_RX có số 52 trang 298
    DMAMUX1_Channel0 -> CCR = USART2_RX_DMAMUX; //chỉ có 1 DMAMUX nên đánh số 1. Channel1 trong DMA1 tương ứng với channel0 của DMAMUX

    //b5: bật kênh DMA_Channel1
    DMA1_Channel1 -> CCR |= DMA_CCR_EN; 

    //b6: cho USART gọi DMA
    USART2 -> CR3 |= USART_CR3_DMAR_Msk;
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
    USART2 -> CR1 |= USART_CR1_IDLEIE_Msk; //bằng 1 thì cờ IDLE được phép gọi ngắt
    USART2 -> CR3 |= USART_CR3_EIE_Msk; //bằng 1 thì cho phép FE, NE, ORE ngắt CPU và gọi handler
    //cho phép ngắt
    NVIC_SetPriority(USART2_IRQn, 2U);
    NVIC_EnableIRQ(USART2_IRQn);

    //cho phép nhận qua DMA
    uart2_rx_dma_init();
    USART2 -> CR1 |= USART_CR1_UE_Msk;
}

static uint32_t rx_head(void){
    uint32_t head = 0;
    head = RX_BUF_SIZE - (DMA1_Channel1 -> CNDTR);
    head = head & (RX_BUF_SIZE - 1);
    return head;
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
    if(g_rx_tail == rx_head()){
        //bộ đệm rỗng
        return 0U;
    }
    uint32_t next_index = (g_rx_tail + 1) & (RX_BUF_SIZE - 1); 
    *out = g_rx_buf[g_rx_tail];
    g_rx_tail = next_index;
    return 1U;
}
