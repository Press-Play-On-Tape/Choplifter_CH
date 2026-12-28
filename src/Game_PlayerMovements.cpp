#include "Game.h"


// ----------------------------------------------------------------------------
//  The player's buttons, as the Arduboy's: each change of attitude is pushed
//  on a stack of stances, played one every two steps.
//
void Game::playGame_PlayerMovements() {


  // Up and down movements ..

  if (PC::buttons.held(BTN_UP)) {

    if (this->heli.yPos > HELICOPTER_MAXIMUM_HEIGHT) {

      this->heli.yDelta = calcSpeed(this->heli.yDelta, false);  

    }

  } 
  
  else {
    
    if (this->heli.yPos < HELICOPTER_MINIMUM_HEIGHT) {

      if (cookie->level == Level::Hard) {
        this->heli.yDelta = calcSpeed(this->heli.yDelta, true);  
      }
      else {
        
        if (this->heli.yDelta < 1) {
          this->heli.yDelta = calcSpeed(this->heli.yDelta, true);  
        }

      }

    }

  }


  // Turn the helicoper ..

  if (PC::buttons.held(BTN_B)) {

    if (this->heli.xDelta == 0) {

      switch (this->heli.stance) {

        case HelicopterStance::Left_Level:
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Left_Level_Rotate_3);
          this->playerStack.push(HelicopterStance::Left_Level_Rotate_2, HelicopterStance::Left_Level_Rotate_1);
          this->heli.prevTurn = PREV_TURN_FROM_LEFT;
          break;

        case HelicopterStance::Right_Level:
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Right_Level_Rotate_3);
          this->playerStack.push(HelicopterStance::Right_Level_Rotate_2, HelicopterStance::Right_Level_Rotate_1);
          this->heli.prevTurn = PREV_TURN_FROM_RIGHT;
          break;

        case HelicopterStance::Front_Level:

          if (this->heli.prevTurn == PREV_TURN_FROM_LEFT) {
            this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Level_Rotate_1);
            this->playerStack.push(HelicopterStance::Right_Level_Rotate_2, HelicopterStance::Right_Level_Rotate_3);
          }
          else {
            this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Level_Rotate_1);
            this->playerStack.push(HelicopterStance::Left_Level_Rotate_2, HelicopterStance::Left_Level_Rotate_3);
          }

          break;

          default: break;
      }

    }
    else {

      switch (this->heli.stance) {

        case HelicopterStance::Right_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Left_Incline_Max, HelicopterStance::Left_Incline_Rotate_3);
          this->playerStack.push(HelicopterStance::Left_Incline_Rotate_2, HelicopterStance::Left_Incline_Rotate_1);
          break;

        case HelicopterStance::Right_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Right_Incline_Max, HelicopterStance::Right_Incline_Rotate_3);
          break;

        case HelicopterStance::Left_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Left_Incline_Max, HelicopterStance::Left_Incline_Rotate_3);
          break;
      
        case HelicopterStance::Left_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Right_Incline_Max, HelicopterStance::Right_Incline_Rotate_3);
          this->playerStack.push(HelicopterStance::Right_Incline_Rotate_2, HelicopterStance::Right_Incline_Rotate_1);
          break;

        default: break;

      }

    }

  }


  // A turn has begun: let it finish. (Leaning as well could overfill the stack.)

  if (!this->playerStack.isEmpty()) return;


  // Left and right movements ..

  if (PC::buttons.held(BTN_LEFT)) {

    if (this->heli.yPos < HELICOPTER_MINIMUM_HEIGHT || PC::buttons.held(BTN_UP)) {

      switch (this->heli.stance) {

        case HelicopterStance::Left_Level:
          this->playerStack.push(HelicopterStance::Left_Incline_Max, HelicopterStance::Left_Incline_4, HelicopterStance::Left_Incline_3);
          this->playerStack.push(HelicopterStance::Left_Incline_2, HelicopterStance::Left_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Front_Level:
          this->playerStack.push(HelicopterStance::Left_Front_Incline_2, HelicopterStance::Left_Front_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Left_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Left_Incline_Max, HelicopterStance::Left_Incline_4, HelicopterStance::Left_Incline_3);
          this->playerStack.push(HelicopterStance::Left_Incline_2, HelicopterStance::Left_Incline_1, HelicopterStance::Left_Level);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_1, HelicopterStance::Left_Reverse_Incline_2);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_3, HelicopterStance::Left_Reverse_Incline_4);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Right_Level:
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_5, HelicopterStance::Right_Reverse_Incline_4, HelicopterStance::Right_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_2, HelicopterStance::Right_Reverse_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Right_Incline_Max:
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_5, HelicopterStance::Right_Reverse_Incline_4, HelicopterStance::Right_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_2, HelicopterStance::Right_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Incline_1, HelicopterStance::Right_Incline_2);
          this->playerStack.push(HelicopterStance::Right_Incline_3, HelicopterStance::Right_Incline_4);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Right_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Left_Front_Incline_2, HelicopterStance::Left_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Right_Front_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        default:
          this->heli.xInc = DELTA_X_DECREASE;          
          break;
        
      }

    }
    else {    // We are on the ground.

      switch (this->heli.stance) {

        case HelicopterStance::Left_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Incline_1, HelicopterStance::Left_Incline_2);
          this->playerStack.push(HelicopterStance::Left_Incline_2, HelicopterStance::Set_Delta_X_Increase);
          this->playerStack.push(HelicopterStance::Left_Incline_2, HelicopterStance::Left_Incline_2, HelicopterStance::Left_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Left_Incline_Max:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Incline_1);
          this->playerStack.push(HelicopterStance::Left_Incline_2, HelicopterStance::Left_Incline_3, HelicopterStance::Left_Incline_4);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Front_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Left_Front_Incline_1, HelicopterStance::Left_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Increase);
          this->playerStack.push(HelicopterStance::Left_Front_Incline_2, HelicopterStance::Left_Front_Incline_1, HelicopterStance::Left_Front_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Left_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Left_Front_Incline_1, HelicopterStance::Left_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Increase);
          this->playerStack.push(HelicopterStance::Left_Front_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Right_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Right_Level);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_2, HelicopterStance::Right_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_4, HelicopterStance::Right_Reverse_Incline_3);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        case HelicopterStance::Right_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_2, HelicopterStance::Right_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Increase);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_3, HelicopterStance::Right_Reverse_Incline_2, HelicopterStance::Right_Reverse_Incline_1);
          this->heli.xInc = DELTA_X_DECREASE;          
          break;

        default: break;

      }

    }

  } 

  else if (PC::buttons.held(BTN_RIGHT)) {

    if (this->heli.yPos < HELICOPTER_MINIMUM_HEIGHT || PC::buttons.held(BTN_UP)) {

      switch (this->heli.stance) {

        case HelicopterStance::Right_Level:
          this->playerStack.push(HelicopterStance::Right_Incline_Max, HelicopterStance::Right_Incline_4, HelicopterStance::Right_Incline_3);
          this->playerStack.push(HelicopterStance::Right_Incline_2, HelicopterStance::Right_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE; 
          break;

        case HelicopterStance::Front_Level:
          this->playerStack.push(HelicopterStance::Right_Front_Incline_2, HelicopterStance::Right_Front_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE; 
          break;

        case HelicopterStance::Right_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Right_Incline_Max, HelicopterStance::Right_Incline_4, HelicopterStance::Right_Incline_3);
          this->playerStack.push(HelicopterStance::Right_Incline_2, HelicopterStance::Right_Incline_1, HelicopterStance::Right_Level);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_1, HelicopterStance::Right_Reverse_Incline_2);
          this->playerStack.push(HelicopterStance::Right_Reverse_Incline_3, HelicopterStance::Right_Reverse_Incline_4);
          this->heli.xInc = DELTA_X_INCREASE; 
          break;

        case HelicopterStance::Left_Level:
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_5, HelicopterStance::Left_Reverse_Incline_4, HelicopterStance::Left_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_2, HelicopterStance::Left_Reverse_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;       
          break;

        case HelicopterStance::Left_Incline_Max:
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_5, HelicopterStance::Left_Reverse_Incline_4, HelicopterStance::Left_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_2, HelicopterStance::Left_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Incline_1, HelicopterStance::Left_Incline_2);
          this->playerStack.push(HelicopterStance::Left_Incline_3, HelicopterStance::Left_Incline_4);
          this->heli.xInc = DELTA_X_INCREASE;       
          break;

        case HelicopterStance::Left_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Right_Front_Incline_2, HelicopterStance::Right_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Left_Front_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;       
          break;

        default:
          this->heli.xInc = DELTA_X_INCREASE; 
          break;

      }

    }
    else {    // We are on the ground.

      switch (this->heli.stance) {

        case HelicopterStance::Right_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Incline_1, HelicopterStance::Right_Incline_2);
          this->playerStack.push(HelicopterStance::Right_Incline_2, HelicopterStance::Set_Delta_X_Decrease);
          this->playerStack.push(HelicopterStance::Right_Incline_2, HelicopterStance::Right_Incline_2, HelicopterStance::Right_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        case HelicopterStance::Right_Incline_Max:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Incline_1);
          this->playerStack.push(HelicopterStance::Right_Incline_2, HelicopterStance::Right_Incline_3, HelicopterStance::Right_Incline_4);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        case HelicopterStance::Front_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Right_Front_Incline_1, HelicopterStance::Right_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Decrease);
          this->playerStack.push(HelicopterStance::Right_Front_Incline_2, HelicopterStance::Right_Front_Incline_1, HelicopterStance::Right_Front_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        case HelicopterStance::Right_Front_Incline_2:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Right_Front_Incline_1);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Decrease);
          this->playerStack.push(HelicopterStance::Right_Front_Incline_1, HelicopterStance::Right_Front_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        case HelicopterStance::Left_Reverse_Incline_5:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Left_Level);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_2, HelicopterStance::Left_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_4, HelicopterStance::Left_Reverse_Incline_3);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        case HelicopterStance::Left_Level:
          this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
          this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Reverse_Incline_1);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_2, HelicopterStance::Left_Reverse_Incline_3);
          this->playerStack.push(HelicopterStance::Set_Delta_X_Decrease);
          this->playerStack.push(HelicopterStance::Left_Reverse_Incline_3, HelicopterStance::Left_Reverse_Incline_2, HelicopterStance::Left_Reverse_Incline_1);
          this->heli.xInc = DELTA_X_INCREASE;          
          break;

        default: break;

      }

    }

  } 
  else {  // Return from current position to upright ..

    switch (this->heli.stance) {

      case HelicopterStance::Left_Front_Incline_2:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Left_Front_Incline_1);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE);
        break;

      case HelicopterStance::Right_Front_Incline_2:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Front_Level, HelicopterStance::Right_Front_Incline_1);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE);
        break;

      case HelicopterStance::Left_Incline_Max:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Incline_1, HelicopterStance::Left_Incline_2);
        this->playerStack.push(HelicopterStance::Left_Incline_3, HelicopterStance::Left_Incline_4);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE);
        break;

      case HelicopterStance::Right_Incline_Max:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Incline_1, HelicopterStance::Right_Incline_2);
        this->playerStack.push(HelicopterStance::Right_Incline_3, HelicopterStance::Right_Incline_4);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE);
        break;
      
      case HelicopterStance::Left_Reverse_Incline_5:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Left_Level, HelicopterStance::Left_Reverse_Incline_1, HelicopterStance::Left_Reverse_Incline_2);
        this->playerStack.push(HelicopterStance::Left_Reverse_Incline_3, HelicopterStance::Left_Reverse_Incline_4);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE);
        break;

      case HelicopterStance::Right_Reverse_Incline_5:
        this->playerStack.push(HelicopterStance::Set_Delta_X_Zero);
        this->playerStack.push(HelicopterStance::Right_Level, HelicopterStance::Right_Reverse_Incline_1, HelicopterStance::Right_Reverse_Incline_2);
        this->playerStack.push(HelicopterStance::Right_Reverse_Incline_3, HelicopterStance::Right_Reverse_Incline_4);
        if (this->heli.xDelta != 0) this->heli.xInc = (this->heli.xDelta > 0 ? DELTA_X_DECREASE : DELTA_X_INCREASE); //inc
        break;

      default: break;
      
    }

  }

}
