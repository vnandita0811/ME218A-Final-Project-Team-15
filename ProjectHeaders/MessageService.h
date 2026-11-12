/****************************************************************************

  Header file for template service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef MessageService_H
#define MessageService_H

#include "ES_Types.h"

// Public Function Prototypes

// Initialize MessageService and remember its priority.
bool InitMessageService(uint8_t Priority);

// Post an event into MessageService's queue.
bool PostMessageService(ES_Event_t ThisEvent);

// Process timer and initialization events.
ES_Event_t RunMessageService(ES_Event_t ThisEvent);

#endif /* MessageService_H */