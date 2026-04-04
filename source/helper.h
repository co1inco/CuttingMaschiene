#ifndef HELPER_H
#define HELPER_H

#include <stdint.h>


#define HZ_TO_S(hz) 1 / hz
#define HZ_TO_MS(hz) 1000 /  hz
#define KHZ_TO_MS(hz) 1 / hz
#define KHZ_TO_US(hz) 1000 / hz

// Helper: convert microseconds to timer ticks with prescaler 8
static inline uint16_t us_to_ticks(uint32_t us) {
    return (uint16_t)((F_CPU / 8UL) * us / 1000000UL);
}


static inline int32_t map(int32_t iMin, int32_t iMax, int32_t oMin, int32_t oMax, int32_t value) {

    return (value - iMin) * (oMax - oMin) / (iMax - iMin) + oMin;
}

// static inline uint32_t map(uint32_t iMin, uint32_t iMax, uint32_t oMin, uint32_t oMax, uint32_t value) {

//     return (value - iMin) * (oMax - oMin) / (iMax - iMin) + oMin;
// }

static inline int8_t sign(int32_t value) {
    if (value > 0) return 1;
    if (value < 0) return -1;
    return 0;
}



#endif