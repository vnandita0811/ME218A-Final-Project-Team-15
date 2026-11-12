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

/*----------------------------- Module Defines ----------------------------*/
#define NumModules 4
#define NUM_ROWS   8
#define NUM_ROWS_IN_FONT 5
#define DM_START_SHUTDOWN 0x0C00
#define DM_END_SHUTDOWN   0x0C01
#define DM_DISABLE_CODEB  0x0900
#define DM_ENABLE_SCAN    0x0B07
#define DM_SET_BRIGHT     0x0A00

// Modules 1-3 occupy the lower 24 bits.
#define CARROT_MASK 0x00FFFFFFUL // only enables the lower 24 bits for carrot display (exclude module 4) 

// Module 4 occupies the upper 8 bits.
#define SCORE_MASK  0xFF000000UL // only enables the upper 8 bits for score display (exclude modules 1-3)

#define CARROT_WIDTH 24
#define SCORE_MODULE 3

// bit position of the carrot's vertical centerline.
#define CARROT_CENTER_BIT 4 //starting bit position when carrot is first inserted

// continuous tracking of vertical centerline position
static int8_t CarrotCenterColumn = -1; // -1 indicates that no centerline is currently being tracked.

/*------------------------------ Module Types -----------------------------*/
// this union definition assumes that the display is made up of 4 modules
// 4 modules x 8 bits/module = 32 bits total
// this union allows us to easily scroll the whole buffer, using the uint32_t
// while picking out the individual bytes to send them to the controllers
typedef union{
    uint32_t FullRow;
    uint8_t ByBytes[NumModules];
}DM_Row_t;

typedef enum { DM_StepStartShutdown = 0, DM_StepFillBufferZeros, 
               DM_StepDisableCodeB, DM_StepEnableScanAll, DM_StepSetBrighness,
               DM_StepCopyBuffer2Display, DM_StepEndShutdown
}InitStep_t;

/*---------------------------- Module Functions ---------------------------*/
static void sendCmd( uint16_t Cmd2Send );
static void sendRow( uint8_t RowNum, DM_Row_t RowData );
static void DM_CombineBuffers(uint8_t WhichRow); // added this combine buffer function

/*---------------------------- Module Variables ---------------------------*/
// We make the display buffer from an array of these unions, one for each 
// row in the display

//use 3 buffer approach to keep features separate, or else scrolling one would affect the other
static uint32_t CarrotBuffer[NUM_ROWS]; //for carrot control
static uint32_t StaticLineBuffer[NUM_ROWS]; //for cut line control
static DM_Row_t DM_Display[NUM_ROWS]; //combines carrot & cut line + score update into the final bit pattern sent to display

// this is the state variable for tracking init steps
static InitStep_t CurrentInitStep =  DM_StepStartShutdown;

// In order to keep up with the display at 10MHz, the bit reverse operation
// must be as fast as possible, hence the look-up table approach is the only
// solution that will work with the SPI at 10MHz
// This bit reversal table comes from
// https://stackoverflow.com/questions/746171/efficient-algorithm-for-bit-reversal-from-msb-lsb-to-lsb-msb-in-c
// usage: BitReversedValue = BitReverseTable256[OriginalByteValue];
//
static const uint8_t BitReverseTable256[] = 
{
  0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0, 0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0, 
  0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8, 0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8, 
  0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4, 0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4, 
  0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC, 0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC, 
  0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2, 0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2, 
  0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA, 0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
  0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6, 0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6, 
  0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE, 0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
  0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1, 0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
  0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9, 0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9, 
  0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5, 0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
  0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED, 0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
  0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3, 0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3, 
  0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB, 0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
  0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7, 0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7, 
  0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF, 0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF
};


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
  DM_TakeInitDisplayStep

  Description
  Initializes the MAX7219 4-module display performing 1 step for each call:
    First, bring put it in shutdown to disable all displays, return false
    Next fill the display RAM with Zeros to insure blanked, return false
    Then Disable Code B decoding for all digits, return false
    Then, enable scanning for all digits, return false
    The next setup step is to set the brightness to minimum, return false
    Copy our display buffer to the display, return false
    Finally, bring it out of shutdown and return true
****************************************************************************/
bool DM_TakeInitDisplayStep( void )
{
    // Remember a row index between calls (declared static in the starter).
    static uint8_t rowIndex = 0;
    // Assume this initialization call is not the final step unless the last case sets true.
    bool ReturnVal = false;
    
    // Execute only the initialization operation selected by the saved state.
    switch (CurrentInitStep)
    {
    case DM_StepStartShutdown:
      // First, bring put it in shutdown to disable all displays
      // Send register 0x0C with data 0 to all four MAX7219s, blanking their outputs.
      sendCmd(DM_START_SHUTDOWN); // Disable all four MAX7219 displays before configuration
      // move on to next step
      CurrentInitStep++; // Advance to buffer clearing on the next call
      break;
      
    case DM_StepFillBufferZeros:
      // fill the buffer with Zeros
      // Clear the local 8-row by 32-column bitmap in memory; no LEDs are updated yet.
      DM_ClearDisplayBuffer(); // Set all eight 32-bit buffered rows to zero
      // move on to next step
      CurrentInitStep++; // Advance to disabling Code B decoding
      break;
      
    case DM_StepDisableCodeB:
      // Next Disable Code B decoding for all digits
      // Write 0x0900 so MAX7219 treats each bit as one LED rather than decoding a digit.
      sendCmd(DM_DISABLE_CODEB); // Interpret data bits directly as LED on/off states
      // move on to next step
      CurrentInitStep++; // Advance to setting the scan limit
      break;

    case DM_StepEnableScanAll:
      // Then, enable scanning for all digits
      // Write 0x0B07 so the controller scans digit registers 0 through 7.
      sendCmd(DM_ENABLE_SCAN); // Allow all eight digit/row registers to be displayed
      // move on to next step
      CurrentInitStep++; // Advance to brightness configuration
      break;

    case DM_StepSetBrighness:
      // The next setup step is to set the brightness to minimum
      // Write 0x0A00, selecting the minimum intensity register setting.
      sendCmd(DM_SET_BRIGHT); // Configure the lowest MAX7219 intensity level
      // move on to next step
      CurrentInitStep++; // Advance to copying the buffer into display memory
      break;

    case DM_StepCopyBuffer2Display: // copy our display buffer to the display
      // Copy a single buffer row to the modules; repeat this init state until all 8 rows are copied.
      if (true == DM_TakeDisplayUpdateStep())
      {
        // Advance only after DM_TakeDisplayUpdateStep reports its eighth row complete.
        CurrentInitStep++; // move on to next step
      }
      else
      {}
      break;
      
    case DM_StepEndShutdown:  
      // Finally, bring it out of shutdown
      // Write 0x0C01 so the MAX7219 begins displaying its stored rows.
      sendCmd(DM_END_SHUTDOWN); // Enable the initialized displays
      // prepare for a re-init
      // Reset the state machine to the first step so initialization can be repeated.
      CurrentInitStep = DM_StepStartShutdown; // Next initialization begins at shutdown
      // let the caller know that we are done
      // Return true only after the final shutdown-release command has been sent.
      ReturnVal = true; // Signal that all initialization steps are complete
      break;
      
    default:
      break;
    }
    
    // Tell the caller whether this invocation finished the full initialization.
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
    bool ReturnVal = false; //default to not yet updated
    static int8_t WhichRow = 0; //start update at row 0
    
    // Read the selected 32-bit logical row and send its four bytes to the four modules.
    sendRow(WhichRow, DM_Display[WhichRow]);

    // After sending row 0, prepare row 1; continue sequentially up to row 7.
    WhichRow++; //updates one row every time this function is called

    // NUM_ROWS equals 8: if the index is now 8, rows 0 through 7 have all been sent.
    if (WhichRow >= NUM_ROWS) // True after the eighth row has been sent
    {
      ReturnVal = true; // Indicate that one complete eight-row display refresh has finished.
      WhichRow = 0; // Restart at the first logical row for the next series of eight calls.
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
void DM_ScrollDisplayBuffer( uint8_t NumCols2Scroll)
{
    uint8_t WhichRow;
    // Treat each row as one 32-bit pattern spanning all four 8-column modules.

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++) // Scroll every row
    {
        // The entire row becomes blank if it is shifted by the full 32-column width or more.
        if (NumCols2Scroll >= 32) // A shift of 32 or more discards all pixels
        {
            // Set every bit in this row to zero: no lit pixels remain in the buffer.
            DM_Display[WhichRow].FullRow = 0;
        }
        else
        {
            // Shift bits toward more significant bit positions; discarded bits leave the display.
            DM_Display[WhichRow].FullRow <<= NumCols2Scroll; // Shift all bits in that row to left by scroll #
        }
    }
}

/****************************************************************************
 Function
  DM_AddChar2DisplayBuffer

 Description
  Copies the bitmap data from the font file into the rows of the frame buffer
  at the right-most character position in the buffer  
****************************************************************************/
void DM_AddChar2DisplayBuffer( unsigned char Char2Display)
{
    uint8_t WhichRow;
  
    // Each character has five font rows; insert one row of the glyph per iteration.
    for (WhichRow = 0; WhichRow < NUM_ROWS_IN_FONT; WhichRow++) // Read each of the five font rows
    {
        // getFontLine function supplies the glyph bits for this row
        // Bit-wise OR sets the light for this font on without changing the existing light. 
        // Shouldnt be overlaps since existing chars are shifted before this function is called
        DM_Display[WhichRow].ByBytes[0]  |= getFontLine(Char2Display, WhichRow);
    }
    
}
/***************************Carrot Chaos specific display functions***********************************/


/****************************************************************************
 Function
  DM_AddCarrotToDisplayBuffer

 Description
  Inserts an 8x8 carrot bitmap into module 1.
  Does not modify modules 2, 3, or 4.
****************************************************************************/

void DM_AddCarrotToDisplayBuffer(void)
{
  uint8_t WhichRow;

  // Predefined 8x8 carrot bitmap.
  static const uint8_t CarrotBitmap[NUM_ROWS] =
  {
    0b01001000,
    0b00111000,
    0b00010000,
    0b00111000,
    0b01111100,
    0b00111000,
    0b00010000,
    0b00010000
  };

  // Insert one row of the carrot into each display row.
  for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
  {
    // Store the new carrot in its own buffer.
    CarrotBuffer[WhichRow] = CarrotBitmap[WhichRow];

    // Combine carrot, static line, and score.
    DM_CombineBuffers(WhichRow);
  }

  // Set the hroizontal bit position of the vertical centerline.
  CarrotCenterColumn = CARROT_CENTER_BIT;

}


/****************************************************************************
 Function
  DM_ScrollCarrotBuffer

 Description
  Scrolls the carrot region (modules 1-3) only.
  Preserves module 4, which contains the score.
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

            // Remove pixels that move beyond module 3.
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
            // Centerline has moved beyond bit 23.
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
    uint32_t LineMask;

    if (Column >= CARROT_WIDTH) // Check if the column is outside the display width
    {
        return;
    }

    LineMask = ((uint32_t)1 << Column); // create a mask that start with all 32 bit = 0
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
  Displays the score (0-9) in module 4.
  Uses the existing FontStuff character library.
  Modules 1-3 are not modified.
****************************************************************************/

void DM_SetScore(uint16_t Score)
{
    uint8_t WhichRow;

    // Only one digit can be displayed using the existing font.
    Score = Score % 10;

    // Update the 8 rows of module 4 only.
    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++)
    {
        if (WhichRow < NUM_ROWS_IN_FONT)
        {
            // Convert numerical score to ASCII character.
            DM_Display[WhichRow].ByBytes[3] =
                getFontLine('0' + Score, WhichRow);
        }
        else
        {
            // Clear the unused rows in module 4.
            DM_Display[WhichRow].ByBytes[3] = 0;
        }
    }
}



//function for welcome message
void DM_DisplayWelcome(void)
{
    // Clear the entire display buffer.
    DM_ClearDisplayBuffer();

    // Insert welcome message.
    DM_AddChar2DisplayBuffer('H');
    DM_ScrollDisplayBuffer(6);

    DM_AddChar2DisplayBuffer('E');
    DM_ScrollDisplayBuffer(6);

    DM_AddChar2DisplayBuffer('L');
    DM_ScrollDisplayBuffer(6);

    DM_AddChar2DisplayBuffer('L');
    DM_ScrollDisplayBuffer(6);

    DM_AddChar2DisplayBuffer('O');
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
}

/****************************************************************************
 Function
  DM_ClearDisplayBuffer

 Description
  Clears the contents of the display buffer by filling it with zeros.
****************************************************************************/
void DM_ClearDisplayBuffer( void )
{
 uint8_t WhichRow;

    for (WhichRow = 0; WhichRow < NUM_ROWS; WhichRow++) //clear all buffers
    {
        DM_Display[WhichRow].FullRow = 0;

        CarrotBuffer[WhichRow] = 0;

        StaticLineBuffer[WhichRow] = 0;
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
bool DM_PutDataIntoBufferRow( uint32_t Data2Insert, uint8_t WhichRow)
{
  bool ReturnVal = true;
  // test for legal row

  // Do not index the eight-element array when the requested row is 8 or greater.
  if (WhichRow >= NUM_ROWS) // Reject row numbers outside 0 through 7
  {
      ReturnVal = false;
      return ReturnVal; // Stop before accessing an invalid row
  }
  // legal row, so stuff the data into the buffer
  // Save the caller-provided 32-bit pattern directly into this row (not onto the LEDs yet).
  DM_Display[WhichRow].FullRow = Data2Insert; // Replace the entire 32-bit row
  return ReturnVal; // Report success
}

/****************************************************************************
 Function
  DM_QueryRowData

 Description
  copies the contents of the specified row of the frame buffer into the
 location pointed to by pReturnValue
****************************************************************************/
bool DM_QueryRowData( uint8_t RowToQuery, uint32_t * pReturnValue)
{
  bool ReturnVal = true;
  // test for legal row

  // Guard both the array index and the output pointer before reading or writing memory.
  if ((RowToQuery >= NUM_ROWS) || (pReturnValue == 0)) // Reject invalid row or null pointer
  {
      ReturnVal = false;
      return ReturnVal; // Stop before accessing invalid input
  }
  // legal row, so grab the data from the buffer
  // Dereference the output pointer and copy the complete stored row into the caller variable.
  *pReturnValue = DM_Display[RowToQuery].FullRow; // Copy row data into caller variable
  return ReturnVal; // Report success
}


//*********************************
// private functions
//*********************************


/****************************************************************************
 Function
     DM_CombineBuffers

 Description
     Helpder function. Combines the carrot, static line, and score into DM_Display.
****************************************************************************/

static void DM_CombineBuffers(uint8_t WhichRow)
{
    uint32_t ScoreRegion;

    // Preserve the score already stored in module 4.
    ScoreRegion =
        DM_Display[WhichRow].FullRow & SCORE_MASK; //score mask keeps only module 4

    // Combine the carrot and static line with the score.
    // carrot mask keeps only modules 1-3
    //bit wise or combines both
    DM_Display[WhichRow].FullRow =
        (CarrotBuffer[WhichRow] & CARROT_MASK) |
        (StaticLineBuffer[WhichRow] & CARROT_MASK) |
        ScoreRegion;
}

/****************************************************************************
 Function
 sendCmd

 Description
  Send a single command to all 4 modules and waits for the SS to rise to
  indicate completion.

  //sendCmd() sends the same command to all four modules.
  //TYP used 
****************************************************************************/
static void sendCmd( uint16_t Cmd2Send )
{
    uint8_t index;

    // send to first 3 modules
    for (index = 0; index <= (NumModules-2); index++)
    {
        SPIOperate_SPI1_Send16( Cmd2Send );
    }
    // send the 4th and wait until SS rises
    SPIOperate_SPI1_Send16Wait(  Cmd2Send );
}

/****************************************************************************
 Function
 sendRow

 Description
  Sends a row of data to the 4-module cluster. Translates from the logical
 row number to the MAX7219 row numbers (mirrors)

 //sendRow() sends different LED data to each module, while selecting the same physical row
 //RowData contains info for each module of the same row
****************************************************************************/
static void sendRow( uint8_t RowNum, DM_Row_t RowData )
{
     // Each index identifies one 8-bit segment of a 32-bit logical display row.
     uint8_t index;

    // Correct for vertical mirror by flipping rows
    // The rows on the display are mirrored relative to the rows in the memory
    // Convert logical row 0->physical row 7, row 1->6, ..., row 7->0.
    RowNum = NUM_ROWS - (RowNum+1); // this will swap them top to bottom

    // loop through, sending the first 3 values
    for (index = 0; index <= (NumModules-2); index++)
    {
        // commands to each row is 16 bits
        // upper byte is digit address (1 through 8); lower byte is pixel data (on/off).
        // Correct for horizontal mirror by flipping which bit lights up
        SPIOperate_SPI1_Send16( ((((uint16_t)RowNum+1)<<8) | 
                              BitReverseTable256[(RowData.ByBytes[index])]));
    }
    // then send the final byte and wait for the SS line to rise
    // Send the fourth module byte and wait for the shared SS latch pulse.
    SPIOperate_SPI1_Send16Wait( 
                          ((((uint16_t)RowNum+1)<<8) | 
                              BitReverseTable256[(RowData.ByBytes[index])]));
}



