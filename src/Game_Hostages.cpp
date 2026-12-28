#include "Game.h"
#include "sounds/Sounds.h"


void Game::playGame_KillHostage(Hostage &hostage) {

    hostage.stance = HostageStance::Dying;
    hostage.countDown = 25;
    this->dead++;
    Sounds::play(SoundEffect::KillHostage);

}


// ----------------------------------------------------------------------------
//  Let sixteen hostages out, one after another ..
//
void Game::playGame_OpenDormitory(Dormitory &dormitory) {

    dormitory.state = DormitoryState::Open;
    uint8_t count = 0;

    for (Hostage &hostage : this->hostages) {

        if (hostage.stance != HostageStance::In_Dorm) continue;

        hostage.stance = HostageStance::Leaving_Dorm;
        hostage.xPos = dormitory.xPos;
        hostage.countDown = (count * 15) + 10;
        if (++count == DORMITORY_HOSTAGE_CAPACITY) break;

    }

}


// ----------------------------------------------------------------------------
//  Handle hostage movements ..
//
void Game::playGame_Hostages() {

    const Helicopter &heli = this->heli;
    const bool landed = heli.yPos >= HELICOPTER_MINIMUM_HEIGHT && heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE;
    const bool atBase = landed &&
        ((heli.stance == HelicopterStance::Left_Level && heli.xPos < 26 && heli.xPos > -6) ||
         (heli.stance == HelicopterStance::Right_Level && heli.xPos < 24 && heli.xPos > 2) ||
         (heli.stance == HelicopterStance::Front_Level && heli.xPos < 24 && heli.xPos > -14));

    for (Hostage &hostage : this->hostages) {

        const int16_t toHeli = hostage.xPos - heli.xPos;
        bool running = false;

        switch (hostage.stance) {

            case HostageStance::In_Dorm:
            case HostageStance::Dead:
            case HostageStance::Safe:
                continue;

            case HostageStance::Dying:
                if (--hostage.countDown == 0) hostage.stance = HostageStance::Dead;
                continue;

            case HostageStance::In_Helicopter:      // Deposit hostages at base ..

                if (atBase && --hostage.countDown == 0) {
                    hostage.stance = HostageStance::Running_Right_1;
                    hostage.countDown = 255;
                    hostage.xPos = heli.xPos;
                    this->inHelicopter--;
                }

                continue;

            case HostageStance::Leaving_Dorm:       // Waiting inside for their turn ..

                if (--hostage.countDown > 0) continue;
                break;

            default:

                if (hostage.xPos < HOSTAGE_SAFE_POS) {

                    hostage.stance = HostageStance::Safe;
                    this->safe++;
                    Sounds::play(SoundEffect::Safety);
                    continue;

                }

                if (landed && this->inHelicopter < HELICOPTER_HOSTAGE_CAPACITY && heli.xPos > 50 && absT(toHeli) < 5) {

                    this->inHelicopter++;
                    hostage.stance = HostageStance::In_Helicopter;
                    hostage.countDown = 14 * this->inHelicopter;
                    Sounds::play(SoundEffect::CollectHostage);
                    continue;

                }

                hostage.countDown--;

                if (hostage.stance <= HostageStance::Running_Left_4) {

                    running = true;
                    hostage.xPos++;
                    hostage.stance = (hostage.stance == HostageStance::Running_Left_4 ? HostageStance::Running_Left_1 : static_cast<HostageStance>(static_cast<uint8_t>(hostage.stance) + 1));

                }
                else if (hostage.stance <= HostageStance::Running_Right_4) {

                    running = true;
                    hostage.xPos--;
                    hostage.stance = (hostage.stance == HostageStance::Running_Right_4 ? HostageStance::Running_Right_1 : static_cast<HostageStance>(static_cast<uint8_t>(hostage.stance) + 1));

                }
                else {

                    hostage.stance = (hostage.stance == HostageStance::Waving_22 ? HostageStance::Waving_11 : static_cast<HostageStance>(static_cast<uint8_t>(hostage.stance) + 1));

                }

                if (hostage.countDown > 0) continue;
                break;

        }


        // Something new to do: run to a helicopter that is near, mostly, or run wild!

        if (hostage.xPos < HOSTAGE_FAR_RIGHT_POS - 40) {        // home, on the way to the building

            hostage.stance = HostageStance::Running_Right_1;
            hostage.countDown = 255;
            continue;

        }

        const bool near = absT(toHeli) < 70 && heli.countDown == HELICOPTER_COUNT_DOWN_INACTIVE;
        bool wave, left;

        if (near) {
            wave = rnd(0, 15) >= 13;
            left = toHeli <= 0;
        }
        else {
            wave = running && rnd(0, 3) == 0;
            left = rnd(0, 2) == 0;
        }

        if (hostage.xPos < HOSTAGE_FAR_RIGHT_POS) left = true;          // Prevent hostage from crossing fence ..
        if (hostage.xPos > HOSTAGE_FAR_LEFT_POS)  left = false;

        if (wave) {
            hostage.stance = HostageStance::Waving_11;
            hostage.countDown = rnd(8, 20);
        }
        else {
            hostage.stance = left ? HostageStance::Running_Left_1 : HostageStance::Running_Right_1;
            hostage.countDown = near ? rnd(5, 15) : rnd(5, 25);
        }

    }

}
