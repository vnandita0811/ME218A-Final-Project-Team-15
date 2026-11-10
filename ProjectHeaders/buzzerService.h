#ifndef BuzzerService_H
#define BuzzerService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitBuzzerService(uint8_t Priority);
bool PostBuzzerService(ES_Event_t ThisEvent);
ES_Event_t RunBuzzerService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */


