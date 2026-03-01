#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <math.h>


#define HZ_TO_S(hz) 1 / hz
#define HZ_TO_MS(hz) 1000 /  hz
#define KHZ_TO_MS(hz) 1 / hz
#define KHZ_TO_US(hz) 1000 / hz

#define MIN_PULSE_FREQ 2
#define MAX_PULSE_FREQ 100


volatile uint16_t top_value = 16000;    // controls frequency (Timer1 OCR1A). Example default.
const uint16_t fixed_width_us = 5;    // fixed pulse width in microseconds


// Helper: convert microseconds to timer ticks with prescaler 8
static inline uint16_t us_to_ticks(uint32_t us) {
    return (uint16_t)((F_CPU / 8UL) * us / 1000000UL);
}


static inline uint32_t map(uint32_t iMin, uint32_t iMax, uint32_t oMin, uint32_t oMax, uint32_t value) {

    return (value - iMin) * (oMax - oMin) / (iMax - iMin) + oMin;
}

ISR(TIMER1_COMPA_vect) {
    // Start pulse: set PB1 (OC1A / Arduino D9) high
    PORTB |= (1 << PORTB1);
    // PORTB ^= (1 << PORTB1);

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



void adc_init(void) {
    // AVcc reference, select ADC0 (A0)
    ADMUX = (1 << REFS0);
    ADCSRA = (1 << ADEN)  // enable ADC
           | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // prescaler = 128
}

uint16_t adc_read0(void) {
    ADMUX = (ADMUX & 0xf0) | 0;
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}


// Map ADC (0..1023) to period_us (min..max)
static inline uint32_t map_adc_to_period_us(uint16_t adc) {
    // const uint32_t min_us = KHZ_TO_US(2);   // 2 kHz
    // const uint32_t max_us = KHZ_TO_US(20);  // 200 Hz
    // return min_us + ((uint32_t)adc * (max_us - min_us)) / 1023UL;

    return map(0, 1023, KHZ_TO_US(MAX_PULSE_FREQ), KHZ_TO_US(MIN_PULSE_FREQ), adc);
}

static inline uint32_t map_adc_to_period_us_log(uint16_t adc) {
    const float f_min = MIN_PULSE_FREQ * 1000.0f; // 2000.0f;   // lowest frequency in Hz (adjust)
    const float f_max = MAX_PULSE_FREQ * 1000.0f; // 100000.0f;  // highest frequency in Hz (adjust)
    // float ratio = (float)adc / 1023.0f;
    float ratio = powf((float)adc / 1023.0f, 0.3f);
    // frequency = f_min * (f_max/f_min)^(ratio)
    float freq = f_min * powf(f_max / f_min, ratio);
    // period in microseconds = 1e6 / freq
    return (uint32_t)(1000000.0f / freq);
}

int main(void) {
    adc_init();

    uint16_t adc = adc_read0();
    uint32_t period_us = map_adc_to_period_us(adc);

    top_value = us_to_ticks(period_us); 
    if (top_value == 0) top_value = 1;
    setup_timer1_ctc(top_value);


    DDRB |= (1 << DDB2);

    while (1) {
        
        _delay_ms(50);

        adc = adc_read0();
        // period_us = map_adc_to_period_us(adc);
        period_us = map_adc_to_period_us_log(adc);

        top_value = us_to_ticks(period_us);

        // if (top_value > 0xff) {
        //     PORTB |= (1 << PORT2);
        // } else {
        //     PORTB &= ~(1 << PORT2);
        // }


        if (top_value == 0) top_value = 1;

        uint8_t sreg = SREG;
        cli();

        OCR1A = top_value;

        SREG = sreg; 
    }
}