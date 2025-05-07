
/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicerecogtask.c
*  Author              :  Vasundhara Kamat
*  Originated          :  17/02/2017 13:35:55
*
*  Description         : The voice recognition task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   vasundharak  $$Date:   feb 17 2017 15:16:56  $
*
******************************************************************************/
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652*/

/* ANSI includes */
#include <string.h>

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif

/* Intermodule includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "api_voice_recog.h"

#ifdef ENABLE_SWUPGRADE_SUPPORT
#include "api_dev_swupgrade.h"
#endif

#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "vr_api.h"
#include "vr_plugin_mgr.h"
#include "nuance_api.h"
#include "voicerecogtask.h"
#include "voicerf4ceevent.h"
#include "voicepluginevent.h"
#include "audio_data_source_common.h"
#include "audio_data_source.h"
#include "voicesourceevent.h"
#include "voicerf4cemgr.h"
#include "voicesessionmgr.h"
#include "process_rf4ce_generic_rw.h"
#include "voicesession.h"
#include "voicesessionmgr.h"
#include "voicedatabuffer.h"

#ifdef ENABLE_SWUPGRADE_SUPPORT
#include "swupgradeevent.h"
#endif

/* SYSTEM TIMEOUT */
#define NO_TIMEOUT 0    /* queue timeout value */
/* Define the voice recognition queue */
OS_EVENT *VOICE_EV_QUEUE = NULL;

#ifdef ENABLE_VOICE_RECOGNITION_EVENT_TIMING_DBG
typedef struct _event_timing_dbg_
{
    ULONG   event;
    ULONG   post_time;
    ULONG   receive_time;
    ULONG   process_time;
} EVENT_TIMING_DBG;

#define MAX_TIMING_DBG_SIZE     (2000)

static EVENT_TIMING_DBG f_timing_dbg[2000];
static ULONG            f_num_events = 0;
static ULONG            f_num_processed_events = 0;

#define EVENT_POST_TIME(event) \
    if (f_num_events < MAX_TIMING_DBG_SIZE) \
    { \
        f_timing_dbg[f_num_events].event = event; \
        f_timing_dbg[f_num_events].post_time = OSTimeGetInMilliSecs(); \
        f_num_events ++; \
    }

#define EVENT_RECEIVE_TIME(event) \
{ \
    ULONG loop_index = 0; \
    for (loop_index = f_num_processed_events; loop_index < f_num_events; loop_index ++) \
    { \
        if (event == f_timing_dbg[loop_index].event) \
        { \
            f_timing_dbg[loop_index].receive_time = OSTimeGetInMilliSecs(); \
            break; \
        } \
    } \
}

#define EVENT_PROCESS_TIME(event) \
{ \
    ULONG loop_index = 0; \
    for (loop_index = f_num_processed_events; loop_index < f_num_events; loop_index ++) \
    { \
        if (event == f_timing_dbg[loop_index].event) \
        { \
            f_timing_dbg[loop_index].process_time = OSTimeGetInMilliSecs(); \
            break; \
        } \
    } \
    f_num_processed_events ++; \
    if (event == VOICE_EV_CANCEL_RECOGNITION) \
    { \
        VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__,"\n PrintVoiceRecognitionTimingDebugInfo: \n")); \
        for (loop_index = 0; loop_index < f_num_events; loop_index ++) \
        { \
            VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__, \
                "idx[%d] event[%X] post[%lu] receive[%lu] process[%lu] time[%lu %lu]", loop_index, \
                f_timing_dbg[loop_index].event, \
                f_timing_dbg[loop_index].post_time, \
                f_timing_dbg[loop_index].receive_time, \
                f_timing_dbg[loop_index].process_time, \
                f_timing_dbg[loop_index].receive_time - f_timing_dbg[loop_index].post_time, \
                f_timing_dbg[loop_index].process_time - f_timing_dbg[loop_index].receive_time)); \
        } \
        VOICE_DBG_L1((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, __FUNCTION__,"======================================\n")); \
        memset(&f_timing_dbg[0], 0x00, sizeof(f_timing_dbg)); \
        f_num_events = 0; \
        f_num_processed_events = 0; \
    } \
}
#else
#define EVENT_POST_TIME(event)
#define EVENT_RECEIVE_TIME(event)
#define EVENT_PROCESS_TIME(event)
#endif /* ENABLE_VOICE_RECOGNITION_EVENT_TIMING_DBG */

static STATUS VoiceInit(void)
{
    STATUS ret_status = NOT_OK;

    /*Initialize the input voice data buffer*/
    VoiceDataBufferInitalize();

    /*Register the callback for parsing the RF4CE data*/
    RegisterProcessRF4CERWDataCb ((PROCESS_RF4CE_GENERIC_RW_DATA_CLBK) ProcessRf4CEGenericRWDataCb);

    /*Initialize session and voice recognition engine */
    VoiceSessionInit();

    /*Initialize data source*/
    ret_status = AudioDataSourceInit();

    return ret_status;
}


/*Remote Device Adaptor Task*/
void RemoteDeviceAdapterTask(void *data)
{
    STATUS ret_status = NOT_OK;
    UBYTE err = NOT_OK;
    ULONG event = 0;
    OSMsg *msg = NULL;
    void *payload = NULL;
    RDA_PL_SYNC_RETURN return_payload = {0};

    OSSemPend (task_sync_sem, 0,  &err);
    VoiceInit();
    OSSemPost(task_sync_sem);

    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RemoteDeviceAdapterTask","AudioDataSourceInit status[0x%X]",ret_status));

    /* Enter an endless loop */
    while (1)
    {
        msg = OSQPend(VOICE_EV_QUEUE, NO_TIMEOUT, &err);

        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;

            VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RemoteDeviceAdapterTask","event[0x%X]",event));

            EVENT_RECEIVE_TIME(event);

            /* Call the appropriate handler for processing events */
            switch (event & VOICE_EV_MASK)
            {
                case EV_RF4CE_GENERIC_RW_OFFSET:
                {
                    ret_status = HandleRF4CEEvents(event, payload);
                }
                    break;

                case VOICE_EV_VR_PLUGIN_OFFSET:
                {
                    ret_status = HandleVrPluginEvents(event, payload);
                }
                    break;

                case VOICE_EV_AUDIO_SOURCE_OFFSET:
                {
                    ret_status = HandleAudioSourceEvents(event, payload);
                }
                    break;

                case VOICE_EV_APP_OFFSET:
                {
                    ret_status = HandleVrAppEvents(event, payload);
                }
                    break;
#ifdef ENABLE_SWUPGRADE_SUPPORT
                case SW_UPGRADE_EV_OFFSET:
                {
                    ret_status = HandleSwupgradeEvents(event, payload);
                }
                    break;
#endif
                default:
                {
                    VOICE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RemoteDeviceAdapterTask","event[0x%X] not handled",event));
                    ret_status = NOT_OK;
                }
            }
            EVENT_PROCESS_TIME(event);

            /* If using a pending mailbox then get the function status and */
            /* return it to the APPLICATION */
            if (msg->mailbox)
            {
                return_payload.status = ret_status;
                OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                                RDA_TASK, 0, RDA_EV_SYNC_RETURN, msg->mb_count);
            }

            /* Free the messagebuffer if there is a message */
            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : GenerateVoiceRequestID
 *  Description   : This API is to generate unique handle
 *  Parameters    : [in] ULONG *request_id - pointer to the request ID of voice recognition request
 *
 *  Returns       : Nothing
 ******************************************************************************/
void GenerateVoiceRequestID(ULONG *request_id)
{
    static ULONG req_identifier = VOICERECOG_INVALID_REQUEST_TAG;

    if (NULL != request_id)
    {
        if (VOICERECOG_INVALID_REQUEST_TAG == req_identifier)
        {
            req_identifier = 1;
        }
        *request_id = req_identifier++;
    }
}

/****************************************************************************
 *
 *  Function Name : VoiceRecognitionSendSelfEventAsync
 *  Description   : This funtion will post an event to Voice Recognition task
 *
 *
 *  Arguments In    : event
 *                  : *payload          Pointer to payload
 *                  : payload_length    Length of payload.
 *
 *
 *  Modifies      :
 *  Returns       : STATUS
 *                  OK                  On successful
 *                  ILLEGAL_PARAMETER   if payload is null when payload_length
 *                                      greater than zero or payload
 *                                      length > OS_MAX_PAYLOAD_SIZE
 *                  NOT_OK              On failure
 *
 ******************************************************************************/
STATUS VoiceRecognitionSendSelfEventAsync(ULONG     event,
                                          void      *payload,
                                          USHORT    payload_length)
{
    STATUS status = NOT_OK;

    /* Validate input parameter */
    if (((payload == NULL) && (payload_length > 0)) ||
        (payload_length > OS_MAX_PAYLOAD_SIZE))
    {
        status = ILLEGAL_PARAMETER;
    }
    /* Try to post an event to RDA task */
    else
    {
        EVENT_POST_TIME(event);

        status = OSQEasyPost(payload,
                             (UBYTE)payload_length,
                             VOICE_EV_QUEUE,
                             OSGetTaskID(),
                             RDA_TASK,
                             event);
        /*
         * OS_NO_ERR and OK are both defined as 0, but are not dependant
         * on each other, therefore just map OS_NO_ERR to OK and all other
         * OS_STATUS values to NOT_OK.
         */
        status = (status == OS_NO_ERR) ? OK : NOT_OK;
    }
    if (status == NOT_OK)
    {
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VoiceRecognitionSendSelfEventASync","failed to post event %X",event));
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : VoiceRecognitionSendSelfEventSync
 *  Description   : This funtion will post sync event to Voice Recognition task
 *
 *
 *  Arguments In    : event
 *                  : *payload          Pointer to payload
 *                  : payload_length    Length of payload.
 *
 *
 *  Modifies      :
 *  Returns       : STATUS
 *                  OK                  On successful
 *                  ILLEGAL_PARAMETER   if payload is null when payload_length
 *                                      greater than zero  or payload
 *                                      length > OS_MAX_PAYLOAD_SIZE
 *                  NOT_OK              On failure
 *
 ******************************************************************************/
STATUS VoiceRecognitionSendSelfEventSync(ULONG      event,
                                         void       *payload,
                                         USHORT     payload_length)
{
    STATUS                  status = NOT_OK;
    STATUS                  post_status = NOT_OK;
    ULONG                   ret_ev = 0;
    RDA_PL_SYNC_RETURN    returned_payload = {0};

    /* Validate input parameter */
    if (((payload == NULL) && (payload_length > 0)) ||
        (payload_length > OS_MAX_PAYLOAD_SIZE))
    {
        status = ILLEGAL_PARAMETER;
    }
    /* Try to post sync event to Voice Recognition task */
    else
    {
        EVENT_POST_TIME(event);
        post_status = OSQEasyPostSyncTimeout(payload,
                                             (UBYTE)payload_length,
                                             VOICE_EV_QUEUE,
                                             OSGetTaskID(),
                                             RDA_TASK,
                                             event,
                                             &ret_ev,
                                             &returned_payload,
                                             sizeof(returned_payload),
                                             OS_NO_TIMEOUT);
        if (post_status == OS_NO_ERR)
        {
            status = returned_payload.status;
        }
        else
        {
            status = NOT_OK;
        }
    }
    if (status == NOT_OK)
    {
        VOICE_DBG_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VoiceRecognitionSendSelfEventSync","failed to post event %X",event));
    }
    return status;
}

