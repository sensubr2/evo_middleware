/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		Parser.h
Purpose:	Implementation of interfaces that form part of the CC Stack Parser.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.12  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <stdio.h>
#include <string.h>

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "apitype.h"
#include "apixdbg.h"

#include "hditype.h"
#include "hdievent.h"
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
#include "timer.h"
#include "coding.h"
#include "coretask.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#ifdef WIN32
#define CCP_SYS_TICKS_PER_SECOND	15
#else
#define CCP_SYS_TICKS_PER_SECOND	100
#endif

#define CCP_PARSER_CIRCULAR_BUFFER_SIZE    1024
#define CCP_PARSER_RESERVE_BUFFER_SIZE     256

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------------*/
/**
 * Function to handle SI buffer timer expiration
 */
static void CCP_SIBufferTimerExpired(void);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

extern OS_EVENT *coding_buff_sem; /**< coding buffer semaphore */

static CCS_UtilitiesByteBufferClassT gtCodingInputCircularBufferObj; /**< global coding input circular buffer object */
static UBYTE gaubCodingInputBuffer[CCP_PARSER_CIRCULAR_BUFFER_SIZE]; /**< global coding input buffer */

static CCS_ParserCaptionAttributesT gtCurrentAttributes = {
                                                                  ePenSize_Standard,        /**< pen size */
                                                                  ePenFontStyle_Default,    /**< pen font style */
                                                                  ePenEdgeEffect_None,      /**< pen edge type */
                                                                  ePenColor_White,          /**< pen foreground colour */
                                                                  ePenColor_Black,          /**< pen background colour */
                                                                  ePenColor_Default,       /**< pen edge colour */
                                                                  eWindowColor_Default,     /**< window fill colour */
                                                                  ePenOpacity_Default,      /**< pen opacity */
                                                                  ePenOpacity_Default,      /**< pen background opacity */
                                                                  eWindowOpacity_Solid,     /**< window fill opacity */
                                                                  0                         /**< attribute override mask */
                                                              };

static CCS_UtilitiesTimerClassT gtTimerClass; /**< global timer class */

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCP_SIBufferTimerExpired
*/
static void CCP_SIBufferTimerExpired(void)
{
    /*SIBuf_TimerExpired(&gtCCInternalObject);*/

    (void) CCM_CodingLayer_TimerExpired();
    /* Forward data on through Coding Layer, Presentation etc. */
    (void) CCM_CodingLayer_ProcessCaptionData(gtCodingInputCircularBufferObj.ptInstanceData);
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCS_ParserInitialise
*/
CCS_ReturnT CCS_ParserInitialise(void)
{
    CCS_ReturnT tReturn = eSuccess;

    /* Initialise timer class. */
    tReturn = CCS_UtilitiesNewTimer(&gtTimerClass);

    if (tReturn == eSuccess)
    {
        /* Initialise graphics. */
        if (CCS_ClientGraphics_Open() == eSuccess)
        {
            /* Initialise CC parser buffer. */
            if (CCS_UtilitiesNewByteBuffer(&gtCodingInputCircularBufferObj) != eSuccess)
            {
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ParserInitialise", " ERROR : FAILED TO CREATE 708 PACKET BUFFER OBJECT"));

                tReturn = eErrorCommandNotDone;
            }
            else
            {
                /* create coding packet data buffer. */
                tReturn = gtCodingInputCircularBufferObj.pfCreate(sizeof(gaubCodingInputBuffer),
                                    CCP_PARSER_RESERVE_BUFFER_SIZE,
                                    gaubCodingInputBuffer,
                                    &gtCodingInputCircularBufferObj.ptInstanceData);
            }
            
            if (tReturn == eSuccess)
            {
                /* Initialise Coding layer. */
                if (CCM_CodingLayer_Open() != eSuccess)
                {
                    tReturn = eErrorCommandNotDone;
                }
            }
            else
            {
                /* Failed to initialise buffer for CC parser. */
                tReturn = eErrorCommandNotDone;
            }
        }
        else
        {
            /* Failed to open client graphics for operation. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Failed to initialise timer class. */
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_ParserTerminate
*/
CCS_ReturnT CCS_ParserTerminate(void)
{
    CCS_ReturnT tReturn = eSuccess;

    /* Do nothing. */
    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_ParserGetCaptionAttributes
*/
CCS_ReturnT CCS_ParserGetCaptionAttributes(CCS_ParserCaptionAttributesT *ptAttributes)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptAttributes != NULL)
    {
        memcpy(ptAttributes, &gtCurrentAttributes, sizeof(CCS_ParserCaptionAttributesT));
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }
    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_ParserProcessCaptionData
*/
CCS_ReturnT CCS_ParserProcessCaptionData(CC_PL_CODING_DATA_READY *ptCCData)
{
    CCS_ReturnT tReturn = eSuccess;
    CCS_UtilitiesByteBufferDataT ptBufferData;

    if ((ptCCData != NULL)
        && (ptBufferData = ptCCData->coding_buffer) != NULL)
    {
        ULONG    ulByteCount;
        UBYTE    ubSemaphoreReturn;
        ULONG    ulLoopIndex;
        UBYTE  * pubCurrentByte;

        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ParserProcessCaptionData", "byte count = %d", ptBufferData->ulBufferBytesUsed));

        OSSemPend(coding_buff_sem, 0, &ubSemaphoreReturn);

        /* Copy data from ptCodingBuffer to gauchCodingInputBuffer. */
        tReturn = CCM_CCByteBufferResetPeekPtr(ptBufferData);

        ulByteCount = ptBufferData->ulBufferBytesUsed;

        for (ulLoopIndex = 0; ulLoopIndex < ulByteCount && (tReturn == eSuccess); ulLoopIndex++)
        {
            tReturn = CCM_CCByteBufferPeekReadByte(ptBufferData, &pubCurrentByte);
            if (tReturn == eSuccess)
            {
                tReturn = CCM_CCByteBufferWriteByte(gtCodingInputCircularBufferObj.ptInstanceData, *pubCurrentByte);
            }
        }

        CCM_CCByteBufferUpdateReadPtr(ptBufferData);

        CCM_CCByteBufferUpdateWritePtr(gtCodingInputCircularBufferObj.ptInstanceData);

        (void)OSSemPost(coding_buff_sem);

        /* Forward data on through Coding Layer, Presentation etc. */
        CCM_CodingLayer_ProcessCaptionData(gtCodingInputCircularBufferObj.ptInstanceData);
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ParserProcessCaptionData", "tReturn = eErrorBadParameter"));
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_ParserReset
*/
CCS_ReturnT CCS_ParserReset(UBYTE ubResetType)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ubResetType == CCS_PARSER_RESET_COLD)
    {
        tReturn = CCM_CodingLayer_Reset();
    }
    
    if(tReturn == eSuccess )
    {
        tReturn = gtCodingInputCircularBufferObj.pfReset(gtCodingInputCircularBufferObj.ptInstanceData);
    }
    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_ParserTimerExpired
*/
CCS_ReturnT CCS_ParserTimerExpired(void)
{
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ParserTimerExpired", "Start - Delay Timer Expired"));

    CCP_SIBufferTimerExpired();

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_ParserTimerExpired" ,"Finish - Delay Timer Expired"));

    return eSuccess;
}

/*=========================================================================
End of File.
=========================================================================*/
