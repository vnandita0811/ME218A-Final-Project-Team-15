
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/NewService.h"
#include "../ProjectHeaders/CharacterService.h"

// debugging printf()

// Hardware
#include <xc.h>
//#include <proc/p32mx170f256b.h>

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
// these times assume a 10.000mS/tick timing
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)


/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/
#ifdef BLINK_LED
static void InitLED(void);
static void BlinkLED(void);
#endif

#ifdef TEST_INT_POST
static void InitTMR2(void);
static void StartTMR2(void);
#endif
/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
// add a deferral queue for up to 3 pending deferrals +1 to allow for overhead
static ES_Event_t DeferralQueue[3 + 1];
static uint8_t CharacterIndex = 0;
static const char Message[] = "c";

/*------------------------------ Module Code ------------------------------*/

bool InitNewService ( uint8_t Priority )
{
    ES_Event_t ThisEvent;
    MyPriority = Priority;

    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;
    if (ES_PostToService( MyPriority, ThisEvent) == true)
    {   
        return true;
    }
    else
    {
        return false;
    }
}


//********************************************************************** */
bool PostNewService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */

ES_Event_t RunNewService( ES_Event_t ThisEvent )
{
    /*
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
    ReturnEvent.EventParam = 0;

switch(ThisEvent.EventType)
{
    case ES_INIT:
    {
        //start 1s timer
        ES_Timer_InitTimer(NEW_SERVICE_TIMER, 250);
        break;
    }

    case ES_TIMEOUT:
    {
        if(ThisEvent.EventParam == NEW_SERVICE_TIMER)
        {
                ES_Event_t CharacterEvent;
                CharacterEvent.EventType = ES_WAITING;
                CharacterEvent.EventParam = Message[CharacterIndex];
                if(PostCharacterService(CharacterEvent)) //Send character to character service
                {
                    CharacterIndex++; //Move to the next character

                    //restart time if more characters remain
                    if (Message[CharacterIndex] == '\0')
                    {
                        CharacterIndex = 0;
                    }
                }
            ES_Timer_InitTimer(NEW_SERVICE_TIMER, 250);  
        }
        break;
    }
}

return ReturnEvent;
*/

    ES_Event_t ReturnEvent = {ES_NO_EVENT, 0};

    return ReturnEvent;

}

