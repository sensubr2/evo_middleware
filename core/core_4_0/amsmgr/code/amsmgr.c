/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  AMS logger

*  File Name           :  AMSmgr.c
*  Author              :  Ramesh Babu P
*  Originated          :  18/12/2006
*
*  Description         :  Ams Logger module contrains the all AMS functionality required in the core.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/* ANSI includes */

/*lint -e607*/

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apicagen.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "apiams.h" /* CQ1121174 */
#ifdef AMS_30_SUPPORTED
#include "ams.h"
#else
#include "amsdefs.h"
#endif /* AMS_30_SUPPORTED */
#include "amsapi.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "rtc.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "svmdiags.h"
#include "core_cfg.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "coredbg.h"
#include "database.h"
#include "xconn.h"
#include "play.h"

/*lint +e607*/


#ifdef AMS_30_SUPPORTED
static OS_EVENT *f_task_queue = NULL;
static BOOLEAN  f_ams_initialized = FALSE;
static STATUS AMSMGR_ConvertSVMtoAMSStatus(PL_SERVICE_STATUS *payload, AMS_SERVICE_STATUS* ams_status);

#ifdef AMS_TEST_TASK
AMS_STATUS TESTAMS_Init(OS_EVENT **queue);
#endif /* AMS_TEST_TASK */

#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *info_string); /*DEBUG ONLY*/
#endif

/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    : ams_time - a pointer to a time structure
 *  Changes       :
 *  Returns       :  AMS_SUCCEEDED - System time was returned succesfully.
 *                   AMS_ERROR_FAILURE - Either 'time' was null or could
 *                                       not determine the current time.
 *
 ******************************************************************************/
AMS_STATUS AMS_GetCurrentTime(AMS_TIME *ams_time)
{
    AMS_STATUS status = AMS_ERROR_FAILURE;

    if(ams_time != NULL)
    {
        if(GetUtcNdsCurrentTime((NDS_TIME*)ams_time) == OK)
        {
            status = AMS_SUCCEEDED;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTimeStamp
 *  Description   : This function provides the current time for the AMS
 *                  component.  This is supplied as UTC time represented as
 *                  a 32-bit TIME_STAMP value. Timestamps are stored as seconds since 01-Jan-1970,
 *                  so WILL WRAPAROUND SOMETIME DURING 2106.
 *
 *  Parameters    : ams_time - Pointer to data to set to the correct time.
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - Time was returned succesfully
 *                  AMS_ERROR_FAILURE - Either 'time' was null or could
 *                  not determine the current time.
 *
 ******************************************************************************/
AMS_STATUS AMS_GetCurrentTimeStamp(AMS_ULONG *ams_time)
{
    AMS_STATUS status = AMS_ERROR_FAILURE;
    NDS_TIME nds_time;

    if(ams_time != NULL)
    {
        if(GetUtcNdsCurrentTime(&nds_time) == OK)
        {
            /* ConvertNdsTimeToTimeStamp() returns a ULONG value anyway */
            *ams_time = (AMS_ULONG) ConvertNdsTimeToTimeStamp(&nds_time);
            status = AMS_SUCCEEDED;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_Start
 *  Description   : Calls AMS engine initialise API to attempt to reqister the
 *                  AMS engine task queue with Core.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to register AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_Start(void)
{
    STATUS status = ERROR;
    AMS_STATUS ams_status = AMS_ERROR_FAILURE;

#ifdef AMS_TEST_TASK
    ams_status = TESTAMS_Init(&f_task_queue);
#else
    ams_status = AMS_Initialise(AMS_PRIORITY, &f_task_queue);
#endif

    if((ams_status == AMS_SUCCEEDED) && (f_task_queue != NULL))
    {
        f_ams_initialized = TRUE;
        status = OK;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_ConvertSVMtoAMSStatus
 *  Description   : Converts a supplied service status (from the SVM module) to
 *                  an AMS service status for use within AMS.
 *
 *  Parameters    : payload, ams_status
 *
 *  Returns       : status
 ******************************************************************************/
static STATUS AMSMGR_ConvertSVMtoAMSStatus(PL_SERVICE_STATUS *payload, AMS_SERVICE_STATUS* ams_status)
{
    STATUS status = OK;
    PL_SERVICE_STATUS *svm_payload = payload;

    switch(svm_payload->status)
    {
        case SS_STARTUP:
            *ams_status = AMS_SS_STARTUP;
            break;
        case SS_AWAITING_SIGNAL_LOCK:
            *ams_status = AMS_SS_AWAITING_SIGNAL_LOCK;
            break;
        case SS_NO_SIGNAL_LOCK:
            *ams_status = AMS_SS_NO_SIGNAL_LOCK;
            break;
        case SS_NO_SERVICE_SELECTED:
            *ams_status = AMS_SS_NO_SERVICE_SELECTED;
            break;
        case SS_AWAITING_SERVICE_INFORMATION:
            *ams_status = AMS_SS_AWAITING_SERVICE_INFORMATION;
            break;
        case SS_SERVICE_UNAVAILABLE:
            *ams_status = AMS_SS_SERVICE_UNAVAILABLE;
            break;
        case SS_SERVICE_RUNNING:
            *ams_status = AMS_SS_SERVICE_RUNNING;
            break;
        default:
             status = NOT_OK;
            break;
    }

     CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_ConvertSVMtoAMSStatus","SVM status %d, AMS stat %d ret stat %d",
                     svm_payload->status, *ams_status, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateServiceStatus
 *  Description   : Create and Post a system event for stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : PL_SERVICE_STATUS   *payload
 *                  AMS_ULONG           tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateServiceStatus(PL_SERVICE_STATUS *payload, AMS_ULONG tuner_id)
{
    STATUS status = ILLEGAL_PARAMETER;
    AMS_PL_SERVICE_STATUS   ams_payload;
#ifdef PLAYER_USED
    XCONNTYPE conn_type;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *player_session_object = NULL;
    PLAYER_PARAMETER_EVENT_REF player_param_event_ref;
    ULONG player_flags;
#endif /* PLAYER_USED */

    if (payload != NULL)
    {
        if (f_ams_initialized == TRUE)
        {
            /*CQ672419: Convert the SVM status to AMS status value as there is an incompatibility. */
            /* CQ780235 */
            if (AMSMGR_ConvertSVMtoAMSStatus(payload, &ams_payload.status) == OK)
            {
                ams_payload.xconnection = payload->xconnection;
                ams_payload.service_ref.service_id = payload->service_ref.service_id;
                ams_payload.service_ref.original_network_id = payload->service_ref.original_network_id;
                ams_payload.service_ref.transport_stream_id = payload->service_ref.transport_stream_id;
                ams_payload.tuner_id = tuner_id;

#ifdef PLAYER_USED
                XCGetXconnType(payload->xconnection, &conn_type);
                if((conn_type == XCONNTYPE_VOD_PLAYBACK) /* if ip vod*/
                    ||
                    /* If it is cable vod */
                    ((OK == PLAYER_FindSessionByStreamOperation(PLAYER_STREAM_OPERATION_PLAYBACK,
                                                            &player_object,
                                                            &player_session_object))
                                    &&
                    (OK == PLAYER_GetParameter(player_object,
                                               player_session_object,
                                               PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF,
                                               (void *)&player_param_event_ref))
                                    &&
                    (OK == PLAYER_GetParameter(player_object,
                                               player_session_object,
                                               PLAYER_PRIV_PARAM_TYPE_FLAGS,
                                               (void *)&player_flags))
                    &&
                    /* Check whether this is the VOD stream's service reference */
                    (player_param_event_ref.event_ref.event_ref.dvb_ref.original_network_id == ams_payload.service_ref.original_network_id )
                                    &&
                    (player_param_event_ref.event_ref.event_ref.dvb_ref.transport_stream_id == ams_payload.service_ref.transport_stream_id )
                                    &&
                    (player_param_event_ref.event_ref.event_ref.dvb_ref.service_id == ams_payload.service_ref.service_id)
                ))
                {
                    status = AMSMGR_Post(&ams_payload, sizeof(ams_payload), AMS_EV_VOD_SERVICE_STATUS);
                }
                else
#endif
                {
                   status = AMSMGR_Post(&ams_payload, sizeof(ams_payload), AMS_EV_SERVICE_STATUS);
                }
            }
            else
            {
                /* CQ780235: Those SVM status which do not have corresponding AMS
                 *           status should not be posted. But set the status to OK */
                status = OK;
            }
        }
        else
        {
            status = ERROR;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateStreamStatus
 *  Description   : Create and Post a system event for stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : USHORT es_pid
 *                  PL_COMPONENT_STATUS *payload
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_GenerateStreamStatus (USHORT es_pid, PL_COMPONENT_STATUS *payload)
{
    STATUS status = ILLEGAL_PARAMETER;
    AMS_PL_STREAM_STATUS ams_data;

    (void)memset((void *)&ams_data, 0, sizeof(AMS_PL_STREAM_STATUS));

    if(payload != NULL)
    {
        status = ERROR;

        if (f_ams_initialized == TRUE)
        {
            /* need to add the SCID information to the component status message.*/
            ams_data.component_status   = (AMS_COMPONENT_STATUS)payload->status;
            ams_data.component_type     = (AMS_COMPONENT_TYPE)payload->component;
            ams_data.es_pid             = es_pid;
            ams_data.xconnection        = payload->xconnection;
            ams_data.service_ref.service_id          = payload->service_ref.service_id;
            ams_data.service_ref.original_network_id = payload->service_ref.original_network_id;
            ams_data.service_ref.transport_stream_id = payload->service_ref.transport_stream_id;


            status = AMSMGR_Post((void *)&ams_data, sizeof(ams_data), AMS_EV_STREAM_STATUS);
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateVODStreamStatus
 *  Description   : Create and Post a system event for VOD stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    :
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateVODStreamStatus (USHORT stream_mode, ULONG asset_program_id, ULONG content_type, ULONG xconn)
{
    STATUS status = ERROR;
    AMS_PL_VOD_STREAM_STATUS ams_data = {0};

    if (f_ams_initialized == TRUE)
    {
        ams_data.mode   = (AMS_VOD_STREAM_MODE)stream_mode;
        ams_data.asset_program_id     = asset_program_id; /* This has to come from application */
#ifdef CABLE_VOD_PLAYER_USED
        ams_data.flags               = content_type;
#endif /* CABLE_VOD_PLAYER_USED */
        ams_data.xconnection        = xconn;

        status = AMSMGR_Post((void *)&ams_data, sizeof(ams_data), AMS_EV_VOD_STREAM_STATUS);
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateNewXCStatus
 *  Description   : Create and Post a xconnection new status event to AMS
 *
 *  Parameters    : PL_XCONNECTION_NEW_STATUS   payload
 *                  AMS_TUNER_ID                tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_GenerateNewXCStatus(PL_XCONNECTION_NEW_STATUS *payload, AMS_ULONG tuner_id)
{
    AMS_PL_XCONNECTION_NEW_STATUS   ams_payload;
    STATUS                          status = OK;

    if (payload != NULL)
    {
        if (f_ams_initialized == TRUE)
        {
            ams_payload.tuner_id = tuner_id;
            ams_payload.xconnection = payload->xconnection;
            ams_payload.xconn_status = (AMS_XCONNSTATUS)payload->xconn_status;

            switch ( payload->xconn_type )
            {
                case XCONNTYPE_LIVE_VIEWING :
                {
                    ams_payload.xconn_type = AMS_XCONNTYPE_LIVE_VIEWING;
                }
                break;

                case XCONNTYPE_LIVE_PAUSE_RECORD :
                case XCONNTYPE_SCHEDULED_RECORD :
                {
                    ams_payload.xconn_type = AMS_XCONNTYPE_RECORD;
                }
                break;

                case XCONNTYPE_PLAYBACK :
                {
                    ams_payload.xconn_type = AMS_XCONNTYPE_PLAYBACK;
                }
                break;

                case XCONNTYPE_NULL_CONSUMER :
                {
                    ams_payload.xconn_type = AMS_XCONNTYPE_NULL_CONSUMER;
                }
                break;

                case XCONNTYPE_TUNING_MONITORING :
                {
                    ams_payload.xconn_type = AMS_XCONNTYPE_TUNING_MONITORING;
                }
                break;

                case XCONNTYPE_NETWORK_FILE_PLAYBACK:
                case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
                case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
                    status = NOT_OK;
                break;

                default:
                    status = NOT_OK;
                break;
            }

            if (status == OK)
            {
                status = AMSMGR_Post((void *) &ams_payload, sizeof(ams_payload), AMS_EV_XCONNECTION_NEW_STATUS);
            }
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_StandbyModeChanged
 *  Description   : Create and Post a system event for standby mode to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : OPERATING_MODES standby
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_StandbyModeChanged(OPERATING_MODES standby)
{
    STATUS status = ERROR;
    AMS_PL_OPERATING_MODE standby_mode = {0};

    if (f_ams_initialized == TRUE)
    {
        standby_mode.standby_mode = (AMS_OPERATING_MODES)standby;
        status = AMSMGR_Post((void *)&standby_mode,
                             sizeof(AMS_PL_OPERATING_MODE),
                             AMS_EV_STANDBY_STATUS);
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_Post
 *  Description   : Post system event and payload to registered AMS engine task
 *                  task queue.
 *
 *  Parameters    : void *payload
 *                  UBYTE payload_size
 *                  ULONG msg_ev
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_Post(void *payload, UBYTE payload_size, ULONG msg_ev)
{
    STATUS status = ILLEGAL_PARAMETER;

    if(payload != NULL)
    {
        status = ERROR;

        if (f_ams_initialized == TRUE)
        {
            if(OSQEasyPost(payload, payload_size,
                            f_task_queue, OSGetTaskID(),
                            AMS_TASK_ID, msg_ev) == OS_NO_ERR)
            {
                status = OK;
            }
        }
    }

   return (status);
}

/*******************************************************************************
 *
 *  Function Name : APILogAMSInteractiveEvent
 *  Description   : Logs an event with the AMS engine for a particular
 *                  interactive application.
 *
 *
 *  Parameters    : ULONG app_id,
 *                  ULONG provider_id,
 *                  USHORT event_type,
 *                  UBYTE *data,
 *                  USHORT data_length
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer for data (if event type
 *                                      expects data content).
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS APILogAMSInteractiveEvent(ULONG app_id,
                                         ULONG provider_id,
                                         USHORT event_type,
                                         UBYTE *data,
                                         USHORT data_length)
{
    STATUS status = ERROR;
#ifdef AMS_FUTURE_EXPANSION
    /* This is included as it is expected to be needed in the future. */
    AMS_PL_INTERACTIVE_APP_TRIGGER       ams_trigger_data  = {0};
#endif /* AMS_FUTURE_EXPANSION */
    AMS_PL_INTERACTIVE_APP_LOADED        ams_loaded_data   = {0};
    AMS_PL_INTERACTIVE_APP_UNLOADED      ams_unloaded_data = {0};
    AMS_PL_INTERACTIVE_APP_PRIVATE_DATA  ams_private_data  = {0};

    switch (event_type)
    {
#ifdef AMS_FUTURE_EXPANSION
    /* This is included as it is expected to be needed in the future. */
        case AMS_EVENT_APP_TRIGGER:
        {
             ams_trigger_data.application_id = app_id;
             ams_trigger_data.provider_id    = provider_id;
             status = AMSMGR_Post((void *)&ams_trigger_data,
                                  sizeof(AMS_PL_INTERACTIVE_APP_TRIGGER),
                                  (ULONG)AMS_EV_APP_TRIGGER);
        }
        break;
#endif /* AMS_FUTURE_EXPANSION */

        case AMS_EVENT_APP_LOADED:
        {
             ams_loaded_data.application_id = app_id;
             ams_loaded_data.provider_id    = provider_id;
             status = AMSMGR_Post((void *)&ams_loaded_data,
                                  sizeof(AMS_PL_INTERACTIVE_APP_LOADED),
                                  (ULONG)AMS_EV_APP_LOADED);
        }
        break;

        case AMS_EVENT_APP_UNLOADED:
        {
            if((data != NULL) && (data_length > 1))
            {
                ams_unloaded_data.application_id = app_id;
                ams_unloaded_data.provider_id    = provider_id;
                ams_unloaded_data.exit_code      = ((data[0]<< 8)|data[1]);

                status = AMSMGR_Post((void *)&ams_unloaded_data,
                         sizeof(AMS_PL_INTERACTIVE_APP_UNLOADED),
                         (ULONG)AMS_EV_APP_UNLOADED);
            }
            else
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        break;

        case AMS_EVENT_APP_PRIVATE_DATA:
        {
            if((data != NULL) && (data_length <= AMS_MAX_PRIVATE_DATA_SIZE))
            {
                ams_private_data.application_id = app_id;
                ams_private_data.provider_id    = provider_id;
                ams_private_data.data_size      = data_length;
                memcpy (ams_private_data.data, data, data_length);

                status = AMSMGR_Post((void *)&ams_private_data,
                                     sizeof(AMS_PL_INTERACTIVE_APP_PRIVATE_DATA),
                                     (ULONG)AMS_EV_APP_PRIVATE_DATA);
            }
            else
            {
                status = ILLEGAL_PARAMETER;
            }
        }
        break;

        default:
        {
          /* invalid event */
          status = ERROR;
        }
        break;

    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMS_SetTimer
 *  Description   :  Set an alarm to go off at the specified time
 *
 *  Parameters    : time_offset - Time in UTC
 *                       cb_function - Function to call once expired
 *                       alarm_tag - Tag associated with the timer set
 *
 *  Returns       : AMS_SUCCEEDED - Operation is ok
 *                  AMS_ERROR_FAILURE - Operation failed
 *                  AMS_ERROR_PARAMETER - Parameter error
 *
 ******************************************************************************/
AMS_STATUS AMS_SetTimer(ULONG    time_offset, AMS_ALARM_CALLBACK cb_function, AMS_ALARM_TAG *alarm_tag)
{
    if ((cb_function == NULL) || (time_offset < 0) || (alarm_tag == NULL))
    {
        return(AMS_ERROR_PARAMETER);
    }

    if ((void *)(*alarm_tag = (AMS_ALARM_TAG)SetAlarm((time_offset/RTC_TIMER_UNITS_MS),(ALARM_CALLBACK_FN)cb_function)) != NULL)
    {
        AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AMS_SetTimer", "AMS Timer Set Successfully"));

        return(AMS_SUCCEEDED);
    }
    else
    {
        AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AMS_SetTimer", "AMS Timer Settting Failure"));

        return(AMS_ERROR_FAILURE);
    }
}

/*******************************************************************************
 *
 *  Function Name : AMS_CancelTimer
 *  Description   : Cancel an alarm which was previously set. The alarm
 *                  is identified by its time and callback function.
 *
 *  Parameters    : alarm_tag - Tag associated with the timer set
 *
 *  Returns       : AMS_SUCCEEDED - Operation is ok
 *                  AMS_ERROR_FAILURE - Operation failed
 *                  AMS_ERROR_PARAMETER - Parameter error
 *
 ******************************************************************************/
AMS_STATUS AMS_CancelTimer(AMS_ALARM_TAG alarm_tag)
{
    if (!TIMER_TAG_VALID(alarm_tag))
    {
        return(AMS_ERROR_PARAMETER);
    }

    CancelAlarm((void *)alarm_tag);

    AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMS_CancelTimer","AMS Timer Cancelled Successfully"));

    return(AMS_SUCCEEDED);

}

/*******************************************************************************
 *
 *  Function Name : AMS_Printf
 *  Description   :  Used for Debugging Purpose
 *
 *  Parameters    : string - Value/Message to be printed
 *
 *  Returns       : None
 *
 ******************************************************************************/
void AMS_Printf (unsigned char* string)
{
#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info((UBYTE*)string);
#endif
}
/**********************************************************************************************/
/*  AMS Test Code                                                                             */
/*  Used to create a dummy AMS engine task to post system events to test that event payloads  */
/*  can be accessed as defined in w:\AMS\Include\AMS.h.                                       */
/*                                                                                            */
/*  NB: You must link ams_stubs.o rather than the full AMS engine library.                    */
/**********************************************************************************************/

#ifdef AMS_TEST_TASK
#define AMS_TEST_QUEUE_SIZE     (20)
#define AMS_TEST_STACK_SIZE     (2048)
#define AMS_DEBUG_FORMAT_STR_SIZE (16)
#define AMS_MAX_DEBUG_STR_SIZE  (150)
static void *ams_test_queue[AMS_TEST_QUEUE_SIZE];
static ULONG ams_test_Stack[AMS_TEST_STACK_SIZE / 4];
OS_EVENT *AMS_TEST_EV_QUEUE;

/*******************************************************************************
 *
 *  Function Name : GetXconnTypeStr
 *  Description   : Creates readable string of xconnection type.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value  - x
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/

void GetXconnTypeStr(char **target, USHORT value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_XCONNTYPE_LIVE_VIEWING:
        strcpy(param_str, "live");
        break;
    case AMS_XCONNTYPE_RECORD:
        strcpy(param_str, "record");
        break;
    case AMS_XCONNTYPE_PLAYBACK:
        strcpy(param_str, "playback");
        break;
    case AMS_XCONNTYPE_NULL_CONSUMER:
        strcpy(param_str, "null_consumer");
        break;
    case AMS_XCONNTYPE_TUNING_MONITORING:
        strcpy(param_str, "tune_monitor");
        break;
    default:
        break;
    }

    *target = param_str;

}

/*******************************************************************************
 *
 *  Function Name : GetXconnStatusStr
 *  Description   : Creates readable string of xconnection status.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/

void GetXconnStatusStr(char **target, USHORT value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_XCONNSTATUS_CREATED:
        strcpy(param_str, "created");
        break;
    case AMS_XCONNSTATUS_STOPPED:
        strcpy(param_str, "stopped");
        break;
    case AMS_XCONNSTATUS_RUNNING:
        strcpy(param_str, "running");
        break;
    case AMS_XCONNSTATUS_DESTROYED:
        strcpy(param_str, "destroyed");
        break;
    default:
        break;
    }

    *target = param_str;
}

/*******************************************************************************
 *
 *  Function Name : GetServiceStatusStr
 *  Description   : Creates readable string of service status.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
void GetServiceStatusStr(char **target, int value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_SS_STARTUP:
        strcpy(param_str, "startup");
        break;
    case AMS_SS_AWAITING_SIGNAL_LOCK:
        strcpy(param_str, "awaiting_signal_lock");
        break;
    case AMS_SS_NO_SIGNAL_LOCK:
        strcpy(param_str, "no_signal_lock");
        break;
    case AMS_SS_NO_SERVICE_SELECTED:
        strcpy(param_str, "no_serv_selected");
        break;
    case AMS_SS_AWAITING_SERVICE_INFORMATION:
        strcpy(param_str, "wait_serv_info");
        break;
    case AMS_SS_SERVICE_UNAVAILABLE:
        strcpy(param_str, "unavailable");
        break;
    case AMS_SS_SERVICE_RUNNING:
        strcpy(param_str, "running");
        break;
    default:
        break;
    }

    *target = param_str;
}

/*******************************************************************************
 *
 *  Function Name : GetOpmodeStr
 *  Description   : Creates readable string of the STB operation mode.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
void GetOpmodeStr(char **target, USHORT value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_NORMAL_MODE:
        strcpy(param_str, "normal");
        break;
    case AMS_STANDBY_MODE:
        strcpy(param_str, "standby");
        break;
    case AMS_SHUTDOWN_MODE:
        strcpy(param_str, "shutdown");
        break;
    default:
        break;
    }

    *target = param_str;
}

/*******************************************************************************
 *
 *  Function Name : GeComponentStatusStr
 *  Description   : Creates readable string of component status.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
void GeComponentStatusStr(char **target, USHORT value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_CS_NOT_RUNNING:
        strcpy(param_str, "not_running");
        break;
    case AMS_CS_AWAITING_CW_VALID:
        strcpy(param_str, "cw_valid");
        break;
    case AMS_CS_WAITING_RUNNING:
        strcpy(param_str, "wait_running");
        break;
    case AMS_CS_RUNNING_TIMEOUT:
        strcpy(param_str, "timeout");
        break;
    case AMS_CS_RUNNING:
        strcpy(param_str, "running");
        break;
    default:
        break;
    }

    *target = param_str;
}

/*******************************************************************************
 *
 *  Function Name : GeComponentTypeStr
 *  Description   : Creates readable string of the component type.
 *
 *  Parameters    : char **target - Address of pointer to point at string buf.
 *                  USHORT value
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
void GeComponentTypeStr(char **target, USHORT value)
{
    static char param_str[20] = { 0 };

    switch (value)
    {
    case AMS_CT_VIDEO:
        strcpy(param_str, "video");
        break;
    case AMS_CT_AUDIO:
        strcpy(param_str, "audio");
        break;
    case AMS_CT_DSMCC:
        strcpy(param_str, "dsmcc");
        break;
    case AMS_CT_DATA:
        strcpy(param_str, "data");
        break;
    case AMS_CT_TELETEXT:
        strcpy(param_str, "teletext");
        break;
    case AMS_CT_PRIVATE_TRIGGER:
        strcpy(param_str, "private_trigger");
        break;
    case AMS_CT_CLOSED_CAPTION:
        strcpy(param_str, "closed_caption");
        break;
    case AMS_CT_DUMMY:
        strcpy(param_str, "dummy");
        break;
    default:
        break;
    }

    *target = param_str;
}

/*******************************************************************************
 *
 *  Function Name : AmsDebugOutputRawEventData
 *  Description   : Sends dataport debug outputing raw data of event id and
 *                  payload buffer content.
 *
 *  Parameters    : ULONG event
 *                  OS_PAYLOAD *payload
 *                  USHORT  pl_size
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/

void AmsDebugOutputRawEventData(ULONG event, OS_PAYLOAD *payload, USHORT  pl_size)
{
    int i;
    UBYTE space_left;
    char  format_str[AMS_DEBUG_FORMAT_STR_SIZE];
    static char output_str[AMS_MAX_DEBUG_STR_SIZE];

    format_str[0] = 0;
    output_str[0] = 0;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsDebugOutputRawEventData","Incoming message: event = 0x%X, payload size: %d", event, pl_size));

    for (i = 0; i < pl_size; i++)
    {
        sprintf(format_str, "0x%x, ", payload->buffer[i]);

        space_left = (sizeof(output_str) - strlen(output_str));

        if(space_left > strlen(format_str))
        {
            strcat(output_str, format_str);
        }
        else
        {
            break;
        }
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsDebugOutputRawEventData","Payload: %s", output_str));
}

/*******************************************************************************
 *
 *  Function Name : AmsEventDebug
 *  Description   : Sends dataport debug of AMS system event payloads after a
 *                  type cast to appropriate AMS structure.
 *
 *  Parameters    : ULONG event
 *                  OS_PAYLOAD *payload
 *                  USHORT  pl_size
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/

void AmsEventDebug(ULONG event, OS_PAYLOAD *payload, USHORT  pl_size)
{
    AmsDebugOutputRawEventData(event, payload,pl_size);

    switch(event)
    {
        case AMS_EV_XCONNECTION_NEW_STATUS:
        {
            AMS_PL_XCONNECTION_NEW_STATUS *ams_payload = (AMS_PL_XCONNECTION_NEW_STATUS *)(void*)payload;
            char *xconn_str;
            char *xconn_stat_str;
            GetXconnTypeStr(&xconn_str, (USHORT)ams_payload->xconn_type);
            GetXconnStatusStr(&xconn_stat_str, (USHORT)ams_payload->xconn_status);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS XCONN STATUS: xconn: (%d), type: (%s) tuner (%li)",
                         ams_payload->xconnection,
                         xconn_str,
                         ams_payload->tuner_id));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS XCONN STATUS: status: (%s)\n", xconn_stat_str));
        }
        break;

        case AMS_EV_SERVICE_STATUS:
        {
            char *serv_status_str;
            AMS_PL_SERVICE_STATUS *ams_payload = (AMS_PL_SERVICE_STATUS *)(void*)payload;
            GetServiceStatusStr(&serv_status_str, (USHORT)ams_payload->status);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS SERVICE STATUS xconn: (%d) service_ref: (%d %d %d), tuner (%li)",
                         ams_payload->xconnection,
                         (SHORT) ams_payload->service_ref.service_id ,
                         (SHORT) ams_payload->service_ref.original_network_id,
                         (SHORT) ams_payload->service_ref.transport_stream_id,
                         ams_payload->tuner_id));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS SERVICE STATUS status: (%s)\n", serv_status_str));
        }
        break;

       case AMS_EV_VOD_SERVICE_STATUS:
       {
           char *serv_status_str;
           AMS_PL_SERVICE_STATUS *ams_payload = (AMS_PL_SERVICE_STATUS *)(void*)payload;
           GetServiceStatusStr(&serv_status_str, (USHORT)ams_payload->status);
           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS VOD SERVICE STATUS xconn: (%d) service_ref: (%d %d %d), tuner (%li)",
                            ams_payload->xconnection,
                            (SHORT) ams_payload->service_ref.service_id ,
                            (SHORT) ams_payload->service_ref.original_network_id,
                            (SHORT) ams_payload->service_ref.transport_stream_id,
                            ams_payload->tuner_id));
           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS VOD SERVICE STATUS status: (%s)\n", serv_status_str));
       }
       break;

        case AMS_SVM_EV_SELECT_AUDIO_STREAM:
        {
            AMS_SVM_PL_SELECT_AUDIO_STREAM *ams_payload = (AMS_SVM_PL_SELECT_AUDIO_STREAM *)(void*)payload;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS SELECT AUDIO STREAM index: (%d)\n", ams_payload->audio_stream_index));
        }
        break;

        case AMS_EV_STANDBY_STATUS:
        {
            char *opmode_str;
            AMS_PL_OPERATING_MODE *ams_payload = (AMS_PL_OPERATING_MODE *)(void*)payload;
            GetOpmodeStr(&opmode_str, (USHORT)ams_payload->standby_mode);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS OPERATING MODE mode (%s)\n", opmode_str));
        }
        break;

        case AMS_EV_STREAM_STATUS:
        {
            char *comp_type_str;
            char *comp_stat_str;
            AMS_PL_STREAM_STATUS *ams_payload = (AMS_PL_STREAM_STATUS *)(void*)payload;

            GeComponentTypeStr(&comp_type_str, (USHORT)ams_payload->component_type);
            GeComponentStatusStr(&comp_stat_str, (USHORT)ams_payload->component_status);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS STREAM STATUS xconn: (%d) service_ref: (%d %d %d) ESPID: (%d) ",
                         ams_payload->xconnection ,
                         (SHORT) ams_payload->service_ref.service_id ,
                         (SHORT) ams_payload->service_ref.original_network_id,
                         (SHORT) ams_payload->service_ref.transport_stream_id,
                         ams_payload->es_pid));
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS STREAM STATUS  component: (%s) status: (%s)\n",
                         comp_type_str,
                         comp_stat_str));
        }
        break;

        case AMS_EV_VOD_STREAM_STATUS:
        {
           AMS_PL_VOD_STREAM_STATUS *ams_payload = (AMS_PL_VOD_STREAM_STATUS *)(void*)payload;

           CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS VOD STREAM STATUS xconn: (%d) mode: %d  ASSET_ID: %d FLAGS: (%d) \n",
                          ams_payload->xconnection ,
                         (SHORT) ams_payload->mode,
                         (SHORT) ams_payload->asset_program_id,
                         (SHORT) ams_payload->flags));
        }
        break;

        case AMS_EV_APP_LOADED:
        {
            AMS_PL_INTERACTIVE_APP_LOADED *ams_loaded_data;
            ams_loaded_data = (AMS_PL_INTERACTIVE_APP_LOADED *)(void*)payload;


            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS EVENT APP INTERACTIVE LOADED: app id: (%d), provider_id: (%d)\n",
                        ams_loaded_data->application_id,
                        ams_loaded_data->provider_id));
        }
        break;

        case AMS_EV_APP_UNLOADED:
        {
            static AMS_PL_INTERACTIVE_APP_UNLOADED *ams_unloaded_data;
            ams_unloaded_data = (AMS_PL_INTERACTIVE_APP_UNLOADED *)(void*)payload;

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS EVENT APP INTERACTIVE UNLOADED: app id: (%d), provider_id: (%d) Exit code: (%d)\n",
                        ams_unloaded_data->application_id,
                        ams_unloaded_data->provider_id,
                        ams_unloaded_data->exit_code));
        }
        break;

        case AMS_EV_APP_PRIVATE_DATA:
        {
            AMS_PL_INTERACTIVE_APP_PRIVATE_DATA*ams_private_data;
            ams_private_data = (AMS_PL_INTERACTIVE_APP_PRIVATE_DATA *)(void*)payload;

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS EVENT APP INTERACTIVE PRIVATE DATA: app id: (%d), provider_id: (%d) private data: (%s)\n",
                        ams_private_data->application_id,
                        ams_private_data->provider_id,
                        ams_private_data->data));

        }
        break;

        case AMS_EV_TDT_STATUS:
        {
            AMS_PL_TDT_STATUS *ams_tdt_status;
            ams_tdt_status = (AMS_PL_TDT_STATUS *)(void*)payload;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","AMS AMS_EV_TDT_STATUS:ams_tdt_status->tdt_status:%d", ams_tdt_status->tdt_status));
        }
        break;

        default:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AmsEventDebug","Unknown message type from core: %x\n", event));
        break;
    }
}

/*******************************************************************************
 *
 *  Function Name : AmsTestTask
 *  Description   : Test task handler used to process system events posted to
 *                  the AMS test task (defined in TESTAMS_Init())
 *
 *  Parameters    : void *pdata
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
void AmsTestTask(void *pdata)
{
    pdata = pdata;
    OS_PAYLOAD  payload = { 0 };
    ULONG   event = 0;
    USHORT  pl_size = 0;

    while (1)
    {
        if (OSQPendPayload(AMS_TEST_EV_QUEUE, &event, &payload, &pl_size, 0) == OS_NO_ERR)
        {
            AmsEventDebug(event, &payload, pl_size);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : TESTAMS_Init
 *  Description   : Creates AMS test task used to post system events too.
 *
 *  Parameters    : OS_EVENT **queue
 *
 *  Changes       : None.
 *  Returns       : void
 ******************************************************************************/
AMS_STATUS TESTAMS_Init(OS_EVENT **queue)
{
    AMS_STATUS ams_status = AMS_ERROR_FAILURE;

    AMS_TEST_EV_QUEUE = OSQCreate(ams_test_queue, AMS_TEST_QUEUE_SIZE);

    if(OSAddTask(AmsTestTask, AMS_PRIORITY,
                 ams_test_Stack, AMS_TEST_STACK_SIZE) == OS_NO_ERR)
    {
        *queue = AMS_TEST_EV_QUEUE;
        ams_status = AMS_SUCCEEDED;
    }

    return (ams_status);
}
#endif /* AMS_TEST_TASK */

/*******************************************************************************
 *
 *  Function Name : AMSMGR_DiagnosticsHandler
 *  Description   : To get AMS related diagnostic information.
 *
 *  Parameters    : DIAGNOSTIC_TYPE diagnostic_type
 *                  DIAGNOSTIC_PARAMETER* diagnostic_parameter

 *
 *  Returns       : NOT_HANDLED -
 *                  HANDLED_ERROR - Failed .
 *                  HANDLED_OK - Otherwise.
 ******************************************************************************/

DIAG_HANDLER_STATUS AMSMGR_DiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS stat = NOT_HANDLED;
    AMS_STATUS ams_stat = AMS_SUCCEEDED;
    AMS_DIAGNOSTIC_INFO *ams_diagnostic_info = NULL;
    AMS_DIAGNOSTIC_PAYLOAD ams_diagnostic_payload = {0};

    if (diagnostic_parameter && CORE_IsAMSEnabled() == TRUE)
    {
        switch(diagnostic_type)
        {
            case AMS_VERSION_NUMBER:
                /* The right diagnostic type has been passed in */
                ams_stat = AMS_GetCompVersionNumber(diagnostic_parameter->ams_version_str, NULL);
                stat = (ams_stat == AMS_SUCCEEDED) ? HANDLED_OK : HANDLED_ERROR;
                break;

            case AMS_DIAG_INFO:
                ams_stat = AMS_GetAMSDiagnosticsInfo(&ams_diagnostic_payload);
                if (AMS_SUCCEEDED == ams_stat)
                {
                    ams_diagnostic_info = &diagnostic_parameter->ams_diagnostic_info;

                    ams_diagnostic_info->ams_status =
                        (ams_diagnostic_payload.ams_enabled_status == AMS_ENABLED_STATUS_DISABLED) ? FALSE : TRUE;
                    ams_diagnostic_info->last_callback_time = ams_diagnostic_payload.last_forward_time;
                    ams_diagnostic_info->last_callback_status =
                        (ams_diagnostic_payload.last_forward_status == AMS_SUCCEEDED) ? TRUE : FALSE;
                    ams_diagnostic_info->forward_recurrence = ams_diagnostic_payload.forward_recurrence;
                }
                stat = (ams_stat == AMS_SUCCEEDED) ? HANDLED_OK : HANDLED_ERROR;
                break;

            default:
                stat = NOT_HANDLED;
        }
    }

    return stat;
}

/*******************************************************************************
 *
 *  Function Name : APILogInteractiveEvent
 *  Description   : This is called by the interactive components to log an interactive
 *                : event.  This functionality is AMS_Phase 2.
 *
 *  Parameters    : appId - Interactive application ID. 2 byte hexadecimal value
 *                : flags - Flags. Numeric value in the range 0 - 255 (1 byte hexadecimal value)
 *                : data - Data to log. Array of bytes (up to 8 bytes in length)
 *                : dataLength - Length of data to log
 *                : extended_info - Extra information if req'd
 *
 *  Changes       : Calls AMS_Event, so modifies variables in logger scope.
 *  Returns       : OK - Operation OK
 *                : ERROR - Operation failed
 *
 ******************************************************************************/
STATUS APILogInteractiveEvent(USHORT app_id, UBYTE flags, UBYTE *data, UBYTE data_length, TAG extended_info)
{
    app_id = app_id;
    flags = flags;
    data = data;
    data_length = data_length;
    extended_info = extended_info;
    return ERROR;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_NotifyTimeAvailable
 *  Description   : Post an event for tdt status
 *
 *
 *  Parameters    :
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to post to AMS engine.
 *                      OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_NotifyTDTAvailable(void)
{
    STATUS status = NOT_OK;
    AMS_PL_TDT_STATUS ams_tdt_status;

    ams_tdt_status.tdt_status = AMS_TDT_ACQUIRED;
    status = AMSMGR_Post((void *)&ams_tdt_status,
                     sizeof(AMS_PL_TDT_STATUS),
                     (ULONG)AMS_EV_TDT_STATUS);

    return status;
}



/*******************************************************************************
 *
 *  Function Name : APILogAMSData
 *  Description   : API for AMS data logging by other components
 *
 *
 *  Parameters    : USHORT event_type,
 *                  AMS_LOG_DATA log_data
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer for data (if event type
 *                                      expects data content).
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS APILogAMSData(USHORT event_type, AMS_LOG_DATA *log_data)
{
    STATUS status = OK;
    AMS_PL_COMPONENT_PRIVATE_DATA   component_private_data_payload = {0};
    AMS_PL_VOD_PURCHASE             vod_purchase_payload = {0};
    AMS_PL_VOD_BOOKING              vod_booking_payload = {0};
    AMS_PL_VOD_DOWNLOAD             vod_download_payload = {0};
    AMS_PL_BOOTUP                   bootup_payload = {0};

    do
    {
        if(NULL == log_data)
        {
            /* Null input */
            status = ILLEGAL_PARAMETER;
            break;
        }

        switch(event_type)
        {
            case AMS_EVENT_COMPONENT_PRIVATE_DATA:
            {
                if(NULL == log_data->component_private_data)
                {
                    /* Null input */
                    status = ILLEGAL_PARAMETER;
                }
                else if(log_data->component_private_data->data_size > AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE)
                {
                    /* Since Maximum payload size is fixed to 64 bytes,
                     * maximum value of data_size for this event is fixed as 55bytes
                     */

                    /* Invalid size */
                    status = ILLEGAL_PARAMETER;
                }
                else
                {
                    /* Construct the payload for AMS event */
                    component_private_data_payload.component_id     = log_data->component_private_data->component_id;
                    component_private_data_payload.data_usage_type  = log_data->component_private_data->data_usage_type;
                    component_private_data_payload.data_size        = log_data->component_private_data->data_size;
                    memcpy(component_private_data_payload.data,
                           log_data->component_private_data->data,
                           log_data->component_private_data->data_size);

                    /* Post the event to AMS Engine */
                    status = AMSMGR_Post((void *)&component_private_data_payload,
                                         sizeof(AMS_PL_COMPONENT_PRIVATE_DATA),
                                         (ULONG)AMS_EV_COMPONENT_PRIVATE_DATA);
                }
            }
            break;

            case AMS_EVENT_VOD_PURCHASE:
            {
                if(NULL == log_data->purchase_event_data)
                {
                    /* Null input */
                    status = ILLEGAL_PARAMETER;
                }
                else
                {
                    /* Construct the payload for AMS event */
                    vod_purchase_payload.offer_id = log_data->purchase_event_data->offer_id;
                    vod_purchase_payload.purchase_status = log_data->purchase_event_data->purchase_status;

                    /* Post the event to AMS Engine */
                    status = AMSMGR_Post((void *)&vod_purchase_payload,
                                         sizeof(AMS_PL_VOD_PURCHASE),
                                         (ULONG)AMS_EV_VOD_PURCHASE);
                }
            }
            break;

            case AMS_EVENT_VOD_BOOKING:
            {
                if(NULL == log_data->vod_booking_data)
                {
                    /* Null input */
                    status = ILLEGAL_PARAMETER;
                }
                else
                {
                    /* Construct the payload for AMS event */
                    vod_booking_payload.xtv_program_id = log_data->vod_booking_data->xtv_program_id;
                    vod_booking_payload.vod_classification_id = log_data->vod_booking_data->classification_id;
                    vod_booking_payload.offer_id = log_data->vod_booking_data->offer_id;

                    /* Post the event to AMS Engine */
                    status = AMSMGR_Post((void *)&vod_booking_payload,
                                         sizeof(AMS_PL_VOD_BOOKING),
                                         (ULONG)AMS_EV_VOD_BOOKING);
                }
            }
            break;

            case AMS_EVENT_VOD_DOWNLOAD:
            {
                if(NULL == log_data->vod_download_data)
                {
                    /* Null input */
                    status = ILLEGAL_PARAMETER;
                }
                else
                {
                    /* Construct the payload for AMS event */
                    vod_download_payload.xtv_program_id = log_data->vod_download_data->xtv_program_id;
                    vod_download_payload.download_status = (AMS_VOD_DOWNLOAD_STATUS)log_data->vod_download_data->download_status;
                    vod_download_payload.completion_status = (AMS_VOD_DOWNLOAD_COMPLETION_STATUS)log_data->vod_download_data->completion_status;
                    vod_download_payload.stop_reason = (AMS_VOD_DOWNLOAD_STOP_REASON)log_data->vod_download_data->stop_reason;

                    /* Post the event to AMS Engine */
                    status = AMSMGR_Post((void *)&vod_download_payload,
                                         sizeof(AMS_PL_VOD_DOWNLOAD),
                                         (ULONG)AMS_EV_VOD_DOWNLOAD);
                }
            }
            break;

            case AMS_EVENT_BOOTUP:
            {
                if (NULL == log_data->bootup_event_data)
                {
                    /* Null input */
                    status = ILLEGAL_PARAMETER;
                }
                else
                {
                    /* Construct the payload for AMS event */
                    bootup_payload.reboot_reason = log_data->bootup_event_data->reboot_reason;
                    /* Post the event to AMS Engine */
                    status = AMSMGR_Post((void *)&bootup_payload,
                                         sizeof(AMS_PL_BOOTUP),
                                         (ULONG)AMS_EV_BOOTUP);
                }
            }
            break;

            /* Any other event support can be added here */

            default:
            {
              /* invalid event */
              status = ILLEGAL_PARAMETER;
            }
            break;
        }
    }while(FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIAMSImmediateCallback
 *  Description   : API for AMS Immediate callback
 *
 *  Parameters    : None
 *
 *  Changes       : None.
 *  Returns       : OK
 ******************************************************************************/
STATUS APIAMSImmediateCallback(void)
{
    STATUS status = ERROR;

    status = AMS_ImmediateCallback(1);

    return ((status == AMS_SUCCEEDED) ? OK : ERROR);
}

#else /* AMS 1.5.3. */

/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    : ams_time - a pointer to a time structure
 *  Changes       :
 *  Returns       :  AMS_SUCCEEDED - System time was returned succesfully.
 *                   AMS_ERROR_FAILURE - Either 'time' was null or could
 *                                       not determine the current time.
 *
 ******************************************************************************/
AMS_STATUS AMS_GetCurrentTime(XULONG *ams_time)
{
    AMS_STATUS status = AMS_ERROR_FAILURE;

    if(ams_time != NULL)
    {
        if(GetUtcNdsCurrentTime((NDS_TIME*)ams_time) == OK)
        {
            status = AMS_SUCCEEDED;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTimeStamp
 *  Description   : This function provides the current time for the AMS
 *                  component.  This is supplied as UTC time represented as
 *                  a 32-bit TIME_STAMP value. Timestamps are stored as seconds since 01-Jan-1970,
 *                  so WILL WRAPAROUND SOMETIME DURING 2106.
 *
 *  Parameters    : ams_time - Pointer to data to set to the correct time.
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - Time was returned succesfully
 *                  AMS_ERROR_FAILURE - Either 'time' was null or could
 *                  not determine the current time.
 *
 ******************************************************************************/
AMS_STATUS AMS_GetCurrentTimeStamp(XULONG *ams_time)
{
    AMS_STATUS status = AMS_ERROR_FAILURE;
    NDS_TIME nds_time;

    if(ams_time != NULL)
    {
        if(GetUtcNdsCurrentTime(&nds_time) == OK)
        {
            /* ConvertNdsTimeToTimeStamp() returns a ULONG value anyway */
            *ams_time = (XULONG) ConvertNdsTimeToTimeStamp(&nds_time);
            status = AMS_SUCCEEDED;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APILogInteractiveEvent
 *  Description   : This is called by the interactive components to log an interactive
 *                : event.  This functionality is AMS_Phase 2.
 *
 *  Parameters    : appId - Interactive application ID. 2 byte hexadecimal value
 *                : flags - Flags. Numeric value in the range 0 - 255 (1 byte hexadecimal value)
 *                : data - Data to log. Array of bytes (up to 8 bytes in length)
 *                : dataLength - Length of data to log
 *                : extended_info - Extra information if req'd
 *
 *  Changes       : Calls AMS_Event, so modifies variables in logger scope.
 *  Returns       : OK - Operation OK
 *                : ERROR - Operation failed
 *
 ******************************************************************************/
STATUS APILogInteractiveEvent(USHORT app_id, UBYTE flags, UBYTE *data, UBYTE data_length, TAG extended_info)
{
    return ERROR;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_Start
 *  Description   : Calls AMS engine initialise API to attempt to reqister the
 *                  AMS engine task queue with Core.
 *
 *  Parameters    : void
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to register AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_Start(void)
{
    STATUS status = ERROR;
    AMS_STATUS ams_status = AMS_ERROR_FAILURE;

    ams_status = AMS_Init(AMS_PRIORITY);

    if(ams_status == AMS_SUCCEEDED)
    {
        status = OK;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateServiceStatus
 *  Description   : Create and Post a system event for stream status to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : PL_SERVICE_STATUS   *payload
 *                  XULONG           tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateServiceStatus(PL_SERVICE_STATUS *payload, XULONG tuner_id)
{
    STATUS status = ERROR;
    LiveView_T ams_stb;
    XCONNTYPE xconn_type;

    if(CORE_IsAMSEnabled() == TRUE)
    {
        if(payload != NULL)
        {
            XCGetXconnType(payload ->xconnection, &xconn_type);

            if((xconn_type == XCONNTYPE_LIVE_VIEWING) &&
                ( (payload->status == SS_AWAITING_SERVICE_INFORMATION ) ||
                (payload->status == SS_SERVICE_RUNNING) ) )
            {
                memset(&ams_stb,0,sizeof(ams_stb));
                ams_stb.channel_location.service_location.network_id = payload->service_ref.original_network_id;
                ams_stb.channel_location.service_location.transport_id = payload->service_ref.transport_stream_id;
                ams_stb.channel_location.service_location.service_id = payload->service_ref.service_id;
                ams_stb.location_format = SERVICE_LOCATION;

                status = AMS_Event(MIDDLEWARE, LIVE_MODE, sizeof(ams_stb), (void *)&ams_stb);
                           AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_GenerateServiceStatus", "AMS_Event - View live service %d", payload->service_ref.service_id));
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateStreamStatus
 *  Description   : Dummy API For AMS Version 1.5.3
 *
 *  Parameters    : USHORT es_pid
 *                  PL_COMPONENT_STATUS *payload
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_GenerateStreamStatus (USHORT es_pid, PL_COMPONENT_STATUS *payload)
{
    return NOT_HANDLED;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateVODStreamStatus
 *  Description   : Dummy API For AMS Version 1.5.3
 *
 *  Parameters    :
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_GenerateVODStreamStatus (USHORT stream_mode, ULONG asset_program_id, ULONG content_type, ULONG xconn)
{
    return NOT_HANDLED;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_GenerateNewXCStatus
 *  Description   : Create and Post a xconnection new status event to AMS
 *
 *  Parameters    : PL_XCONNECTION_NEW_STATUS   payload
 *                  AMS_TUNER_ID                tuner_id
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_GenerateNewXCStatus(PL_XCONNECTION_NEW_STATUS *payload, XULONG tuner_id)
{
    STATUS    status = ILLEGAL_PARAMETER;

    if (payload != NULL)
    {
        if (payload->xconn_type == XCONNTYPE_PLAYBACK)
        {
                PVR_T ams_stb;

            if(payload->xconn_status == XCONNSTATUS_CREATED)
            {
                ams_stb.event = PLAYBACK_START;
                          AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_GenerateNewXCStatus","AMS_Event - Playback started"));
                status = AMS_Event(MIDDLEWARE, PVR_MODE, sizeof(ams_stb), (void *)&ams_stb);
            }
            else
            {
                ams_stb.event = PLAYBACK_STOP;
                          AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_GenerateNewXCStatus","AMS_Event - Playback stopped"));
                status = AMS_Event(MIDDLEWARE, PVR_MODE, sizeof(ams_stb), (void *)&ams_stb);
            }
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_StandbyModeChanged
 *  Description   : Create and Post a system event for standby mode to the
 *                  registered AMS engine task queue.
 *
 *  Parameters    : OPERATING_MODES standby
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to post to AMS engine.
 *                      OK - Otherwise.
 ******************************************************************************/

STATUS AMSMGR_StandbyModeChanged(OPERATING_MODES standby)
{
    STB_T ams_stb;
    STATUS status = ERROR;

    if (CORE_IsAMSEnabled() == TRUE)
    {
        switch(standby)
        {
            case NORMAL_MODE:
            {
                ams_stb.stb_data.stand_by = STAND_BY_OFF;
            }
            break;

            case STANDBY_MODE:
            case SHUTDOWN_MODE:
            case PASSIVE_STANDBY_MODE:
            {
                ams_stb.stb_data.stand_by = STAND_BY_ON;
            }
            break;
            default:
                break;
        }

        ams_stb.stb_mode = STB_STAND_BY;

        status = AMS_Event(MIDDLEWARE, STB_MODE, sizeof(ams_stb), &ams_stb);

#ifdef CORE_AMS_DBG
        if (ams_stb.stb_data.stand_by == STAND_BY_ON)
        {
                     AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_StandbyModeChanged","AMS_Event - Enter standby"));
        }
        else
        {
                     AMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AMSMGR_StandbyModeChanged","AMS_Event - Exit standby"));
        }
#endif
    }
    return (status);
}


/**********************************************************************************************/
/*  AMS Test Code                                                                             */
/*  Used to create a dummy AMS engine task to post system events to test that event payloads  */
/*  can be accessed as defined in w:\AMS\Include\AMS.h.                                       */
/*                                                                                            */
/*  NB: You must link ams_stubs.o rather than the full AMS engine library.                    */
/**********************************************************************************************/

DIAG_HANDLER_STATUS AMSMGR_DiagnosticsHandler(DIAGNOSTIC_TYPE diagnostic_type, DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    DIAG_HANDLER_STATUS stat = NOT_HANDLED;
    AMS_STATUS ams_stat;

    if (diagnostic_parameter && CORE_IsAMSEnabled() == TRUE)
    {
        switch(diagnostic_type)
        {
            case AMS_VERSION_NUMBER:
        /* The right diagnostic type has been passed in */
        ams_stat = AMS_GetDebugVersionNumber(&diagnostic_parameter->ams_version);
                stat = (ams_stat == AMS_SUCCEEDED) ? HANDLED_OK : HANDLED_ERROR;
                break;

            default:
                stat = NOT_HANDLED;
        }
    }

    return stat;
}

/*******************************************************************************
 *
 *  Function Name : APILogAMSInteractiveEvent
 *  Description   : This is a stub for AMS 3.0, if not supported
 *

 *  Parameters    : ULONG app_id,
 *                  ULONG provider_id,
 *                  USHORT event_type,
 *                  UBYTE *data,
 *                  USHORT data_length
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer for data (if event type
 *                                      expects data content).
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS APILogAMSInteractiveEvent(ULONG app_id,
                                         ULONG provider_id,
                                         USHORT event_type,
                                         UBYTE *data,
                                         USHORT data_length)
{
    STATUS status = ERROR;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AMSMGR_NotifyTimeAvailable
 *  Description   : Post an event for tdt status
 *
 *
 *  Parameters    :
 *
 *  Changes       : None.
 *  Returns       : ERROR - Failed to post to AMS engine.
 *                      OK - Otherwise.
 ******************************************************************************/
STATUS AMSMGR_NotifyTDTAvailable(void)
{
    STATUS status = NOT_OK;

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APILogAMSData
 *  Description   : API for AMS data logging by other components
 *
 *
 *  Parameters    : USHORT event_type,
 *                  AMS_LOG_DATA log_data
 *
 *  Changes       : None.
 *  Returns       : ILLEGAL_PARAMETER - NULL pointer for data (if event type
 *                                      expects data content).
 *                  ERROR - Failed to post to AMS engine.
 *                  OK - Otherwise.
 ******************************************************************************/
STATUS APILogAMSData(USHORT event_type, AMS_LOG_DATA *log_data)
{
    return ERROR;
}

/*******************************************************************************
 *
 *  Function Name : APIAMSImmediateCallback
 *  Description   : API for AMS Immediate callback
 *
 *  Parameters    : None
 *
 *  Changes       : None.
 *  Returns       : OK
 ******************************************************************************/
STATUS APIAMSImmediateCallback(void)
{
    return OK;
}

#endif

