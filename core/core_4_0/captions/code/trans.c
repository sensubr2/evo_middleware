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
*  Task/Module Name:        ClosedCaptionDataFilter
*  File Name:               Trans.c
*  Author:                  Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
*  To decode the 608 and 708 closed caption data from the user data packets.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.17  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:20  $
*  1.0                bolta            21/03/05  First version created
*
******************************************************************************/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionTransport Closed Captions Transport Processing Layer
 * \ingroup ClosedCaptionDataFilter
 * \brief Extracts 608 and 708 closed caption data from user data packets
 */

/*=========================================================================
Header files.
=========================================================================*/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

#include "ucos.h"

#include "hditype.h"
#include "hdievent.h"
#include "coretask.h"
#include "cctypes.h"
#include "ccdebug.h"
#include "coretask.h"
#include "decoder.h"

#include "transmux.h"
#include "trans.h"
#include "transpar.h"
#include "timer.h"
#include "hdivideo.h"
#include "ccevent.h"

#include <stdarg.h>
#include "coredbg.h"

static TRANSPORT_INSTANCE_t gTRANSPORT_Instance;

/*------------------------------------------------------------------------*/
/**
 * Initialises a given MPEG 608 transport stream
 * @param ptObj - object to initialise
 * @param t608OutputType - specifies type of 608 output
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_Init(CCM_TRANSPORT_ObjectT * ptObj, 
                               CCM_TRANSPORT_CC608_t t608OutputType)
{
    CCS_ReturnT tRetVal = eSuccess;
    
    /* Validate arguments */
    if (ptObj == NULL)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Init" ,"null pointer as argument"));
        return eErrorBadParameter;
    }

    /* reset packet counters */
    TRANSPORT_ResetPacketCount();
#if 0
    /* set up sniffer timer */
    tRetVal = CCM_TimerCreate(  TRANSPORT_TIMER_DELAY_MS / 20, 
                                SDF_EV_CC_TRANSPORT_TIMER_EXPIRED, 
                                SDF_EV_QUEUE, 
                                SDF_TASK, 
                                &gTRANSPORT_Instance.ubTimerId);
#endif
    if (tRetVal != eSuccess)
    {
        gTRANSPORT_Instance.bSnifferEnabled = FALSE;
    }
    else
    {
        gTRANSPORT_Instance.bSnifferEnabled = TRUE;
    }
    gTRANSPORT_Instance.bSnifferEnabled = FALSE;
    /* Set the 608 output type. */
    switch ( t608OutputType )
    {
        case CCM_TRANSPORT_eCC608_A53:
            /* fall through */
        case CCM_TRANSPORT_eCC608_DVS157:
            /* fall through */
        case CCM_TRANSPORT_eCC608_A53Preferred:
            ptObj->tCC608Type = t608OutputType;
            break;
            
        default :
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Init", "ERROR: bad OutputType 0x%08x", t608OutputType));
            return eErrorBadParameter;
    }

    /*
     * Initialize the MUX state.  This essentially
     * zeroes out all of the type counters.
     */
    (void) CCM_TransportMux_tInit(&ptObj->tCC608MuxState);

    return tRetVal;
}

/*-----------------------------------------------------------------------*/
/**
 * Reads the input buffer and copies CC data to the output buffer(s).  This 
 * function parses the looking for DTVCC Closed Captioning data or the type 
 * of 608 CC data specified in the DccTransport_Init function.  This function 
 * scans up to InputBufSize bytes of the pInputBuf buffer.  The parsing logic 
 * looks for Picture User Data start_codes, namely, the byte sequence 00 00 01 B2.  
 *
 * If multiple Picture User Data areas are found, each will be processed in order, 
 * and the CC bytes extracted from each will be copied to the output buffer(s).  If 
 * DTVCC Closed Captioning data is found and if pDTVCCBufInfo is not NULL, then 
 * DTVCC data is parsed and copied to pDTVCCBufInfo.  
 *
 * If p608BufInfo is not NULL, then this function will copy 608 Closed Captioning 
 * data according to the OutputType argument in the DccTransport_Init( ) call:
 *
 *    CC608_A53:           Only valid CC bytes from ATSC A/53 will be output.
 *    CC608_DVS157:        Only valid CC Bytes from DVS157 will be output.
 *    CC608_A53Preferred:  This function will track the presence of both A53 
 *                         and DVS157 formats.  If only one format is detected, 
 *                         it will be output.  If both formats are detected, A53 
 *                         will be output.  This algorithm uses a sliding window 
 *                         approach.
 *
 * @param ptObj - transport object
 * @param pubInputBuf - input buffer
 * @param ulInputBufSize - size of input buffer
 * @param ulPicInfo - picture info
 * @param pt608BufInfo - 608 data
 * @param ptDTVCCBufInfo - 708 data
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_Process(CCM_TRANSPORT_ObjectT *  ptObj,
    UBYTE *         pubInputBuf,
    ULONG           ulInputBufSize,
    ULONG           ulPicInfo,
    CCM_TRANSPORT_OutBufferInfoT *       pt608BufInfo,
    CCM_TRANSPORT_OutBufferInfoT *       ptDTVCCBufInfo)
{
    CCS_ReturnT tRetVal = eSuccess;
#if 1
    ULONG           ulStartCodeIndex ;
#endif
    UBYTE *         pubInputChar = pubInputBuf ;
    ULONG           ulInputCurSize = ulInputBufSize ;
    UBYTE ubTypesFound;
    
    /* Validate Arguments */
    if ( ptObj == NULL || pubInputBuf == NULL )
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Process" , "ERROR : null pointer as argument"));
        return eErrorBadParameter;
    }

    /* Prep output buffers. */
    if ( pt608BufInfo )
    {
        pt608BufInfo->ulOutputBytesProduced = 0 ;
        pt608BufInfo->CCError = eSuccess;
    }
    
    if ( ptDTVCCBufInfo )
    {
        ptDTVCCBufInfo->ulOutputBytesProduced = 0 ;
        ptDTVCCBufInfo->CCError = eSuccess;
    }

    /* Subtract from each type counter. */
    (void) CCM_TransportMux_tDecrementAll(&ptObj->tCC608MuxState);

    /*
     * Loop thru for each user data area.  Note that each
     * is delineated by a 4-byte start code.
     */
#if 1   /* Drivers are parsing the User Data Start Code "0x01B2. So this looping is commented */
    while ( CCM_TransportParse_GetNextStartCode(pubInputChar, ulInputCurSize, &ulStartCodeIndex) == eSuccess )
    {
        /* move to the start code, and just beyond it */
        pubInputChar       += (ulStartCodeIndex + 4) ;

        /* Check that we haven't gone past the end of the buffer */ 
        /* and there are sufficient chars left to proceed */
        if((ulInputCurSize   <=  (ulStartCodeIndex + 4) ) || 
            (pubInputChar > pubInputBuf + ulInputBufSize) )
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Process" , "end of data"));
            break;
        }

        ulInputCurSize    -= (ulStartCodeIndex + 4) ;
#endif /* #if 0  */

        /* set this to 0 every time through */
        /* This is not always cleared in the ParsePicData */ 
        ubTypesFound = 0;

        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Process", "Initiating Parse Pic"));

        /*
         * Call ParsePicUserDataForCC to do the
         * real work.  If it returns an error (dccerr)
         * it's such that we can't continue, so break out.
         */
        tRetVal= CCM_TransportParse_ParseOnePicUserDataForCC(
            ptObj,             /* transport session object */
            /*  as per POC code */
#if 0
            pubInputChar+4,      /* input buffer, remaining */
#else
            pubInputChar,
#endif
            ulInputCurSize,    /* input buffer size, remaining */
            ulPicInfo,         /* picture info from MPEG UD extraction call */
            pt608BufInfo,      /* output buffer info for 608 type */
            ptDTVCCBufInfo,    /* output buffer info for DTVCC type */
            &ubTypesFound);
        if ( tRetVal)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_Process", "ERROR - parsing error 0x%08x", tRetVal));
            break ;
            /*  As per POC code */
            //return tRetVal;
        }
        
        /* increment relevant counters based on caption types found */
        /* 608 & 708 counters now incremented in DecoderProcessCCSignal() */
        /* This is so we can ensure that the selected service is being received */
        if (ubTypesFound & CC_TRANSPORT_608LA_PRESENT)
        {
            TRANSPORT_IncrementPacketCounter(eCaptionServiceType_608LA, ubTypesFound);
        }
/*  As per POC code */
#if 1   /* Start Code loop traversing commented */
    }
#endif  /* #if 0 */
    return tRetVal;

}

/*------------------------------------------------------------------------*/
/**
 * This function retrieves a bitmask representing which formats have been
 * detected in the stream.  This is useful because on any call to 
 * DccTransport_Process, the caller cannot merely look at the number of bytes
 * output for each output buffer to determine the detected formats.
 * @param ptObj - transport object
 * @param pulDetectedFormats - mask for detected formats
 * @return eSuccess - all ok
 * @return eErrorBadParameter - failure to execute function completely
 */
CCS_ReturnT CCM_TRANSPORT_QueryDetectedFormats(
                                                                   CCM_TRANSPORT_ObjectT *  ptObj,
                                                                   ULONG *          pulDetectedFormats)
{
    if ( ptObj == NULL || pulDetectedFormats == NULL )
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCM_TRANSPORT_QueryDetectedFormats" ," ERROR - null pointer as argument"));
        return eErrorBadParameter;
    }

    /*
     * clear the bitmask
     */
    *pulDetectedFormats = 0 ;

    /*
     * set each bit as appropriate
     */
    if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_DVS157) )
        *pulDetectedFormats |= CC_TRANSPORT_TYPE_DVS157 ;
    if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_608) )
        *pulDetectedFormats |= CC_TRANSPORT_TYPE_A53_608 ;
    if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_A053_DTVCC) )
        *pulDetectedFormats |= CC_TRANSPORT_TYPE_A53_DTVCC ;
    if ( CCM_TransportMux_ubIsDetected(&ptObj->tCC608MuxState, CCM_TRANSPORTMUX_UNKNOWN) )
        *pulDetectedFormats |= CC_TRANSPORT_TYPE_UNKNOWN ;
    
    return eSuccess;

} /* DccTransport_QueryDetectedFormats */
    

/*------------------------------------------------------------------------*/
/**
 * This function resets 608/708 packet counts
 */
void TRANSPORT_ResetPacketCount(void)
{
    /* reset all packet type counters */
    memset(&gTRANSPORT_Instance.tPacketCount, 0, sizeof(TRANSPORT_PACKET_COUNT_t));
}



/*------------------------------------------------------------------------*/
/**
 * This function returns the 708 or 608 packet counts
 */
TRANSPORT_PACKET_COUNT_t * TRANSPORT_GetPacketCount(void)
{
    /* return values of 608 and 708 counters */
    return &gTRANSPORT_Instance.tPacketCount;
}



/****************************************************************************
*
*  Function Name : PRV_TRANSPORT_IncrementPacketCounter
*  Description   : This function resets the packet counters
*
*  Arguments In  : CCS_DecoderCaptionServiceTypeT tServiceType
*                  UBYTE ubServicesFound
*                  
*  Modifies      : none
*  Returns       : None
*    
******************************************************************************/
void TRANSPORT_IncrementPacketCounter(CCS_DecoderCaptionServiceTypeT tServiceType, UBYTE ubServicesFound)
{
    if (tServiceType == eCaptionServiceType_608)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TRANSPORT_IncrementPacketCounter" , "ServType 608 - pack count %d", gTRANSPORT_Instance.tPacketCount.ubNum608Packets));
        if (gTRANSPORT_Instance.tPacketCount.ubNum608Packets < TRANSPORT_MAX_PACKET_COUNT)
        {
            gTRANSPORT_Instance.tPacketCount.ubNum608Packets++;
        }
    }
    else if (tServiceType == eCaptionServiceType_608LA)
    {
        if (gTRANSPORT_Instance.tPacketCount.ubNum608LAPackets < TRANSPORT_MAX_PACKET_COUNT)
        {
            gTRANSPORT_Instance.tPacketCount.ubNum608LAPackets++;
        }

        /* increment counter for each language service found */
        if ((ubServicesFound & CC_TRANSPORT_FOUND_SERVICE_1) == CC_TRANSPORT_FOUND_SERVICE_1)
        {
            if (gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService1 < TRANSPORT_MAX_PACKET_COUNT)
            {
                gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService1++;
            }
        }

        if ((ubServicesFound & CC_TRANSPORT_FOUND_SERVICE_2) == CC_TRANSPORT_FOUND_SERVICE_2)
        {
            if (gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService2 < TRANSPORT_MAX_PACKET_COUNT)
            {
                gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService2++;
            }
        }

        if ((ubServicesFound & CC_TRANSPORT_FOUND_SERVICE_3) == CC_TRANSPORT_FOUND_SERVICE_3)
        {
            if (gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService3 < TRANSPORT_MAX_PACKET_COUNT)
            {
                gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService3++;
            }
        }

        if ((ubServicesFound & CC_TRANSPORT_FOUND_SERVICE_4) == CC_TRANSPORT_FOUND_SERVICE_4)
        {
            if (gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService4 < TRANSPORT_MAX_PACKET_COUNT)
            {
                gTRANSPORT_Instance.tPacketCount.ubNum608LAPacketsService4++;
            }
        }
    }

    else if (tServiceType == eCaptionServiceType_708)
    {
        if (gTRANSPORT_Instance.tPacketCount.ubNum708Packets < TRANSPORT_MAX_PACKET_COUNT)
        {
            gTRANSPORT_Instance.tPacketCount.ubNum708Packets++;
        }
    }
}



/*------------------------------------------------------------------------*/
/**
 * This function resets transport timer
 */
CCS_ReturnT TRANSPORT_RestartTimer(BOOLEAN resetID)
{
    CCS_ReturnT tRetVal = eSuccess;

    if (resetID == TRUE)
    {
        /* Clear the timer ID - We might end up resetting a different timer if we don't. */
        gTRANSPORT_Instance.ubTimerId = 0;
    }
    
    /* set up sniffer timer */
    tRetVal = CCM_TimerCreate(  TRANSPORT_TIMER_DELAY_MS / 20, 
                                SDF_EV_CC_TRANSPORT_TIMER_EXPIRED, 
                                SDF_EV_QUEUE, 
                                SDF_TASK, 
                                &gTRANSPORT_Instance.ubTimerId);

    if (tRetVal != eSuccess)
    {
        gTRANSPORT_Instance.bSnifferEnabled = FALSE;
    }
    else
    {
        gTRANSPORT_Instance.bSnifferEnabled = TRUE;
    }

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TRANSPORT_RestartTimer" , "sniffer_ENABLED - %d, timer_id - %d ",
        gTRANSPORT_Instance.bSnifferEnabled,gTRANSPORT_Instance.ubTimerId ));

    return tRetVal;
}



