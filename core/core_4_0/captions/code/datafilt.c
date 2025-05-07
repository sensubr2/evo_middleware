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
*  File Name:                 DataFilt.c
*  Author:                      Andy Bolt
*  Creation Date:           22 March 2005
*
*  Description:
*  Process user data from MPEG stream, extract required closed captions and pass to rendering task.
*
******************************************************************************
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.27  $$Author:   parsonsn  $$Date:   May 22 2006 14:01:00
$=========================================================================*/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDataFilter Closed caption data filtering task
 * \ingroup ClosedCaptionStack
 * \brief Process user data from MPEG stream, extract required closed captions and pass to rendering task.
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
#include "dfiltbuf.h"
#include "apisvm.h"
#include "apigui.h"
#include "apicc.h"
#include "cc.h"
#include "cctypes.h"
#include "datafbuf.h"

#include "coretask.h"
#include "corehdi.h"

#include "ccdebug.h"
#include "ccutil.h"
#include "decoder.h"
#include "transcod.h"
#include "transmux.h"
#include "trans.h"
#include "packet.h"
#include "service.h"
#include "control.h"


#include "ccbuffer.h"
#include "ccevent.h"

#include "svmevent.h"

#include "datafilt.h"
#include "gfxwrap.h"
#include "timer.h"

#include <stdarg.h>
#include "coredbg.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define PICT_CODING_EXT_BUFF_SIZE       32
#define USER_DATA_BUFF_SIZE             256

#define MAX_OSTime (ULONG)(-1)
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

extern OS_EVENT *SDF_EV_QUEUE; /**< subtitle data task event queue */

static CCS_UtilitiesTimerClassT f_gtTimerClass; /**< timer */

static BOOLEAN f_gbResetHasOccured = FALSE;        /* CQ63617 */


/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/***********************************************************/
/*---------------------------------------------------------*/
/**
 * PRV_DATAFILT_NotifyServiceMonitor
 * Notifies service monitor of cc type changes
 *
 *  Parameters    : SVM_PL_CC_SERVICES_FOUND tServicesFound - struct of service info
 *  Changes       : None
 *  Returns       : None
 */
void PRV_DATAFILT_NotifyServicesFound(SVM_PL_CC_SERVICES_FOUND tServicesFound);

/*******************************************************************************
 *
 *  Function Name : PRV_DataFilter_Reset
 *  Description   : CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void PRV_DataFilter_Reset(void);

#ifdef CAPTIONS_DTVLA_USED
/*******************************************************************************
 *
 *  Function Name : PRV_DATAFILT_PostProcessData
 *  Description   : CQ63617 - Checks User data headers are present.  If not the
 *  headers are added in.the data buffers and the buffer size adjusted.
 *
 *  Parameters    : CCS_CaptionSignalDataT *data - caption buffer data
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void PRV_DATAFILT_PostProcessData(CCS_CaptionSignalDataT *data);
#endif

/*----------------------------------------------------------------------------*/
/**
 * Initialises the various buffers and objects needed for closed caption processing.
 */
void DataFilter_InitialiseCCDecoder(void)
{
    CCS_ReturnT tReturnCode;

    /* Initialise utility module. */
    tReturnCode = CCS_UtilitiesInitialise();

    if (tReturnCode == eSuccess)
    {
        /* Initialise timer class. */
        tReturnCode = CCS_UtilitiesNewTimer(&f_gtTimerClass);

        if (tReturnCode == eSuccess)
        {
            /* Initialise CC decoder. */
            tReturnCode = DecoderInitialise();

            if (tReturnCode == eSuccess)
            {
                /* Set local flag to indicate CC service is active. */
                CCS_Control_SetClosedCaptionsInitStatus(TRUE);
            }
        }
    }

    if (tReturnCode != eSuccess)
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DataFilter_InitialiseCCDecoder", "Error initialising closed captions"));

        CCS_Control_SendCCErrorMessageToSVM();
    }
    else
    {

        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DataFilter_InitialiseCCDecoder", "Success !!"));
    }
}


/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*---------------------------------------------------------------------------*/
/**
 * Resets sniffer to make sure on next check service monitor will get an type change event.
 */
void CCS_ResetSniffer(void)
{
    /* sets last service type to invalid which will force a message to be sent next time a sniffer */
    /* timer expires */
/*     f_tLastTypeEvent.services = SVM_CC_SERVICE_NONE; */
/*     f_tLastTypeEvent.langs    = SVM_CC_L10_SERVICE_NUL; */
}


/*******************************************************************************
 *
 *  Function Name : DataFilter_SetResetFlag
 *  Description   : CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
CCS_ReturnT DataFilter_SetResetFlag(void)
{

    f_gbResetHasOccured = TRUE;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DataFilter_SetResetFlag", "f_gbResetHasOccured flag set to TRUE"));

    return eSuccess;
}

/*******************************************************************************
 *
 *  Function Name : DataFilter_FreeResetFlag
 *  Description   : CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
CCS_ReturnT DataFilter_FreeResetFlag(void)
{
    f_gbResetHasOccured = FALSE;

    return eSuccess;
}

/*******************************************************************************
 *
 *  Function Name : DataFilter_HasResetOccured
 *  Description   : CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
BOOLEAN DataFilter_HasResetOccured(void)
{
    return f_gbResetHasOccured;
}

/*******************************************************************************
 *
 *  Function Name : DataFilter_Reset
 *  Description   : CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void PRV_DataFilter_Reset(void)
{
    /* reset input vud and pict ext data buffers */
    (void)CCS_SDF_BUFFER_tReset();

    /* reset CC main task */
    CCS_Control_ResetCCStatus(eCCS_CONTROL_RESET_COLD, TRUE);

    /* removed line below since we do not want to disable all captions on a reset, just reset */
    /* the stack and continue. */
    /* CCS_Control_DisableClosedCaptions(); */

    /* re-enable user data transfer */
    (void)CCS_SDF_BUFFER_tResumeTransfer();
}

/*******************************************************************************
 *  Function Name : DataFilterTask
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Subtitle data filer task - manages transition and decoding of closed caption raw data through to passing
 * on to coding task for rendering and onward processing.
 * @param data - void * pointer to data
 */
#if 0
void DataFilterTask (void *data)
{
    OSMsg *sdf_msg;

    /* CQ 92899 Reset Counters only after a multiple of events */
    static UBYTE resetPacketCount = 0;

    OSSemPend(task_sync_sem, 0,  &err);

    (void)OSSemPost(task_sync_sem);

    for(;;)
    {
        sdf_msg = OSQPend (SDF_EV_QUEUE, 0, &err);

        if (err == OS_TIMEOUT) /* a timeout causes a pseudo message to be generated */
        {
            sdf_msg = NULL;  /* ensure msg is NULL to prevent accidental freeing */
        }
        else
        {
#endif

/*******************************************************************************
 *
 *  Function Name : ProcessCCMessage
 *  Description   : Process the CC Related message
 *
 *  Parameters    : Message received in SDF task.
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
void ProcessCCMessage(OSMsg *sdf_msg)
{
    ULONG task_event;
    void *payload;
    UBYTE err;

    /* CQ 92899 Reset Counters only after a multiple of events */
    static UBYTE resetPacketCount = 0;

    task_event = sdf_msg->msg_ev;
    payload = sdf_msg->msg_pl;

    /* CQ63617: Check for reset flag */
    if (DataFilter_HasResetOccured())
    {
        CCS_ReturnT tReturn;
        UBYTE timerIndex;

        (void)DataFilter_FreeResetFlag();

        if(sdf_msg) /* don't free a NULL buffer */
        {
            OSFreeMsgBuffer(sdf_msg);
        }

        do
        {
            sdf_msg = OSQPend (SDF_EV_QUEUE, 1, &err);
            if(sdf_msg) /* don't free a NULL buffer */
            {
                OSFreeMsgBuffer(sdf_msg);
            }
        } while (err == OS_NO_ERR);

        sdf_msg = NULL;

        /* We are not getting a chance to free the cc timers slot if the   */
        /* queue is flushed                                                */
        tReturn = CCM_TimerAcquireTimerId (
                                            SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED,
                                            &timerIndex);
        if (tReturn == eSuccess)
        {
            tReturn = CCM_TimerDestroy (timerIndex);
        }
        task_event = SDF_EV_CC_RESET;
    }

    switch (task_event)     /* task event interpreter */    /* lint !e644 */
    {
        /* Closed captioning */
        case SDF_EV_CC_RESET:
        {

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_RESET"));

            PRV_DataFilter_Reset();

            /* Re-Start the Transport Timer - This could have been flushed  */
            /* Dring a reset from above or below */
            (void)TRANSPORT_RestartTimer(FALSE);

            /* CQ 91469 */
            /* This forces a re-evaluation of the current active CC streams,    */
            /* otherwise up to 30 seconds may elapse                           */
            resetPacketCount = TRANSPORT_RESET_PACKET_COUNT;
            resetPacketCount = resetPacketCount; /* lint */
            TRANSPORT_ResetPacketCount ();
        }
        break;

        case SDF_EV_CC_SERVICE_ID:
        {
            SDF_PL_CC_SERVICE_ID *packet_payload = (SDF_PL_CC_SERVICE_ID *)payload;

            UBYTE service_id = packet_payload->service_id;
            UBYTE type = packet_payload->type;
            UBYTE ubAspectRatio = packet_payload->ubAspectRatio;


            /* CQ 91469 */
            /* This forces a re-evaluation of the current active CC streams,    */
            /* otherwise up to 30 seconds may elapse                           */
            resetPacketCount = TRANSPORT_RESET_PACKET_COUNT;
            resetPacketCount = resetPacketCount; /* lint */
            TRANSPORT_ResetPacketCount ();

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_SERVICE_ID: service id - %d",service_id));
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_SERVICE_ID: type - %d",type));

            if (service_id != 0)
            {
                CCS_Control_ResetCCStatus(eCCS_CONTROL_RESET_COLD, TRUE);
            }

            if (type == (UBYTE)eCaptionServiceType_NONE)
            {
                CCS_Control_DisableClosedCaptions();
            }
            else
            {
                CCS_ReturnT                    tReturnCode;
                CCS_DecoderCaptionServiceTypeT tServiceType;
                UBYTE                              ubServiceIdentifier;
                stCCS_CG_GraphicsAttributesT tGfxAttr;
                UBYTE                          ubLanguageType;

                /* set graphics rendering aspect ratio */
                switch (ubAspectRatio)
                {
                    case eCaptionAspectRatio_16_9:
                        tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_16_9;
                    break;
                    case eCaptionAspectRatio_4_3:
                        tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_4_3;
                    break;
                    case eCaptionAspectRatio_NONE:
                    default:
                        tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_NONE;
                    break;
                }

                tReturnCode = CCS_ClientGraphics_SetGraphicsAttributes(&tGfxAttr);

#ifdef CAPTIONS_DTVLA_USED
                switch (type)
                {
                    case eCaptionServiceType_608:
                        tServiceType = eCaptionServiceType_608;
                    break;
                    case eCaptionServiceType_608LA:
                        tServiceType = eCaptionServiceType_608LA;
                    break;
                    case eCaptionServiceType_708:
                        tServiceType = eCaptionServiceType_708;
                    break;
                    default:
                        tServiceType = eCaptionServiceType_NONE;
                    break;
                }
                ubLanguageType = (type == eCaptionServiceType_NONE) ?
                                                                (0) :
                                                                (service_id);

                ubServiceIdentifier = (type == eCaptionServiceType_NONE) ?
                                                                    (0) :
                                                                    (1);
#else
                tServiceType = (type == (UBYTE)eCaptionServiceType_708) ?
                                                        (eCaptionServiceType_708) :
                                                        (eCaptionServiceType_608);
                ubServiceIdentifier = (type == (UBYTE)eCaptionServiceType_NONE) ?
                                                        (0) :
                                                        (service_id);
                ubLanguageType = 0;
#endif /* CAPTIONS_DTVLA_USED */


                tReturnCode = DecoderSetCaptionService(tServiceType,
                                                        ubServiceIdentifier,
                                                        ubLanguageType,
                                                        packet_payload->service_id_708,
                                                        packet_payload->service_id_608);

                if (tReturnCode == eSuccess)
                {
                    CCS_Control_EnableClosedCaptions();
                }
            }
        }
        break;

            /* CQ 91897 - Captions in wrong place on 4:3 */
        case SDF_EV_CC_ASPECT_RATIO:
        {
            SDF_PL_CC_ASPECT_RATIO *packet_payload = (SDF_PL_CC_ASPECT_RATIO *)payload;
            UBYTE ubAspectRatio = packet_payload->ubAspectRatio;
            stCCS_CG_GraphicsAttributesT tGfxAttr;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_ASPECT_RATIO: Set Aspect Ratio to %d",ubAspectRatio));

            /* set graphics rendering aspect ratio */
            switch (ubAspectRatio)
            {
                case eCaptionAspectRatio_16_9:
                    tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_16_9;
                break;
                case eCaptionAspectRatio_4_3:
                    tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_4_3;
                break;
                case eCaptionAspectRatio_NONE:
                default:
                    tGfxAttr.tIntendedDisplayAspectRatio = eIntendedDisplayAspectRatio_NONE;
                break;
            }
            (void) CCS_ClientGraphics_SetGraphicsAttributes(&tGfxAttr);
        }
        break;

        /* ************************************************************ */
        /* * VIDEO USER DATA DELIVERED (608/708 CAPTIONS IN MPEG PES) * */
        /* ************************************************************ */
        case SDF_EV_CC_VUSER_DATA_READY:
        {
            CCS_SDF_BUFFER_ErrorCode_t tStatus;
            SDF_PL_CC_VUSER_DATA_READY *packet_payload = (SDF_PL_CC_VUSER_DATA_READY *) payload;

            UBYTE aubPictureCodingExt[PICT_CODING_EXT_BUFF_SIZE];
            UBYTE aubUserData[USER_DATA_BUFF_SIZE];

            USHORT usPictureCodingBufferLength = PICT_CODING_EXT_BUFF_SIZE;
            USHORT usUserDataBufferLength      = USER_DATA_BUFF_SIZE;
            tStatus = PRV_SDF_BUFFER_tGetNextDataFrame(&packet_payload->buffer_params,
            aubPictureCodingExt,
            &usPictureCodingBufferLength,
            aubUserData,
            &usUserDataBufferLength);

            if (tStatus == eCCS_SDF_OK)
            {
                CCS_CaptionSignalDataT tCaptionData;

                tCaptionData.pubPictureCodingExt = aubPictureCodingExt;
                tCaptionData.usPictureCodingSize = usPictureCodingBufferLength;
                tCaptionData.pubUserData         = aubUserData;
                tCaptionData.usUserDataSize      = usUserDataBufferLength;
#ifdef CAPTIONS_DTVLA_USED
                PRV_DATAFILT_PostProcessData(&tCaptionData);
#endif /* CAPTIONS_DTVLA_USED */

                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DataFilterTask", "DFTASK: call DecoderProcessCCSignal. user_data_buffer_sz to CC Dec - %d\n", usUserDataBufferLength));
                (void)DecoderProcessCCSignal(&tCaptionData,
                                                SUB_EV_QUEUE,
                                                SUB_TASK,
                                                CC_EV_CODING_DATA_READY);
            }
            else
            {
                /* We didn't get a data frame, Reset the service and try again */
                CCS_DecoderCaptionServiceTypeT tServiceType;
                UBYTE                              ubServiceId;

                /* Get current service. */
                (void)DecoderGetCaptionService(&tServiceType, &ubServiceId);

                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DataFilterTask", "ERROR getting CC frame."));

                /* CQ 101542 Just Restart CC, don't suspend */
                (void)CCS_Control_CaptionErrorNotification(FALSE, ubServiceId, tServiceType);
            }
        }
        break;

        case SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED:
        {
            UBYTE ubTimerId;

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED"));

            /* Timer expired, so we havent received any CC data. */
            if (f_gtTimerClass.pfGetTimerId(SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED,
                    &ubTimerId) == eSuccess)
            {
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED, timerid - %d", ubTimerId));
                (void)DecoderSetServiceStatus(eCaptionServiceStatus_NotPresent);
            }
            else
            {
                /* Failed to get timer id associated with event. */
                CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "ERROR - SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED: Failed to get timer id"));
            }
        }
        break;

        case SDF_EV_CC_TRANSPORT_TIMER_EXPIRED:
        {
            TRANSPORT_PACKET_COUNT_t *ptPacketCount;
            SVM_PL_CC_SERVICES_FOUND tServicesFound = {SVM_CC_SERVICE_NONE, SVM_CC_L10_SERVICE_NUL};

            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_TRANSPORT_TIMER_EXPIRED"));



            /* get current packet count for all 608 and 708 selected_service */
            ptPacketCount = TRANSPORT_GetPacketCount();

            /*      CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_TRANSPORT_TIMER_EXPIRED: 708p %d, 608p - %d, 608ser1,2,3,4 %d %d %d %d",
                        ptPacketCount->ubNum708Packets, ptPacketCount->ubNum608Packets,
                        ptPacketCount->ubNum608LAPacketsService1, ptPacketCount->ubNum608LAPacketsService2,
                        ptPacketCount->ubNum608LAPacketsService3, ptPacketCount->ubNum608LAPacketsService4)); */
#ifdef CAPTIONS_DTVLA_USED
            /* CQ227523 - to check the elapsed time between consecutive SDF_EV_CC_TRANSPORT_TIMER_EXPIRED events.
                        On DTVLA PHR03MS (ST5301), it was detected that sometimes 2 consecutive SDF_EV_CC_TRANSPORT_TIMER_EXPIRED
                        events were fired back to back unexpectedly */
            current_time = OSTimeGet();
            if (current_time > previous_CC_TRANSPORT_TIMER_EXPIRED_time)
            {
                time_elapsed = current_time - previous_CC_TRANSPORT_TIMER_EXPIRED_time;
            }
            else
            {
                time_elapsed = (MAX_OSTime - previous_CC_TRANSPORT_TIMER_EXPIRED_time) + current_time + 1U;
            }
            previous_CC_TRANSPORT_TIMER_EXPIRED_time = current_time;

            if (ptPacketCount->ubNum608LAPackets > 0)
            {
                tServicesFound.services = SVM_CC_SERVICE_608LA;
                if (ptPacketCount->ubNum608LAPacketsService1 > 0)
                {
                    tServicesFound.langs |= SVM_CC_L10_SERVICE_ENG;
                }
                if (ptPacketCount->ubNum608LAPacketsService2 > 0)
                {
                    tServicesFound.langs |= SVM_CC_L10_SERVICE_SPA;
                }
                if (ptPacketCount->ubNum608LAPacketsService3 > 0)
                {
                    tServicesFound.langs |= SVM_CC_L10_SERVICE_ORI;
                }
                if (ptPacketCount->ubNum608LAPacketsService4 > 0)
                {
                    tServicesFound.langs |= SVM_CC_L10_SERVICE_POR;
                }
            }
#else
            tServicesFound.langs = SVM_CC_L10_SERVICE_NUL;
            if (ptPacketCount->ubNum608Packets > 0)
            {
                tServicesFound.services = SVM_CC_SERVICE_608;
                if (ptPacketCount->ubNum708Packets > 0)
                {
                    tServicesFound.services = SVM_CC_SERVICE_BOTH;
                }
            }
            else if (ptPacketCount->ubNum708Packets > 0)
            {
                tServicesFound.services = SVM_CC_SERVICE_708;
            }
#endif
            else
            {
                tServicesFound.services = SVM_CC_SERVICE_NONE;
            }

#ifdef CAPTIONS_DTVLA_USED
            /* CQ227523 - to check the elapsed time between consecutive SDF_EV_CC_TRANSPORT_TIMER_EXPIRED events.
                        On DTVLA PHR03MS (ST5301), it was detected that sometimes 2 consecutive SDF_EV_CC_TRANSPORT_TIMER_EXPIRED
                        events were fired back to back unexpectedly */
            if ((time_elapsed == 0U) &&
                (ptPacketCount->ubNum608LAPackets == 0U))
            {
                /* Have to break here, else:
                                a) this unexpected event(with 0 elapsed time) will incorrectly notifies that there is no service found,
                                b) and will replicate itself again with TRANSPORT_RestartTimer(TRUE) */
                break;
            }
#endif
            PRV_DATAFILT_NotifyServicesFound (tServicesFound);

#ifdef CAPTIONS_DTVLA_USED
            /* CQ228095 - Make sure that Subtitle display is enabled when it is meant to be enabled */
            if (ptPacketCount->ubNum608LAPackets > 0U)
            {
                APICCaptionConditionalDisplayEnable();
            }
#endif

            TRANSPORT_ResetPacketCount();

            /* re-start transport timer */
            (void) TRANSPORT_RestartTimer(TRUE);

        }
        break;

        case SDF_EV_CC_TIMER_EXPIRED:
            /* Pass the firing timer to the CC timer API */
            CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessCCMessage", "SDF_EV_CC_TIMER_EXPIRED"));
            CCM_TimerFired(payload);
        break;

        default:
        break;

    }    /* End of switch */

    if(sdf_msg) /* don't free a NULL buffer */
    {
        OSFreeMsgBuffer(sdf_msg);
    }
}

/*******************************************************************************
 *
 *  Function Name : PRV_DATAFILT_PostProcessData
 *  Description   : CQ63617 - Checks User data headers are present.  If not the
 *  headers are added in.the data buffers and the buffer size adjusted.
 *
 *  Parameters    : CCS_CaptionSignalDataT *data - caption buffer data
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef CAPTIONS_DTVLA_USED
static void PRV_DATAFILT_PostProcessData(CCS_CaptionSignalDataT *data)
{
    UBYTE userDataheader[] = {0x00,0x00,0x01,0xB2,0x00,0x00};

    /* Check for valid User Data 0xB2 is present - if not add it into the buffers */
    if(data->pubUserData[3] != 0xB2)
    {
        /* Firstly Set the MSb of the first byte to 1 */
        data->pubUserData[0] |= 0x80;

        /* Secondly Move the data 6 bytes to the right to make room for the header */
        (void)memmove(&data->pubUserData[6],&data->pubUserData[0],data->usUserDataSize);

        /* Thirdly - Copy the header into the buffer */
        (void)memcpy(data->pubUserData,userDataheader,6);

        /* Fourth Set the number of triplets and Identify the data as DTVLA */

        data->pubUserData[4] = (data->usUserDataSize + 1) & 0xff;
        data->pubUserData[5] = 0x10;

        /* Fifth Correct The Size Of User Data */
        data->usUserDataSize += 6;
    }
}
#endif /* CAPTIONS_DTVLA_USED */

/***********************************************************/
/*---------------------------------------------------------*/
/**
 * PRV_DATAFILT_NotifyServiceMonitor
 * Notifies service monitor of cc type changes
 *
 *  Parameters    : SVM_PL_CC_SERVICES_FOUND tServicesFound - struct of service info
 *  Changes       : None
 *  Returns       : None
 */
void PRV_DATAFILT_NotifyServicesFound(SVM_PL_CC_SERVICES_FOUND tServicesFound)
{

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_DATAFILT_NotifyServicesFound","services 0x%x, langs 0x%x", tServicesFound.services,tServicesFound.langs));

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PRV_DATAFILT_NotifyServicesFound","Notifying SVM_EV_CC_SERVICES_FOUND to SVM_Q"));

    (void)OSQEasyPost(&tServicesFound, sizeof(SVM_PL_CC_SERVICES_FOUND), SVM_EV_QUEUE,
                         OSGetTaskID(), SVM_TASK, SVM_EV_CC_SERVICES_FOUND);
}

/*******************************************************************************
 *  Function Name : CCM_Reset
 ******************************************************************************/

/****************************************************************************
*
*  Function Name : CCS_Reset
*  Description   : This function resets resets the closed caption stack
*
*  Arguments In  : none
*
*  Modifies      : none
*  Returns       : eOK     - successful
*                  eNOT_OK - failure to reset
*
******************************************************************************/
ClosedCaptions_ErrorCodeT CCS_Reset(void)
{
    ClosedCaptions_ErrorCodeT tRetVal = eOK;
    OS_STATUS osStatus = OS_NO_ERR;


    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_Reset","Notifying SDF_EV_CC_RESET to SVM_Q"));

    osStatus = OSQEasyPost( NULL,0,SDF_EV_QUEUE,OSGetTaskID(),SDF_TASK,SDF_EV_CC_RESET);
    if(osStatus != OS_NO_ERR)
    {
        (void)DataFilter_SetResetFlag();

        tRetVal = eNOT_OK;
    }
    return tRetVal;
}

/*******************************************************************************
 *  Function Name : CCM_SetServiceId
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Closed Caption Service ID
 * @param tServiceType - Service Type
 * @param ubServiceID - service id
 * @param tAspectRatio - aspect ratio
 */
ClosedCaptions_ErrorCodeT CCS_SetServiceId(CC_SERVICE_TYPE tServiceType,
                                           UBYTE ubServiceID,
                                           CC_ASPECT_RATIO tAspectRatio,
                                           UBYTE           ubServiceId708,
                                           UBYTE           ubServiceId608)
{
    ClosedCaptions_ErrorCodeT tRetVal = eOK;
    SDF_PL_CC_SERVICE_ID payload;
    STATUS status;

#ifdef CAPTIONS_DTVLA_USED
    /* convert language to DTVLA service id */
    switch (ubServiceID)
    {
    case SVM_CC_L10_SERVICE_ENG:
        payload.service_id = 0x01;
        break;
    case SVM_CC_L10_SERVICE_SPA:
        payload.service_id = 0x02;
        break;
    case SVM_CC_L10_SERVICE_ORI:
        payload.service_id = 0x03;
        break;
    case SVM_CC_L10_SERVICE_POR:
        payload.service_id = 0x04;
        break;
    default:
        payload.service_id = 0x00;
        break;
    }
#else
    payload.service_id = ubServiceID;
#endif /* CAPTIONS_ARE_DTVLA */

    switch (tServiceType)
    {
        case CC_SERVICE_DISABLED:
            payload.type = (UBYTE)eCaptionServiceType_NONE;
            break;
        case CC_SERVICE_608:
            payload.type = (UBYTE)eCaptionServiceType_608;
            break;
        case CC_SERVICE_608LA:
            payload.type = (UBYTE)eCaptionServiceType_608LA;
            break;
        case CC_SERVICE_708:
        default: /* make default DTVCC */
            payload.type = (UBYTE)eCaptionServiceType_708;
            break;
    }

    switch (tAspectRatio)
    {
        case CC_ASPECT_16_9:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_16_9;
            break;
        case CC_ASPECT_4_3:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_4_3;
            break;
        case CC_ASPECT_UNKNOWN:
        default:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_NONE;
            break;
    }

    payload.service_id_708 = ubServiceId708;
    payload.service_id_608 = ubServiceId608;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCS_SetServiceId","Notifying SDF_EV_CC_SERVICE_ID to SDF_Q"));

    status = OSQEasyPostDlyLoop(&payload, sizeof(SDF_PL_CC_SERVICE_ID),
                                SDF_EV_QUEUE, OSGetTaskID(),
                                SDF_TASK, SDF_EV_CC_SERVICE_ID, 1, 0);

    if (status != OS_NO_ERR)
    {
        tRetVal = eNOT_OK;
    }

    return tRetVal;
}


/*******************************************************************************
 *  Function Name : CCS_SetAspectRatio
 *  CQ 91897 - Captions in wrong place on 4:3
 ******************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 * Select Closed Caption Aspect Ratio
 * @param tAspectRatio - aspect ratio
 */
ClosedCaptions_ErrorCodeT CCS_SetAspectRatio(CC_ASPECT_RATIO tAspectRatio)
{
    ClosedCaptions_ErrorCodeT tRetVal = eOK;
    SDF_PL_CC_ASPECT_RATIO payload;
    STATUS status;

    switch (tAspectRatio)
    {
        case CC_ASPECT_16_9:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_16_9;
            break;
        case CC_ASPECT_4_3:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_4_3;
            break;
        case CC_ASPECT_UNKNOWN:
        default:
            payload.ubAspectRatio = (UBYTE)eCaptionAspectRatio_NONE;
            break;
    }

    status = OSQEasyPostDlyLoop(&payload, sizeof(SDF_PL_CC_ASPECT_RATIO),
                                SDF_EV_QUEUE, OSGetTaskID(),
                                SDF_TASK, SDF_EV_CC_ASPECT_RATIO, 1, 0);

    if (status != OS_NO_ERR)
    {
        tRetVal = eNOT_OK;
    }

    return tRetVal;
}

/**
 * Transfers video user data into CC data filtering task
 * @param ptVUDBuffer - pointer to video user data buffer
 * @param ulVUDBufferSize - sizeof video user data buffer
 */
CCS_ReturnT CCS_VUD_Transfer(VIDEO_USER_DATA_BUFFER * ptVUDBuffer, ULONG ulVUDBufferSize)
{
    STATUS ulStatus = OS_NO_ERR;
    OSMsg * ptCCMsg;
    UBYTE ubError;
    SDF_PL_CC_VUSER_DATA_READY event_payload;

    ptCCMsg = OSGetMsgBuffer(sizeof(VIDEO_USER_DATA_BUFFER), &ubError);
    if (ubError == OS_NO_ERR)
    {
        /* Copy our cached video user data buffer to the event then NULL it out */
        (void)memcpy(&(event_payload.buffer_params), ptVUDBuffer, (int)ulVUDBufferSize);
        (void)memcpy(ptCCMsg->msg_pl, &event_payload, sizeof(event_payload));

        /* Send event to SDF task */
        ulStatus = OSQPost(SDF_EV_QUEUE, ptCCMsg, OSGetTaskID(), SDF_TASK, SDF_EV_CC_VUSER_DATA_READY);

        if (ulStatus != OS_NO_ERR)
        {
            OSFreeMsgBuffer(ptCCMsg);
            return eErrorNoMemory;
        }
    }

    return eSuccess;
}




