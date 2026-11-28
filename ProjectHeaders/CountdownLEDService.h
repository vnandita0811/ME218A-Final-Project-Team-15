
#ifndef CountdownLEDService_H
#define CountdownLEDService_H

#include <stdint.h>
#include <stdbool.h>
#include "ES_Events.h"

bool InitCountdownLEDService(uint8_t Priority);
bool PostCountdownLEDService(ES_Event_t ThisEvent);
ES_Event_t RunCountdownLEDService(ES_Event_t ThisEvent);

#endif
