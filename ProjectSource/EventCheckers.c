/****************************************************************************
 Module
   EventCheckers.c

 Revision
   1.0.1

 Description
   This is the sample for writing event checkers along with the event
   checkers used in the basic framework test harness.

 Notes
   Note the use of static variables in sample event checker to detect
   ONLY transitions.

 History
 When           Who     What/Why
 -------------- ---     --------
 08/06/13 13:36 jec     initial version
****************************************************************************/

// this will pull in the symbolic definitions for events, which we will want
// to post in response to detecting events
#include <xc.h>
#include <stdbool.h>
#include "dbprintf.h"
#include "ES_Configure.h"
// This gets us the prototype for ES_PostAll
#include "ES_Framework.h"
// this will get us the structure definition for events, which we will need
// in order to post events in response to detecting events
#include "ES_Events.h"
// if you want to use distribution lists then you need those function
// definitions too.
#include "ES_PostList.h"
// This include will pull in all of the headers from the service modules
// providing the prototypes for all of the post functions
#include "ES_ServiceHeaders.h"
// this test harness for the framework references the serial routines that
// are defined in ES_Port.c
#include "ES_Port.h"
// include our own prototypes to insure consistency between header &
// actual functionsdefinition
#include "EventCheckers.h"
#include "RabbitMotorService.h"

// This is the event checking function sample. It is not intended to be
// included in the module. It is only here as a sample to guide you in writing
// your own event checkers
#if 0
/****************************************************************************
 Function
   Check4Lock
 Parameters
   None
 Returns
   bool: true if a new event was detected
 Description
   Sample event checker grabbed from the simple lock state machine example
 Notes
   will not compile, sample only
 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool Check4Lock(void)
{
  static uint8_t  LastPinState = 0;
  uint8_t         CurrentPinState;
  bool            ReturnVal = false;

  CurrentPinState = LOCK_PIN;
  // check for pin high AND different from last time
  // do the check for difference first so that you don't bother with a test
  // of a port/variable that is not going to matter, since it hasn't changed
  if ((CurrentPinState != LastPinState) &&
      (CurrentPinState == LOCK_PIN_HI)) // event detected, so post detected event
  {
    ES_Event ThisEvent;
    ThisEvent.EventType   = ES_LOCK;
    ThisEvent.EventParam  = 1;
    // this could be any of the service post functions, ES_PostListx or
    // ES_PostAll functions
    ES_PostAll(ThisEvent);
    ReturnVal = true;
  }
  LastPinState = CurrentPinState; // update the state for next time

  return ReturnVal;
}

#endif

/****************************************************************************
 Function
   Check4Keystroke
 Parameters
   None
 Returns
   bool: true if a new key was detected & posted
 Description
   checks to see if a new key from the keyboard is detected and, if so,
   retrieves the key and posts an ES_NewKey event to TestHarnessService0
 Notes
   The functions that actually check the serial hardware for characters
   and retrieve them are assumed to be in ES_Port.c
   Since we always retrieve the keystroke when we detect it, thus clearing the
   hardware flag that indicates that a new key is ready this event checker
   will only generate events on the arrival of new characters, even though we
   do not internally keep track of the last keystroke that we retrieved.
 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool Check4Keystroke(void)
{
  if (IsNewKeyReady())   // new key waiting?
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_NEW_KEY;
    ThisEvent.EventParam  = GetNewKey();
    ES_PostAll(ThisEvent);
    return true;
  }
  return false;
}

/****************************************************************************
 Function
   CheckLimitSwitch
 Parameters
   None
 Returns
   bool: true if limit switch state changed. Returns false if not
****************************************************************************/
bool CheckLimitSwitch(void)
{
    static bool LastState = false;
    bool SwitchPressed = !PORTAbits.RA3;

    if (SwitchPressed && !LastState)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_LIMIT_SWITCH;
        ThisEvent.EventParam = SwitchPressed;
        PostGameFSM(ThisEvent);
    }

    LastState = SwitchPressed;
    return false;
}

bool CheckLeft(void)
{

    static bool LastState = false;
    bool SwitchPressed = !PORTBbits.RB10;

    if (SwitchPressed && !LastState)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_LIMIT_LEFT;
        ThisEvent.EventParam = SwitchPressed;
        PostRabbitMotorService(ThisEvent);
        DB_printf("LEFT \r\n");
        
    }
    
    else if (!SwitchPressed && LastState)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_LIMIT_LEFT_OFF;
        ThisEvent.EventParam = SwitchPressed;
        PostRabbitMotorService(ThisEvent);
    }

    LastState = SwitchPressed;
    return false;
}

bool CheckRight(void)
{
    static bool LastState = false;
    bool SwitchPressed = !PORTAbits.RA2;

    if (SwitchPressed && !LastState)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_LIMIT_RIGHT;
        ThisEvent.EventParam = SwitchPressed;
        PostRabbitMotorService(ThisEvent);
        DB_printf("Right Limit \r\n");
        
    }
    
    else if (!SwitchPressed && LastState)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_LIMIT_RIGHT_OFF;
        ThisEvent.EventParam = SwitchPressed;
        PostRabbitMotorService(ThisEvent);
    }

    LastState = SwitchPressed;
    return false;
}

/****************************************************************************
 Function
   CheckLimitSwitch
 Parameters
   None
 Returns
   bool: true if limit switch state changed. Returns false if not
****************************************************************************/
bool CheckIRSensor(void)
{

    bool ObjectDetected = !PORTAbits.RA4;
    if(ObjectDetected)
    {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_HAND_DETECTED;
        ThisEvent.EventParam = ObjectDetected;
        PostGameFSM(ThisEvent);
    }
    return false;
}

/****************************************************************************
 Function
   CheckJoyMove
 Parameters
   None
 Description
   Defines threshold to move motor left and right. Posts new event to motor service when direction
   changes.
****************************************************************************/
#include "PIC32_AD_Lib.h"
#include "dbprintf.h"

#define JOYSTICK_LOW  400
#define JOYSTICK_HIGH 600

bool CheckJoyMove(void)
{
    static uint8_t LastDirection = 0;
    uint32_t ADCResults[1];

    ADC_MultiRead(ADCResults);

    uint16_t XValue = ADCResults[0];
    uint8_t Direction = 0;

    // Read limit switches (active-low)
    bool LeftEdge = !PORTBbits.RB10;
    bool RightEdge = !PORTAbits.RA2;

    // Determine allowed motor direction
    if (XValue < JOYSTICK_LOW && !LeftEdge)
    {
        Direction = 1;  // Move left
    }
    else if (XValue > JOYSTICK_HIGH && !RightEdge)
    {
        Direction = 2;  // Move right
    }
    else
    {
        Direction = 0;  // Stop
    }

    // Post event when allowed direction changes
    if (Direction != LastDirection)
    {
        DB_printf("Changing! New Direction: %d\r\n", Direction);

        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_JOY_MOVE;
        ThisEvent.EventParam = Direction;

        if (PostRabbitMotorService(ThisEvent))
        {
            LastDirection = Direction;
            return true;
        }
    }

    return false;
}

bool CheckJoyPress(void)
{
    static bool LastState = true;
    bool ButtonPressed = PORTBbits.RB13;

    if (ButtonPressed &&  !LastState)
    {
        ES_Timer_InitTimer(7, 30);
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_JOY_PRESS;
        ThisEvent.EventParam = ButtonPressed;
        PostGameFSM(ThisEvent);
    }

    LastState = ButtonPressed;
    return false;
}