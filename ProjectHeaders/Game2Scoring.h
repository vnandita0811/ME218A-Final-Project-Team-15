#ifndef GAME2_SCORING_H
#define GAME2_SCORING_H

#include <stdint.h>

void Game2Scoring_Init(void);
void Game2Scoring_CarrotCrossed(uint16_t timeMs);
void Game2Scoring_CloseWindow(void);
void Game2Scoring_LimitPressed(uint16_t timeMs);

#endif