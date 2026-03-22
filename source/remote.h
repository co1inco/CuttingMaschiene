#ifndef REMOTE_H
#define REMOTE_H

#include <stdint.h>
#include <avr/io.h>

#define RemoteA DD5
#define RemoteB DD2
#define RemoteC DD4
#define RemoteD DD3

#define IS_REMOTE_A(flags) ((flags & (1 << RemoteA)) != 0)
#define IS_REMOTE_B(flags) ((flags & (1 << RemoteB)) != 0)
#define IS_REMOTE_C(flags) ((flags & (1 << RemoteC)) != 0)
#define IS_REMOTE_D(flags) ((flags & (1 << RemoteD)) != 0)


void remote_init(void);
void remote_update(void);
uint8_t remote_down(void);
uint8_t remote_held(void);
uint8_t remote_up(void);
uint8_t remote_double(void);


uint8_t remote_read(void);


#endif