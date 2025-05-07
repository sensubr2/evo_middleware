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
File:       CCM_CCByteBuffer.c
Purpose:    Declaration of types and interfaces to the  byte buffer class.

            The  byte buffer class implements the  buffer 
            producer / consumer model for bytes. Filling and emptying the buffer
            is done with standard class reader and writer interfaces.

            Also provided is functionality to 'roll-back' previously written chunk. 
            This is accomplished by Interim readers and writers.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.5  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:14  $
=========================================================================*/

/** \file */

/**
 * \defgroup CCByteBuffer Closed Caption byte buffers
 * \ingroup ClosedCaptionStack
 * \brief Byte buffers for processing and handing on closed caption data between layers in the closed caption stack.
 */
 
/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <stdio.h>
#include <string.h>

/* Module-scope Headers. */
#include "type.h" 
#include "ucos.h"
#include "apixdbg.h"

#include "cctypes.h"
#include "ccdebug.h"
#include "ccutil.h"
#include "ccbuffer.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define PRV_CC_BYTE_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS 10 /**< maximum number of buffers that can be managed */

/*==========================================================================
File scope macros.
=========================================================================*/

/*#define PRV_CC_BYTE_BUFFER_GET_MAX_VALUE(Data1, Data2) (((Data1) > (Data2)) ? (Data1) : (Data2)) */
#define PRV_CC_BYTE_BUFFER_GET_MIN_VALUE(Data1, Data2) (((Data1) < (Data2)) ? (Data1) : (Data2))

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

typedef struct PRV_CCByteBuffers_tag
{
    struct CCS_UtilitiesByteBufferData_tag atBufferData[PRV_CC_BYTE_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS];
    ULONG                   ulNumberBuffersRegistered;
} PRV_CCByteBuffersT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static BOOLEAN            gbInitialised = FALSE;
static OS_EVENT           *posAccessSemaphore;
static PRV_CCByteBuffersT gtCCByteBuffers;

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferInitialise
*/
CCS_ReturnT CCM_CCByteBufferInitialise(void)
{
    CCS_ReturnT tReturn = eSuccess;
    ULONG ulBufferCount = 0;
    UBYTE           ubSemaphoreReturn;

    if (!gbInitialised)
    {
        /* Once created, semaphore cant be deleted. */
        posAccessSemaphore = OSSemCreate(1);
        gbInitialised      = TRUE;
    }

    OSSemPend(posAccessSemaphore, 0, &ubSemaphoreReturn);

    for (ulBufferCount = 0; ulBufferCount < PRV_CC_BYTE_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS; ulBufferCount++)
    {
        memset(&gtCCByteBuffers.atBufferData[ulBufferCount], 
               0, 
               sizeof(struct CCS_UtilitiesByteBufferData_tag));

        gtCCByteBuffers.atBufferData[ulBufferCount].bInUse = FALSE;
    }

    gtCCByteBuffers.ulNumberBuffersRegistered = 0;

    (void) OSSemPost(posAccessSemaphore);

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferTerminate
*/
CCS_ReturnT CCM_CCByteBufferTerminate(void)
{
    /* Do Nothing. */
    return eSuccess;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferCreate
*/
CCS_ReturnT CCM_CCByteBufferCreate(ULONG                   ulBufferSize,
                                       ULONG                   ulReserveSize,
                                       UBYTE                   *pubData,
                                       struct CCS_UtilitiesByteBufferData_tag* *ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ulReserveSize < ulBufferSize) &&
        (pubData       != NULL)        && 
        (ptBufferData  != NULL))
    {
        BOOLEAN bFreeSlotFound = FALSE;
        ULONG   ulBufferCount  = 0;

        struct CCS_UtilitiesByteBufferData_tag *ptFreeBufferInstance = NULL;

        do
        {
            UBYTE ubSemaphoreReturn;

            OSSemPend(posAccessSemaphore, 0, &ubSemaphoreReturn);

            if (gtCCByteBuffers.atBufferData[ulBufferCount].bInUse == FALSE)
            {
                /* Found a free  buffer, so store address and break out of the loop. */
                ptFreeBufferInstance = &gtCCByteBuffers.atBufferData[ulBufferCount];
                bFreeSlotFound = TRUE;

                gtCCByteBuffers.ulNumberBuffersRegistered++;
            }

            (void) OSSemPost(posAccessSemaphore);

            ulBufferCount++;

        } while ((!bFreeSlotFound) && (ulBufferCount < PRV_CC_BYTE_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS));

        if (bFreeSlotFound == TRUE && ptFreeBufferInstance != NULL)
        {
            /* Populate buffer data instance. */
            ptFreeBufferInstance->pubBufferStartPtr     = pubData;
            ptFreeBufferInstance->ulTotalBufferSize     = ulBufferSize;
            ptFreeBufferInstance->ulUsableBufferSize    = (ulBufferSize - ulReserveSize);
            ptFreeBufferInstance->ulReserveBufferSize   = ulReserveSize;
            ptFreeBufferInstance->pubBufferEndPtr       = &pubData[ptFreeBufferInstance->ulUsableBufferSize];
            ptFreeBufferInstance->bInUse = TRUE;

            /* Clear the buffer. */
            if (CCM_CCByteBufferClear((CCS_UtilitiesByteBufferDataT) ptFreeBufferInstance) == eSuccess)
            {
                /* Assign buffer instance. */
                *ptBufferData = (struct CCS_UtilitiesByteBufferData_tag*) ptFreeBufferInstance;
            }
        }
        else
        {
            /* Failed to find a free slot. Max number of managed buffers reached. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferDestroy
*/
CCS_ReturnT CCM_CCByteBufferDestroy(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        /* Check if buffer instance is in use. */
        if (ptBufferData->bInUse == TRUE)
        {
            UBYTE ubSemaphoreReturn;

            /* Reset buffer object. */
            ptBufferData->bInUse = FALSE;

            memset(ptBufferData, 0, sizeof(struct CCS_UtilitiesByteBufferData_tag));

            OSSemPend(posAccessSemaphore, 0, &ubSemaphoreReturn);

            gtCCByteBuffers.ulNumberBuffersRegistered--;

            (void) OSSemPost(posAccessSemaphore);

        }
        else
        {
                /* Invalid buffer instance. */
                tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferClear
*/
CCS_ReturnT CCM_CCByteBufferClear(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        ptBufferData->ulBufferBytesUsed = 0;
        ptBufferData->ulBufferBytesFree = ptBufferData->ulUsableBufferSize;

            /* Reset buffer instance data. */
        ptBufferData->tDynamicData.pubWritePtr = ptBufferData->pubBufferStartPtr;
        ptBufferData->tDynamicData.pubPokePtr = ptBufferData->tDynamicData.pubWritePtr;
        ptBufferData->tDynamicData.pubReadPtr = ptBufferData->pubBufferStartPtr;
        ptBufferData->tDynamicData.pubPeekPtr = ptBufferData->tDynamicData.pubReadPtr;
        ptBufferData->tDynamicData.ulBytesWritten = 0;
        ptBufferData->tDynamicData.ulBytesRead = 0;
    
        ptBufferData->tInterimDynamicData.pubWritePtr = ptBufferData->pubBufferStartPtr;
        ptBufferData->tInterimDynamicData.pubReadPtr = ptBufferData->pubBufferStartPtr;
        ptBufferData->tInterimDynamicData.ulBytesWritten = 0;
        ptBufferData->tInterimDynamicData.ulBytesRead = 0;
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferResetPeekPtr
*/
CCS_ReturnT CCM_CCByteBufferResetPeekPtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            ptBufferData->tDynamicData.pubPeekPtr = ptBufferData->tDynamicData.pubReadPtr;  
            ptBufferData->tDynamicData.ulBytesAlreadyPeeked = 0;
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferUpdateReadPtr
*/
CCS_ReturnT CCM_CCByteBufferUpdateReadPtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            ptBufferData->tDynamicData.pubReadPtr = ptBufferData->tDynamicData.pubPeekPtr;
            if (ptBufferData->ulBufferBytesFree + ptBufferData->tDynamicData.ulBytesAlreadyPeeked > CCM_CIRCULAR_BUFFER_SIZE)
            {
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_CCByteBufferUpdateReadPtr", "Trying to free so many bytes that free takes value bigger than total buffer!"));
                ptBufferData->ulBufferBytesFree = CCM_CIRCULAR_BUFFER_SIZE;    
            }
            else
            {
                ptBufferData->ulBufferBytesFree += ptBufferData->tDynamicData.ulBytesAlreadyPeeked;
            }
            if (ptBufferData->ulBufferBytesUsed < ptBufferData->tDynamicData.ulBytesAlreadyPeeked)
            {
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_CCByteBufferUpdateReadPtr", "Trying to decrease number of bytes used by more than have been used in total!"));
                ptBufferData->ulBufferBytesUsed = 0;
            }
            else
            {
                ptBufferData->ulBufferBytesUsed -= ptBufferData->tDynamicData.ulBytesAlreadyPeeked;
            }
            ptBufferData->tDynamicData.ulBytesRead += ptBufferData->tDynamicData.ulBytesAlreadyPeeked;
            ptBufferData->tDynamicData.ulBytesAlreadyPeeked = 0;
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferPeekReadByte
*/
CCS_ReturnT CCM_CCByteBufferPeekReadByte(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                             UBYTE                            **ppubDataBytePtr)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ptBufferData != NULL) &&
        (ppubDataBytePtr != NULL))
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            /* Verify that we have not already peeked all bytes since last peek update. */
            if (ptBufferData->tDynamicData.ulBytesAlreadyPeeked <= ptBufferData->ulBufferBytesUsed)
            {
                /* Point to the byte that needs to be read. */
                *ppubDataBytePtr = ptBufferData->tDynamicData.pubPeekPtr;

                /* Update peek pointer and read bytes value. */
                ptBufferData->tDynamicData.pubPeekPtr++;

                if (ptBufferData->tDynamicData.pubPeekPtr >= ptBufferData->pubBufferEndPtr)
                {
                                /* Wrap pointer to the beginning of the buffer. */
                                /* Note: Wrap to start of the buffer plus the number of bytes beyond the end we have overlap. */

                    ptBufferData->tDynamicData.pubPeekPtr = ptBufferData->pubBufferStartPtr + 
                                                            (ptBufferData->tDynamicData.pubPeekPtr - ptBufferData->pubBufferEndPtr);
                }

                ptBufferData->tDynamicData.ulBytesAlreadyPeeked++;
            }
            else
            {
                /* Bytes have already been peeked. */
                tReturn = eErrorCommandNotDone;
            }
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferReadChunk
*/
CCS_ReturnT CCM_CCByteBufferReadChunk(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                 ULONG                   ulBytesToRead,
                                          UBYTE                            **ppubDataChunkPtr)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ptBufferData     != NULL) &&
        (ulBytesToRead    != 0)    &&
        (ppubDataChunkPtr != NULL))
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            /* Ensure bytes to read is less then reserve size. */
            if (ulBytesToRead < ptBufferData->ulReserveBufferSize)
            {
                if ((ulBytesToRead + ptBufferData->tDynamicData.ulBytesAlreadyPeeked) <= ptBufferData->ulBufferBytesUsed)
                {
                    /* Check if chunk of data does beyond end of usable section. */
                    if ((ptBufferData->tDynamicData.pubPeekPtr + ulBytesToRead) >= ptBufferData->pubBufferEndPtr)
                    {
                        /* We have read past the end, fill reserve with start buffer data to create a wrapping. */
                        (void)memcpy((void*)ptBufferData->pubBufferEndPtr,
                                (void*)ptBufferData->pubBufferStartPtr,
                                (int)ptBufferData->ulReserveBufferSize);
                    }

                    /* Point to data to read and update peek pointer. */
                    *ppubDataChunkPtr = ptBufferData->tDynamicData.pubPeekPtr;
                    ptBufferData->tDynamicData.pubPeekPtr += ulBytesToRead;

                    /* If peek pointer is beyond usable region wrap around. */
                    if (ptBufferData->tDynamicData.pubPeekPtr >= ptBufferData->pubBufferEndPtr)
                    {
                        ptBufferData->tDynamicData.pubPeekPtr = ptBufferData->pubBufferStartPtr + 
                                                                (ptBufferData->tDynamicData.pubPeekPtr - ptBufferData->pubBufferEndPtr);
                    }

                    ptBufferData->tDynamicData.ulBytesAlreadyPeeked += ulBytesToRead;
                }
                else
                {
                    /* Bytes to read is more then whats available or data bytes have already been peeked. */
                    tReturn = eErrorCommandNotDone;
                }
            }
            else
            {
                /* Data requested is more then reserve size. Wrapping will not work. */
                tReturn = eErrorCommandNotDone;
            }
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferRead
*/
CCS_ReturnT CCM_CCByteBufferRead(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                            ULONG                 ulBytesToRead,
                                     UBYTE                            **ppubDataPtr)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ptBufferData  != NULL) &&
        (ulBytesToRead != 0)    &&
        (ppubDataPtr  != NULL))
    {
        tReturn = CCM_CCByteBufferReadChunk(ptBufferData, ulBytesToRead, ppubDataPtr);

        if (tReturn == eSuccess)
        {
            /* Update the read pointer and peeked data counts. */
            if (CCM_CCByteBufferUpdateReadPtr(ptBufferData) != eSuccess)
            {
                /* If update call fails, need reset the poke pointer since data has been read from the
                buffer - the read pointer has not been updated. Hence, do a reset. */
                
                tReturn = CCM_CCByteBufferResetPeekPtr(ptBufferData);
            }
        }
        else
        {
            /* Failed to read. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferResetPokePtr
*/
CCS_ReturnT CCM_CCByteBufferResetPokePtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            ptBufferData->tDynamicData.pubPokePtr = ptBufferData->tDynamicData.pubWritePtr;
            ptBufferData->tDynamicData.ulBytesAlreadyPoked = 0;
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferUpdateWritePtr
*/
CCS_ReturnT CCM_CCByteBufferUpdateWritePtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            ptBufferData->tDynamicData.pubWritePtr = ptBufferData->tDynamicData.pubPokePtr;
            ptBufferData->ulBufferBytesFree -= ptBufferData->tDynamicData.ulBytesAlreadyPoked;
            ptBufferData->ulBufferBytesUsed += ptBufferData->tDynamicData.ulBytesAlreadyPoked;
            ptBufferData->tDynamicData.ulBytesWritten += ptBufferData->tDynamicData.ulBytesAlreadyPoked;
            ptBufferData->tDynamicData.ulBytesAlreadyPoked = 0;
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWriteByte
*/
CCS_ReturnT CCM_CCByteBufferWriteByte(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                 UBYTE                 ubDataByte)
{
    CCS_ReturnT tReturn = eSuccess;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            /* Check that there is room left in the buffer for this write operation. */
            if (ptBufferData->tDynamicData.ulBytesAlreadyPoked < ptBufferData->ulBufferBytesFree)
            {
                /* Write byte to buffer and update poke pointer. */
                *(ptBufferData->tDynamicData.pubPokePtr) = ubDataByte;

                ptBufferData->tDynamicData.pubPokePtr++;

                if (ptBufferData->tDynamicData.pubPokePtr >= ptBufferData->pubBufferEndPtr)
                {
                    /* Wrap ptr back to start of usable buffer region. */
                    ptBufferData->tDynamicData.pubPokePtr = ptBufferData->pubBufferStartPtr + 
                            (ptBufferData->tDynamicData.pubPokePtr - ptBufferData->pubBufferEndPtr);
                }

                ptBufferData->tDynamicData.ulBytesAlreadyPoked++;
            }
            else
            {
                /* No free space. */
                tReturn = eErrorCommandNotDone;
            }
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWriteChunk
*/
CCS_ReturnT CCM_CCByteBufferWriteChunk(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                  ULONG                 ulBytesToWrite,
                                                  UBYTE                 *pubDataToWrite)
{
    CCS_ReturnT tReturn = eSuccess;

    /* Split data to be written to buffer into two sections, Post and PostWrap,
    to cover the possibility of writing a block of data to the end of the usable
    buffer region where it does not fit in the usable region. ulPostLen will be
    the size that can be fitted in to the end of the usable region, and ulPostWrapLen
    being that which goes beyond usable section and needs to be written to the start
    of the usable buffer region. */

    /*
    ===================================================================================
    =                                                           =                     =
    ===================================================================================
    |                                               |            |
    pStart                                          pPoke        pEnd


                                                    ========================
                                                    =                      =
                                                    ========================
                                                    |
                                                    pDataToWrite

                                                    |            |
                                                    pPost        pPostWrap

                                                    =============
                                                    =           =
                                                    =============
                                                                 ===========
                                                                 =         =
                                                                 ===========
                                                    written to 
                                                    pPoke
                                                                 written to 
                                                                 pStart
    */

    if ((ptBufferData != NULL) &&
        (ulBytesToWrite != 0)  &&
        (pubDataToWrite != NULL))
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            /* Check if there is enough free space in the buffer to write this chunk. */
            if ((ptBufferData->tDynamicData.ulBytesAlreadyPoked + ulBytesToWrite) < ptBufferData->ulBufferBytesFree)
            {
                UBYTE *pubPost;
                UBYTE *pubPostWrap;
                ULONG ulPostLen;
                ULONG ulPostWrapLen;

                /* Point to current poke pointer. */
                pubPost = ptBufferData->tDynamicData.pubPokePtr;

                /* ulPostLen is the minimum of either the room left in the buffer (ulBufferBytesFree - ulAlreadyPoked)
                since the last write update, or the room between the current poke ptr and the end of the usable region. */

                ulPostLen = (ULONG) PRV_CC_BYTE_BUFFER_GET_MIN_VALUE((ULONG)(ptBufferData->ulBufferBytesFree - ptBufferData->tDynamicData.ulBytesAlreadyPoked), 
                                                                     (ULONG)(ptBufferData->pubBufferEndPtr - ptBufferData->tDynamicData.pubPokePtr));

                /* Point wrap pointer to start of usable buffer. */
                pubPostWrap = ptBufferData->pubBufferStartPtr;

                /* Calculate length of remaining bytes that need to be wrapped and written to start of buffer. */
                ulPostWrapLen = ulBytesToWrite - ulPostLen;

                /* If data cant fit before the end of the buffer, wrap it. */
                if (ulBytesToWrite >= ulPostLen)
                {
                    /* If have some non-wrap data copy it to buffer. */
                    if (ulPostLen)
                    {
                        (void)memcpy(pubPost, pubDataToWrite, (int)ulPostLen);

                        /* If have some wrap data also copy it to buffer. */
                        if (ulPostWrapLen)
                        {
                            (void)memcpy(pubPostWrap, &pubDataToWrite[ulPostLen], (int)ulPostWrapLen);
                        }
                    }
                }
                else
                {
                    (void)memcpy(pubPost, pubDataToWrite, (int)ulBytesToWrite);
                }

                ptBufferData->tDynamicData.pubPokePtr += ulBytesToWrite;

                if (ptBufferData->tDynamicData.pubPokePtr >= ptBufferData->pubBufferEndPtr)
                {
                    /* Wrap ptr back to start of usable buffer region. */
                    ptBufferData->tDynamicData.pubPokePtr = ptBufferData->pubBufferStartPtr + 
                            (ptBufferData->tDynamicData.pubPokePtr - ptBufferData->pubBufferEndPtr);
                }

                ptBufferData->tDynamicData.ulBytesAlreadyPoked += ulBytesToWrite;
            }
            else
            {
                /* No free space. */
                tReturn = eErrorCommandNotDone;
            }
        }
        else
        {
            /* Bad buffer data. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWrite
*/
CCS_ReturnT CCM_CCByteBufferWrite(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                             ULONG                 ulBytesToWrite,
                                             UBYTE                 *pubDataToWrite)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ptBufferData != NULL) &&
        (ulBytesToWrite != 0)  &&
        (pubDataToWrite != NULL))
    {
        tReturn = CCM_CCByteBufferWriteChunk(ptBufferData, ulBytesToWrite, pubDataToWrite);

        if (tReturn == eSuccess)
        {
            /* Update the write pointer and poked data counts. */
            if (CCM_CCByteBufferUpdateWritePtr(ptBufferData) != eSuccess)
            {
                    /* If update call fails, reset the poke pointer since data has been added to the
                    buffer but the write pointer has not been updated. Hence, do a reset. */
                    tReturn = CCM_CCByteBufferResetPokePtr(ptBufferData);
            }
        }
        else
        {
            /* Failed to write chunk. */
            tReturn = eErrorCommandNotDone;
        }
    }
    else
    {
        /* Invalid data. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferGetNumberOfBytesUsed
*/
ULONG CCM_CCByteBufferGetNumberOfBytesUsed(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    return ptBufferData->ulBufferBytesUsed;
}

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferGetNumberOfBytesFree
*/
ULONG CCM_CCByteBufferGetNumberOfBytesFree(struct CCS_UtilitiesByteBufferData_tag* ptBufferData)
{
    return ptBufferData->ulBufferBytesFree;
}

/*=========================================================================
End of File.
=========================================================================*/
