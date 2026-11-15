
/*----------------------------- Include Files -----------------------------*/
#include "../ProjectHeaders/Game2LEDService.h"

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

/*----------------------------- Module Defines ----------------------------*/
#define INITIAL_CARROT_INTERVAL 2000
#define MIN_CARROT_INTERVAL      500
#define CARROT_INTERVAL_STEP     100

/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
static ES_Event_t DeferralQueue[3 + 1];

static int previousRand = -1;
static uint16_t carrot_space_timer = INITIAL_CARROT_INTERVAL;
static bool Game2Active = false;

/*------------------------------ Module Code ------------------------------*/

bool InitGame2LEDService(uint8_t Priority)
{
    ES_Event_t ThisEvent;
    MyPriority = Priority;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    return ES_PostToService(MyPriority, ThisEvent);
}

//**********************************************************************

bool PostGame2LEDService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

//**********************************************************************

ES_Event_t RunGame2LEDService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            Game2Active = false;
            previousRand = -1;
            carrot_space_timer = INITIAL_CARROT_INTERVAL;
            break;
        }

        case START_GAME_TWO:
        {
            Game2Active = true;

            // Reset difficulty and previous carrot position
            previousRand = -1;
            carrot_space_timer = INITIAL_CARROT_INTERVAL;

            // Start timer for first carrot
            ES_Timer_InitTimer(Game2LEDTimer, carrot_space_timer);
            break;
        }

        case STOP_GAME_TWO:
        {
            Game2Active = false;

            // Stop carrot generation
            ES_Timer_StopTimer(Game2LEDTimer);

            // Clear the display buffer
            DM_ClearDisplayBuffer();

            // Update the physical display
            ES_Event_t UpdateEvent;
            UpdateEvent.EventType = ES_UPDATING;
            UpdateEvent.EventParam = 0;
            PostGame2LEDService(UpdateEvent);

            break;
        }

        case ES_TIMEOUT:
        {
            if ((ThisEvent.EventParam == Game2LEDTimer) && Game2Active)
            {
                // Clear previous carrot
                DM_ClearDisplayBuffer();

                // Generate random center column (4 to 60)
                uint8_t RandomColumn = 4 + rand() % 57;

                // Ensure new carrot is at a different location
                while (RandomColumn == previousRand)
                {
                    RandomColumn = 4 + rand() % 57;
                }

                // Save current carrot position
                previousRand = RandomColumn;

                // Display carrot at random location
                displayRandomCarrot(RandomColumn);

                // Trigger display update
                ES_Event_t UpdateEvent;
                UpdateEvent.EventType = ES_UPDATING;
                UpdateEvent.EventParam = 0;
                PostGame2LEDService(UpdateEvent);

                // Increase difficulty, minimum interval 500 ms
                if (carrot_space_timer > MIN_CARROT_INTERVAL)
                {
                    carrot_space_timer -= CARROT_INTERVAL_STEP;
                }

                // Restart timer for next carrot
                ES_Timer_InitTimer(Game2LEDTimer, carrot_space_timer);
            }
            break;
        }

        case ES_UPDATING:
        {
            // Continue updating until display is finished
            if (DM_TakeDisplayUpdateStep() == false)
            {
                ES_Event_t UpdateEvent;
                UpdateEvent.EventType = ES_UPDATING;
                UpdateEvent.EventParam = 0;
                PostGame2LEDService(UpdateEvent);
            }
            break;
        }

        default:
            break;
    }

    return ReturnEvent;
}
