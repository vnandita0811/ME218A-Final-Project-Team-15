/****************************************************************************
 Module
   LEDDisplayService.c

 Revision
   1.0.1

 Description
   This is a template file for implementing a simple service under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 01/16/12 09:58 jec      began conversion from TemplateFSM.c
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "LEDDisplayService.h"

// Added: access functions from the existing Display HAL.
#include "DM_Display.h"

/*----------------------------- Module Defines ----------------------------*/

// Define the possible operating states of the display.
typedef enum
{
  InitializingDisplay, // MAX7219 is being initialized
  WaitingForMessage,   // Ready to receive a character
  UpdatingDisplay      // Currently updating LED rows
} DisplayState_t;

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/

/*---------------------------- Module Variables ---------------------------*/
static DisplayState_t CurrentState;
static uint8_t MyPriority;

// Message currently being displayed
static char *CurrentMessage;

// Position of the next character to display
static uint8_t MessageIndex;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitLEDDisplayService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
 Notes

 Author
     J. Edward Carryer, 01/16/12, 10:00
****************************************************************************/
bool InitLEDDisplayService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;

  // Start in the display initialization state.
  // The MAX7219 is not ready to receive characters yet.
  CurrentState = InitializingDisplay;

  // post the initial transition event
  ThisEvent.EventType = ES_INIT;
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
     PostLEDDisplayService

 Parameters
     EF_Event_t ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostLEDDisplayService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunLEDDisplayService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunLEDDisplayService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  ES_Event_t NewEvent;
  
  // Initialize the event parameter before posting internal events.
  NewEvent.EventParam = 0;

  // First check the current state of the LED service.
  switch (CurrentState)
  {
    case InitializingDisplay:
    {
      // Respond to startup or another initialization-step event.
      switch (ThisEvent.EventType)
      {
        case ES_INIT:
        case ES_DISPLAY_INIT_STEP:
        {
          // Perform only one step of MAX7219 initialization.
          // The HAL returns false if more steps are required.
          if (DM_TakeInitDisplayStep() == false)
          {
            // Request another initialization step.
            // The Framework will call RunLEDDisplayService again.
            NewEvent.EventType = ES_DISPLAY_INIT_STEP;
            PostLEDDisplayService(NewEvent);
          }
          else
          {
            // Initialization is finished.
            // The LED service is ready to receive characters.
            CurrentState = WaitingForMessage;
          }
        }
        break;

        default:
        {
          // Ignore events not relevant during initialization.
        }
        break;
      }
    }
    break;

    case WaitingForMessage:
    {
      switch (ThisEvent.EventType)
      {
        case ES_DISPLAY_MESSAGE:
        {
          switch (ThisEvent.EventParam)
          {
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
              CurrentMessage = "INACTIVE";
              break;

            case DISPLAY_GAME_OVER:
              CurrentMessage = "GAMEOVER";
              break;
            
            case DISPLAY_GAME_TWO:
            CurrentMessage = "GAME TWO";
            break;

            case DISPLAY_GAME_ONE:
            CurrentMessage = "GAME ONE";
            break;

          }

          MessageIndex = 0;
          DM_ClearDisplayBuffer();
          while (CurrentMessage[MessageIndex] != '\0')
        {
            DM_ScrollDisplayBuffer(4);
            DM_AddChar2DisplayBuffer(CurrentMessage[MessageIndex]);
            MessageIndex++;
        }
          
          CurrentState = UpdatingDisplay;
          NewEvent.EventType = ES_DISPLAY_INIT_STEP;
          PostLEDDisplayService(NewEvent);
        }
        break;
      case ES_CARROT_UPDATE:
      {
        // Handle carrot update event
          CurrentState = UpdatingDisplay;
          NewEvent.EventType = ES_DISPLAY_INIT_STEP;
          PostLEDDisplayService(NewEvent);
      }
      break;
      }
    }
    break;

    case UpdatingDisplay:
    {
      switch (ThisEvent.EventType)
      {
        case ES_DISPLAY_INIT_STEP:
        {
            if (DM_TakeDisplayUpdateStep() == false)
            {
                // More rows need updating
                NewEvent.EventType = ES_DISPLAY_INIT_STEP;
                PostLEDDisplayService(NewEvent);
            }
            else
            {
                // All 8 rows updated
                CurrentState = WaitingForMessage;
            }
        }
        break;
        
      break;
      }
    }
    break;

    default:
    {
      // No valid state selected; take no action.
    }
    break;
  }

  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/