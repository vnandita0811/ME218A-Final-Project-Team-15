#include "Game2Scoring.h"
#include "GameFSM.h"
#include "buzzerService.h"
#include "ES_Framework.h"
#include "dbprintf.h"
#include <stdbool.h>
#include <stdlib.h>  // abs()
#include <stdint.h>  

static bool ScoringWindowOpen = false;
static bool CarrotScored = false;
static uint8_t RecentColumn = 0;


void Game2Scoring_Init(void)
{
    ScoringWindowOpen = false;
    CarrotScored = false;
}

void Game2_CarrotUpdate(uint8_t column)
{
    RecentColumn = column;
}

// Called when carrot reaches shift 24
void Game2Scoring_OpenWindow(uint16_t timeMs)
{
    ScoringWindowOpen = true;
    CarrotScored = false;
    DB_printf("Scoring window OPEN\r\n");
}

// Called when carrot reaches shift 28
void Game2Scoring_CloseWindow(void)
{
    ScoringWindowOpen = false;
    DB_printf("Scoring window CLOSED\r\n");
}

// Called when player presses button
void Game2Scoring_ButtonPressed(int32_t EncoderCount)
{
    if (CarrotScored)
    {
    DB_printf("Button pressed but already scored. No action taken.\r\n");
    return;
    }

    int32_t physical_column = 56 - (EncoderCount / 264); //14785 -- 56 columns
    ES_Event_t ToneEvent;
    ToneEvent.EventParam = 0;
    //print encoderCount
    DB_printf("Encoder Count: %d, Physical Column: %d, Recent Column: %d\r\n", (int)EncoderCount, (int)physical_column, (int)RecentColumn);

    if (ScoringWindowOpen && !CarrotScored && abs(physical_column - RecentColumn)<=5)
    {
        IncrementGameScore();
        CarrotScored = true;

        ToneEvent.EventType = PLAY_TONE_2K;

        DB_printf("SUCCESS!\r\n");
    }
    else
    {
        ToneEvent.EventType = PLAY_TONE_1K;

        DB_printf("MISS!\r\n");
    }
    ToneEvent.EventParam = 0;
    PostBuzzerService(ToneEvent);
}