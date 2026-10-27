#ifndef NewService_H
#define NewService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitNewService(uint8_t Priority);
bool PostNewService(ES_Event_t ThisEvent);
ES_Event_t RunNewService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */


