#ifndef CandyMotorService_H
#define CandyMotorService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitCandyMotorService(uint8_t Priority);
bool PostCandyMotorService(ES_Event_t ThisEvent);
ES_Event_t RunCandyMotorService(ES_Event_t ThisEvent);

#endif /* CandyMotorService_H */