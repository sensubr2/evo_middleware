/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name:            A3   
*  Task/Module Name:   ClosedCaptionDataFilter
*  File Name:                 CCM_Service.c
*  Author:                      Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
* To decode the closed caption packets extracting the required service id
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.10  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:20  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

#include "type.h" 
#include "ucos.h"
#include "apitype.h"

#include "apixdbg.h"

#include "cctypes.h"
#include "ccutil.h"
#include "ccbuffer.h"
#include "service.h"
#include "ccdebug.h"

#include <stdarg.h>
#include "coredbg.h"

/** CC service state */
typedef enum
{
    eCC_SERVICE_LookingForHeader, /**< looking for header */
    eCC_SERVICE_LookingForExtendedHeader, /**< looking for extended header */
    eCC_SERVICE_CollectingBlock, /**< collectint block */
    eCC_SERVICE_SkippingBlock, /**< skipping block */
    eCC_SERVICE_FinishedHeader, /**< finished header */
    eCC_SERVICE_FinishedBlock /**< finished block */
} CC_SERVICE_STATE_t;

/* settings that must be held for complete DTVCC packet processing that may come in */
/* over multiple user_data packets. */
static CC_SERVICE_STATE_t           f_tState = eCC_SERVICE_LookingForHeader;
static ULONG                        f_ulBytesThisBlock = 0;
static ULONG                        f_ulBlockSize = 0;
static CCS_UtilitiesByteBufferDataT f_ptOutInfo = NULL;
static ULONG                        f_ulServiceNumber =0;

/****************************************************************************
*
*  Function Name : CCM_SERVICE_Reset
*  Description   : This function resets the service layer.
*
*  Arguments In  : None
*                  
*  Modifies      : Nothing
*  Returns       : Nothing
*    
******************************************************************************/
void CCM_SERVICE_Reset(void)
{
    f_tState = eCC_SERVICE_LookingForHeader;
    f_ulBytesThisBlock = 0;
    f_ulBlockSize = 0;
    f_ptOutInfo = NULL;
    f_ulServiceNumber = 0;
}

/****************************************************************************
*
*  Function Name : CCM_SERVICE_ProcessServicePackets
*  Description   : This function resets the service layer.
*
*  Arguments In  : ptInBuf - input buffer
*                  ulServiceA - first service to look for
*                  ulServiceB - second service to look for
*                  
*  Modifies      : ptOutBufA - output buffer for first service id
*                  ptOutBufB - output buffer for second service id
*  Returns       : eSuccess - all ok
*                  eErrorBadParameter - null pointer passed in with the args
*    
******************************************************************************/

CCS_ReturnT CCM_SERVICE_ProcessServicePackets(CCS_UtilitiesByteBufferDataT ptInBuf,
                                              ULONG ulServiceA,
                                              ULONG ulServiceB,
                                              CCS_UtilitiesByteBufferDataT ptOutBufA,
                                              CCS_UtilitiesByteBufferDataT ptOutBufB)
{
    CCS_ReturnT                         tRetVal = eSuccess;
    ULONG                               ulNumBytes ;
    ULONG                               ulCurrentIndex ;
    UBYTE                               * pubCurrentByte;
    
    /* Prep output buffers.  */
    if (CCM_CCByteBufferResetPokePtr(ptOutBufA) != eSuccess)
    {
        ulServiceA = CCM_SERVICE_ILLEGAL_SERVICE;
    }
        
    if (CCM_CCByteBufferResetPokePtr(ptOutBufB) != eSuccess)
    {
        ulServiceB = CCM_SERVICE_ILLEGAL_SERVICE;
    }

    if ((ulServiceA == CCM_SERVICE_ILLEGAL_SERVICE) 
     && (ulServiceB == CCM_SERVICE_ILLEGAL_SERVICE))
    {
        return eErrorBadParameter;
    }

    /* Prep input buffers.  */
    if(CCM_CCByteBufferResetPeekPtr(ptInBuf) != eSuccess)
    {
        return eErrorBadParameter;
    }
    
    ulNumBytes = ptInBuf->ulBufferBytesUsed;

    for (ulCurrentIndex=0 ; ulCurrentIndex < ulNumBytes; ulCurrentIndex++ )
    {
        tRetVal = CCM_CCByteBufferPeekReadByte(ptInBuf, &pubCurrentByte);

        if(tRetVal == eSuccess)
        {
            switch ( f_tState )
            {
                case eCC_SERVICE_LookingForHeader:
                {
                    f_ulBlockSize      = ((ULONG)*pubCurrentByte) & 0x1F;
                    f_ulServiceNumber  = ((ULONG)(*pubCurrentByte) >> 5) & 0x07;
                    f_ulBytesThisBlock = 0;
                    /* ulHeaderBytes    = 1; */

                    if (f_ulServiceNumber == 7)
                    {
                        f_tState = eCC_SERVICE_LookingForExtendedHeader ;
                    }
                    else
                    {
                        f_tState = eCC_SERVICE_FinishedHeader ;
                    }
                }
                break;

                case eCC_SERVICE_LookingForExtendedHeader:
                {
                    /* ulHeaderBytes++; */
                    f_ulServiceNumber = ((ULONG)*pubCurrentByte) & 0x3F;
                    f_tState = eCC_SERVICE_FinishedHeader;
                }
                break;

                case eCC_SERVICE_CollectingBlock:
                    (void) CCM_CCByteBufferWriteByte(f_ptOutInfo, *pubCurrentByte);
                    /* fall thru... */
                    
                case eCC_SERVICE_SkippingBlock :
                
                    f_ulBytesThisBlock++ ;
                    if ( f_ulBytesThisBlock == f_ulBlockSize )
                    {
                        /* done */
                        f_tState = eCC_SERVICE_FinishedBlock ;
                    }
                    break ;

                case eCC_SERVICE_FinishedHeader:
                case eCC_SERVICE_FinishedBlock:
                    break;
                    
                    
            } /* switch (f_tState) */
        }

        /*
         * Handle the sequential states now.
         */

        if ( f_tState == eCC_SERVICE_FinishedHeader )
        {
            if (f_ulBlockSize == 0 || f_ulServiceNumber == 0)
            {
                /* done, looking for next header */
                f_tState = eCC_SERVICE_FinishedBlock;
            }
            else if ( f_ulServiceNumber == ulServiceA )
            {
                f_ptOutInfo = ptOutBufA;
                f_tState = eCC_SERVICE_CollectingBlock;
            }
            else if ( f_ulServiceNumber == ulServiceB )
            {
                f_ptOutInfo = ptOutBufB;
                f_tState = eCC_SERVICE_CollectingBlock;
            }
            else
            {
                f_tState = eCC_SERVICE_SkippingBlock;
            }
        }
        
        if ( f_tState == eCC_SERVICE_FinishedBlock )
        {
            if(tRetVal == eSuccess)
            {
                f_tState = eCC_SERVICE_LookingForHeader ;
            }
        }
        
    } /* for (each input byte) */

    tRetVal = CCM_CCByteBufferUpdateReadPtr(ptInBuf);
    if (tRetVal != eSuccess)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_SERVICE_ProcessServicePackets", "ERROR updating ptInBuf read ptr"));
    }
    if (f_ptOutInfo != 0)
    {
        tRetVal = CCM_CCByteBufferUpdateWritePtr(f_ptOutInfo);
        if (tRetVal != eSuccess)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_SERVICE_ProcessServicePackets", "ERROR updating ptOutBuf write ptr"));
        }
    }

    return tRetVal;

}

