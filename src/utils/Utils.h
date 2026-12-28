#pragma once

#include <stdint.h>
#include "Enums.h"

template <typename T> inline T absT(const T &v) { return (v < 0) ? -v : v; }

inline AbsHelicopterStance absHelicopterStance(HelicopterStance stance) {

    return static_cast<AbsHelicopterStance>(absT(static_cast<int8_t>(stance)));

}

// Speeds go -4, -2, -1, 0, 1, 2, 4: one step along them.
inline int8_t calcSpeed(int8_t value, bool increase) {

    switch (value) {
        case 4:     return increase ? 4 : 2;
        case 2:     return increase ? 4 : 1;
        case 1:     return increase ? 2 : 0;
        case 0:     return increase ? 1 : -1;
        case -1:    return increase ? 0 : -2;
        case -2:    return increase ? -1 : -4;
        case -4:    return increase ? -2 : -4;
        case -8:    return -4;                      // a tank's shot, slowing
        case -12:   return -8;                      // .. and one straight up
        default:    return 0;
    }

}
