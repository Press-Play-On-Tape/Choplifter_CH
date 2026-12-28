#pragma once

#include <stdint.h>

// Colours 2 to 7, the sky and the land, change with the time of day; the rest
// are the same in all three.
namespace Palettes {

    // PAL in scripts/make_art.py is the same as Dusk: change both.
    //   0 black, 1 white, 2 - 5 the sky from the top down (5 is skin and fire too), 6 sand, 7 its shade,
    //   8 silver, 9 slate, 10 red, 11 yellow, 12 green, 13 dark green, 14 cyan, 15 clear (never drawn)
    static const uint16_t Day[16] = {
        0x000, 0xFFF, 0x26B, 0x48C, 0x7BE, 0xFB8, 0xDB6, 0x964, 0xABC, 0x567, 0xD22, 0xFE4, 0x694, 0x253, 0x6DF, 0xF0F,
    };

    static const uint16_t Dusk[16] = {
        0x000, 0xFFF, 0x225, 0x637, 0xC57, 0xF95, 0xDA6, 0x853, 0xABC, 0x567, 0xD22, 0xFE4, 0x694, 0x253, 0x6DF, 0xF0F,
    };

    static const uint16_t Night[16] = {
        0x000, 0xFFF, 0x003, 0x115, 0x238, 0xE95, 0x668, 0x335, 0xABC, 0x567, 0xD22, 0xFE4, 0x694, 0x253, 0x6DF, 0xF0F,
    };

    // The splash screen's own colours (Scrambler's, from Dark Trails), as in
    // Regicide. SPLASH_PAL in scripts/make_art.py.
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

namespace Colour {
    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t Sky_Top = 2;
    constexpr uint8_t Sky_Middle = 3;
    constexpr uint8_t Sky_Low = 4;
    constexpr uint8_t Orange = 5;
    constexpr uint8_t Sand = 6;
    constexpr uint8_t Sand_Shade = 7;
    constexpr uint8_t Silver = 8;
    constexpr uint8_t Slate = 9;
    constexpr uint8_t Red = 10;
    constexpr uint8_t Yellow = 11;
    constexpr uint8_t Green = 12;
    constexpr uint8_t Green_Dark = 13;
    constexpr uint8_t Cyan = 14;
}
