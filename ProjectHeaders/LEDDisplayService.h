/****************************************************************************

  Header file for template service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef LEDDisplayService_H
#define LEDDisplayService_H

typedef enum
{
    DISPLAY_WELCOME,//0
    DISPLAY_B_PRESSED,//1
    DISPLAY_C_PRESSED,//2
    DISPLAY_INACTIVITY,//3
    DISPLAY_GAME_TWO,//4
    DISPLAY_GAME_OVER,//5
    DISPLAY_GAME_ONE,
    DISPLAY_IDLE
} DisplayMessage_t; //these are defined event parameters enums, accessed by both GameFSM and this file


#include "ES_Types.h"

// Public Function Prototypes

// Initialize the LED service and save its service priority.
bool InitLEDDisplayService(uint8_t Priority);

// Post an event to the LED service's event queue.
bool PostLEDDisplayService(ES_Event_t ThisEvent);

// Process one event and perform one display-related action.
ES_Event_t RunLEDDisplayService(ES_Event_t ThisEvent);

#endif /* LEDDisplayService_H */