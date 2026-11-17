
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
#include <sys/attribs.h>
#include <stdint.h>
#include "GameFSM.h"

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
//Encoder variables
static volatile int32_t encoderCount = 0;
static uint8_t previousEncoderState = 0;
static bool IsHoming = false;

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
static void UpdateEncoderPosition(void)
{
    uint8_t encoderA = PORTBbits.RB9;
    uint8_t encoderB = PORTBbits.RB8;
    uint8_t currentState = (encoderA << 1) | encoderB;

    // Combine previous and current states
    uint8_t transition = (previousEncoderState << 2) | currentState;

    switch (transition)
    {
        // Direction 1
        case 0b0010:  // 00 -> 10
        case 0b1011:  // 10 -> 11
        case 0b1101:  // 11 -> 01
        case 0b0100:  // 01 -> 00
            encoderCount++;
            break;

        // Direction 2
        case 0b0001:  // 00 -> 01
        case 0b0111:  // 01 -> 11
        case 0b1110:  // 11 -> 10
        case 0b1000:  // 10 -> 00
            encoderCount--;
            break;

        default:
            break;
    }
    previousEncoderState = currentState;
}
int32_t GetRabbitPosition(void)
{
    return encoderCount;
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
    static uint32_t joyMoveCount = 0;
    static bool LeftEdge = 0;
    static bool RightEdge = 0;

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            DB_printf("INIT");
            //Rabbit Motor Initialization
            LATBCLR = (1 << 2) | (1 << 3);
            ANSELBCLR = (1 << 2) | (1 << 3);
            TRISBCLR = (1 << 2) | (1 << 3);

            //Rabbit Motor Encoder Initialization
            ANSELBCLR = (1 << 8) | (1 << 9); 
            TRISBSET = (1 << 8) | (1 << 9);
            IEC1CLR = _IEC1_CNBIE_MASK;
            CNENBSET = (1 << 8) | (1 << 9);
            CNCONBSET = (1 << 15);

            uint32_t portState = PORTB;
            uint8_t encoderA = (portState >> 9) & 1;
            uint8_t encoderB = (portState >> 8) & 1;
            previousEncoderState = (encoderA << 1) | encoderB;
            encoderCount = 0;

            //Encoder interrupt setup
            IPC8bits.CNIP = 4;
            IPC8bits.CNIS = 0;
            IFS1CLR = _IFS1_CNBIF_MASK;
            IEC1SET = _IEC1_CNBIE_MASK;
            break;
        }

        case ES_LIMIT_LEFT:
        {
            LeftEdge = true;

            // Stop motor if moving left
            if (LATBbits.LATB2 == 1)
            {
                LATBCLR = (1 << 2) | (1 << 3);
            }

            // Reset encoder
            IEC1CLR = _IEC1_CNBIE_MASK;
            encoderCount = 0;
            IEC1SET = _IEC1_CNBIE_MASK;

            IsHoming = false;

            DB_printf("Left limit pressed. Encoder reset.\r\n");

            break;
        }

        case ES_LIMIT_LEFT_OFF:
        {
            LeftEdge = 0;
        }break;

        case ES_LIMIT_RIGHT:
        {
            RightEdge = 1;
            // Stop motor if currently moving right
            if (LATBbits.LATB3 == 1)
            {
                LATBCLR = (1 << 2) | (1 << 3);
            }

            DB_printf("Right limit pressed.\r\n");
            break;
        }

        case ES_LIMIT_RIGHT_OFF:
        {
            RightEdge = 0;
        }
        break;

        case ES_JOY_MOVE:
        {
            if (IsHoming)
            {
                break;
            }
            if (ThisEvent.EventParam == 1 && !LeftEdge) // motor direction 1
            {
                // LATBbits.LATB15 = 1;
                LATBCLR = (1 << 3);
                LATBSET = (1 << 2);
            }
            else if (ThisEvent.EventParam == 2 && !RightEdge) // Motor direction 2
            {
                LATBCLR = (1 << 2);
                LATBSET = (1 << 3);
            }
            else // stop motor
            {
                LATBCLR = (1 << 2) | (1 << 3);
            }
            joyMoveCount++;
            if (joyMoveCount >= 10)
            {
                DB_printf("Encoder Count: %d\r\n", (int)GetRabbitPosition());
                joyMoveCount = 0;
            }
            break;
        }

        case ES_START_HOMING:
        {
            // Stop motor before starting homing
            LATBCLR = (1 << 2) | (1 << 3);

            IsHoming = true;

            // Check whether the left limit switch is already pressed
            if (PORTBbits.RB10 == 0)
            {
                // Already at home: reset encoder safely
                IEC1CLR = _IEC1_CNBIE_MASK;
                encoderCount = 0;
                IEC1SET = _IEC1_CNBIE_MASK;

                LeftEdge = true;
                IsHoming = false;

                DB_printf("Rabbit already at home\r\n");
            }
            else
            {
                // Move motor left toward the home switch
                LeftEdge = false;

                LATBCLR = (1 << 3);
                LATBSET = (1 << 2);

                DB_printf("Rabbit homing started\r\n");
            }

            break;
        }

        default:
            break;
    }

    return ReturnEvent;
}

void __ISR(34, IPL4SOFT)
RabbitEncoderISR(void)
{
    UpdateEncoderPosition();
    IFS1CLR = _IFS1_CNBIF_MASK;
}