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
File:       transcod.h
Purpose:    Transcodes 608 closed captions to 708.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   teeceh  $$Date:   05 Dec 2005 14:13:36  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_TRANSCODER_H
#define CCM_TRANSCODER_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/**
 * \ingroup ClosedCaptionStack
 */

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <stdio.h>
#include <string.h>
#include "type.h" 
#include "apitype.h"

/* Module-scope Headers. */
#include "cctypes.h"

/*==========================================================================
Constant definitions.
=========================================================================*/

#define CCM_TRANSCODER_MAX_NUMBER_WINDOWS       8 /**< max number of windows supported */
#define CCM_TRANSCODER_NUM_608_STATE_INPUTS     16 /**< nunber of 608 state inputs */

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** 608 closed caption field, either 1 or 2. */
typedef enum CCM_Transcoder_608Field_tag
{
    e608Field_Field1 = 1, /**< 608 cc field 1 */
    e608Field_Field2 = 2 /**< 608 cc field 2 */
} CCM_Transcoder_608FieldT;

/** 608 closed caption channel, either 1 or 2. */
typedef enum CCM_Transcoder_608Channel_tag
{
    e608Channel_Channel1 = 1, /**< 608 cc channel 1 */
    e608Channel_Channel2 = 2 /**< 608 cc channel 2 */
} CCM_Transcoder_608ChannelT;

/** 608 closed captions state */
typedef enum CCM_Transcoder_608State_tag
{
    e608State_Idle = 0, /**< idle state */
    e608State_RollUp2, /**< rollup 2 state */
    e608State_RollUp3, /**< rollup 3 state */
    e608State_RollUp4, /**< rollup 4 state */
    e608State_PopOn1, /**< pop on 1 state */
    e608State_PopOn2, /**< pop on 2 state */
    e608State_PaintOn1, /**< paint on 1 state */
    e608State_PaintOn2, /**< paint on 2 state */
    e608State_PaintOn02, /**< paint on 02 state */
    e608State_NoChange, /**< no change of state */
    e608State_MAX = e608State_NoChange
} CCM_Transcoder_608StateT;

/** transcoder set commands */
typedef enum CCM_Transcoder_SetCommand_tag
{
    eSetCommand_SetFgColor = 0,   /**< set foreground (pen) color command */
    eSetCommand_SetFgOpacity,     /**< set foreground opacity (flash) command */
    eSetCommand_SetPenLocation,   /**< set pen location command */
    eSetCommand_SetAnchorRow,     /**< set anchor row command */
    eSetCommand_SetItalics,       /**< set italics command */
    eSetCommand_SetUnderline,     /**< set underline command */
    eSetCommand_SetRowCount,      /**< set row count command */
    eSetCommand_SetVisible,       /**< set visible command */
    eSetCommand_SetBgColor,       /**< sets pen background colour */
    eSetCommand_SetBgOpacity,     /**< sets background opacity */
    eSetCommand_Justification,    /**< Justify Text */
    eSetCommand_SetCenterText     /**< Centers Text [ Works by calling Justify(CENTER) ] */
    
} CCM_Transcoder_SetCommandT;

/** transcoder send commands */
typedef enum CCM_Transcoder_SendCommand_tag
{
    eSendCommand_PenLocation = 0, /**< send pen location command */
    eSendCommand_PenAttributes, /**< send pen attributes command */
    eSendCommand_PenColor, /**< send pen color command */
    eSendCommand_DefineWindow, /**< send define window command */
    eSendCommand_SetCurrentWindow, /**< send set current window command */
    eSendCommand_CenterText /**< Center Text */
} CCM_Transcoder_SendCommandT;

/** transcoder window commands */
/* Note: window commands struct designed on basis on EIA/CEA-708 standard */
/* such that the data output from the transcoder is in 708 format. */
/* e.g.
  * EIA-708 Set Pen Color (SPC) command is 4 bytes
  * 0x1   0   0  1   0   0   0   1               0x91 - cmd (8 bits)
  * 0xfo  fo  fr fr  fg  fg  fb  fb               fo - fg opacity (2 bits), fr,g,b - fg colour (RGB) (6 bits)
  * 0xbo bo br br bg bg bb bb               bo - bg opacity (2 bits), br,g,b - bg colour (RGB) (6 bits)
  * 0x00 00 er er eg eg eb eb               er,g,b - edge colour (RGB) (6 bits)
  */
typedef struct CCM_Transcoder_WindowCmds_tag
{
    UBYTE       ubDefineWindow[7]; /**< define window commands array */
    UBYTE       ubSetPenColor[4]; /**< set pen color command array */
    UBYTE       ubSetPenAttr[3]; /**< set pen attribute command array */
    UBYTE       ubSetPenLocation[3]; /**< set pen location command array */
    UBYTE       ubSetWindowAttr[5];  /**< Text Is Centered */    
} CCM_Transcoder_WindowCmdsT;

/** transcoder window info */
typedef struct CCM_Transcoder_WindowInfo_tag
{
    UBYTE     ubIsRowAssigned; /**< have rows been assinged to this window */
    UBYTE     ubRowAssigned; /**< number of rows assigned per window defined */ 
    UBYTE     ubUnderlineEnabled; /**< Is Underline Turned On */
} CCM_Transcoder_WindowInfoT;

/** 608 closed captions object */
typedef struct CCM_Transcoder_608Object_tag
{
    CCM_Transcoder_608StateT        tState; /**< transcoder state */
    UBYTE                           ubCurrentWindow; /**< current window identifier */
    BOOLEAN                         tLastPairWasControlCode; /**< flag to indicate last cc pair was control code */
    UBYTE                           ubLastByte1; /**< first byte of last cc pair */
    UBYTE                           ubLastByte2; /**< second byte of last cc pair */
    ULONG                           ulSelectedDataChan; /**< selected data channel identifier */
    ULONG                           ulCurrentDataChan; /**< current data channel identifier */
    ULONG                           ulSelectedField; /**< selected field identifier */
    UBYTE                           ubSelectedDTVLALanguageType; /**< DTVLA language */
    ULONG                           ulBeginLine; /**< beginning line */
    CCS_UtilitiesByteBufferDataT    ptOutBuf; /**< pointer to output buffer data */
    CCM_Transcoder_WindowCmdsT      atCmds[8]; /**< array of window commands for each window */
    CCM_Transcoder_WindowInfoT      atWndInfo[8]; /**< array of window info for each window */
} CCM_Transcoder_608ObjectT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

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
                                      USHORT                      usChannel);

/*--------------------------------------------------------------------------*/
/**
 * Closes the CC Transcoder.
 * @param pt608Object   - 608 object
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_Transcoder_Terminate(CCM_Transcoder_608ObjectT * pt608Object);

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
                                                           CCS_UtilitiesByteBufferDataT ptOutBuffer);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCM_TRANSCODER_H */

/*==========================================================================
End of File.
=========================================================================*/

