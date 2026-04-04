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


int32_t speed_lut[] = {
    50,
    150,
    300,
    600,
    1200,
    1900,
    2500,
    // 3000,
    // 4000,
    // 5000
};


const size_t speed_lut_size = sizeof(speed_lut) / sizeof(speed_lut[0]);


uint8_t mode_current_config_index = 0;
uint8_t mode_configs[2] = {
    2,
    5
};
const size_t mode_config_count = sizeof(mode_configs) / sizeof(mode_configs[0]);



int32_t get_current_rpm() {
    return speed_lut[mode_configs[mode_current_config_index]];
}

void next_speed_mode() {
    mode_current_config_index++;
    if (mode_current_config_index >= mode_config_count)
        mode_current_config_index = 0;
}

void prev_speed_mode() {
    if (mode_current_config_index == 0)
        mode_current_config_index = mode_config_count;
    mode_current_config_index--;
}

void next_speed() {
    if (mode_configs[mode_current_config_index] < (speed_lut_size-1))
        mode_configs[mode_current_config_index]++;
}

void prev_speed() {
    if (mode_configs[mode_current_config_index] > 0)
        mode_configs[mode_current_config_index]--;
}

int32_t moveTowards(int32_t value, int32_t target, int32_t speed) {
    if (value < target) {
        value = value + speed;
        if (value > target) value = target;
    }
    else if (value > target) {
        value = value - speed;
        if (value < target) value = target;
    }
    return value;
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

    int32_t current_speed = 0;
    MotorDir current_direction = (MotorDir)0;

    while (1) {
        
        _delay_ms(25);

        remote_update();

        uint16_t poti1 = adc_read_channel(0);
        uint16_t poti2 = adc_read_channel(1);

        uint16_t acceleration_poti = mode_current_config_index == 0 
            ? poti1
            : poti2;

        // uint16_t acceleration_poti = mode_current_config_index == 0 
        //     ? adc_read_channel(0)
        //     : adc_read_channel(1);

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

        // Mode switch is on A/B because you want to fast tab C/D to change speed
        if (IS_REMOTE_A(kDown) && down_counter_a < max_double_tap_cycles) {
            // prev_speed();
            next_speed_mode();
        }
        
        if (IS_REMOTE_B(kDown) && down_counter_b < max_double_tap_cycles) {
            // next_speed();
            prev_speed_mode();
        }
        down_counter_a++;
        down_counter_b++;


        MotorDir targetDirection = MotorDirNone;
        if (IS_REMOTE_A(kHeld)) {
            targetDirection = MotorRight;
        }
        else if (IS_REMOTE_B(kHeld)) {
            targetDirection = MotorLeft;
        }
        else {
            targetDirection = current_direction;
        }

        int32_t targetSpeed = 0;
        if (IS_REMOTE_A(kHeld) || IS_REMOTE_B(kHeld)) {
            targetSpeed = get_current_rpm();
        }
        else {
            // motor_set_rpm(0);
            targetSpeed = 0;
        }


        if (acceleration_poti < 50) 
        {
            if (current_direction != targetDirection) {
                motor_set_speed(0);
                motor_set_direction(targetDirection);
                current_direction = targetDirection;
                continue;
            }

            motor_set_rpm(targetSpeed);
            current_speed = targetSpeed;
        }

        else {
            uint32_t acceleration = 1;

            if (acceleration_poti > 975) {
                acceleration = 5;
            }
            else if (acceleration_poti < 50) {
                acceleration = 10000;
            }
            else {
                acceleration = map(50, 975, 200 , 1, acceleration_poti);
            }

            // uint32_t acceleration = 1;

            if (targetDirection != current_direction && current_speed != 0) {
                targetSpeed = moveTowards(current_speed, 0, acceleration);
            }
            else if (targetDirection != current_direction) {
                motor_set_speed(0);
                motor_set_direction(targetDirection);
                current_direction = targetDirection;
                continue;
            }
            else {
                targetSpeed = moveTowards(current_speed, targetSpeed, acceleration);
            }

            if (current_speed != targetSpeed) {
                motor_set_rpm(targetSpeed);
                current_speed = targetSpeed;
            }
        }


    }
}