
/****************************************************************************
 Module
   CarrotScrollService.h

 Description
   Header file for CarrotScrollService.
****************************************************************************/

#ifndef CARROT_SCROLL_SERVICE_H
#define CARROT_SCROLL_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Framework.h"

/* Public Functions */

bool InitCarrotScrollService(uint8_t Priority);

bool PostCarrotScrollService(ES_Event_t ThisEvent);

ES_Event_t RunCarrotScrollService(ES_Event_t ThisEvent);

#endif /* CARROT_SCROLL_SERVICE_H */
