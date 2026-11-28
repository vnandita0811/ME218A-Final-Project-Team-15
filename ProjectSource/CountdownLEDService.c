
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Framework.h"
#include "ES_Configure.h"
#include "CountdownLEDService.h"

#define FLASH_TIME 500
#define COUNTDOWN_INTERVAL 10000

static uint8_t MyPriority;
static uint8_t FlashesRemaining = 0;
static uint8_t TensRemaining = 6;
static bool LEDOn = false;
static bool CountdownActive = false;

bool InitCountdownLEDService(uint8_t Priority)
{
    MyPriority = Priority;

    ES_Event_t InitEvent = {LED_INIT, 0};
    return ES_PostToService(MyPriority, InitEvent);
}

bool PostCountdownLEDService(ES_Event_t ThisEvent)
{
    return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event_t RunCountdownLEDService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent = {ES_NO_EVENT, 0};

    switch (ThisEvent.EventType)
    {
        case LED_INIT:
        {
            TRISBbits.TRISB15 = 0;
            LATBbits.LATB15 = 0;

            CountdownActive = false;
            LEDOn = false;
            FlashesRemaining = 0;
        }
        break;

        case LED_START:
        {
            ES_Timer_StopTimer(CountdownLEDTimer);
            ES_Timer_StopTimer(LEDFlashTimer);

            CountdownActive = true;
            TensRemaining = 6;
            FlashesRemaining = 6;

            // First flash immediately
            LATBbits.LATB15 = 1;
            LEDOn = true;

            ES_Timer_InitTimer(LEDFlashTimer, FLASH_TIME);
            ES_Timer_InitTimer(CountdownLEDTimer,
                               COUNTDOWN_INTERVAL);
        }
        break;

        case LED_STOP:
        {
            CountdownActive = false;
            FlashesRemaining = 0;
            LEDOn = false;

            ES_Timer_StopTimer(CountdownLEDTimer);
            ES_Timer_StopTimer(LEDFlashTimer);

            LATBbits.LATB15 = 0;
        }
        break;

        case ES_TIMEOUT:
        {
            if (!CountdownActive)
                break;

            if (ThisEvent.EventParam == CountdownLEDTimer)
            {
                if (TensRemaining > 1)
                {
                    TensRemaining--;
                    FlashesRemaining = TensRemaining;

                    LATBbits.LATB15 = 1;
                    LEDOn = true;

                    ES_Timer_InitTimer(LEDFlashTimer,
                                       FLASH_TIME);

                    ES_Timer_InitTimer(CountdownLEDTimer,
                                       COUNTDOWN_INTERVAL);
                }
            }
            else if (ThisEvent.EventParam == LEDFlashTimer)
            {
                if (LEDOn)
                {
                    LATBbits.LATB15 = 0;
                    LEDOn = false;

                    FlashesRemaining--;

                    if (FlashesRemaining > 0)
                    {
                        ES_Timer_InitTimer(LEDFlashTimer,
                                           FLASH_TIME);
                    }
                }
                else if (FlashesRemaining > 0)
                {
                    LATBbits.LATB15 = 1;
                    LEDOn = true;

                    ES_Timer_InitTimer(LEDFlashTimer,
                                       FLASH_TIME);
                }
            }
        }
        break;
    }

    return ReturnEvent;
}
