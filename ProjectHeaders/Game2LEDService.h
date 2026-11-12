#ifndef Game2LEDService_H
#define Game2LEDService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitGame2LEDService(uint8_t Priority);
bool PostGame2LEDService(ES_Event_t ThisEvent);
ES_Event_t RunGame2LEDService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */


