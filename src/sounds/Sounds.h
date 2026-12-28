#pragma once

#include "../utils/Enums.h"

namespace Sounds {

    void begin(bool on);
    void setOn(bool on);
    void play(SoundEffect effect);
    void playTheme();
    void stopTheme();

}
