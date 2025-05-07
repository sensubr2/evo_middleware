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
Purpose:    This module processes the byte stream to parse caption commands 
            and data bytes. The bytes processed by this module is defined in 
            section 7 of EIA-708 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.18  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <string.h>
#include <stdio.h>

#ifdef _WIN32_CC_SIMULATOR
#ifdef TICK_TIME_TESTING
#include "windows.h"
#undef BOOLEAN
#undef ERROR
#undef STATUS_PENDING
#endif
#endif

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apirtc.h"


#include "coretask.h"
#include "ccevent.h"
#include "cctypes.h"
#include "ccdebug.h"
#include "ccbuffer.h"
#include "ccutil.h"
#include "apitype.h"
#include "apigui.h"
#include "apicc.h"
#include "gfxwrap.h"
#include "parser.h"
#include "rtc.h"
#include "svmccaps.h"
#include "coding.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/* EIA-708 document defines the maximum number of concurrently displayed
windows to be eight. As a minimum, we are required to display a maximum of 
four windows - FCC guidelines. */
#define PRV_CAPTION_WINDOW_COUNT        8

#define PRV_SERVICE_INPUT_BUFFER_SIZE   128 /* As specified in CEA CEB10A. */

#ifdef WIN32
#define PRV_NUMBER_20MS_PERIODS_PER_SECOND 50
#else
#define PRV_NUMBER_20MS_PERIODS_PER_SECOND 50
#endif

#define PRV_SERVICE_BLOCK_PAYLOAD_SIZE  31U
#define PRV_SERVICE_BLOCK_HEADER_SIZE   1U
#define PRV_SERVICE_BLOCK_COMMAND_SIZE  2U   /* EXT1 byte and command code. */

#define PRV_COMMAND_MAX_DATA_LENGTH     (PRV_SERVICE_BLOCK_PAYLOAD_SIZE - \
                                        (PRV_SERVICE_BLOCK_HEADER_SIZE + PRV_SERVICE_BLOCK_COMMAND_SIZE))

#define PRV_UNUSED_COMMAND_CODE         0x95
#define PRV_EXT1_COMMAND_CODE           0x10

#define PRV_SKIP_CHARACTER_CODE         0x00
#define PRV_ETX_CHARACTER_CODE          0x03
 
/*==========================================================================
File scope macros.
=========================================================================*/

#define PRV_SECOND_BYTE_COMMAND_MASK(ByteValue)         (ByteValue & 0xF8)

#define PRV_IS_SECOND_BYTE_REQUIRED(CommandByte)        (CommandByte == PRV_EXT1_COMMAND_CODE)

#define PRV_IS_THIRD_BYTE_REQUIRED(CommandByte)         ((PRV_SECOND_BYTE_COMMAND_MASK(CommandByte) == 0x90) || \
                                                         (PRV_SECOND_BYTE_COMMAND_MASK(CommandByte) == 0x98))

#define PRV_IS_C1_CONTROL_CODE(CommandCode)             (((CommandCode & 0xF0) == 0x80) || \
                                                         ((CommandCode & 0xF0) == 0x90))

/* G2 and G3 code space characters are transmitted by a preceding EXT1 (0x10) control code. */
#define PRV_IS_G2_OR_G3_CHARACTER_CODE(code, length)    ((code == PRV_EXT1_COMMAND_CODE) && \
                                                         (length == 1))

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

typedef struct PRV_G2AndG3ToUnicode_tag
{
    UBYTE  ubCharacterCode;
    USHORT usUnicodeCharacterCode;
} PRV_G2AndG3ToUnicodeT;

typedef struct PRV_GlobalData_tag
{
    CCS_UtilitiesTimerClassT        tTimerClass;
    CCS_UtilitiesDataStreamClassT   tDataStreamClass;

    struct
    {
        UBYTE               ubTimerId;
        BOOLEAN             bIsActive;
        ULONG               ulTimeout;
    } tDelay;
    
} PRV_GlobalDataT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

static void PRV_OpenModule(void);
static void PRV_CloseModule(void);

static void PRV_InstallDelayTimer(UBYTE ubDelay);
static void PRV_UnInstallDelayTimer(void);

static BOOLEAN PRV_ParseNextCommand(CCS_UtilitiesByteBufferDataT ptBufferData,
                                    ULONG    ulBytesInBuffer,
                                    ULONG    ulBytesProcessed,
                                    ULONG    ulPeekOffset,
                                    UBYTE    *pubCommand,
                                    UBYTE    *pubAdditionalCmdDataPtr,
                                    UBYTE    *pubAdditionalCmdDataLength);

static UBYTE PRV_ProcessOneByteCommand(UBYTE ubCommand);

static UBYTE PRV_ProcessTwoByteCommand(UBYTE ubCommandB1, 
                                       UBYTE ubCommandB2);

static UBYTE PRV_ProcessThreeByteCommand(UBYTE ubCommandB1,
                                         UBYTE ubCommandB2,
                                         UBYTE ubCommandB3);

static void PRV_ProcessUnHandledCommand(UBYTE ubCommand,
                                        UBYTE *pubAdditionalCmdDataPtr,
                                        UBYTE ubAdditionalCmdDataLength);

static BOOLEAN PRV_AccumulateCharacter(UBYTE ubCommand,
                                       UBYTE *pubAdditionalCmdDataPtr,
                                       UBYTE ubAdditionalCmdDataLength);

static USHORT PRV_TranslateToUnicode(UBYTE ubG2orG3CharacterCode);

static void PRV_ReadParameter(UBYTE  *pubDataStream,
                              UBYTE  ubLengthInBits,
                              USHORT *pusByteOffset,
                              UBYTE  *pubBitOffset,
                              UBYTE  *pubParameterValue);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static PRV_GlobalDataT gtData;

static PRV_G2AndG3ToUnicodeT gatTranslateG2AndG3ToUnicode[] =
{
    {0x20, CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE},
    {0x21, CCS_PARSER_EIA708_UNICODE_TRANSPARENT_SPACE},
    {0x25, CCS_PARSER_EIA708_UNICODE_HORIZONTAL_ELIPSIS},
    {0x2A, CCS_PARSER_EIA708_UNICODE_CAPITAL_S_WITH_CARON},
    {0x2C, CCS_PARSER_EIA708_UNICODE_CAPITAL_LIGATURE_OE},
    {0x30, CCS_PARSER_EIA708_UNICODE_SOLID_BLOCK},
    {0x31, CCS_PARSER_EIA708_UNICODE_OPEN_SINGLE_QUOTE},
    {0x32, CCS_PARSER_EIA708_UNICODE_CLOSE_SINGLE_QUOTE},
    {0x33, CCS_PARSER_EIA708_UNICODE_OPEN_DOUBLE_QUOTE},
    {0x34, CCS_PARSER_EIA708_UNICODE_CLOSE_DOUBLE_QUOTE},
    {0x35, CCS_PARSER_EIA708_UNICODE_BULLET},
    {0x39, CCS_PARSER_EIA708_UNICODE_TM_SYMBOL},
    {0x3A, CCS_PARSER_EIA708_UNICODE_SMALL_S_WITH_CARON},
    {0x3C, CCS_PARSER_EIA708_UNICODE_SMALL_LIGATURE_OE},
    {0x3D, CCS_PARSER_EIA708_UNICODE_SM_SYMBOL},
    {0x3F, CCS_PARSER_EIA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS},
    {0x76, CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_ONE_EIGHT},
    {0x77, CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_THREE_EIGHTS},
    {0x78, CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_FIVE_EIGHTS},
    {0x79, CCS_PARSER_EIA708_UNICODE_VULGAR_FRACTION_SEVEN_EIGHTS},
    {0x7A, CCS_PARSER_EIA708_UNICODE_BOX_DRAWING_VERTICAL_LINE},
    {0x7B, CCS_PARSER_EIA708_UNICODE_RIGHT_SQUARE_BRACKET_UPPER_CORNER},
    {0x7C, CCS_PARSER_EIA708_UNICODE_LEFT_SQUARE_BRACKET_LOWER_CORNER},
    {0x7D, CCS_PARSER_EIA708_UNICODE_BOX_DRAWING_HORIZONTAL_LINE},
    {0x7E, CCS_PARSER_EIA708_UNICODE_RIGHT_SQUARE_BRACKET_LOWER_CORNER},
    {0x7F, CCS_PARSER_EIA708_UNICODE_LEFT_SQUARE_BRACKET_UPPER_CORNER},
    {0xA0, CCS_PARSER_EIA708_UNICODE_CC_SYMBOL}
};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: PRV_OpenModule
*/
static void PRV_OpenModule(void)
{
    memset(&gtData, 0, sizeof(PRV_GlobalDataT));

    /* Initialise timer class. */
    CCS_UtilitiesNewTimer(&gtData.tTimerClass);

    /* Initialise data stream class. */
    CCS_UtilitiesNewDataStream(&gtData.tDataStreamClass);
}

/*--------------------------------------------------------------------------
Function Name: PRV_CloseModule
*/
static void PRV_CloseModule(void)
{
    UBYTE ubWindowIndex;

    /* Close all defined caption windows. */
    for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
    {
        CCS_ClientGraphics_DestroyWindow(ubWindowIndex);
    }
}

/*--------------------------------------------------------------------------
Function Name: PRV_InstallDelayTimer
*/
static void PRV_InstallDelayTimer(UBYTE ubDelayInTenthsOfSeconds)
{    
#ifdef _WIN32_CC_SIMULATOR
#ifdef TICK_TIME_TESTING
    ULONG ulStartTime = 0;
    ULONG ulCurrentTime = 0;
    ULONG ulStartTicks = 0;
    ULONG ulEndTicks = 0;

    ulStartTime = GetTickCount();
    ulStartTicks = OSTimeGet();

    while ( ((LONG)ulCurrentTime - (LONG)(ulStartTime + 1000)) < 0L)
    {
        ulCurrentTime = GetTickCount();
    }
    ulEndTicks = OSTimeGet();
#endif
#endif

    if (ubDelayInTenthsOfSeconds)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_InstallDelayTimer", "Delay of %d tenths of seconds", ubDelayInTenthsOfSeconds));
        
        if (gtData.tDelay.bIsActive)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_InstallDelayTimer", "=== ERROR: Delay timer is already installed! ==="));
        }
        else
        {
            ULONG ulTimeNowInOSTicks = OSTimeGet();
            /* NB. Find the same period in both OS ticks and 20ms ticks. */
            ULONG ulDelayInOSTicks = (ULONG)(((ULONG)ubDelayInTenthsOfSeconds * NUMBER_OF_OS_TICKS_PER_SECOND)) / 10;
            ULONG ulDelayIn20msPeriods = ((ULONG)ubDelayInTenthsOfSeconds * PRV_NUMBER_20MS_PERIODS_PER_SECOND) / 10;

            /* Set timeout in ticks. */
            gtData.tDelay.ulTimeout = ulTimeNowInOSTicks + ulDelayInOSTicks;

            gtData.tTimerClass.pfStart(ulDelayIn20msPeriods,
                                       CC_EV_SIBUF_TIMER_EXPIRED,
                                       SDF_EV_QUEUE,
                                       SDF_TASK,
                                       &gtData.tDelay.ubTimerId);
        
            /* Set flag to indicate timer's active status. */
            gtData.tDelay.bIsActive = TRUE;
        }
    }
    else
    {
        /* Can not create timer with timeout of zero. */
    }
}

/*--------------------------------------------------------------------------
Function Name: PRV_UnInstallDelayTimer
*/
static void PRV_UnInstallDelayTimer(void)
{
    if (gtData.tDelay.bIsActive)
    {
        /* Stop timer. */
        gtData.tTimerClass.pfStop(gtData.tDelay.ubTimerId);

        /* Reset data parameters. */
        gtData.tDelay.bIsActive = FALSE;
        gtData.tDelay.ubTimerId = 0;
        gtData.tDelay.ulTimeout = 0;
    }
}

/*--------------------------------------------------------------------------
Function Name: PRV_ParseNextCommand
*/
static BOOLEAN PRV_ParseNextCommand(CCS_UtilitiesByteBufferDataT ptBufferData,
                                    ULONG    ulBytesInBuffer,
                                    ULONG    ulBytesProcessed,
                                    ULONG    ulPeekOffset,
                                    UBYTE    *pubCommand,
                                    UBYTE    *pubAdditionalCmdDataPtr,
                                    UBYTE    *pubAdditionalCmdDataLength)
{
    BOOLEAN bReturn = TRUE;

    if ((ptBufferData               != NULL) && 
        (pubCommand                 != NULL) && 
        (pubAdditionalCmdDataPtr    != NULL) && 
        (pubAdditionalCmdDataLength != NULL))
    {
        UBYTE ubAdditionalDataBytes = 0;
        UBYTE * pubCommandByteOne;
        
        CCM_CCByteBufferPeekReadByte(ptBufferData, &pubCommandByteOne);

        if (PRV_IS_SECOND_BYTE_REQUIRED(*pubCommandByteOne))
        {
            /* Need second byte to resolve caption command. */
            if ((ulBytesProcessed + 2) <= ulBytesInBuffer)
            {
                UBYTE * pubCommandByteTwo;

                CCM_CCByteBufferPeekReadByte(ptBufferData, &pubCommandByteTwo);

                if (PRV_IS_THIRD_BYTE_REQUIRED(*pubCommandByteTwo))
                {
                    /* Need third byte to resolve caption command. */
                    if ((ulBytesProcessed + 3) <= ulBytesInBuffer)
                    {
                        UBYTE * pubCommandByteThree;

                        CCM_CCByteBufferPeekReadByte(ptBufferData, &pubCommandByteThree);

                        ubAdditionalDataBytes = PRV_ProcessThreeByteCommand(*pubCommandByteOne,
                                                                            *pubCommandByteTwo,
                                                                            *pubCommandByteThree);
                    }
                    else
                    {
                        /* Third byte not present in the buffer. */
                        bReturn = FALSE;
                    }
                }
                else
                {
                    ubAdditionalDataBytes = PRV_ProcessTwoByteCommand(*pubCommandByteOne,
                                                                      *pubCommandByteTwo);
                }
            }
            else
            {
                /* Second byte not present in the buffer. */
                bReturn = FALSE;
            }
        }
        else
        {
            ubAdditionalDataBytes = PRV_ProcessOneByteCommand(*pubCommandByteOne);
        }

        if (bReturn)
        {
            CCM_CCByteBufferResetPeekPtr(ptBufferData);

            /* Offset peek pointer by number of bytes read. */
            if (gtData.tDelay.bIsActive)
            {
                UBYTE * pubByteOffset;
                CCM_CCByteBufferReadChunk(ptBufferData, ulPeekOffset, &pubByteOffset);
            }

            if ((ulBytesProcessed + 1 + ubAdditionalDataBytes) > ulBytesInBuffer)
            {
                /* Buffer dose not contain all the bytes associated with the command. */
                bReturn = FALSE;
            }
            else
            {
                UBYTE *pubCmdPtr;
                UBYTE *pubAdditionalDataBytePtr = 0;

                CCM_CCByteBufferPeekReadByte(ptBufferData, &pubCmdPtr);
                CCM_CCByteBufferReadChunk(ptBufferData, ubAdditionalDataBytes, &pubAdditionalDataBytePtr);

                if ((pubCmdPtr != NULL) && ((ubAdditionalDataBytes == 0) || (pubAdditionalDataBytePtr != NULL)))
                {
                    if (ubAdditionalDataBytes > PRV_COMMAND_MAX_DATA_LENGTH)
                    {
                        /* Too big - probably garbage data */
                        bReturn = FALSE;
                    }
                    else
                    {
                        /* Complete command found. */
                        *pubCommand                 = *pubCmdPtr;
                        *pubAdditionalCmdDataLength = ubAdditionalDataBytes;
                        if (ubAdditionalDataBytes > 0U)
                        {
                            memcpy(pubAdditionalCmdDataPtr, pubAdditionalDataBytePtr, ubAdditionalDataBytes);
                        }
                    }
                }
                else
                {
                    /* Buffer dose not contain all data bytes. If this happens, there is something wrong
                    with the implementation of CC buffer class. */
                    bReturn = FALSE;
                }
            }
        }
    }
    else
    {
        /* Invalid data. */
        bReturn = FALSE;
    }

    return bReturn;
}

/*--------------------------------------------------------------------------
Function Name: PRV_ProcessOneByteCommand
*/
static UBYTE PRV_ProcessOneByteCommand(UBYTE ubCommand)
{
    UBYTE ubNumberOfAssociatedDataBytes = 0;

    switch (ubCommand)
    {
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x88:
    case 0x89:
    case 0x8A:
    case 0x8B:
    case 0x8C:
    case 0x8D:
        ubNumberOfAssociatedDataBytes = 1;
        break;
        
    case 0x18:
    case 0x19:
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    case 0x90:
    case 0x92:
        ubNumberOfAssociatedDataBytes = 2;
        break;

    case 0x91:
        ubNumberOfAssociatedDataBytes = 3;
        break;

    case 0x97:
        ubNumberOfAssociatedDataBytes = 4;
        break;

    case 0x98:
    case 0x99:
    case 0x9A:
    case 0x9B:
    case 0x9C:
    case 0x9D:
    case 0x9E:
    case 0x9F:
        ubNumberOfAssociatedDataBytes = 6;
        break;

    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x8E:
    case 0x8F:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    default:
        ubNumberOfAssociatedDataBytes = 0;
        break;
    }

    return ubNumberOfAssociatedDataBytes;
}

/*--------------------------------------------------------------------------
Function Name: PRV_ProcessTwoByteCommand
*/
static UBYTE PRV_ProcessTwoByteCommand(UBYTE ubCommandB1,
                                       UBYTE ubCommandB2)
{
    /* The number of data bytes _INCLUDING_ ubCommandB2 as this is part of the data */
    UBYTE ubNumberOfAssociatedDataBytes = 0;

    if (PRV_IS_SECOND_BYTE_REQUIRED(ubCommandB1))
    {
        switch (PRV_SECOND_BYTE_COMMAND_MASK(ubCommandB2))
        {
        case 0x20:
        case 0x28:
        case 0x30:
        case 0x38:
        case 0x40:
        case 0x48:
        case 0x50:
        case 0x58:
        case 0x60:
        case 0x68:
        case 0x70:
        case 0x78:

        case 0xA0:
        case 0xA8:
        case 0xB0:
        case 0xB8:
        case 0xC0:
        case 0xC8:
        case 0xD0:
        case 0xD8:
        case 0xE0:
        case 0xE8:
        case 0xF0:
        case 0xF8:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            ubNumberOfAssociatedDataBytes = 1;
            break;
        
        case 0x00:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 0 data byte command, C2 CS [0x00 -> 0x07] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 2;
            break;
        
        case 0x08:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 1 data byte command, C2 CS [0x08 -> 0x0F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 3;
            break;
        
        case 0x10:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 2 data byte command, C2 CS [0x10 -> 0x17] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 4;
            break;

        case 0x18:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 3 data byte command, C2 CS [0x18 -> 0x1F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 5;
            break;

        case 0x80:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 4 data byte command, C3 CS [0x80 -> 0x87] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 6;
            break;

        case 0x88:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 5 data byte command, C3 CS [0x88 -> 0x8F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 7;
            break;

        default:
            ubNumberOfAssociatedDataBytes = 0;
        }
    }

    return ubNumberOfAssociatedDataBytes;
}

/*--------------------------------------------------------------------------
Function Name: PRV_ProcessThreeByteCommand
*/
static UBYTE PRV_ProcessThreeByteCommand(UBYTE ubCommandB1,
                                         UBYTE ubCommandB2,
                                         UBYTE ubCommandB3)
{
    UBYTE ubNumberOfAssociatedDataBytes = 0;

    if (PRV_IS_SECOND_BYTE_REQUIRED(ubCommandB1))
    {
        if (PRV_IS_THIRD_BYTE_REQUIRED(ubCommandB2))
        {
            if ((ubCommandB2 & 0xF0) == 0x90)
            {
                ubNumberOfAssociatedDataBytes = ubCommandB3 & 0x3F;
            }
        }
    }

    /* CQ 92220 Add the ETX and Command Byte to the ubNumberOfAssociatedDataBytes + 2 */
    /* CQ 92220 As above */
    return (ubNumberOfAssociatedDataBytes + 2);
}

/*--------------------------------------------------------------------------
Function Name: PRV_ProcessUnHandledCommand
*/
static void PRV_ProcessUnHandledCommand(UBYTE ubCommand,
                                        UBYTE *pubAdditionalCmdDataPtr,
                                        UBYTE ubAdditionalCmdDataLength)
{
    if (PRV_IS_C1_CONTROL_CODE(ubCommand))
    {
        /* C1 Code Set - Caption Command Control Codes. */
        /* The C1 code set contains captioning command codes (window create, set pen attributes...). */
        /* It comprises of 32 addressable codes that range from 0x80 to 0x9F. */

        if ((ubCommand != 0x90) && (ubCommand != 0x91))
        {
            UBYTE ubETXCommand = PRV_ETX_CHARACTER_CODE;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_ProcessUnHandledCommand", "ETX"));
#if 1
            /* Impulse an ETX comand to flush any pending text segments. */
            PRV_AccumulateCharacter(ubETXCommand, NULL, 0);/* SMP: Why is this commented? */
#endif
        }
        
        switch (ubCommand)
        {
#if 1 /* SMP: Why is this commented? */
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84:
        case 0x85:
        case 0x86:
        case 0x87:
            /* Set current window (CWx). */
            {
                UBYTE ubWindowIdentifier = ubCommand & 0x07;

                CCS_ClientGraphics_SetActiveWindow(ubWindowIdentifier);
            }
            break;

        case 0x88:
            /* Clear Windows (CLW). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubWindowMap = *pubAdditionalCmdDataPtr;
                UBYTE ubWindowIndex;

                for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
                {
                    if (ubWindowMap & (0x01 << ubWindowIndex))
                    {
                        CCS_ClientGraphics_ClearWindow(ubWindowIndex);
                    }
                }
            }
            break;

        case 0x89:
            /* Display Windows (DSW). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubWindowMap = *pubAdditionalCmdDataPtr;
                UBYTE ubWindowIndex;

                for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
                {
                    if (ubWindowMap & (0x01 << ubWindowIndex))
                    {
                        CCS_ClientGraphics_ShowWindow(ubWindowIndex);
                    }
                }
            }
            break;

        case 0x8A:
            /* Hide Windows (HDW). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubWindowMap = *pubAdditionalCmdDataPtr;
                UBYTE ubWindowIndex;

                for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
                {
                    if (ubWindowMap & (0x01 << ubWindowIndex))
                    {
                        CCS_ClientGraphics_HideWindow(ubWindowIndex);
                    }
                }
            }
            break;

        case 0x8B:
            /* Toggle Windows (TGW). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubWindowMap = *pubAdditionalCmdDataPtr;
                UBYTE ubWindowIndex;

                for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
                {
                    if (ubWindowMap & (0x01 << ubWindowIndex))
                    {
                        CCS_ClientGraphics_ToggleWindow(ubWindowIndex);
                    }
                }
            }
            break;

        case 0x8C:
            /* Delete Windows (DLW). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubWindowMap = *pubAdditionalCmdDataPtr;
                UBYTE ubWindowIndex;

                for (ubWindowIndex = 0; ubWindowIndex < PRV_CAPTION_WINDOW_COUNT; ubWindowIndex++)
                {
                    if (ubWindowMap & (0x01 << ubWindowIndex))
                    {
                        CCS_ClientGraphics_DestroyWindow(ubWindowIndex);
                    }
                }
            }
            break;
#endif
        case 0x8D: /* Delay (DLY).        */
        case 0x8E: /* Delay Cancel (DLC). */
        case 0x8F: /* Reset (RST).        */
            /* 
            These commands are handled when the caption data is parsed.
            So when consuming caption data, these commands are ignored. 
            */
            break;

        case 0x90:
            /* Set Pen Attributes (SPA). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE   ubPenSize;
                UBYTE   ubFontStyle;
                UBYTE   ubCaptionTag;
                UBYTE   ubOffset;
                UBYTE   ubItalic;
                UBYTE   ubUnderlined;
                UBYTE   ubEdgeType;
                BOOLEAN bItalic;
                BOOLEAN bUnderlined;

                UBYTE   ubBitOffset  = 0;
                USHORT  usByteOffset = 0;

                /* Populate pen attribute parameters. */
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubCaptionTag);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubOffset);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubPenSize);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubItalic);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubUnderlined);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 3, &usByteOffset, &ubBitOffset, &ubEdgeType);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 3, &usByteOffset, &ubBitOffset, &ubFontStyle);

                /* Set flags. */
                bItalic     = (ubItalic)     ? (TRUE) : (FALSE);
                bUnderlined = (ubUnderlined) ? (TRUE) : (FALSE);

                CCS_ClientGraphics_SetPenAttributes(ubPenSize,
                                                        ubFontStyle,
                                                        ubCaptionTag,
                                                        ubOffset,
                                                        bItalic,
                                                        bUnderlined,
                                                        ubEdgeType);
                
            }
            break;

        case 0x91:
            /* Set Pen Color (SPC). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubFGColor;
                UBYTE ubFGOpacity;
                UBYTE ubBGColor;
                UBYTE ubBGOpacity;
                UBYTE ubSkip;
                UBYTE ubEdgeColor;

                UBYTE   ubBitOffset  = 0;
                USHORT  usByteOffset = 0;

                /* Populate pen attribute parameters. */
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubFGOpacity);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubFGColor);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubBGOpacity);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubBGColor);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubEdgeColor);

                CCS_ClientGraphics_SetPenColor(ubFGColor,
                                                   ubFGOpacity,
                                                   ubBGColor,
                                                   ubBGOpacity,
                                                   ubEdgeColor);
            }
            break;

        case 0x92:
            /* Set Pen Location (SPL). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE ubRow;
                UBYTE ubColumn;
                UBYTE ubSkip;

                UBYTE   ubBitOffset  = 0;
                USHORT  usByteOffset = 0;

                /* Populate pen attribute parameters. */
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubRow);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubColumn);

                CCS_ClientGraphics_SetPenLocation(ubRow, ubColumn);
            }
            break;

        case 0x93:
        case 0x94:
        case 0x95:
        case 0x96:
            /* Unused command. */
            break;

        case 0x97:
            /* Set Window Attributes (SWA). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE   ubJustification;
                UBYTE   ubPrintDirection;
                UBYTE   ubScrollDirection;
                UBYTE   ubEnableWordWrapping;
                UBYTE   ubDisplayEffect;
                UBYTE   ubEffectDirection;
                UBYTE   ubEffectSpeed;
                UBYTE   ubPlaneColor;
                UBYTE   ubPlaneOpacity;
                UBYTE   ubBorderType;
                UBYTE   ubBorderColor;
                UBYTE   ubBorderMsbBit;

                BOOLEAN bEnableWordWrapping;

                UBYTE   ubBitOffset  = 0;
                USHORT  usByteOffset = 0;

                /* Populate pen attribute parameters. */
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubPlaneOpacity);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubPlaneColor);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubBorderType);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubBorderColor);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubBorderMsbBit);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubEnableWordWrapping);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubPrintDirection);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubScrollDirection);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubJustification);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubEffectSpeed);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubEffectDirection);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubDisplayEffect);

                bEnableWordWrapping  = (ubEnableWordWrapping) ? (TRUE) : (FALSE);
                ubBorderType        |= ubBorderMsbBit << 2;

                CCS_ClientGraphics_SetWindowAttributes(ubJustification,
                                                           ubPrintDirection,
                                                           ubScrollDirection,
                                                           bEnableWordWrapping,
                                                           ubDisplayEffect,
                                                           ubEffectDirection,
                                                           ubEffectSpeed,
                                                           ubPlaneColor,
                                                           ubPlaneOpacity,
                                                           ubBorderType,
                                                           ubBorderColor);
            }
            break;


        case 0x98:
        case 0x99:
        case 0x9A:
        case 0x9B:
        case 0x9C:
        case 0x9D:
        case 0x9E:
        case 0x9F:
            /* Define Window (DFx). */
            if (ubAdditionalCmdDataLength)
            {
                UBYTE   ubSkip;
                UBYTE   ubPriority;
                UBYTE   ubAnchorPointId;
                UBYTE   ubUseRelativeCoordinates;
                UBYTE   ubAnchorVerticalPosition;
                UBYTE   ubAnchorHorizontalPosition;
                UBYTE   ubRowCount;
                UBYTE   ubColumnCount;
                UBYTE   ubRowLocked;
                UBYTE   ubColumnLocked;
                UBYTE   ubVisible;
                UBYTE   ubWindowStyleId;
                UBYTE   ubPenStyleId;
                UBYTE   ubWindowIdentifier = ubCommand & 0x07;

                BOOLEAN bUseRelativeCoordinates;
                BOOLEAN bRowLocked;
                BOOLEAN bColumnLocked;
                BOOLEAN bVisible;

                UBYTE   ubBitOffset  = 0;
                USHORT  usByteOffset = 0;

                /* Populate pen attribute parameters. */
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubVisible);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubRowLocked);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubColumnLocked);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 3, &usByteOffset, &ubBitOffset, &ubPriority);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 1, &usByteOffset, &ubBitOffset, &ubUseRelativeCoordinates);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 7, &usByteOffset, &ubBitOffset, &ubAnchorVerticalPosition);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 8, &usByteOffset, &ubBitOffset, &ubAnchorHorizontalPosition);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubAnchorPointId);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 4, &usByteOffset, &ubBitOffset, &ubRowCount);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 6, &usByteOffset, &ubBitOffset, &ubColumnCount);

                PRV_ReadParameter(pubAdditionalCmdDataPtr, 2, &usByteOffset, &ubBitOffset, &ubSkip);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 3, &usByteOffset, &ubBitOffset, &ubWindowStyleId);
                PRV_ReadParameter(pubAdditionalCmdDataPtr, 3, &usByteOffset, &ubBitOffset, &ubPenStyleId);

                /* Set flags. */
                bUseRelativeCoordinates = (ubUseRelativeCoordinates) ? (TRUE) : (FALSE);
                bRowLocked              = (ubRowLocked)              ? (TRUE) : (FALSE);
                bColumnLocked           = (ubColumnLocked)           ? (TRUE) : (FALSE);
                bVisible                = (ubVisible)                ? (TRUE) : (FALSE);

                CCS_ClientGraphics_CreateWindow(ubWindowIdentifier,
                                                    ubPriority,
                                                    ubAnchorPointId,
                                                    bUseRelativeCoordinates,
                                                    ubAnchorVerticalPosition,
                                                    ubAnchorHorizontalPosition,
                                                    ubRowCount,
                                                    ubColumnCount,
                                                    bRowLocked,
                                                    bColumnLocked,
                                                    bVisible,
                                                    ubWindowStyleId,
                                                    ubPenStyleId);

            }
            break;
        }
    }
    else
    {
        PRV_AccumulateCharacter(ubCommand, pubAdditionalCmdDataPtr, ubAdditionalCmdDataLength);
    }
}

/*--------------------------------------------------------------------------
Function Name: PRV_AccumulateCharacter
*/
static BOOLEAN PRV_AccumulateCharacter(UBYTE ubCommand,
                                       UBYTE *pubAdditionalCmdDataPtr,
                                       UBYTE ubAdditionalCmdDataLength)
{
    BOOLEAN bReturn = TRUE;

    USHORT usCharacterCode = ubCommand;

    if (ubAdditionalCmdDataLength != 0)
    {
        if (pubAdditionalCmdDataPtr != NULL)
        {
            /* 
            We have a multi-byte character code, remap it to C1 code space. 
            */

            if (PRV_IS_G2_OR_G3_CHARACTER_CODE(usCharacterCode, ubAdditionalCmdDataLength))
            {
                usCharacterCode = PRV_TranslateToUnicode(*pubAdditionalCmdDataPtr);
            }
            else
            {
                /* Extended code(s) from C2 and C3 code sets identified. */
                /* Decoder must skip the whole extended code frame. */
                /* Extended Code Frame: EXT1, ExtCode, <DataN>. */

                usCharacterCode = PRV_SKIP_CHARACTER_CODE;             
            }
        }
        else
        {
            /* Invalid parameter. */
            bReturn = FALSE;
        }
    }
    else
    {
#if 0  /* Currently we are not supporting unicode char set*/
        if (usCharacterCode == 0x7F)
        {
            usCharacterCode = CCS_PARSER_EIA708_UNICODE_MUSIC_EIGHTH_NOTE;
        }
        else if (usCharacterCode == 0xAD) /* Soft hyphen CQ.105443 */
        {
            usCharacterCode = '-'; /* Use regular hyphen-minus glyph */
        }
#endif
    }

    /* Accumulate character. */
    if (CCS_ClientGraphics_RenderCharacter(usCharacterCode) != eSuccess)
    {
        /* Failed to update caption text segment. */
        bReturn = FALSE;
    }
    
    return bReturn;
}

/*--------------------------------------------------------------------------
Function Name: PRV_TranslateToUnicode
*/
static USHORT PRV_TranslateToUnicode(UBYTE ubG2orG3CharacterCode)
{
    USHORT  usSearchIndex      = 0;
    USHORT  usUnicodeCharacter = CCS_PARSER_EIA708_UNICODE_UNSUPPORTED_CHARACTER;
    USHORT  usMaxSearchRange   = sizeof(gatTranslateG2AndG3ToUnicode) / (sizeof(gatTranslateG2AndG3ToUnicode[0]));
    BOOLEAN bCodeTranslated    = FALSE;

    /* Translate G2 / G3 character codes to their unicode equivalent. */
    do
    {
        if (gatTranslateG2AndG3ToUnicode[usSearchIndex].ubCharacterCode == ubG2orG3CharacterCode)
        {
            usUnicodeCharacter = gatTranslateG2AndG3ToUnicode[usSearchIndex].usUnicodeCharacterCode;
            bCodeTranslated    = TRUE;
        }
        else
        {
            usSearchIndex++;
        }

    } while ((bCodeTranslated == FALSE) && (usSearchIndex < usMaxSearchRange));

    return usUnicodeCharacter;
}

/*--------------------------------------------------------------------------
Function Name: PRV_ReadParameter
*/
static void PRV_ReadParameter(UBYTE  *pubDataStream,
                              UBYTE  ubLengthInBits,
                              USHORT *pusByteOffset,
                              UBYTE  *pubBitOffset,
                              UBYTE  *pubParameterValue)
{
    if ((pubDataStream     != NULL) &&
        (ubLengthInBits    != 0) &&
        (pusByteOffset     != NULL) &&
        (pubBitOffset      != NULL) &&
        (pubParameterValue != NULL))
    {
        ULONG ulValue;

        gtData.tDataStreamClass.pfGetNextBits(pubDataStream,
                                              ubLengthInBits,
                                              &ulValue,
                                              pusByteOffset,
                                              pubBitOffset);

        *pubParameterValue = (UBYTE) ulValue;
    }
    else
    {
        /* Invalid parameter. */
        /* Do Nothing. */
    }
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Open
*/
CCS_ReturnT CCM_CodingLayer_Open(void)
{
    PRV_OpenModule();

    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Close
*/
CCS_ReturnT CCM_CodingLayer_Close(void)
{
    PRV_CloseModule();

    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Reset
*/
CCS_ReturnT CCM_CodingLayer_Reset(void)
{
    /* Cancel timer. */
    PRV_UnInstallDelayTimer();

    /* Reset coding layer resources. */
    PRV_CloseModule();
    PRV_OpenModule();

    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_TimerExpired
*/

CCS_ReturnT CCM_CodingLayer_TimerExpired(void)
{
    PRV_UnInstallDelayTimer();
    return eSuccess;
}


/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_ProcessCaptionData
*/
CCS_ReturnT CCM_CodingLayer_ProcessCaptionData(CCS_UtilitiesByteBufferDataT ptBufferData)
{
    CCS_ReturnT tReturnCode = eSuccess;

    if (ptBufferData != NULL)
    {
        BOOLEAN bBufferProcessingPending = TRUE;
        ULONG   ulBytesInBuffer;

        /* Reset peek pointer to peek bytes starting from the read pointer. */
        CCM_CCByteBufferResetPeekPtr(ptBufferData);

        ulBytesInBuffer = ptBufferData->ulBufferBytesUsed;

        /* Check if delay has expired. */
        if (gtData.tDelay.bIsActive)
        {
            ULONG ulCurrentTime = OSTimeGet();

            if ( ( (LONG) ulCurrentTime - (LONG) gtData.tDelay.ulTimeout) >= 0L)
            {
                PRV_UnInstallDelayTimer();
            }
        }

        while (bBufferProcessingPending)
        {
            BOOLEAN bSuccess                 = TRUE;
            BOOLEAN bCeaseIterating          = FALSE;
            ULONG   ulNumberOfBytesProcessed = 0;
            ULONG   ulPeekByteOffset         = 0;

            /* Start processing bytes in buffer. Update the pending flag. */
            bBufferProcessingPending = FALSE;

            while ((bSuccess        == TRUE)  && 
                   (bCeaseIterating == FALSE) && 
                   (ulNumberOfBytesProcessed < ulBytesInBuffer))
            {
                UBYTE ubCaptionCommand = 0;
                UBYTE aubAdditionalCommandData[PRV_COMMAND_MAX_DATA_LENGTH];
                UBYTE ubAdditionalCommandDataLength;


                CCM_CCByteBufferResetPeekPtr(ptBufferData);

                /* Offset peek pointer by number of bytes read. */
                if (gtData.tDelay.bIsActive)
                {
                    UBYTE * pubDataChunk;
                    CCM_CCByteBufferReadChunk(ptBufferData, ulPeekByteOffset, &pubDataChunk);
                }

                /* Check for complete command in the buffer. */
                bSuccess = PRV_ParseNextCommand(ptBufferData,
                                                ulBytesInBuffer,
                                                ulNumberOfBytesProcessed,
                                                ulPeekByteOffset,
                                                &ubCaptionCommand,
                                                &aubAdditionalCommandData[0],
                                                &ubAdditionalCommandDataLength);

                if (bSuccess)
                {
                    BOOLEAN bResetPeekByteOffset = FALSE;

                    /* Is the command handled by the coding layer? */
                    switch (ubCaptionCommand)
                    {
                    case 0x8D:  /* Delay Command. */

                        if (gtData.tDelay.bIsActive)
                        {
                            /* Previous delay command is active. We will process this command on 
                            the next process cycle. */
                        }
                        else
                        {
                            UBYTE ubDelay = aubAdditionalCommandData[0];

                            if (ubDelay != 0)
                            {
                                /* Setup delay. */
                                PRV_InstallDelayTimer(ubDelay);

                                /* Acknowledge byte peeks, read pointer equals peek pointer. */
                                /*cbUpdatePeek(ptCaptionDataBuffer);*/
                                CCM_CCByteBufferUpdateReadPtr(ptBufferData);

                                /* As we have acknowledged the bytes up to the delay command (read pointer 
                                equals the peek pointer), we must reset the peek offset variable to peek data 
                                from correct position in the buffer. */
                                bResetPeekByteOffset = TRUE;
                            }
                        }
                        break;

                    case 0x8E:  /* Cancel Command. */

                        /* Active delay has been cancelled. We will overwrite the cancel command
                        with unused command code. */
                        ubCaptionCommand = PRV_UNUSED_COMMAND_CODE;

                        if (gtData.tDelay.bIsActive)
                        {
                            /* Cancel delay. */
                            PRV_UnInstallDelayTimer();

                            /* Continue processing the buffer data from the delay command. */
                            bBufferProcessingPending = TRUE;
                            bCeaseIterating          = TRUE;
                        }
                        else
                        {
                            /* Acknowledge byte peeks, read pointer equals peek pointer. */
                            /*cbUpdatePeek(ptCaptionDataBuffer);*/
                            CCM_CCByteBufferUpdateReadPtr(ptBufferData);

                            /* As we have acknowledged the bytes up to the delay command (read pointer 
                            equals the peek pointer), we must reset the peek offset variable to peek data 
                            from correct position in the buffer. */
                            bResetPeekByteOffset = TRUE;
                        }
                        break;

                    case 0x8F:  /* Reset Command. */

                        /* Cancel delay timer. */
                        PRV_UnInstallDelayTimer();

                        /* Reset coding layer. */
                        PRV_CloseModule();
                        PRV_OpenModule();

                        /* Update read pointer to equal peek pointer, all 'peeked' data will be marked
                        as processed. This will essentially ignore all data before the reset command. */
                        CCM_CCByteBufferUpdateReadPtr(ptBufferData);
                        break;

                    default:    /* Command not handled by coding layer, forward it on. */
                    
                        /* If the Delay timer Active - If so Check for a possible buffer everflow */
                        if (gtData.tDelay.bIsActive)
                        {
                            /* Delay command is active, so leave data in the buffer. */
                            /* AJP Added check for buffer overflow during an active delay */
                            if (ulPeekByteOffset+ ubAdditionalCommandDataLength >= PRV_SERVICE_INPUT_BUFFER_SIZE)
                            {
                                PRV_UnInstallDelayTimer();
                                
                                continue;
                            }
                            /* AJP End */
                        }
                        else
                        {
                            /* Forward the data on to be processed. */
                            PRV_ProcessUnHandledCommand(ubCaptionCommand,
                                                        &aubAdditionalCommandData[0],
                                                        ubAdditionalCommandDataLength);

                            /* Acknowledge byte peeks, read pointer equals peek pointer. */
                            CCM_CCByteBufferUpdateReadPtr(ptBufferData);
                        }
                        break;
                    }

                    /* Update number of bytes processed from the buffer. */
                    ulNumberOfBytesProcessed += ((ULONG)ubAdditionalCommandDataLength) + 1;

                    /* If delay is active, update the peek byte counter. */
                    if (gtData.tDelay.bIsActive)
                    {
                        ulPeekByteOffset += ((ULONG)ubAdditionalCommandDataLength) + 1;

                        if (bResetPeekByteOffset)
                        {
                            ulPeekByteOffset = 0;
                        }
                    }                    
                }
                else
                {
                    /* Failed to acquire command from buffer. */
                }
            }
        }
    }
    else
    {
        /* Invalid input parameter. */
        tReturnCode = eErrorBadParameter;
    }

    return tReturnCode;
}

/*=========================================================================
End of File.
=========================================================================*/
