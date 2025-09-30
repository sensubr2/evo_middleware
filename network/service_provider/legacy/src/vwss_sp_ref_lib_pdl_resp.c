/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF API
*  Task/Module Name    : Service Provider pdl booking
*  File Name           : vwss_sp_ref_lib_pdl_resp.c
*  Author              : Vamsi Uppu, Maudhuri Gautam
*  Originated          : 14 Oct 2016
*
*  Description         : This file provides the remote action flavour of
*                        implementation for the REF DEVICES API
*                        where JEPG performs required actions for pdl booking.

*
******************************************************************************/
/* standard library includes */
#include "time.h"
#include "sqlite3.h"
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "stdlib.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "streamstate.h"
#include "appbase.h"

/* Nvram */
#include "memcfg.h"

/* App engine */
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"

#include "ucos.h"
#include "coretask.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* Inter module includes */
#include "content_util.h"

#include "apippm.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_common.h"
#include "vws_ref_error.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_lib.h"

#include "dp_db_planner.h"
#include "dpa_json_ref.h"

/***************************Static Functions*****************************/
static SYSTEM_STATUS PDLResponseHandler(void *payload);

static SYSTEM_STATUS FramePDLBookingJSONResp(
                        REMOTE_ACTION_RESPONSE_EVENT *remote_resp,
                        VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FormTargetDevices(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FormRemoteActionErrorJSON(
                   REMOTE_ACTION_FAILURE_REASONS failure_reason,
                   VWS_JSON_Context_t *json_resp, VWS_REF_ERROR_INFO *err_info);


/***************************Exposed Functions*****************************/
SYSTEM_STATUS  VWSS_SP_REF_ExecutePDLRequest(
                    VWSS_SP_REQUEST_PARAMS *request_params, UBYTE *cont_ins_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    REMOTE_ACTION_PAYLOAD *action_payload = NULL;
    VWSS_SP_REQUEST_PARAMS *req_params = NULL;
    LOCATOR loc = {0};
    ULONG  prog_id = 0;
    ULONG event=0;

    VWSS_LOG_FN_ENTRY();
    if((request_params == NULL) && (cont_ins_id == NULL))
    {
        return status;
    }

     /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
    action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

    if (!(req_params = (VWSS_SP_REQUEST_PARAMS *)VWS_alloc(
                                    sizeof(VWSS_SP_REQUEST_PARAMS))))
    {
        VWSS_LOG_ERROR(("failed to allocated memory VWSS_SP_REQUEST_PARAMS"));
    }
    else
    {
        memcpy_s(req_params, sizeof(VWSS_SP_REQUEST_PARAMS),
                    request_params, sizeof(VWSS_SP_REQUEST_PARAMS));
        if(action_payload != NULL)
        {
            action_payload->action_type = REMOTE_ACTION_PDL_EVENT_BOOKING_EX;
            action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
            loc.loc_type = LOCATOR_TYPE_IP_EVENT;
            event = EV_VWSS_PDL_BOOKING;
            action_payload->handle = (ULONG)req_params;

            sscanf((const char *)cont_ins_id, REF_PROG_ID_DEC_PATH, &prog_id);

            if (0 != prog_id)
            {
                loc.loc.ip_evt_loc.programme_id = prog_id;
                loc.loc.ip_evt_loc.group_programme_id = 0;
                action_payload->data.remote_pdl_params.locator = loc;
                action_payload->data.remote_pdl_params.pdl_data.purchase_required = 0;
                if(OK != (status =OSQEasyPost((void *)&action_payload,
                                         (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                                         APP_EV_QUEUE,
                                         (UBYTE)OSGetTaskID(),
                                         (UBYTE)APP_TASK,event)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_REF_ExecutePDLRequest OSQEasyPost  failed to App Q"));
                    /*Failure in API, hence data not not posted. So free it here only*/
                    APIFree(action_payload);
                    action_payload = NULL;
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else
                {
                    status=VWSS_API_STATUS_OK;
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        if (VWSS_API_STATUS_OK != status)
        {
            VWS_free(req_params);
            APIFree(action_payload);
            action_payload = NULL;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

void VWSS_SP_REF_REMOTEACTIONNotifyResponse(
                             REMOTE_ACTION_RESPONSE_EVENT *response_event)
{
    REMOTE_ACTION_RESPONSE_EVENT *remote_action_resp = NULL;
    THREADPOOL_API_JOB_HANDLE job_handle;

    VWSS_LOG_FN_ENTRY();

    if(NULL == response_event)
    {
        /* If response_event itself is not available then we don't have even
           client callback. So not sending any response*/
        return;
    }

    remote_action_resp = (REMOTE_ACTION_RESPONSE_EVENT *)VWS_alloc(
                                    sizeof(REMOTE_ACTION_RESPONSE_EVENT));

    if (remote_action_resp != NULL)
    {
        memcpy_s(remote_action_resp, sizeof(REMOTE_ACTION_RESPONSE_EVENT),
                    response_event, sizeof(REMOTE_ACTION_RESPONSE_EVENT));
    }
    else
    {
        VWSS_LOG_ERROR(("Error Memory Allocation falied for remote_action_resp"));
        /* To Do - Send Internal server error as json response */
    }

    /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
    (void) THREADPOOL_API_AddJob(  VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)PDLResponseHandler,
                                   (void *) remote_action_resp,
                                   NULL,
                                   &job_handle);
#else
    PDLResponseHandler((void *)remote_action_resp);
#endif /* THREAD_POOL_ENABLE */

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return;
}

static SYSTEM_STATUS PDLResponseHandler(void *payload)
{
    UBYTE err_id[MAX_ERROR_ID_LENGTH] = "";
    UBYTE err_msg[MAX_ERROR_TEXT_LENGTH] = "";
    VWS_REF_ERROR_INFO err_info = {0};
    REMOTE_ACTION_RESPONSE_EVENT *remote_action_resp =
                        (REMOTE_ACTION_RESPONSE_EVENT *)payload;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {};
    VWSS_SP_REQUEST_PARAMS *params = NULL;

    VWSS_LOG_FN_ENTRY();

    if(!remote_action_resp)
    {
        return VWSS_API_STATUS_OK;
    }

    do
    {
        err_info.err_id = (char *)err_id;
        /* TODO : err_msg is a double pointer, enhanced to support multiple strings */
        err_info.err_msg = (char **)&err_msg;
        params = (VWSS_SP_REQUEST_PARAMS *)(remote_action_resp->request_event.handle);

        VWSS_LOG_INFO(("Remote Action response action status[%d]  failure reason[%d]",
            remote_action_resp->status, remote_action_resp->reason));

        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
        {
               VWSS_LOG_ERROR((" VWS_JSON_Context_Init failed : %x ", status));
               /* json_resp buffer creation is failed , cant use json_resp buffer.
                  So, directly using service params callback api to sent response*/
               VWS_JSON_SendHttpResponse(&(params->response_callback),
                                params->user_data, HTTP_STATUS_CODE_500,
                                HTTP_500_ERROR_JSON_RESP, NULL);
               break;
        }
        else
        {
            /* Initialise the response */
            json_resp.respCb   = params->response_callback;
            json_resp.userData = params->user_data;
        }

        if(((remote_action_resp->status == REMOTE_ACTION_STATUS_SUCCESS) ||
            (remote_action_resp->status == REMOTE_ACTION_STATUS_ACCEPTED)) && (remote_action_resp->reason == FAILURE_NONE))
        {
            if (!SYSTEM_STATUS_IS_OK(status = FramePDLBookingJSONResp(
                                    remote_action_resp, &json_resp)))
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_UTIL_FormRefErrorJson(
                                            &json_resp, status)))
                {
                    VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
                }
            }
            else
            {
                json_resp.http_status = HTTP_STATUS_CODE_201;
            }
            break;
        }
        else
        {
            status = FormRemoteActionErrorJSON(remote_action_resp->reason,
                                            &json_resp, &err_info);
        }
    }while(FALSE);

    if(params)
    {
        VWS_free(params);
        params = NULL;
    }
    VWS_free(remote_action_resp);
    remote_action_resp= NULL;

    if(!SYSTEM_STATUS_IS_OK (status = VWS_JSON_Context_Term(&json_resp)))
    {
        VWSS_LOG_INFO(("VWS_JSON_Context_Term Failed...."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePDLBookingJSONResp(
                        REMOTE_ACTION_RESPONSE_EVENT *remote_resp,
                        VWS_JSON_Context_t *json_resp)
{
    UBYTE href[VWS_MAX_URI_LEN] = "";
    UBYTE content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    DPA_JSON_REF_PLANNER_INFO dp_request_params = {};
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;
    STATUS cu_status = ERROR;
    ULONG prog_id = 0;
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";

    VWSS_LOG_FN_ENTRY();

    do
    {
        cu_status = CU_GetContentReference((UBYTE*)remote_resp->locator.content_identifier,
                                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                                    (void *)&prog_id,
                                                    sizeof(prog_id));

        if (OK != cu_status)
        {
            VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
           break;
        }

        dp_request_params.prg_id = prog_id;
        dp_request_params.json_resp = json_resp;
        dp_request_params.content_instance_id = content_instance_id;
        dp_request_params.content_available = 0;

        /* Start the JSON object formation */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
          VWSS_LOG_ERROR((
            "FramePDLBookingJSONResp VWS_JSON_StartObject failed : %x ", status));
          break;
        }

        if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfo(&dp_request_params)))
        {
           VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfo failed"));
           status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
           break;
        }

        if (dp_request_params.content_available)
        {
            if(!SYSTEM_STATUS_IS_OK(status = FormTargetDevices(json_resp)))
            {
                VWSS_LOG_ERROR(("TargetDevices not formed..."));
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                                    JSON_FIELD_LINKS)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed.."));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
            }
            else
            {
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)remote_resp->locator.content_identifier,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
                }

                FORM_BOOKING_ID_URL(href, encoded_str);
                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
                REF_FIELD_EVENTBOOKING, (const char *)href, HTTP_REQ_GET, TRUE)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
                }

                memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0,
                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode(
                    (char*)content_instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                            (char*)encoded_str)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
                }
                FORM_CONTENT_INSTANCE_ID_URL((const char *)href,encoded_str);
                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
                REF_FIELD_PLANNEREVENT,(const char *)href, HTTP_REQ_GET, TRUE)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
                }
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
            }
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject failed : %x ", status));
        }
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FormTargetDevices(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {'\0'};  /* STB Id, which is normally considered as device id */

    VWSS_LOG_FN_ENTRY();

    status = VWSS_UTIL_GetDeviceId( (UBYTE *)(device_id));

    if (VWSS_API_STATUS_OK == status)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                        REF_FIELD_TARGETDEVICES)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray."));
        }
        /* TODO: need to populate array to target devices */
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,
                                            (const char *)device_id)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddString."));
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray."));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed"));
    }
    return status;
}

static SYSTEM_STATUS FormRemoteActionErrorJSON(
                REMOTE_ACTION_FAILURE_REASONS failure_reason,
                VWS_JSON_Context_t *json_resp, VWS_REF_ERROR_INFO *err_info)
{
    UBYTE error_id[MAX_ERROR_ID_LENGTH] = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
    UBYTE error_text[MAX_ERROR_TEXT_LENGTH] =
                                    HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    json_resp->http_status = HTTP_STATUS_CODE_500;
    /*To do - Remote Action failure reasons has to be mapped to HTTP Error codes*/

    /*  As of now length hard coded for 1, needs to be enhanced once
        spec has multiple errors */
    err_info->err_msg_len = 1;
    err_info->err_id = (char *)error_id;
    err_info->err_msg[0] = (char *)error_text;
    status = VWS_Format_REF_Error_To_JSON(json_resp, err_info);

    return status;
}

