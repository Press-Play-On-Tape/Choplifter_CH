#include "Sounds.h"
#include <CHGame.h>

// -----------------------------------------------------------------------------
//  Sound on CHGame's buzzer: the Arduboy version's own theme and effects, an
//  octave or two up, where a buzzer this small can be heard. MENU, HIT and JET
//  are new.
// -----------------------------------------------------------------------------

namespace Sounds {

    AUDIO_STEPS(MENU) = { AUDIO_STEP(1200, 0, 15) };
    AUDIO_STEPS(HIT) = { AUDIO_STEP(900, 200, 60), AUDIO_REST(10), AUDIO_STEP(600, 140, 90) };
    AUDIO_STEPS(JET) = { AUDIO_STEP(700, 1800, 220), AUDIO_STEP(1800, 1100, 260) };

    AUDIO_STEPS(START) = {
        AUDIO_STEP(1760, 0, 40), AUDIO_REST(5), AUDIO_STEP(1047, 0, 40), AUDIO_REST(5), AUDIO_STEP(1319, 0, 40),
        AUDIO_REST(5), AUDIO_STEP(1568, 0, 40), AUDIO_REST(5),
    };

    AUDIO_STEPS(PLAYER_FIRING) = {
        AUDIO_STEP(880, 0, 15), AUDIO_REST(3), AUDIO_STEP(523, 0, 9), AUDIO_REST(3), AUDIO_STEP(1976, 0, 10),
    };

    AUDIO_STEPS(TANK_FIRING) = {
        AUDIO_STEP(220, 0, 20), AUDIO_REST(4), AUDIO_STEP(131, 0, 12), AUDIO_REST(4), AUDIO_STEP(494, 0, 14),
    };

    AUDIO_STEPS(MISS) = {
        AUDIO_STEP(220, 0, 20), AUDIO_REST(4), AUDIO_STEP(131, 0, 12),
    };

    AUDIO_STEPS(SAFETY) = {
        AUDIO_STEP(1760, 0, 30), AUDIO_REST(6), AUDIO_STEP(1047, 0, 30), AUDIO_REST(6), AUDIO_STEP(1760, 0, 30),
    };

    AUDIO_STEPS(KILL_HOSTAGE) = {
        AUDIO_STEP(1760, 0, 30), AUDIO_REST(6), AUDIO_STEP(988, 0, 30), AUDIO_REST(6), AUDIO_STEP(587, 0, 30),
    };

    AUDIO_STEPS(COLLECT_HOSTAGE) = {
        AUDIO_STEP(1760, 0, 24), AUDIO_REST(6), AUDIO_STEP(988, 0, 24), AUDIO_REST(6), AUDIO_STEP(587, 0, 24),
    };

    AUDIO_STEPS(EXPLODING) = {
        AUDIO_STEP(220, 0, 16), AUDIO_REST(3), AUDIO_STEP(330, 0, 18), AUDIO_REST(10), AUDIO_STEP(131, 0, 11),
        AUDIO_REST(5), AUDIO_STEP(440, 0, 24), AUDIO_REST(19), AUDIO_STEP(247, 0, 14), AUDIO_REST(11),
        AUDIO_STEP(196, 0, 26), AUDIO_REST(13), AUDIO_STEP(349, 0, 8), AUDIO_REST(13), AUDIO_STEP(1047, 0, 13),
        AUDIO_REST(3), AUDIO_STEP(175, 0, 21), AUDIO_REST(8), AUDIO_STEP(220, 0, 21), AUDIO_REST(13),
        AUDIO_STEP(220, 0, 24), AUDIO_REST(3), AUDIO_STEP(330, 0, 18), AUDIO_REST(10), AUDIO_STEP(131, 0, 11),
        AUDIO_REST(5), AUDIO_STEP(440, 0, 24), AUDIO_REST(19), AUDIO_STEP(247, 0, 14), AUDIO_REST(11),
        AUDIO_STEP(196, 0, 26), AUDIO_REST(13), AUDIO_STEP(349, 0, 8), AUDIO_REST(13), AUDIO_STEP(131, 0, 13),
        AUDIO_REST(3), AUDIO_STEP(175, 0, 21), AUDIO_REST(8), AUDIO_STEP(220, 0, 21), AUDIO_REST(13),
        AUDIO_STEP(131, 0, 10),
    };

    // In the order of SoundEffect, with their priorities.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(MENU, 0),
        AUDIO_EFFECT(START, 2),
        AUDIO_EFFECT(PLAYER_FIRING, 1),
        AUDIO_EFFECT(TANK_FIRING, 1),
        AUDIO_EFFECT(MISS, 0),
        AUDIO_EFFECT(HIT, 3),
        AUDIO_EFFECT(SAFETY, 2),
        AUDIO_EFFECT(KILL_HOSTAGE, 2),
        AUDIO_EFFECT(COLLECT_HOSTAGE, 2),
        AUDIO_EFFECT(EXPLODING, 4),
        AUDIO_EFFECT(JET, 3),
    };

    // Wagner's Ride of the Valkyries: (MIDI note, length) pairs, 0 = a rest.
    static const uint8_t THEME_NOTES[] = {
        0,58, 83,15, 0,23, 78,8, 0,1, 83,16, 0,8, 86,64, 0,6, 83,66, 0,5, 86,16,
        0,21, 83,6, 0,4, 86,15, 0,8, 90,65, 0,6, 86,65, 0,4, 90,15, 0,23, 86,7,
        0,2, 90,16, 0,7, 93,65, 0,5, 81,63, 0,7, 86,15, 0,22, 81,5, 0,6, 86,15,
        0,9, 90,125,
    };

    static const audio::Melody THEME = { THEME_NOTES, sizeof(THEME_NOTES) / 2, 8, 0 };


    void begin(bool on) {

        audio::begin(EFFECTS, sizeof(EFFECTS) / sizeof(EFFECTS[0]), on);

    }

    void setOn(bool on) {

        if (!on) audio::stopMusic();
        audio::setOn(on);

    }

    void play(SoundEffect effect) { audio::sfx(effect); }

    void playTheme() { audio::melody(THEME, false); }

    void stopTheme() { audio::stopMusic(); }

}
