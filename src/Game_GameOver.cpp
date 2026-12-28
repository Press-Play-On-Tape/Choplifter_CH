#include "Game.h"
#include "sounds/Sounds.h"


void Game::gameOver_Activate() {

    uint8_t &best = cookie->best[static_cast<uint8_t>(cookie->level)];
    this->newBest = this->safe > best;

    if (this->newBest) {
        best = this->safe;
        cookie->saveCookie();
    }

    this->setTimeOfDay(2);
    this->counter = 0;
    this->gameState = GameStateType::GameOver;
    Sounds::playTheme();
    this->gameOver();                       // not the last screen in the new colours for a frame

}

void Game::gameOver() {

    this->render_Land(this->counter / 4);
    PD::drawBitmap((GFX_W - gfx_sprite4W(Images::The_End)) / 2, 14, Images::The_End);

    panel(18, 48, 92, 50, 3, Colour::Black, Colour::Orange);

    // The numbers count up.

    const uint8_t shown = this->counter / 3 > 64 ? 64 : this->counter / 3;
    const uint8_t rows[3] = { this->safe, this->dead, (uint8_t)(NUMBER_OF_HOSTAGES - this->safe - this->dead) };
    static const char * const names[3] = { "RESCUED", "LOST", "LEFT BEHIND" };

    for (uint8_t i = 0; i < 3; i++) {

        const uint8_t value = shown < rows[i] ? shown : rows[i];
        const char digits[] = { (char)('0' + value / 10), (char)('0' + value % 10), 0 };
        text35(28, 55 + (i * 9), names[i], Colour::Silver);
        text35(92, 55 + (i * 9), digits, i == 0 ? Colour::Yellow : Colour::White);

    }

    const char *rank = this->safe == NUMBER_OF_HOSTAGES ? "PERFECT! ALL HOME" :
                       this->safe >= 48 ? "HERO PILOT" :
                       this->safe >= 32 ? "ACE PILOT" :
                       this->safe >= 16 ? "GOOD FLYING" : "KEEP PRACTISING";

    PD::printCentre(83, rank, Colour::White);
    if (this->newBest && (this->counter / 15) % 2 == 0) PD::printCentre(90, "NEW BEST!", Colour::Yellow);

    if ((this->counter / 25) % 2 == 0) PD::printCentre(116, "PRESS A", Colour::White);

    if (this->counter > 25 && (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B) || PC::buttons.pressed(BTN_C))) this->titleScreen_Activate();

}
