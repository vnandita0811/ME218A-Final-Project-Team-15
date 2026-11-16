#ifndef GAME1_SCORING_H
#define GAME1_SCORING_H

#include <stdint.h>

void Game1Scoring_Init(void);
void Game1Scoring_CarrotCrossed(uint16_t timeMs);
void Game1Scoring_CloseWindow(void);
void Game1Scoring_LimitPressed(uint16_t timeMs);

#endif