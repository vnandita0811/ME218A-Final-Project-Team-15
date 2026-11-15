/****************************************************************************
 Module
     DM_Display.c
 Description
     Source file for the Dot Matrix LED Hardware Abstraction Layer 
     used in ME218
 Notes
     This is the prototype. Students will re-create this functionality
 History
 When           Who     What/Why
 -------------- ---     --------
  10/03/21 12:32 jec    started coding
  2023-10-18    klg     Aligned DM_AddChar2DisplayBuffer
*****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"
#include "FontStuff.h"

static const uint8_t carrot[8] = {
        0b01001000,
        0b00111000,
        0b00010000,
        0b00111000,
        0b01111100,
        0b00111000,
        0b00010000,
        0b00010000
    };

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
  DM_TakeInitDisplayStep

  Description
  Initializes the MAX7219 8-module display performing 1 step for each call:
    First, bring put it in shutdown to disable all displays, return false
    Next fill the display RAM with Zeros to insure blanked, return false
    Then Disable Code B decoding for all digits, return false
    Then, enable scanning for all digits, return false
    The next setup step is to set the brightness to minimum, return false
    Copy our display buffer to the display, return false
    Finally, bring it out of shutdown and return true
****************************************************************************/
bool DM_TakeInitDisplayStep(void)
{
    static uint8_t rowIndex = 0;
    bool ReturnVal = false;

    switch (CurrentInitStep)
    {
        case DM_StepStartShutdown:
            sendCmd(DM_START_SHUTDOWN);
            CurrentInitStep = DM_StepFillBufferZeros;
            break;

        case DM_StepFillBufferZeros:
        {
            uint16_t zero = (uint16_t)(rowIndex + 1) << 8;
            sendCmd(zero);

            rowIndex++;

            if (rowIndex >= NUM_ROWS)
            {
                rowIndex = 0;
                DM_ClearDisplayBuffer();
                CurrentInitStep = DM_StepDisableCodeB;
            }
            break;
        }

        case DM_StepDisableCodeB:
            sendCmd(DM_DISABLE_CODEB);
            CurrentInitStep = DM_StepEnableScanAll;
            break;

        case DM_StepEnableScanAll:
            sendCmd(DM_ENABLE_SCAN);
            CurrentInitStep = DM_StepSetBrightness;
            break;

        case DM_StepSetBrightness:
            sendCmd(DM_SET_BRIGHT);
            CurrentInitStep = DM_StepCopyBuffer2Display;
            break;

        case DM_StepCopyBuffer2Display:
            if (DM_TakeDisplayUpdateStep())
            {
                CurrentInitStep = DM_StepEndShutdown;
            }
            break;

        case DM_StepEndShutdown:
            sendCmd(DM_END_SHUTDOWN);
            CurrentInitStep = DM_StepStartShutdown;
            ReturnVal = true;
            break;

        default:
            break;
    }

    return ReturnVal;
}

/****************************************************************************
 Function
  DM_TakeDisplayUpdateStep

 Description
  Copies the contents of the display buffer to the MAX7219 controllers 1 row
  per call.
****************************************************************************/
bool DM_TakeDisplayUpdateStep( void )
{
    bool ReturnVal = false;
    static int8_t WhichRow = 0;
    
    sendRow(WhichRow, DM_Display[WhichRow]);
    WhichRow++;
    if (WhichRow>=8)
    {
      ReturnVal = true; // show we are done
      WhichRow = 0; // set up for next update
    }
    return ReturnVal;
}


/****************************************************************************
 Function
  DM_ScrollDisplayBuffer
 Description
  Scrolls the contents of the display buffer by the indicated number of 
  columns. Makes use of the FullRow member to scroll all modules at once
****************************************************************************/
void DM_ScrollDisplayBuffer(uint8_t NumCols2Scroll)
{
    uint8_t WhichRow;
    if (NumCols2Scroll<64)
    {
      for(WhichRow=0; WhichRow<8; WhichRow++){
        DM_Display[WhichRow].FullRow <<= NumCols2Scroll;
      }
    }
    else
    {
      DM_ClearDisplayBuffer();
    }
}

/****************************************************************************
 Function
  DM_AddChar2DisplayBuffer

 Description
  Copies the bitmap data from the font file into the rows of the frame buffer
  at the right-most character position in the buffer  
****************************************************************************/
void DM_AddChar2DisplayBuffer(unsigned char Char2Display)
{
    uint8_t WhichRow;

    if (Char2Display == 'c')
    {

        for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
        {
            DM_Display[WhichRow].ByBytes[0] |= carrot[WhichRow];
        }
    }
    else
    {
        for (WhichRow = 0; WhichRow < NUM_ROWS_IN_FONT; WhichRow++)
        {
            DM_Display[WhichRow].ByBytes[0] |=
            getFontLine(Char2Display, WhichRow);
        }
    }
}

/****************************************************************************
 Function
  DM_ClearDisplayBuffer

 Description
  Clears the contents of the display buffer by filling it with zeros.
****************************************************************************/
void DM_ClearDisplayBuffer( void )
{
  uint8_t rowIndex;
  for (rowIndex =0; rowIndex<8; rowIndex++) 
  {
    DM_Display[rowIndex].FullRow = 0ULL;
  }
}

/****************************************************************************
 Function
  DM_PutDataIntoBufferRow

 Description
  Copies the raw data from the Data2Insert parameter into the specified row 
  of the frame buffer 
****************************************************************************/
bool DM_PutDataIntoBufferRow( uint64_t Data2Insert, uint8_t WhichRow)
{
  bool ReturnVal = false;
  if(WhichRow < NUM_ROWS)
  {
    DM_Display[WhichRow].FullRow = Data2Insert;
    ReturnVal = true;
  }
  return ReturnVal;
}

/****************************************************************************
 Function
  DM_QueryRowData

 Description
  copies the contents of the specified row of the frame buffer into the
 location pointed to by pReturnValue
****************************************************************************/
bool DM_QueryRowData( uint8_t RowToQuery, uint64_t * pReturnValue)
{
  bool ReturnVal = false;
  if(RowToQuery <8 && pReturnValue != NULL)
  {
    *pReturnValue  = DM_Display[RowToQuery].FullRow;
    ReturnVal = true;
  }
  return ReturnVal;
}


//*********************************
// private functions
//*********************************

/****************************************************************************
 Function
 sendCmd

 Description
  Send a single command to all 8 modules and waits for the SS to rise to
  indicate completion.
****************************************************************************/
static void sendCmd( uint16_t Cmd2Send )
{
    uint8_t index;
    for (index = 0; index <= (NumModules-2); index++)
    {
        SPIOperate_SPI1_Send16( Cmd2Send );
    }
    SPIOperate_SPI1_Send16Wait(  Cmd2Send );
}

/****************************************************************************
 Function
 sendRow

 Description
  Sends a row of data to the 8-module cluster. Translates from the logical
 row number to the MAX7219 row numbers (mirrors)
****************************************************************************/
static void sendRow( uint8_t RowNum, DM_Row_t RowData )
{
     uint8_t index;
    // The rows on the display are mirrored relative to the rows in the memory
    RowNum = NUM_ROWS - (RowNum+1); // this will swap them top to bottom
    // loop through, sending the first 3 values as fast as possible
    for (index = 0; index <= (NumModules-2); index++)
    {
        SPIOperate_SPI1_Send16( ((((uint16_t)RowNum+1)<<8) | 
                              BitReverseTable256[(RowData.ByBytes[index])]));
    }
    // then send the final byte and wait for the SS line to rise
    SPIOperate_SPI1_Send16Wait( 
                          ((((uint16_t)RowNum+1)<<8) | 
                              BitReverseTable256[(RowData.ByBytes[index])]));
}

/****************************************************************************
 Function
 displayRandomCarrot

 Description
Displays a carrot at a specified column position on the LED matrix
****************************************************************************/

void displayRandomCarrot(uint8_t Column)
{
    for (uint8_t row = 0; row < NUM_ROWS; row++)
    {
        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (carrot[row] & (1 << bit))
            {
                int pos = (int)Column - 4 + bit;

                // Draw within 8 modules 
                if (pos >= 0 && pos < 64)
                {
                    uint8_t module = pos / 8;
                    uint8_t offset = pos % 8;

                    DM_Display[row].ByBytes[module] |= (1 << offset);
                }
            }
        }
    }
}

