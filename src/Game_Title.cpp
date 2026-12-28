#include "Game.h"
#include "sounds/Sounds.h"

namespace {

    constexpr uint8_t Menu_Easy = 0, Menu_Hard = 1, Menu_Sound = 2, Menu_Items = 3;
    constexpr int16_t Menu_X = 34, Menu_Y = 78, Menu_Spacing = 9;

}


void Game::titleScreen_Activate() {

    this->setTimeOfDay(2);
    this->menu = static_cast<uint8_t>(cookie->level);
    this->counter = 0;
    this->gameState = GameStateType::TitleScreen;
    Sounds::playTheme();
    this->render_Land(0);                   // not the last screen in the new colours for a frame

}


void Game::titleScreen() {

    if (PC::buttons.pressed(BTN_UP))    { this->menu = (this->menu + Menu_Items - 1) % Menu_Items; Sounds::play(SoundEffect::Menu); }
    if (PC::buttons.pressed(BTN_DOWN))  { this->menu = (this->menu + 1) % Menu_Items; Sounds::play(SoundEffect::Menu); }

    const bool choose = PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B) || PC::buttons.pressed(BTN_C);
    const bool leftRight = PC::buttons.pressed(BTN_LEFT) || PC::buttons.pressed(BTN_RIGHT);

    if (this->menu == Menu_Sound) {

        if (choose || leftRight) {
            cookie->sound = !cookie->sound;
            cookie->saveCookie();
            Sounds::setOn(cookie->sound);
            Sounds::play(SoundEffect::Menu);
        }

    }
    else if (choose) {

        const Level level = static_cast<Level>(this->menu);

        if (cookie->level != level) {
            cookie->level = level;
            cookie->saveCookie();
        }

        Sounds::stopTheme();
        Sounds::play(SoundEffect::Start);
        this->resetGame();
        this->resetSortie();
        return;

    }


    // The land goes by, and a helicopter now and then under the logo.

    this->render_Land(this->counter / 2);
    PD::drawBitmap((GFX_W - gfx_sprite4W(Images::Title_Logo)) / 2, 20, Images::Title_Logo);

    const int16_t x = 200 - ((this->counter * 3) / 2) % 420;
    if (x > -40 && x < GFX_W) this->render_Helicopter(x, 46 + fx::isin(this->counter * 3) * 2 / 256, HelicopterStance::Left_Incline_Max);

    static const char * const items[] = { "EASY", "HARD", "SOUND" };

    panel(Menu_X - 12, Menu_Y - 5, 84, Menu_Items * Menu_Spacing + 7, 3, Colour::Black, Colour::Orange);

    for (uint8_t i = 0; i < Menu_Items; i++) {

        const bool chosen = (i == this->menu);
        const int16_t y = Menu_Y + (i * Menu_Spacing);

        text35(Menu_X, y, items[i], chosen ? Colour::White : Colour::Silver);
        if (chosen) PD::drawBitmap(Menu_X - 6, y, Images::Arrow);

        if (i == Menu_Sound) {
            text35(Menu_X + 30, y, cookie->sound ? "ON" : "OFF", Colour::Yellow);
        }
        else {
            char best[] = "BEST 00";
            best[5] += cookie->best[i] / 10;
            best[6] += cookie->best[i] % 10;
            text35(Menu_X + 30, y, best, Colour::Yellow);
        }

    }

    PD::printCentre(119, (this->counter / 200) % 2 ? "TEST: KEYBOARD CAMPER" : "CODE: FILMOTE", Colour::White);

}
