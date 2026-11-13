
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/CandyMotorService.h"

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
#include <sys/attribs.h>
#include <stdint.h>

/*----------------------------- Module Defines ----------------------------*/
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
//Encoder variables
static volatile int32_t encoderCount = 0;
static uint8_t previousEncoderState = 0;

/*------------------------------ Module Code ------------------------------*/
bool InitCandyMotorService ( uint8_t Priority )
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
bool PostCandyMotorService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */
ES_Event_t RunCandyMotorService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;
    static uint32_t joyMoveCount = 0;

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            DB_printf("INIT");
            //Candy Motor Initialization
            LATBCLR = (1 << 4) | (1 << 5);
            ANSELBCLR = (1 << 4) | (1 << 5);
            TRISBCLR = (1 << 4) | (1 << 5);

            //start motor not moving
            LATBCLR = (1 << 4) | (1 << 5);
        }
        break;

        case ES_JOY_MOVE:
        {
            if (ThisEvent.EventParam == 1) // motor direction 1
            {
                // LATBbits.LATB15 = 1;
                LATBCLR = (1 << 5);
                LATBSET = (1 << 4);
            }
            else if (ThisEvent.EventParam == 2) // Motor direction 2
            {
                LATBCLR = (1 << 4);
                LATBSET = (1 << 5);
            }
            else // stop motor
            {
                LATBCLR = (1 << 4) | (1 << 5);
            }
        }
        break;

        default:
            break;
    }

    return ReturnEvent;
}
