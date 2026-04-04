#include <stdio.h>
#include <stdint.h>


static inline int32_t map(int32_t iMin, int32_t iMax, int32_t oMin, int32_t oMax, int32_t value) {

    printf("%d %d %d\n", value - iMin, oMax - oMin, iMax - iMin);
    return (value - iMin) * (oMax - oMin) / (iMax - iMin) + oMin;
}

int main() {

    // for (int i = 0; i < 10; i++) {
    //     printf("%d\n", map(0, 100, 0, 10, i * 10));
        
    // }
    printf("%d\n", map(50, 975, 100, 1, 900));
}