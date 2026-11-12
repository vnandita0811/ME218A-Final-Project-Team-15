/****************************************************************************
 Module
     PIC32_SPI_HAL.c
 Description
     Source file for the PIC32 SPI Hardware Abstraction Layer used in ME218
 Notes
     This is the prototype. Students will re-create this functionality
 History
 When           Who     What/Why
 -------------- ---     --------
  10/14/25 00:00 klg    added SPIOperate_HasSS1_Risen code
  10/03/21 12:32 jec    started coding
*****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h> 
#include "PIC32_SPI_HAL.h"

// ===== ADDED FOR PART 4.1: Reused device configuration from SimMain.c =====
// 40 MHz SYSCLK; 20 MHz PBCLK. Leave these pragmas in the build exactly once.
// #pragma config USERID = 0xFFFF          // Enter Hexadecimal value (Enter Hexadecimal value)
// #pragma config PMDL1WAY = OFF           // Peripheral Module Disable Configuration (Allow multiple reconfigurations)
// #pragma config IOL1WAY = OFF            // Peripheral Pin Select Configuration (Allow multiple reconfigurations)
// #pragma config FPLLIDIV = DIV_2         // PLL Input Divider (2x Divider)
// #pragma config FPLLMUL = MUL_20         // PLL Multiplier (20x Multiplier)
// #pragma config FPLLODIV = DIV_2         // System PLL Output Clock Divider (PLL Divide by 2)
// #pragma config FNOSC = FRCPLL           // Oscillator Selection Bits (Fast RC Osc with PLL)
// #pragma config FSOSCEN = OFF            // Secondary Oscillator Enable (Disabled)
// #pragma config IESO = OFF               // Internal/External Switch Over (Disabled)
// #pragma config POSCMOD = OFF            // Primary Oscillator Configuration (Primary osc disabled)
// #pragma config OSCIOFNC = OFF           // CLKO Output Signal Active on the OSCO Pin (Disabled)
// #pragma config FPBDIV = DIV_2           // Peripheral Clock Divisor (Pb_Clk is Sys_Clk/2)
// #pragma config FCKSM = CSDCMD           // Clock Switching and Monitor Selection (Clock Switch Disable, FSCM Disabled)
// #pragma config WDTPS = PS1048576        // Watchdog Timer Postscaler (1:1048576)
// #pragma config WINDIS = OFF             // Watchdog Timer Window Enable (Watchdog Timer is in Non-Window Mode)
// #pragma config FWDTEN = OFF             // Watchdog Timer Enable (WDT Disabled (SWDTEN Bit Controls))
// #pragma config FWDTWINSZ = WINSZ_25     // Watchdog Timer Window Size (Window Size is 25%)
// #pragma config JTAGEN = OFF             // JTAG Enable (JTAG Disabled)
// #pragma config ICESEL = ICS_PGx1        // ICE/ICD Comm Channel Select (Communicate on PGEC1/PGED1)
// #pragma config PWP = OFF                // Program Flash Write Protect (Disable)
// #pragma config BWP = OFF                // Boot Flash Write Protect bit (Protection Disabled)
// #pragma config CP = OFF                 // Code Protect (Protection Disabled)

/*--------------------------- External Variables --------------------------*/

/*----------------------------- Module Defines ----------------------------*/
// this is based on a 13 bit (max=8191) BRG register and 20MHz (50ns) PBCLK
#define MAX_SPI_PERIOD  ((8191+1)*2*50)
#define MAP_SS1 0b0011
#define MAP_SS2 0b0100
#define MAP_SDO1 0b0011
#define MAP_SDO2 0b0100

/*------------------------------ Module Types -----------------------------*/

/*---------------------------- Module Functions ---------------------------*/
static void selectModuleRegisters(SPI_Module_t WhichModule);
static bool isSPI_ModuleLegal( SPI_Module_t WhichModule);
static bool isSS_OutputPinLegal(SPI_Module_t WhichModule, 
                                SPI_PinMap_t WhichPin);
static bool isSDOPinLegal( SPI_PinMap_t WhichPin);

/*---------------------------- Module Variables ---------------------------*/
  // these will allow us to reference both SPI1 & SPI2 through these pointers
static volatile __SPI1CONbits_t * pSPICON;   
static volatile __SPI1CON2bits_t * pSPICON2;
static volatile uint32_t * pSPIBRG;
static volatile uint32_t * pSPIBUF;

// these are the output mapping registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const outputMapRegisters[] = { &RPA0R, &RPA1R, 
                      &RPA2R, &RPA3R, &RPA4R, 
                      &RPB0R, &RPB1R, &RPB2R, &RPB3R, &RPB4R, &RPB5R, 
                      &RPB6R, &RPB7R, &RPB8R, &RPB9R, &RPB10R, &RPB11R, &RPB12R,
                      &RPB13R, &RPB14R, &RPB15R 
};

// these are the TRISxSET registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const setTRISRegisters[] = { &TRISASET, &TRISASET,
            &TRISASET, &TRISASET, &TRISASET,
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET,
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, 
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET
};

// these are the TRISxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrTRISRegisters[] = { &TRISACLR, &TRISACLR,
            &TRISACLR, &TRISACLR, &TRISACLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, 
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR
};

// these are the ANSELxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrANSELRegisters[] = { &ANSELACLR, &ANSELACLR,
         &ANSELACLR, &ANSELACLR, &ANSELACLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, 
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR
};

// these are the bit positions indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2BitPosn[] = { 1<<0, 1<<1,
         1<<2, 1<<3, 1<<4,
         1<<0, 1<<1, 1<<2, 1<<3, 1<<4, 1<<5,
         1<<6, 1<<7, 1<<8, 1<<9, 1<<10, 1<<11, 
         1<<12, 1<<13, 1<<14, 1<<15
};

// these are the INT pin mapping constants indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2INTConst[] = { 0b0000/*RA0*/, 0b0000/*RA1*/,
         0b0000/*RA2*/, 0b0000/*RA3*/, 0b0010/*RA4*/,
         0b0010/*RB0*/,0b0010/*RB1*/, 0b0100/*RB2*/, 0b0001/*RB3*/, 
         0b0010/*RB4*/, 0b0001/*RB5*/, 0b0001/*RB6*/, 0b0100/*RB7*/, 
         0b0100/*RB8*/, 0b0100/*RB9*/, 0b0011/*RB10*/, 0b0011/*RB11*/, 
         0/*RB12*/, 0b0011/*RB13*/, 0b0001/*RB14*/, 0b0011/*RB15*/
};

static SPI_PinMap_t const LegalSSOutPins[][5] = {{ SPI_RPA0, SPI_RPB3, SPI_RPB4, 
                                             SPI_RPB7,SPI_RPB15 },
                                             { SPI_RPA3, SPI_RPB0, SPI_RPB9, 
                                             SPI_RPB10,SPI_RPB14 }
};

static SPI_PinMap_t const LegalSDOxPins[] = { SPI_NO_PIN, SPI_RPA1, SPI_RPA2, 
                                              SPI_RPA4, SPI_RPB1, SPI_RPB2, 
                                              SPI_RPB5, SPI_RPB6, SPI_RPB8, 
                                              SPI_RPB11, SPI_RPB13 
};

/*------------------------------ Module Code ------------------------------*/


/****************************************************************************
 Function
    SPISetup_BasicConfig

 Description
   Should be the first function called when setting up an SPI module.
   1) Disables the selected SPI Module
   2) Configures the SPI clock to be based on PBCLK
   3) Disables the Framed mode
   4) Disables the Audio mode
   Further function calls from the SPI HAL will be necessary to complete 
   the module setup.
****************************************************************************/
bool SPISetup_BasicConfig(SPI_Module_t WhichModule)
{

  // 1. Assume success initially; return false only when the requested SPI module is invalid.
  bool ReturnVal = true;
   
  // Make sure that we have a legal module specified
  // 2. Check whether the caller requested an existing SPI module (SPI1 or SPI2).
  if ( false == isSPI_ModuleLegal(WhichModule))
  {
      // 3. If the module is invalid, record failure and skip all hardware changes.
      ReturnVal = false;
  }else // Legal module so set it up
  {
     // 4. Point the shared register pointers at the selected SPI module.
     selectModuleRegisters(WhichModule); 
  
    // 5. Disable the selected SPI module before changing its configuration.
    pSPICON->ON = 0;        // Disable the selected SPI Module
    // 6. Use PBCLK as the clock source for SPI.
    pSPICON->MCLKSEL = 0;   // Configure the SPI clock to be based on PBCLK
    // 7. Disable framed-SPI operation.
    pSPICON->FRMEN = 0;     // Disable the Framed mode
    // 8. Disable SPI audio mode.
    pSPICON2->AUDEN = 0;    // Disable the Audio mode
  }   
  // 9. Return whether configuration was valid.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetFollower

 Description
   Sets the selected SPI Module to Follower mode and configures the SPI CLK 
   pin as an input. NOTE: 
   1) Either this function or the SPISetup_SetLeader function 
   should be called immediately after the call to SPISetup_BasicConfig. 
   2) the PIC32 documentation refers to this mode as slave mode.
****************************************************************************/
bool SPISetup_SetFollower(SPI_Module_t WhichModule)
{

  // 1. Assume the requested configuration will succeed.
  bool ReturnVal = true;

  // 2. Check whether the caller selected SPI1 or SPI2.
  if (false == isSPI_ModuleLegal(WhichModule))
  {
    // 3. Reject the invalid module without modifying any registers.
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 4. Select the register pointers for the requested SPI module.
    selectModuleRegisters(WhichModule);
    // 5. Set the selected SPI peripheral to follower mode.
    pSPICON->MSTEN = 0; // Follower mode
    // 6. Check whether the selected SPI module is SPI1.
    if (SPI_SPI1 == WhichModule)
    {
      // 7. For SPI1, set the RB14 direction bit to 1 so SCK1 is an input.
      TRISBSET = (1u << 14); // SCK1 = RB14 input
    }else
    {
      // 8. Otherwise set the RB15 direction bit to 1 so SCK2 is an input.
      TRISBSET = (1u << 15); // SCK2 = RB15 input
    }
  }
  // 9. Return true for a legal module, or false otherwise.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetLeader

 Description
   Sets the selected SPI Module to leader mode, configures the SPI CLK 
   pin as an output, and sets the input sample phase. 
   NOTE: 1) Either this function or the SPISetup_SetFollower function should 
   be called immediately after the call to SPISetup_BasicConfig. 
   2) the PIC32 documentation refers to this mode as master mode.
****************************************************************************/
bool SPISetup_SetLeader(SPI_Module_t WhichModule, SPI_SamplePhase_t WhichPhase)
{

  // 1. Assume configuration succeeds until an invalid input is detected.
  bool ReturnVal = true;

  // 2. Verify the SPI module exists and the sampling phase is MID or END.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      ((SPI_SMP_MID != WhichPhase) && (SPI_SMP_END != WhichPhase)))
  {
    // 3. Reject an illegal module or phase.
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 4. Select the target SPI peripheral registers.
    selectModuleRegisters(WhichModule);
    // 5. Configure the selected SPI module as leader.
    pSPICON->MSTEN = 1; // Leader mode
    // 6. Configure when incoming SPI data is sampled.
    pSPICON->SMP = WhichPhase; // Sample in middle or at end
    // 7. Determine which SCK output belongs to the selected module.
    if (SPI_SPI1 == WhichModule)
    {
      // 8. For SPI1, clear TRISB bit 14 so RB14 drives SCK1.
      TRISBCLR = (1u << 14); // SCK1 = RB14 output
    }else
    {
      // 9. For SPI2, clear TRISB bit 15 so RB15 drives SCK2.
      TRISBCLR = (1u << 15); // SCK2 = RB15 output
    }
  }
  // 10. Report whether all arguments were legal.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetBitTime

 Description
   Based on a 20MHz PBCLK, calculates and programs the SPIBRG register for the
   specified SPI module to achieve the requested bit time.
****************************************************************************/
bool SPISetup_SetBitTime(SPI_Module_t WhichModule, uint32_t SPI_ClkPeriodIn_ns)
{

  // 1. Assume success and prepare to calculate an SPI baud divider.
  bool ReturnVal = true;
  // 2. Reserve storage for the calculated SPI clock divider.
  uint32_t Divider;

  // 3. Reject an illegal SPI module or a bit period outside the supported range.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      (SPI_ClkPeriodIn_ns < 100u) || (SPI_ClkPeriodIn_ns > MAX_SPI_PERIOD))
  {
    ReturnVal = false;
  }else
  {
    // Round to nearest achievable 100 ns clock period.
    // 4. Using 20 MHz PBCLK and fSCK = PBCLK/[2(BRG+1)], round the requested period to 100 ns units.
    Divider = (SPI_ClkPeriodIn_ns + 50u) / 100u;
    // 5. Check that the computed divider can be represented by the 13-bit SPIBRG register.
    if ((Divider < 1u) || (Divider > 8192u))
    {
      ReturnVal = false;
    }else
    {
      // 6. Identify the baud-rate register belonging to this SPI module.
      selectModuleRegisters(WhichModule);
      // Store the calculated divider in the selected baud-rate register.
      // 7. Write BRG = divider minus one to produce the requested clock period.
      *pSPIBRG = Divider - 1u;
    }
  }
  // 8. Report whether the requested period could be configured.
  return ReturnVal;
}
/****************************************************************************
 Function
    SPISetup_MapSSInput

 Description
   Sets the designated pin to be the SS input if the selected SPI Module
   is configured in Follower mode. 
   Legal port pins for the SS1 input are:
   SPI_RPA0, SPI_RPB3, SPI_RPB4, SPI_RPB7,SPI_RPB15.
   Legal port pins for the SS2 input are:
   SPI_RPA3, SPI_RPB0, SPI_RPB9, SPI_RPB10,SPI_RPB14.
****************************************************************************/
bool SPISetup_MapSSInput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: validate the follower SPI module and allowed SS input pin, configure digital input direction, then map SS input using PPS.
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPISetup_MapSSOutput

 Description
   Sets the designated pin to be the SS output if the selected SPI Module
   is configured in Leader mode. Clears TRIS and ANSEL to make pin an output.
   Also configures INT4/INT1 to monitor for rising edges on the SS output pin.
   Legal port pins for the SS1 output are:
   SPI_NO_PIN, SPI_RPA0, SPI_RPB3, SPI_RPB4, SPI_RPB7,SPI_RPB15.
   Legal port pins for the SS2 output are:
   SPI_NO_PIN, SPI_RPA3, SPI_RPB0, SPI_RPB9, SPI_RPB10,SPI_RPB14.
****************************************************************************/
bool SPISetup_MapSSOutput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{

  // 1. Assume success and validate which SPI module and SS output pin were requested.
  bool ReturnVal = true;
  
  // Make sure that we have a legal module specified & legal pin
  // ===== MODIFIED FOR PART 4.1: SPI_NO_PIN is valid per the appendix. =====
  // 2. Reject an invalid SPI module or SS pin; SPI_NO_PIN is also permitted.
  if ( (false == isSPI_ModuleLegal(WhichModule)) || 
       ((SPI_NO_PIN != WhichPin) && (false == isSS_OutputPinLegal(WhichModule, WhichPin))) )
  {
    ReturnVal = false;
  }else 
  { // Legal module  & pin so set try setting it up
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select the registers of the chosen SPI module.
    selectModuleRegisters(WhichModule);
    // 4. Check that SPI is in leader mode before assigning a driven SS output.
    if (1 == pSPICON->MSTEN)  // configured in Leader mode?
    {
      // 5. Check whether the caller requested that no SS pin be driven.
      if (SPI_NO_PIN == WhichPin)
      {
        // 6. Disable automatic hardware SS output if no SS pin is selected.
        pSPICON->MSSEN = 0; // disable SS
      }else //there is an SS pin so map it
      {
        // 7. Otherwise enable automatic hardware SS output.
        pSPICON->MSSEN = 1; // enable SS
        // clear the TRIS bit to make it an output
        // 8. Set the selected pin direction to OUTPUT by clearing its TRIS bit.
        *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
        // clear the ANSEL bit to disable analog on the pin
        // 9. Disable analog mode on that pin so it can carry digital SS.
        *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
            
        // 10. Choose the correct peripheral mapping and rising-edge detector for SPI1 versus SPI2.
        if (SPI_SPI1 == WhichModule)
        {
          // 11. Connect SS1 to the selected physical pin through PPS.
          *outputMapRegisters[WhichPin] = MAP_SS1; // Map SS to chosen pin
          // set up to use INT4 to capture the rising edge of SS
          // 12. Configure INT4 to recognize rising edges on SS1.
          INTCONbits.INT4EP = 1;            // set for rising edge sensitivity
          // 13. Clear any old INT4 edge-detection flag.
          IFS0CLR = _IFS0_INT4IF_MASK;      // clear any pending flag
          // 14. Map INT4 to the same physical pin as SS1.
          INT4R = mapPinMap2INTConst[WhichPin];  // map INT4 to SS as well
        }else  
        {   // must be SPI2 so set up INT1
          // 15. For SPI2, connect SS2 to the requested pin through PPS.
          *outputMapRegisters[WhichPin] = MAP_SS2; // Map SS to chosen pin
          // set up to use INT1 to capture the rising edge of SS
          // 16. Configure INT1 to recognize rising edges on SS2.
          INTCONbits.INT1EP = 1;            // set for rising edge sensitivity
          // 17. Clear any previous INT1 edge-detection flag.
          IFS0CLR = _IFS0_INT1IF_MASK;      // clear any pending flag
          // 18. Map INT1 to the same pin as SS2.
          INT1R = mapPinMap2INTConst[WhichPin];  // map INT1 to SS as well
        }
      }
    }else // not in Leader mode
    {
      // 19. Reject an SS output request made while the module is not in leader mode.
      ReturnVal = false; // then we can't config an SS output
    }
  }
  // 20. Return whether the SS configuration succeeded.
  return ReturnVal;
}
/****************************************************************************
 Function
    SPISetup_MapSDInput

 Description
   Sets the designated pin to be the SD input.
   Legal port pins for the SDI1 input are:
   SPI_NO_PIN, SPI_RPA1, SPI_RPB1, SPI_RPB5, SPI_RPB8,SPI_RPB11.   
   Legal port pins for the SDI2 input are:
   SPI_NO_PIN, SPI_RPA2, SPI_RPA4, SPI_RPB2, SPI_RPB6,SPI_RPB13.   
****************************************************************************/
bool SPISetup_MapSDInput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: validate an SDI input pin, set it as a digital input, then map it to SDI1 or SDI2 through PPS.
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPISetup_MapSDOutput

 Description
   Sets the designated pin to be the SD output. 
****************************************************************************/
bool SPISetup_MapSDOutput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{

  // 1. Assume success before checking the requested data-output pin.
  bool ReturnVal = true;

  // 2. Verify both the SPI module and the SDO pin are legal.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      (false == isSDOPinLegal(WhichPin)))
  {
    // 3. Return a failure result when either argument is invalid.
    ReturnVal = false;
  }else
  {
    // 4. Determine whether a real physical SDO output pin was requested.
    if (SPI_NO_PIN != WhichPin)
    {
      // 5. Clear the selected TRIS bit to make the SDO pin an output.
      *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
      // 6. Clear the ANSEL bit to configure the pin as digital.
      *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
      // 7. Decide whether to assign the SDO1 or SDO2 peripheral signal.
      if (SPI_SPI1 == WhichModule)
      {
        // 8. Map SPI1 data output onto the requested pin through PPS.
        *outputMapRegisters[WhichPin] = MAP_SDO1;
      }else
      {
        // 9. Map SPI2 data output onto the requested pin through PPS.
        *outputMapRegisters[WhichPin] = MAP_SDO2;
      }
    }
    // SPI_NO_PIN: no new SDO pin mapping requested.
  }
  // 10. Return whether the module/pin request was legal.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetClockIdleState

 Description
   Sets the idle state of the SPI clock. 
****************************************************************************/
bool SPISetup_SetClockIdleState(SPI_Module_t WhichModule, 
                                SPI_Clock_t WhichState)
{

  // 1. Assume valid configuration unless arguments or current SPI state are invalid.
  bool ReturnVal = true;

  // 2. Verify the module and requested HIGH/LOW idle clock level.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      ((SPI_CLK_LO != WhichState) && (SPI_CLK_HI != WhichState)))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select the control register for the requested SPI module.
    selectModuleRegisters(WhichModule);
    // 4. Check whether SPI is currently enabled; clock polarity must be set while disabled.
    if (1 == pSPICON->ON)
    {
      ReturnVal = false;
    }else
    {
      // Set the requested idle voltage level of the SPI clock.
      // 5. Set CKP so SCK idles at the requested HIGH or LOW level.
      pSPICON->CKP = WhichState;
    }
  }
  // 6. Return success or failure.
  return ReturnVal;
}
/****************************************************************************
 Function
    SPISetup_SetActiveEdge

 Description
   Sets the active edge of the SPI clock. 
****************************************************************************/
bool SPISetup_SetActiveEdge(SPI_Module_t WhichModule, 
                            SPI_ActiveEdge_t WhichEdge)
{

  // 1. Assume the caller requests a valid SPI clock edge.
  bool ReturnVal = true;

  // 2. Check that both the selected module and active-edge option are valid.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      ((SPI_FIRST_EDGE != WhichEdge) && (SPI_SECOND_EDGE != WhichEdge)))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select the chosen SPI control register.
    selectModuleRegisters(WhichModule);
    // 4. Require the SPI module to be disabled before changing CKE.
    if (1 == pSPICON->ON)
    {
      ReturnVal = false;
    }else
    {
      // PIC32 CKE=0: data changes on idle-to-active clock transition.
      // CKE=1: data changes on active-to-idle clock transition.
      // Select when SPI data changes relative to the clock edges.
      // 5. Set CKE according to the requested first/second data-change edge.
      pSPICON->CKE = (SPI_SECOND_EDGE == WhichEdge) ? 1 : 0;
    }
  }
  // 6. Return the result of the configuration attempt.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetXferWidth

 Description
   Sets the width of the transfers that the SPI module will perform. 
****************************************************************************/
bool SPISetup_SetXferWidth(SPI_Module_t WhichModule, 
                            SPI_XferWidth_t DataWidth)
{

  // 1. Assume a valid transfer-width request.
  bool ReturnVal = true;

  // 2. Allow only SPI1/SPI2 and the defined 8-, 16-, or 32-bit transfer widths.
  if ((false == isSPI_ModuleLegal(WhichModule)) ||
      ((SPI_8BIT != DataWidth) && (SPI_16BIT != DataWidth) &&
       (SPI_32BIT != DataWidth)))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Point at the selected SPI control register.
    selectModuleRegisters(WhichModule);
    // Choose 16-bit mode only when the caller requests 16-bit transfers.
    // 4. Enable 16-bit transfers only when the caller selected SPI_16BIT.
    pSPICON->MODE16 = (SPI_16BIT == DataWidth) ? 1 : 0;
    // Choose 32-bit mode only when the caller requests 32-bit transfers.
    // 5. Enable 32-bit transfers only when SPI_32BIT was requested; both zero means 8-bit.
    pSPICON->MODE32 = (SPI_32BIT == DataWidth) ? 1 : 0;
  }
  // 6. Report validity of the requested transfer width.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetEnhancedBuffer

 Description
   Enables/disables the enhanced buffer on a module based on the second param 
****************************************************************************/
bool SPISetEnhancedBuffer(SPI_Module_t WhichModule, bool IsEnhanced)
{

  // 1. Assume the module is valid.
  bool ReturnVal = true;

  // 2. Check whether SPI1 or SPI2 was requested.
  if (false == isSPI_ModuleLegal(WhichModule))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select its control register.
    selectModuleRegisters(WhichModule);
    // Enable the enhanced SPI FIFO buffer if requested; otherwise disable it.
    // 4. Enable enhanced FIFO buffering for true, disable it for false.
    pSPICON->ENHBUF = IsEnhanced;
  }
  // 5. Return whether the requested module was valid.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_DisableSPI

 Description
   Disables the selected SPI Module
****************************************************************************/
bool SPISetup_DisableSPI(SPI_Module_t WhichModule)
{

  // 1. Assume the module is valid.
  bool ReturnVal = true;

  // 2. Check the module identifier before accessing registers.
  if (false == isSPI_ModuleLegal(WhichModule))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select the corresponding control register.
    selectModuleRegisters(WhichModule);
    // Turn the selected SPI module off.
    // 4. Turn the selected SPI peripheral off.
    pSPICON->ON = 0;
  }
  // 5. Return success or invalid-module failure.
  return ReturnVal;
}
/****************************************************************************
 Function
    SPISetup_EnableSPI

 Description
   Enables the selected SPI Module
****************************************************************************/
bool SPISetup_EnableSPI(SPI_Module_t WhichModule)
{

  // 1. Assume the module is valid.
  bool ReturnVal = true;

  // 2. Check the module identifier before accessing registers.
  if (false == isSPI_ModuleLegal(WhichModule))
  {
    ReturnVal = false;
  }else
  {
    // Select register pointers for the SPI module chosen by the caller.
    // 3. Select the corresponding control register.
    selectModuleRegisters(WhichModule);
    // Turn the selected SPI module on.
    // 4. Turn the selected SPI peripheral on after configuration is complete.
    pSPICON->ON = 1;
  }
  // 5. Return success or invalid-module failure.
  return ReturnVal;
}
/****************************************************************************
 Function
    SPIOperate_SPI1_Send8

 Description
   Writes the 8-bit data to the selected SPI Module data register
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send8(uint8_t TheData)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: write the 8-bit data word to the SPI1 transmit buffer.
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPIOperate_SPI1_Send16

 Description
   Writes the 16-bit data to the SPI1 Module data register
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send16( uint16_t TheData)
{

    // 1. Place the 16-bit word into SPI1 transmit buffer; do not wait for completion.
    SPI1BUF = TheData;       
}
/****************************************************************************
 Function
    SPIOperate_SPI1_Send32

 Description
   Writes the 32-bit data to the selected SPI Module data register
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send32(uint32_t TheData)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: write the 32-bit data word to the SPI1 transmit buffer.
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPIOperate_SPI1_Send8Wait

 Description
   Writes the 8-bit data to the selected SPI Module data register and waits
   for the SS line to rise. NOTE: this is blocking code and should only be 
   used when the bit-time on the SPI is sufficiently fast so as need to wait
   less than 200 micro-seconds to complete.  
   Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send8Wait(uint8_t TheData)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: transmit 8 bits and keep checking until SS1 rises.
  // not needed for ME218a Labs
}

/****************************************************************************
  Function
    SPIOperate_SPI1_Send16Wait

  Description
    Writes the 16-bit data to the SPI1 Module data register and waits
    for the SS1 line to rise. NOTE: this is blocking code and should only be 
    used when the bit-time on the SPI is sufficiently fast so as need to wait
    less than 200 micro-seconds to complete.
    Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send16Wait( uint16_t TheData)
{

  // 1. Start a 16-bit transfer by writing the word into SPI1 transmit buffer.
  SPI1BUF = TheData;
  // 2. Repeatedly check whether SS1 has risen at the end of the transfer.
  while (false == SPIOperate_HasSS1_Risen())
  {
    // Continue waiting: do not send the next word until this SS1 rising-edge event is detected.
  }
}
/****************************************************************************
 Function
    SPIOperate_SPI1_Send32Wait

 Description
   Writes the 32-bit data to the selected SPI Module data register and waits
   for the SS line to rise. NOTE: this is blocking code and should only be 
   used when the bit-time on the SPI is sufficiently fast so as need to wait
   less than 200 micro-seconds to complete.
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send32Wait(uint32_t TheData)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: transmit 32 bits and keep checking until SS1 rises.
  // not needed for ME218a Labs
}
/****************************************************************************
 Function
    SPIOperate_ReadData

 Description
   Reads the data register for the selected SPI Module. Note: If the selected
   module is in 8-bit or 16-bit mode, then you should cast the result of this
   function to a uint8_t or uint16_t before assignment to a result variable.   
****************************************************************************/
uint32_t SPIOperate_ReadData(SPI_Module_t WhichModule)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: validate the SPI module, select its buffer register, and return the received data.
  // not needed for ME218a Labs
}
/****************************************************************************
 Function
    SPIOperate_HasSS1_Risen
 Description
   Tests if the SS1 line has risen since the last time this
   function was called.
   Note: This is an event checking function, not a state test. If the SS line 
   is found to have risen, then the hardware will be reset until the next time
   that data is written to the SPI module. After a call to this function 
   returns true, subsequent calls will return false until new data is written
   and another rising edge on the SS line is detected.
  Note: separate functions provided for SS1 & SS2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
bool SPIOperate_HasSS1_Risen(void)
{

  // 1. Assume a new SS1 rising edge has been detected.
  bool ReturnVal = true;
  // 2. Read the INT4 hardware flag, which records an SS1 rising edge.
  if(IFS0bits.INT4IF == true){  // INT4IF is asserted at end of a transmission
    // 3. Clear the saved edge event so later calls detect only new transfers.
    IFS0CLR = _IFS0_INT4IF_MASK;   // clear INT4IF with special syntax
  } else {
    // 4. If no edge was recorded, return false.
    ReturnVal = false;
  }
  // 5. Report whether an SS1 rising edge occurred since the last check.
  return ReturnVal;
}

/****************************************************************************
 Function
    SPIOperate_HasSS2_Risen
 Description
   Tests if the SS2 line has gone low then back high since the last time this
   function was called.
   Note: This is an event checking function, not a state test. If the SS line 
   is found to have risen, then the hardware will be reset until the next time
   that data is written to the SPI module. After a call to this function 
   returns true, subsequent calls will return false until new data is written
   and another rising edge on the SS line is detected.
  Note: separate functions provided for SS1 & SS2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
bool SPIOperate_HasSS2_Risen(void)
{

  // 1. This function is explicitly not needed for ME218a Labs; it remains a course-provided stub.
  // 2. For a full implementation: inspect the INT1 edge flag, clear it when set, and report whether SS2 rose.
  // not needed for ME218a
}


//*********************************
// private functions
//*********************************
/****************************************************************************
 Function
    selectModuleRegisters

 Description
   based in the requested module, initializes the pointers to the various
   SPI module registers.
****************************************************************************/
static void selectModuleRegisters(SPI_Module_t WhichModule)
{

  // 1. Decide whether the caller requested SPI1.
  if (SPI_SPI1 == WhichModule)
  {
    // 2. Set the shared control pointer to SPI1CON.
    pSPICON = (__SPI1CONbits_t *)&SPI1CON;
    // 3. Set the second control pointer to SPI1CON2.
    pSPICON2 = (__SPI1CON2bits_t *)&SPI1CON2;
    // 4. Set the baud-rate pointer to SPI1BRG.
    pSPIBRG = &SPI1BRG;
    // 5. Set the transmit/receive buffer pointer to SPI1BUF.
    pSPIBUF = &SPI1BUF;
  // 6. Otherwise check whether SPI2 was requested.
  }else if (SPI_SPI2 == WhichModule)
  {
    // 7. Point the shared control pointer at SPI2CON.
    pSPICON = (__SPI1CONbits_t *)&SPI2CON;
    // 8. Point the second control pointer at SPI2CON2.
    pSPICON2 = (__SPI1CON2bits_t *)&SPI2CON2;
    // 9. Point the baud-rate pointer at SPI2BRG.
    pSPIBRG = &SPI2BRG;
    // 10. Point the data buffer pointer at SPI2BUF.
    pSPIBUF = &SPI2BUF;
  }
}

/****************************************************************************
 Function
    isSPI_ModuleLegal

 Description
   Compares the requested module to the legal modules.
   
****************************************************************************/
static bool isSPI_ModuleLegal( SPI_Module_t WhichModule)
{

  // 1. Assume the requested module is invalid.
  bool ReturnVal = false;

  // 2. Check whether the identifier matches SPI1 or SPI2.
  if ((SPI_SPI1 == WhichModule) || (SPI_SPI2 == WhichModule))
  {
    // 3. If it matches either legal module, mark it valid.
    ReturnVal = true;
  }
  // 4. Return the validity result.
  return ReturnVal;
}

/****************************************************************************
 Function
    isSS_OutputPinLegal

 Description
   Loops through the LegalSSOutPins array comparing the requested pin to each
   of the entries in the array. If a match is found, sets RetrnVal to true and 
   breaks out of the loop.
****************************************************************************/
static bool isSS_OutputPinLegal(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{

  // 1. Assume the requested pin is not permitted for SS output.
  bool ReturnVal = false;
  // 2. Create an index for stepping through the legal-pin table.
  uint8_t index;
  
  // 3. Search the five allowed SS output pins for this SPI module.
  for( index = 0; 
       index <= ((sizeof(LegalSSOutPins[0])/sizeof(LegalSSOutPins[0][0]))-1);
       index++)
  {
    // 4. Check whether the current legal-pin entry matches the requested pin.
    if (LegalSSOutPins[WhichModule][index] == WhichPin)
    {
      // 5. Record that the pin is legal.
      ReturnVal = true;
      // 6. Stop searching once a match is found.
      break;
    }
  }
  // 7. Return whether a matching permitted pin was found.
  return ReturnVal;
}

/****************************************************************************
 Function
    isSDOPinLegal

 Description
   Loops through the LegalSDOxPins array comparing the requested pin to each
   of the entries in the array. If a match is found, sets RetrnVal to true and 
   breaks out of the loop.
****************************************************************************/
static bool isSDOPinLegal( SPI_PinMap_t WhichPin)
{

  // 1. Assume that the requested SDO pin is invalid.
  bool ReturnVal = false;
  // 2. Create an index to search the legal SDO pin list.
  uint32_t index;

  // 3. Check each entry in the legal-SDO-pin array.
  for (index = 0; index < (sizeof(LegalSDOxPins)/sizeof(LegalSDOxPins[0])); index++)
  {
    // 4. Compare the current entry with the requested pin.
    if (LegalSDOxPins[index] == WhichPin)
    {
      // 5. Record a successful match.
      ReturnVal = true;
      // 6. Stop scanning once the pin is found.
      break;
    }
  }
  // 7. Return whether the pin was found.
  return ReturnVal;
}


/******************Part 4.1 Test Harness******************************************
 * 1 MHz SPI -> 16-bit transfer ~16 us (< 200 us for blocking Send16Wait).
 * Lab 3.2 data, repeated continuously so it is easy to capture in PulseView.
 * No direct register writes in main(): all SPI operations go through the HAL.
****************************************************************************/

/*
int main(void)
{

  // 1. Store the ten required 16-bit values from Part 3.2.
  static const uint16_t message[] = {
    0x004D, 0x0045, 0x0032, 0x0031, 0x0038,
    0x804D, 0x8045, 0x8032, 0x8031, 0x8038
  };
  // 2. Create a counter for iterating through the test words.
  uint32_t index;
  // 3. Assume setup succeeds unless a HAL function reports failure.
  bool ConfigOK = true;

  // 4. Use the HAL to disable SPI1 and set its basic clock/features.
  if (false == SPISetup_BasicConfig(SPI_SPI1))
  {
    ConfigOK = false;
  }
  // 5. Configure SPI1 as leader and use the MID input-sampling phase.
  if (false == SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID))
  {
    ConfigOK = false;
  }
  // 6. Set a nominal 1000 ns SPI bit period (1 MHz) using the HAL.
  if (false == SPISetup_SetBitTime(SPI_SPI1, 1000u)) // 1 MHz
  {
    ConfigOK = false;
  }
  // 7. Map SPI1 slave-select output to RA0.
  if (false == SPISetup_MapSSOutput(SPI_SPI1, SPI_RPA0))
  {
    ConfigOK = false;
  }
  // 8. Map SPI1 serial data output to RA1.
  if (false == SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1))
  {
    ConfigOK = false;
  }
  // 9. Set the idle SCK line HIGH (CKP = 1).
  if (false == SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI)) // CKP=1
  {
    ConfigOK = false;
  }
  // 10. Set the SPI data-change edge behavior to match the required CKE setting.
  if (false == SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE)) // CKE=0
  {
    ConfigOK = false;
  }
  // 11. Set the SPI transfer format to 16 bits per word.
  if (false == SPISetup_SetXferWidth(SPI_SPI1, SPI_16BIT))
  {
    ConfigOK = false;
  }
  // 12. Enable the enhanced SPI buffering feature.
  if (false == SPISetEnhancedBuffer(SPI_SPI1, true))
  {
    ConfigOK = false;
  }
  // 13. Proceed to enable SPI only when all previous setup calls succeeded.
  if (true == ConfigOK)
  {
    // 14. Enable SPI1 through the HAL.
    ConfigOK = SPISetup_EnableSPI(SPI_SPI1);
  }

  while (1)
  {
      if (true == ConfigOK)
      {
          for (int i = 0; i < sizeof(message) / sizeof(message[0]); i++) { // Loop through all 10 words (20 bytes / 2 byetes = 10 element)
                SPIOperate_SPI1_Send16(message[i]);

                while (false == SPIOperate_HasSS1_Risen()) { // Wait until SS1 rises after transmission
                       }
            
          }
         
      }
  }

return 0;
}
*/