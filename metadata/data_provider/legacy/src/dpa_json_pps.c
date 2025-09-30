/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name     : DP PPS query
*  File Name                  : dpa_json_pps.c
*  Author                      : Sourav Dutta
*  Originated                 : 12-Jan-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for planner
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* PCDB Includes*/
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"
#include "type.h"
#include "apitype.h"
#include "apisienq.h"
#include "locator.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiprov.h"
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "service_common.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "apiofs.h"
#include "client_cfg.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "purchase.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
/* Inter module includes */

#include "lpsapi_manrec.h"
#include "dp_log.h"
#include "dp_api.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "vws_json.h"
#include "dpa_json_util.h"
#include "dpa_json_pps.h"
#include "dpa_json_pps_internal.h"
#include "vws_mem.h"

/* MSP Headers */
/* This is defined to remove redefinition error */
#ifndef BASICTYPES_H
#define BASICTYPES_H
#endif
#include "msptypes.h"

static RECORD_REASON_ERROR_TEXT rec_err[PPS_MAX_RECORD_ERROR_REASON] = RECORD_ERROR_REASON_TEXT_TABLE;
/*******************************Static functions Declarations*********************************/
static XSTATUS DP_PPS_PCDBNotifyUpdateCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_NOTIFY_EVENT event,
                                        PCDB_CLIENT_USER_DATA user_data);
static XSTATUS DP_PPS_PCDBSearchStatusCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_SEARCH_STATUS search_status,
                                        XULONG num_results,
                                        PCDB_CLIENT_USER_DATA user_data);
static XSTATUS DP_PPS_PCDBStopSearchCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_SEARCH_STATUS search_status,
                                        PCDB_CLIENT_USER_DATA user_data);
static XSTATUS DP_PPS_PCDBDbStatus(PCDB_DB_STATUS db_status);
static XSTATUS DP_PPS_PCDBBatchUpdateCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_UPDATE_SEQ_NO update_seq_no);
static void DP_PPS_Sessions_Reset(void);
static void* DP_PPS_Session_Create(PCDB_SESSION_TYPE session_type);
static void GetCommonPropForCatalogItemBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);
static void GetStartTimeDurationForCatalogItemBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        PCDB_BOOKING_TYPE booking_type,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);

static void GetChannelInfoBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);
static void GetKeepFlagAndSizeOnDiskBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        PCDB_BOOKING_TYPE booking_type,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);
static void GetViewedObjBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        PCDB_BOOKING_TYPE booking_type,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);
static void GetFailedReasonBasedOnProgID(
                                        XPROGRAM_ID prog_id,
                                        DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                        PCDB_SESSION_HANDLE session_handle);

/***************************************************************************************/

PCDB_CLIENT dp_pcdb_client = {
                                    DP_PPS_PCDB_CLIENT_NAME,
                                    DP_PPS_MAX_PCDB_SEARCH_SESSIONS,
                                    DP_PPS_MAX_PCDB_UPDATE_SESSIONS,
                                    DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS,
                                    DP_PPS_PCDBNotifyUpdateCB,
                                    DP_PPS_PCDBSearchStatusCB,
                                    DP_PPS_PCDBStopSearchCB,
                                    NULL,
                                    DP_PPS_PCDBDbStatus,
                                    DP_PPS_PCDBBatchUpdateCB
                             };

PCDB_CLIENT_HANDLE dp_pcdb_client_handle = PCDB_INVALID_CLIENT_HANDLE;

DP_PPS_SESSION_INFO dp_pps_session_info;

static DP_PPS_BOX_MODE box_mode = DP_PPS_BOX_MODE_UNDEF;


SYSTEM_STATUS DPA_JSON_PPS_Init(void)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    XSTATUS             xstatus = XSTATUS_OK;

    DP_DECLARE_FUNCTION("DPA_JSON_PPS_Init");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("client info for PCDB [client %s no of search ssn 0x%x no of update ssn 0x%x no of retrieve ssn 0x%x]",
                    dp_pcdb_client.client_name,
                    dp_pcdb_client.max_sessions,
                    dp_pcdb_client.max_update_sessions,
                    dp_pcdb_client.max_retrieve_sessions));

    if(dp_pcdb_client_handle != PCDB_INVALID_CLIENT_HANDLE)
    {
        status = DP_API_STATUS_ALREADY_EXIST;
        DP_LOG_ERROR(("PPS init failed, it is already initialized"));
    }
    else
    {
        DP_PPS_Sessions_Reset();

        /* Register DP with PCDB*/
        if((xstatus = PCDB_RegisterClient(&dp_pcdb_client, &dp_pcdb_client_handle)) != XSTATUS_OK)
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DP_LOG_ERROR(("PCDB_RegisterClient failed : xstatus[%d]", xstatus));
        }
    }

    if(status == DP_API_STATUS_OK)
    {
        DP_LOG_INFO1(("PPS Init success : client handle[0x%x] ", dp_pcdb_client_handle));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPA_JSON_PPS_Term(void)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    XSTATUS         xstatus = XSTATUS_OK;

    DP_DECLARE_FUNCTION("DPA_JSON_PPS_Term");
    DP_LOG_FN_ENTRY();

    /*PCDB_UnRegisterClient will release the sessions*/
    if((xstatus = PCDB_UnRegisterClient(dp_pcdb_client_handle)) != XSTATUS_OK )
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DP_LOG_ERROR(("PCDB_UnRegisterClient failed : xstatus[%d]", xstatus));
    }
    else
    {
        dp_pcdb_client_handle = PCDB_INVALID_CLIENT_HANDLE;
        DP_PPS_Sessions_Reset();
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name  : DPA_JSON_PPSGetList()
* Description       :  Gets the PPS list as a JSON response
* Returns            : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_PPSGetList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS               status = DP_API_STATUS_OK;
    PCDB_SESSION_TYPE           session_type = PCDB_SESSION_TYPE_SEARCH;
    DP_PPS_SEARCH_SESSION_INFO  *search_ssn_info = NULL;
    char                        sub_error_code[DP_PPS_MAX_ERROR_CODE_LENGTH] = {0};

    DP_DECLARE_FUNCTION("DPA_JSON_PPSGetList");
    DP_LOG_FN_ENTRY();

    do
    {
        /*request param validation*/
        if( !(request_params) ||
            !(request_params->path)||
            !(request_params->response_callback) ||
            !(request_params->user_data))
        {
            DP_LOG_ERROR(("invalid request params"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        /*create search session*/
        if((search_ssn_info = (DP_PPS_SEARCH_SESSION_INFO *) DP_PPS_Session_Create(session_type)) == NULL)
        {
            DP_LOG_ERROR(("search session creation failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        /*parse and execute planner get request*/
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = ParseAndExecutePPSGetReq(request_params,search_ssn_info->search_session_handle)))
            {
                DP_LOG_ERROR(("ParseAndExecutePPSGetReq failed"));
            }
        }

        /*create error response, release ssn when status not OK*/
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            if(search_ssn_info != NULL)
            {
                if(search_ssn_info->search_session_handle!= PCDB_INVALID_SESSION_HANDLE)
                {
                    DP_LOG_INFO1(("releasing search ssn handle [0x%x]", search_ssn_info->search_session_handle));
                    DP_PPS_Session_Release(search_ssn_info->search_session_handle);
                    search_ssn_info = NULL;
                }
            }
            if(SYSTEM_STATUS_IS_OK(status = DP_PPS_ComposeJsonError(request_params, status, sub_error_code)))
            {
                DP_LOG_INFO1(("releasing request params after json error"));
                VWS_free(request_params);
            }
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_PPS_GetLocatedProgramInfo(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    PCDB_SESSION_TYPE               session_type = PCDB_SESSION_TYPE_RETRIEVE;
    DP_PPS_RETRIEVE_SESSION_INFO    *retrieve_session_info = NULL;

    DP_DECLARE_FUNCTION("DP_PPS_GetLocatedProgramInfo");
    DP_LOG_FN_ENTRY();

    do
    {
        if(catalog_item == NULL)
        {
            DP_LOG_ERROR(("invalid parameter"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        /*create retrieve session*/
        if((retrieve_session_info = (DP_PPS_RETRIEVE_SESSION_INFO *) DP_PPS_Session_Create(session_type)) == NULL)
        {
            DP_LOG_ERROR(("retrieve session creation failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
        /*fill catalog item structure based on prog id*/
        if((status = GetLocatedCatalogItemInfo(prog_id,catalog_item,retrieve_session_info->retrieve_session_handle)) != DP_API_STATUS_OK)
        {
            DP_LOG_ERROR(("GetLocatedCatalogItemInfo failed status [0x%x]", status));
            break;
        }

    }while(0);

    if(retrieve_session_info != NULL)
    {
        if(retrieve_session_info->retrieve_session_handle != PCDB_INVALID_SESSION_HANDLE)
        {
            DP_LOG_INFO1(("releasing retrieve ssn handle [0x%x]", retrieve_session_info->retrieve_session_handle));
            DP_PPS_Session_Release(retrieve_session_info->retrieve_session_handle);
            retrieve_session_info = NULL;
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS GetLocatedCatalogItemInfo(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    XSTATUS                         xstatus = XSTATUS_OK;
    XULONG                          booking_type = PCDB_BOOK_TYPE_UNDEF;
    PCDB_RECORD_STATUS              rec_status = E_PCDB_RECORD_STATUS_ILLEGAL;
    PCDB_DOWNLOAD_STATUS            downld_status = E_PCDB_DOWNLOAD_STATUS_ILLEGAL;
    PCDB_REMINDER_STATUS            reminder_status = E_PCDB_REMINDER_STATUS_ILLEGAL;
    PCDB_BOOKING_SOURCE             booking_source = PCDB_BOOKING_SOURCE_UNDEF;
    PCDB_BASE_BOOKING_TYPE          base_booking_type = PCDB_BASE_BOOKING_TYPE_UNDEF;
    XULONG                          series_id = 0;
    XULONG                          frequency = 0;
    LOCATOR                         locator = {0};
    MEDIA_SESSION_STATE             msp_session_state = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_SUSPEND_REASON    suspend_reason = E_SUSPEND_REASON_UNKNOWN;


    DP_DECLARE_FUNCTION("GetLocatedCatalogItemInfo");
    DP_LOG_FN_ENTRY();

    do
    {
        /*start Retrive data*/
        if((xstatus = PCDB_StartRetriveResultForProgId(session_handle, prog_id, PCDB_CALLBACK_TYPE_CLIENT_CONTEX)) != XSTATUS_OK)
        {
            DP_LOG_ERROR(("PCDB_StartRetriveResultForProgId failed xstatus[0x%x]", xstatus));
            /*Apart from event not found all other errors are internal to server*/
            status = ((xstatus == XSTATUS_PCDB_EVENT_NOT_FOUND)?DP_API_STATUS_NO_DATA:DP_API_STATUS_INTERNAL_SERVER_ERROR);
            break;
        }

        /*reset catalog item structure*/
        memset(catalog_item->type,0,sizeof(catalog_item->type));
        memset(catalog_item->state,0,sizeof(catalog_item->state));
        memset((char*)catalog_item->series_id,0,sizeof(catalog_item->series_id));
        memset((char*)catalog_item->recurrence,0,sizeof(catalog_item->recurrence)); /*applicable for linear series, TBR series*/
        memset((char*)catalog_item->error,0,sizeof(catalog_item->error)); /*applicable for linear series, TBR series, PDL series*/
        catalog_item->playable = FALSE;  /*applicable only for PDL, othercases should be ignored*/
        catalog_item->event_type = DP_PVR_BOOKING_TYPE_UNDEF;
        catalog_item->booking_strategy = DP_PVR_BOOKING_STRATEGY_UNDEF;
        catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_UNDEF;
        catalog_item->content.genre = 0;
        catalog_item->content.sub_genre = 0;

        /*Start getting the properties*/

        /*type - E_PCDB_PROP_BOOKING_TYPE*/
        PCDB_GetPropLong(session_handle,
                         prog_id,
                         E_PCDB_PROP_BOOKING_TYPE,
                         &booking_type);

        GetCommonPropForCatalogItemBasedOnProgID(prog_id,catalog_item,session_handle);
        GetStartTimeDurationForCatalogItemBasedOnProgID(prog_id,booking_type,catalog_item,session_handle);
        PCDB_GetPropChar(session_handle,
            prog_id,
            E_PCDB_PROP_GENRE,
            (XUCHAR*)&catalog_item->content.genre);
        PCDB_GetPropChar(session_handle,
            prog_id,
            E_PCDB_PROP_SUBGENRE,
            (XUCHAR*)&catalog_item->content.sub_genre);
        switch(booking_type)
        {
            case PCDB_BOOK_TYPE_REMINDER:
                snprintf((char*)catalog_item->type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_TYPE_REMINDER);
                snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_NONE);
                catalog_item->event_type = DP_PVR_BOOKING_TYPE_REMIND;
                catalog_item->booking_strategy = DP_PVR_BOOKING_STRATEGY_SCHEDULE;
                catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_SINGLE;

                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_REMINDER_STATUS,
                                 (XULONG *)&reminder_status);

                switch(reminder_status)
                {
                    case E_PCDB_REMINDER_STATUS_TO_REMIND:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_ACTIVE);
                        break;

                    case E_PCDB_REMINDER_STATUS_REMINDED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_EXPIRED);
                        break;

                    case E_PCDB_REMINDER_STATUS_FAILED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_FAILED);
                        break;

                    default:
                        break;
                }
                break;
             case PCDB_BOOK_TYPE_RECORDING:
                /* remote booking, TBR, series, individual recording all are type recording. push is not considered*/
                catalog_item->event_type = DP_PVR_BOOKING_TYPE_RECORD;
                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_BASE_BOOKING_TYPE,
                                 (XULONG *)&base_booking_type);

                if(base_booking_type == PCDB_BASE_BOOKING_TYPE_TIMER)
                {
                    catalog_item->booking_strategy = DP_PVR_BOOKING_STRATEGY_TIME;
                }
                else
                {
                    catalog_item->booking_strategy = DP_PVR_BOOKING_STRATEGY_SCHEDULE;
                }

                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_BOOKING_SOURCE,
                                 (XULONG *)&booking_source);
                if((booking_source == PCDB_BOOKING_SOURCE_SERIES_SIGNUP) || (booking_source == PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP))
                {
                    snprintf((char*)catalog_item->type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_TYPE_RECURRENCE);
                    catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_MULTIPLE;
                }
                else if(booking_source == PCDB_BOOKING_SOURCE_PUSH_SIGNUP)
                {
                    snprintf((char*)catalog_item->type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_TYPE_PUSH);
                    catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_SINGLE;
                }
                else
                {
                    snprintf((char*)catalog_item->type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_TYPE_RECORDING);
                    catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_SINGLE;
                }

                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_RECORD_STATUS,
                                 (XULONG *)&rec_status);
                switch(rec_status)
                {
                    case E_PCDB_RECORD_STATUS_TO_RECORD:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_BOOKED);
                        break;

                    case E_PCDB_RECORD_STATUS_STARTING_RECORD:
                    case E_PCDB_RECORD_STATUS_RECORDING:
                    case E_PCDB_RECORD_STATUS_ENDING_RECORD:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_RECORDING);
                        break;

                    case E_PCDB_RECORD_STATUS_ENDED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_RECORDED);
                        break;

                    case E_PCDB_RECORD_STATUS_SUSPENDED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_SUSPENDED);
                        break;

                    case E_PCDB_RECORD_STATUS_FAILED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_FAILED);
                        GetFailedReasonBasedOnProgID(prog_id,catalog_item,session_handle);
                        break;

                    default:
                        break;
                }
                break;

            case PCDB_BOOK_TYPE_DOWNLOAD:
                /* If group ID is set type and recurrence can be extended for series PDL*/
                snprintf((char*)catalog_item->type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_TYPE_PDL);
                snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_NONE);
                catalog_item->event_type = DP_PVR_BOOKING_TYPE_DOWNLOAD;
                catalog_item->booking_strategy = DP_PVR_BOOKING_STRATEGY_ONDEMAND;
                catalog_item->booking_recurrence = DP_PVR_BOOKING_RECURRANCE_SINGLE;

                /*enough content for PDL playback*/
                PCDB_GetPropBool(session_handle,
                         prog_id,
                         E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED,
                         (XBOOL *)&catalog_item->playable);

                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
                                 (XULONG *)&downld_status);
                PCDB_GetPropLong(session_handle,
                                 prog_id,
                                 E_PCDB_PROP_PDL_SESSION_STATE,
                                 (XULONG *)&msp_session_state);

                if(msp_session_state == E_SESSION_STATE_QUEUED)
                {
                    downld_status = E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD;
                }

                /*suspended assets validation with suspend reason */
                if(msp_session_state == E_SESSION_STATE_SUSPENDED)
                {
                    PCDB_GetPropLong(session_handle,
                                     prog_id,
                                     E_PCDB_PROP_PDL_SUSPENSION_REASON,
                                     (XULONG *)&suspend_reason);

                    if(suspend_reason == E_SUSPEND_REASON_STOPPED_BY_USER)
                    {
                        downld_status = E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD;
                    }
                    else
                    {
                        downld_status = E_PCDB_DOWNLOAD_STATUS_SUSPENDED;
                    }
                }

                switch(downld_status)
                {
                    case E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_BOOKED);
                        break;

                    case E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD:
                    case E_PCDB_DOWNLOAD_STATUS_DOWNLOADING:
                    case E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_DOWNLOADING);
                        break;

                    case E_PCDB_DOWNLOAD_STATUS_ENDED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_DOWNLOADED);
                        break;

                    case E_PCDB_DOWNLOAD_STATUS_SUSPENDED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_SUSPENDED);
                        break;

                    case E_PCDB_DOWNLOAD_STATUS_FAILED:
                        snprintf((char*)catalog_item->state,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_STATE_FAILED);
                        snprintf((char*)catalog_item->error,DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH,"%s",PPS_PDL_ERROR_DEFAULT_REASON);
                        break;

                    default:
                        break;
                }
                break;

            default:
                break;
        }

        if((booking_type == PCDB_BOOK_TYPE_REMINDER) || (booking_type == PCDB_BOOK_TYPE_RECORDING))
        {
            /*locator is applicable for recording and reminder*/
            GetChannelInfoBasedOnProgID(prog_id,catalog_item,session_handle);
            /*series ID - E_PCDB_PROP_SERIES_ID, if group ID is set it can be extended for series PDL*/
            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_SERIES_ID,
                             (XULONG *)&series_id);
            if(series_id != 0)
            {
                snprintf((char*)catalog_item->series_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,"%lu", series_id);
            }
        }

        if(booking_type == PCDB_BOOK_TYPE_RECORDING)
        {
            if(booking_source == PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP)
            {
                locator.loc.xtv_prog_id = prog_id;
                if(XSTATUS_OK != ENGAPIXtvEimGetManualRecordFrequency(&locator, &frequency))
                {
                    DP_LOG_ERROR(("GetLocatedCatalogItemInfo ENGAPIXtvEimGetManualRecordFrequency failed to get requency"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else
                {
                    switch(frequency)
                    {
                        case MANUAL_RECORD_FREQUENCY_ONCE:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_ONCE);
                        break;
                        case MANUAL_RECORD_FREQUENCY_WEEKLY:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_WEEKLY);
                        break;
                        case MANUAL_RECORD_FREQUENCY_MONDAY_TO_FRIDAY:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_WEEKDAY);
                        break;
                        case MANUAL_RECORD_FREQUENCY_DAILY:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_DAILY);
                        break;
                        case MANUAL_RECORD_FREQUENCY_WEEKEND:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_WEEKEND);
                        break;
                        default:
                        snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_NONE);
                        break;
                    }
                }
            }
            else if(booking_source == PCDB_BOOKING_SOURCE_SERIES_SIGNUP)
            {
                snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_SERIES);
            }
            else
            {
                snprintf((char*)catalog_item->recurrence,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s",DP_PPS_CONTENT_RECURRENCE_NONE);
            }
         }

        GetKeepFlagAndSizeOnDiskBasedOnProgID(prog_id,booking_type,catalog_item,session_handle);

        GetViewedObjBasedOnProgID(prog_id,booking_type,catalog_item,session_handle);

        DP_LOG_INFO1(("uri[%s] type[%s] state[%s] channel id[%s] scheduleInstance[%s]",
                       catalog_item->uri,
                       catalog_item->type,
                       catalog_item->state,
                       catalog_item->channel_id,
                       catalog_item->scheduleInstance));
        DP_LOG_INFO1(("create time[%lu] book ST[%lu] book duration[%lu] real ST[%lu] real duration[%lu]",
                       catalog_item->time_created,
                       catalog_item->booking_start_time,
                       catalog_item->booking_duration,
                       catalog_item->start_time,
                       catalog_item->duration));
        DP_LOG_INFO1(("series id[%s] recurrence[%s] keep[%d] booking type[%s] size on disk[%lu] playable[%d]",
                       catalog_item->series_id,
                       catalog_item->recurrence,
                       catalog_item->keep,
                       catalog_item->booking_type,
                       catalog_item->size_on_disk,
                       catalog_item->playable));
        DP_LOG_INFO1(("last viewed position[%lu] rating [%lu]",
                       catalog_item->last_viewed_position,
                       catalog_item->content.rating));

        if((xstatus = PCDB_StopRetriveResultForProgId(session_handle,prog_id,PCDB_CALLBACK_TYPE_CLIENT_CONTEX)) != XSTATUS_OK)
        {
            DP_LOG_ERROR(("PCDB_StopRetriveResultForProgId failed xstatus[0x%x]", xstatus));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }
    }while(0);

    DP_LOG_FN_EXIT(status);
    return status;
}


/*Gives common properties for catalog items of located prog*/
static void GetCommonPropForCatalogItemBasedOnProgID(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    PCDB_STRING_DATA        string_data = {0,{{0}}};
    PCDB_BASE_BOOKING_TYPE  base_booking_type = PCDB_BASE_BOOKING_TYPE_UNDEF;

    memset(catalog_item->uri,0,sizeof(catalog_item->uri));
    memset((char*)catalog_item->title,0,sizeof(catalog_item->title));
    memset((char*)catalog_item->booking_type,0,sizeof(catalog_item->booking_type));
    catalog_item->time_created = 0;
    catalog_item->content.rating = 0;

    /*PCDB does not have property to get last modified time*/
    catalog_item->time_lastmodified = 0;

    /*uri - /pps/prog id*/
    snprintf((char*)catalog_item->uri,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,"/%s/%lu", DP_PPS_COMP_NAME, prog_id);

    /*created time - E_PCDB_PROP_BOOKING_TIME*/
    PCDB_GetPropLong(session_handle,
                     prog_id,
                     E_PCDB_PROP_BOOKING_TIME,
                     &catalog_item->time_created);

    /*title -E_PCDB_PROP_EVENT_NAME*/
    string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    string_data.string.plain_string.pString = (XUCHAR *)catalog_item->title;
    string_data.string.plain_string.string_len = (XULONG)DP_PVR_CATALOG_OBJ_MAX_LENGTH;

    PCDB_GetPropString(session_handle,
                       prog_id,
                       E_PCDB_PROP_EVENT_NAME,
                       &string_data);

    /*synopsis -E_PCDB_PROP_EXT_EVENT_DESCR*/
    string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    string_data.string.plain_string.pString = (XUCHAR *)catalog_item->content.synopsis;
    string_data.string.plain_string.string_len = (XULONG)DP_PVR_CATALOG_OBJ_MAX_SYNOPSIS_LENGTH;

    PCDB_GetPropString(session_handle,
                       prog_id,
                       E_PCDB_PROP_EXT_EVENT_DESCR,
                       &string_data);

    PCDB_GetPropShort(session_handle,
                      prog_id,
                      E_PCDB_PROP_RATING,
                      (XUSHORT *)&catalog_item->content.rating);

    PCDB_GetPropLong(session_handle,
                     prog_id,
                     E_PCDB_PROP_BASE_BOOKING_TYPE,
                     (XULONG *)&base_booking_type);

    if(base_booking_type == PCDB_BASE_BOOKING_TYPE_TIMER)
    {
        snprintf((char*)catalog_item->booking_type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s", DP_PPS_CONTENT_BOOKING_TYPE_TIME);
    }
    else
    {
        snprintf((char*)catalog_item->booking_type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%s", DP_PPS_CONTENT_BOOKING_TYPE_EVENT);
    }
}

/*Gives start time and duration for catalog items of located prog*/
static void GetStartTimeDurationForCatalogItemBasedOnProgID(XPROGRAM_ID prog_id, PCDB_BOOKING_TYPE booking_type, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    XSTATUS                         xstatus = XSTATUS_OK;
    PCDB_RECORD_STATUS              rec_status = E_PCDB_RECORD_STATUS_ILLEGAL;
    PCDB_DOWNLOAD_STATUS            downld_status = E_PCDB_DOWNLOAD_STATUS_ILLEGAL;

    /*reset start time and duration*/
    catalog_item->start_time = 0;           /*not applicable for PDlL*/
    catalog_item->booking_start_time =0;    /*not applicable for PDL*/
    catalog_item->duration = 0;             /*not applicable for reminder*/
    catalog_item->booking_duration =0;      /*not applicable for PDL and reminder*/

    switch(booking_type)
    {
        case PCDB_BOOK_TYPE_REMINDER:
            /*for reminder schedule start time only valid, duration not required*/
            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_START_TIME,
                             (XULONG *)&catalog_item->booking_start_time);
            catalog_item->start_time = catalog_item->booking_start_time;
            break;

        case PCDB_BOOK_TYPE_RECORDING:
            /* remote booking, TBR, series, individual recording all are type recording. push is not considered*/
            /*get schedule start time and duration*/
            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_START_TIME,
                             (XULONG *)&catalog_item->booking_start_time);
            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_DURATION,
                             (XULONG *)&catalog_item->booking_duration);

            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_RECORD_STATUS,
                             (XULONG *)&rec_status);
            switch(rec_status)
            {
                case E_PCDB_RECORD_STATUS_TO_RECORD:
                    /*for booked event schedule start time and duration only available*/
                    catalog_item->start_time = catalog_item->booking_start_time;
                    catalog_item->duration = catalog_item->booking_duration;
                    break;

                case E_PCDB_RECORD_STATUS_STARTING_RECORD:
                case E_PCDB_RECORD_STATUS_RECORDING:
                case E_PCDB_RECORD_STATUS_ENDING_RECORD:
                case E_PCDB_RECORD_STATUS_SUSPENDED:
                    /*for recording/suspended state real start time and schedule duration available*/
                    xstatus = PCDB_GetPropLong(session_handle,
                                               prog_id,
                                               E_PCDB_PROP_RECORDED_START_TIME,
                                               (XULONG *)&catalog_item->start_time);
                    if(xstatus != XSTATUS_OK)
                    {
                        catalog_item->start_time = catalog_item->booking_start_time;
                    }
                    catalog_item->duration = catalog_item->booking_duration;
                    break;

                case E_PCDB_RECORD_STATUS_ENDED:
                case E_PCDB_RECORD_STATUS_FAILED:
                    /*for recorded/failed state real start time and duration available*/
                    xstatus = PCDB_GetPropLong(session_handle,
                                               prog_id,
                                               E_PCDB_PROP_RECORDED_START_TIME,
                                               (XULONG *)&catalog_item->start_time);
                    if(xstatus != XSTATUS_OK)
                    {
                        catalog_item->start_time = catalog_item->booking_start_time;
                    }
                    xstatus = PCDB_GetPropLong(session_handle,
                                               prog_id,
                                               E_PCDB_PROP_DURATION_REAL,
                                               (XULONG *)&catalog_item->duration);
                    if(xstatus != XSTATUS_OK)
                    {
                        catalog_item->duration = catalog_item->booking_duration;
                    }
                    break;

                    default:
                        break;
            }
            break;
         case PCDB_BOOK_TYPE_DOWNLOAD:
            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
                             (XULONG *)&downld_status);
            switch(downld_status)
            {
                case E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_DOWNLOADING:
                case E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_SUSPENDED:
                    PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_DURATION,
                             (XULONG *)&catalog_item->duration);
                    break;

                case E_PCDB_DOWNLOAD_STATUS_ENDED:
                case E_PCDB_DOWNLOAD_STATUS_FAILED:
                    PCDB_GetPropLong(session_handle,
                                     prog_id,
                                     E_PCDB_PROP_DURATION_REAL,
                                     (XULONG *)&catalog_item->duration);
                    break;

                default:
                    break;
            }
            break;

         default:
            break;
    }

}
/*Gives locator of located prog*/
static void GetChannelInfoBasedOnProgID(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    PCDB_STRING_DATA    string_data = {0,{{0}}};
    XSTATUS             xstatus = XSTATUS_OK;
    UBYTE               event_locator[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    USHORT              o_n_id = 0;
    USHORT              ts_id = 0;
    USHORT              s_id = 0;
    USHORT              event_id = 0;
    XULONG              service_type = 0;

    DP_DECLARE_FUNCTION("GetChannelInfoBasedOnProgID");
    DP_LOG_FN_ENTRY();

    memset((char*)catalog_item->channel_id,0,sizeof(catalog_item->channel_id));
    memset((char*)catalog_item->scheduleInstance,0,sizeof(catalog_item->scheduleInstance));
    memset((char*)catalog_item->channel.locator,0,sizeof(catalog_item->channel.locator));
    memset((char*)catalog_item->channel.channel_type,0,sizeof(catalog_item->channel.channel_type));
    memset((char*)catalog_item->channel.channel_name,0,sizeof(catalog_item->channel.channel_name));
    catalog_item->channel.logical_channel_no = 0;

    string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    string_data.string.plain_string.pString = (XUCHAR *)event_locator;
    string_data.string.plain_string.string_len = (XULONG)MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;

    /*channel ID & schedule Instance - E_PCDB_PROP_LOCATOR_EVENT*/
    xstatus = PCDB_GetPropString(session_handle,
                       prog_id,
                       E_PCDB_PROP_LOCATOR_EVENT,
                       &string_data);
    if(xstatus == XSTATUS_OK)
    {
        sscanf((const char *)event_locator,"%hu,%hu,%hu,%hu", &o_n_id,&ts_id, &s_id, &event_id);
        snprintf((char*)catalog_item->channel_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,"dvb://%04X.%04X.%04X", o_n_id, ts_id, s_id);
        snprintf((char*)catalog_item->scheduleInstance,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,"dvb://%04X.%04X.%04X;%04X", o_n_id, ts_id, s_id, event_id);
        snprintf((char*)catalog_item->channel.locator,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,"dvb://%04X.%04X.%04X", o_n_id, ts_id, s_id);
    }

    xstatus = PCDB_GetPropLong(session_handle,
                        prog_id,
                        E_PCDB_PROP_SERVICE_TYPE,
                        &service_type);

    if(xstatus == XSTATUS_OK)
    {
        snprintf((char*)catalog_item->channel.channel_type,DP_PVR_CATALOG_OBJ_MAX_LENGTH,"%lu", service_type);
    }

    xstatus = PCDB_GetPropShort(session_handle,
                        prog_id,
                        E_PCDB_PROP_LOGICAL_CHANNEL,
                        (XUSHORT*)&catalog_item->channel.logical_channel_no);

    string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    string_data.string.plain_string.pString = (XUCHAR *)catalog_item->channel.channel_name;
    string_data.string.plain_string.string_len = (XULONG)DP_PVR_CATALOG_OBJ_MAX_LENGTH;

    xstatus = PCDB_GetPropString(session_handle,
                        prog_id,
                        E_PCDB_PROP_CHANNEL_NAME,
                        &string_data);

    DP_LOG_FN_EXIT(xstatus);

}

/*Gives keep flag value and size on disk of located prog*/
static void GetKeepFlagAndSizeOnDiskBasedOnProgID(XPROGRAM_ID prog_id, PCDB_BOOKING_TYPE booking_type, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    PCDB_RECORD_STATUS      rec_status = E_PCDB_RECORD_STATUS_ILLEGAL;
    PCDB_DOWNLOAD_STATUS    downld_status = E_PCDB_DOWNLOAD_STATUS_ILLEGAL;

    catalog_item->keep = FALSE;         /*keep flag is applicable for event on disk*/
    catalog_item->size_on_disk = 0;

    if((booking_type == PCDB_BOOK_TYPE_RECORDING) || (booking_type == PCDB_BOOK_TYPE_DOWNLOAD))
    {
        PCDB_GetPropBool(session_handle,
                         prog_id,
                         E_PCDB_PROP_KEEP,
                         (XBOOL *)&catalog_item->keep);
    }

    switch(booking_type)
    {
        case PCDB_BOOK_TYPE_REMINDER:
            /*disk size not applicable for reminder*/
            break;

        case PCDB_BOOK_TYPE_RECORDING:

            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_RECORD_STATUS,
                             (XULONG *)&rec_status);
            switch(rec_status)
            {
                case E_PCDB_RECORD_STATUS_TO_RECORD:
                case E_PCDB_RECORD_STATUS_STARTING_RECORD:
                case E_PCDB_RECORD_STATUS_RECORDING:
                case E_PCDB_RECORD_STATUS_ENDING_RECORD:
                case E_PCDB_RECORD_STATUS_SUSPENDED:
                    /*no prop for estimated size is exposed from PCDB*/
                    break;

                case E_PCDB_RECORD_STATUS_ENDED:
                case E_PCDB_RECORD_STATUS_FAILED:
                    PCDB_GetPropLong(session_handle,
                                     prog_id,
                                     E_PCDB_PROP_PROGRAM_SIZE_KB,
                                     (XULONG *)&catalog_item->size_on_disk);
                    break;

                default:
                    break;
            }
            break;

        case PCDB_BOOK_TYPE_DOWNLOAD:

            PCDB_GetPropLong(session_handle,
                             prog_id,
                             E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
                             (XULONG *)&downld_status);
            switch(downld_status)
            {
                case E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_DOWNLOADING:
                case E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD:
                case E_PCDB_DOWNLOAD_STATUS_SUSPENDED:
                    PCDB_GetPropLong(session_handle,
                                     prog_id,
                                     E_PCDB_PROP_DISK_ESTIMATED_SIZE,
                                     (XULONG *)&catalog_item->size_on_disk);
                    break;

                case E_PCDB_DOWNLOAD_STATUS_ENDED:
                case E_PCDB_DOWNLOAD_STATUS_FAILED:
                    PCDB_GetPropLong(session_handle,
                                     prog_id,
                                     E_PCDB_PROP_PROGRAM_SIZE_KB,
                                     (XULONG *)&catalog_item->size_on_disk);
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }
    /*convert KB to byte*/
    catalog_item->size_on_disk = catalog_item->size_on_disk*1024;
}
/*Gives viewed object of located prog*/
static void GetViewedObjBasedOnProgID(XPROGRAM_ID prog_id, PCDB_BOOKING_TYPE booking_type, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    catalog_item->last_viewed_position = 0;

    if((booking_type == PCDB_BOOK_TYPE_RECORDING) || (booking_type == PCDB_BOOK_TYPE_DOWNLOAD))
    {
        PCDB_GetPropLong(session_handle,
                         prog_id,
                         E_PCDB_PROP_LAST_POSITION,
                         (XULONG *)&catalog_item->last_viewed_position);
    }
}
/*Gives failure reason for located prog*/
static void GetFailedReasonBasedOnProgID(XPROGRAM_ID prog_id, DP_PVR_CATALOG_ITEM_DETAILS *catalog_item, PCDB_SESSION_HANDLE session_handle)
{
    XULONG rec_reason = 0;
    unsigned int count = 0;
    memset((char*)catalog_item->error,0,DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH);
    snprintf((char*)catalog_item->error,DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH,"%s",(char *)PPS_RECORD_ERROR_DEFAULT_REASON);/*default assignment*/

    PCDB_GetPropLong(session_handle,
                     prog_id,
                     E_PCDB_PROP_RECORD_REASON,
                     &rec_reason);
    for(count = 0;count<PPS_MAX_RECORD_ERROR_REASON;count++)
    {
        if(rec_err[count].error_reason == rec_reason)
        {
            snprintf((char*)catalog_item->error,DP_PVR_CATALOG_OBJ_MAX_REC_ERROR_LENGTH,"%s",rec_err[count].msg_text);
        }
    }
}

/*******************************************************************************
 *  Reset session info structure to default
 *
 *  param[in] void
 *
 *  Returns void
 *
 ******************************************************************************/

static void DP_PPS_Sessions_Reset(void)
{
    UBYTE   count = 0;

    /*Only one update session is required*/
    dp_pps_session_info.update_session_info.update_session_handle = PCDB_INVALID_SESSION_HANDLE;

    for(count = 0; count<DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS; count++)
    {
        dp_pps_session_info.retrieve_session_info[count].retrieve_session_handle = PCDB_INVALID_SESSION_HANDLE;
    }
    for(count = 0; count<DP_PPS_MAX_PCDB_SEARCH_SESSIONS; count++)
    {
        dp_pps_session_info.search_session_info[count].search_session_handle = PCDB_INVALID_SESSION_HANDLE;
    }
}

/*******************************************************************************
 *  Create PCDB sessions for PPS
 *
 *  param[in] session_type - session type for session creation
 *
 *  Returns void * - on failure
 *  Returns Valid session handle - on success
 *
 ******************************************************************************/
static void* DP_PPS_Session_Create(PCDB_SESSION_TYPE session_type)
{
    PCDB_SESSION_DATA               session_data;
    XSTATUS                         xstatus = XSTATUS_OK;
    XBOOL                           pcdb_db_ready = XFALSE;
    PCDB_SESSION_HANDLE             ssn_handle = PCDB_INVALID_SESSION_HANDLE;
    void                            *return_ptr = NULL;
    UBYTE                           count = 0;

    DP_DECLARE_FUNCTION("DP_PPS_Session_Create");
    DP_LOG_FN_ENTRY();

    if((PCDB_IsDBReady(&pcdb_db_ready) != XSTATUS_OK) || (pcdb_db_ready != XTRUE))
    {
        DP_LOG_ERROR(("PCDB DB not ready can't create session"));
    }
    else
    {
        switch(session_type)
        {
            case PCDB_SESSION_TYPE_UPDATE:
                /* Only one update session is required*/
                if(dp_pps_session_info.update_session_info.update_session_handle == PCDB_INVALID_SESSION_HANDLE)
                {
                    session_data.session_type = PCDB_SESSION_TYPE_UPDATE;
                    if ((xstatus = PCDB_CreateSessionEx(dp_pcdb_client_handle,session_data,&ssn_handle)) != XSTATUS_OK)
                    {
                        DP_LOG_ERROR(("PCDB_CreateSessionEx failed for session type %d : xstatus[0x%x]", session_type, xstatus));
                    }
                    else
                    {
                        dp_pps_session_info.update_session_info.update_session_handle = ssn_handle;
                        return_ptr = (void *) &dp_pps_session_info.update_session_info;
                        DP_LOG_INFO1(("Session created for session type %d ssn handle [0x%x]", session_type, ssn_handle));
                    }
                }
            break;

            case PCDB_SESSION_TYPE_RETRIEVE:
                for(count = 0; count<DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS; count++)
                {
                    if(dp_pps_session_info.retrieve_session_info[count].retrieve_session_handle == PCDB_INVALID_SESSION_HANDLE)
                    {
                        session_data.session_type = PCDB_SESSION_TYPE_RETRIEVE;
                        if ((xstatus = PCDB_CreateSessionEx(dp_pcdb_client_handle,session_data,&ssn_handle)) != XSTATUS_OK)
                        {
                            DP_LOG_ERROR(("PCDB_CreateSessionEx failed for session type %d : xstatus[0x%x]", session_type, xstatus));
                        }
                        else
                        {
                            dp_pps_session_info.retrieve_session_info[count].retrieve_session_handle = ssn_handle;
                            return_ptr = (void *) &dp_pps_session_info.retrieve_session_info[count];
                            DP_LOG_INFO1(("Session created for session type %d ssn handle [0x%x]", session_type, ssn_handle));
                        }
                        break; /*break once free session slot available*/
                    }
                }
            break;

            case PCDB_SESSION_TYPE_SEARCH:
                for(count = 0; count<DP_PPS_MAX_PCDB_SEARCH_SESSIONS; count++)
                {
                    if(dp_pps_session_info.search_session_info[count].search_session_handle == PCDB_INVALID_SESSION_HANDLE)
                    {
                        session_data.session_type = PCDB_SESSION_TYPE_SEARCH;
                        if ((xstatus = PCDB_CreateSessionEx(dp_pcdb_client_handle,session_data,&ssn_handle)) != XSTATUS_OK)
                        {
                            DP_LOG_ERROR(("PCDB_CreateSessionEx failed for session type %d : xstatus[0x%x]", session_type, xstatus));
                        }
                        else
                        {
                            dp_pps_session_info.search_session_info[count].search_session_handle = ssn_handle;
                            return_ptr = (void *) &dp_pps_session_info.search_session_info[count];
                            DP_LOG_INFO1(("Session created for session type %d ssn handle [0x%x]", session_type, ssn_handle));
                        }
                        break; /*break once free session slot available*/
                    }
                }
            break;

            default:
                DP_LOG_ERROR(("Invalid session type"));
            break;
        }

        if((xstatus == XSTATUS_OK) && (ssn_handle == PCDB_INVALID_SESSION_HANDLE))
        {
            DP_LOG_ERROR(("No session slot free for session type %d", session_type));
        }
    }

    DP_LOG_FN_EXIT(return_ptr);
    return return_ptr;
}


void DP_PPS_Session_Release(PCDB_SESSION_HANDLE ssn_handle)
{
    UBYTE   count = 0;

    DP_DECLARE_FUNCTION("DP_PPS_Session_Release");
    DP_LOG_FN_ENTRY();


    if(dp_pps_session_info.update_session_info.update_session_handle == ssn_handle)
    {
        dp_pps_session_info.update_session_info.update_session_handle = PCDB_INVALID_SESSION_HANDLE;
        PCDB_ReleaseSession(ssn_handle);
        return;
    }
    for(count = 0; count<DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS; count++)
    {
        if(dp_pps_session_info.retrieve_session_info[count].retrieve_session_handle == ssn_handle)
        {
            dp_pps_session_info.retrieve_session_info[count].retrieve_session_handle = PCDB_INVALID_SESSION_HANDLE;
            PCDB_ReleaseSession(ssn_handle);
            return;
        }
    }
    for(count = 0; count<DP_PPS_MAX_PCDB_SEARCH_SESSIONS; count++)
    {
        if(dp_pps_session_info.search_session_info[count].search_session_handle == ssn_handle)
        {
            dp_pps_session_info.search_session_info[count].search_session_handle = PCDB_INVALID_SESSION_HANDLE;
            PCDB_ReleaseSession(ssn_handle);
            return;
        }
    }

    DP_LOG_ERROR(("Invalid session handle"));
}

/*******************************************************************************
 *  PCDB Callback registered for for receiving the update notification
 *
 *  param[in] session_handle - PCDB update session handle
 *  param[in] event - event defining the type of update
 *  param[in] user_data - user data that was passed while creating a session
 *
 *  Returns #XSTATUS_OK - If successful
 *  Returns #X_ERROR - If failed
 *
 ******************************************************************************/

static XSTATUS DP_PPS_PCDBNotifyUpdateCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_NOTIFY_EVENT event,
                                        PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    /* For future use*/
    return pcdbStat;
}

/*******************************************************************************
 *  PCDB Callback registered for search status notification
 *
 *  param[in] session_handle - PCDB search session handle
 *  param[in] search_status - current search status
 *  param[in] num_results - num of results returned in the result
 *  param[in] user_data - user data passed in PCDB_StartSearch
 *  Returns #XSTATUS_OK - If successful
 *  Returns #X_ERROR - If failed
 *
 ******************************************************************************/
static XSTATUS DP_PPS_PCDBSearchStatusCB (
                                            PCDB_SESSION_HANDLE session_handle,
                                            PCDB_SEARCH_STATUS search_status,
                                            XULONG num_results,
                                            PCDB_CLIENT_USER_DATA user_data)
{
    SYSTEM_STATUS               status = DP_API_STATUS_OK;
    DP_PPS_USER_DATA_FOR_SEARCH *userdata = (DP_PPS_USER_DATA_FOR_SEARCH*)user_data;
    char                        sub_error_code[DP_PPS_MAX_ERROR_CODE_LENGTH] = {0};

    DP_DECLARE_FUNCTION("DP_PPS_PCDBSearchStatusCB");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("session_handle [0x%x] | search_status [0x%x] | num_results [0x%x]", session_handle, search_status, num_results));

    if (userdata->ssn_handle == session_handle)
    {
        switch(search_status)
        {
            case PCDB_SEARCH_STATUS_INITIATED:
            break;

            case PCDB_SEARCH_STATUS_COMPLETED:
            case PCDB_SEARCH_STATUS_PARTIAL:
                SendPPSPlannerJSONResponse(userdata, num_results);
            break;

            case PCDB_SEARCH_STATUS_INTERRUPTED:
            case PCDB_SEARCH_STATUS_FAILED:
                DP_LOG_ERROR(("search failed"));
                DP_PPS_ComposeJsonError(userdata->request_params, DP_API_STATUS_INTERNAL_SERVER_ERROR, sub_error_code);
                PCDB_CloseSearch(session_handle);
                DP_PPS_Session_Release(session_handle);
                DPA_Free(userdata->request_params);
                userdata->request_params = NULL;
                DPA_Free(userdata);
                userdata = NULL;
            break;

            case PCDB_SEARCH_STATUS_CLOSED:
            break;

            default:
            break;
        }
    }
    else
    {
        DP_LOG_ERROR(("CB for invalid ssn"));
        DP_PPS_ComposeJsonError(userdata->request_params, DP_API_STATUS_INTERNAL_SERVER_ERROR, sub_error_code);
        PCDB_CloseSearch(session_handle);
        DP_PPS_Session_Release(session_handle);
        DPA_Free(userdata->request_params);
        userdata->request_params = NULL;
        DPA_Free(userdata);
        userdata = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  PCDB Callback registered for stop search status notification
 *
 *  param[in] session_handle - PCDB search session handle
 *  param[in] search_status - current search status
 *  param[in] user_data - user data passed in PCDB_StartSearch
 *  Returns #XSTATUS_OK - If successful
 *  Returns #X_ERROR - If failed
 *
 ******************************************************************************/
static XSTATUS DP_PPS_PCDBStopSearchCB (
                                        PCDB_SESSION_HANDLE session_handle,
                                        PCDB_SEARCH_STATUS search_status,
                                        PCDB_CLIENT_USER_DATA user_data)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    /* For future use*/
    return pcdbStat;
}

/*******************************************************************************
 *  PCDB Callback registered for DB status notification
 *
 *  param[in] db_status - Status of the DB maintained by PCDB
 *  Returns #XSTATUS_OK - If successful
 *  Returns #XSTATUS_ERROR - If failed
 *
 ******************************************************************************/
static XSTATUS DP_PPS_PCDBDbStatus(PCDB_DB_STATUS db_status)
{
    SYSTEM_STATUS               status = DP_API_STATUS_OK;
    PCDB_SESSION_TYPE           session_type = PCDB_SESSION_TYPE_UNDEF;
    DP_PPS_UPDATE_SESSION_INFO  *update_ssn_info = NULL;

    DP_DECLARE_FUNCTION("DP_PPS_PCDBDbStatus");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("PCDB DB status %d", db_status));

    switch(db_status)
    {
        case PCDB_DB_STATUS_REBUILDING_DB:
            /*As only one update session - using update handle from global structure directly*/
            DP_PPS_Session_Release(dp_pps_session_info.update_session_info.update_session_handle);
            break;
        case PCDB_DB_STATUS_POPULATED_LIVE_DB:
            box_mode = DP_PPS_BOX_MODE_LIVE;
            session_type = PCDB_SESSION_TYPE_UPDATE;
            if((update_ssn_info = (DP_PPS_UPDATE_SESSION_INFO *) DP_PPS_Session_Create(session_type)) != NULL)
            {
                DP_LOG_INFO1(("Update ssn created ssn handle 0x%x", update_ssn_info->update_session_handle));
            }
            else
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                DP_LOG_ERROR(("Update ssn creation failed"));
            }
            break;
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
            box_mode = DP_PPS_BOX_MODE_PVR;
            session_type = PCDB_SESSION_TYPE_UPDATE;
            if((update_ssn_info = (DP_PPS_UPDATE_SESSION_INFO *) DP_PPS_Session_Create(session_type)) != NULL)
            {
                DP_LOG_INFO1(("Update ssn created ssn handle 0x%x", update_ssn_info->update_session_handle));
            }
            else
            {
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                DP_LOG_ERROR(("Update ssn creation failed"));
            }
            break;
        case PCDB_DB_STATUS_POPULATING_LIVE_DB:
        case PCDB_DB_STATUS_POPULATING_PVR_DB:
            break;
        case PCDB_DB_STATUS_UNDEF:
        case PCDB_DB_STATUS_LAST_VALUE:
        default:
            status = DP_API_STATUS_NOT_OK;
            break;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  PCDB Callback registered for batch update status notification
 *
 *  param[in] session_handle - PCDB update session handle
 *  param[in] update_seq_no  - sequence number of the updates
 *  Returns #XSTATUS_OK      - If successful
 *  Returns #XSTATUS_ERROR - If failed
 *
 ******************************************************************************/
static XSTATUS DP_PPS_PCDBBatchUpdateCB (
                                         PCDB_SESSION_HANDLE session_handle,
                                         PCDB_UPDATE_SEQ_NO update_seq_no)
{
    XSTATUS pcdbStat = XSTATUS_OK;
    /* For future use*/
    return pcdbStat;
}

SYSTEM_STATUS DP_PPS_ComposeJsonError(DPA_JSON_REQUEST_PARAMS *request_params, SYSTEM_STATUS err_status, char *sub_error_code)
{
    SYSTEM_STATUS       status = DP_API_STATUS_OK;
    char                desc_msg[DP_PPS_MAX_ERROR_DESC_LENGTH] = {0};
    char                error_code[DP_PPS_MAX_ERROR_CODE_LENGTH] = {0};
    VWS_JSON_Context_t  json_resp = {0};

    DP_DECLARE_FUNCTION("DP_PPS_ComposeJsonError");
    DP_LOG_FN_ENTRY();

    /*param validation*/
    if( !(request_params) ||
        !(request_params->path)||
        !(request_params->response_callback) ||
        !(request_params->user_data) ||
        !(sub_error_code))
    {
        DP_LOG_ERROR(("invalid params"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* create context for JSON response  */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp))) {
            DP_LOG_ERROR(("VWS_JSON_Context_Init failed status [0x%x]", status));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            /* Initialise the response */
            json_resp.respCb   = request_params->response_callback;
            json_resp.userData = request_params->user_data;


            if(DP_API_STATUS_INVALID_MANDATORY_PARAMETER == err_status)
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_DESC_MANDATORY_FIELD_MISSING);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_BAD_REQUEST;
            }
            else if(DP_API_STATUS_INVALID_PARAMETER == err_status)
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_DESC_BAD_REQUEST);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_BAD_REQUEST;
            }
            else if((DP_API_STATUS_INTERNAL_SERVER_ERROR == err_status) || (DP_API_STATUS_NO_MEMORY == err_status))
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_DESC_GENERAL_ERROR);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_INTERNAL_ERROR;
            }
            else if(DP_API_STATUS_NOT_SUPPORTED == err_status)
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_DESC_NOT_SUPPORTED);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_NOT_IMPLEMENTED;
            }
            else if(DP_API_STATUS_RESOURCE_DOES_NOT_EXIST == err_status)
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_RESOURCE_DOES_NOT_EXIST);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_RESOURCE_DOES_NOT_EXIST;
            }
            else
            {
                snprintf(desc_msg,DP_PPS_MAX_ERROR_DESC_LENGTH,"%s",DP_PPS_ERROR_DESC_GENERAL_ERROR);
                snprintf(error_code,DP_PPS_MAX_ERROR_CODE_LENGTH,"%s",DP_PPS_ERROR_CODE_01);
                json_resp.http_status = HTTP_CODE_INTERNAL_ERROR;
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Clear_Buffer(&json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_Clear_Buffer Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartObject Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp, DP_PPS_CONTENT_RESULT_FIELD_ERROR)))
            {
                DP_LOG_ERROR(("VWS_JSON_AddItem Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_StartObject Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,JSON_ERROR_FIELD_CODE, error_code)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = ((sub_error_code[0] != 0)?VWS_Format_String_Property_To_JSON(&json_resp,DP_PPS_SUB_ERROR_CODE_STR,sub_error_code):DP_API_STATUS_OK)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,JSON_ERROR_FIELD_SOURCE,DP_PPS_COMP_NAME)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp, JSON_ERROR_FIELD_DESCRIPTION, desc_msg)))
            {
                DP_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            }
            else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
            {
                DP_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            }
            /*terminate json, error status should not be updated*/
            (void)VWS_JSON_Context_Term(&json_resp);
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}


BOOLEAN DP_PPS_IsZapperMode(void)
{
    BOOLEAN    zapper_mode = FALSE;

    DP_DECLARE_FUNCTION("DP_PPS_IsZapperMode");
    DP_LOG_FN_ENTRY();

    if(box_mode == DP_PPS_BOX_MODE_LIVE)
    {
        zapper_mode = TRUE;
    }
    DP_LOG_FN_EXIT(zapper_mode);
    return zapper_mode;
}


