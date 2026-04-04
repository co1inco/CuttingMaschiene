/**
 * @file motor.h
 * @author Colin Meihöfer
 * @brief Controls motor
 * @version 0.1
 * @date 2026-03-04
 * 
 * @copyright Copyright (c) 2026
 * 
 * Uses resources:
 * - TIMER1
 * - PORTB - 
 * 
 */


#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <avr/io.h>

#define PIN_MOTOR_PUL PORTB1
#define PIN_MOTOR_DIR PORTB2

#define MOTOR_PULSE_PER_ROTATION 3200


typedef enum {
    MotorDirNone = 0,
    MotorLeft = 1,
    MotorRight = 2
} MotorDir;

// Length of pulse
#define fixed_width_us 5


void motor_init(void);
void motor_set_direction(MotorDir direction);
void motor_set_period(uint32_t period);
void motor_set_speed(int32_t period);

void motor_set_rpm(int32_t rpm);

#endif