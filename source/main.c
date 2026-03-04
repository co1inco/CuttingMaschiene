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

static inline int8_t sign(int32_t value) {
    if (value > 0) return 1;
    if (value < 0) return -1;
    return 0;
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

void start_timer1(void) {
    cli();
    TIMSK1 |= (1 << OCIE1A);
    sei();
}

void stop_timer1(void) {
    cli();
    TIMSK1 &= ~(1 << OCIE1A);
    sei();
}

void setup_timer1_ctc(uint16_t top) {
    cli();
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


void motorIO_init(void) {
    DDRB |= (1 << DDB1) | (1 << DDB2);
}

void set_motor_speed(int32_t period) {

    static int32_t old_value = 0;

    if (period == 0) {
        stop_timer1();
        return;
    }

    // Motor needs delay between DIR and PUL. Archived by delaying by one cycle
    if (sign(old_value) != sign(period)) {
        stop_timer1();
        //change direction

        if (period > 0) {
            PORTB &= ~(1 << PORT2);
        } 
        else {
            PORTB |= (1 << PORT2);
        }

        old_value = period;
        return;
    }

    old_value = period;


    uint16_t ticks;
    if (period < 0) 
        ticks = us_to_ticks(-period);
    else
        ticks = us_to_ticks(period);

    if (top_value == 0) top_value = 1;

    cli();
    OCR1A = ticks;
    sei();
    start_timer1();
}


static void adc_init(void) {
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
static uint16_t adc_read_channel(uint8_t ch) {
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


void remote_init(void) {

    DDRD &= ~(1 << DD2 | 1 << DD3 | 1 << DD4 | 1 << DD5);
}


// uint8_t remote_read() {
//     return (PIND >> 2) & 0x0f;
// }




int main(void) {
    motorIO_init();
    adc_init();

    uint8_t analogIn = 0;

    // int16_t adc = (int16_t)adc_read0();
    int16_t adc = 0; //(int16_t)adc_read1();
    
    int32_t period_us = 0;

    top_value = us_to_ticks(period_us); 
    if (top_value == 0) top_value = 1;
    setup_timer1_ctc(top_value);


    while (1) {
        
        _delay_ms(25);


        if ((PIND & (1 << DD2)) != 0) { // B

            adc = adc_read_channel(0);
            period_us = -map_adc_to_period_us_log(adc);
        
        }
        else if ((PIND & (1 << DD3)) != 0) { // D

            adc = adc_read_channel(1);
            period_us = -map_adc_to_period_us_log(adc);

        }
        else if ((PIND & (1 << DD4)) != 0) { // C

            adc = adc_read_channel(1);
            period_us = map_adc_to_period_us_log(adc);

        }
        else if ((PIND & (1 << DD5)) != 0) { // A

            adc = adc_read_channel(0);
            period_us = map_adc_to_period_us_log(adc);

        }
        else {
            period_us = 0;
        }


        set_motor_speed(period_us);


        // adc = map(0, 1023, -1023, 1023, adc_read0()) ;
        
        // // adc *= 2;

        // // period_us = map_adc_to_period_us(adc);
        // if (adc < 0) {
        //     adc = map(0, -1023, -511, 0, adc);
        //     period_us = ((int32_t)map_adc_to_period_us(adc * -1)) * -1;
        //     // period_us = map(MIN_PULSE_FREQ, MAX_PULSE_FREQ, MIN_PULSE_FREQ, MAX_PULSE_FREQ, period_us);
        // }
        // else {
        //     adc = map(0, 1023, 511, 0, adc);
        //     period_us = ((int32_t)map_adc_to_period_us(adc));
        // }
        
        // adc = adc_read_channel(analogIn);
        // period_us = map_adc_to_period_us_log(adc);

        // if (top_value > 0xff) {
        //     PORTB |= (1 << PORT2);
        // } else {
        //     PORTB &= ~(1 << PORT2);
        // }

        // set_motor_speed(period_us);

        // uint8_t sreg = SREG;
        // cli();

        // OCR1A = top_value;

        // SREG = sreg; 
    }
}