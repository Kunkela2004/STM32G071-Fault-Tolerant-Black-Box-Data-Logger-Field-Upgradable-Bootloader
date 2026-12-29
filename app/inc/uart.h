#ifndef UART_H
#define UART_H


#include <stdint.h>

#define UART2_BAUD 115200U


void uart2_init(void);
void uart2_putc(char c);
void uart2_puts(const char *s);
void uart2_flush(void);
uint8_t uart2_read_byte(uint8_t *out);


#endif

