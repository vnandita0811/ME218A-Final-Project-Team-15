/****************************************************************************
 Module
   GameFSM.c

 Description
   State machine for Carrot Chaos.

/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "Game1Scoring.h"
#include "ES_Framework.h"
#include "GameFSM.h"
#include "dbprintf.h"
#include "LEDDisplayService.h"
#include "CharacterService.h"
#include "CandyMotorService.h"
#include "buzzerService.h"
#include "Game2LEDService.h"
#include "Game2Scoring.h"
#include "RabbitMotorService.h"
#include <stdlib.h>
#include "CountdownLEDService.h"
/*----------------------------- Module Defines ----------------------------*/

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine
*/

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static GameState_t CurrentState;
static uint16_t TotalScore = 0;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;
static bool EndedFromInactivity = false;

// Define the duration of each timer in milliseconds
#define GAME_DURATION       30000 // 30s
#define INACTIVITY_DURATION 20000 // 20s
#define WELCOME_DURATION 3000 // 3s
#define END_MESSAGE_DURATION 3000

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitGameFSM

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, sets up the initial transition and does any
     other required initialization for this state machine
 Notes

 Author
     J. Edward Carryer, 10/23/11, 18:55
****************************************************************************/
bool InitGameFSM(uint8_t Priority)
{
    ES_Event_t ThisEvent;          // Create an event variable
    MyPriority = Priority;         // Save the priority assigned by the framework
    CurrentState = Idle;           // Set the initial state to Idle
    ThisEvent.EventType = ES_INIT; // Generate an initialization event

    TRISBbits.TRISB15 = 0;  
    LATBbits.LATB15 = 1; 
    LATBbits.LATB15 = 0;

    if (ES_PostToService(MyPriority, ThisEvent) == true) // Post ES_INIT to our own queue
    {
        return true;               // Return true if posting was successful
    }
    else
    {
        return false;              // Return false if posting failed
    }
}

/****************************************************************************
 Function
     PostGameFSM

 Parameters
     ES_Event_t ThisEvent , the event to post to the queue

 Returns
     boolean False if the Enqueue operation failed, True otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostGameFSM(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent); 
}

/****************************************************************************
 Function
    RunGameFSM

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event_t, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes
   uses nested switch/case to implement the machine.
 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/

ES_Event_t RunGameFSM(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;                // Create an event variable to return to the framework
  ReturnEvent.EventType = ES_NO_EVENT;   // Assume no outgoing event needs to be generated
  static bool Game2PressedRecent = false;
  static bool SwipeStarted = false;

  switch (CurrentState)                  // Check the current state of the FSM
  {

    /*********************** IDLE STATE ************************/

    case Idle:                           // If the current state is Idle
    {
      switch (ThisEvent.EventType)       // Check which event
      {
        case ES_INIT:
        {
            DB_printf("ES_INIT received in Idle State: Welcome to Carrot Chaos!\r\n");

            ES_Event_t DisplayEvent;
            DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
            DisplayEvent.EventParam = DISPLAY_IDLE;
            PostLEDDisplayService(DisplayEvent);
        }
        break;
      
        break;                           // Exit switch statement
        case ES_HAND_DETECTED:
        {
            if (SwipeStarted)
            {
                break;
            }

            SwipeStarted = true;

            DB_printf("ES_HAND_DETECTED received in Idle State: Starting GameOne in 3 seconds!\r\n"); // Print confirmation message
            srand((unsigned int)ES_Timer_GetTime());
            TotalScore = 0;
            ES_Event_t ScoreEvent;
            ScoreEvent.EventType = ES_UPDATE_SCORE;
            ScoreEvent.EventParam = TotalScore;
            PostLEDDisplayService(ScoreEvent);

            // Generate welcome message event for LED display
            ES_Event_t DisplayEvent;
            DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
            DisplayEvent.EventParam = DISPLAY_WELCOME;
            PostLEDDisplayService(DisplayEvent);
            ES_Timer_InitTimer(WELCOME_TIMER, WELCOME_DURATION);

            ES_Event_t playstart;
            playstart.EventType = PLAY_TONE_2K;
            playstart.EventParam = 0;
            PostBuzzerService(playstart);

            ES_Event_t NewEvent;
            NewEvent.EventType = ES_START_HOMING;
            NewEvent.EventParam = 0;

            PostRabbitMotorService(NewEvent);
        }
        break;
        case ES_TIMEOUT: //go to game one
        {
            if (ThisEvent.EventParam == WELCOME_TIMER)
            {
                DB_printf("WELCOME_TIMER expired in Idle State: Starting GameOne!\r\n"); // Print confirmation message
                CurrentState = GameOne; // Transition to GameOne
                // Start both timers
                /*ES_Event_t DisplayEvent;
                DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
                DisplayEvent.EventParam = DISPLAY_GAME_ONE;
                PostLEDDisplayService(DisplayEvent);*/
                ES_Event_t carrotInitEvent;
                carrotInitEvent.EventType = START_GAME_ONE_SCROLL;
                carrotInitEvent.EventParam = 0;
                PostCharacterService(carrotInitEvent);

                ES_Timer_InitTimer(GAME_TIMER, GAME_DURATION); // Start the game timer
                ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVITY_DURATION);// Start inactivity timer

                ES_Event_t playstart;
                playstart.EventType = PLAY_TONE_4K;
                playstart.EventParam = 0;
                PostBuzzerService(playstart);

                TotalScore = 0;
                Game1Scoring_Init();

                CurrentState = GameOne;

                ES_Event_t LEDStart;
                LEDStart.EventType = LED_START;
                LEDStart.EventParam = 0;
                PostCountdownLEDService(LEDStart);
            }
        }
        break;
      }
    }
    break;                               // Exit the Idle state


    /*********************** GAME ONE STATE ************************/

    case GameOne:                        // If the current state is GameOne
    {
      switch (ThisEvent.EventType)      
      {                           
        case ES_LIMIT_SWITCH:
        {
            DB_printf("ES_LIMIT_SWITCH received in GameOne State: Valid input!\r\n");   // Print confirmation message
            //Here we will need to handle the checking timing of the limit switch event and whether it matches the display

            Game1Scoring_LimitPressed(ES_Timer_GetTime());
            DB_printf("Score = %u\r\n", (unsigned int)TotalScore);

            ES_Event_t ScoreEvent;
            ScoreEvent.EventType = ES_UPDATE_SCORE;
            ScoreEvent.EventParam = TotalScore;
            PostLEDDisplayService(ScoreEvent);

            // Restart inactivity timer
            ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVITY_DURATION);
        }
        break;
        case ES_TIMEOUT:                 // If a timer timeout event is received
        {
          // Check whether the inactivity timer expired
          if (ThisEvent.EventParam == INACTIVITY_TIMER)
          {
              DB_printf("Inactivity timeout in GameOne!\r\n");

              CurrentState = EndMessage;
              EndedFromInactivity = true;

              ES_Event_t carrotInitEvent;
              carrotInitEvent.EventType = STOP_GAME_ONE_SCROLL;
              carrotInitEvent.EventParam = 0;
              PostCharacterService(carrotInitEvent);

              ES_Event_t DisplayEvent;
              DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
              DisplayEvent.EventParam = DISPLAY_INACTIVITY;
              PostLEDDisplayService(DisplayEvent);

              ES_Timer_StopTimer(GAME_TIMER);
              ES_Timer_InitTimer(END_MESSAGE_TIMER, END_MESSAGE_DURATION);
            
              ES_Event_t LEDStop;
                LEDStop.EventType = LED_STOP;
                LEDStop.EventParam = 0;
                PostCountdownLEDService(LEDStop);
          
            }

          // Check whether the game timer expired
          else if (ThisEvent.EventParam == GAME_TIMER)
          {
            DB_printf("Game timeout in GameOne State: Starting GameTwo!\r\n"); // Print GameOne completion message

            CurrentState = GameTwo;     // Transition to GameTwo
            //no more carrots
            ES_Event_t carrotInitEvent;
            carrotInitEvent.EventType = STOP_GAME_ONE_SCROLL;
            carrotInitEvent.EventParam = 0;
            PostCharacterService(carrotInitEvent);

            ES_Event_t DisplayEvent;
            DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
            DisplayEvent.EventParam = DISPLAY_GAME_TWO; // Display message for GameTwo
            PostLEDDisplayService(DisplayEvent);

            ES_Timer_InitTimer(GAME_TIMER, GAME_DURATION); // Restart game timer for GameTwo

            ES_Event_t Game2Event;
            Game2Event.EventType = START_GAME_TWO;
            Game2Event.EventParam = 0;
            PostGame2LEDService(Game2Event);

            ES_Event_t playstart;
            playstart.EventType = PLAY_TONE_4K;
            playstart.EventParam = 0;
            PostBuzzerService(playstart);

            Game2Scoring_Init();
          }
        }
        break;                           // Exit switch statement

        default:                         // If an irrelevant event is received
          break;                         // Exit,
      }
    }
    break;                               // Exit the GameOne state


    /*********************** GAME TWO STATE ************************/

    case GameTwo:                        // If the current state is GameTwo
    {
      switch (ThisEvent.EventType)       // Check which event
      {
        case ES_JOY_PRESS:
        {
            DB_printf("ES_JOY_PRESS received in GameOne State: Valid input!\r\n");   // Print confirmation message
            //Here we will need to handle the position checking event and whether it matches the display
            if(!Game2PressedRecent)
            {
            Game2Scoring_ButtonPressed(GetRabbitPosition());
            DB_printf("Score = %u\r\n", (unsigned int)TotalScore);

            ES_Event_t ScoreEvent;
            ScoreEvent.EventType = ES_UPDATE_SCORE;
            ScoreEvent.EventParam = TotalScore;
            PostLEDDisplayService(ScoreEvent);
            
            // Restart inactivity timer
            ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVITY_DURATION);
            Game2PressedRecent = true;
            ES_Timer_InitTimer(JoyPressTimer, 50);
            }
            
        }
        break;

        case ES_TIMEOUT:                 // If a timer timeout event is received
        {
          // Check whether the inactivity timer expired
          if (ThisEvent.EventParam == INACTIVITY_TIMER)
          {
              DB_printf("Inactivity timeout in GameTwo!\r\n");

              CurrentState = EndMessage;
              EndedFromInactivity = true;

              ES_Event_t Game2Event;
              Game2Event.EventType = STOP_GAME_TWO;
              Game2Event.EventParam = 0;
              PostGame2LEDService(Game2Event);

              ES_Event_t DisplayEvent;
              DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
              DisplayEvent.EventParam = DISPLAY_INACTIVITY;
              PostLEDDisplayService(DisplayEvent);

              ES_Timer_StopTimer(GAME_TIMER);
              ES_Timer_StopTimer(JoyPressTimer);
              Game2PressedRecent = false;

              ES_Timer_InitTimer(END_MESSAGE_TIMER, END_MESSAGE_DURATION);

                ES_Event_t LEDStop;
                LEDStop.EventType = LED_STOP;
                LEDStop.EventParam = 0;
                PostCountdownLEDService(LEDStop);
          }

          // Check whether the game timer expired
          else if (ThisEvent.EventParam == GAME_TIMER)
          {
              DB_printf("GameTwo complete: Game Over!\r\n");

              CurrentState = EndMessage;
              EndedFromInactivity = false;

              ES_Event_t Game2Event;
              Game2Event.EventType = STOP_GAME_TWO;
              Game2Event.EventParam = 0;
              PostGame2LEDService(Game2Event);

              ES_Event_t DisplayEvent;
              DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
              DisplayEvent.EventParam = DISPLAY_GAME_OVER;
              PostLEDDisplayService(DisplayEvent);

              ES_Timer_StopTimer(INACTIVITY_TIMER);
              ES_Timer_StopTimer(JoyPressTimer);
              Game2PressedRecent = false;

              // Dispense candy for 500 ms
              ES_Event_t Candy;
              Candy.EventType = ES_JOY_MOVE;
              Candy.EventParam = 1;
              PostCandyMotorService(Candy);
              ES_Timer_InitTimer(CandyDispensarTimer,220);

              ES_Event_t LEDStop;
                LEDStop.EventType = LED_STOP;
                LEDStop.EventParam = 0;
                PostCountdownLEDService(LEDStop);

              // Keep GAME OVER displayed for 3 seconds
              ES_Timer_InitTimer(END_MESSAGE_TIMER, END_MESSAGE_DURATION);
          }

          else if(ThisEvent.EventParam == JoyPressTimer)
          {
            Game2PressedRecent = false;
          }
          break;
        }
        break;        // Exit switch statement

        default:    // If an irrelevant event is received
          break;      
      }
    }
    break;                        

    case EndMessage:
    {
        switch (ThisEvent.EventType)
        {
            case ES_TIMEOUT:
            {
                if (ThisEvent.EventParam == CandyDispensarTimer)
                {
                    // Stop candy motor after 500 ms
                    ES_Event_t Candy;
                    Candy.EventType = ES_JOY_MOVE;
                    Candy.EventParam = 0;
                    PostCandyMotorService(Candy);
                }
                else if (ThisEvent.EventParam == END_MESSAGE_TIMER)
                {
                    DB_printf("End message complete: Returning to Idle!\r\n");

                    CurrentState = Idle;
                    SwipeStarted = false;

                    // Display welcome screen
                    ES_Event_t DisplayEvent;
                    DisplayEvent.EventType = ES_DISPLAY_MESSAGE;
                    DisplayEvent.EventParam = DISPLAY_IDLE;
                    PostLEDDisplayService(DisplayEvent);
                }
            }
            break;

            default:
                break;
        }
    }
    break;

    default:                             // If CurrentState does not match any defined state
      break;                             // Do nothing
  }

  return ReturnEvent;                    // Return ES_NO_EVENT to the framework
}


/****************************************************************************
 Function
     QueryGameFSM

 Parameters
     None

 Returns
     GameState_t The current state of the Game state machine

 Description
     returns the current state of the Game state machine
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:21
****************************************************************************/
GameState_t QueryGameFSM(void)
{
    return CurrentState;              
}
/***************************************************************************
 private functions
 ***************************************************************************/

 void IncrementGameScore(void)
 {
    TotalScore++;
 }

 uint16_t GetGameScore(void)
 {
    return TotalScore;
 }