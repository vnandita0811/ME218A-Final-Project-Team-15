/* 
 * File:   DM_Display.h
 * Author: Ed
 *
 * Created on July 15, 2021, 11:54 AM
 * Updated 2023-10-18 Aligned DM_AddChar2DisplayBuffer
 */

#ifndef DM_DISPLAY_H
#define	DM_DISPLAY_H

/*----------------------------- Module Defines ----------------------------*/
#define NumModules 8
#define NUM_ROWS   8
#define NUM_ROWS_IN_FONT 5
#define DM_START_SHUTDOWN 0x0C00
#define DM_END_SHUTDOWN   0x0C01
#define DM_DISABLE_CODEB  0x0900
#define DM_ENABLE_SCAN    0x0B07
#define DM_SET_BRIGHT     0x0A00

/*------------------------------ Module Types -----------------------------*/
// this union definition assumes that the display is made up of 8 modules
// 8 modules x 8 bits/module = 64 bits total
// this union allows us to easily scroll the whole buffer, using the uint64_t
// while picking out the individual bytes to send them to the controllers
typedef union{
    uint64_t FullRow;
    uint8_t ByBytes[NumModules];
}DM_Row_t;

typedef enum { DM_StepStartShutdown = 0, DM_StepFillBufferZeros, 
               DM_StepDisableCodeB, DM_StepEnableScanAll, DM_StepSetBrightness,
               DM_StepCopyBuffer2Display, DM_StepEndShutdown
}InitStep_t;

/*---------------------------- Module Functions ---------------------------*/
static void sendCmd( uint16_t Cmd2Send );
static void sendRow( uint8_t RowNum, DM_Row_t RowData );

/*---------------------------- Module Variables ---------------------------*/
// We make the display buffer from an array of these unions, one for each 
// row in the display
static DM_Row_t DM_Display[NUM_ROWS];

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

/****************************************************************************
 Function
  DM_TakeInitDisplayStep

 Parameter
  None

 Returns
  bool: true when there are no more initialization steps to perform; false
        while there still more steps to be taken

 Description
  Initializes the MAX7219 4-module display performing 1 step for each call:
    First, bring put it in shutdown to disable all displays, return false
    Next fill the display RAM with Zeros to insure blanked, return false
    Then Disable Code B decoding for all digits, return false
    Then, enable scanning for all digits, return false
    The next setup step is to set the brightness to minimum, return false
    Copy our display buffer to the display, return false
    Finally, bring it out of shutdown and return true
   
Example
   while ( false == DM_TakeInitDisplayStep() )
   {} // note this example is for non-event-driven code
****************************************************************************/
bool DM_TakeInitDisplayStep( void );


/****************************************************************************
 Function
  DM_ClearDisplayBuffer

 Parameter
  None

 Returns
 Nothing (void)

 Description
  Clears the contents of the display buffer.
   
Example
   BDM_ClearDisplayBuffer();
****************************************************************************/
void DM_ClearDisplayBuffer( void );

/****************************************************************************
 Function
  DM_ScrollDisplayBuffer

 Parameter
  uint8_t: The number of Columns to scroll

 Returns
 Nothing (void)

 Description
  Scrolls the contents of the display buffer by the indicated number of 
  columns.
   
Example
   DM_ScrollDisplayBuffer(4);
****************************************************************************/
void DM_ScrollDisplayBuffer( uint8_t NumCols2Scroll);

/****************************************************************************
 Function
  DM_TakeDisplayUpdateStep

 Parameter
  None

 Returns
  bool: true when all rows have been copied to the display; false otherwise

 Description
  Copies the contents of the display buffer to the MAX7219 controllers 1 row
  per call.
   
Example
   while (false == DM_TakeDisplayUpdateStep())
   {} // note this example is for non-event-driven code
****************************************************************************/
bool DM_TakeDisplayUpdateStep( void );


/****************************************************************************
 Function
  DM_AddChar2DisplayBuffer

 Parameter
  unsigned char: The character to be added to the display
  
 Returns
  Nothing (void)

 Description
  Copies the bitmap data from the font file into the rows of the frame buffer
  at the right-most character position in the buffer  
   
Example
   DM_AddChar2DisplayBuffer('A');
****************************************************************************/
void DM_AddChar2DisplayBuffer( unsigned char Char2Display);

/****************************************************************************
 Function
  DM_PutDataIntoBufferRow

 Parameter
  uint64_t: The new row data to be stored in the display buffer
  uint8_t:  The row (0->7) into which the data will be stored.
  
 Returns
  bool: true for a legal row number; false otherwise

 Description
  Copies the raw data from the Data2Insert parameter into the specified row 
  of the frame buffer 
   
Example
   DM_PutDataInBufferRow(0x00000001, 0);
****************************************************************************/
bool DM_PutDataIntoBufferRow( uint64_t Data2Insert, uint8_t WhichRow);

/****************************************************************************
 Function
  DM_QueryRowData

 Parameter
  uint8_t: The row of the display buffer to be queried
  uint64_t *: pointer to variable to hold the data from the buffer 
  
 Returns
  bool: true for a legal row number; false otherwise

 Description
  copies the contents of the specified row of the frame buffer into the
 location pointed to by pReturnValue
   
Example
   DM_QueryRowData(0,&ReturnedValue);
****************************************************************************/
bool DM_QueryRowData( uint8_t RowToQuery, uint64_t * pReturnValue);

void displayRandomCarrot(uint8_t Column);

#endif	/* DM_DISPLAY_H */

