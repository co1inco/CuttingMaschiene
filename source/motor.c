#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include "helper.h"
#include "motor.h"


static MotorDir OldDirection = (MotorDir)0;

ISR(TIMER1_COMPA_vect) {
    // Start pulse: set PB1 (OC1A / Arduino D9) high
    PORTB |= (1 << PIN_MOTOR_PUL);
    // PORTB ^= (1 << PORTB1);

    // Schedule an internal short delay using busy-wait calibrated in ticks:
    // Use OCR1B to generate a second compare for ending the pulse.
    OCR1B = TCNT1 + us_to_ticks(fixed_width_us);
    // Enable Compare B interrupt to clear pulse later
    TIMSK1 |= (1 << OCIE1B);
}

ISR(TIMER1_COMPB_vect) {
    // End pulse: clear PB1
    PORTB &= ~(1 << PIN_MOTOR_PUL);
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


static uint32_t motor_rpm_to_ticks(uint32_t rpm) {

    if (rpm == 0 || MOTOR_PULSE_PER_ROTATION == 0) return UINT32_MAX; // invalid: return large sentinel

    // Use 64-bit intermediates to avoid overflow: denom = RPM * pulses
    uint64_t denom = (uint64_t)rpm * (uint64_t)MOTOR_PULSE_PER_ROTATION;

    // Compute numerator = F_CPU * 60. Use 64-bit.
    uint64_t numer = (uint64_t)F_CPU * 60ULL / 8; // not sure why i need to / 8

    // For rounding to nearest, add denom/2 before division.
    uint64_t ticks64 = (numer + denom / 2ULL) / denom;

    // If you use a timer prescaler >1, adjust numerator: numer = F_CPU * prescaler * 60
    // Clamp to 32-bit result if needed
    if (ticks64 > UINT32_MAX) return UINT32_MAX;
    return (uint32_t)ticks64;
}



void motor_init(void) {
    DDRB |= (1 << PIN_MOTOR_PUL) | (1 << PIN_MOTOR_DIR);
    setup_timer1_ctc(1);
}

void motor_set_direction(MotorDir direction) {

    // Note: datasheet recommends at least 5us until the next PUL. Ignored for now

    if (OldDirection == direction || direction == MotorDirNone)
        return;

    if (direction == MotorLeft) {
        PORTB &= ~(1 << PIN_MOTOR_DIR);
    } 
    else {
        PORTB |= (1 << PIN_MOTOR_DIR);
    }

    OldDirection = direction;
}

void motor_set_period(uint32_t period) {
    //TODO
} 


void motor_set_speed(int32_t period) {

    if (period == 0) {
        stop_timer1();
        return;
    }

    MotorDir direction = period > 0 ? MotorLeft : MotorRight;
    motor_set_direction(direction);


    uint16_t ticks;
    if (period < 0) 
        ticks = us_to_ticks(-period);
    else
        ticks = us_to_ticks(period);

    cli();
    OCR1A = ticks;
    sei();
    start_timer1();
}


void motor_set_rpm(int32_t rpm) {

    if (rpm == 0) {
        stop_timer1();
        return;
    }

    // MotorDir direction = rpm > 0 ? MotorLeft : MotorRight;
    // motor_set_direction(direction);

    if (rpm < 0) {
        rpm *= -1;
    }


    uint16_t ticks = motor_rpm_to_ticks(rpm);

    cli();
    OCR1A = ticks;
    sei();
    start_timer1();

}

