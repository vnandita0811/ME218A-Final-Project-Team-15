/****************************************************************************
 Module
     main.c
 Description
     starter main() function for Events and Services Framework applications
 Notes

*****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"

#include "PIC32_SPI_HAL.h"  // Added: access SPI configuration functions

void main(void)
{
  ES_Return_t ErrorType = Success;

  _HW_PIC32Init(); // basic PIC hardware init

  // Configure SPI1 as the leader for the four MAX7219 LED modules.
  SPISetup_BasicConfig(SPI_SPI1);

  // Use leader mode and sample incoming data in the middle.
  SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);

  // Configure a 1000 ns bit period, corresponding to 1 MHz SPI.
  SPISetup_SetBitTime(SPI_SPI1, 1000);

  // Map the SPI slave-select output to RA0.
  SPISetup_MapSSOutput(SPI_SPI1, SPI_RPA0);

  // Map the SPI data-output signal to RA1.
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1);

  // Configure clock polarity and transfer edge.
  SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);
  SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE);

  // MAX7219 commands are transmitted as 16-bit words.
  SPISetup_SetXferWidth(SPI_SPI1, SPI_16BIT);

  // Enable the enhanced SPI hardware buffer.
  SPISetEnhancedBuffer(SPI_SPI1, true);

  // Enable SPI1 after completing configuration.
  SPISetup_EnableSPI(SPI_SPI1);

  // now initialize the Events and Services Framework and start it running
  ErrorType = ES_Initialize(ES_Timer_RATE_1mS);
  if (ErrorType == Success)
  {
    ErrorType = ES_Run();
  }
  //if we got to here, there was an error
  switch (ErrorType)
  {
    case FailedPost:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPost == ErrorType );
      //DB_printf("Failed on attempt to Post\n");
    }
    break;
    case FailedPointer:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPointer  == ErrorType );
//      DB_printf("Failed on NULL pointer\n");
    }
    break;
    case FailedInit:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedInit  == ErrorType );
//      DB_printf("Failed Initialization\n");
    }
    break;
    default:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedOther  == ErrorType );
//      DB_printf("Other Failure\n");
    }
    break;
  }
  for ( ; ;)
  {
    ;
  }
}

