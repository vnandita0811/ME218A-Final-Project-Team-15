
/****************************************************************************
 Module
   Game2LEDService.c

 Description
   Controls random carrot generation and timing for Game Two.

   Modules 0-6: Random carrot graphics
   Module 7: Score (controlled by LEDDisplayService)

   Physical display refreshes are handled by LEDDisplayService.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

#include "../ProjectHeaders/Game2LEDService.h"
#include "../ProjectHeaders/LEDDisplayService.h"

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"

#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"
#include "Game2Scoring.h"

/*----------------------------- Module Defines ----------------------------*/

#define INITIAL_CARROT_INTERVAL 3000
#define MIN_CARROT_INTERVAL      1000
#define CARROT_INTERVAL_STEP     100

// Seven modules reserved for game graphics.
#define GAME_DISPLAY_WIDTH 56

// Assumes the carrot extends 4 columns on either side of its center.
#define MIN_CARROT_COLUMN 4
#define MAX_CARROT_COLUMN (GAME_DISPLAY_WIDTH - 4)

/*---------------------------- Module Variables ---------------------------*/

static uint8_t MyPriority;

static int previousRand = -1;
static uint16_t carrot_space_timer = INITIAL_CARROT_INTERVAL;
static bool Game2Active = false;

/*---------------------------- Private Functions --------------------------*/

static void RequestDisplayUpdate(void);

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   InitGame2LEDService
****************************************************************************/

bool InitGame2LEDService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   PostGame2LEDService
****************************************************************************/

bool PostGame2LEDService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunGame2LEDService
****************************************************************************/

ES_Event_t RunGame2LEDService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {
        /********************************************************************
         INITIALIZATION
        ********************************************************************/

        case ES_INIT:
        {
            Game2Active = false;
            previousRand = -1;
            carrot_space_timer = INITIAL_CARROT_INTERVAL;
        }
        break;

        /********************************************************************
         START GAME TWO
        ********************************************************************/

        case START_GAME_TWO:
        {
            Game2Active = true;

            // Reset difficulty and previous carrot position.
            previousRand = -1;
            carrot_space_timer = INITIAL_CARROT_INTERVAL;

            // Clear previous game graphics but preserve score.
            DM_ClearGameDisplay();

            RequestDisplayUpdate();

            // Start timer for first carrot.
            ES_Timer_InitTimer(Game2LEDTimer, carrot_space_timer);
        }
        break;

        /********************************************************************
         STOP GAME TWO
        ********************************************************************/

        case STOP_GAME_TWO:
        {
            Game2Active = false;

            // Stop carrot generation.
            ES_Timer_StopTimer(Game2LEDTimer);

            // Clear carrot graphics but preserve score.
            DM_ClearGameDisplay();

            RequestDisplayUpdate();
        }
        break;

        /********************************************************************
         RANDOM CARROT GENERATION
        ********************************************************************/

        case ES_TIMEOUT:
        {
            if ((ThisEvent.EventParam == Game2LEDTimer) &&
                Game2Active)
            {
                // Clear previous carrot but preserve score.
                DM_ClearGameDisplay();
                Game2Scoring_CloseWindow();

                // Generate random center column within modules 0-6.
                uint8_t RandomColumn =
                    MIN_CARROT_COLUMN +
                    rand() % (MAX_CARROT_COLUMN -
                              MIN_CARROT_COLUMN + 1);

                // Ensure new carrot is at a different location.
                while (RandomColumn == previousRand)
                {
                    RandomColumn =
                        MIN_CARROT_COLUMN +
                        rand() % (MAX_CARROT_COLUMN -
                                  MIN_CARROT_COLUMN + 1);
                }

                // Save current carrot position.
                previousRand = RandomColumn;

                //Game2 functions
                Game2_CarrotUpdate(RandomColumn);
                Game2Scoring_OpenWindow(ES_Timer_GetTime());

                // Display carrot at random location.
                displayRandomCarrot(RandomColumn);

                // Request a physical display refresh.
                RequestDisplayUpdate();

                // Increase difficulty, minimum interval 500 ms.
                if (carrot_space_timer > MIN_CARROT_INTERVAL)
                {
                    if (carrot_space_timer - CARROT_INTERVAL_STEP <
                        MIN_CARROT_INTERVAL)
                    {
                        carrot_space_timer = MIN_CARROT_INTERVAL;
                    }
                    else
                    {
                        carrot_space_timer -= CARROT_INTERVAL_STEP;
                    }
                }

                // Restart timer for next carrot.
                ES_Timer_InitTimer(Game2LEDTimer, carrot_space_timer);
            }
        }
        break;

        default:
            break;
    }

    return ReturnEvent;
}

/****************************************************************************
 Function
   RequestDisplayUpdate

 Description
   Requests LEDDisplayService to refresh the physical display.
****************************************************************************/

static void RequestDisplayUpdate(void)
{
    ES_Event_t UpdateEvent;

    UpdateEvent.EventType = ES_CARROT_UPDATE;
    UpdateEvent.EventParam = 0;

    PostLEDDisplayService(UpdateEvent);
}

/*------------------------------ End of File ------------------------------*/
