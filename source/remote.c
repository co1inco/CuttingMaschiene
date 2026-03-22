#include <avr/io.h>

#include "remote.h"

void remote_init(void) {

    DDRD &= ~(1 << RemoteA | 1 << RemoteB | 1 << RemoteC | 1 << RemoteD);
}


static uint8_t key_down;
static uint8_t key_held;
static uint8_t key_up;
static uint8_t key_double;

#define DOUBLE_TAP_BUFFER_SIZE 8
static uint8_t double_tap_buffer[DOUBLE_TAP_BUFFER_SIZE];


void remote_update() {

    uint8_t key_current = PIND & ((1 << RemoteA) | (1 << RemoteB) | (1 << RemoteC) | (1 << RemoteD));

    key_down = key_current & ~key_held;
    key_up = key_held & ~key_current;
    key_held = key_current;


    key_double = 0;
    key_double |= double_tap_buffer[0] & key_down;

    for (int i = 1; i < DOUBLE_TAP_BUFFER_SIZE; i++) {
        key_double |= double_tap_buffer[i] & key_down;
        double_tap_buffer[i-1] = double_tap_buffer[i];
    }
}

uint8_t remote_down() { return key_down; }
uint8_t remote_held() { return key_held; }
uint8_t remote_up()   { return key_up; }
uint8_t remote_double() { return key_double; }

uint8_t remote_read(void) {
    return PIND & ((1 << RemoteA) | (1 << RemoteB) | (1 << RemoteC) | (1 << RemoteD));
}