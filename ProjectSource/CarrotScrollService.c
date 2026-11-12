
/****************************************************************************
 Module
   CarrotScrollService.c

 Description
   Receives game events from GameFSM and generates display commands.

   ES_SHOW_WELCOME:
       Sends welcome display command to LEDDisplayService.

   ES_START_CARROT_SCROLL:
       Inserts first carrot and starts carrot timer.

   ES_TIMEOUT:
       Scrolls carrot by one column.
       Inserts a new carrot when the previous carrot leaves the display.

   ES_STOP_CARROT_SCROLL:
       Stops automatic carrot scrolling.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "CarrotScrollService.h"
#include "LEDDisplayService.h"
#include "DM_Display.h"


/*----------------------------- Module Defines ----------------------------*/

#define CARROT_SCROLL_INTERVAL 250


/*---------------------------- Module Variables ---------------------------*/

static uint8_t MyPriority;

static bool CarrotScrollingActive = false;


/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
     InitCarrotScrollService
****************************************************************************/

bool InitCarrotScrollService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    CarrotScrollingActive = false;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    return ES_PostToService(MyPriority, ThisEvent);
}


/****************************************************************************
 Function
     PostCarrotScrollService
****************************************************************************/

bool PostCarrotScrollService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}


/****************************************************************************
 Function
     RunCarrotScrollService
****************************************************************************/

ES_Event_t RunCarrotScrollService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    ES_Event_t DisplayEvent;

    DisplayEvent.EventParam = 0;


    switch (ThisEvent.EventType)
    {

        /********************************************************************
         INITIALIZATION
        ********************************************************************/

        case ES_INIT:
        {
            CarrotScrollingActive = false;
        }
        break;


        /********************************************************************
         GAMEFSM: USER PRESSED 'a'

         Forward welcome display command to LEDDisplayService.
        ********************************************************************/

        case ES_SHOW_WELCOME:
        {
            DisplayEvent.EventType = ES_DISPLAY_WELCOME;
            DisplayEvent.EventParam = 0;

            PostLEDDisplayService(DisplayEvent);
        }
        break;


        /********************************************************************
         GAMEFSM: WELCOME TIMER EXPIRED

         Insert first carrot and begin automatic scrolling.
        ********************************************************************/

        case ES_START_CARROT_SCROLL:
        {
            if (CarrotScrollingActive == false)
            {
                CarrotScrollingActive = true;

                // Request insertion of the first carrot.
                DisplayEvent.EventType = ES_CARROT_INSERT;
                DisplayEvent.EventParam = 0;

                PostLEDDisplayService(DisplayEvent);

                // Start the carrot scrolling timer.
                ES_Timer_InitTimer(
                    CARROT_TIMER,
                    CARROT_SCROLL_INTERVAL
                );
            }
        }
        break;


        /********************************************************************
         GAMEFSM: STOP CARROT SCROLLING

         Stop the carrot timer when leaving GameOne.
        ********************************************************************/

        case ES_STOP_CARROT_SCROLL:
        {
            CarrotScrollingActive = false;

            ES_Timer_StopTimer(CARROT_TIMER);
            
            // Tell LEDDisplayService to clear gameplay elements.
            ES_Event_t DisplayEvent;
            DisplayEvent.EventType = ES_CLEAR_GAME_DISPLAY;
            DisplayEvent.EventParam = 0;
            PostLEDDisplayService(DisplayEvent);

        }
        break;


        /********************************************************************
         CARROT TIMER EXPIRED

         If carrot is still on screen:
             Scroll it by one column.

         If carrot has left the display:
             Insert a new carrot.

         Restart the timer after each operation.
        ********************************************************************/

        case ES_TIMEOUT:
        {
            if ((ThisEvent.EventParam == CARROT_TIMER) &&
                (CarrotScrollingActive == true))
            {
                // Check whether the current carrot has left
                // the 24-column gameplay region.
                if (DM_GetCarrotCenterColumn() < 0)
                {
                    // Previous carrot has left the display.
                    // Insert a new carrot.
                    DisplayEvent.EventType = ES_CARROT_INSERT;
                    DisplayEvent.EventParam = 0;
                }
                else
                {
                    // Scroll the current carrot one column.
                    DisplayEvent.EventType = ES_CARROT_SCROLL;
                    DisplayEvent.EventParam = 1;
                }

                PostLEDDisplayService(DisplayEvent);

                // Restart timer for the next scrolling step.
                ES_Timer_InitTimer(
                    CARROT_TIMER,
                    CARROT_SCROLL_INTERVAL
                );
            }
        }
        break;


        default:
        {
            // Ignore unrelated events.
        }
        break;
    }


    return ReturnEvent;
}


/*------------------------------ End of File ------------------------------*/
