#include <stdint.h>
#include <string.h>
#include "clock.h"
#include "systick.h"
#include "uart.h"
#include "button.h" 
#include "led.h"




#define LINE_SIZE 32U


static int32_t g_fast = 1;       // 1 = nháy 500 ms, -1 = nháy 100 ms

static char g_line[LINE_SIZE]; //các ký tự đang nhập
static uint8_t g_line_len = 0U;


static uint8_t line_push(void){
    uint8_t temp_byte = 0;
    while(uart2_read_byte(&temp_byte)){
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

static void blink_led(int32_t led_mode){
    if(led_mode == 1){
        delay_ms(500);
        led_off();
        delay_ms(500);
        led_on();
    }else if(led_mode == -1){
        delay_ms(100);
        led_off();
        delay_ms(100);
        led_on();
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
        uint32_t presses = button_take_presses();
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

