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
File:		CCS_Utilities.c
Purpose:	Implementation of interfaces that form part of the CC Stack Utilities.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.3  $$Author:   kennedyl  $$Date:   Jun 14 2005 14:02:54  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "cctypes.h"
#include "ccutil.h"
#include "datastrm.h"
#include "timer.h"
#include "ccbuffer.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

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

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesInitialise
*/
CCS_ReturnT CCS_UtilitiesInitialise(void)
{
    CCS_ReturnT tReturn = eSuccess;

    /* Data Stream class does not need to be initialised. */

    /* Initialise Timer class. */
    if (CCM_TimerInitialise() == eSuccess)
    {
        /* Initialise CC Byte buffer class.*/
        tReturn = CCM_CCByteBufferInitialise();
    }
    else
    {
        tReturn = eErrorCommandNotDone;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesTerminate
*/
CCS_ReturnT CCS_UtilitiesTerminate(void)
{
    /* Terminate use of Timer class. */
    (void) CCM_TimerTerminate();

    /* Terminate use of CC Byte Buffer class. */
    (void) CCM_CCByteBufferTerminate();

    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewDataStream
*/
CCS_ReturnT CCS_UtilitiesNewDataStream(CCS_UtilitiesDataStreamClassT *ptDataStreamObject)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptDataStreamObject != NULL)
    {
        /* Populate class structure. */
        ptDataStreamObject->pfGetNextBit  = (CCS_UtilitiesDataStreamNextBitFuncT*)CCM_DataStreamExtractBit;
        ptDataStreamObject->pfGetNextBits = (CCS_UtilitiesDataStreamNextBitsFuncT*)CCM_DataStreamExtractBits;
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewTimer
*/
CCS_ReturnT CCS_UtilitiesNewTimer(CCS_UtilitiesTimerClassT *ptTimerObject)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptTimerObject != NULL)
    {
        /* Populate class structure. */
        ptTimerObject->pfStart        = (CCS_UtilitiesStartTimerFuncT*)CCM_TimerCreate;
        ptTimerObject->pfStop         = (CCS_UtilitiesStopTimerFuncT*)CCM_TimerDestroy;
        ptTimerObject->pfGetTimerId   = (CCS_UtilitiesGetTimerIdFuncT*)CCM_TimerAcquireTimerId;
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewByteBuffer
*/
CCS_ReturnT CCS_UtilitiesNewByteBuffer(CCS_UtilitiesByteBufferClassT *ptByteBufferObject)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptByteBufferObject != NULL)
    {
        /* Populate class structure. */
        ptByteBufferObject->pfCreate         = (CCS_UtilitiesByteBufferCreateFuncT*)CCM_CCByteBufferCreate;
        ptByteBufferObject->pfDestroy        = (CCS_UtilitiesByteBufferDestroyFuncT*)CCM_CCByteBufferDestroy;
        ptByteBufferObject->pfReset          = (CCS_UtilitiesByteBufferResetFuncT*)CCM_CCByteBufferClear;
        ptByteBufferObject->pfResetPeekPtr   = (CCS_UtilitiesByteBufferResetPeekPointerFuncT*)CCM_CCByteBufferResetPeekPtr;
        ptByteBufferObject->pfResetPokePtr   = (CCS_UtilitiesByteBufferResetPokePointerFuncT*)CCM_CCByteBufferResetPokePtr;
        ptByteBufferObject->pfUpdateReadPtr  = (CCS_UtilitiesByteBufferUpdateReadPointerFuncT*)CCM_CCByteBufferUpdateReadPtr;
        ptByteBufferObject->pfUpdateWritePtr = (CCS_UtilitiesByteBufferUpdateWritePointerFuncT*)CCM_CCByteBufferUpdateWritePtr;
        ptByteBufferObject->pfPeekReadByte   = (CCS_UtilitiesByteBufferPeekReadByteFuncT*)CCM_CCByteBufferPeekReadByte;
        ptByteBufferObject->pfPeekReadChunk  = (CCS_UtilitiesByteBufferPeekReadChunkFuncT*)CCM_CCByteBufferReadChunk;
        ptByteBufferObject->pfPokeWriteByte  = (CCS_UtilitiesByteBufferPokeWriteByteFuncT*)CCM_CCByteBufferWriteByte;
        ptByteBufferObject->pfPokeWriteChunk = (CCS_UtilitiesByteBufferPokeWriteChunkFuncT*)CCM_CCByteBufferWriteChunk;
        ptByteBufferObject->pfReadChunk      = (CCS_UtilitiesByteBufferReadChunkFuncT*)CCM_CCByteBufferRead;
        ptByteBufferObject->pfWriteChunk     = (CCS_UtilitiesByteBufferWriteChunkFuncT*)CCM_CCByteBufferWrite;

        ptByteBufferObject->pfGetNumberOfBytesUsed = (CCS_UtilitiesByteBufferGetNumberOfUsedBytesFuncT*)CCM_CCByteBufferGetNumberOfBytesUsed;
        ptByteBufferObject->pfGetNumberOfBytesFree = (CCS_UtilitiesByteBufferGetNumberOfFreeBytesFuncT*)CCM_CCByteBufferGetNumberOfBytesFree;
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*=========================================================================
End of File.
=========================================================================*/
