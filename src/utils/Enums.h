#pragma once

#include <stdint.h>

// The game thinks 25 times a second, as the Arduboy's did, and draws each step
// twice, the first time half way there.
#define FRAME_RATE                          50
#define FRAMES_PER_STEP                     2

enum class GameStateType : uint8_t {
  SplashScreen,
  TitleScreen,
  Sortie,
  PlayGame,
  GameOver,
};

enum class Level : uint8_t {
  Easy,
  Hard
};

enum class TankState : uint8_t {
  Dead,
  Move_Left,
  Move_Right,
  Stationary
};

enum class TurretDirection : uint8_t {
  Left_Low,
  Left_Mid,
  Upright,
  Right_Mid,
  Right_Low
};

enum class HelicopterStance : int8_t {

  Right_Incline_Rotate_3 = -20,
  Right_Incline_Rotate_2,
  Right_Incline_Rotate_1,
  Right_Reverse_Incline_5 = -17,
  Right_Reverse_Incline_4,
  Right_Reverse_Incline_3,
  Right_Reverse_Incline_2,
  Right_Reverse_Incline_1 = -13,
  Right_Front_Incline_2 = -12,
  Right_Front_Incline_1,
  Right_Level_Rotate_3 = -9,
  Right_Level_Rotate_2,
  Right_Level_Rotate_1,
  Right_Incline_Max = -6,
  Right_Incline_4,
  Right_Incline_3,
  Right_Incline_2,
  Right_Incline_1,
  Right_Level = -1,

  Left_Level = 1,
  Left_Incline_1,
  Left_Incline_2,
  Left_Incline_3,
  Left_Incline_4,
  Left_Incline_Max = 6,
  Left_Level_Rotate_1,
  Left_Level_Rotate_2,
  Left_Level_Rotate_3,
  Front_Level = 10,
  Left_Front_Incline_1,
  Left_Front_Incline_2,
  Left_Reverse_Incline_1 = 13,
  Left_Reverse_Incline_2,
  Left_Reverse_Incline_3,
  Left_Reverse_Incline_4,
  Left_Reverse_Incline_5,
  Left_Incline_Rotate_1 = 18,
  Left_Incline_Rotate_2,
  Left_Incline_Rotate_3,

  Set_Delta_X_Decrease = 51,
  Set_Delta_X_Increase = 52,
  Set_Delta_X_Zero = 53,
};


enum class AbsHelicopterStance : uint8_t {

  Side_Level = 1,
  Side_Incline_1,
  Side_Incline_2,
  Side_Incline_3,
  Side_Incline_4,
  Side_Incline_Max = 6,
  Side_Level_Rotate_1,
  Side_Level_Rotate_2,
  Side_Level_Rotate_3,
  Side_Front_Level = 10,
  Side_Front_Incline_1,
  Side_Front_Incline_2,
  Side_Reverse_Incline_1 = 13,
  Side_Reverse_Incline_2,
  Side_Reverse_Incline_3,
  Side_Reverse_Incline_4,
  Side_Reverse_Incline_5 = 17,
  Side_Incline_Rotate_1,
  Side_Incline_Rotate_2,
  Side_Incline_Rotate_3,

};

enum class HostageStance : uint8_t {
  In_Dorm,
  Running_Left_1,
  Running_Left_2,
  Running_Left_3,
  Running_Left_4,
  Running_Right_1,
  Running_Right_2,
  Running_Right_3,
  Running_Right_4,
  Waving_11,
  Waving_12,
  Waving_21,
  Waving_22,
  Leaving_Dorm,
  Dead,
  Dying,
  Safe,
  In_Helicopter
};

enum class DormitoryState : uint8_t {
  Intact,
  Open
};

// In the order of EFFECTS in src/sounds/Sounds.cpp ..
enum class SoundEffect : uint8_t {
  Menu,
  Start,
  PlayerFiring,
  TankFiring,
  Miss,
  Hit,
  Safety,
  KillHostage,
  CollectHostage,
  Exploding,
  Jet,
};


// - Where things are ---------------------

// The world keeps the Arduboy's coordinates. Across, 0 is the base and x grows to
// the LEFT. Down, the ground's line is at 51 and the landed helicopter at 40, but the
// sky now goes up to HELICOPTER_MAXIMUM_HEIGHT.

namespace Layout {

    constexpr int16_t World_Y = 56;         // the world's row 0 on the screen
    constexpr int16_t Horizon = 107;        // the ground's line on the screen
    constexpr int16_t Hud_Height = 9;
    constexpr int16_t Radar_X = 77;
    constexpr int16_t Radar_Width = 50;
    constexpr int16_t Radar_Scale = 50;     // world pixels to one of the radar's

}

#define NUMBER_OF_PLAYER_BULLETS            6
#define NUMBER_OF_HOSTAGES                  64
#define NUMBER_OF_DORMITORIES               4
#define NUMBER_OF_TANKS                     5
#define NUMBER_OF_SORTIES                   3
#define NUMBER_OF_TANK_BULLETS              2
#define NUMBER_OF_EXPLOSIONS                6
#define NUMBER_OF_PARTICLES                 28

#define BULLET_INACTIVE_X_VALUE             5000

#define HELICOPTER_MAXIMUM_HEIGHT           -40
#define HELICOPTER_MINIMUM_HEIGHT           40
#define HELICOPTER_FAR_RIGHT_POS            -40
#define HELICOPTER_FAR_LEFT_POS             2260
#define HELICOPTER_HOSTAGE_CAPACITY         16
#define HELICOPTER_BULLET_NUMBER_OF_HITS    3

#define PREV_TURN_FROM_LEFT                 0
#define PREV_TURN_FROM_RIGHT                1

#define DELTA_X_DO_NOTHING                  0
#define DELTA_X_INCREASE                    1
#define DELTA_X_DECREASE                    2

#define DORMITORY_HITS_REQUIRED             5
#define DORMITORY_SPACING                   400
#define DORMITORY_SPACING_HALF              (DORMITORY_SPACING / 2)
#define DORMITORY_HOSTAGE_CAPACITY          16

#define FENCE_RIGHT_POS                     184
#define FENCE_LEFT_POS                      2284
#define HOSTAGE_FAR_RIGHT_POS               210
#define HOSTAGE_FAR_LEFT_POS                2130
#define HOSTAGE_SAFE_POS                    -40

#define TANK_BULLET_MIN_Y_VALUE             25
#define TANK_BULLET_NUMBER_OF_HITS_EASY     4
#define TANK_BULLET_NUMBER_OF_HITS_HARD     6
#define TANK_FAR_RIGHT_POS                  225
#define TANK_WIDTH                          30

// The jets: from this sortie on, past the fence.
#define JET_FIRST_SORTIE_EASY               3
#define JET_FIRST_SORTIE_HARD               2
#define JET_HOME_POS                        500
#define JET_LOWEST                          22
#define JET_START_DISTANCE                  240
#define JET_FIRE_DISTANCE                   105
#define JET_SPEED                           5
#define MISSILE_SPEED                       7

#define HELICOPTER_COUNT_DOWN_INACTIVE      0
#define HELICOPTER_COUNT_DOWN_START         1
#define HELICOPTER_COUNT_DOWN_MID           3
#define HELICOPTER_COUNT_DOWN_END           45
#define HELICOPTER_END_OF_GAME_START        50
#define HELICOPTER_END_OF_GAME_END          75
