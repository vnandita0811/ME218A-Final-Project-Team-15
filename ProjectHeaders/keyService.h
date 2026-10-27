#ifndef CharacterService_H
#define CharacterService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitKeyService(uint8_t Priority);
bool PostKeyServive(ES_Event_t ThisEvent);
ES_Event_t RunKeyService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */


