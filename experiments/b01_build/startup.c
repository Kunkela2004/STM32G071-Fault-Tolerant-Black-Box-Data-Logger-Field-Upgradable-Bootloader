#include <stdint.h>
extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;


void Reset_Handler(void);
uint32_t add (uint32_t a, uint32_t b);
int main(void);

void Default_Handler(void){
    while(1){}
}


//khai báo các hàm, tạm trỏ về Default_Handler
void NMI_Handler(void) __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler")));
void WWDG_IRQHandler(void) __attribute__((weak, alias("Default_Handler"))); //watchdog
void PVD_IRQHandler(void) __attribute__((weak, alias("Default_Handler"))); //Programmable Voltage Detector
void RTC_TAMP_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void FLASH_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void RCC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void EXTI0_1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void EXTI2_3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void EXTI4_15_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void UCPD1_2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel2_3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void DMA1_Ch4_7_DMAMUX1_OVR_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void ADC1_COMP_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM1_BRK_UP_TRG_COM_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM1_CC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM3_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM6_DAC_LPTIM1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM7_LPTIM2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM14_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM15_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM16_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM17_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void I2C1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void I2C2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void SPI1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void SPI2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART3_4_LPUART1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void CEC_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

/* Vector table: 48 ô x 4 byte = 192 byte (0xC0), linker đặt ở đầu Flash 0x0800_0000 (test.ld).
 * Cột chú thích:
 *   ô      = số thứ tự exception (exception number), RM0444 Table 61 trang 313
 *   offset = vị trí tính từ đầu bảng = ô x 4 (RM0444 Table 61, cột "Address")
 *   địa chỉ = địa chỉ thật trong Flash = 0x0800_0000 + offset
 *   IRQ    = số yêu cầu ngắt của NVIC = ô - 16 (chỉ có từ ô 16 trở đi; = XXX_IRQn trong stm32g071xx.h)
 *            ô 0..15 là exception của lõi Cortex-M0+; ô 16..47 là 32 đường IRQ từ ngoại vi ST qua NVIC
 */
__attribute__((section(".isr_vector"))) const uint32_t vector_table[] = {
                                                  /*  ô | offset | địa chỉ     | IRQ | ghi chú */
    (uint32_t)&_estack,                           /*  0 | 0x00   | 0x0800_0000 |     | giá trị nạp vào SP (MSP) khi reset */
    (uint32_t)&Reset_Handler,                     /*  1 | 0x04   | 0x0800_0004 |     | Reset */
    (uint32_t)&NMI_Handler,                       /*  2 | 0x08   | 0x0800_0008 |     | NMI */
    (uint32_t)&HardFault_Handler,                 /*  3 | 0x0C   | 0x0800_000C |     | HardFault */
    0,                                            /*  4 | 0x10   | 0x0800_0010 |     | reserved */
    0,                                            /*  5 | 0x14   | 0x0800_0014 |     | reserved */
    0,                                            /*  6 | 0x18   | 0x0800_0018 |     | reserved */
    0,                                            /*  7 | 0x1C   | 0x0800_001C |     | reserved */
    0,                                            /*  8 | 0x20   | 0x0800_0020 |     | reserved */
    0,                                            /*  9 | 0x24   | 0x0800_0024 |     | reserved */
    0,                                            /* 10 | 0x28   | 0x0800_0028 |     | reserved */
    (uint32_t)&SVC_Handler,                       /* 11 | 0x2C   | 0x0800_002C |     | SVCall */
    0,                                            /* 12 | 0x30   | 0x0800_0030 |     | reserved */
    0,                                            /* 13 | 0x34   | 0x0800_0034 |     | reserved */
    (uint32_t)&PendSV_Handler,                    /* 14 | 0x38   | 0x0800_0038 |     | PendSV */
    (uint32_t)&SysTick_Handler,                   /* 15 | 0x3C   | 0x0800_003C |     | SysTick */
    (uint32_t)&WWDG_IRQHandler,                   /* 16 | 0x40   | 0x0800_0040 |   0 */
    (uint32_t)&PVD_IRQHandler,                    /* 17 | 0x44   | 0x0800_0044 |   1 */
    (uint32_t)&RTC_TAMP_IRQHandler,               /* 18 | 0x48   | 0x0800_0048 |   2 */
    (uint32_t)&FLASH_IRQHandler,                  /* 19 | 0x4C   | 0x0800_004C |   3 */
    (uint32_t)&RCC_IRQHandler,                    /* 20 | 0x50   | 0x0800_0050 |   4 */
    (uint32_t)&EXTI0_1_IRQHandler,                /* 21 | 0x54   | 0x0800_0054 |   5 */
    (uint32_t)&EXTI2_3_IRQHandler,                /* 22 | 0x58   | 0x0800_0058 |   6 */
    (uint32_t)&EXTI4_15_IRQHandler,               /* 23 | 0x5C   | 0x0800_005C |   7 */
    (uint32_t)&UCPD1_2_IRQHandler,                /* 24 | 0x60   | 0x0800_0060 |   8 */
    (uint32_t)&DMA1_Channel1_IRQHandler,          /* 25 | 0x64   | 0x0800_0064 |   9 */
    (uint32_t)&DMA1_Channel2_3_IRQHandler,        /* 26 | 0x68   | 0x0800_0068 |  10 */
    (uint32_t)&DMA1_Ch4_7_DMAMUX1_OVR_IRQHandler, /* 27 | 0x6C   | 0x0800_006C |  11 */
    (uint32_t)&ADC1_COMP_IRQHandler,              /* 28 | 0x70   | 0x0800_0070 |  12 */
    (uint32_t)&TIM1_BRK_UP_TRG_COM_IRQHandler,    /* 29 | 0x74   | 0x0800_0074 |  13 */
    (uint32_t)&TIM1_CC_IRQHandler,                /* 30 | 0x78   | 0x0800_0078 |  14 */
    (uint32_t)&TIM2_IRQHandler,                   /* 31 | 0x7C   | 0x0800_007C |  15 */
    (uint32_t)&TIM3_IRQHandler,                   /* 32 | 0x80   | 0x0800_0080 |  16 */
    (uint32_t)&TIM6_DAC_LPTIM1_IRQHandler,        /* 33 | 0x84   | 0x0800_0084 |  17 */
    (uint32_t)&TIM7_LPTIM2_IRQHandler,            /* 34 | 0x88   | 0x0800_0088 |  18 */
    (uint32_t)&TIM14_IRQHandler,                  /* 35 | 0x8C   | 0x0800_008C |  19 */
    (uint32_t)&TIM15_IRQHandler,                  /* 36 | 0x90   | 0x0800_0090 |  20 */
    (uint32_t)&TIM16_IRQHandler,                  /* 37 | 0x94   | 0x0800_0094 |  21 */
    (uint32_t)&TIM17_IRQHandler,                  /* 38 | 0x98   | 0x0800_0098 |  22 */
    (uint32_t)&I2C1_IRQHandler,                   /* 39 | 0x9C   | 0x0800_009C |  23 */
    (uint32_t)&I2C2_IRQHandler,                   /* 40 | 0xA0   | 0x0800_00A0 |  24 */
    (uint32_t)&SPI1_IRQHandler,                   /* 41 | 0xA4   | 0x0800_00A4 |  25 */
    (uint32_t)&SPI2_IRQHandler,                   /* 42 | 0xA8   | 0x0800_00A8 |  26 */
    (uint32_t)&USART1_IRQHandler,                 /* 43 | 0xAC   | 0x0800_00AC |  27 */
    (uint32_t)&USART2_IRQHandler,                 /* 44 | 0xB0   | 0x0800_00B0 |  28 */
    (uint32_t)&USART3_4_LPUART1_IRQHandler,       /* 45 | 0xB4   | 0x0800_00B4 |  29 */
    (uint32_t)&CEC_IRQHandler,                    /* 46 | 0xB8   | 0x0800_00B8 |  30 */
    0,                                            /* 47 | 0xBC   | 0x0800_00BC |  31 | reserved */
};

void Reset_Handler(void){
    uint32_t* src = &_sidata;
    uint32_t* dst = &_sdata;
    while (dst < &_edata){
        *dst = *src;
        src++;
        dst++;
    }
    dst = &_sbss;
    while(dst < & _ebss){
        *dst = 0;
        dst++;
    }
    main();
    while (1);
}



