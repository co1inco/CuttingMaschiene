#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "analog.h"



void adc_init(void) {
    ADMUX = (1 << REFS0); /* REFS0=1 -> AVcc reference, REFS1=0 */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); /* ADEN + prescaler 128 */
    /* Do one dummy conversion to stabilize ADC */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
}

/* Ensure ADMUX channel bits (MUX[3:0]) match requested channel (0..7) without changing REFS bits */
static inline void adc_select_channel(uint8_t ch) {
    /* Keep REFS bits and other ADMUX bits; clear MUX[3:0] then set */
    ADMUX = (ADMUX & 0xF0) | (ch & 0x0F);
}

/* Start single conversion and wait; return 10-bit ADC value */
uint16_t adc_read_channel(uint8_t ch) {
    adc_select_channel(ch);
    /* start conversion */
    ADCSRA |= (1 << ADSC);
    /* wait for conversion complete */
    while (ADCSRA & (1 << ADSC));
    /* read result: ADCL must be read first */
    uint8_t low = ADCL;
    uint8_t high = ADCH;
    return (uint16_t)high << 8 | low;
}