#pragma once

#include "../platform/CHGamePlatform.h"
#include "Enums.h"

// The settings and the most hostages saved, as a save:: record in flash.
// saveCookie() only marks it changed: flush() writes it, between gfx_wait() and
// the flush (Choplifter_CH.ino).

class GameCookie {

    public:

        static constexpr uint32_t Magic = save::magic("Chop");
        static constexpr uint8_t Version = 1;

        uint8_t best[2];            // by Level
        Level level;                // the last one played
        bool sound;

    private:

        bool dirty;

    public:

        void load() {

            if (!save::load(Magic, Version, *this)) {
                this->best[0] = this->best[1] = 0;
                this->level = Level::Easy;
                this->sound = true;
            }

            this->dirty = false;

        }

        void saveCookie() { this->dirty = true; }

        void flush() {

            if (this->dirty) {
                this->dirty = false;
                save::store(Magic, Version, *this);
            }

        }

};
