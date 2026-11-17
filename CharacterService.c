
/****************************************************************************
 Module
   CharacterService.c

 Description
   Controls carrot insertion, scrolling, and timing for Game One.

   Modules 0-6: Carrot game graphics
   Module 7: Score (controlled by LEDDisplayService)

   CharacterService modifies the display buffers through DM_Display
   and requests physical refreshes through LEDDisplayService.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

#include "../ProjectHeaders/CharacterService.h"
#include "../ProjectHeaders/LEDDisplayService.h"

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"

#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"
#include "Game1Scoring.h"
/*----------------------------- Module Defines ----------------------------*/

#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)

#define Carrot_start_time 150

// Seven modules reserved for carrot graphics.
#define GAME_DISPLAY_WIDTH 56

// Column where the carrot should be cut.
#define CUTTING_LINE_COLUMN 28

/*---------------------------- Module Variables ---------------------------*/

static uint8_t MyPriority;

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   InitCharacterService
****************************************************************************/

bool InitCharacterService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   PostCharacterService
****************************************************************************/

bool PostCharacterService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunCharacterService
****************************************************************************/

ES_Event_t RunCharacterService(ES_Event_t ThisEvent)
{
    static bool CarrotDisplayed = false;
    static int CarrotShifts = 0;
    static int timeoutcount = 0;
    static int gameactive = 0;

    ES_Event_t ReturnEvent;
    ES_Event_t NewEvent;

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    NewEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {
        /********************************************************************
         INITIALIZATION
        ********************************************************************/

        case ES_INIT:
        {
            // No additional initialization required.
        }
        break;

        /********************************************************************
         START GAME ONE
        ********************************************************************/

        case START_GAME_ONE_SCROLL:
        {
            gameactive = 1;

            // Reset carrot tracking.
            CarrotDisplayed = false;
            CarrotShifts = 0;
            timeoutcount = 0;

            // Clear game graphics while preserving score.
            DM_ClearGameDisplay();

            // Draw cutting line in the game region.
            DM_AddStaticLine(CUTTING_LINE_COLUMN);

            // Request a display refresh.
            NewEvent.EventType = ES_CARROT_UPDATE;
            PostLEDDisplayService(NewEvent);

            // Start carrot timer.
            ES_Timer_InitTimer(G1_CARROT_TIMER, Carrot_start_time);
        }
        break;

        /********************************************************************
         STOP GAME ONE
        ********************************************************************/

        case STOP_GAME_ONE_SCROLL:
        {
            ES_Timer_StopTimer(G1_CARROT_TIMER);

            gameactive = 0;
        }
        break;

        /********************************************************************
         CARROT SCROLL TIMER
        ********************************************************************/

        case ES_TIMEOUT:
        {
            if ((ThisEvent.EventParam == G1_CARROT_TIMER) &&
                (gameactive == 1))
            {
                if (CarrotDisplayed == false)
                {
                    // Insert new carrot into module 0.
                    DM_AddCarrotToDisplayBuffer();

                    CarrotDisplayed = true;
                }
                else
                {
                    // Scroll carrot by one column.
                    DM_ScrollCarrotBuffer(1);

                    CarrotShifts++;

                    if (CarrotShifts == 22)
                    {
                        Game1Scoring_CarrotCrossed(ES_Timer_GetTime());
                    }

                    if (CarrotShifts == 26)
                    {
                        Game1Scoring_CloseWindow();
                    }

                    // Seven modules = 56 columns.
                    if (CarrotShifts >= GAME_DISPLAY_WIDTH)
                    {
                        CarrotDisplayed = false;
                        CarrotShifts = 0;
                    }
                }

                // Refresh display after modifying carrot buffers.
                NewEvent.EventType = ES_CARROT_UPDATE;
                PostLEDDisplayService(NewEvent);

                // Gradually increase carrot scrolling speed.
                timeoutcount++;

                if (Carrot_start_time - timeoutcount / 2 > 20)
                {
                    ES_Timer_InitTimer(
                        G1_CARROT_TIMER,
                        Carrot_start_time - timeoutcount / 2);
                }
                else
                {
                    ES_Timer_InitTimer(G1_CARROT_TIMER, 20);
                }
            }
        }
        break;

        default:
            break;
    }

    return ReturnEvent;
}

/*------------------------------ End of File ------------------------------*/
