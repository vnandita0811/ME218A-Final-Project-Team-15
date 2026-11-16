/****************************************************************************

  Header file for template Flat Sate Machine
  based on the Gen2 Events and Services Framework

 ****************************************************************************/

#ifndef GameFSM_H
#define GameFSM_H

// Event Definitions
#include "ES_Configure.h"
#include "ES_Types.h"
#include "ES_Events.h"  // Defines ES_Event_t

// typedefs for the states
// State definitions for use with the query function
typedef enum
{
  Idle, GameOne, GameTwo
}GameState_t;

// Public Function Prototypes

bool InitGameFSM(uint8_t Priority);
bool PostGameFSM(ES_Event_t ThisEvent);
ES_Event_t RunGameFSM(ES_Event_t ThisEvent);
GameState_t QueryGameFSM(void);
void IncrementGameScore(void);
uint16_t GetGameScore(void);

#endif /* GameFSM_H */