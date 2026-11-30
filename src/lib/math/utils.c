#include "lib/math/utils.h"

uint32_t divide_round(uint32_t numerator, uint32_t divisor) {
    return (numerator + (divisor / 2)) / divisor;
}

uint32_t lerp(uint32_t from, uint32_t to, uint32_t amount, uint32_t amount_max) {
    // Unsigned numbers can't go negative, so work out the distance in whichever direction
    // is positive, then add or subtract the fraction of it
    if (to >= from) {
        return from + divide_round((to - from) * amount, amount_max);
    } else {
        return from - divide_round((from - to) * amount, amount_max);
    }
}
