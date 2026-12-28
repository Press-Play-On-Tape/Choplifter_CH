#pragma once

#include "Sprites.h"

// The images the game picks by number.
namespace Images {

    struct HelicopterImage {
        const uint8_t *body;
        const uint8_t *rotor[4];
    };

    extern const HelicopterImage Helicopter[20];        // by AbsHelicopterStance, less 1
    extern const uint8_t * const Hostage_Run[4];
    extern const uint8_t * const Tank[2];
    extern const uint8_t * const Tank_Turret[3];
    extern const uint8_t * const Spark[2];
    extern const uint8_t * const Blast[4];
    extern const uint8_t * const Fire[3];
    extern const uint8_t * const Flag[4];
    extern const uint8_t * const Fence[5];
    extern const uint8_t * const Missile[2];

}
