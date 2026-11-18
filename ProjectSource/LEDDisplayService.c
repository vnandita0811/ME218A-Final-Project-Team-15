
/****************************************************************************
 Module
   LEDDisplayService.c

 Description
   Handles text messages, score updates, and display refreshes.

   Modules 0-6: Text messages or game graphics
   Module 7: Score

   Carrot insertion and scrolling are handled by CharacterService.
   MAX7219 initialization is handled in main.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "LEDDisplayService.h"
#include "DM_Display.h"

/*----------------------------- Module Defines ----------------------------*/

typedef enum
{
    WaitingForMessage,
    UpdatingDisplay
} DisplayState_t;

/*---------------------------- Module Variables ---------------------------*/

static DisplayState_t CurrentState;
static uint8_t MyPriority;

static const char *CurrentMessage;
static uint8_t MessageIndex;

// Tracks whether another refresh is needed.
static bool RefreshPending;

/*---------------------------- Private Functions --------------------------*/

static void StartDisplayUpdate(void);

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   InitLEDDisplayService
****************************************************************************/

bool InitLEDDisplayService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    CurrentState = WaitingForMessage;
    CurrentMessage = NULL;
    MessageIndex = 0;
    RefreshPending = false;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   PostLEDDisplayService
****************************************************************************/

bool PostLEDDisplayService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunLEDDisplayService
****************************************************************************/

ES_Event_t RunLEDDisplayService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ES_Event_t NewEvent;

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    NewEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {
        /********************************************************************
         DISPLAY TEXT MESSAGE
        ********************************************************************/

        case ES_DISPLAY_MESSAGE:
        {
            switch (ThisEvent.EventParam)
            {
                case DISPLAY_IDLE:
                CurrentMessage = "SWIPE TO START";
                break;

                case DISPLAY_WELCOME:
                    CurrentMessage = "WELCOME";
                    break;

                case DISPLAY_B_PRESSED:
                    CurrentMessage = "B";
                    break;

                case DISPLAY_C_PRESSED:
                    CurrentMessage = "C";
                    break;

                case DISPLAY_INACTIVITY:
                    CurrentMessage = "ERR: INACTIVE";
                    break;

                case DISPLAY_GAME_OVER:
                    CurrentMessage = "GAME OVER!";
                    break;

                case DISPLAY_GAME_TWO:
                    CurrentMessage = "GAME TWO";
                    break;

                case DISPLAY_GAME_ONE:
                    CurrentMessage = "GAME ONE";
                    break;

                default:
                    return ReturnEvent;
            }

            MessageIndex = 0;

            // Clear game graphics but preserve the score.
            DM_ClearGameDisplay();

            // Build text message.
            while (CurrentMessage[MessageIndex] != '\0')
            {
                DM_ScrollDisplayBuffer(4);

                DM_AddChar2DisplayBuffer(
                    CurrentMessage[MessageIndex]);

                MessageIndex++;
            }

            StartDisplayUpdate();
        }
        break;

        /********************************************************************
         UPDATE SCORE

         DM_SetScore modifies only module 7.
        ********************************************************************/

        case ES_UPDATE_SCORE:
        {
            DM_SetScore(ThisEvent.EventParam);

            StartDisplayUpdate();
        }
        break;

        /********************************************************************
         CARROT DISPLAY UPDATE

         CharacterService handles all carrot logic.
         This event only refreshes the physical display.
        ********************************************************************/

        case ES_CARROT_UPDATE:
        {
            StartDisplayUpdate();
        }
        break;

        /********************************************************************
         DISPLAY REFRESH

         Send one row per event until all 8 rows are updated.
        ********************************************************************/

        case ES_DISPLAY_INIT_STEP:
        {
            if (CurrentState == UpdatingDisplay)
            {
                if (DM_TakeDisplayUpdateStep() == false)
                {
                    NewEvent.EventType = ES_DISPLAY_INIT_STEP;
                    PostLEDDisplayService(NewEvent);
                }
                else
                {
                    CurrentState = WaitingForMessage;

                    // Perform another refresh if buffer changed.
                    if (RefreshPending)
                    {
                        RefreshPending = false;
                        StartDisplayUpdate();
                    }
                }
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
   StartDisplayUpdate

 Description
   Starts a display refresh if idle.

   If the display is already refreshing, requests another refresh.
****************************************************************************/

static void StartDisplayUpdate(void)
{
    ES_Event_t NewEvent;

    if (CurrentState == UpdatingDisplay)
    {
        RefreshPending = true;
        return;
    }

    CurrentState = UpdatingDisplay;

    NewEvent.EventType = ES_DISPLAY_INIT_STEP;
    NewEvent.EventParam = 0;

    PostLEDDisplayService(NewEvent);
}

/*------------------------------ End of File ------------------------------*/
