#include <avr/io.h>

#include "remote.h"


void remote_init(void) {

    DDRD &= ~(1 << RemoteA | 1 << RemoteB | 1 << RemoteC | 1 << RemoteD);
}


uint8_t remote_read(void) {
    return PIND & ((1 << RemoteA) | (1 << RemoteB) | (1 << RemoteC) | (1 << RemoteD));
}