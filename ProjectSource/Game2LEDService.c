
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/Game2LEDService.h"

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

/*------------------------------ Module Code ------------------------------*/

bool InitGame2LEDService ( uint8_t Priority )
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
bool PostGame2LEDService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */

ES_Event_t RunGame2LEDService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    static int previousRand = -1;

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
            break;

        case ES_NEW_KEY:
            if (ThisEvent.EventParam == 'c')
            {
                // Clear previous carrot
                DM_ClearDisplayBuffer();

                // Generate random center column (4 to 28)
                uint8_t RandomColumn = 4 + rand() % 25;

                // Ensure new carrot is at a different location
                while (RandomColumn == previousRand)
                {
                    RandomColumn = 4 + rand() % 25;
                }

                // Save current location for next event
                previousRand = RandomColumn;

                // Display carrot at random location
                displayRandomCarrot(RandomColumn);

                // Trigger display update
                ES_Event_t UpdateEvent;
                UpdateEvent.EventType = ES_UPDATING;
                UpdateEvent.EventParam = 0;

                PostGame2LEDService(UpdateEvent);
            }
            break;

        case ES_UPDATING:
            if (DM_TakeDisplayUpdateStep() == false)
            {
                ES_Event_t UpdateEvent;
                UpdateEvent.EventType = ES_UPDATING;
                UpdateEvent.EventParam = 0;

                PostGame2LEDService(UpdateEvent);
            }
            break;
    }

    return ReturnEvent;
}