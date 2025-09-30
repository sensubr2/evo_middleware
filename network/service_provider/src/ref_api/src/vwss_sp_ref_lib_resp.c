/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider for PPM
*  Task/Module Name    : SP
*  File Name           : vwss_sp_ref_lib_resp.c
*  Author              : Maudhuri Gautam
*  Originated          : 01-July-2016
*
*  Description         : This file provides the Ref library interfaces required by the
*                           clients to interact with the service provider for response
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
#include "api_cmm.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_event_property.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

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

/* Threadpool Includes */
#include "threadpool_api.h"

/* Inter module includes */
#include "apippm.h"
#include "ppm_helper.h"
#include "content_util.h"
#include "xtvcontrol.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* App engine */
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"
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
#include "vwss_sp_ref_lib.h"
#include "vws_ref_error.h"
#include "vwss_sp_common.h"

#ifdef ENABLE_SYNC_AND_GO
#include "vwss_transcoder.h"
#endif
#include "dp_db_planner.h"
#include "dpa_json_ref.h"

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "vwss_sp_middleware_api.h"
#include "vwss_sp_ref_vod_booking.h"
#endif

/***************************Static Functions*****************************/

static SYSTEM_STATUS FrameSucessJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FormTargetDevices(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS FormPPMErrorJSON(PPM_API_REQUEST_STATUS ppm_status,
                                        VWS_JSON_Context_t *json_resp);

static BOOLEAN DoesConflictExist(PPM_API_REQUEST_STATUS req_status);

static SYSTEM_STATUS FrameBookingJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp);

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS FrameTranscodeBookingJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp);
#endif

/* brief : PPM response listener */
PPM_API_STATUS VWSS_SP_REF_PPMExecuteRespListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    SP_REF_PPM_RESPONSE *ppm_resp = (SP_REF_PPM_RESPONSE *)VWS_calloc(1, sizeof(SP_REF_PPM_RESPONSE));
    ppm_resp->resp_clbk_prms = (REF_LIB_RESP_CLBK_PARAMS *)user_tag;
    ppm_resp->status = status;
    THREADPOOL_API_JOB_HANDLE job_handle;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("PPM Execute Response Listener with STATUS[%d]", status));

    if(NULL == user_tag)
    {
        /*If usertag itself is not available then we don't have even client callback. So not sending any response*/
        if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
        {
           VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
        }
        VWS_free(ppm_resp);
        return (PPM_API_STATUS_NOT_OK);
    }

    if (extra_info != NULL)
    {
        ppm_resp->type = extra_info->type;

       if(PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == ppm_resp->type)
       {
          if(NULL != extra_info->info.dest_identifier)
          {
             ppm_resp->extra_info_item = (char *)VWS_alloc(sizeof( PPM_API_RESPONSE_EXTRA_INFO));

             if(NULL != ppm_resp->extra_info_item)
             {
                strcpy_s(ppm_resp->extra_info_item, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                    (char *)extra_info->info.dest_identifier);
             }
             else
             {
                VWSS_LOG_ERROR(("Error VWS_alloc failed"));
             }
          }
          else
          {
             VWSS_LOG_ERROR(("Error dest_identifier is NULL in PPM Response"));
          }
       }
       else if(PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK == ppm_resp->type)
       {
          ppm_resp->extra_info_item = (uint32_t *)VWS_alloc(sizeof(uint32_t));
          *((uint32_t *)ppm_resp->extra_info_item) = extra_info->info.conflict_mask;
       }
       else if(PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS == ppm_resp->type)
       {
          ppm_resp->extra_info_item = (PPM_API_DISK_DETAILS *)VWS_alloc(sizeof(PPM_API_DISK_DETAILS));
          memcpy_s(ppm_resp->extra_info_item, sizeof(PPM_API_DISK_DETAILS), &(extra_info->info.disk_details),sizeof(PPM_API_DISK_DETAILS));
       }
       else
       {
            /* do nothing */
       }
    }
    else
    {
        VWSS_LOG_ERROR(("Error PPM_API_RESPONSE_EXTRA_INFO is NULL"));
    }


    /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
    (void) THREADPOOL_API_AddJob(  VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)VWSS_SP_REF_PPMExecuteRespHandler,
                                   (void *) ppm_resp,
                                   NULL,
                                   &job_handle);
#else
    VWSS_SP_REF_PPMExecuteRespHandler((void *)ppm_resp);
#endif /* THREAD_POOL_ENABLE */

    if (PPM_API_STATUS_OK != PPM_API_DestroyRequest(request_handle))
    {
       VWSS_LOG_ERROR(("Error while destroying the PPM Request..."));
    }
    return (PPM_API_STATUS_OK);
}

SYSTEM_STATUS VWSS_SP_REF_FreeREFPPMResponse(SP_REF_PPM_RESPONSE *ppm_resp)
{
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (NULL != ppm_resp)
    {
        if(NULL != ppm_resp->extra_info_item)
        {
            VWS_free(ppm_resp->extra_info_item);
            ppm_resp->extra_info_item = NULL;
        }
        if(NULL != ppm_resp->urcm_conflict_info)
        {
            if (NULL != ppm_resp->urcm_conflict_info->conflicted_items)
            {
                VWS_free(ppm_resp->urcm_conflict_info->conflicted_items);
                ppm_resp->urcm_conflict_info->conflicted_items = NULL;
            }
            VWS_free(ppm_resp->urcm_conflict_info);
            ppm_resp->urcm_conflict_info = NULL;
        }
        if(NULL != ppm_resp->resp_clbk_prms)
        {
            if(NULL != ppm_resp->resp_clbk_prms->request_params)
            {
                VWS_free(ppm_resp->resp_clbk_prms->request_params);
                ppm_resp->resp_clbk_prms->request_params = NULL;
            }
            if(NULL != ppm_resp->resp_clbk_prms->content_identifier)
            {
                VWS_free(ppm_resp->resp_clbk_prms->content_identifier);
                ppm_resp->resp_clbk_prms->content_identifier = NULL;
            }
            VWS_free(ppm_resp->resp_clbk_prms);
            ppm_resp->resp_clbk_prms = NULL;
        }
        VWS_free(ppm_resp);
        ppm_resp= NULL;
        sys_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS VWSS_SP_REF_PPMExecuteRespHandler(void *ppm_params)
{
    SP_REF_PPM_RESPONSE *ppm_resp = (SP_REF_PPM_RESPONSE *)ppm_params;
    SYSTEM_STATUS sys_status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {};
    VWSS_SP_REQUEST_PARAMS *params = NULL;
    BOOLEAN conflict_items_requested = FALSE;
    BOOLEAN conflict_exists = FALSE;

    VWSS_LOG_FN_ENTRY();

    if(NULL != ppm_resp)
    {
        do
        {
            params = ppm_resp->resp_clbk_prms->request_params;

            if (TRUE == (conflict_exists = DoesConflictExist(ppm_resp->status)))
            {
#ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
                if (!SYSTEM_STATUS_IS_OK(VWSS_SP_REF_Conflict_ProcessRequest(ppm_resp)))
                {
                    VWS_JSON_SendHttpResponse(&(params->response_callback), params->user_data, HTTP_STATUS_CODE_500,
                                HTTP_500_ERROR_JSON_RESP, NULL);
                }
                else
                {
                    conflict_items_requested = TRUE;
                }
                break;
#endif /* ENABLE_UNIFIED_CONFLICT_HANDLING */
            }

            if(!SYSTEM_STATUS_IS_OK(sys_status = VWS_JSON_Context_Init(&json_resp)))
            {
                   VWSS_LOG_ERROR(("FrameSuccResp VWS_JSON_Context_Init failed : %x ", sys_status));
                   /* json_resp buffer creation is failed , cant use json_resp buffer.
                                     So, directly using service params callback api to sent response*/
                   VWS_JSON_SendHttpResponse(&(params->response_callback), params->user_data, HTTP_STATUS_CODE_500,
                      HTTP_500_ERROR_JSON_RESP, NULL);
                   break;
            }

            /* Initialise the response */
            json_resp.respCb   = params->response_callback;
            json_resp.userData = params->user_data;

            if (ppm_resp->status == PPM_API_REQUEST_STATUS_ALREADY_BOOKED)
            {
                sys_status = FormPPMErrorJSON(ppm_resp->status, &json_resp);
                break;
            }
#ifndef ENABLE_UNIFIED_CONFLICT_HANDLING
            if (TRUE == conflict_exists)
            {
                VWSS_LOG_ERROR(("Booking failed due to conflict !!!! status [%d]", ppm_resp->status));
                sys_status = FormPPMErrorJSON(ppm_resp->status, &json_resp);
                break;
            }
#endif
            /* TODO : All error cases has to be taken care here */
            if (ppm_resp->status != PPM_API_REQUEST_STATUS_OK)
            {
                VWSS_LOG_ERROR(("PPM Operation failed with PPM status [0x%x]", ppm_resp->status));
                if ( (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_CANCEL) ||
                    (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL) ||
                    ((ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_UPDATE) &&
                        (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_QUEUE_POSITION)) )
                {
                    VWSS_LOG_INFO(("Mapping ppm_resp->status to PPM_API_REQUEST_STATUS_RESOURCE_DOES_NOT_EXIST for this operation. PPM Operation failed with PPM status [0x%x]", ppm_resp->status));
                    ppm_resp->status = PPM_API_REQUEST_STATUS_RESOURCE_DOES_NOT_EXIST;
                    sys_status = FormPPMErrorJSON(ppm_resp->status, &json_resp);
                }
                else
                {
                    sys_status = FormPPMErrorJSON(ppm_resp->status, &json_resp);
                }
                break;
            }

            /* Update operation */
            if ((ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_UPDATE) &&
                ((ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_QUEUE_POSITION)&&
                (ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_BOOKING_PROPERTIES)&&
                (ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMINDER)))
            {
                if (!SYSTEM_STATUS_IS_OK(sys_status = FrameSucessJSONResp(ppm_resp, &json_resp)))
                {
                    if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_UTIL_FormRefErrorJson(&json_resp, sys_status)))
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

            /* Add operation */
            if (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_ADD)
            {
                if ((ppm_resp->extra_info_item != NULL)
                    && (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == ppm_resp->type))
                {
                    if (!SYSTEM_STATUS_IS_OK(sys_status = FrameSucessJSONResp(ppm_resp, &json_resp)))
                    {
                        if (!SYSTEM_STATUS_IS_OK(sys_status = VWS_UTIL_FormRefErrorJson(&json_resp, sys_status)))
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
            }

            if ( (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_CANCEL) ||
                (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL) ||
                (ppm_resp->resp_clbk_prms->operation_type == PPM_API_REQUEST_OPERATION_TYPE_UPDATE) )
            {
                VWS_JSON_SendHttpResponse(&(params->response_callback), params->user_data,HTTP_STATUS_CODE_200, "", NULL);
                break;
            }
        }while (0);

        if (FALSE == conflict_items_requested)
        {
            sys_status = VWSS_SP_REF_FreeREFPPMResponse(ppm_resp);
            VWSS_LOG_INFO(("VWSS_SP_REF_FreeREFPPMResponse status : %x", sys_status));
            if(!SYSTEM_STATUS_IS_OK (sys_status = VWS_JSON_Context_Term(&json_resp)))
            {
                VWSS_LOG_INFO(("VWS_JSON_Context_Term Failed...."));
            }
        }

    }
    return (VWSS_API_STATUS_OK);
}

static BOOLEAN DoesConflictExist(PPM_API_REQUEST_STATUS req_status)
{
    BOOLEAN conflict_exists = FALSE;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("DoesConflictExist !!!! request status [%d]", req_status));
    switch (req_status)
    {
        case PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT:
        case PPM_API_REQUEST_STATUS_DISK_SPACE_CONFLICT_DETECTED:
        case PPM_API_REQUEST_STATUS_TUNER_CONFLICT_DETECTED:
        case PPM_API_REQUEST_STATUS_PVR_CONFLICTS:
            conflict_exists = TRUE;
            break;
        default:
            break;
    }

    return conflict_exists;
}

static SYSTEM_STATUS FrameSucessJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    do
    {
       if(ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES
          &&ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD
          &&ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD
          &&ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND
          &&ppm_resp->resp_clbk_prms->request_type != SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES
          && PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER != ppm_resp->type)
       {
          VWSS_LOG_ERROR(("FrameSucessJSONResp invalid identifier type : %x ",
                                        ppm_resp->type));
           break;
       }

       if ((ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_BOOKING)
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            || (ppm_resp->resp_clbk_prms->request_type ==
            SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING)
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            )
       {
#ifdef ENABLE_SYNC_AND_GO
            status = FrameTranscodeBookingJSONResp(ppm_resp, json_resp);
#endif
       }
       else
       {
            status = FrameBookingJSONResp(ppm_resp, json_resp);
       }
    } while (FALSE);

    VWSS_LOG_INFO(("FrameSucessJSONResp status : %x ", status));
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS FrameTranscodeBookingJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;
    ULONG transcode_id = 0;
    STATUS cu_status = ERROR;
    DPA_JSON_REF_TRANSCODE_PLANNER_INFO dp_request_params = {};

    VWSS_LOG_FN_ENTRY();

    do
    {
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        if(ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_TRANSCODE_RECURRENCE_BOOKING)
        {
            cu_status = CU_GetContentReference((UBYTE *)ppm_resp->extra_info_item,
            CU_GET_REF_TYPE_SIGNUP_ID, (void *)&transcode_id, sizeof(transcode_id));
            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get transcode_id status : %x ",
                                            cu_status));
                break;
            }
            dp_request_params.transcode_id = transcode_id;
            dp_request_params.json_resp = json_resp;
            if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_GetSeriesTranscodeInfo(&dp_request_params)))
            {
                VWSS_LOG_ERROR(("DPA_JSON_REF_GetSeriesTranscodeInfo failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
        {
            cu_status = CU_GetContentReference(ppm_resp->extra_info_item,
                   CU_GET_REF_TYPE_PROGRAM_ID, (void *)&transcode_id, sizeof(transcode_id));

            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get transcode_id status : %x ",
                                                        cu_status));
                break;
            }
            dp_request_params.transcode_id = transcode_id;
            dp_request_params.json_resp = json_resp;

            if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Transcode_Planner_GetInfo(&dp_request_params)))
            {
               VWSS_LOG_ERROR(("FrameTranscodeBookingJSONResp DPA_JSON_REF_Transcode_Planner_GetInfo failed"));
               status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
               break;
            }
            else
            {
                status = VWSS_API_STATUS_OK;
            }
        }
    } while (FALSE);

    VWSS_LOG_INFO(("FrameTranscodeBookingJSONResp status : %x ", status));
    return status;
}
#endif /* ENABLE_SYNC_AND_GO end*/

static SYSTEM_STATUS FrameBookingJSONResp(
                        SP_REF_PPM_RESPONSE *ppm_resp,
                        VWS_JSON_Context_t *json_resp)
{
    UBYTE href[VWS_MAX_URI_LEN] = "";
    UBYTE content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    UBYTE series_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    UBYTE booking_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    DPA_JSON_REF_PLANNER_INFO dp_request_params = {};
    SYSTEM_STATUS status  = VWSS_API_STATUS_ERROR;
    STATUS cu_status = ERROR;
    ULONG prog_id = 0;
    ULONG signup_id= 0;
    USHORT onid = 0, tsid = 0, sid = 0, eid = 0;
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";

    VWSS_LOG_FN_ENTRY();

    do
    {
       if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE ||
          ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES ||
          ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD ||
          ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_SERIES)
       {
           sscanf((char *)ppm_resp->resp_clbk_prms->content_identifier,
                                LINEAR_CONTENT_INSTANCES_DVB_HEX_PATH, &onid, &tsid, &sid, &eid);
           sprintf((char *)content_instance_id, CONTENT_INSTANCES_DVB_DEC_PATH, onid, tsid, sid, eid);
           prog_id = 0;
           dp_request_params.instance_id = content_instance_id;
           dp_request_params.series_identifier = series_identifier;
           dp_request_params.booking_id = booking_identifier;
           VWSS_LOG_INFO(("ProgId[%lu] InstanceID[%s]",prog_id,dp_request_params.instance_id));
       }
       else if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE)
       {
            cu_status = CU_GetContentReference(ppm_resp->extra_info_item,
                   CU_GET_REF_TYPE_SIGNUP_ID, (void *)&signup_id, sizeof(signup_id));
            dp_request_params.signup_handle_id=signup_id;
            prog_id = 0;
            VWSS_LOG_INFO(("SignupId[%lu] ",dp_request_params.signup_handle_id));
       }
       else if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_REMIND_TO_RECORD ||
               ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_REMIND)
       {
            sscanf((char *)ppm_resp->resp_clbk_prms->content_identifier,
                                 LINEAR_CONTENT_INSTANCES_DVB_HEX_PATH, &onid, &tsid, &sid, &eid);
            sprintf((char *)content_instance_id, CONTENT_INSTANCES_DVB_DEC_PATH, onid, tsid, sid, eid);
            prog_id = 0;
            dp_request_params.instance_id = content_instance_id;
            VWSS_LOG_INFO(("ProgId[%lu] InstanceID[%s]",prog_id,dp_request_params.instance_id));
       }
       else
       {
           cu_status = CU_GetContentReference(ppm_resp->extra_info_item,
                   CU_GET_REF_TYPE_PROGRAM_ID, (void *)&prog_id, sizeof(prog_id));

           if (OK != cu_status)
           {
              VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",
                                                    cu_status));
              status = VWSS_CU_ERROR_MAP(cu_status);
              break;
           }
       }
       dp_request_params.prg_id = prog_id;
       dp_request_params.json_resp = json_resp;
       dp_request_params.content_instance_id = content_instance_id;
       dp_request_params.booking_id = booking_identifier;

       VWSS_LOG_INFO(("dp_request_params.content_instance_id:%s content_instance_id:%s", dp_request_params.content_instance_id, content_instance_id));

       /* Start the JSON object formation */
       if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
       {
          VWSS_LOG_ERROR(("FrameSucessJSONResp VWS_JSON_StartObject failed : %x ", status));
          break;
       }

       if ((ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_REMINDER) &&
            (DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentDVRSystemMode()))
       {
           if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Reminder_GetInfo(&dp_request_params)))
           {
               VWSS_LOG_ERROR(("FrameSucessJSONResp DPA_JSON_REF_GetPPSInfo failed"));
               status= VWSS_API_STATUS_DP_ERROR;
               break;
           }
       }
       else
       {
           if (!SYSTEM_STATUS_IS_OK(DPA_JSON_REF_Planner_GetInfo(&dp_request_params)))
           {
               VWSS_LOG_ERROR(("FrameSucessJSONResp DPA_JSON_REF_GetPPSInfo failed"));
               status= VWSS_API_STATUS_DP_ERROR;
               break;
           }
       }

       if(!SYSTEM_STATUS_IS_OK(FormTargetDevices(json_resp)))
       {
          VWSS_LOG_ERROR(("TargetDevices not formed..."));
       }

       if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS)))
       {
          VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed.."));
       }
       else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
       {
          VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
       }
       else
       {
          if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_REMINDER)
          {
              if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)ppm_resp->extra_info_item,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
              {
                  VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
              }

              FORM_REMINDER_ID_URL(href, encoded_str);
              if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
               JSON_FIELD_LINK_SELF, (const char *)href, HTTP_REQ_GET, TRUE)))
              {
                  VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
              }
              memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

              if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)dp_request_params.content_instance_id,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
              {
                  VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
              }
              FORM_CONTENT_INSTANCE_ID_URL((const char *)href,encoded_str);
              if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
               JSON_FIELD_LINK_EVT_REMINDER,(const char *)href, HTTP_REQ_GET, TRUE)))
              {
                  VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
              }
          }
          else if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_POST_RECURRENCE ||
                    ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_POST_TBR_RECURRENCE)
          {
              if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)ppm_resp->extra_info_item,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
              {
                   FORM_BOOKING_ID_URL(href, encoded_str);
                   if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
                       REF_FIELD_SEASONBOOKING, (const char *)href, HTTP_REQ_GET, FALSE)))
                   {
                       VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
                   }
              }
              else
              {
                  VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
              }
          }
          else if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_RECORD_TO_SERIES)
          {
              if(SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)dp_request_params.series_identifier,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
              {
                   FORM_BOOKING_ID_URL(href, encoded_str);
                   if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
                       REF_FIELD_SEASONBOOKING, (const char *)href, HTTP_REQ_GET, FALSE)))
                   {
                       VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
                   }
              }
              else
              {
                  VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
              }
          }
          else
          {
              if (ppm_resp->resp_clbk_prms->request_type == SP_PPM_REF_REQ_TYPE_UPDATE_SERIES_TO_RECORD)
              {
                  if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)dp_request_params.booking_id,
                     MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
                  {
                      VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
                  }
              }
              else
              {
                  if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)ppm_resp->extra_info_item,
                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
                  {
                      VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
                  }
              }

              FORM_BOOKING_ID_URL(href, encoded_str);
              if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(json_resp,
               REF_FIELD_EVENTBOOKING, (const char *)href, HTTP_REQ_GET, TRUE)))
              {
                  VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
              }
              memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

              if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)dp_request_params.content_instance_id,
                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)))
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
       }

       if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
       {
           VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
       }

       if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
       {
           VWSS_LOG_ERROR(("VWS_JSON_EndObject failed : %x ", status));
       }
    } while (FALSE);

    VWSS_LOG_INFO(("FrameSucessJSONResp status : %x ", status));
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
         if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,REF_FIELD_TARGETDEVICES)))
         {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
         }
         if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
         {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray."));
         }
         /* TODO: need to populate array to target devices */
         if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,(const char *)device_id)))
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

static SYSTEM_STATUS FormPPMErrorJSON(PPM_API_REQUEST_STATUS ppm_status,
       VWS_JSON_Context_t *json_resp)
{
    VWS_REF_ERROR_INFO err_info = {0};
    UBYTE error_id[MAX_ERROR_ID_LENGTH] = HTTP_403_ERROR_ID_INTERNAL_SERVER_ERROR;
    UBYTE error_text[MAX_ERROR_TEXT_LENGTH] = HTTP_403_ERROR_TEXT_INTERNAL_SERVER_ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    char *err_msg = NULL;

    switch(ppm_status)
    {
        case PPM_API_REQUEST_STATUS_SERVICE_UNAVAILABLE:
        case PPM_API_REQUEST_STATUS_NO_SERVICE_SUBSCRIPTION:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_NOT_SUBSCRIBED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_NOT_SUBSCRIBED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_NO_PVR_SUBSCRIPTION:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_PVR_NOT_SUBSCRIBED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_PVR_NOT_SUBSCRIBED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_CHANNEL_NOT_AUTHORIZED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_CHANNEL_NOT_AUTHORIZED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_CHANNEL_NOT_AUTHORIZED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_RECORDING_NOT_AUTHORIZED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_RECORDING_NOT_AUTHORIZED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_RECORDING_NOT_AUTHORIZED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_BOOKING_NOT_AUTHORIZED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_BOOKING_NOT_AUTHORIZED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_BOOKING_NOT_AUTHORIZED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_ALREADY_BOOKED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_RESOURCE_ALREADY_EXIST);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_RESOURCE_ALREADY_EXIST);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_INVALID_REQUEST_PARAMETER:
        case PPM_API_REQUEST_STATUS_OBJECT_ID_DOES_NOT_EXIST:
        case PPM_API_REQUEST_STATUS_BAD_REQUEST:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_400_ERROR_ID_BAD_REQUEST);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_400_ERROR_TEXT_BAD_REQUEST);
            json_resp->http_status = HTTP_STATUS_CODE_400;
        break;

        case PPM_API_REQUEST_STATUS_RESOURCE_DOES_NOT_EXIST:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_404_ERROR_TEXT_RESOURCE_NOT_FOUND);
            json_resp->http_status = HTTP_STATUS_CODE_404;
        break;

        case PPM_API_REQUEST_STATUS_INVALID_CONTENT:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_CONTENT_NOT_AVAILABLE);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_CONTENT_NOT_AVAILABLE);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_COMMUNICATION_ERROR:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_500_ERROR_ID_NETWORK_TYPE_ERROR);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_500_ERROR_TEXT_NETWORK_TYPE_ERROR);
            json_resp->http_status = HTTP_STATUS_CODE_500;
        break;

        case PPM_API_REQUEST_STATUS_NOT_AUTHORIZED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_401_ERROR_ID_NOT_ENTITLED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_401_ERROR_TEXT_NOT_ENTITLED);
            json_resp->http_status = HTTP_STATUS_CODE_401;
            break;

        case PPM_API_REQUEST_STATUS_FORBIDDEN:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_OPERATION_NOT_SUPPORTED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_OPERATION_NOT_SUPPORTED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_METADATA_MISSING:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_METADATA_MISSING);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_METADATA_MISSING);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_MAXIMUM_BOOKINGS:
        case PPM_API_REQUEST_STATUS_MAXIMUM_COLLECTION_BOOKINGS:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_MAX_BOOKINGS_REACHED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_MAX_BOOKINGS_REACHED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT:
        case PPM_API_REQUEST_STATUS_DISK_SPACE_CONFLICT_DETECTED:
        case PPM_API_REQUEST_STATUS_TUNER_CONFLICT_DETECTED:
        case PPM_API_REQUEST_STATUS_PVR_CONFLICTS:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_409_ERROR_ID_CONFLICT_DETECTED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_409_ERROR_TEXT_CONFLICT_DETECTED);
            json_resp->http_status = HTTP_STATUS_CODE_409;
        break;

        case PPM_API_REQUEST_STATUS_SYSTEM_TIME_NOT_AVAILABLE:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_TIME_NOT_AVAILABLE);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_TIME_NOT_AVAILABLE);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_PVR_NOT_READY:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_SYSTEM_NOT_READY);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_SYSTEM_NOT_READY);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_CARD_NOT_PRESENT:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_CARD_NOT_INSERTED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_CARD_NOT_INSERTED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_CARD_NOT_PAIRED:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_403_ERROR_ID_CARD_NOT_PAIRED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_403_ERROR_TEXT_CARD_NOT_PAIRED);
            json_resp->http_status = HTTP_STATUS_CODE_403;
        break;

        case PPM_API_REQUEST_STATUS_NOT_IMPLEMENTED:
        case PPM_API_REQUEST_STATUS_INVALID_HEADER:
        case PPM_API_REQUEST_STATUS_END:
        case PPM_API_REQUEST_STATUS_INTERNAL_SERVER_ERROR:
        case PPM_API_REQUEST_STATUS_SESSION_PROVIDER_BUSY:
        case PPM_API_REQUEST_STATUS_PRIVACY_CHECK_FAILED:
        case PPM_API_REQUEST_STATUS_TRANSACTION_TIMEOUT:
        case PPM_API_REQUEST_STATUS_MAXIMUM_SESSIONS:
        case PPM_API_REQUEST_STATUS_NOT_OK:
            strcpy_s((char *)error_id, MAX_ERROR_ID_LENGTH, HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR);
            json_resp->http_status = HTTP_STATUS_CODE_500;
        break;
        /* to avoid compiler warning */
        case PPM_API_REQUEST_STATUS_OK:
        default:
        break;
    }

    /* As of now length hard coded for 1, needs to be enhanced once spec has multiple errors */
    err_info.err_msg_len = 1;
    err_info.err_id = (char *)error_id;
    err_msg = (char *)error_text;
    err_info.err_msg = &err_msg;

    ret_status = VWS_Format_REF_Error_To_JSON(json_resp, &err_info);

    return ret_status;
}
