
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/RabbitMotorService.h"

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
bool InitRabbitMotorService ( uint8_t Priority )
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
bool PostRabbitMotorService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */
ES_Event_t RunRabbitMotorService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            DB_printf("%d\n", "INIT");
            TRISBbits.TRISB2 = 0;
            TRISBbits.TRISB3 = 0;

            LATBCLR = (1 << 2) | (1 << 3);
            ANSELBCLR = (1 << 2) | (1 << 3);
            TRISBCLR = (1 << 2) | (1 << 3);
            break;
        }

        case ES_JOY_MOVE:
        {
            if (ThisEvent.EventParam == 1) // motor direction 1
            {
                // LATBbits.LATB15 = 1;
                LATBCLR = (1 << 3);
                LATBSET = (1 << 2);
            }
            else if (ThisEvent.EventParam == 2) // Motor direction 2
            {
                LATBCLR = (1 << 2);
                LATBSET = (1 << 3);
            }
            else // stop motor
            {
                LATBCLR = (1 << 2) | (1 << 3);
            }
            break;
        }

        default:
            break;
    }

    return ReturnEvent;
}