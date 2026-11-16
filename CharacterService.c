
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/CharacterService.h"
#include "../ProjectHeaders/LEDDisplayService.h"
#include "Game1Scoring.h"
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

#define Carrot_start_time 150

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

bool InitCharacterService ( uint8_t Priority )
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
bool PostCharacterService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */

ES_Event_t RunCharacterService( ES_Event_t ThisEvent )
{
    static bool CarrotDisplayed = false;
    static int CarrotShifts = 0;
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
    ReturnEvent.EventParam = 0;
    static int timeoutcount = 0;
    static int gameactive = 0;

switch(ThisEvent.EventType)
{
    case ES_INIT:
    {
    }
    break;
    case START_GAME_ONE_SCROLL:
    {
        gameactive = 1;
        //Gotta reset each time the game starts over
        CarrotDisplayed = false;
        CarrotShifts = 0;
        timeoutcount = 0;

        //clear welcome message
        DM_ClearDisplayBuffer();
        ES_Event_t newEvent;
        newEvent.EventType = ES_CARROT_UPDATE;
        newEvent.EventParam = 0;
        PostLEDDisplayService(newEvent);;

        ES_Timer_InitTimer(G1_CARROT_TIMER, Carrot_start_time);
    }
    break;
    case STOP_GAME_ONE_SCROLL:
    {
        ES_Timer_StopTimer(G1_CARROT_TIMER);
        gameactive = 0;
    }
    break;
    case ES_TIMEOUT:
    {
        if(ThisEvent.EventParam == G1_CARROT_TIMER && gameactive == 1)
        {
            if (CarrotDisplayed == false)
            {
                // Insert the first carrot
                DM_AddChar2DisplayBuffer('c');
                CarrotDisplayed = true;
            }
            else
            {
                DM_ScrollDisplayBuffer(1);
                CarrotShifts++;
                if (CarrotShifts == 22)
                {
                    Game1Scoring_CarrotCrossed(ES_Timer_GetTime());
                }

                // Close scoring window
                if (CarrotShifts == 36)
                {
                    Game1Scoring_CloseWindow();
                }

                if (CarrotShifts >= NumModules*8)
                {
                    CarrotDisplayed=false;
                    CarrotShifts =0;
                }
            }

            ES_Event_t newEvent;
            newEvent.EventType = ES_CARROT_UPDATE;
            newEvent.EventParam = 0;
            PostLEDDisplayService(newEvent);;
                
            timeoutcount++;
            if(Carrot_start_time-timeoutcount/2 > 20){
                ES_Timer_InitTimer(G1_CARROT_TIMER, Carrot_start_time-timeoutcount/2);
            }
            else{
                ES_Timer_InitTimer(G1_CARROT_TIMER, 20);
            }
        }
    }
    break;
}
    return ReturnEvent;
}