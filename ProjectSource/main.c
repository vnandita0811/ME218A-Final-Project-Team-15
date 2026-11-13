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
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"


void main(void)
{
  ES_Return_t ErrorType = Success;

  _HW_PIC32Init(); // basic PIC hardware init
  // Your hardware initialization function calls go here

  // Initialize display and SPI
    SPI1CON = 0;
    SPI1CON2 = 0;
    TRISAbits.TRISA3 = 1; // Configure RA3 as input
    
    // LED output
    LATBbits.LATB4 = 0;    // Initially OFF
    TRISBbits.TRISB4 = 0;  // Configure as output

    //Buzzer output
    LATBbits.LATB11 = 0;
    TRISBbits.TRISB11 = 0;

    //Joystick Button Input
    TRISBbits.TRISB13 = 1;
    ANSELBbits.ANSB13 = 0;

    while (SPI1STATbits.SPIRBF)
    {
        volatile unsigned int dummy = SPI1BUF;
        (void)dummy;
    }

    SPISetup_BasicConfig(SPI_SPI1);
    SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID); // Set to 0
    SPISetup_SetBitTime(SPI_SPI1, 10000);
    SPISetup_MapSSOutput(SPI_SPI1, SPI_RPA0);
    SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1);
    SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI); // Set to 1
    SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE); // Set to 0
    SPISetup_SetXferWidth(SPI_SPI1, SPI_16BIT);
    SPISetEnhancedBuffer(SPI_SPI1, true);
    SPI1STATbits.SPIROV = 0;
    SPISetup_EnableSPI(SPI_SPI1);
  
    while(DM_TakeInitDisplayStep()==false) {}
  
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

