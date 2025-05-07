/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       Transcod.c
Purpose:    Transcodes 608 closed captions packets into 708.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.30  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
=========================================================================*/

/** \file */

/**
 * \ingroup ClosedCaptionStack
 * \defgroup Transcoder Closed Caption 608 to 708 Transcoder
 */

/*=========================================================================
Header files.
=========================================================================*/
/* Implementation Headers. */



/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"

#include "apitype.h"
#include "apixdbg.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "cctypes.h"
#include "ccutil.h"
#include "ccbuffer.h"
#include "transcod.h"
#include "ccdebug.h"
#include "cc.h"

#include <stdarg.h>
#include "coredbg.h"
/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define cy15            15    /**< 15 EIA-608 rows defined to cover the visible window, see EIA-608 spec */
#define cyGrid75        75    /**< 75 rows defined in EIA-708 to cover visible window, see EIA-708 spec */
/* NOTE: to convert from 608 to 708 in terms of row counts and row positioning, since there are 15 rows defined */
/* in EIA-608 and 75 rows in EIA-708, it means that there are 75/5 = 5 EIA-708 rows per EIA-608 row. */

/* transocoder colour definitions */
#ifdef CAPTIONS_DTVLA_USED
#define eWhite    CCS_RGB222(3,3,3)
#define eGreen    CCS_RGB222(0,3,0)
#define eBlue     CCS_RGB222(0,0,3)
#define eCyan     CCS_RGB222(0,3,3)
#define eRed      CCS_RGB222(3,0,0)
#define eYellow   CCS_RGB222(3,3,0)
#define eMagenta  CCS_RGB222(3,0,3)
#define eBlack    CCS_RGB222(0,0,0)
#define CC_DEFAULT_COLOUR eWhite
#else
#define eWhite    CCS_RGB222(2,2,2)
#define eGreen    CCS_RGB222(0,2,0)
#define eBlue     CCS_RGB222(0,0,2)
#define eCyan     CCS_RGB222(0,2,2)
#define eRed      CCS_RGB222(2,0,0)
#define eYellow   CCS_RGB222(2,2,0)
#define eMagenta  CCS_RGB222(2,0,2)
#define eBlack    CCS_RGB222(0,0,0)
#define CC_DEFAULT_COLOUR eWhite
#endif

#define eSolid 0
#define eFlash 1
#define eTranslucent 2
#define eTransparent 3
#define eCentre 2

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/* This struct details the actions apparent for each state, be then on entry to that state, or */
/* on exit, moving to the next state and what that next state is. */
typedef struct
{
    CCM_Transcoder_608StateT  tNextState;
    char *                                  pcCmdStr;
} CCM_Transcoder_StateActionsT;

/* Note: This struct contains all the status information for each state. Each state has information */
/* like which of the max windows (8) are visible, how many rows are contained in each window, what windows */
/* need clearing, what windows need displaying, and what commands need be actioned when misc control codes */
/* are received when the transcoder is in each state. */
typedef struct
{
    UBYTE       WndVisible[CCM_TRANSCODER_MAX_NUMBER_WINDOWS];  /* array used to indicate which window is visible */
    UBYTE       WndRowCount[CCM_TRANSCODER_MAX_NUMBER_WINDOWS]; /* array detailing number of rows for each window */
    UBYTE       ubClearWindowMask;                              /* mask to identify which windows need clearing in this state */
    UBYTE       ubDisplayedMask;                                /* mask to identify which windows are used in this */
                                                                /* state so must be cleared on an erase command*/ 
    CCM_Transcoder_StateActionsT    Actions[CCM_TRANSCODER_NUM_608_STATE_INPUTS]; /* actions to take in this state */
} CCM_Transcoder_StateSetupT;

//static ClosedCaptions_DispModes cc_disp_mode;
//static ClosedCaptions_PopOn cc_PopOn;
//static USHORT cc_PopOn_lines;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*------------------------------------------------------------------------*/
/**
 * This function sets a bit field within a byte.
 * @param pubByte - byte within which bit will be set/unset
 * @param ubMask - mask for bit to set
 * @param ulShift - bit shift giving bit location
 * @param ulVal - value to set bit to
 *
 **************************************************************************/
static void PRV_Transcoder_SetByteField(UBYTE * pubByte, UBYTE ubMask, USHORT usShift, UBYTE ubVal);

/*-----------------------------------------------------------------------------------*/
/**
 * This function checks the parity of the input byte. In input byte, top bit is parity error bit. If error bit set to 1 there is a parity error, else if it is set to 0 there is no error.
 * @param ubInputByte - input byte
 * @return 1 - parity OK
 * @retrun 0 - parity error
 */
static UBYTE PRV_Transcoder_ubCheckParity(UBYTE ubInputByte);

/*-----------------------------------------------------------------------------------*/
/**
 * PRV_Transcoder_ubConvertParity() examines the input byte and determines whether or 
 * not it has a parity error based on ODD PARITY 
 * (odd parity means most significant bit set to '1'
 * 
 * The upper bit is
 * converted from the parity bit to the parity error bit, meaning the
 * high bit of the output byte is 1 if there was a parity error on the
 * input byte.
 * @param ubInputByte - input byte
 * @return converted byte
 */
static UBYTE PRV_Transcoder_ubConvertParity(UBYTE ubInputByte);

/*-----------------------------------------------------------------------------------*/
/**
 * Output transcoded data to output buffer for forwarding to next process
 * @param ptObj - transcoder 608 data object
 * @param pubChar - pointer to char for writing to buffer
 * @param ulSize - nunber of bytes to write
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_Output(CCM_Transcoder_608ObjectT * ptObj, 
                                                                              UBYTE * pubChar, ULONG ulSize);

/*-----------------------------------------------------------------------------------*/
/**
 * Process 608 byte pair
 * @param ptObj - transcoder 608 data object
 * @param ubByte1 - first byte
 * @param ubByte2 - second byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_Process608BytePair(CCM_Transcoder_608ObjectT * ptObj, 
                                                                                    UBYTE ubByte1, UBYTE ubByte2);

/*-----------------------------------------------------------------------------------*/
/**
 * This function translates a 608 character to a 708 character and outputs it.
 * @param ptObj - transcoder 608 data object
 * @param ubChar - character to process
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessChar(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubChar);

/*-----------------------------------------------------------------------------------*/
/**
 * This function returns the window id from the given row and state.
 * @param ptObj - transcoder 608 data object
 * @param ulRow - row
 * @param tState - transcoder state
 * @return window id
 */
static UBYTE PRV_Transcoder_GetWindowFromRow(CCM_Transcoder_608ObjectT * ptObj, 
                                             UBYTE ubRow, CCM_Transcoder_608StateT tState);

/*-----------------------------------------------------------------------------------*/
/**
 * This function operates on the Preamble Address Codes. NB. The PAC byte is made from the lowest 5 bits of the SECOND byte of the 608 byte pair.
 * @param ptObj - transcoder 608 data object
 * @param ulRow - row
 * @param ubByte2PAC - PAC byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessPAC(CCM_Transcoder_608ObjectT * ptObj, 
                                                              UBYTE ubRow, UBYTE ubByte2PAC);

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 command
 * @param ptObj - transcoder 608 data object
 * @param tCommand - 608 command
 * @param ubWnd - window id
 * @param ulValue - data associated with command
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessCommand(CCM_Transcoder_608ObjectT * ptObj, 
                                                           CCM_Transcoder_SetCommandT tCommand,
                                                           UBYTE ubWnd, UBYTE ubValue);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a DefineWindow command to all windows
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_DefineAllWindows(CCM_Transcoder_608ObjectT * ptObj);

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the special 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessSpecialChar(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/* CQ 62669 
** A3 - EIA 608 Closed Captions transcoder does not support extended characters correctly
*/

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the extended 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedCharA(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/* CQ 62669 
** A3 - EIA 608 Closed Captions transcoder does not support extended characters correctly
*/

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the extended 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedCharB(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);
/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 mid-row commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessMidRowControlCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 background attribute codes
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessBackgroundAttributeCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 extended attribute codes
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedAttributeCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/*-----------------------------------------------------------------------------------*/
/**
 * This function operates on the Misc Control Codes.  These codes are responsible for advancing our state machine, so the state machine is evaluated here.
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessMiscControlCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sequentially calls processing functions based on the supplied command string.
 * @param ptObj - transcoder 608 data object
 * @param pcCmdStr - command string
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_ExecuteCmdstr(CCM_Transcoder_608ObjectT * ptObj, char * pcCmdStr);

#if 0 /* THIS FUNCTION IS NOT USED CURRENTLY - MAY BE USED IN FUTURE? */
/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a delay command.
 * @param ptObj - transcoder 608 data object
 * @param ubTenths - time for delay in tenths of a second
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandSendDelay(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubTenths);
#endif

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a carriage return command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandCarriageReturn(CCM_Transcoder_608ObjectT * ptObj);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a space command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandSpace(CCM_Transcoder_608ObjectT * ptObj);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a backspace command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandBackspace(CCM_Transcoder_608ObjectT * ptObj);

/*-----------------------------------------------------------------------------------*/
/**
 * This function resets the rows.
 * @param ptObj - transcoder 608 data object
 * @param ubWndMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_ResetRows(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubWndMask);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a show window command.
 * @param ptObj - transcoder 608 data object
 * @param ubMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandShowWindow(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubMask);

#ifdef CAPTIONS_DTVLA_USED
/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a center text command.
 * @param ptObj - transcoder 608 data object
 * @param ubMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandCenterText(CCM_Transcoder_608ObjectT * ptObj);
#endif

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a clear window command.
 * @param ptObj - transcoder 608 data object
 * @param ubClearWindowMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandClearWindow(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubClearWindowMask);

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a command (i.e. outputs transcoded command)
 * @param ptObj - transcoder 608 data object
 * @param tCommand - command to send
 * @param ubWnd - window id
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_SendCommand(CCM_Transcoder_608ObjectT * ptObj, 
                                                        CCM_Transcoder_SendCommandT tCommand,
                                                        UBYTE ubWnd);

/*-----------------------------------------------------------------------------------*/
/**
 * This function gets data channel from input byte
 * @param ubB1 - input byte
 * @return eSuccess - successful operation
 */
static UBYTE PRV_Modulator_ubGetDataChan(UBYTE ubB1);

/*-----------------------------------------------------------------------------------*/
/**
 * This function forces data channel to 0
 * @param ubB1 - input byte
 * @return eSuccess - successful operation
 */
static UBYTE PRV_Transcoder_ubForceDataChan0(UBYTE ubB1);
/*--------------------------------------------------------------------------*/
/**
 * Transcodes 608 closed caption data into 708 form
 * @param CCM_Transcoder_608ObjectT   - 608 object
 * @param UBYTE   - Input buffer containing 608 data
 * @return N/A
*/
static void CCS_resetWindow(CCM_Transcoder_608ObjectT * pt608Object, UBYTE window);
/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/* current row count for each window - for indent commands with SetPenLocation's */
static UBYTE f_ubWndCurrentRowCount[CCM_TRANSCODER_MAX_NUMBER_WINDOWS] = {0,0,0,0,0,0,0,0};

/** default window commands */
CCM_Transcoder_WindowCmdsT atDefaultCmds = {
#ifndef CAPTIONS_DTVLA_USED
    {0x98U,0x18U,0x4BU,0x00U,0x60U,0x1FU,0x11U}, /**< DefineWindow */
    {0x91U,0x3FU,0x00U,0x00U},                   /**< SetPenColor */
    {0x90U,0x05U,0x00U},                         /**< SetPenAttr */
    {0x92U,0x00U,0x00U},                         /**< SetPenLocation */
    /* CQ101785  - 608 closed captions default window color  */
    {0x97U,0xC0U,0x00U,0x0CU,0x00U}              /**< setWindowAttr Default Justification Centered */
#else
    {0x98U,0x18U,0x00U,0x00U,0x70U,0x22U,0x02U},   /**< DefineWindow Must be Style 0x02U Top nibble 0 */
    {0x91U,0x3CU,0xC0U,0x00U},                  /**< SetPenColor */
    {0x90U,0x06U,0x18U},                       /**< SetPenAttr */
    {0x92U,0x00U,0x00U},                       /**< SetPenLocation */
    {0x97U,0xC0U,0x00U,0x00U,0x00U}              /**< setWindowAttr Default Justification Left */
#endif    
};

/** EIA608 Captions Transcoder state definitions */
CCM_Transcoder_StateSetupT tStateSetup[e608State_MAX] = 
#ifndef CAPTIONS_DTVLA_USED
{
    { /* eIdle */ 
        {1,1,1,1,1,1,1,1},              /* WndVisible[8] */
        {0,0,0,0,0,0,0,0},              /* WndRowCount[8] */
        0xFF,                           /* ubClearWindowMask */
        0x00,                           /* ubDisplayedMask */
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn1,  "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_NoChange,  ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }                               /* Actions[NUM_608_STATE_INPUTS] */
    },
    { /* eRollUp2 */ 
        {1,0,0,0,0,0,0,0}, 
        {1,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   ""},
        /* RU3 */ {e608State_RollUp3,   "s"},
        /* RU4 */ {e608State_RollUp4,   "s"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_NoChange,  ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* eRollUp3 */ 
        {1,0,0,0,0,0,0,0}, 
        {2,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "s"},
        /* RU3 */ {e608State_RollUp3,   ""},
        /* RU4 */ {e608State_RollUp4,   "s"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_NoChange,  ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* eRollUp4 */ 
        {1,0,0,0,0,0,0,0}, 
        {3,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "s"},
        /* RU3 */ {e608State_RollUp3,   "s"},
        /* RU4 */ {e608State_RollUp4,   ""},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_NoChange,  ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* ePopOn1 */ 
        {1,1,1,1,0,0,0,0}, 
        {0,0,0,0,0,0,0,0}, 
        0x00, 
        0x0F,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  ""},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn1,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    "f"},
        }
    },
    { /* ePopOn2 */ 
        {0,0,0,0,1,1,1,1}, 
        {0,0,0,0,0,0,0,0}, 
        0x00, 
        0xF0,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  ""},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn2,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    "f"},
        }
    },
    { /* ePaintOn1 */ 
        {1,1,1,1,0,0,0,0}, 
        {0,0,0,0,0,0,0,0}, 
        0xF0, 
        0x0F,
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* ePaintOn2 */ 
        {0,0,0,0,1,1,1,1}, 
        {0,0,0,0,0,0,0,0}, 
        0x0F, 
        0xF0,
        {
        /* RCL */ {e608State_PopOn2,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }
    },
    { /* ePaintOn02 */ 
        {1,0,0,0,1,1,1,1}, 
        {3,0,0,0,0,0,0,0}, 
        0x00, 
        0xF1,
        {
        /* RCL */ {e608State_PopOn2,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }
    },
};
#else /* CAPTIONS_DTVLA_USED */
{
    { /* eIdle */ 
        {1,1,1,1,1,1,1,1},              /* WndVisible[8] */
        {0,0,0,0,0,0,0,0},              /* WndRowCount[8] */
        0xFF,                           /* ubClearWindowMask */
        0x00,                           /* ubDisplayedMask */
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  "c"},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_NoChange,  ""},
        /* RU3 */ {e608State_NoChange,  ""},
        /* RU4 */ {e608State_NoChange,  ""},
        /* FON */ {e608State_NoChange,  "c"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }                               /* Actions[NUM_608_STATE_INPUTS] */
    },
    { /* eRollUp2 */ 
        {1,0,0,0,0,0,0,0}, 
        {1,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   ""},
        /* RU3 */ {e608State_RollUp3,   "s"},
        /* RU4 */ {e608State_RollUp4,   "s"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* eRollUp3 */ 
        {1,0,0,0,0,0,0,0}, 
        {2,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "s"},
        /* RU3 */ {e608State_RollUp3,   ""},
        /* RU4 */ {e608State_RollUp4,   "s"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* eRollUp4 */ 
        {1,0,0,0,0,0,0,0}, 
        {3,0,0,0,0,0,0,0}, 
        0x80, 
        0x01,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "s"},
        /* RU3 */ {e608State_RollUp3,   "s"},
        /* RU4 */ {e608State_RollUp4,   ""},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_PaintOn02, "e"},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* ePopOn1 */ 
        {1,1,1,1,0,0,0,0}, 
        {0,0,0,0,0,0,0,0}, 
        0xF0, 
        0x0F,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  "c"},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_NoChange,  ""},
        /* RU3 */ {e608State_NoChange,  ""},
        /* RU4 */ {e608State_NoChange,  ""},
        /* FON */ {e608State_NoChange,  "c"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    "f"},
        }
    },
    { /* ePopOn2 */ 
        {0,0,0,0,1,1,1,1}, 
        {0,0,0,0,0,0,0,0}, 
        0x0F, 
        0xF0,
        {
        /* RCL */ {e608State_NoChange,  ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  "c"},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_NoChange,   ""},
        /* RU3 */ {e608State_NoChange,   ""},
        /* RU4 */ {e608State_NoChange,   ""},
        /* FON */ {e608State_NoChange,  "c"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  "R"},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    "f"},
    }
    },
      { /* ePaintOn1 */ 
        {1,1,1,1,0,0,0,0}, 
        {0,0,0,0,0,0,0,0}, 
        0xF0, 
        0x0F,
        {
        /* RCL */ {e608State_PopOn1,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn2,    ""},
        }
    },
    { /* ePaintOn2 */ 
        {0,0,0,0,1,1,1,1}, 
        {0,0,0,0,0,0,0,0}, 
        0x0F, 
        0xF0,
        {
        /* RCL */ {e608State_PopOn2,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }
    },
    { /* ePaintOn02 */ 
        {1,0,0,0,1,1,1,1}, 
        {3,0,0,0,0,0,0,0}, 
        0x00, 
        0xF1,
        {
        /* RCL */ {e608State_PopOn2,    ""},
        /* BS  */ {e608State_NoChange,  "b"},
        /* AOF */ {e608State_NoChange,  ""},
        /* AON */ {e608State_NoChange,  ""},
        /* DER */ {e608State_NoChange,  ""},
        /* RU2 */ {e608State_RollUp2,   "en"},
        /* RU3 */ {e608State_RollUp3,   "en"},
        /* RU4 */ {e608State_RollUp4,   "en"},
        /* FON */ {e608State_NoChange,  "s"},
        /* RDC */ {e608State_NoChange,  ""},
        /* TR  */ {e608State_Idle,      ""},
        /* RTD */ {e608State_Idle,      ""},
        /* EDM */ {e608State_NoChange,  "e"},
        /* CR  */ {e608State_NoChange,  ""},
        /* ENM */ {e608State_NoChange,  "n"},
        /* EOC */ {e608State_PopOn1,    ""},
        }
    }
};
#endif

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*-----------------------------------------------------------------------------------*/
/**
 * This function gets data channel from input byte
 * @param ubB1 - input byte
 * @return eSuccess - successful operation
 */
static UBYTE PRV_Modulator_ubGetDataChan(UBYTE ubB1)
{
    return (((ubB1) >> 3) & 1);
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function forces data channel to 0
 * @param ubB1 - input byte
 * @return eSuccess - successful operation
 */
static UBYTE PRV_Transcoder_ubForceDataChan0(UBYTE ubB1)
{
    return ((ubB1) & 0xF7);
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function checks the parity of the input byte. In input byte, top bit is parity error bit. 
 * If error bit set to 1 there is a parity error, else if it is set to 0 there is no error.
 *
 * @param ubInputByte - input byte
 * @return 1 - parity OK
 * @return 0 - parity error
 */
static UBYTE PRV_Transcoder_ubCheckParity(UBYTE ubInputByte)
{
    /* mask off top bit, left shift 7 places to lowest posn then inverse */
    return !((ubInputByte & 0x80) >> 7);
}

/*-----------------------------------------------------------------------------------*/
/**
 * PRV_Transcoder_ubConvertParity() examines the input byte and determines whether or not it has a 
 * parity error based on ODD PARITY (odd parity means there is an odd number of '1' bits in the 8-bit byte).
 *
 * @param ubInputByte - input byte
 * @return converted byte
 */
static UBYTE PRV_Transcoder_ubConvertParity(UBYTE ubInputByte)
{
    return(ubInputByte & 0x7F);
}

/*------------------------------------------------------------------------*/
/**
 * This function sets a bit field within a byte.
 * @param pubByte - byte within which bit will be set/unset
 * @param ubMask - mask for bit to set
 * @param ulShift - bit shift giving bit location
 * @param ulVal - value to set bit to
 *
 **************************************************************************/
static void PRV_Transcoder_SetByteField(UBYTE * pubByte, UBYTE ubMask, USHORT usShift, UBYTE ubVal)
{
    *pubByte &= ~ ubMask;
    *pubByte |= (ubMask & (ubVal << usShift));
}

/*-----------------------------------------------------------------------------------*/
/**
 * Output transcoded data to output buffer for forwarding to next process
 * @param ptObj - transcoder 608 data object
 * @param pubChar - pointer to char for writing to buffer
 * @param ulSize - nunber of bytes to write
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_Output(CCM_Transcoder_608ObjectT * ptObj, UBYTE * pubChar, ULONG ulSize)
{
    CCS_ReturnT tRetVal = eSuccess;
    
    tRetVal = CCM_CCByteBufferWriteChunk(ptObj->ptOutBuf, ulSize, pubChar);

    if (tRetVal != eSuccess)
    {
        return eErrorCommandNotDone;
    }

    return eSuccess;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function resets the rows.
 * @param ptObj - transcoder 608 data object
 * @param ubWndMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_ResetRows(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubWndMask)
{
    ULONG ubWnd;
    UBYTE ubMask;

    for ( ubWnd=0, ubMask=1 ; ubWnd < 8; ubWnd++, ubMask <<= 1 )
    {
        if ( ubMask & ubWndMask )
        {
            ptObj->atWndInfo[ubWnd].ubIsRowAssigned = 0;
        }
    }

    return eSuccess;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a show window command.
 * @param ptObj - transcoder 608 data object
 * @param ubMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandShowWindow(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubMask)
{
    CCS_ReturnT tRetVal = eSuccess;
    static UBYTE ubShowWndCmd[2] = {0x89, 0x00};

    ubShowWndCmd[1] = ubMask;

    tRetVal = PRV_Transcoder_Output(ptObj, ubShowWndCmd, 2);

    return tRetVal;
}

#ifdef CAPTIONS_DTVLA_USED
/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a center text command.
 * @param ptObj - transcoder 608 data object
 * @param ubMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandCenterText(CCM_Transcoder_608ObjectT * ptObj)
{
    CCS_ReturnT tRetVal = eSuccess;
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_CenterText, ptObj->ubCurrentWindow);
    return tRetVal;
}
#endif

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a clear window command.
 * @param ptObj - transcoder 608 data object
 * @param ubClearWindowMask - mask for window id's to clear (lowest 8 bits represent window id's 0 - 7 )
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandClearWindow(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubClearWindowMask)
{
    CCS_ReturnT tRetVal = eSuccess;
    static UBYTE ubClrWndCmd[2] = {0x8C, 0x00};
    UBYTE window;

    /* ubClearWindowMask is used to detail which window (of the 8) is to be cleared with this command. */
    /* For example, each bit in the mask byte represents one window (i.e. bit position 4 = window 4) */
    /* and bit set to 1 means clear that window, bit set to 0 means leave that window unaffected. */
    /* Hence, mask 0x10100000 means clear windows 7 and 5 only. */

    /* 708 clear windows command: */
    /* Command:     0x88            1   0   0   0   1   0   0   0 */
    /* Mask:    ubClearWindowMask   w7  w6  w5  w4  w3  w2  w1  w0 where wX => window id X */

    ubClrWndCmd[1] = ubClearWindowMask;

    tRetVal = PRV_Transcoder_Output(ptObj, ubClrWndCmd, 2);

    /* Reset windows justification left */
    for(window = 0;window < 8;window++)
    {
        if(ubClearWindowMask & (1 << window))
        {   
            CCS_resetWindow(ptObj, window);
        }
    }

    if (tRetVal == eSuccess)
    {
        tRetVal = PRV_Transcoder_ResetRows(ptObj, ubClearWindowMask);
    }

    return tRetVal;
}

#if 0 /* THIS FUNCTION IS NOT USED CURRENTLY - MAY BE USED IN FUTURE? */
/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a delay command.
 * @param ptObj - transcoder 608 data object
 * @param ubTenths - time for delay in tenths of a second
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandSendDelay(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubTenths)
{
    CCS_ReturnT tRetVal = eSuccess;
    static UBYTE ubDelayCmd[2] = {0x8d, 0x00};

    ubDelayCmd[1] = ubTenths;

    tRetVal = PRV_Transcoder_Output(ptObj, ubDelayCmd, sizeof(ubDelayCmd));

    return tRetVal;
}
#endif

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a carriage return command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandCarriageReturn(CCM_Transcoder_608ObjectT * ptObj)
{
    CCS_ReturnT tRetVal = eErrorBadParameter;
    UBYTE ubCR = 0x0d;

    if (ptObj != NULL)
    {
        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_Transcoder_CommandCarriageReturn", "state %d, data 0x%x", ptObj->tState,ubCR));

        tRetVal = PRV_Transcoder_Output(ptObj, &ubCR, 1);

        if ((ptObj->tState == e608State_RollUp2) || (ptObj->tState == e608State_RollUp3) || (ptObj->tState == e608State_RollUp4))
        {
            if (f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] < tStateSetup[ptObj->tState].WndRowCount[ptObj->ubCurrentWindow])
            {
                f_ubWndCurrentRowCount[ptObj->ubCurrentWindow]++;
            }
        }

        if (tRetVal == eSuccess)
        {
            ptObj->ulBeginLine = 1;
        }
    }
    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a space command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandSpace(CCM_Transcoder_608ObjectT * ptObj)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubSP = 0x20;
    
    tRetVal = PRV_Transcoder_Output(ptObj, &ubSP, 1);

    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a backspace command.
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_CommandBackspace(CCM_Transcoder_608ObjectT * ptObj)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubBS = 0x08;

    tRetVal = PRV_Transcoder_Output(ptObj, &ubBS, 1);

    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function translates a 608 character to a 708 character and outputs it.
 * @param ptObj - transcoder 608 data object
 * @param ubChar - character to process
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessChar(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubChar)
{
    CCS_ReturnT tRetVal = eSuccess;
    ULONG ubWnd;
    UBYTE ubOutChar;

    /* check current data channel versus the selected channel */
    if ( ptObj->ulCurrentDataChan != ptObj->ulSelectedDataChan )
    {
        return eErrorCommandNotDone;
    }

#ifdef CAPTIONS_DTVLA_USED
    /* There should not be a non-standard 608B character here but sometimes they are added by mistake by */
    /* the subtitle generator. Legacy Galaxy box removes them so we have to do the same */
    /* NULLs are normal and used to pad a 608 pair with only one character, let them through */
    if((ubChar != 0x00u) && ((ubChar < 0x20u) || (ubChar > 0x7fu)))
    {
        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_Transcoder_ProcessChar", "ERROR - Unexpected non-standard 608B character 0x%02x removed from window %d", ubChar, ptObj->ubCurrentWindow));
        return eSuccess;
    }
#endif

    if ( ptObj->ulBeginLine )
    {
        /* tRetVal = PRV_Transcoder_CommandSpace(ptObj); */
        ptObj->ulBeginLine = 0;

        ubWnd = ptObj->ubCurrentWindow;
        if ( tStateSetup[ptObj->tState].WndVisible[ubWnd] )
        {
            tRetVal = PRV_Transcoder_CommandShowWindow(ptObj, (unsigned char)(1<<ubWnd));
        }
    }
    
    switch (ubChar)
    {
        /* EIA/CEA-608-B defines a character code set that differs very slightly from ISO8859-1 .*/
        /* Map here those 608 codes to their equivalent 8859-1 codes given the character table */
        /* defined in EIA/CEA-608-B (October 2000 Pg. 65). */
        case 0x2A:
            ubOutChar = 0xE1; 
            break;
        case 0x5C: 
            ubOutChar = 0xE9; 
            break;
        case 0x5E: 
            ubOutChar = 0xED; 
            break;
        case 0x5F: 
            ubOutChar = 0xF3; 
            break;
        case 0x60: 
            ubOutChar = 0xFA; 
            break;
        case 0x7B: 
            ubOutChar = 0xE7; 
            break;
        case 0x7C: 
            ubOutChar = 0xF7; 
            break;
        case 0x7D: 
            ubOutChar = 0xD1; 
            break;
        case 0x7E: 
            ubOutChar = 0xF1; 
            break;

        case 0x7F:
            /* the solid block is a 2-byte code in 708 */
            ubOutChar = 0x10;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubOutChar, 1);
            ubOutChar = 0x30;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubOutChar, 1);
            return tRetVal;
        default:
            ubOutChar = ubChar;
            break;
    }

    /*
     * send it out
     */
    tRetVal = PRV_Transcoder_Output(ptObj, &ubOutChar, 1);

    return tRetVal;
    
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function returns the window id from the given row and state
 * @param ptObj - transcoder 608 data object
 * @param ulRow - row
 * @param tState - transcoder state
 * @return window id
 */
static UBYTE PRV_Transcoder_GetWindowFromRow(CCM_Transcoder_608ObjectT * ptObj, 
                                             UBYTE ubRow, CCM_Transcoder_608StateT tState)
{
    UBYTE ubWnd;
    UBYTE ubOffset;

    if ( tState == e608State_PopOn2 || tState == e608State_PaintOn1)
    {
        ubOffset = 0;
    }
    else
    {
        ubOffset = 4;
    }

    for ( ubWnd = ubOffset; ubWnd < ubOffset+4; ubWnd++ )
    {
        if (ptObj->atWndInfo[ubWnd].ubIsRowAssigned && (ptObj->atWndInfo[ubWnd].ubRowAssigned == ubRow))
        {
            /* already have a wnd assigned to this row */
            return(ubWnd);
        }
    }

    for ( ubWnd = ubOffset; ubWnd < ubOffset+4; ubWnd++ )
    {
        if ( ! ptObj->atWndInfo[ubWnd].ubIsRowAssigned )
        {
            ptObj->atWndInfo[ubWnd].ubIsRowAssigned = 1 ;
            ptObj->atWndInfo[ubWnd].ubRowAssigned = ubRow ;
            return(ubWnd);
        }
    }

    return (0);
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 command
 * @param ptObj - transcoder 608 data object
 * @param tCommand - 608 command
 * @param ubWnd - window id
 * @param ulValue - data associated with command
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessCommand(CCM_Transcoder_608ObjectT * ptObj, 
                                                 CCM_Transcoder_SetCommandT tCommand,
                                                 UBYTE ubWnd, 
                                                 UBYTE ubValue)
{
    switch (tCommand)
    {
    case eSetCommand_SetFgColor:
        /* pen colour is lowest 6 bits (RGB) of byte SetPenColor[1] */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenColor[1], 0x3F, 0, ubValue);
        break;
    case eSetCommand_SetPenLocation:
        /* added row count held value to SetPenLocation for roll-ups */
        if ((ptObj->tState == e608State_RollUp2) || (ptObj->tState == e608State_RollUp3) || (ptObj->tState == e608State_RollUp4))
        {
            /* row count is first byte */
            PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenLocation[1], 0x0F, 0, f_ubWndCurrentRowCount[ptObj->ubCurrentWindow]);
            /* column count is second byte */
            PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenLocation[2], 0x3F, 0, ubValue);
        }
        else
        {
            /* row count is first byte */
            PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenLocation[1], 0x0F, 0, 0);
            /* column count is second byte */
            PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenLocation[2], 0x3F, 0, ubValue);
        }
        break;
    case eSetCommand_SetVisible:
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubDefineWindow[1], 0x20, 5, ubValue);
        break;
    case eSetCommand_SetRowCount:
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubDefineWindow[4], 0x0F, 0, ubValue);
        break;
    case eSetCommand_SetUnderline:
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenAttr[2], 0x40, 6, ubValue);
        break;
    case eSetCommand_SetFgOpacity:
        /* pen opacity (flash etc) is highest 2 bits of byte SetPenColor[1] */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenColor[1], 0xC0, 6, ubValue);
        break;
    case eSetCommand_SetItalics:
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenAttr[2], 0x80, 7, ubValue);
        break;
    case eSetCommand_SetAnchorRow:

#ifdef CAPTIONS_DTVLA_USED
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubDefineWindow[2],
                        0x7FU, 0U, CUSTOM_VERTICAL_ANCHOR_OFFSET + ubValue);
#else
        /* Regular mapping to 708 posn */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubDefineWindow[2],
                                    0x7FU, 0U, (UBYTE)(ubValue * (cyGrid75/cy15)));
#endif
        break;
    case eSetCommand_SetBgColor:
        /* pen bg colour is lowest 6 bits (RGB) of byte SetPenColor[2] */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenColor[2], 0x3F, 0, ubValue);
        break;
    case eSetCommand_SetBgOpacity:
        /* pen bg opacity (flash etc) is highest 2 bits of byte SetPenColor[2] */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetPenColor[2], 0xC0, 6, ubValue);
        break;
    case eSetCommand_Justification:
        /* Center Text Attribute */
        PRV_Transcoder_SetByteField(&ptObj->atCmds[ubWnd].ubSetWindowAttr[3], 0x03,0,ubValue);
        break;
    default:
        break;
    }

    return eSuccess;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a DefineWindow command to all windows
 * @param ptObj - transcoder 608 data object
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_DefineAllWindows(CCM_Transcoder_608ObjectT * ptObj)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWndNum;

    /*
     * first hide windows
     */
    for ( ubWndNum=0; ubWndNum < CCM_TRANSCODER_MAX_NUMBER_WINDOWS; ubWndNum++ )
    {
        if ( ! tStateSetup[ptObj->tState].WndVisible[ubWndNum] )
        {
            tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_DefineWindow, ubWndNum);
        }
    }

    /*
     * then show windows
     */
    for ( ubWndNum=0; ubWndNum < CCM_TRANSCODER_MAX_NUMBER_WINDOWS; ubWndNum++ )
    {
        if ( tStateSetup[ptObj->tState].WndVisible[ubWndNum] )
        {
            tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_DefineWindow, ubWndNum);
        }
    }

    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the special 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessSpecialChar(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    static UBYTE ubSpecialChar[] = {0xAE,0xB0,0xBD,0xBF,0x39,0xA2,0xA3,0x7F,0xE0,0x20,0xE8,0xE2,0xEA,0xEE,0xF4,0xFB};

    if ( ptObj->ulBeginLine )
    {
        UBYTE ubWnd;
        
        /* tRetVal = PRV_Transcoder_CommandSpace(ptObj); */
        ptObj->ulBeginLine = 0;

        ubWnd = ptObj->ubCurrentWindow;
        if ( tStateSetup[ptObj->tState].WndVisible[ubWnd] )
        {
            tRetVal = PRV_Transcoder_CommandShowWindow(ptObj, (unsigned char)(1<<ubWnd));
        }
    }

    if ( (ubByte2 & 0xF0) == 0x30 )
    {
        ubByte2 = ubSpecialChar[ubByte2 & 0x0F];
        if ( ubByte2 < 0x40 )
        {
            UBYTE ubExt1 = 0x10 ;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubExt1, 1);
        }
        tRetVal = PRV_Transcoder_Output(ptObj, &ubByte2, 1);
    }

    return tRetVal;
}

/* CQ 62669 
** A3 - EIA 608 Closed Captions transcoder does not support extended characters correctly
*/

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the Extended 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedCharA(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;

    static USHORT ubCharA[] = { 0x00C1,0x00C9,0x00D3,0x00DA,0x00DC,0x00FC,0x0027,0x00A1,
                                0x002A,0x0027,0x807D,0x00A9,0x803D,0x003F,0x8033,0x8034};
    static USHORT ubCharB[] = { 0x00C0,0x00C2,0x00C7,0x00C8,0x00CA,0x00CB,0x00EB,0x00CE,
                                0x00CF,0x00EF,0x00D4,0x00D9,0x00F9,0x00DB,0x00AB,0x00BB};

    if ( ptObj->ulBeginLine )
    {
        UBYTE ubWnd;
        
        ptObj->ulBeginLine = 0;

        ubWnd = ptObj->ubCurrentWindow;
        if ( tStateSetup[ptObj->tState].WndVisible[ubWnd] )
        {
            tRetVal = PRV_Transcoder_CommandShowWindow(ptObj, (unsigned char)(1<<ubWnd));
        }
    }

    if ( (ubByte2 & 0xF0) == 0x20 )
    {
#ifndef CAPTIONS_DTVLA_USED
        /* DTVLA subtitling spec states: */
        /* Specification Of Subtitling for Galaxy Latin America */
        /* Project Version 2.2 October 5, 1997 */
        /* Section 2.7 Constraints Of Sub-title Bitstreams */
        /* 5) An additional character should not be sent before an extended character. */
        /* This overrides standard 608 practice of sending a backspace before an extended character */

        /* Back Space First */
        UBYTE ubExt1 = 0x08;
        tRetVal = PRV_Transcoder_Output(ptObj, &ubExt1, 1);
#endif
  
        if ((ubCharA[ubByte2 & 0x0F]) & 0x8000)
        {
            /* Unicode prefix */
            UBYTE ubUnicodeExt1 = 0x10;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubUnicodeExt1, 1);
        }

        ubByte2 = (UBYTE) (ubCharA[ubByte2 & 0x0F] & 0x00ff);

        tRetVal = PRV_Transcoder_Output(ptObj, &ubByte2, 1);
    }
    else if ( (ubByte2 & 0xF0) == 0x30 )
    {

#ifndef CAPTIONS_DTVLA_USED
        /* Back Space First */
        UBYTE ubExt1 = 0x08;
        tRetVal = PRV_Transcoder_Output(ptObj, &ubExt1, 1);
#endif

        if ((ubCharB[ubByte2 & 0x0F]) & 0x8000)
        {
            /* Unicode prefix */
            UBYTE ubUnicodeExt1 = 0x10;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubUnicodeExt1, 1);
        }

        ubByte2 = (UBYTE) (ubCharB[ubByte2 & 0x0F] & 0x00ff);

        tRetVal = PRV_Transcoder_Output(ptObj, &ubByte2, 1);
    }
 
    return tRetVal;
}

/* CQ 62669 
** A3 - EIA 608 Closed Captions transcoder does not support extended characters correctly
*/

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes one of the Extended 608 commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedCharB(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;

    static USHORT ubCharA[] = { 0x00C3,0x00E3,0x00CD,0x00CC,0x00EC,0x00D2,0x00F2,0x00D5,
                                0x00F5,0x007B,0x007D,0x005C,0x005E,0x005F,0x007C,0x007E};
    static USHORT ubCharB[] = { 0x00C4,0x00E4,0x00D6,0x00F6,0x00DF,0x00A5,0x00A4,0x00A6,
                                0x00C5,0x00E5,0x00D8,0x00F8,0x807F,0x807B,0x807E,0x807C};

    if ( ptObj->ulBeginLine )
    {
        UBYTE ubWnd;
        
        ptObj->ulBeginLine = 0;

        ubWnd = ptObj->ubCurrentWindow;
        if ( tStateSetup[ptObj->tState].WndVisible[ubWnd] )
        {
            tRetVal = PRV_Transcoder_CommandShowWindow(ptObj, (unsigned char)(1<<ubWnd));
        }
    }

    if ( (ubByte2 & 0xF0) == 0x20 )
    {
#ifndef CAPTIONS_DTVLA_USED
        /* Back Space First */
        UBYTE ubExt1 = 0x08;
        tRetVal = PRV_Transcoder_Output(ptObj, &ubExt1, 1);
#endif
  
        if ((ubCharA[ubByte2 & 0x0F]) & 0x8000)
        {
            /* Unicode prefix */
            UBYTE ubUnicodeExt1 = 0x10;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubUnicodeExt1, 1);
        }

        ubByte2 = (UBYTE) (ubCharA[ubByte2 & 0x0F] & 0x00ff);

        tRetVal = PRV_Transcoder_Output(ptObj, &ubByte2, 1);
    }
    else if ( (ubByte2 & 0xF0) == 0x30 )
    {
#ifndef CAPTIONS_DTVLA_USED
        /* Back Space First */
        UBYTE ubExt1 = 0x08;
        tRetVal = PRV_Transcoder_Output(ptObj, &ubExt1, 1);
#endif

        if ((ubCharB[ubByte2 & 0x0F]) & 0x8000)
        {
            /* Unicode prefix */
            UBYTE ubUnicodeExt1 = 0x10;
            tRetVal = PRV_Transcoder_Output(ptObj, &ubUnicodeExt1, 1);
        }

        ubByte2 = (UBYTE) (ubCharB[ubByte2 & 0x0F] & 0x00ff);

        tRetVal = PRV_Transcoder_Output(ptObj, &ubByte2, 1);
    }
 
    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function sends a command (i.e. outputs transcoded command)
 * @param ptObj - transcoder 608 data object
 * @param tCommand - command to send
 * @param ubWnd - window id
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_SendCommand(CCM_Transcoder_608ObjectT * ptObj, 
                                                        CCM_Transcoder_SendCommandT tCommand,
                                                        UBYTE ubWnd)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubCmd = 0;

    switch (tCommand)
    {
    case eSendCommand_PenLocation:
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetPenLocation, sizeof(ptObj->atCmds[ubWnd].ubSetPenLocation));
        break;
    case eSendCommand_PenAttributes:
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetPenAttr, sizeof(ptObj->atCmds[ubWnd].ubSetPenAttr));
        break;
    case eSendCommand_PenColor:
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetPenColor, sizeof(ptObj->atCmds[ubWnd].ubSetPenColor));
        break;
    case eSendCommand_DefineWindow:
        CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_Transcoder_SendCommand","SendCommand - DefineWindow:: current state %d, row count %d",
                ptObj->tState, tStateSetup[ptObj->tState].WndRowCount[ubWnd]));

        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetVisible, ubWnd, (UBYTE)(tStateSetup[ptObj->tState].WndVisible[ubWnd] && ptObj->atWndInfo[ubWnd].ubIsRowAssigned)) ;
        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetRowCount, ubWnd, tStateSetup[ptObj->tState].WndRowCount[ubWnd]) ;
         /*
          * then, send it
          */
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubDefineWindow, sizeof(ptObj->atCmds[ubWnd].ubDefineWindow));

        /* The default window style is overridden with window and pen attributes */
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetWindowAttr, sizeof(ptObj->atCmds[ubWnd].ubSetWindowAttr));
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetPenColor, sizeof(ptObj->atCmds[ubWnd].ubSetPenColor));
         break;
    case eSendCommand_SetCurrentWindow:
        ubCmd = 0x80;
        ubCmd |= ubWnd;
        tRetVal = PRV_Transcoder_Output(ptObj, &ubCmd, sizeof(ubCmd));
        break;
    case eSendCommand_CenterText:
        /* Centre Text Define Window Command */
        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_Justification, ubWnd, eCentre);
        tRetVal = PRV_Transcoder_Output(ptObj, ptObj->atCmds[ubWnd].ubSetWindowAttr, sizeof(ptObj->atCmds[ubWnd].ubSetWindowAttr));
         break;
    default:
        break;
    }

    return tRetVal;
}

/*-----------------------------------------------------------------------------------*/
/**
 * This function operates on the Preamble Address Codes. NB. The PAC byte is made from the lowest 5 bits of the SECOND byte of the 608 byte pair.
 * @param ptObj - transcoder 608 data object
 * @param ulRow - row
 * @param ubByte2PAC - 2nd byte of PAC coding pair
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessPAC(CCM_Transcoder_608ObjectT * ptObj, 
                                                                                   UBYTE ubRow, UBYTE ubByte2PAC)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWnd = 0;
    ULONG ulPenLocation = 0;
    BOOLEAN ignoreRow = FALSE;

    if (   (ptObj->tState == e608State_RollUp2)
        || (ptObj->tState == e608State_RollUp3)
        || (ptObj->tState == e608State_RollUp4) ) 
    {
        ubWnd = 0U;

        if (   ((ptObj->tState == e608State_RollUp2) && (ubRow < 2U))
            || ((ptObj->tState == e608State_RollUp3) && (ubRow < 3U))
            || ((ptObj->tState == e608State_RollUp4) && (ubRow < 4U)) )
        {
            /* CQ121339 - Row position too high for current size of Roll-Up. Ignore row portion of PAC */
            ignoreRow = TRUE;

            CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_Transcoder_ProcessPAC", "ubrow: %d is too big for roll up mode %d - ignoring row pac", ubRow, ptObj->tState));
        }     
    }
    else
    {
        ubWnd = PRV_Transcoder_GetWindowFromRow(ptObj, ubRow, ptObj->tState);
    }

    ptObj->ubCurrentWindow = ubWnd;

    tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgOpacity, ubWnd, 0);
    tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetItalics, ubWnd, 0);
    if (ignoreRow != TRUE)
    {
        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetAnchorRow, ubWnd, ubRow);
    }
    ptObj->atWndInfo[ubWnd].ubIsRowAssigned = 1;

    /* parse PAC commands as given on page 109 of EIA/CEA-608-B. */
    switch ( ubByte2PAC )
    {
        /* colour and italic command codes */
        case 0x00:
        case 0x01:
            /* white */
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eWhite);
            break;
        case 0x02:
        case 0x03:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eGreen);
            break;
        case 0x04:
        case 0x05:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eBlue);
            break;
        case 0x06:
        case 0x07:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eCyan);
            break;
        case 0x08:
        case 0x09:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eRed);
            break;
        case 0x0A:
        case 0x0B:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eYellow);
            break;
        case 0x0C:
        case 0x0D:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eMagenta);
            break;
        case 0x0E:
        case 0x0F:
            /* white and italics */
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eWhite);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetItalics, ubWnd, 1);
            break;

        /* indent command codes */
        /* NB. 608 spec states that for all indent codes colour must be set to white */
        /* underline status as worked out previously. */
        case 0x10:
        case 0x11:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 0);
                ulPenLocation = 1;
            }
            break;
        case 0x12:
        case 0x13:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 4);
                ulPenLocation = 1;
            }
            break;
        case 0x14:
        case 0x15:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 8);
                ulPenLocation = 1;
            }
            break;
        case 0x16:
        case 0x17:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd,12);
                ulPenLocation = 1;
            }
            break;
        case 0x18:
        case 0x19:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 16);
                ulPenLocation = 1;
            }
            break;
        case 0x1A:
        case 0x1B:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 20);
                ulPenLocation = 1;
            }
            break;
        case 0x1C:
        case 0x1D:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 24);
                ulPenLocation = 1;
            }
            break;
        case 0x1E:
        case 0x1F:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, CC_DEFAULT_COLOUR);
                tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetPenLocation, ubWnd, 28);
                ulPenLocation = 1;
            }
            break;
        default:
            break;
    }


    /* having set the appropriate bits for the selected command code, send the data to the output */
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_DefineWindow, ubWnd);

    /* if pen location has been set, send that setting to transcoder output */
    if ( ulPenLocation )
    {
        tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenLocation, ubWnd);
    }

    /* The lowest bit of second byte (pf coding pair) represents the underline status, 1 = underlined, 0 = not underlined*/
    if (ubByte2PAC & 0x01)
    {
        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
        /* Keep Track Of The Underline */
        ptObj->atWndInfo[ubWnd].ubUnderlineEnabled = 0;
    }    
    else
    {
        tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 0);
        /* Keep Track Of The Underline */
        ptObj->atWndInfo[ubWnd].ubUnderlineEnabled = 0;
    }

    /* apply a backspace before the foreground attribute codes are processed */
    tRetVal = PRV_Transcoder_CommandBackspace(ptObj);

    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenColor, ubWnd);
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenAttributes, ubWnd);


    /* set beginning line to 1 */
    ptObj->ulBeginLine = 1;

    return tRetVal;

}

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 mid-row commands
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessMidRowControlCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWnd = ptObj->ubCurrentWindow;

    /* set both underline and italics disabled to start with */
    tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 0);
    tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetItalics, ubWnd, 0);

    /* handle mid-row code to set colour and/or underline and/or italic */
    /* see EIA/CEA-608 spec for more details */
    switch (ubByte2)
    {
        case 0x20:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eWhite);
            break;
        case 0x21:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eWhite);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x22:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eGreen);
            break;
        case 0x23:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eGreen);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x24:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eBlue);
            break;
        case 0x25:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eBlue);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x26:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eCyan);
            break;
        case 0x27:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eCyan);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x28:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eRed);
            break;
        case 0x29:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eRed);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x2A:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eYellow);
            break;
        case 0x2B:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eYellow);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x2C:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eMagenta);
            break;
        case 0x2D:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eMagenta);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        case 0x2E:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetItalics, ubWnd, 1) ;
            break;
        case 0x2F:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetItalics, ubWnd, 1) ;
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            break;
        default:
            break;
    }

    if ( !ptObj->ulBeginLine )
    {
        tRetVal = PRV_Transcoder_CommandSpace(ptObj);
    }

    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenColor, ubWnd);
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenAttributes, ubWnd);

    /* apply a backspace before the background attribute codes are processed */

    if(ptObj->atWndInfo[ubWnd].ubUnderlineEnabled == 1)
    {
        tRetVal = PRV_Transcoder_CommandBackspace(ptObj);

        if ( !ptObj->ulBeginLine )
        {
            tRetVal = PRV_Transcoder_CommandSpace(ptObj);
        }
    }

    /* toggel Undrline Control */
    if(ubByte2 & 0x01)
    {
        ptObj->atWndInfo[ubWnd].ubUnderlineEnabled = 1;
    }
    else
    {
        ptObj->atWndInfo[ubWnd].ubUnderlineEnabled = 0;
    }
    
    return tRetVal;

}

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 background attribute codes
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessBackgroundAttributeCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWnd = ptObj->ubCurrentWindow;
    
    /* set background opaque to start with */
    tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eSolid);

    /* handle code to set bg colour and bg opacity */
    /* see EIA/CEA-608 spec for more details */
    switch (ubByte2)
    {
        case 0x20:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eWhite);
            break;
        case 0x21:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eWhite);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x22:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eGreen);
            break;
        case 0x23:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eGreen);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x24:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eBlue);
            break;
        case 0x25:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eBlue);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x26:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eCyan);
            break;
        case 0x27:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eCyan);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x28:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eRed);
            break;
        case 0x29:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eRed);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x2A:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eYellow);
            break;
        case 0x2B:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eYellow);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x2C:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eMagenta);
            break;
        case 0x2D:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eMagenta);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        case 0x2E:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eBlack);
            break;
        case 0x2F:
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eBlack);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTranslucent);
            break;
        default:
            break;
    }
    
    /* apply a backspace before the background attribute codes are processed */
    tRetVal = PRV_Transcoder_CommandBackspace(ptObj);

    /* send background attribute codes */
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenColor, ubWnd);
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenAttributes, ubWnd);

    if ( !ptObj->ulBeginLine )
    {
        tRetVal = PRV_Transcoder_CommandSpace(ptObj);
    }

    return tRetVal;

}

/*-----------------------------------------------------------------------------------*/
/**
 * This function processes the 608 extended attribute codes
 * @param ptObj - transcoder 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessExtendedAttributeCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWnd = ptObj->ubCurrentWindow;
    BOOLEAN commandSubmit = FALSE;

    /* handle code to set bg opacity or foreground colour */
    /* see EIA/CEA-608 spec for more details */
    switch (ubByte2)
    {
        case 0x21:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {        
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
            }
            break;
        case 0x22:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {        
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
            }
            break;
        case 0x23:
#ifdef CAPTIONS_DTVLA_USED
            /* Ignore Indent Commands if text is centred */
            if((ptObj->atCmds[ubWnd].ubSetWindowAttr[3] & 0x03) != eCentre)
#endif
            {        
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
            }
            break;            
        case 0x2D:
            /* bg opacity transparent */
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgOpacity, ubWnd, eTransparent);
            commandSubmit = TRUE;
            break;
        case 0x2E:
            /* fg black */
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eBlack);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eWhite);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 0);
            commandSubmit = TRUE;
            break;
        case 0x2F:
            /* fg black and underlined */
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetFgColor, ubWnd, eBlack);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetBgColor, ubWnd, eWhite);
            tRetVal = PRV_Transcoder_ProcessCommand(ptObj, eSetCommand_SetUnderline, ubWnd, 1);
            commandSubmit = TRUE;
            break;
        default:
            break;
    }
    
    if(commandSubmit == TRUE)
    {
    /* apply a backspace before the background attribute codes are processed */
    tRetVal = PRV_Transcoder_CommandBackspace(ptObj);

    /* send extended attribute code */
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenColor, ubWnd);
    tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_PenAttributes, ubWnd);
    tRetVal = PRV_Transcoder_CommandSpace(ptObj);
    }

    return tRetVal;

}


/*-----------------------------------------------------------------------------------*/
/**
 * This function sequentially calls processing functions based on the supplied command string.
 * @param ptObj - transcoder 608 data object
 * @param pcCmdStr - command string
 * @return eSuccess - successful operation
 */
static CCS_ReturnT PRV_Transcoder_ExecuteCmdstr(CCM_Transcoder_608ObjectT * ptObj, char * pcCmdStr)
{
    CCS_ReturnT tRetVal = eSuccess;
    char * p;
    
    for ( p=pcCmdStr ; *p ; p++ )
    {
        switch ( *p )
        {
            case 'e':
                /* erase displayed memory */
                tRetVal = PRV_Transcoder_CommandClearWindow(ptObj, tStateSetup[ptObj->tState].ubDisplayedMask);
                //CC_SetPopOn_ControlCommands(0x2C, TRUE);
                break;
            case 'n':
                /* erase non-displayed memory */
                tRetVal = PRV_Transcoder_CommandClearWindow(ptObj, (unsigned char)(~(tStateSetup[ptObj->tState].ubDisplayedMask)));
                //CC_SetPopOn_ControlCommands(0x2E, TRUE);
                break;
            case 'R':
                tRetVal = PRV_Transcoder_CommandCarriageReturn(ptObj);
                break;
            case 's':
                tRetVal = PRV_Transcoder_CommandSpace(ptObj);
                break;
            case 'b':
                tRetVal = PRV_Transcoder_CommandBackspace(ptObj);
                break;
            case 'f':
                tRetVal = PRV_Transcoder_CommandShowWindow(ptObj, tStateSetup[ptObj->tState].ubDisplayedMask);
                break;
#ifdef CAPTIONS_DTVLA_USED
            case 'c':
                tRetVal = PRV_Transcoder_CommandCenterText(ptObj);
                break;
#endif
            default:
                break;
        }
    }

    return tRetVal;
    
}

#if 0 /* Tuttu */
void CC_SetPopOn_ControlCommands(UBYTE ubByte2, BOOLEAN set)
{
    /* setting PopOn display mode constuct commands*/
    switch(ubByte2)
    {
        case 0x2E:
            cc_PopOn.Control_Command_ENM = set;
            break;
        case 0x20:
            cc_PopOn.Control_Command_RCL = set;
            break;
        case 0x2C:
            cc_PopOn.Control_Command_EDM = set;
            break;
        case 0x2F:
            cc_PopOn.Control_Command_EOC = set;
            break;
        default:
            break;
    }
}

void CC_GetPopOn_ControlCommands(UBYTE ubByte2, BOOLEAN *set)
{
        switch(ubByte2)
    {
        case 0x2E:
            *set = cc_PopOn.Control_Command_ENM;
            break;
        case 0x20:
            *set = cc_PopOn.Control_Command_RCL;
            break;
        case 0x2C:
            *set = cc_PopOn.Control_Command_EDM;
            break;
        case 0x2F:
            *set = cc_PopOn.Control_Command_EOC;
            break;
        default:
            break;
    }
}
#endif
/*-----------------------------------------------------------------------------------*/
/**
 * This function operates on the Misc Control Codes.  These codes are responsible for advancing our state machine, so the state machine is evaluated here.
 * @param ptObj - transcodes 608 data object
 * @param ubByte2 - 608 data byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_ProcessMiscControlCode(CCM_Transcoder_608ObjectT * ptObj, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    CCM_Transcoder_608StateT tNextState;

    CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_Transcoder_ProcessMiscControlCode", "current state %d, byte 0x%02x", ptObj->tState, ubByte2));
    //CoreDebug("PRV_Transcoder_ProcessMiscControlCode() current state %d, byte 0x%02x", ptObj->tState, ubByte2);

    /* 
     * execute any commands for this transition
     */
    tRetVal = PRV_Transcoder_ExecuteCmdstr(ptObj, tStateSetup[ptObj->tState].Actions[ubByte2&0x0F].pcCmdStr);

    /*
     * update the state
     */
    tNextState = tStateSetup[ptObj->tState].Actions[ubByte2 & 0x0F].tNextState;

    if ((tNextState != e608State_NoChange) && (tNextState != ptObj->tState))
    {
        ptObj->tState = tNextState;

        /* CQ 62578 Check Window Row Count does not over lap previous RollUp Size */
        if (ptObj->tState == e608State_RollUp2) 
        {
            if(f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] > 1) 
            {
                f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] = 1;
            }
        } 
        else if (ptObj->tState == e608State_RollUp3) 
        {
            if(f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] > 2) 
            {
                f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] = 2;
            }
        }
        else if (ptObj->tState == e608State_RollUp4) 
        {
            if(f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] > 3) 
            {
                f_ubWndCurrentRowCount[ptObj->ubCurrentWindow] = 3;
            }
        }
#if 0
        /* storing display mode */
        cc_disp_mode = ptObj->tState;

        if (ptObj->tState == e608State_PopOn1 || ptObj->tState ==  e608State_PopOn2)
        {
            CC_SetPopOn_ControlCommands(ubByte2, TRUE);
            //CoreDebug("PRV_Transcoder_ProcessMiscControlCode(): cmd=0x02%x", ubByte2);
        }
#endif
        /* CQ 62578 End */


        tRetVal = PRV_Transcoder_CommandClearWindow(ptObj, tStateSetup[ptObj->tState].ubClearWindowMask);
        tRetVal = PRV_Transcoder_DefineAllWindows(ptObj);
        tRetVal = PRV_Transcoder_SendCommand(ptObj, eSendCommand_SetCurrentWindow, ptObj->ubCurrentWindow);
    }

    return tRetVal;
    
}

#if 0 /* Tuttu */
void CC_GetDisplayMode(ClosedCaptions_DispModes *disp_mode)
{
    if (cc_disp_mode == e608State_RollUp2 ||cc_disp_mode == e608State_RollUp3 || cc_disp_mode == e608State_RollUp4)
    {
        *disp_mode = ClosedCaptions_RollUp_Mode;
    }
    else if (cc_disp_mode == e608State_PopOn1 ||cc_disp_mode == e608State_PopOn2)
    {
        *disp_mode = ClosedCaptions_PopOn_Mode;

        if (cc_disp_mode == e608State_PopOn1)
        {
            cc_PopOn_lines = 0;
        }
        else if (cc_disp_mode == e608State_PopOn2)
        {
            cc_PopOn_lines = 1;
        }
    }
    else if (cc_disp_mode == e608State_PaintOn1 ||cc_disp_mode == e608State_PaintOn2 ||cc_disp_mode == e608State_PaintOn02)
    {
        *disp_mode = ClosedCaptions_PaintOn_Mode;
    }
}

void CC_GetPopOnDisplayLines(int *disp_lines)
{
    *disp_lines = cc_PopOn_lines;
}
#endif
/*-----------------------------------------------------------------------------------*/
/**
 * Process 608 byte pair
 * @param ptObj - transcodes 608 data object
 * @param ubByte1 - first byte
 * @param ubByte2 - second byte
 * @return eSuccess - successful operation
 * @return eCommandNotDone - error
 */
static CCS_ReturnT PRV_Transcoder_Process608BytePair(CCM_Transcoder_608ObjectT * ptObj, 
                                                     UBYTE ubByte1, UBYTE ubByte2)
{
    CCS_ReturnT tRetVal = eSuccess;
    /* PAC (preamble address code) byte is bottom 5 bits of ubByte2 */
    UBYTE ubByte2PAC = ubByte2 & 0x1F;

    ptObj->ulCurrentDataChan = PRV_Modulator_ubGetDataChan(ubByte1);

    if ( ptObj->ulCurrentDataChan != ptObj->ulSelectedDataChan )
    {
        return eErrorCommandNotDone;
    }
    else
    {
        /*
         * Now that we've filtered to the correct
         * channel, let's remap chan 1 to chan 0
         * so that all lower level code can assume
         * chan 0
         */
        ubByte1 = PRV_Transcoder_ubForceDataChan0(ubByte1);
    
        /* byte1 of control code pair dictates the rows that that control code relates to */
        /* BUT note one byte1 value can refer to TWO rows which are then differentiated */
        /* by bit 5 of the second byte (see below). ALSO note certain values of byte1 */
        /* DO NOT relate to PAC codes but instead MidRow, Tab or Misc control codes. */
        /* Hence need to check value of byte1 AND byte2 to tell row or PAC, MidRow, Misc */
        /* codes etc (again see working below). */
        switch ( ubByte1 )
        {
            case 0x10:
                /* background attribute code or PAC row 11 */
                if ( (ubByte2 & 0xF0) == 0x20)
                {
                    /* background attribute code */
                    tRetVal = PRV_Transcoder_ProcessBackgroundAttributeCode(ptObj, ubByte2);
                }
                else
                {
                    /* PAC row 11 */
                    tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 11, ubByte2PAC) ;
                }
                break;
                
            case 0x11:
                /* MidRow code or could be PAC row 1 or 2 */
                if ( (ubByte2 & 0xF0) == 0x20 ) 
                {
                    tRetVal = PRV_Transcoder_ProcessMidRowControlCode(ptObj, ubByte2);
                }
                else if ( (ubByte2 & 0xF0) == 0x30 )
                {
                    tRetVal = PRV_Transcoder_ProcessSpecialChar(ptObj, ubByte2);
                }
                else
                {
                    /* NB. test bit 5 of byte2 since this differentiates between */
                    /* the rows for the same value of first byte of control code. */
                    if ( ubByte2 & 0x20 )
                    {
                        /* bit 5 of byte2 set => row 2. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 2, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 1. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 1, ubByte2PAC);
                    }
                }
                break;

            case 0x12:
                /* CQ 62669 
                ** A3 - EIA 608 Closed Captions transcoder does not support 
                ** extended characters correctly
                */
                /* Extended Character Support */
                if (((ubByte2 & 0xF0) == 0x20) || ((ubByte2 & 0xF0) == 0x30))
                {
                    tRetVal = PRV_Transcoder_ProcessExtendedCharA(ptObj,ubByte2);
                }
                else 
                {
                    if ( ubByte2 & 0x20 ) /* PAC row 3 or 4 */
                    {
                        /* bit 5 of byte2 set => row 4. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 4, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 3. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 3, ubByte2PAC);
                    }
                }
                break;

            case 0x13:
                /* CQ 62669 
                ** A3 - EIA 608 Closed Captions transcoder does not support 
                ** extended characters correctly
                */
                /* Extended Character Support */
                if (((ubByte2 & 0xF0) == 0x20) || ((ubByte2 & 0xF0) == 0x30))
                {
                    tRetVal = PRV_Transcoder_ProcessExtendedCharB(ptObj,ubByte2);
                } 
                else 
                {
                    if ( ubByte2 & 0x20 ) /* PAC row 12 or 13 */
                    {
                        /* bit 5 of byte2 set => row 13. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 13, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 12. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 12, ubByte2PAC);
                    }
                }
                break ;

            case 0x14:
                /* Misc control code or PAC row 14 or 15 */
                if ( (ubByte2 & 0xF0) == 0x20 )
                {
                    /* misc control code */
                    tRetVal = PRV_Transcoder_ProcessMiscControlCode(ptObj, ubByte2);
                }
                else
                {
                    if ( ubByte2 & 0x20 ) 
                    {
                        /* bit 5 of byte2 set => row 15. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 15, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 14. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 14, ubByte2PAC);
                    }
                }
                break;
                /* Bug Correction for Misc Control Codes Field 1 is 0x014 & (0x1c & 0xF7) 
                   Field 2 to is (0x1d & 0xf7) */
            case 0x15:
                /* Misc control code or PAC row 14 or 15 */
                if ( (ubByte2 & 0xF0) == 0x20 )
                {
                    /* misc control code */
                    tRetVal = PRV_Transcoder_ProcessMiscControlCode(ptObj, ubByte2);
                }
                else
                {
                    /* PAC row 5 or 6 */
                    if ( ubByte2 & 0x20 ) 
                    {
                        /* bit 5 of byte2 set => row 6. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 6, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 5. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 5, ubByte2PAC);
                    }
                }
                break;

            case 0x16:
                /* PAC row 7 or 8 */
                if ( ubByte2 & 0x20 ) 
                {
                    /* bit 5 of byte2 set => row 8. */
                    tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 8, ubByte2PAC);
                }
                else
                {
                    /* bit 5 of byte2 unset => row 7. */
                    tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 7, ubByte2PAC);
                }
                break;

            case 0x17:
                /* extended attribute code or PAC row 9 or 10 */
                if ( (ubByte2 & 0xF0) == 0x20 )
                {
                    /* extended code */
                    tRetVal = PRV_Transcoder_ProcessExtendedAttributeCode(ptObj, ubByte2);
                }
                else
                {
                    /* PAC row 9 or 10 */
                    if ( ubByte2 & 0x20 ) 
                    {
                        /* bit 5 of byte2 set => row 10. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 10, ubByte2PAC);
                    }
                    else
                    {
                        /* bit 5 of byte2 unset => row 9. */
                        tRetVal = PRV_Transcoder_ProcessPAC(ptObj, 9, ubByte2PAC);
                    }
                }
                break ;
            default:
                break;
        }

    }

    return tRetVal;
}

/*--------------------------------------------------------------------------*/
/**
 * Initialises the CC Transcoder.
 * @param pt608Object   - 608 object
 * @param usField      - 608 field (1 or 2)
 * @param usChannel    - 608 channel (1 or 2)
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_Transcoder_Initialise(CCM_Transcoder_608ObjectT * pt608Object,
                                      UBYTE                       ubDTVLALanguage,
                                      USHORT                      usField,
                                      USHORT                      usChannel)
{
    CCS_ReturnT tRetVal = eSuccess;
    UBYTE ubWnd = 0;

#ifdef CAPTIONS_DTVLA_USED
    /* check language is in valid range */
    if ((ubDTVLALanguage < 1) || (ubDTVLALanguage > 4))
    {
        return eErrorBadParameter;
    }
#else
    /* check field is in valid range */
    if ((usField < 1) || (usField > 2))
    {
        return eErrorBadParameter;
    }
#endif
    /* check channel is in valid range */
    if ((usChannel < 1) || (usChannel > 2))
    {
        return eErrorBadParameter;
    }

    /* reset the 608 object structure */
    (void) memset(pt608Object, 0, sizeof(*pt608Object));

    pt608Object->ulSelectedDataChan = ((ULONG)usChannel) - 1;
    
    pt608Object->ubSelectedDTVLALanguageType = ubDTVLALanguage;
    pt608Object->ulSelectedField = usField;

    /* for each window (0 - 7) set-up default commands */
    for ( ubWnd = 0 ; ubWnd < CCM_TRANSCODER_MAX_NUMBER_WINDOWS ; ubWnd++ )
    {
        /* apply default commands to window commands pointer */
        pt608Object->atCmds[ubWnd] = atDefaultCmds;
        /* set first byte of define window command byte array to have correct wnd id */
        pt608Object->atCmds[ubWnd].ubDefineWindow[0] = 0x98 | ubWnd;

        /* set each window's current row count back to 0 */
        f_ubWndCurrentRowCount[ubWnd] = 0;
    }

    return tRetVal;
}

/*--------------------------------------------------------------------------*/
/**
 * Closes the CC Transcoder.
 * @param pt608Object   - 608 object
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_Transcoder_Terminate(CCM_Transcoder_608ObjectT * pt608Object)
{
    CCS_ReturnT tRetVal = eSuccess;

    /* avoid lint warnings */
    pt608Object = pt608Object;

    return tRetVal;
}

/*--------------------------------------------------------------------------*/
/**
 * Transcodes 608 closed caption data into 708 form
 * @param pt608Object   - 608 object
 * @param ptInBuffer   - Input buffer containing 608 data
 * @param ptOutBuffer      - Buffer in to which 708 data is parsed
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_Transcoder_Process(CCM_Transcoder_608ObjectT * pt608Object,
                                   CCS_UtilitiesByteBufferDataT ptInBuffer,
                                   CCS_UtilitiesByteBufferDataT ptOutBuffer)
{
    CCS_ReturnT tRetVal = eSuccess;
    ULONG           ulInputBufTriplets;
    ULONG           ulCurrentTriplet;
    UBYTE *         pubCurrentTriplet;
    UBYTE           ubByte1, ubByte2;
    BOOLEAN         tThisPairIsControlCode = FALSE;

    CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_Transcoder_Process", "Function Entry"));

    /* check input params */
    if (pt608Object == NULL)
    {
        return eErrorBadParameter;
    }

    /* Prep output buffers. */
    pt608Object->ptOutBuf = ptOutBuffer;

    ulInputBufTriplets = ptInBuffer->ulBufferBytesUsed/3;

    /* reset peek and poke pointers in in and out buffers before we start using them */
    tRetVal = CCM_CCByteBufferResetPeekPtr(ptInBuffer);
    tRetVal = CCM_CCByteBufferResetPokePtr(ptOutBuffer);

    for ( ulCurrentTriplet=0; ulCurrentTriplet < ulInputBufTriplets; ulCurrentTriplet++ )
    {
        tRetVal = CCM_CCByteBufferReadChunk(ptInBuffer, 3, &pubCurrentTriplet);

        if (tRetVal == eSuccess)
        {
            tRetVal = CCM_CCByteBufferUpdateReadPtr(ptInBuffer);

            /* check DTVLA language selected */
            /* first byte of triplet carries CC service type , or in the case of DTVLA, the */
            /* language type. Hence check it to see if we want this triplet. */
#ifdef CAPTIONS_DTVLA_USED
            if (pubCurrentTriplet[0] == pt608Object->ubSelectedDTVLALanguageType)
#else
            if (pubCurrentTriplet[0] == pt608Object->ulSelectedField)
#endif
            {
                /*
                 * ConvertParity converts bit 7 from
                 * parity_bit to parity_error
                 */
                ubByte1 = PRV_Transcoder_ubConvertParity(pubCurrentTriplet[1]);
                ubByte2 = PRV_Transcoder_ubConvertParity(pubCurrentTriplet[2]);

                CCTRANS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_Transcoder_Process", "Two 608 bytes are 0x%02x 0x%02x", ubByte1, ubByte2));

                /* Following EIA-608 spec, process the 608 data bytes and transcode into */
                /* 708 for parsing on to 708 coding layer for processing. */

                tThisPairIsControlCode = FALSE;
                if ( ! ((ubByte1 == 0x00U) && (ubByte2 == 0x00U)) )
                {
                    if ( (ubByte1 & 0x7F) < 0x20 )
                    {
                        /* process control code */
                        if ( (ubByte1 & 0x7F) < 0x10 )
                        {
                            /* ignore 1st, process second normally */
                            tRetVal = PRV_Transcoder_ProcessChar(pt608Object, ubByte2);
                        }
                        else if ( !PRV_Transcoder_ubCheckParity(ubByte2) )
                        {
                            /* if 2nd byte fails parity check, ignore pair */
                        }
                        else
                        {
                            /* 1st byte parity not checked, 2nd byte parity ok */
                            if (pt608Object->tLastPairWasControlCode && 
                                ubByte2 == pt608Object->ubLastByte2 && 
                                (!PRV_Transcoder_ubCheckParity(ubByte1) || ubByte1 == pt608Object->ubLastByte1))
                            {
                                /* if last pair was a control code and this is the same date bytes as last, */
                                /* then this control code pairing is redundant so ignore and do next */
                                tThisPairIsControlCode = TRUE;
                            }
                            else
                            {
                                /* this is a new control code so check parity and process */
                                if ( !PRV_Transcoder_ubCheckParity(ubByte1) )
                                {
                                    /* 1st byte failed parity check, process as char */
                                    tRetVal = PRV_Transcoder_ProcessChar(pt608Object, 0x7F);
                                    tRetVal = PRV_Transcoder_ProcessChar(pt608Object, ubByte2);
                                }
                                else
                                {
                                    /* 1st byte parity check ok so process new control code */
                                    tRetVal = PRV_Transcoder_Process608BytePair(pt608Object, ubByte1, ubByte2);
                                    tThisPairIsControlCode = TRUE;
                                }
                            }
                        }
                    }
                    else
                    {
                        /* not control code, process 608 characters one-by-one */
                        tRetVal = PRV_Transcoder_ProcessChar(pt608Object, ubByte1);
                        tRetVal = PRV_Transcoder_ProcessChar(pt608Object, ubByte2);
                    }
                }

                if ( tThisPairIsControlCode )
                {
                    pt608Object->ubLastByte1 = ubByte1;
                    pt608Object->ubLastByte2 = ubByte2;
                }
                pt608Object->tLastPairWasControlCode = tThisPairIsControlCode;
            }
        }
        else
        {
            /* Failed to read in buffer. Abort for loop */
            break;
        }
    } /* for (each triplet) */

    tRetVal = CCM_CCByteBufferUpdateWritePtr(ptOutBuffer);

    return tRetVal;
}

/*--------------------------------------------------------------------------*/
/**
 * Transcodes 608 closed caption data into 708 form
 * @param CCM_Transcoder_608ObjectT   - 608 object
 * @param UBYTE   - Input buffer containing 608 data
 * @return N/A
*/
static void CCS_resetWindow(CCM_Transcoder_608ObjectT * pt608Object, UBYTE window)
{
    /* apply default commands to window commands pointer */
    pt608Object->atCmds[window] = atDefaultCmds;
    /* set first byte of define window command byte array to have correct wnd id */
    pt608Object->atCmds[window].ubDefineWindow[0] = 0x98 | window;

    /* set each window's current row count back to 0 */
    f_ubWndCurrentRowCount[window] = 0;

    (void) PRV_Transcoder_ProcessCommand(pt608Object, eSetCommand_Justification, window, 0);
}

/*=========================================================================
End of File.
=========================================================================*/
