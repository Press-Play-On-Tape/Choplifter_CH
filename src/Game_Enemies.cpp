#include "Game.h"
#include "sounds/Sounds.h"


// ----------------------------------------------------------------------------
//  Tanks ..
//
void Game::playGame_Tanks() {

    for (Tank &tank : this->tanks) {

        if (tank.state == TankState::Dead) continue;

        const int16_t tankDif = tank.xPos - this->heli.xPos;

        switch (tank.state) {

            case TankState::Move_Left:
                tank.xPos += 2;
                tank.track = !tank.track;
                break;

            case TankState::Move_Right:

                if (tank.xPos > TANK_FAR_RIGHT_POS) {
                    tank.xPos -= 2;
                    tank.track = !tank.track;
                }
                else {
                    tank.state = TankState::Stationary;
                }

                break;

            default: break;

        }


        // Move turret ..

        if      (tankDif <= -40)    tank.turretDirection = TurretDirection::Left_Low;
        else if (tankDif <= -13)    tank.turretDirection = TurretDirection::Left_Mid;
        else if (tankDif <= 12)     tank.turretDirection = TurretDirection::Upright;
        else if (tankDif <= 39)     tank.turretDirection = TurretDirection::Right_Mid;
        else                        tank.turretDirection = TurretDirection::Right_Low;


        // Tank has completed the last move. Choose a new random move: two times in three, after the helicopter ..

        if (--tank.countDown == 0) {

            tank.state = TankState::Stationary;

            if (rnd(0, 3) < 2) {

                if (tankDif < -30 && tank.xPos < tank.startingXPos + DORMITORY_SPACING_HALF - TANK_WIDTH)       tank.state = TankState::Move_Left;
                else if (tankDif > 30 && tank.xPos > tank.startingXPos - DORMITORY_SPACING_HALF + TANK_WIDTH)   tank.state = TankState::Move_Right;

            }

            tank.countDown = rnd(4, 12);

        }


        // Are we in a position to fire ?

        if (absT(tankDif) < 45 && this->heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE &&
            rnd(0, cookie->level == Level::Easy ? 40 : 25) == 0) this->playGame_TankFire(tank);

    }

}

void Game::playGame_TankFire(const Tank &tank) {

    for (Bullet &bullet : this->tankBullets) {

        if (bullet.isActive()) continue;

        Sounds::play(SoundEffect::TankFiring);

        static const int8_t offsets[] = { 11, 9, 0, -9, -11 };
        static const int8_t speeds[] = { -4, -2, 0, 2, 4 };
        const uint8_t turret = static_cast<uint8_t>(tank.turretDirection);

        bullet = { (int16_t)(tank.xPos + offsets[turret]), 40, speeds[turret], -8, 40, false };

        if (tank.turretDirection == TurretDirection::Upright) {
            bullet.xDelta = rnd(-1, 2);
            bullet.yDelta = -12;                // straight up goes higher: 27 pixels, not 15
        }

        break;

    }

}


// ----------------------------------------------------------------------------
//  A jet crosses at the helicopter's height, and fires one missile: climb,
//  dive, or shoot it first. It never flies low enough to hit one that has landed.
//
void Game::playGame_Jet() {

    Jet &jet = this->jet;
    Missile &missile = this->missile;
    const Helicopter &heli = this->heli;

    if (!jet.active) {

        const uint8_t first = (cookie->level == Level::Easy ? JET_FIRST_SORTIE_EASY : JET_FIRST_SORTIE_HARD);

        if (!missile.active && this->sortieNumber >= first && heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE &&
            heli.xPos > JET_HOME_POS && heli.yPos < HELICOPTER_MINIMUM_HEIGHT && rnd(0, 250) == 0) {

            jet.active = true;
            jet.fired = false;
            jet.direction = rnd(0, 2) == 0 ? 1 : -1;
            jet.xPos = heli.xPos - (jet.direction * JET_START_DISTANCE);
            jet.yPos = heli.yPos + 11 < JET_LOWEST ? heli.yPos + 11 : JET_LOWEST;
            Sounds::play(SoundEffect::Jet);

        }

    }
    else {

        jet.xPos += jet.direction * JET_SPEED;
        const int16_t ahead = (heli.xPos - jet.xPos) * jet.direction;       // the way still to go to the helicopter

        if (!jet.fired && ahead < JET_FIRE_DISTANCE && ahead > 40) {

            jet.fired = true;
            missile = { true, jet.direction, (int16_t)(jet.xPos + jet.direction * 14), (int16_t)(jet.yPos + 2) };
            Sounds::play(SoundEffect::TankFiring);

        }

        if (absT(ahead) > JET_START_DISTANCE + 60) jet.active = false;

        if (jet.active && this->playGame_InHitZone(jet.xPos, jet.yPos)) {

            this->explode(jet.xPos, jet.yPos, true);
            this->playGame_HitHelicopter(jet.xPos, jet.yPos);
            jet.active = false;

        }

    }

    if (missile.active) {

        missile.xPos += missile.direction * MISSILE_SPEED;

        if (this->playGame_InHitZone(missile.xPos, missile.yPos)) {
            this->playGame_HitHelicopter(missile.xPos, missile.yPos);
            missile.active = false;
        }
        else if (absT(missile.xPos - heli.xPos) > 160) {
            missile.active = false;
        }

    }

}
