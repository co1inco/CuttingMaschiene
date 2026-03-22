#ifndef UART_H
#define UART_H

#define BAUD 38400
#define UBRR_VALUE ((F_CPU/16/BAUD) - 1)

void uart_init(void);
void uart_puts(const char *s);
void uart_print_uint16(uint16_t v);

#endif