#ifndef CharacterService_H
#define CharacterService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitCharacterService(uint8_t Priority);
bool PostCharacterService(ES_Event_t ThisEvent);
ES_Event_t RunCharacterService(ES_Event_t ThisEvent);

#endif /* CharacterService_H */