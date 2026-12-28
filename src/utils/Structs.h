#pragma once

#include "Enums.h"

struct Helicopter {

    HelicopterStance stance;
    int16_t xPos;
    int16_t yPos;
    int16_t xPrev;                  // where it was a step ago, to draw half way
    int16_t yPrev;
    int8_t xDelta;
    int8_t yDelta;
    uint8_t prevTurn;
    uint8_t hits;
    uint8_t countDown;              // used when dying, and at the end of the game
    uint8_t xInc;

};

struct Bullet {

    int16_t xPos;
    int16_t yPos;
    int8_t xDelta;
    int8_t yDelta;
    int16_t startYPos;
    bool horizontal;

    bool isActive() const { return xPos != BULLET_INACTIVE_X_VALUE; }
    void stop() { xPos = BULLET_INACTIVE_X_VALUE; }

};

struct Explosion {

    int16_t xPos;
    int16_t yPos;                   // its middle
    uint8_t frame;                  // counts down to 0, none
    bool large;

};

struct Particle {

    int16_t x, y;                   // 1/16 pixels of the world; x grows to the left
    int8_t xDelta, yDelta;
    uint8_t life;
    uint8_t colour;

};

struct Hostage {

    HostageStance stance;
    uint8_t countDown;
    int16_t xPos;

};

struct Dormitory {

    DormitoryState state;
    int16_t xPos;
    uint8_t numberOfHits;

};

struct Tank {

    TankState state;
    TurretDirection turretDirection;
    uint8_t countDown;
    int16_t xPos;
    int16_t startingXPos;
    bool track;
    uint8_t numberOfHits;

};

struct Jet {

    bool active;
    bool fired;
    int8_t direction;               // 1 flies left, as x grows
    int16_t xPos;
    int16_t yPos;

};

struct Missile {

    bool active;
    int8_t direction;
    int16_t xPos;
    int16_t yPos;

};
