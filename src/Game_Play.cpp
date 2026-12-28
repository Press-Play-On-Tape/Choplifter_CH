#include "Game.h"
#include "sounds/Sounds.h"


// ----------------------------------------------------------------------------
//  A new game ..
//
void Game::resetGame() {

    this->dead = 0;
    this->safe = 0;
    this->inHelicopter = 0;
    this->sortieNumber = 1;
    this->steps = 0;

    for (uint8_t i = 0; i < NUMBER_OF_DORMITORIES; i++) {

        // The first is open already.
        this->dormitories[i] = { i == 0 ? DormitoryState::Open : DormitoryState::Intact, (int16_t)(DORMITORY_SPACING * (i + 1)), 0 };

    }

    for (uint8_t i = 0; i < NUMBER_OF_TANKS; i++) {

        const int16_t xPos = DORMITORY_SPACING * (i + 1);
        this->tanks[i] = { TankState::Stationary, TurretDirection::Left_Low, 5, (int16_t)(xPos + rnd(-DORMITORY_SPACING_HALF, DORMITORY_SPACING_HALF)), xPos, true, 0 };

    }

    for (uint8_t i = 0; i < NUMBER_OF_HOSTAGES; i++) {

        this->hostages[i] = { i < DORMITORY_HOSTAGE_CAPACITY ? HostageStance::Leaving_Dorm : HostageStance::In_Dorm,
                              (uint8_t)(((i % DORMITORY_HOSTAGE_CAPACITY) * 15) + 10), this->dormitories[i / DORMITORY_HOSTAGE_CAPACITY].xPos };

    }

}


// ----------------------------------------------------------------------------
//  The next helicopter, on the pad ..
//
void Game::resetSortie() {

    this->heli = {};
    this->heli.stance = HelicopterStance::Left_Level;
    this->heli.yPos = this->heli.yPrev = HELICOPTER_MINIMUM_HEIGHT;
    this->heli.prevTurn = PREV_TURN_FROM_LEFT;
    this->playerStack.clear();

    for (Bullet &b : this->playerBullets) b.stop();
    for (Bullet &b : this->tankBullets) b.stop();
    for (Explosion &e : this->explosions) e.frame = 0;
    for (Particle &p : this->particleList) p.life = 0;

    this->jet.active = false;
    this->missile.active = false;
    this->firePressed = false;
    this->paused = false;
    this->shake = 0;
    this->counter = 0;
    this->gameState = GameStateType::Sortie;
    this->setTimeOfDay(this->sortieNumber);
    this->render(false);                    // not the last screen in the new colours for a frame

}

void Game::sortie() {

    this->render(false);

    static const char * const names[] = { "FIRST SORTIE", "SECOND SORTIE", "THIRD SORTIE" };

    panel(10, 34, 108, 34, 3, Colour::Black, Colour::Orange);
    PD::printCentreBig(41, names[this->sortieNumber - 1], Colour::White);
    if ((this->counter / 20) % 2 == 0) PD::printCentre(58, "PRESS A TO FLY", Colour::Yellow);

    if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_C)) {

        this->counter = 0;
        this->gameState = GameStateType::PlayGame;

    }

}


// ----------------------------------------------------------------------------
//  Play ! A step of the game, then two frames of it ..
//
void Game::playGame() {

    if (this->paused) {
        this->playGame_Pause();
        return;
    }

    if (PC::buttons.pressed(BTN_C)) {
        this->paused = true;
        this->menu = 0;
    }

    if (PC::buttons.pressed(BTN_A)) this->firePressed = true;

    const bool step = (this->counter % FRAMES_PER_STEP == 1);

    if (step) {
        this->playGame_Step();
        if (this->gameState != GameStateType::PlayGame) return;     // it was the last, and the next state is drawn
    }

    this->render(step);

}

void Game::playGame_Pause() {

    if (PC::buttons.pressed(BTN_UP) || PC::buttons.pressed(BTN_DOWN)) {
        this->menu ^= 1;
        Sounds::play(SoundEffect::Menu);
    }

    const bool choose = PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B);

    if (PC::buttons.pressed(BTN_C) || (choose && this->menu == 0)) {
        this->paused = false;
    }
    else if (choose) {
        this->paused = false;
        this->titleScreen_Activate();
        return;
    }

    this->render(false);
    panel(36, 40, 56, 36, 3, Colour::Black, Colour::Orange);
    PD::printCentre(46, "PAUSED", Colour::Yellow);
    text35(50, 56, "CONTINUE", this->menu == 0 ? Colour::White : Colour::Silver);
    text35(50, 65, "QUIT", this->menu == 1 ? Colour::White : Colour::Silver);
    PD::drawBitmap(44, this->menu == 0 ? 56 : 65, Images::Arrow);

}

void Game::playGame_Step() {

    this->steps++;
    this->heli.xPrev = this->heli.xPos;
    this->heli.yPrev = this->heli.yPos;

    // A lost helicopter doesn't fly on.

    const bool flying = (this->heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE || this->heli.countDown >= HELICOPTER_END_OF_GAME_START);

    if (flying) {
        if (this->playerStack.isEmpty()) this->playGame_PlayerMovements();
        if (this->firePressed) this->playGame_Fire();
        this->playGame_MoveHelicopter();
    }

    this->firePressed = false;

    this->playGame_Hostages();
    this->playGame_Bullets();
    this->playGame_Tanks();
    this->playGame_Jet();
    this->playGame_Effects();
    this->playGame_CountDown();

}


// ----------------------------------------------------------------------------
//  Fire ahead when side on, and drop a bomb when facing front or nose down ..
//
void Game::playGame_Fire() {

    const AbsHelicopterStance stance = absHelicopterStance(this->heli.stance);
    if (stance > AbsHelicopterStance::Side_Front_Incline_2 && stance < AbsHelicopterStance::Side_Incline_Rotate_3 &&
        !(stance >= AbsHelicopterStance::Side_Reverse_Incline_1 && stance <= AbsHelicopterStance::Side_Reverse_Incline_5)) return;

    const bool ahead = stance <= AbsHelicopterStance::Side_Incline_2 ||
                       (stance >= AbsHelicopterStance::Side_Reverse_Incline_1 && stance <= AbsHelicopterStance::Side_Reverse_Incline_5);
    const bool right = static_cast<int8_t>(this->heli.stance) < 0;

    for (Bullet &bullet : this->playerBullets) {

        if (bullet.isActive()) continue;

        Sounds::play(SoundEffect::PlayerFiring);

        if (ahead)  bullet = { (int16_t)(this->heli.xPos + (right ? -13 : 13)), (int16_t)(this->heli.yPos + 15), (int8_t)(right ? 8 : -8), 0, 0, true };
        else        bullet = { this->heli.xPos, (int16_t)(this->heli.yPos + 19), (int8_t)(this->heli.xDelta * 2), 1, 0, false };

        bullet.startYPos = bullet.yPos;
        break;

    }

}


// ----------------------------------------------------------------------------
//  The next stance, the speed, and where that takes the helicopter ..
//
void Game::playGame_MoveHelicopter() {

    Helicopter &heli = this->heli;

    if (!this->playerStack.isEmpty() && this->steps % 2 == 0) {

        const HelicopterStance oldStance = heli.stance;
        heli.stance = this->playerStack.pop();

        if (heli.stance == HelicopterStance::Set_Delta_X_Decrease) { heli.xInc = DELTA_X_DECREASE; heli.stance = this->playerStack.pop(); }
        if (heli.stance == HelicopterStance::Set_Delta_X_Increase) { heli.xInc = DELTA_X_INCREASE; heli.stance = this->playerStack.pop(); }
        if (heli.stance == HelicopterStance::Set_Delta_X_Zero)     { heli.xInc = DELTA_X_DO_NOTHING; heli.xDelta = 0; heli.stance = oldStance; }

    }

    if (this->steps % 4 == 0) {

        if (heli.xInc == DELTA_X_INCREASE)     { heli.xDelta = calcSpeed(heli.xDelta, true); }
        if (heli.xInc == DELTA_X_DECREASE)     { heli.xDelta = calcSpeed(heli.xDelta, false); }
        if (heli.xDelta == 0)                  { heli.xInc = DELTA_X_DO_NOTHING; }

    }


    // Up and down. The original moved by yDelta twice in a step, and so does this.

    const int16_t yBefore = heli.yPos;

    if (heli.yDelta < 0) {

        if (heli.yPos < (HELICOPTER_MAXIMUM_HEIGHT + 8) && heli.yDelta == -4) { heli.yDelta = -2; }
        if (heli.yPos < (HELICOPTER_MAXIMUM_HEIGHT + 4) && heli.yDelta == -2) { heli.yDelta = -1; }
        if (heli.yPos < (HELICOPTER_MAXIMUM_HEIGHT + 2) && heli.yDelta == -1) { heli.yDelta = 0; }

    }
    else if (heli.yDelta > 0 && heli.yPos >= (HELICOPTER_MINIMUM_HEIGHT - heli.yDelta * 2)) {

        // Almost about to land or crash! Only level enough stances can land fast and moving.

        const AbsHelicopterStance stance = absHelicopterStance(heli.stance);
        const bool level = stance <= AbsHelicopterStance::Side_Incline_2 ||
                           (stance >= AbsHelicopterStance::Side_Level_Rotate_1 && stance <= AbsHelicopterStance::Side_Front_Incline_1) ||
                           (stance >= AbsHelicopterStance::Side_Reverse_Incline_1 && stance <= AbsHelicopterStance::Side_Reverse_Incline_2);

        if (!level && heli.yDelta == 4 && absT(heli.xDelta) >= 2 && heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE) {

            heli.yPos = HELICOPTER_MINIMUM_HEIGHT;
            this->playGame_CrashHelicopter();
            return;

        }

        if (heli.yPos > (HELICOPTER_MINIMUM_HEIGHT - 8) && heli.yDelta == 4)  { heli.yDelta = 2; }
        if (heli.yPos > (HELICOPTER_MINIMUM_HEIGHT - 4) && heli.yDelta == 2)  { heli.yDelta = 1; }

    }

    heli.yPos += heli.yDelta * 2;

    if (heli.yPos >= HELICOPTER_MINIMUM_HEIGHT) {

        if (yBefore < HELICOPTER_MINIMUM_HEIGHT) this->particles(heli.xPos, 58, 6, 14, Colour::Sand_Shade);     // dust
        heli.yPos = HELICOPTER_MINIMUM_HEIGHT;
        if (heli.yDelta > 0) heli.yDelta = 0;

    }

    if (heli.yPos < HELICOPTER_MAXIMUM_HEIGHT) heli.yPos = HELICOPTER_MAXIMUM_HEIGHT;


    // Along, as far as the ends of the world.

    heli.xPos -= heli.xDelta;
    if (heli.xPos < HELICOPTER_FAR_RIGHT_POS) heli.xPos = HELICOPTER_FAR_RIGHT_POS;
    if (heli.xPos > HELICOPTER_FAR_LEFT_POS)  heli.xPos = HELICOPTER_FAR_LEFT_POS;

    if (yBefore < 38 && heli.yPos >= 38) this->playGame_LandOnHostages();

}

// ----------------------------------------------------------------------------
//  HARD only. (The original tested for this on EASY too, but in a way that never
//  came true at EASY's gentle rate of descent.)
//
void Game::playGame_LandOnHostages() {

    if (cookie->level == Level::Easy) return;

    const AbsHelicopterStance stance = absHelicopterStance(this->heli.stance);
    const bool front = (stance >= AbsHelicopterStance::Side_Level_Rotate_1 && stance <= AbsHelicopterStance::Side_Front_Incline_2) ||
                       stance == AbsHelicopterStance::Side_Incline_Rotate_1 || stance == AbsHelicopterStance::Side_Incline_Rotate_2;

    for (Hostage &hostage : this->hostages) {

        if (hostage.stance >= HostageStance::Running_Left_1 && hostage.stance <= HostageStance::Waving_22 &&
            absT(hostage.xPos - this->heli.xPos) < (front ? 4 : 7)) this->playGame_KillHostage(hostage);

    }

}


// ----------------------------------------------------------------------------
//  Bullets, the player's and the tanks' ..
//
void Game::playGame_Bullets() {

    for (Bullet &bullet : this->playerBullets) {

        if (!bullet.isActive()) continue;

        bullet.xPos -= bullet.xDelta;

        if (!bullet.horizontal) {
            bullet.yPos += bullet.yDelta;
            bullet.yDelta = calcSpeed(bullet.yDelta, true);
        }

        if (absT(bullet.xPos - this->heli.xPos) > 70)   bullet.stop();
        else                                            this->playGame_BulletHit(bullet, true);

    }

    for (Bullet &bullet : this->tankBullets) {

        if (!bullet.isActive()) continue;

        bullet.xPos -= bullet.xDelta;
        bullet.yPos += bullet.yDelta;
        bullet.yDelta = calcSpeed(bullet.yDelta, true);

        if (absT(bullet.xPos - this->heli.xPos) > 70)   bullet.stop();
        else                                            this->playGame_BulletHit(bullet, false);

    }

}

void Game::playGame_BulletHit(Bullet &bullet, bool playerBullet) {

    // The helicopter, at any height, or the jet ..

    if (!playerBullet && this->playGame_InHitZone(bullet.xPos, bullet.yPos)) {

        this->playGame_HitHelicopter(bullet.xPos, bullet.yPos);
        bullet.stop();
        return;

    }

    if (playerBullet && this->jet.active && absT(bullet.xPos - this->jet.xPos) < 13 && absT(bullet.yPos - this->jet.yPos) < 8) {

        this->explode(this->jet.xPos, this->jet.yPos, true);
        this->jet.active = false;
        bullet.stop();
        return;

    }

    switch (bullet.yPos) {

        case 40 ... 46:               // Hitting a dormitory?

            for (Dormitory &dormitory : this->dormitories) {

                const int16_t diff = absT(dormitory.xPos - bullet.xPos);
                if (dormitory.state != DormitoryState::Intact || diff >= 16) continue;

                dormitory.numberOfHits++;

                if (dormitory.numberOfHits == DORMITORY_HITS_REQUIRED) {
                    this->explode(bullet.xPos, 46, true);
                    this->playGame_OpenDormitory(dormitory);
                }
                else {
                    this->explode(bullet.xPos, 42 + (diff / 3), false);
                    Sounds::play(SoundEffect::Miss);
                }

                bullet.stop();
                return;

            }

            break;

        case 47 ... 52:               // Hitting a hostage or a tank?

            for (Hostage &hostage : this->hostages) {

                if (hostage.stance < HostageStance::Running_Left_1 || hostage.stance > HostageStance::Waving_22) continue;
                if (absT(hostage.xPos - bullet.xPos) >= 3) continue;

                this->explode(bullet.xPos, 54, false);
                this->playGame_KillHostage(hostage);
                bullet.stop();
                return;

            }

            // Bullets that hit a tank must be fired from down low ..

            if (!playerBullet || bullet.startYPos <= TANK_BULLET_MIN_Y_VALUE) break;

            for (Tank &tank : this->tanks) {

                const int16_t diff = absT(tank.xPos - bullet.xPos);
                if (tank.state == TankState::Dead || diff >= 16) continue;

                tank.numberOfHits++;

                if (tank.numberOfHits == (cookie->level == Level::Easy ? TANK_BULLET_NUMBER_OF_HITS_EASY : TANK_BULLET_NUMBER_OF_HITS_HARD)) {
                    this->explode(tank.xPos, 54, true);
                    tank.state = TankState::Dead;
                }
                else {
                    this->explode(bullet.xPos, diff < 8 ? 50 : 55, false);
                    Sounds::play(SoundEffect::Miss);
                }

                bullet.stop();
                return;

            }

            break;

        case 61 ... 127:              //  Hitting the ground ..

            Sounds::play(SoundEffect::Miss);
            this->explode(bullet.xPos, 62, false);
            bullet.stop();
            break;

        default: break;

    }

}

bool Game::playGame_InHitZone(int16_t xPos, int16_t yPos) {

    if (this->heli.countDown != HELICOPTER_COUNT_DOWN_INACTIVE) return false;

    const AbsHelicopterStance stance = absHelicopterStance(this->heli.stance);
    int16_t x = 14, y = 5, height = 12;

    if (stance >= AbsHelicopterStance::Side_Incline_3 && stance <= AbsHelicopterStance::Side_Incline_Max) {
        y = 7;
    }
    else if ((stance >= AbsHelicopterStance::Side_Level_Rotate_1 && stance <= AbsHelicopterStance::Side_Front_Incline_2) ||
              stance == AbsHelicopterStance::Side_Incline_Rotate_1 || stance == AbsHelicopterStance::Side_Incline_Rotate_2) {
        x = 7;
        height = 13;
    }

    return absT(xPos - this->heli.xPos) <= x && yPos >= this->heli.yPos + y && yPos < this->heli.yPos + y + height;

}

void Game::playGame_HitHelicopter(int16_t xPos, int16_t yPos) {

    this->heli.hits++;

    if (this->heli.hits >= HELICOPTER_BULLET_NUMBER_OF_HITS) {
        this->playGame_CrashHelicopter();
    }
    else {
        this->explode(xPos, yPos, false);
        this->shake = 6;
        Sounds::play(SoundEffect::Hit);
    }

}


// ----------------------------------------------------------------------------
//  The helicopter is lost, and those in it ..
//
void Game::playGame_CrashHelicopter() {

    this->explode(this->heli.xPos, this->heli.yPos + 11, true);
    this->explode(this->heli.xPos + 9, this->heli.yPos + 7, true);
    this->shake = 14;

    this->heli.hits = HELICOPTER_BULLET_NUMBER_OF_HITS;
    this->heli.xDelta = this->heli.yDelta = 0;
    this->heli.countDown = HELICOPTER_COUNT_DOWN_START;

    this->dead += this->inHelicopter;
    this->inHelicopter = 0;

    for (Hostage &hostage : this->hostages) {
        if (hostage.stance == HostageStance::In_Helicopter) hostage.stance = HostageStance::Dead;
    }

}

void Game::playGame_CountDown() {

    uint8_t &countDown = this->heli.countDown;

    if (countDown == HELICOPTER_COUNT_DOWN_INACTIVE) {
        if (this->dead + this->safe == NUMBER_OF_HOSTAGES) countDown = HELICOPTER_END_OF_GAME_START;
        return;
    }

    countDown++;

    if (countDown == HELICOPTER_COUNT_DOWN_END) {

        if (this->sortieNumber < NUMBER_OF_SORTIES && this->dead + this->safe < NUMBER_OF_HOSTAGES) {
            this->sortieNumber++;
            this->resetSortie();
        }
        else {
            this->gameOver_Activate();
        }

    }
    else if (countDown == HELICOPTER_END_OF_GAME_END) {

        this->gameOver_Activate();

    }

}


// ----------------------------------------------------------------------------
//  Explosions, and the sparks, dust and smoke ..
//
void Game::explode(int16_t xPos, int16_t yPos, bool large) {

    Explosion *slot = &this->explosions[0];

    for (Explosion &e : this->explosions) {
        if (e.frame == 0) { slot = &e; break; }
        if (e.frame < slot->frame) slot = &e;
    }

    *slot = { xPos, yPos, (uint8_t)(large ? 8 : 4), large };

    if (large) {
        this->particles(xPos, yPos, 10, 40, Colour::Yellow);
        this->shake = this->shake < 8 ? 8 : this->shake;
        Sounds::play(SoundEffect::Exploding);
    }
    else {
        this->particles(xPos, yPos, 3, 24, Colour::Orange);
    }

}

void Game::particles(int16_t xPos, int16_t yPos, uint8_t count, uint8_t speed, uint8_t colour) {

    for (Particle &p : this->particleList) {

        if (count == 0) return;
        if (p.life > 0) continue;

        p = { (int16_t)(xPos * 16 + rnd(-32, 33)), (int16_t)(yPos * 16), (int8_t)rnd(-speed, speed + 1), (int8_t)rnd(-speed, 1),
              (uint8_t)rnd(8, 20), colour };
        count--;

    }

}

void Game::playGame_Effects() {

    for (Explosion &e : this->explosions) if (e.frame > 0) e.frame--;

    for (Particle &p : this->particleList) {

        if (p.life == 0) continue;
        p.life--;
        p.x += p.xDelta;
        p.y += p.yDelta;
        if (p.colour != Colour::Slate && p.yDelta < 60) p.yDelta += 3;      // smoke rises, the rest falls
        if (p.y > 68 * 16) p.life = 0;

    }

    if (this->shake > 0) this->shake--;

    // Smoke from a damaged helicopter.

    if (this->heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE && this->heli.hits > 0 && this->steps % (this->heli.hits == 1 ? 6 : 3) == 0) {
        this->particles(this->heli.xPos, this->heli.yPos + 7, 1, 10, Colour::Slate);
    }

}
