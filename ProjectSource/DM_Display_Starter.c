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

/*----------------------------- Module Variables -----------------------------*/
// Modules 0-6 are the 56-column game region; module 7 is the score.
#define SCORE_MASK 0xFF00000000000000ULL
#define CARROT_MASK 0x00FFFFFFFFFFFFFFULL
#define CARROT_WIDTH 56
#define SCORE_MODULE 7

// bit position of the carrot's vertical centerline.
#define CARROT_CENTER_BIT 4 //starting bit position when carrot is first inserted

// continuous tracking of vertical centerline position
static int8_t CarrotCenterColumn = -1; // -1 indicates that no centerline is currently being tracked.

static uint64_t CarrotBuffer[NUM_ROWS]; //for carrot control
static uint64_t StaticLineBuffer[NUM_ROWS]; //for cut line control
static DM_Row_t DM_Display[NUM_ROWS]; //combines carrot & cut line + score update into the final bit pattern sent to display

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
/*------------------------------ Module Functions ------------------------------*/

static void sendCmd( uint16_t Cmd2Send );
static void sendRow( uint8_t RowNum, DM_Row_t RowData );
static void DM_CombineBuffers(uint8_t WhichRow); // added this combine buffer function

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

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
    {
        // Preserve module 7 (score).
        uint64_t ScoreRegion =
            DM_Display[WhichRow].FullRow & SCORE_MASK;

        // Scroll only modules 0-6.
        uint64_t GameRegion =
            DM_Display[WhichRow].FullRow & CARROT_MASK;

        if (NumCols2Scroll < CARROT_WIDTH)
        {
            GameRegion =
                (GameRegion << NumCols2Scroll) & CARROT_MASK;
        }
        else
        {
            GameRegion = 0;
        }

        // Restore score without shifting it.
        DM_Display[WhichRow].FullRow =
            ScoreRegion | GameRegion;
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
  DM_AddCarrotToDisplayBuffer

 Description
  Inserts an 8x8 carrot bitmap into module 0.
  Does not modify modules 1,2,3,4,5,6,7
****************************************************************************/

void DM_AddCarrotToDisplayBuffer(void)
{
  uint8_t WhichRow;
  // Insert one row of the carrot into each display row.
  for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
  {
    // Store the new carrot in its own buffer.
    CarrotBuffer[WhichRow] = carrot[WhichRow];

    // Combine carrot, static line, and score.
    DM_CombineBuffers(WhichRow);
  }

  // Set the horizontal bit position of the vertical centerline.
  CarrotCenterColumn = CARROT_CENTER_BIT;
}

/****************************************************************************
 Function
  DM_ScrollCarrotBuffer

 Description
  Scrolls the carrot region (modules 0-6) only.
  Preserves module 7, which contains the score.
****************************************************************************/

//ensures teh carrot scrolls independently of the static line and score
void DM_ScrollCarrotBuffer(uint8_t NumCols2Scroll)
{
    uint8_t WhichRow;

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
    {
        if (NumCols2Scroll >= CARROT_WIDTH) // beyond the screen
        {
            CarrotBuffer[WhichRow] = 0; //do nothing
        }
        else
        {
            CarrotBuffer[WhichRow] <<= NumCols2Scroll; // Scroll only the carrot buffer.

            // Remove pixels that move beyond module 6.
            CarrotBuffer[WhichRow] &= CARROT_MASK;
        }

        // Recombine the carrot, static line, and score.
        DM_CombineBuffers(WhichRow);
    }

    // Update the carrot centerline position.
    if (CarrotCenterColumn >= 0) //check if a carrot is inserted (=-1 if not)
    {
        int16_t NewPosition =
            CarrotCenterColumn + NumCols2Scroll; //update position

        if (NewPosition < CARROT_WIDTH) //check if the new position is within the display
        {
            CarrotCenterColumn = (int8_t)NewPosition; //formally set center column position
        }
        else
        {
            // Centerline has moved beyond bit 55.
            CarrotCenterColumn = -1; //indicate no carrot is on screen
        }
    }
}

/****************************************************************************
 Function
  DM_AddStaticLine

 Description
  Add vertical line at specified column location
****************************************************************************/
void DM_AddStaticLine(uint8_t Column) //column input is where to add this vertical line
{
    uint8_t WhichRow;
    uint64_t LineMask;

    if (Column >= CARROT_WIDTH) // Check if the column is outside the display width
    {
        return;
    }

    LineMask = ((uint64_t)1 << Column); // create a mask that start with all 32 bit = 0
    // shift 1 by # of column, so every bit but that column = 0

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++) //loop through all rows to add the vertical line
    {
        StaticLineBuffer[WhichRow] = LineMask;

        DM_CombineBuffers(WhichRow);
    }
}

/****************************************************************************
 Function
 DM_GetCarrotCenterColumn(

 Description
  Return CarrotCenterColumn, which is the bit position of the carrot's vertical centerline.
****************************************************************************/
int8_t DM_GetCarrotCenterColumn(void)
{
    return CarrotCenterColumn;
}

/****************************************************************************
 Function
  DM_SetScore

 Description
  Displays the score (0-9) in module 7.
  Uses the existing FontStuff character library.
  Modules 0-6 are not modified.
****************************************************************************/


void DM_SetScore(uint16_t Score)
{
    // Display the last two digits (00-99).
    Score = Score % 100;

    uint8_t Tens = Score / 10;
    uint8_t Ones = Score % 10;

    // Compact 3x5 font, one byte per row.
    // Only the lower 3 bits are used.
    static const uint8_t SmallDigits[10][5] = {
        {7, 5, 5, 5, 7}, // 0
        {2, 6, 2, 2, 7}, // 1
        {7, 1, 7, 4, 7}, // 2
        {7, 1, 7, 1, 7}, // 3
        {5, 5, 7, 1, 1}, // 4
        {7, 4, 7, 1, 7}, // 5
        {7, 4, 7, 5, 7}, // 6
        {7, 1, 1, 1, 1}, // 7
        {7, 5, 7, 5, 7}, // 8
        {7, 5, 7, 1, 7}  // 9
    };

    for (uint8_t Row = 0; Row < NUM_ROWS; Row++)
    {
        uint8_t ScoreRow = 0;

        if (Row < 5)
        {
            // Tens digit: bits 4-6
            // Ones digit: bits 0-2
            ScoreRow =
                (SmallDigits[Tens][Row] << 4) |
                 SmallDigits[Ones][Row];
        }

        // Modify only module 7.
        DM_Display[Row].ByBytes[SCORE_MODULE] = ScoreRow;
    }
}


//function for clearing carrot and static line while preserving score
void DM_ClearGameDisplay(void)
{
    uint8_t WhichRow;

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
    {
        // Clear carrot buffer.
        CarrotBuffer[WhichRow] = 0;

        // Clear static vertical line buffer.
        StaticLineBuffer[WhichRow] = 0;

        // Recombine buffers.
        // Score must be preserved by DM_CombineBuffers().
        DM_CombineBuffers(WhichRow);
    }
    CarrotCenterColumn = -1;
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
    CarrotBuffer[rowIndex] = 0ULL;
    StaticLineBuffer[rowIndex] = 0ULL;
  }
  CarrotCenterColumn = -1;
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
    uint8_t WhichRow;

    // Carrot occupies 8 columns, with its center at offset 4.
    // Valid center positions: 4 through 52.
    if ((Column < 4) || (Column > 52))
    {
        return;
    }

    // Calculate the starting column of the carrot.
    uint8_t StartColumn = Column - 4;

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
    {
        // Place the carrot bitmap at the requested position.
        CarrotBuffer[WhichRow] =
            ((uint64_t)carrot[WhichRow] << StartColumn) &
            0x00FFFFFFFFFFFFFFULL;

        // Combine carrot and score without overwriting module 7.
        DM_CombineBuffers(WhichRow);
    }

    // Update carrot center position for game logic.
    CarrotCenterColumn = Column;
}

static void DM_CombineBuffers(uint8_t WhichRow)
{
    uint64_t ScoreRegion = DM_Display[WhichRow].FullRow & SCORE_MASK;
    DM_Display[WhichRow].FullRow =
        (CarrotBuffer[WhichRow] & CARROT_MASK) |
        (StaticLineBuffer[WhichRow] & CARROT_MASK) |
        ScoreRegion;
}
