#pragma once

#include "platform/CHGamePlatform.h"
#include "images/Images.h"
#include "utils/Enums.h"
#include "utils/GameCookie.h"
#include "utils/Palettes.h"
#include "utils/Stack.h"
#include "utils/Structs.h"
#include "utils/Utils.h"

class Game {

    public:

        void setup(GameCookie *cookie);
        void loop();

    private:

        void splashScreen();

        void titleScreen_Activate();
        void titleScreen();

        void resetGame();
        void resetSortie();
        void sortie();

        void playGame();
        void playGame_Pause();
        void playGame_Step();
        void playGame_PlayerMovements();
        void playGame_Fire();
        void playGame_MoveHelicopter();
        void playGame_LandOnHostages();
        void playGame_Bullets();
        void playGame_BulletHit(Bullet &bullet, bool playerBullet);
        bool playGame_InHitZone(int16_t xPos, int16_t yPos);
        void playGame_HitHelicopter(int16_t xPos, int16_t yPos);
        void playGame_CrashHelicopter();
        void playGame_KillHostage(Hostage &hostage);
        void playGame_OpenDormitory(Dormitory &dormitory);
        void playGame_Hostages();
        void playGame_Tanks();
        void playGame_TankFire(const Tank &tank);
        void playGame_Jet();
        void playGame_CountDown();
        void playGame_Effects();

        void gameOver_Activate();
        void gameOver();

        void explode(int16_t xPos, int16_t yPos, bool large);
        void particles(int16_t xPos, int16_t yPos, uint8_t count, uint8_t speed, uint8_t colour);

        void setTimeOfDay(uint8_t sortie);
        void render(bool halfWay);
        void render_Land(int16_t cam);
        void render_Sprite(int16_t cam, int16_t xPos, int16_t offset, int16_t y, const uint8_t *image, bool flip = false, const uint8_t *remap = nullptr);
        void render_Fence(int16_t cam, int16_t xPos, uint8_t from, uint8_t to);
        void render_Hostages(int16_t cam);
        void render_Helicopter(int16_t x, int16_t y, HelicopterStance stance);
        void render_Shadow(int16_t yPos);
        void render_Hud();
        void render_Radar();
        void render_Counter(int16_t x, const uint8_t *icon, uint8_t value);

        GameCookie *cookie = nullptr;
        GameStateType gameState = GameStateType::SplashScreen;

        Helicopter heli;
        Stack<HelicopterStance, 12> playerStack;
        Hostage hostages[NUMBER_OF_HOSTAGES];
        Dormitory dormitories[NUMBER_OF_DORMITORIES];
        Tank tanks[NUMBER_OF_TANKS];
        Bullet playerBullets[NUMBER_OF_PLAYER_BULLETS];
        Bullet tankBullets[NUMBER_OF_TANK_BULLETS];
        Explosion explosions[NUMBER_OF_EXPLOSIONS];
        Particle particleList[NUMBER_OF_PARTICLES];
        Jet jet;
        Missile missile;

        uint16_t steps = 0;                 // of the game's, 25 a second
        uint8_t dead = 0;
        uint8_t safe = 0;
        uint8_t inHelicopter = 0;
        uint8_t sortieNumber = 0;
        uint8_t shake = 0;
        uint8_t menu = 0;                   // the title's and the pause box's choice
        uint16_t counter = 0;               // frames in this state
        bool firePressed = false;           // A, in either frame of a step
        bool paused = false;
        bool newBest = false;

};
