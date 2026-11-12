#ifndef RabbitMotorService_H
#define RabbitMotorService_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitRabbitMotorService(uint8_t Priority);
bool PostRabbitMotorService(ES_Event_t ThisEvent);
ES_Event_t RunRabbitMotorService(ES_Event_t ThisEvent);
int32_t GetRabbitPosition(void);

#endif /* RabbitMotorService_H */


