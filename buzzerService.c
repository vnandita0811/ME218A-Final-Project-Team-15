
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/buzzerService.h"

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
bool InitBuzzerService ( uint8_t Priority )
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
bool PostBuzzerService( ES_Event_t ThisEvent )
{
    return ES_PostToService( MyPriority, ThisEvent);
}
//******************************************************************* */
ES_Event_t RunBuzzerService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;
    ReturnEvent.EventParam = 0;
    static int state = 0;
    
    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            // Configure RB11 as output
            LATBbits.LATB11 = 0;
            TRISBbits.TRISB11 = 0;

            // Configure Timer2 for 1 kHz, determines frequency of the PWM
            T2CON = 0;
            TMR2 = 0;
            T2CONbits.TCKPS = 0;
            PR2 = 19999;  // PBCLK = 20 MHz

            // Configure OC2 for 50% duty cycle PWM: determines how long it is in the HI state
            OC2CON = 0;
            OC2R = 10000;
            OC2RS = 10000;

            OC2CONbits.OCTSEL = 0;   // Timer2
            OC2CONbits.OCM = 0b110;  // PWM mode

            // Unlock PPS
            SYSKEY = 0x00000000;
            SYSKEY = 0xAA996655;
            SYSKEY = 0x556699AA;
            CFGCONbits.IOLOCK = 0;

            // Map OC2 to RB11
            RPB11R = 0b0101;

            // Lock PPS
            CFGCONbits.IOLOCK = 1;
            SYSKEY = 0x00000000;

            // Start Timer2
            T2CONbits.ON = 1;

            break;
        }

        case PLAY_TONE_1K:
        {
            OC2CONbits.ON = 0;
            PR2 = 19999;  // PBCLK = 20 MHz
            OC2R = 10000;
            OC2RS = 10000;
            TMR2 = 0;

            DB_printf("Play tone event: %d\n", ThisEvent.EventParam);
            OC2CONbits.ON = 1;  // Buzzer ON
            ES_Timer_InitTimer(BUZZER_TIMER, 250); // Start the buzzer timer for 0.25 second
        }
        break;
        case PLAY_TONE_2K:
        {
            OC2CONbits.ON = 0;
            PR2 = 9999;  // PBCLK = 20 MHz
            TMR2 = 0;
            OC2R = 5000;
            OC2RS = 5000;
            DB_printf("Play tone high event: %d\n", ThisEvent.EventParam);
            OC2CONbits.ON = 1;  // Buzzer ON
            ES_Timer_InitTimer(BUZZER_TIMER, 250); // Start the buzzer timer for 0.25 second
        }
        break;
        case PLAY_TONE_4K:
        {
            OC2CONbits.ON = 0;
            PR2 = 4999;  // PBCLK = 20 MHz
            TMR2 = 0;
            OC2R = 2500;
            OC2RS = 2500;
            DB_printf("Play tone 4 kHz event: %d\n", ThisEvent.EventParam);
            OC2CONbits.ON = 1;  // Buzzer ON
            ES_Timer_InitTimer(BUZZER_TIMER, 250); // Start the buzzer timer for 0.25 second
        }
        break;
        case ES_TIMEOUT:
        {
            if (ThisEvent.EventParam == BUZZER_TIMER)
            {
                OC2CONbits.ON = 0;  // Buzzer OFF
                LATBbits.LATB11 = 0;
            }

            else if (ThisEvent.EventParam == JoyPressTimer)
            {
                ES_Event_t NewEvent;
                NewEvent.EventType = PLAY_TONE_1K;
                NewEvent.EventParam = !PORTBbits.RB13;

                PostBuzzerService(NewEvent);
            }
        }
        break;


        default:
            break;
    }

    return ReturnEvent;
}