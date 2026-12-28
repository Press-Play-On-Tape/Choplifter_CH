#pragma once

// -----------------------------------------------------------------------------
//  What the game needs from the machine, on CHGame's library: buttons, the
//  frame count, and drawing in the screen's pixels.
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>

#define BTN_LEFT    0
#define BTN_UP      1
#define BTN_RIGHT   2
#define BTN_DOWN    3
#define BTN_A       4
#define BTN_B       5
#define BTN_C       6
#define NUM_BTN     7

namespace CHGamePlatform {

    // A count of the frames each button has been held (0 = up, 1 = went down
    // this poll, 0xFFFF = came up this poll). C is START or SELECT.
    class Buttons {

        public:

            void pollButtons();

            bool pressed(uint8_t b) const                   { return states[b] == 1; }
            bool held(uint8_t b) const                      { return states[b] != 0 && states[b] != 0xFFFF; }

            // True as it goes down, then every period frames while held.
            bool repeat(uint8_t b, uint8_t period) const    { return held(b) && states[b] % period == 1; }

            uint16_t heldFor(uint8_t b) const               { return held(b) ? states[b] : 0; }

        private:

            uint16_t states[NUM_BTN] = {};

    };

    struct Core {

        static Buttons buttons;
        static uint32_t &frameCount;

        static bool everyXFrames(uint8_t n)                 { return frameCount % n == 0; }

    };

    class Display {

        public:

            static void clear(uint8_t c = 0)                { gfx_clear(c); }

            // A sprite (src/images/Sprites.h) at a place on the screen, turned round if flip.
            static void drawBitmap(int16_t x, int16_t y, const uint8_t *image, bool flip = false) {
                sprite4(image, x, y, nullptr, 256, flip ? SPR_FLIP_H : 0);
            }

            static void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) { gfx_fillRect(x, y, w, h, c); }

            // CHGame's 3 x 5 letters, centred, plain and doubled.
            static void printCentre(int16_t y, const char *s, uint8_t c) {
                text35s((GFX_W - text35Width(s)) / 2, y, s, c);
            }

            // The font's I is one column in a cell of three: here it goes 2 pixels closer to its
            // neighbours on each side, so that every gap is the same.
            static void printCentreBig(int16_t y, const char *s, uint8_t c) {

                int16_t width = -2;                                         // no gap after the last
                for (const char *p = s; *p; p++) width += (*p == 'I' ? 4 : 8);

                int16_t x = (GFX_W - width) / 2;

                for (; *s; s++) {
                    const char letter[] = { *s, 0 };
                    text35x2s(*s == 'I' ? x - 2 : x, y, letter, c);
                    x += (*s == 'I' ? 4 : 8);
                }

            }

    };

}

// Random numbers (an xorshift: newlib's rand() costs flash).
void rndSeed(uint32_t seed);
int32_t rnd(int32_t lo, int32_t hi);        // lo .. hi - 1

using PC = CHGamePlatform::Core;
using PD = CHGamePlatform::Display;
