#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "analog.h"
#include "motor.h"
#include "helper.h"
#include "remote.h"
#include "uart.h"


#define MIN_PULSE_FREQ 2
#define MAX_PULSE_FREQ 100


volatile uint16_t top_value = 16000;    // controls frequency (Timer1 OCR1A). Example default.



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


const uint32_t speed_lut[] = {
    50,
    150,
    300,
    600,
    1200,
    2000,
    3000,
    // 4000,
    // 5000
};


const size_t speed_lut_size = sizeof(speed_lut) / sizeof(speed_lut[0]);


uint8_t selected_lut_index = 0;
uint8_t selected_luts[2] = {
    0,
    6
};
const size_t lut_selections = sizeof(selected_luts) / sizeof(selected_luts[0]);



uint32_t get_current_rpm() {
    return speed_lut[selected_luts[selected_lut_index]];
}

void next_speed_mode() {
    selected_lut_index++;
    if (selected_lut_index >= lut_selections)
        selected_lut_index = 0;

}

void prev_speed_mode() {
    if (selected_lut_index == 0)
        selected_lut_index = lut_selections;
    selected_lut_index--;
}

void next_speed() {
    if (selected_luts[selected_lut_index] < (speed_lut_size-1))
        selected_luts[selected_lut_index]++;
}

void prev_speed() {
    if (selected_luts[selected_lut_index] > 0)
        selected_luts[selected_lut_index]--;
}



int main(void) {
    motor_init();
    adc_init();
    // uart_init();

    uint8_t analogIn = 0;

    // int16_t adc = (int16_t)adc_read0();
    int16_t adc = 0; //(int16_t)adc_read1();
    
    int32_t period_us = 0;

    top_value = us_to_ticks(period_us); 
    if (top_value == 0) top_value = 1;
    // setup_timer1_ctc(top_value);



    bool move = false;

    // bool fast_mode = false;
    int down_counter_a = 100;
    int down_counter_b = 100;

    const uint8_t max_double_tap_cycles = 8;

    while (1) {
        
        _delay_ms(25);

        remote_update();

        uint8_t kDown = remote_down();
        uint8_t kHeld = remote_held();
        uint8_t kUp = remote_up();

        if (IS_REMOTE_C(kDown)) {
            next_speed();
        }

        if (IS_REMOTE_D(kDown)) {
            prev_speed();
        }

        if (IS_REMOTE_A(kUp)) {
            down_counter_a = 0;
        }
        if (IS_REMOTE_B(kUp)) {
            down_counter_b = 0;
        }


        if (IS_REMOTE_A(kDown) && down_counter_a < max_double_tap_cycles) {
            next_speed_mode();
        }
        
        if (IS_REMOTE_B(kDown) && down_counter_b < max_double_tap_cycles) {
            prev_speed_mode();
        }
        down_counter_a++;
        down_counter_b++;

        
        if (IS_REMOTE_A(kDown)) {
            motor_set_direction(MotorRight);
            continue;
        }
        else if (IS_REMOTE_B(kDown)) {
            motor_set_direction(MotorLeft);
            continue;
        }

        if (IS_REMOTE_A(kHeld) || IS_REMOTE_B(kHeld)) {
            motor_set_rpm(get_current_rpm());
            // if (fast_mode) {
            //     motor_set_rpm(adc_read_channel(1));
            // }
            // else {
            //     motor_set_rpm(slow_motor_speed);
            // }
        }
        else {
            motor_set_rpm(0);
            // fast_mode = false;
        }


    }
}