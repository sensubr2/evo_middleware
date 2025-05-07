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
*  File Name:                 Decoder.c
*  Author:                      Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  To decode closed captions data from transport packets and pass on required service to rendering task.
*
******************************************************************************
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.14  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:18  $
=========================================================================*/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDecoder Closed caption decoder
 * \ingroup ClosedCaptionDataFilter
 * \brief To decode closed captions data from transport packets and pass on required service to rendering task.
 */

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include <stdio.h>
#include <string.h>

/* Module-scope Headers. */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"

#include "cctypes.h"
#include "ccdebug.h"
#include "decoder.h"
#include "ccutil.h"
#include "transcod.h"
#include "transmux.h"
#include "trans.h"
#include "packet.h"
#include "service.h"
#include "control.h"

#include "hdivideo.h"
#include "ccevent.h"

#include "coretask.h"
#include "ccbuffer.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#ifdef WIN32
#define CCP_CC_SERVICE_PRESENT_TIMEOUT_TICKS (20 * 15)   /**< timeout after which time with no activity CC service is declared lost */
#else                                                           
#define CCP_CC_SERVICE_PRESENT_TIMEOUT_TICKS (20 * 100)  /**< timeout after which time with no activity CC service is declared lost (20 seconds) */
#endif                                                          

#define CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_SIZE           CCM_CIRCULAR_BUFFER_SIZE
#define CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_RESERVE_SIZE   CCM_RESERVE_BUFFER_SIZE

#define CCP_TRANSPORT_OUTPUT_608_CIRCULAR_BUFFER_SIZE   CCM_CIRCULAR_BUFFER_SIZE
#define CCP_TRANSPORT_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE   CCM_RESERVE_BUFFER_SIZE

#define CCP_PACKET_OUTPUT_708_CIRCULAR_BUFFER_SIZE  CCM_CIRCULAR_BUFFER_SIZE
#define CCP_PACKET_OUTPUT_708_CIRCULAR_BUFFER_RESERVE_SIZE  CCM_RESERVE_BUFFER_SIZE

#define CCP_SERVICE_OUTPUT_708_CIRCULAR_BUFFER_SIZE CCM_CIRCULAR_BUFFER_SIZE
#define CCP_SERVICE_OUTPUT_708_CIRCULAR_BUFFER_RESERVE_SIZE CCM_RESERVE_BUFFER_SIZE

#define CCP_TRANSCODER_OUTPUT_608_CIRCULAR_BUFFER_SIZE  CCM_CIRCULAR_BUFFER_SIZE
#define CCP_TRANSCODER_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE  CCM_RESERVE_BUFFER_SIZE

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** data filter buffer object */
typedef struct CCP_DataFilterBuffer_tag
{
    USHORT                      usBufferSize;
    USHORT                      usSpace;
    USHORT                      usReadIndex;
    USHORT                      usWriteIndex;
    USHORT                      usNextPacketStartIndex;
    BOOLEAN                     bOverflow;
    UBYTE                       *pubData;
    BOOLEAN                     bDataTransferCompletePending;
    USHORT                      usBytesPending;
} CCP_DataFilterBufferT;

typedef struct CCP_CCServiceStatus_tag
{
    CCS_DecoderCaptionServiceTypeT   tCCServiceType;
    UBYTE                            ubServiceId;
    USHORT                           usCC608Field;
    USHORT                           usCC608Channel;
    UBYTE                            ubCC608LA_LanguageType;
    CCS_DecoderCaptionServiceStatusT tCCServiceStatus;
    /* CQ91469 : for Service ID  in context */
    UBYTE                            ub708ServiceId;
    UBYTE                            ub608ServiceId;
} CCP_CCServiceStatusT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*-------------------------------------------------------------------------*/
/**
 * Starts CC status timer.
*/
static void CCP_StartCCStatusTimeout(void);

/*--------------------------------------------------------------------------*/
/**
 * Stops CC status timer.
*/
static void CCP_StopCCStatusTimeout(void);

/*--------------------------------------------------------------------------*/
/**
 * Handover caption data to client.
 * @param ptDataBuffer - Buffer containing CC data.
*/
static void CCP_HandoverCaptionBufferToClient(CCS_UtilitiesByteBufferDataT ptDataBuffer);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

OS_EVENT *coding_buff_sem; /**< coding buffer semaphore */

static CCS_DecoderCaptionTypeT gtDecoderCaptionType = eCaptionType_Both_A53Preferred; /**< decoder caption type */

static CCM_TRANSPORT_ObjectT gtCCTransportObject; /**< CC transport object */
static CCM_Transcoder_608ObjectT gtCCTranscodeObject; /**< CC transcoder object */

static CCS_UtilitiesByteBufferClassT gtCCTransportOutput708BufferObj; /**< 708 buffer object */
static UBYTE    gaubCCTransportOutput708Buffer[CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_SIZE]; /**< 708 buffer */

static CCS_UtilitiesByteBufferClassT gtCCTransportOutput608BufferObj; /**< 608 buffer object */
static UBYTE    gaubCCTransportOutput608Buffer[CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_SIZE]; /**< 608 buffer */

static CCS_UtilitiesByteBufferClassT gtCCTranscoderOutput608CircularBufferObj; /**< 608 circular buffer object */
static UBYTE    gaubTranscoderOutput608CircularBuffer[CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_SIZE]; /**< 608 circular buffer */

static CCS_UtilitiesByteBufferClassT gtCCPacketOutput708CircularBufferObj; /**< 708 packet buffer object */
static UBYTE    gaubCCPacketOutput708Buffer[CCP_PACKET_OUTPUT_708_CIRCULAR_BUFFER_SIZE]; /**< 708 packet buffer */

static CCS_UtilitiesByteBufferClassT gtCCServiceOutput708CircularBufferObj; /**< 708 service buffer object */
static UBYTE    gaubCCServiceOutput708Buffer[CCP_SERVICE_OUTPUT_708_CIRCULAR_BUFFER_SIZE]; /**< 708 service buffer */

/** CC service status */
static CCP_CCServiceStatusT gtCCStatus = {eCaptionServiceType_708, /**< caption service type DTVCC */
                                                                   0,                             /**< No DTVCC service selected. */
                                                                   0,                             /**< No 608 CC service selected. */
                                                                   1,                             /**< Use channel 1 - synchronous caption service. */
                                                                   0,
                                                                   eCaptionServiceStatus_NotSet,  /**< No status event yet sent to SVM. */
                                                                   0,
                                                                   0
                                          };

static OS_EVENT *gposDestinationEventQueue; /**< destination event queue pointer for service data */
static UBYTE    gubDestinationTaskId; /**< destination task id fo service data */
static ULONG    gulMessageId; /**< message id for sending service data to rendering task */

static CCS_UtilitiesTimerClassT gtTimerClass; /**< global timer */

extern OS_EVENT *CCF_EV_QUEUE; /**< subtitle data filter task queue */

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*-------------------------------------------------------------------------*/
/**
 * Starts CC status timer.
*/
static void CCP_StartCCStatusTimeout(void)
{
    UBYTE           ubCCServiceTimerId;


     gtTimerClass.pfGetTimerId(
                            SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED,
                            &ubCCServiceTimerId);


    (void) gtTimerClass.pfStart(CCP_CC_SERVICE_PRESENT_TIMEOUT_TICKS,
                                SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED,
                                SDF_EV_QUEUE,
                                SDF_TASK,
                                &ubCCServiceTimerId);
}

/*--------------------------------------------------------------------------*/
/**
 * Stops CC status timer.
*/
static void CCP_StopCCStatusTimeout(void)
{
    UBYTE           ubCCTimerId;

    (void) gtTimerClass.pfGetTimerId(  SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED,
                                       &ubCCTimerId);

    (void) gtTimerClass.pfStop(ubCCTimerId);
}

/*--------------------------------------------------------------------------*/
/**
 * Handover caption data to client.
 * @param ptDataBuffer - Buffer containing CC data.
*/
static void CCP_HandoverCaptionBufferToClient(CCS_UtilitiesByteBufferDataT ptDataBuffer)
{
    (void)ptDataBuffer;
    
    if (gtCCStatus.tCCServiceStatus == eCaptionServiceStatus_Present)
    {
        /* We have data, so restart the service present timeout. */
        CCP_StartCCStatusTimeout();
    }
    else
    {
        /* Notify the client of the presence of the service. */
        (void) DecoderSetServiceStatus(eCaptionServiceStatus_Present);
    }

    /* Send data to CC parser. */
  
    {
        OS_STATUS ubReturnCode = OS_NO_ERR;

        if (ubReturnCode == OS_NO_ERR)
        {
            CC_PL_CODING_DATA_READY tEventPayload;

            tEventPayload.coding_buffer = ptDataBuffer;
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCP_HandoverCaptionBufferToClient","Notifying EV(0x%X) to gposDestinationEventQueue", gulMessageId));

            ubReturnCode =  OSQEasyPost(&tEventPayload,
                                        sizeof(tEventPayload),
                                        gposDestinationEventQueue,
                                        OSGetTaskID(),
                                        gubDestinationTaskId,
                                        gulMessageId);
                            
            if(ubReturnCode != OS_NO_ERR)
            {
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCP_HandoverCaptionBufferToClient","ERROR - ***** CC_EV_CODING_DATA_READY - Failed *****"));
            }
        }
    }
 
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------*/
/**
 * Initialises the CC Stack Decoder to decode DTV CC Signal data.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderInitialise(void)
{
    CCS_ReturnT tReturn = eSuccess;
    CCM_TRANSPORT_CC608_t  tCCType;

    coding_buff_sem = OSSemCreate(1);

        /* set-up a byte buffer for 708 transport data. */
        if (CCS_UtilitiesNewByteBuffer(&gtCCTransportOutput708BufferObj) != eSuccess)
        {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderInitialise","ERROR -  FAILED TO CREATE 708 TRANSPORT BUFFER OBJECT"));
            /* failed to set-up transport buffer obj */
            tReturn = eErrorCommandNotDone;
        }
        else
        {
            /* create 708 data buffer. */
            (void) gtCCTransportOutput708BufferObj.pfCreate(sizeof(gaubCCTransportOutput708Buffer),
             CCP_TRANSPORT_OUTPUT_708_CIRCULAR_BUFFER_RESERVE_SIZE,
             gaubCCTransportOutput708Buffer,
             &gtCCTransportOutput708BufferObj.ptInstanceData);
        }

    /* set-up a byte buffer for 608 transport data. */
    if (CCS_UtilitiesNewByteBuffer(&gtCCTransportOutput608BufferObj) != eSuccess)
    {
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderInitialise","ERROR - FAILED TO CREATE 608 TRANSPORT BUFFER OBJECT"));
        /* failed to set-up transport buffer obj */
        tReturn = eErrorCommandNotDone;
    }
    else
    {
        /* create 608 input data buffer. */
        (void) gtCCTransportOutput608BufferObj.pfCreate(sizeof(gaubCCTransportOutput608Buffer),
                            CCP_TRANSPORT_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE,
                            gaubCCTransportOutput608Buffer,
                            &gtCCTransportOutput608BufferObj.ptInstanceData);
    }

    /* set-up a byte buffer for the 608 transcoder output */
    if (CCS_UtilitiesNewByteBuffer(&gtCCTranscoderOutput608CircularBufferObj) != eSuccess)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderInitialise","ERROR - FAILED TO CREATE 608 TRANSCODER BUFFER OBJECT"));

        /* failed to set-up transcoder buffer obj */
        tReturn = eErrorCommandNotDone;
    }
    else
    {
        /* create 608 output data buffer. */
        (void) gtCCTranscoderOutput608CircularBufferObj.pfCreate(sizeof(gaubTranscoderOutput608CircularBuffer),
                            CCP_TRANSCODER_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE,
                            gaubTranscoderOutput608CircularBuffer,
                            &gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);
    }

    /* set-up a byte buffer for the 708 packets */
    if (CCS_UtilitiesNewByteBuffer(&gtCCPacketOutput708CircularBufferObj) != eSuccess)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderInitialise","ERROR - FAILED TO CREATE 708 PACKET BUFFER OBJECT"));

        tReturn = eErrorCommandNotDone;
    }
    else
    {
        /* create 708 packet data buffer. */
        (void) gtCCPacketOutput708CircularBufferObj.pfCreate(sizeof(gaubCCPacketOutput708Buffer),
                            CCP_TRANSCODER_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE,
                            gaubCCPacketOutput708Buffer,
                            &gtCCPacketOutput708CircularBufferObj.ptInstanceData);
    }
   
    /* set-up a byte buffer for the 708 service blocks */
    if (CCS_UtilitiesNewByteBuffer(&gtCCServiceOutput708CircularBufferObj) != eSuccess)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderInitialise", " ERROR - FAILED TO CREATE 708 SERVICE BUFFER OBJECT"));
        tReturn = eErrorCommandNotDone;
    }
    else
    {
        /* create 708 service data buffer. */
        (void) gtCCServiceOutput708CircularBufferObj.pfCreate(sizeof(gaubCCServiceOutput708Buffer),
                            CCP_TRANSCODER_OUTPUT_608_CIRCULAR_BUFFER_RESERVE_SIZE,
                            gaubCCServiceOutput708Buffer,
                            &gtCCServiceOutput708CircularBufferObj.ptInstanceData);
    }

    switch (gtDecoderCaptionType)
    {
    case eCaptionType_A53:
        tCCType = CCM_TRANSPORT_eCC608_A53;
        break;
    case eCaptionType_DVS157:
        tCCType = CCM_TRANSPORT_eCC608_DVS157;
        break;
    default:
        tCCType = CCM_TRANSPORT_eCC608_A53Preferred;
        break;
    }

    if (CCM_TRANSPORT_Init(&gtCCTransportObject, tCCType) != eSuccess)
    {
        tReturn = eErrorCommandNotDone;
    }

    /* Initialise timer class. */
    tReturn = CCS_UtilitiesNewTimer(&gtTimerClass);

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Terminates the use of CC Stack Decoder.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderTerminate(void)
{
    /* Do nothing. */
    return eSuccess;
}

/*--------------------------------------------------------------------------*/
/**
 * Sets the CC decoder to filter on specific CC type. ATSC A/53 is the default CC type.
 * @param tCaptionType         - Caption type.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderSetCaptionFormat(CCS_DecoderCaptionTypeT tCaptionType)
{
    gtDecoderCaptionType = tCaptionType;

    return eSuccess;
}

/*--------------------------------------------------------------------------*/
/**
 * Configure the CC decoder to decode CC data on service type and Id.
 * @param tServiceType         - Close caption service type.
 * @param ubServiceId          - Close caption service to decode.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */

/* CQ91469 : pass the 608 and 708 service ids */
CCS_ReturnT DecoderSetCaptionService(CCS_DecoderCaptionServiceTypeT tServiceType, 
                                     UBYTE ubServiceId,
                                     UBYTE ubLanguageType,
                                     UBYTE ubServiceId708,
                                     UBYTE ubServiceId608)

{
    CCS_ReturnT tReturn = eSuccess;

    if (ubServiceId == 0)
    {
        /* Caption service is disabled. */
    }
    else
    {
        if (tServiceType == eCaptionServiceType_708)
        {
            gtCCStatus.tCCServiceType = tServiceType;
            gtCCStatus.ubServiceId    = ubServiceId;
            /* CQ91469 : save the 608 and 708 service ids */
            gtCCStatus.ub708ServiceId = ubServiceId;
            gtCCStatus.ub608ServiceId = ubServiceId608;
        }
        else if (tServiceType == eCaptionServiceType_608LA)
        {
            /* CQ91469 : save the 608 and 708 service ids */
            gtCCStatus.ub708ServiceId = ubServiceId708;
            gtCCStatus.ub608ServiceId = ubServiceId608;
            gtCCStatus.tCCServiceType = tServiceType;

            gtCCStatus.ubCC608LA_LanguageType = ubLanguageType;

            /* EIA 608 close caption service, calculate field and channel 
            number from service identifier. */

            /* 
            +-------+---------+    +---------+---------+
            | Field | Service |    | Channel | Service |
            +-------+---------+    +---------+---------+
            |   1   | 1 and 2 |    |    1    | 1 and 3 |
            +-------+---------+    +---------+---------+
            |   2   | 3 and 4 |    |    2    | 2 and 4 |
            +-------+---------+    +---------+---------+
            */
            /* gtCCStatus.usCC608Field   = (ubServiceId + 1) / 2; */
            gtCCStatus.usCC608Channel = (ubServiceId % 2) ? (1) : (2);
            
            (void) CCM_Transcoder_Initialise(&gtCCTranscodeObject,
                                             gtCCStatus.ubCC608LA_LanguageType,
                                             0,
                                             gtCCStatus.usCC608Channel);
        }
        else
        {
            /* CQ91469 : save the 608 and 708 service ids */
            gtCCStatus.ub708ServiceId = ubServiceId708;
            gtCCStatus.tCCServiceType = tServiceType;
            gtCCStatus.ub608ServiceId = ubServiceId;
            gtCCStatus.ubServiceId = ubServiceId;

            /* EIA 608 close caption service, calculate field and channel 
            number from service identifier. */

            /* 
            +-------+---------+    +---------+---------+
            | Field | Service |    | Channel | Service |
            +-------+---------+    +---------+---------+
            |   1   | 1 and 2 |    |    1    | 1 and 3 |
            +-------+---------+    +---------+---------+
            |   2   | 3 and 4 |    |    2    | 2 and 4 |
            +-------+---------+    +---------+---------+
            */
            gtCCStatus.usCC608Field   = (ubServiceId + 1) / 2;
            gtCCStatus.usCC608Channel = (ubServiceId % 2) ? (1) : (2);
            
            (void) CCM_Transcoder_Initialise(&gtCCTranscodeObject,
                              0,
                              gtCCStatus.usCC608Field,
                              gtCCStatus.usCC608Channel);
        }

        CCP_StartCCStatusTimeout();
    }

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Reports the CC service decoded by the CC decoder.
 * @param ptServiceType        - Close caption service to decode.
 * @param pubServiceId         - service id
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderGetCaptionService(CCS_DecoderCaptionServiceTypeT *ptServiceType, 
                                                 UBYTE *pubServiceId)
{
    CCS_ReturnT tReturn = eSuccess;

    if ((ptServiceType != NULL) && (pubServiceId != NULL))
    {
        *ptServiceType = gtCCStatus.tCCServiceType;
        *pubServiceId  = gtCCStatus.ubServiceId;
    }
    else
    {
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
    }

    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Process the CC signal to decode selected CC service.
 * @param ptCaptionData - pointer to caption data
 * @param posEventQueue - pointer to event queue for posting service data to
 * @param ubDestinationTaskId - task id of destination task to send service data to
 * @param ulMessageId - id of mesage to send with service data contained in
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderProcessCCSignal(CCS_CaptionSignalDataT *ptCaptionData,
                                      OS_EVENT *posEventQueue,
                                      UBYTE    ubDestinationTaskId,
                                               ULONG    ulMessageId)
{
    CCS_ReturnT tReturn = eSuccess;
/* CQ91469 for sniffer opeation need to count bytes */
    ULONG numberOfBytesWritten = 0;
    BOOLEAN is708active;

    /* Sanity checks - SJB: this really is better than an extra if nest :) */ 
    if ((ptCaptionData == NULL) || (posEventQueue == NULL))
    {
        return eErrorBadParameter;
    }
    
    if ((ptCaptionData->usUserDataSize > 0) || (ptCaptionData->usPictureCodingSize >= 4))
    {
        UBYTE   ubTripletsFlat[256];
        UBYTE   ubCC608Buffer[256];
        CCS_ReturnT tRetVal;
        ULONG   ulPictureInfoMask = 0;

        /* SSG - 25112004 - These structures should initialized to 0. */
        CCM_TRANSPORT_OutBufferInfoT tCC708BufferInfo = {0};
        CCM_TRANSPORT_OutBufferInfoT tCC608BufferInfo = {0};

        CCM_TRANSPORT_OutBufferInfoT *ptCC708Buffer = NULL;
        CCM_TRANSPORT_OutBufferInfoT *ptCC608Buffer = NULL;

        if(ptCaptionData->usPictureCodingSize >= 4)
        {
            /* Extract data from picture coding extensions and insert into picture info bit mask. */
            ulPictureInfoMask |= ((((ULONG)ptCaptionData->pubPictureCodingExt[2])) & 0x03L);

            /* Top field first. */
            if (((ptCaptionData->pubPictureCodingExt[3]) & 0x80) != 0)
            {
                ulPictureInfoMask |= 0x20;
            }

            /* Repeat first field. */
            if (((ptCaptionData->pubPictureCodingExt[3]) & 0x02) != 0)
            {
                ulPictureInfoMask |= 0x10;
            }
        }

        tCC708BufferInfo.pubOutputBuf     = ubTripletsFlat;
        tCC708BufferInfo.ulOutputBufSize  = sizeof(ubTripletsFlat);
    
        tCC608BufferInfo.pubOutputBuf     = ubCC608Buffer;
        tCC608BufferInfo.ulOutputBufSize  = sizeof(ubCC608Buffer);

        /* TODO apparently transport layer doesn't support ANSI SCTE 43 2004 standard which we require. */
        if (gtCCStatus.tCCServiceType == eCaptionServiceType_708)
        {
            /* CQ91469 : Need to Sniff both streams */ 
            ptCC708Buffer = &tCC708BufferInfo;
            ptCC608Buffer = &tCC608BufferInfo;
        }
        else if (gtCCStatus.tCCServiceType == eCaptionServiceType_608)
        {
            /* CQ91469 : Need to Sniff both streams */ 
            ptCC708Buffer = &tCC708BufferInfo;
            ptCC608Buffer = &tCC608BufferInfo;
        }
        else if (gtCCStatus.tCCServiceType == eCaptionServiceType_608LA)
        {
            ptCC608Buffer = &tCC608BufferInfo;
        }

        tRetVal = CCM_TRANSPORT_Process(&gtCCTransportObject, 
                                          ptCaptionData->pubUserData, 
                                          ptCaptionData->usUserDataSize,
                                          ulPictureInfoMask, 
                                          ptCC608Buffer, 
                                          ptCC708Buffer);
        if (tRetVal == eSuccess)
        {
            /* Copy data from transport layers into circular buffers. */

            /* CQ91469: for sniffer - need to decode to service for 708 */ 
            if (tCC708BufferInfo.ulOutputBytesProduced > 0)
            {
                if (tCC708BufferInfo.ulOutputBytesProduced <= CCM_CCByteBufferGetNumberOfBytesFree(gtCCTransportOutput708BufferObj.ptInstanceData))
                {
                    tReturn = gtCCTransportOutput708BufferObj.pfWriteChunk(gtCCTransportOutput708BufferObj.ptInstanceData,
                                   (ULONG)tCC708BufferInfo.ulOutputBytesProduced, 
                                   (UBYTE*)tCC708BufferInfo.pubOutputBuf);
                }
                else
                {
                    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "CC708 transport output overflow"));

                    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "ulOutputBytesProduced = %d Nr0fFreeBytes = %d",
                        tCC708BufferInfo.ulOutputBytesProduced, CCM_CCByteBufferGetNumberOfBytesFree(gtCCTransportOutput708BufferObj.ptInstanceData)));

                }
            }

            if ((tCC608BufferInfo.ulOutputBytesProduced > 0)
#ifndef CC_PREFER_608
                /* If we prefer 708 captions, we only need to process 608 when in that mode.
                   If we prefer 608, then we always run it in case they turn up */
                 && ((gtCCStatus.tCCServiceType == eCaptionServiceType_608)||(gtCCStatus.tCCServiceType == eCaptionServiceType_608LA))
#endif
                 )
            {
                if (tCC608BufferInfo.ulOutputBytesProduced <= CCM_CCByteBufferGetNumberOfBytesFree(gtCCTransportOutput608BufferObj.ptInstanceData))
                {
                    tReturn = gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   (ULONG)tCC608BufferInfo.ulOutputBytesProduced, 
                                    (UBYTE*)tCC608BufferInfo.pubOutputBuf);
                }
                else
                {
                    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "CC608 transport output overflow"));

                    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", " ulOutputBytesProduced = %d Nr0fFreeBytes = %d",
                                                  tCC608BufferInfo.ulOutputBytesProduced,
                                                   CCM_CCByteBufferGetNumberOfBytesFree(gtCCTransportOutput608BufferObj.ptInstanceData)));
                }
            }

            /* Process 708 data (forward to packet layer). */

            /* CQ91469 : Need to Sniff on 708 stream in service id context */ 
            numberOfBytesWritten = CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTransportOutput708BufferObj.ptInstanceData);
            if ( (numberOfBytesWritten > 0)
#ifdef CC_PREFER_608
                /* If we prefer 608, no need to process 708 data unless in that mode */
                && (gtCCStatus.tCCServiceType == eCaptionServiceType_708)
#endif
            )
            {
                if (gtCCStatus.tCCServiceType == eCaptionServiceType_708)
                {
                    is708active = TRUE;
                }
                else 
                {
                    is708active = FALSE;
                }
                
                tRetVal = CCM_PACKET_Process(gtCCTransportOutput708BufferObj.ptInstanceData, 
                                               gtCCPacketOutput708CircularBufferObj.ptInstanceData,
                                               is708active);

                numberOfBytesWritten = CCM_CCByteBufferGetNumberOfBytesUsed(gtCCPacketOutput708CircularBufferObj.ptInstanceData);

                /* CQ102393 numberOfBytesWritten == 0 should not cause any reset here */ 
                if (tRetVal != eSuccess)
                {
                    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "ERROR - returned from CCM_CCByteBufferGetNumberOfBytesUsed"));
                    (void) CCS_Control_CaptionErrorNotification( FALSE, gtCCStatus.ubServiceId,
                                                                 gtCCStatus.tCCServiceType);
                }
                else if (numberOfBytesWritten > 0)
                {
                    UBYTE ubSemaphoreReturn;

                    OSSemPend(coding_buff_sem, 0, &ubSemaphoreReturn);
           

                    /* CQ91469 : srevice id is specific to 708 */
                    tRetVal = CCM_SERVICE_ProcessServicePackets(gtCCPacketOutput708CircularBufferObj.ptInstanceData, 
                                                    gtCCStatus.ub708ServiceId,
                                                    CCM_SERVICE_ILLEGAL_SERVICE, 
                                                    gtCCServiceOutput708CircularBufferObj.ptInstanceData, 
                                                    NULL);
         
                    (void) OSSemPost(coding_buff_sem);

                    if (tRetVal == eSuccess)
                    {
                        /* CQ91469 : For sniffer: this is where we find if there are    */
                        /* packets matching the current Service ID */
                        ULONG ServiceBytesWritten; 

                        ServiceBytesWritten =  CCM_CCByteBufferGetNumberOfBytesUsed (gtCCServiceOutput708CircularBufferObj.ptInstanceData);

                        /* CQ91469 : Sniffer Count packets for the selected Service ID only */
                        if (ServiceBytesWritten > 0)
                        {
                            TRANSPORT_IncrementPacketCounter(eCaptionServiceType_708, 0x00);
                        }

                        /* CQ91469: This will be determined by the sniffer later  */ 
                    if (ServiceBytesWritten > 0 &&
                         gtCCStatus.tCCServiceType == eCaptionServiceType_708)
                        {
                            gposDestinationEventQueue = posEventQueue;
                            gubDestinationTaskId      = ubDestinationTaskId;
                            gulMessageId              = ulMessageId;

                            CCP_HandoverCaptionBufferToClient(gtCCServiceOutput708CircularBufferObj.ptInstanceData);
                        }
                    }
                    else
                    {
                        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "Error returned from DccService_Process"));
                        (void) CCS_Control_CaptionErrorNotification(FALSE, gtCCStatus.ubServiceId,
                                                                gtCCStatus.tCCServiceType);
                    }
                }
            }

            /* Transcode any 608 data. */
            numberOfBytesWritten = CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTransportOutput608BufferObj.ptInstanceData);
            if ((numberOfBytesWritten > 0)
#ifndef CC_PREFER_608
                /* If we prefer 708, only transcode 608 when in that mode */
                && ((gtCCStatus.tCCServiceType == eCaptionServiceType_608) || (gtCCStatus.tCCServiceType == eCaptionServiceType_608LA))
#endif
                )
            {
                UBYTE ubSemaphoreReturn;

                OSSemPend(coding_buff_sem, 0, &ubSemaphoreReturn);

                /*if (ubSemaphoreReturn == OK)*/
                {
                tRetVal = CCM_Transcoder_Process(&gtCCTranscodeObject, 
                                                  gtCCTransportOutput608BufferObj.ptInstanceData, 
                                                  gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);
       
                (void) OSSemPost(coding_buff_sem);
                }
                if (tRetVal == eSuccess)
                {
                    /* CQ91469: Neater for debugging */
                    ULONG ulNumberBytes = CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);

                    if ( ulNumberBytes > 0)
                    {
                        TRANSPORT_IncrementPacketCounter(eCaptionServiceType_608, 0x00);

                        if ( (gtCCStatus.tCCServiceType == eCaptionServiceType_608) || 
                            (gtCCStatus.tCCServiceType == eCaptionServiceType_608LA) )
                        {
	                        gposDestinationEventQueue   = posEventQueue;
    	                    gubDestinationTaskId        = ubDestinationTaskId;
        	                gulMessageId                = ulMessageId;

                        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DecoderProcessCCSignal", "CC Decoder: Handing on %d bytes of 608 data to parser",
                	            CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData)));
	
    	                    CCP_HandoverCaptionBufferToClient(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);
        	            }
            	    }
                }
                else
                {
                    (void) CCS_Control_CaptionErrorNotification(FALSE, gtCCStatus.ubServiceId,
                                                            gtCCStatus.tCCServiceType);
                }
            }
        }
        else
        {
            (void) CCS_Control_CaptionErrorNotification(FALSE, gtCCStatus.ubServiceId,
                                                    gtCCStatus.tCCServiceType);
        }
    }
    
    return tReturn;
}

/*--------------------------------------------------------------------------*/
/**
 * Reset CC decoder.
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderReset(BOOLEAN bResetTransportLayer)
{
    /* removed these from a reset since these disable all services from a reset onwards which */
    /* means no more decoding should a packet invalid sequence number been encountered */
    /* gtCCStatus.ubServiceId      = 0;
    gtCCStatus.usCC608Field     = 0;
    gtCCStatus.usCC608Channel   = 0;
    gtCCStatus.tCCServiceStatus = eCaptionServiceStatus_NotSet;
    gtCCStatus.tCCServiceType   = eCaptionServiceType_708; */

    /* Clear buffered data */
    if (bResetTransportLayer == TRUE)
    {
    (void) gtCCTransportOutput708BufferObj.pfReset(gtCCTransportOutput708BufferObj.ptInstanceData);
        (void) gtCCTransportOutput608BufferObj.pfReset(gtCCTransportOutput608BufferObj.ptInstanceData);
    }
    (void) gtCCPacketOutput708CircularBufferObj.pfReset(gtCCPacketOutput708CircularBufferObj.ptInstanceData);
    (void) gtCCServiceOutput708CircularBufferObj.pfReset(gtCCServiceOutput708CircularBufferObj.ptInstanceData);
    (void) gtCCTranscoderOutput608CircularBufferObj.pfReset(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);

    if (bResetTransportLayer == TRUE)
    {
    /* TODO: fix state type when change transport object type to new CCM_ type. */
    (void) CCM_TransportMux_tInit(&gtCCTransportObject.tCC608MuxState);

    (void) CCP_StopCCStatusTimeout();

        /* reset packet layer */
        CCM_PACKET_Reset();
    }

    /* reset service layer */
    CCM_SERVICE_Reset();

    return eSuccess;
}

/*--------------------------------------------------------------------------*/
/**
 * Set new service status.
 * @param tCCStatus - status of closed captions
 * @return eSuccess             - Command successfully done.
 * @return eErrorBadParameter   - Invalid parameter detected.
 * @return eErrorCommandNotDone - Internal error.
 */
CCS_ReturnT DecoderSetServiceStatus(CCS_DecoderCaptionServiceStatusT tCCStatus)
{
    CCS_ReturnT tReturn = eSuccess;

    switch(tCCStatus)
    {
    case eCaptionServiceStatus_NotSet:
    case eCaptionServiceStatus_Present:
    case eCaptionServiceStatus_NotPresent:
        {
            gtCCStatus.tCCServiceStatus = tCCStatus;

            /* Notify client of the new cc service status. */
            (void) CCS_Control_CaptionServiceNotification(gtCCStatus.tCCServiceStatus,
                                              gtCCStatus.ubServiceId,
                                              gtCCStatus.tCCServiceType);
        }
        break;
    default:
        /* Invalid parameter. */
        tReturn = eErrorBadParameter;
            break;
    }

    return tReturn;
}



/* Debugging/ development code to insert 608 captions data */
#ifdef CAPTIONS_608_INSERTION
void CC_Insert(void);

/* Service to insert on */
#define SERV (2)
#define SERVU ((UBYTE)SERV)

void CC_Insert(void)
{
    static UBYTE preamble[15][3] = {{SERVU, 0x11U, 0x40U},
                                    {SERVU, 0x11U, 0x60U},
                                    {SERVU, 0x12U, 0x40U},
                                    {SERVU, 0x12U, 0x60U},
                                    {SERVU, 0x15U, 0x40U},
                                    {SERVU, 0x15U, 0x60U},
                                    {SERVU, 0x16U, 0x40U},
                                    {SERVU, 0x16U, 0x60U},
                                    {SERVU, 0x17U, 0x40U},
                                    {SERVU, 0x17U, 0x60U},
                                    {SERVU, 0x10U, 0x40U},
                                    {SERVU, 0x13U, 0x40U},
                                    {SERVU, 0x13U, 0x60U},
                                    {SERVU, 0x14U, 0x40U},
                                    {SERVU, 0x14U, 0x60U}};

    static char text[] = {SERV, 'T', 'e',
                          SERV, 's', 't',
                          SERV, ' ', 'C',
                          SERV, 'a', 'p',
                          SERV, 't', 'i',
                          SERV, 'o', 'n',
                          SERV, ' ', 'p',
                          SERV, 'q', ' ',
                          SERV, 'R', 'o',
                          SERV, 'w', ' ',
                          SERV, ' ', ' '}; /* Space for row number */

    static UBYTE show[] = {SERVU, 0x14U, 0x2CU,  /* EDM */
                           SERVU, 0x14U, 0x2FU}; /* EOC */

    static BYTE rowMinusOne = 0;

    (void) gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   3U, &preamble[rowMinusOne][0]);

    (void) gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   (ULONG)sizeof(text), (UBYTE *) &text[0]);

    /* Update row number */
    rowMinusOne = (rowMinusOne + 1) % 15;
    text[sizeof(text)-2U] = '0' + (char)((rowMinusOne+1) / 10);
    text[sizeof(text)-1U] = '0' + (char)((rowMinusOne+1) % 10);

    (void) gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   3U, &preamble[rowMinusOne][0]);


    (void) gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   (ULONG)sizeof(text), (UBYTE *) &text[0]);

    (void) gtCCTransportOutput608BufferObj.pfWriteChunk(gtCCTransportOutput608BufferObj.ptInstanceData,
                                   (ULONG)sizeof(show), &show[0]);

    {
        UBYTE ubSemaphoreReturn;
        CCS_ReturnT tRetVal;

        OSSemPend(coding_buff_sem, 0U, &ubSemaphoreReturn);

        tRetVal = CCM_Transcoder_Process(&gtCCTranscodeObject,
                                          gtCCTransportOutput608BufferObj.ptInstanceData,
                                          gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);

        (void) OSSemPost(coding_buff_sem);

        if (tRetVal == eSuccess)
        {
            /* CQ91469: Neater for debugging */
            ULONG ulNumberBytes = CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);

            if ( ulNumberBytes > 0U)
            {
                TRANSPORT_IncrementPacketCounter(eCaptionServiceType_608, 0x00U);

                if ( (gtCCStatus.tCCServiceType == eCaptionServiceType_608) ||
                    (gtCCStatus.tCCServiceType == eCaptionServiceType_608LA) )
                {
                    gposDestinationEventQueue   = CCS_EV_QUEUE;
                    gubDestinationTaskId        = CCS_TASK;
                    gulMessageId                = CC_EV_CODING_DATA_READY;

                    CC_DBG((MW_LOG_DEBUG, __FILE__,   __LINE__,
                        "CC Decoder: Handing on %d bytes of INSERTED 608 data to parser",
                        CCM_CCByteBufferGetNumberOfBytesUsed(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData)));

                    CCP_HandoverCaptionBufferToClient(gtCCTranscoderOutput608CircularBufferObj.ptInstanceData);
                }
            }
        }
    }

}

#endif

/*=========================================================================
End of File.
=========================================================================*/
