
/****************************************************************************
 Module
   LEDDisplayService.c

 Description
   Receives display commands from CarrotScrollService.

   ES_DISPLAY_WELCOME:
       Displays stationary welcome message.

   ES_CARROT_INSERT:
       Inserts a new carrot into the display buffer.

   ES_CARROT_SCROLL:
       Scrolls the carrot by the requested number of columns.

   ES_DISPLAY_UPDATE_STEP:
       Updates one row at a time until all eight rows are transmitted.
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "LEDDisplayService.h"
#include "DM_Display.h"


/*----------------------------- Module Defines ----------------------------*/

typedef enum
{
    InitializingDisplay,
    WaitingForMessage,
    UpdatingDisplay

} DisplayState_t;


/*---------------------------- Module Variables ---------------------------*/

static DisplayState_t CurrentState;

static uint8_t MyPriority;


/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
     InitLEDDisplayService
****************************************************************************/

bool InitLEDDisplayService(uint8_t Priority)
{
    ES_Event_t ThisEvent;

    MyPriority = Priority;

    CurrentState = InitializingDisplay;

    // Post initial initialization event.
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

    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    ES_Event_t NewEvent;

    NewEvent.EventParam = 0;


    switch (CurrentState)
    {

        /********************************************************************
         INITIALIZING DISPLAY

         Initialize MAX7219 one step at a time.
        ********************************************************************/

        case InitializingDisplay:
        {
            switch (ThisEvent.EventType)
            {
                case ES_INIT:
                case ES_DISPLAY_INIT_STEP:
                {
                    // Perform one initialization step.
                    if (DM_TakeInitDisplayStep() == false)
                    {
                        // More initialization steps remain.
                        NewEvent.EventType = ES_DISPLAY_INIT_STEP;
                        PostLEDDisplayService(NewEvent);
                    }
                    else
                    {
                        // Initialization complete.
                        CurrentState = WaitingForMessage;
                    }
                }
                break;


                default:
                {
                    // Ignore unrelated events.
                }
                break;
            }
        }
        break;


        /********************************************************************
         WAITING FOR MESSAGE

         Receive display commands from CarrotScrollService.
        ********************************************************************/

        case WaitingForMessage:
        {
            switch (ThisEvent.EventType)
            {

                /************************************************************
                 WELCOME MESSAGE

                 Display stationary HELLO message across all four modules.
                 No scrolling.
                ************************************************************/

                case ES_DISPLAY_WELCOME:
                {
                    DM_DisplayWelcome();

                    // Start updating all eight rows.
                    CurrentState = UpdatingDisplay;

                    NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                    NewEvent.EventParam = 0;

                    PostLEDDisplayService(NewEvent);
                }
                break;


                /************************************************************
                 CARROT INSERTION

                 Insert a new carrot into the display buffer.
                ************************************************************/

                case ES_CARROT_INSERT:
                {
                    DM_AddCarrotToDisplayBuffer(); //insert carrot

                    // Start updating all eight rows.
                    CurrentState = UpdatingDisplay;

                    NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                    NewEvent.EventParam = 0;

                    PostLEDDisplayService(NewEvent);
                }
                break;


                /************************************************************
                 CARROT SCROLLING

                 Scroll carrot by the requested number of columns.

                 Static line and score are preserved by the HAL.
                ************************************************************/

                case ES_CARROT_SCROLL:
                {
                    DM_ScrollCarrotBuffer(ThisEvent.EventParam);

                    // Start updating all eight rows.
                    CurrentState = UpdatingDisplay;

                    NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                    NewEvent.EventParam = 0;

                    PostLEDDisplayService(NewEvent);
                }
                break;

                case ES_UPDATE_SCORE:
                {
                    // Update score in module 4.
                    DM_SetScore(ThisEvent.EventParam);

                    // Start updating all eight rows.
                    CurrentState = UpdatingDisplay;

                    NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                    NewEvent.EventParam = 0;

                    PostLEDDisplayService(NewEvent);
                }
                break;

                case ES_CLEAR_GAME_DISPLAY:
                {
                    //clear display buffer for carrot and static line, preserve score
                    DM_ClearGameDisplay();

                    // Refresh all eight rows.
                    CurrentState = UpdatingDisplay;

                    NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                    NewEvent.EventParam = 0;

                    PostLEDDisplayService(NewEvent);
                }
                break;

                default:
                {
                    // Ignore unrelated events.
                }
                break;
            }
        }
        break;


        /********************************************************************
         UPDATING DISPLAY

         Lab 3 approach:

         DM_TakeDisplayUpdateStep() sends one row per call.

         false = More rows remain.
         true  = All eight rows have been transmitted.

         Only return to WaitingForMessage after all rows are updated.
        ********************************************************************/

        case UpdatingDisplay:
        {
            switch (ThisEvent.EventType)
            {
                case ES_DISPLAY_UPDATE_STEP:
                {
                    if (DM_TakeDisplayUpdateStep() == false)
                    {
                        // More rows remain.
                        NewEvent.EventType = ES_DISPLAY_UPDATE_STEP;
                        NewEvent.EventParam = 0;

                        PostLEDDisplayService(NewEvent);
                    }
                    else
                    {
                        // All eight rows have been updated.
                        CurrentState = WaitingForMessage;
                    }
                }
                break;


                default:
                {
                    // Ignore unrelated events during display update.
                }
                break;
            }
        }
        break;


        default:
        {
            // No valid state selected.
        }
        break;
    }


    return ReturnEvent;
}


/*------------------------------ End of File ------------------------------*/
