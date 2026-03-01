#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

volatile uint16_t top_value = 16000;    // controls frequency (Timer1 OCR1A). Example default.
const uint16_t fixed_width_us = 100;    // fixed pulse width in microseconds
const uint32_t F_CPU_HZ = 16000000UL;   // CPU clock

// Helper: convert microseconds to timer ticks with prescaler 8
static inline uint16_t us_to_ticks(uint32_t us) {
    return (uint16_t)((F_CPU_HZ / 8UL) * us / 1000000UL);
}

ISR(TIMER1_COMPA_vect) {
    // Start pulse: set PB1 (OC1A / Arduino D9) high
    PORTB |= (1 << PORTB1);

    // Schedule an internal short delay using busy-wait calibrated in ticks:
    // Use OCR1B to generate a second compare for ending the pulse.
    OCR1B = TCNT1 + us_to_ticks(fixed_width_us);
    // Enable Compare B interrupt to clear pulse later
    TIMSK1 |= (1 << OCIE1B);
}

ISR(TIMER1_COMPB_vect) {
    // End pulse: clear PB1
    PORTB &= ~(1 << PORTB1);
    // Disable Compare B interrupt until next pulse
    TIMSK1 &= ~(1 << OCIE1B);
}

void setup_timer1_ctc(uint16_t top) {
    cli();
    // Configure PB1 as output (Arduino D9)
    DDRB |= (1 << DDB1);
    // Timer1 CTC mode: WGM12 = 1 (CTC using OCR1A)
    TCCR1A = 0;
    TCCR1B = (1 << WGM12);
    // Prescaler = 8
    TCCR1B |= (1 << CS11);
    // Set OCR1A top for period control
    OCR1A = top;
    // Disable OCR1B for now
    OCR1B = 0;
    // Enable Output Compare A interrupt (period)
    TIMSK1 = (1 << OCIE1A);
    sei();
}

int main(void) {
    // Example: fixed pulse width 100 us, variable frequency by changing top_value
    top_value = us_to_ticks(1000); // initial period: 1 ms -> 1 kHz
    setup_timer1_ctc(top_value);

    while (1) {
        // Example frequency sweep: change period every 500 ms
        _delay_ms(500);
        // increase period (lower freq)
        top_value += us_to_ticks(200); // +200 us
        if (top_value > us_to_ticks(5000)) top_value = us_to_ticks(500); // wrap
        OCR1A = top_value;
    }
}