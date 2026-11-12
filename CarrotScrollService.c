
/****************************************************************************
 Module
   CarrotScrollService.c

 Description
   Manages automatic carrot insertion and scrolling using a framework timer.

   GameFSM starts and stops the carrot scrolling process.

   CarrotScrollService sends insertion and scrolling commands to
   LEDDisplayService whenever the carrot timer expires.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "CarrotScrollService.h"

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"

// LED Display Service
#include "LEDDisplayService.h"


/*----------------------------- Module Defines ----------------------------*/

// Time between consecutive carrot scrolling operations.
// Assumes a 1 ms framework timer tick.
#define CARROT_SCROLL_INTERVAL 250

// Number of one-column shifts required for the entire carrot
// to leave the 24-column display region.
#define CARROT_SCROLL_STEPS 22


/*---------------------------- Module Functions ---------------------------*/

/* No private functions required. */


/*---------------------------- Module Variables ---------------------------*/

// Priority assigned by the framework.
static uint8_t MyPriority;

// Indicates whether automatic carrot scrolling is active.
static bool CarrotScrollingActive = false;

// Tracks the number of columns the current carrot has scrolled.
static uint8_t CarrotScrollCount = 0;


/*------------------------------ Module Code ------------------------------*/


/****************************************************************************
 Function
     InitCarrotScrollService

 Parameters
     uint8_t : Priority assigned by the framework.

 Returns
     bool, false if initialization fails, true otherwise.

 Description
     Initializes the service and posts ES_INIT to its queue.
****************************************************************************/

bool InitCarrotScrollService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    // Initialize service variables.
    CarrotScrollingActive = false;
    CarrotScrollCount = 0;

    // Post the initial event.
    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;

    if (ES_PostToService(MyPriority, ThisEvent) == true)
    {
        return true;
    }
    else
    {
        return false;
    }
}


/****************************************************************************
 Function
     PostCarrotScrollService

 Parameters
     ES_Event_t : Event to post to this service.

 Returns
     bool, false if the enqueue operation fails, true otherwise.

 Description
     Posts an event to the CarrotScrollService queue.
****************************************************************************/

bool PostCarrotScrollService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}


/****************************************************************************
 Function
     RunCarrotScrollService

 Parameters
     ES_Event_t : Event received by this service.

 Returns
     ES_Event_t, ES_NO_EVENT if no outgoing event is generated.

 Description
     Handles start/stop commands from GameFSM and carrot timer expirations.

     Sends carrot insertion and scrolling commands to LEDDisplayService.
****************************************************************************/

ES_Event_t RunCarrotScrollService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {

        /********************************************************************
         Initialize the service.
        ********************************************************************/

        case ES_INIT:
        {
            // Wait for GameFSM to request carrot scrolling.
            CarrotScrollingActive = false;

            CarrotScrollCount = 0;
        }
        break;


        /********************************************************************
         Start carrot scrolling.
         Called when GameFSM transitions into GameOne.
        ********************************************************************/

        case ES_START_CARROT_SCROLL:
        {
            // Only start if scrolling is currently inactive.
            if (CarrotScrollingActive == false)
            {
                CarrotScrollingActive = true;

                // Reset the scroll counter for the new carrot.
                CarrotScrollCount = 0;

                // Create an event to insert the first carrot.
                ES_Event_t DisplayEvent;

                DisplayEvent.EventType = ES_CARROT_INSERT;
                DisplayEvent.EventParam = 0;

                // Send the insertion command to LEDDisplayService.
                PostLEDDisplayService(DisplayEvent);

                // Start the timer for the first scrolling operation.
                ES_Timer_InitTimer(
                    CARROT_TIMER,
                    CARROT_SCROLL_INTERVAL
                );
            }
        }
        break;


        /********************************************************************
         Stop carrot scrolling.
         Called when GameFSM transitions out of GameOne.
        ********************************************************************/

        case ES_STOP_CARROT_SCROLL:
        {
            // Disable automatic carrot scrolling.
            CarrotScrollingActive = false;

            // Reset the scroll counter.
            CarrotScrollCount = 0;

            // Stop the carrot timer.
            ES_Timer_StopTimer(CARROT_TIMER);
        }
        break;


        /********************************************************************
         Handle carrot timer expiration.
        ********************************************************************/

        case ES_TIMEOUT:
        {
            // Make sure this timeout belongs to the carrot timer
            // and that automatic scrolling is still active.
            if ((ThisEvent.EventParam == CARROT_TIMER) &&
                (CarrotScrollingActive == true))
            {
                ES_Event_t DisplayEvent;

                // Check whether the current carrot has completely
                // scrolled off the display.
                if (CarrotScrollCount < CARROT_SCROLL_STEPS)
                {
                    // Send a one-column scrolling command.
                    DisplayEvent.EventType = ES_CARROT_SCROLL;
                    DisplayEvent.EventParam = 1;

                    // Send the command to LEDDisplayService.
                    if (PostLEDDisplayService(DisplayEvent) == true)
                    {
                        // Increment only after successful posting.
                        CarrotScrollCount++;
                    }
                }
                else
                {
                    // The previous carrot has left the display.
                    // Insert a new carrot.

                    DisplayEvent.EventType = ES_CARROT_INSERT;
                    DisplayEvent.EventParam = 0;

                    // Send the insertion command.
                    if (PostLEDDisplayService(DisplayEvent) == true)
                    {
                        // Reset the counter for the new carrot.
                        CarrotScrollCount = 0;
                    }
                }

                // Restart the timer for the next operation.
                ES_Timer_InitTimer(
                    CARROT_TIMER,
                    CARROT_SCROLL_INTERVAL
                );
            }
        }
        break;


        /********************************************************************
         Ignore unrelated events.
        ********************************************************************/

        default:
        {
            // No action required.
        }
        break;
    }

    return ReturnEvent;
}


/*------------------------------ End of File ------------------------------*/