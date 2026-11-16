#include "Game1Scoring.h"
#include "GameFSM.h"
#include "buzzerService.h"
#include "ES_Framework.h"
#include "dbprintf.h"
#include <stdbool.h>

static bool ScoringWindowOpen = false;
static bool CarrotScored = false;

void Game1Scoring_Init(void)
{
    ScoringWindowOpen = false;
    CarrotScored = false;
}

// Called when carrot reaches shift 24
void Game1Scoring_CarrotCrossed(uint16_t timeMs)
{
    ScoringWindowOpen = true;
    CarrotScored = false;
    DB_printf("Scoring window OPEN\r\n");
}

// Called when carrot reaches shift 28
void Game1Scoring_CloseWindow(void)
{
    ScoringWindowOpen = false;
    DB_printf("Scoring window CLOSED\r\n");
}

// Called when player presses limit switch
void Game1Scoring_LimitPressed(uint16_t timeMs)
{
    ES_Event_t ToneEvent;
    ToneEvent.EventParam = 0;

    if (ScoringWindowOpen && !CarrotScored)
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