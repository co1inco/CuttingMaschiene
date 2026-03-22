#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "uart.h"

void uart_init(void) {
    UBRR0H = (uint8_t)(UBRR_VALUE >> 8);
    UBRR0L = (uint8_t)(UBRR_VALUE & 0xFF);
    UCSR0A = 0;
    UCSR0B = (1 << TXEN0); /* enable TX */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); /* 8-bit data */
}

void uart_tx(char c) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = (uint8_t)c;
}

void uart_puts(const char *s) {
    while (*s) uart_tx(*s++);
}

/* simple itoa for positive integers, outputs via uart_puts */
void uart_print_uint16(uint16_t v) {
    char buf[6]; /* up to "1023\0" */
    int i = 0;
    if (v == 0) { uart_tx('0'); return; }
    while (v && i < 5) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    while (i--) uart_tx(buf[i]);
}

int __putchar(int ch)
{
    uart_tx((char)ch);
    return ch;
}