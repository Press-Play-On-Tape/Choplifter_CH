#include "Game.h"
#include "sounds/Sounds.h"


void Game::setup(GameCookie *cookie) {

    this->cookie = cookie;
    Sounds::begin(cookie->sound);

}

void Game::loop() {

    PC::buttons.pollButtons();
    this->counter++;

    switch (this->gameState) {

        case GameStateType::SplashScreen:   this->splashScreen();   break;
        case GameStateType::TitleScreen:    this->titleScreen();    break;
        case GameStateType::Sortie:         this->sortie();         break;
        case GameStateType::PlayGame:       this->playGame();       break;
        case GameStateType::GameOver:       this->gameOver();       break;

    }

}


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash, as in Regicide: its pictures and animation,
//  in the screen's pixels and its own palette (Palettes::Splash, loaded in
//  setup()). The game's palette comes in when it is left.
//
void Game::splashScreen() {

    constexpr int16_t CentreY = 32;

    if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B) || PC::buttons.pressed(BTN_C)) {

        rndSeed(micros() ^ PC::frameCount);
        this->titleScreen_Activate();
        return;

    }

    PD::clear(0);
    PD::drawBitmap(32, CentreY + 17, Images::Splash_PPOT);

    uint8_t y = 17;

    switch (PC::frameCount % 48) {

        case 12 ... 23:
            y = 30;
            [[fallthrough]];

        case 0 ... 11:
            PD::drawBitmap(91, CentreY + 25, Images::Splash_Arrow);
            break;

        case 24 ... 35:
            y = 31;
            break;

        default: // 36 ... 47:
            y = 32;
            break;

    }

    // At y = 17 the dot sits on the tape's border, so it is not drawn.

    if (y != 17) gfx_pixel(52, CentreY + y, Palettes::SplashColour::White);
    if (y % 2 == 0) PD::drawBitmap(45, CentreY + 28, Images::Splash_Spindle);

}
