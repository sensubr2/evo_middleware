/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Personal planner manager (PPM)                      *
*  File Name           :  ppm.c                                               *
*  Author              :  ShrinivasK                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module provides unified interfaces for planner *
                          management                                          *
*                      :                                                      *
******************************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>        /* For bool data type in apippm.h */

/* System common headers */
#include "xtvtypes.h"
#include "ucos.h"

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"

#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"

/* PPM includes */
#include "apippm.h"
#include "ppm_helper.h"

/* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
#include "appeng_mutex.h"
#include "states.h"
#include "appmgr.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "ppm.h"
#include "ppm_metadata.h"
#include "ppm_session.h"
#include "biss.h"
#include "appenglog.h"

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        EPGE_PPM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define PPM_VALIDATE_ARGS_STATUS_RET(cond)                                      \
    if (cond)                                                                   \
    {                                                                           \
        EPGE_ERROR_DBG(("%s#L%d : invalid params", __FILE__, __LINE__));        \
        return PPM_STATUS_INVALID_PARAM;                                        \
    }

#define PPM_VALIDATE_ARGS_VOID_RET(cond)                                        \
    if (cond)                                                                   \
    {                                                                           \
        EPGE_ERROR_DBG(("%s#L%d : invalid params", __FILE__, __LINE__));        \
        return;                                                                 \
    }

#define PPM_UNUSED_ARGS(x)              ((x)=(x))
#define PPM_CLIENT_NAME                 "APPENGINE:UNIFIEDPLANNER"
#define PPM_REQUEST_TAG                 1234
#define PPM_DUMMY_PARAM                 (0)

#define PPM_UPDATE_REMINDER_PARAMS      (2)

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/
typedef struct _APP_PPM_REC_STREAM_INFO
{
    XPROGRAM_ID rec_prog_id;
    XCONNECTION rec_xcon;
} APP_PPM_REC_STREAM_INFO;

/*------------------------------S T A T I C    V A R I A B L E S---------------------------------*/
static PPM_API_CLIENT_HANDLE ppm_client_handle = PPM_API_INVALID_HANDLE;

/* notification handlers */
static PPMPlannerEventCbHandler f_planner_event_notification = NULL;
static PPMRequestResponseCbHandler f_planner_req_exec_resp = NULL;

/* currently recording progids and xcons will be stored in f_rec_info */
static APP_PPM_REC_STREAM_INFO f_rec_info[EPGE_MAX_NUM_TUNERS];

/*--------------------------P R I V A T E    F U N C T I O N S-----------------------------------*/
static PPM_STATUS GetEngineStatusFromPPMStatus(_in_ PPM_API_STATUS ppm_api_status);

static PPM_API_STATUS PPMPlannerRequestCallBk(_in_ PPM_API_REQUEST_HANDLE request_handle,
    _in_ PPM_API_USER_TAG user_tag, _in_ PPM_API_REQUEST_STATUS ppm_status,
    _in_ PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_STATUS PPMPlannerRequestNotifier(_in_ ENG_PLANNER_REQUEST_PAYLOAD * planner_req_pl);

static PPM_STATUS PPMReminderNotifier(_in_ ENG_REMINDER_PAYLOAD * reminder_pl);

static PPM_STATUS PPMRecordNotifier(_in_ ENG_RECORD_PAYLOAD *record_pl);

static PPM_API_STATUS PPMEventNotificationCallBk(PPM_API_NOTIFICATION_PAYLOAD  *payload);

static PPM_STATUS PPMUpdateNotifier(_in_ ENG_UPDATE_PAYLOAD *update_pl);

#if (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO)
static PPM_STATUS PPMSessionNotifier(_in_ ENG_SESSION_PAYLOAD *session_pl);
#endif

static XSTATUS GetXTVReminderInfoToNotifyInteractive(
    _in_ LOCATOR *event_locator,
    _out_ APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA *data);

static void NotifyReminderToITV(_in_ ENG_REMINDER_PAYLOAD * reminder_pl);

static PPM_STATUS UpdateReminderPopUpNotShown(PLANNER_EVENT_DATA *planner_event_data);

static PPM_API_STATUS ReminderPropertyUpdateRespClbk(
                            PPM_API_REQUEST_HANDLE          request_handle,
                            PPM_API_USER_TAG                user_tag,
                            PPM_API_REQUEST_STATUS          request_status,
                            PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

/*-----------------------------------------------------------------------------------------------*/
void PPMAPP_Init(void)
{
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("PPM_Init"));

    ppm_api_status =
        PPM_API_RegisterClient((char *) PPM_CLIENT_NAME, &ppm_client_handle);

    if (PPM_API_STATUS_OK == ppm_api_status)
    {
        ppm_api_status |=
            PPM_API_RegisterNotificationListener(ppm_client_handle,
                                                 PPMEventNotificationCallBk);
    }

    if (PPM_API_STATUS_OK != ppm_api_status)
    {
        EPGE_ERROR_DBG(("PPM_Init FAILED"));
    }

    EPGE_EXIT_DBG(("PPM_Init"));
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMCreateRequest(_in_ PPM_API_REQUEST_OPERATION_TYPE request_type,
    _in_ PPM_REQUEST_INFO *ppm_request_info, _out_ PPM_API_REQUEST_HANDLE *request_handle)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIPPMCreateRequest"));

    PPM_VALIDATE_ARGS_STATUS_RET((PPM_API_INVALID_HANDLE == ppm_client_handle)
                                 || (NULL == request_handle)
                                 || (NULL == ppm_request_info));

    ppm_api_status =
        PPM_API_CreateRequest(ppm_client_handle, request_type, request_handle);

    if (PPM_API_STATUS_OK == ppm_api_status)
    {
        /* AppEngine fetches metadata required to do PPM booking if
         * "FETCH_METADATA_FROM_MDM" is not defined. "ppm_metadat.c" implements
         * this. Presently it's required as PPM has not yet implemented
         * logic to fetch metadata from MDM. After PPM implements metadata fetch
         * from MDM, AppEngine support to fetch metadata will have to be removed.
         */
#ifndef FETCH_METADATA_FROM_MDM
        /* CANCEL / SESSION_CONTROL / GET_DATA_QUERY request does not require any metadata */
        if ((PPM_API_REQUEST_OPERATION_TYPE_ADD == request_type)
                || (PPM_API_REQUEST_OPERATION_TYPE_UPDATE == request_type))
        {
            if (PPM_STATUS_OK !=
                PPM_METADATA_SetRequestMetadata(*request_handle,
                                                ppm_request_info))
            {
                ppm_api_status = PPM_API_STATUS_NOT_OK;
            }
        }
#endif

        if (PPM_API_STATUS_OK == ppm_api_status)
        {
            ppm_api_status =
                PPM_API_SetParameters(*request_handle,
                                      ppm_request_info->no_of_params,
                                      ppm_request_info->config_params);
        }

        if (PPM_API_STATUS_OK != ppm_api_status)
        {
            EPGE_ERROR_DBG(("ENGAPIPPMCreateRequest : PPM_API_SetParameters FAILED"));
            /* PPM_API_SetParameters failure so destroy request */
            (void) PPM_API_DestroyRequest(*request_handle);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPPMCreateRequest : PPM_API_CreateRequest FAILED"));
    }

    ppm_status = GetEngineStatusFromPPMStatus(ppm_api_status);

    EPGE_DBG(("ENGAPIPPMCreateRequest : ppm_status = [%d]", ppm_status));
    EPGE_EXIT_DBG(("ENGAPIPPMCreateRequest"));

    return (ppm_status);
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMExecuteRequest(_in_ PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIPPMExecuteRequest"));

    PPM_VALIDATE_ARGS_STATUS_RET(PPM_API_INVALID_HANDLE == request_handle);

    ppm_api_status = PPM_API_ExecuteRequest(request_handle,
                                            (PPM_API_USER_TAG)PPM_REQUEST_TAG,
                                            PPMPlannerRequestCallBk);

    ppm_status = GetEngineStatusFromPPMStatus(ppm_api_status);

    EPGE_DBG(("ENGAPIPPMExecuteRequest : request_handle = [%x] ppm_status = [%d]",
              request_handle, ppm_status));

    EPGE_EXIT_DBG(("ENGAPIPPMExecuteRequest"));

    return (ppm_status);
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMDestroyRequest(_in_ PPM_API_REQUEST_HANDLE request_handle)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIPPMDestroyRequest"));

    PPM_VALIDATE_ARGS_STATUS_RET(PPM_API_INVALID_HANDLE == request_handle);

    ppm_api_status = PPM_API_DestroyRequest(request_handle);
    ppm_status = GetEngineStatusFromPPMStatus(ppm_api_status);

    EPGE_DBG(("ENGAPIPPMDestroyRequest : request_handle = [%x] ppm_api_status = [%d] " \
              "ppm_status = [%d]", request_handle, ppm_api_status, ppm_status));
    EPGE_EXIT_DBG(("ENGAPIPPMDestroyRequest"));

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMRegisterNotificationHandler(_in_ PPM_NOTIFICATION_TYPES type, void * handler)
{
    EPGE_DBG(("ENGAPIPPMRegisterNotificationHandler -- type = [%d]", type));

    switch (type)
    {
    case PPM_PLANNER_EVENT:
        f_planner_event_notification = (PPMPlannerEventCbHandler) handler;
        break;
    case PPM_PLANNER_REQUEST:
        f_planner_req_exec_resp = (PPMRequestResponseCbHandler) handler;
        break;
    default:
        /* execution should not come here */
        break;
    }

    return (PPM_STATUS_OK);
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMCreateStringParameterEx(_out_ PPM_API_STRING *string_data,
    _in_ UBYTE *string, _in_ USHORT str_len)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    EPGE_DBG(("ENGAPIPPMCreateStringParameter : str_len : %d", str_len));

    if ((NULL != string_data) && (NULL != string))
    {
            string_data->pString = APIMalloc(str_len + 1);
            if (NULL != string_data->pString)
            {
                memcpy(string_data->pString, string, str_len);
                string_data->pString[str_len] = '\0';
                string_data->string_len = str_len;
                ppm_status = PPM_STATUS_OK;
            }
    }

    EPGE_DBG(("ENGAPIPPMCreateStringParameter : ppm_status : %d", ppm_status));
    return (ppm_status);
}

/*-----------------------------------------------------------------------------------------------*/
PPM_STATUS ENGAPIPPMCreateStringParameter(_out_ PPM_API_STRING **string_data,
    _in_ UBYTE *string, _in_ USHORT str_len)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    EPGE_DBG(("ENGAPIPPMCreateStringParameter : str_len : %d", str_len));

    if ((NULL != string_data) && (NULL != string))
    {
        *string_data = APIMalloc(sizeof(PPM_API_STRING));

        if (NULL != *string_data)
        {
            (*string_data)->pString = APIMalloc(str_len + 1);
            if (NULL != (*string_data)->pString)
            {
                memcpy((*string_data)->pString, string, str_len);
                (*string_data)->pString[str_len] = '\0';
                (*string_data)->string_len = str_len;
                ppm_status = PPM_STATUS_OK;
            }
            else
            {
                APIFree(*string_data);
                *string_data = NULL;
            }
        }
    }

    EPGE_DBG(("ENGAPIPPMCreateStringParameter : ppm_status : %d", ppm_status));
    return (ppm_status);
}

/*-------------------------------S T A T I C    F U N C T I O N S -------------------------------*/
STATUS PPM_EventHandler(ULONG event, void *payload)
{
    AP_PL_UNIFIED_PLANNER_EVENT *ppm_event =
        (AP_PL_UNIFIED_PLANNER_EVENT *) payload;
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    if (NULL != ppm_event)
    {
        switch (ppm_event->event)
        {
        case PPM_EV_REMINDER:
            ppm_status = PPMReminderNotifier(&ppm_event->data.reminder_pl);
            break;
        case PPM_EV_RECORD:
            ppm_status = PPMRecordNotifier(&ppm_event->data.record_pl);
            break;
        case PPM_EV_UPDATE:
            ppm_status = PPMUpdateNotifier(&ppm_event->data.update_pl);
            break;
#if (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO)
        case PPM_EV_SESSION:
            ppm_status = PPMSessionNotifier(&ppm_event->data.session_pl);
            break;
#endif
        case PPM_EV_PLANNER_REQUEST:
            ppm_status =
                PPMPlannerRequestNotifier(&ppm_event->data.planner_req_pl);
            break;
        default:
            break;
        }
    }

    EPGE_DBG(("PPM_EventHandler : event [%d] to app = %s",
              ppm_event->event,
              (PPM_STATUS_OK == ppm_status) ? "TRUE" : "FALSE"));

    return OK;
}

/* Checks any recording recording going on except RB */
void PPM_IsAnyRecordingGoingOn(_out_ BOOLEAN *is_rec_going)
{
    XUSHORT count = 0;

    if (NULL == is_rec_going)
    {
        return;
    }

    for (count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
    {
        if (f_rec_info[count].rec_prog_id != XPROGRAM_ID_ILLEGAL)
        {
            *is_rec_going = TRUE;
            break;
        }
    }
}

/* Get the XTV event locator(Program id) of the current recording event on the given service reference */
XSTATUS PPM_GetCurrentRecordingXTVEventFromService( _in_ SERVICE_REF *user_service_ref,
        _out_ LOCATOR *xtv_locator)
{
    SERVICE_REF srv_ref = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_event_locator = {0};
    LOCATOR schedule_locator = {0};
    BOOLEAN is_same_service = FALSE;
    XUSHORT event_index = 0;

    if (user_service_ref != NULL && xtv_locator != NULL)
    {
        for (event_index = 0; event_index < EPGE_MAX_NUM_TUNERS; event_index++)
        {
            if (f_rec_info[event_index].rec_prog_id != XPROGHANDLE_ILLEGAL)
            {
                xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                xtv_event_locator.loc.xtv_prog_id = f_rec_info[event_index].rec_prog_id;

                /* To get the schedule locator for currently recording XTV event */
                BOOKING_MODULE_LOCK;
                xstatus = LPS_API_GetXTVEventSchedulerEventLocator(&xtv_event_locator, &xtv_event_locator);
                BOOKING_MODULE_UNLOCK;

                /* Making status error if conversion fails */
                if ((xstatus == XSTATUS_OK) && (OK == APPBASE_GetServiceReferenceFromLocator(&schedule_locator, &srv_ref)))
                {
                    /* Compares with user given service reference */
                    is_same_service = APPBASE_CompareDVBServiceRef(user_service_ref, &srv_ref);

                    if (is_same_service == TRUE)
                    {
                        xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
                        xtv_locator->loc.xtv_prog_id = f_rec_info[event_index].rec_prog_id;
                        break;
                    }
                }
            }
        }
    }

    return xstatus;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS GetEngineStatusFromPPMStatus(_in_ PPM_API_STATUS ppm_api_status)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    switch (ppm_api_status)
    {
    case PPM_API_STATUS_OK:
        ppm_status = PPM_STATUS_OK;
        break;
    case PPM_API_STATUS_INVALID_PARAMETER:
    case PPM_API_STATUS_INVALID_HANDLE:
        ppm_status = PPM_STATUS_INVALID_PARAM;
        break;
    case PPM_API_STATUS_FEATURE_NOT_SUPPORTED:
    case PPM_API_STATUS_NOT_ALLOWED_DURING_EXECUTION:
        ppm_status = PPM_STATUS_ILLEGAL_OPERATION;
        break;
    case PPM_API_STATUS_NOT_ENOUGH_MEMORY:
        ppm_status = PPM_STATUS_RESOURCE_UNAVAILABLE;
        break;
    case PPM_API_STATUS_NOT_OK:
    default:
        ppm_status = PPM_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("GetEngineStatusFromPPMStatus : ppm_api_status = [%d], ppm_status = [%d]",
              ppm_api_status, ppm_status));

    return (ppm_status);
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_API_STATUS PPMPlannerRequestCallBk(_in_ PPM_API_REQUEST_HANDLE request_handle,
    _in_ PPM_API_USER_TAG user_tag, _in_ PPM_API_REQUEST_STATUS req_status,
    _in_ PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    AP_PL_UNIFIED_PLANNER_EVENT ppm_event = { 0 };
    ENG_PLANNER_REQUEST_PAYLOAD *pl = NULL;

    EPGE_DBG(("PPMPlannerRequestCallBk : request_handle = [%x] req_status = [%d]",
              request_handle, req_status));

    ppm_event.event = PPM_EV_PLANNER_REQUEST;
    pl = &ppm_event.data.planner_req_pl;

    pl->request_handle = request_handle;
    pl->status = req_status;

    if (NULL != extra_info)
    {
        pl->extra_info.type = extra_info->type;

        if (PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK == extra_info->type)
        {
            pl->extra_info.info.conflict_mask = (ULONG)extra_info->info.conflict_mask;
        }
        else if ((PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == extra_info->type)
                  && (NULL != extra_info->info.dest_identifier))
        {
            memcpy(pl->extra_info.info.content_identifier, extra_info->info.dest_identifier,
                   EPGE_MAX_LOCATOR_URI_LENGTH);
        }
        else if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DISK_DETAILS == extra_info->type)
        {
            pl->extra_info.info.disk_details = extra_info->info.disk_details;
        }
        else
        {
             EPGE_DBG(("PPMPlannerRequestCallBk : No extra data"));
        }
    }

    if (OK != APISendSelfEvent(AP_EV_MISC_PPM_EVENT, &ppm_event,
                     sizeof(AP_PL_UNIFIED_PLANNER_EVENT)))
    {
        EPGE_DBG(("PPMPlannerRequestCallBk : APISendSelfEvent failed"));
    }

    return (PPM_API_STATUS_OK);
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS PPMPlannerRequestNotifier(_in_ ENG_PLANNER_REQUEST_PAYLOAD *planner_req_pl)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    EPGE_DBG(("PPMPlannerRequestNotifier : request_handle = [%x] ppm_status = [%d]",
              planner_req_pl->request_handle, planner_req_pl->status));

    if (NULL != f_planner_req_exec_resp)
    {
        f_planner_req_exec_resp(planner_req_pl->request_handle,
                                planner_req_pl->status,
                                &(planner_req_pl->extra_info));
        ppm_status = PPM_STATUS_OK;
    }
    else
    {
        PPM_API_DestroyRequest(planner_req_pl->request_handle);
    }

    return (ppm_status);
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_API_STATUS PPMEventNotificationCallBk(_in_ PPM_API_NOTIFICATION_PAYLOAD *payload)
{
    STATUS status = ERROR;
    AP_PL_UNIFIED_PLANNER_EVENT ppm_event = { 0 };
    ENG_UPDATE_PAYLOAD *update_pl = NULL;
    ENG_RECORD_PAYLOAD *rec_pl = NULL;
    ENG_REMINDER_PAYLOAD *rem_pl = NULL;
    UBYTE *content_identifier = NULL;
    #if (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO)
    ENG_SESSION_PAYLOAD *session_pl = NULL;
    #endif

    EPGE_DBG(("PPMEventNotificationCallBk : type = [%d]", payload->type));

    switch (payload->type)
    {
    case PPM_API_NOTIFICATION_TYPE_REMINDER:
        ppm_event.event = PPM_EV_REMINDER;
        rem_pl = &ppm_event.data.reminder_pl;
        content_identifier = payload->payload.rem_payload.content_identifier;
        status =
            APPBASE_GetLocatorTypeFromCU(content_identifier, &rem_pl->loc_type);
        if (OK == status)
        {
            memcpy(rem_pl->content_identifier, content_identifier,
                   EPGE_MAX_LOCATOR_URI_LENGTH);
            rem_pl->rem_notification_type =
                payload->payload.rem_payload.rem_notification_type;
        }

        break;

    case PPM_API_NOTIFICATION_TYPE_RECORD:
        ppm_event.event = PPM_EV_RECORD;
        rec_pl = &ppm_event.data.record_pl;
        content_identifier = payload->payload.rec_payload.content_identifier;
        status =
            APPBASE_GetLocatorTypeFromCU(content_identifier, &rec_pl->loc_type);
        if (OK == status)
        {
            memcpy(rec_pl->content_identifier, content_identifier,
                   EPGE_MAX_LOCATOR_URI_LENGTH);
            rec_pl->rec_notification_type =
                payload->payload.rec_payload.rec_notification_type;
            rec_pl->rec_reason = payload->payload.rec_payload.rec_reason;
        }
        break;

    case PPM_API_NOTIFICATION_TYPE_UPDATE:
        ppm_event.event = PPM_EV_UPDATE;
        update_pl = &ppm_event.data.update_pl;
        content_identifier = payload->payload.update_payload.content_identifier;
        status =
            APPBASE_GetLocatorTypeFromCU(content_identifier,
                                         &update_pl->loc_type);
        if (OK == status)
        {
            memcpy(update_pl->content_identifier, content_identifier,
                   EPGE_MAX_LOCATOR_URI_LENGTH);
            memcpy(&update_pl->event_notification_info,
                   payload->payload.update_payload.event_notification_info,
                   sizeof(PPM_API_UPDATE_NOTIFICATION_INFO));
        }
        break;

#if (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO)
    case PPM_API_NOTIFICATION_TYPE_SESSION_STATUS:
        ppm_event.event = PPM_EV_SESSION;
        session_pl = &ppm_event.data.session_pl;
        content_identifier = payload->payload.session_payload.content_identifier;

        /* Content identifier is not mandatory for sesion notification */
        if (NULL != content_identifier)
        {
            status =
                APPBASE_GetLocatorTypeFromCU(content_identifier,
                                             &session_pl->loc_type);

            memcpy(session_pl->content_identifier, content_identifier,
                   EPGE_MAX_LOCATOR_URI_LENGTH);
        }
        else
        {
            status = OK;
        }

        if (OK == status)
        {
            session_pl->session_handle = payload->payload.session_payload.identifier;
            session_pl->type = payload->payload.session_payload.session_type;
            session_pl->reason =  payload->payload.session_payload.reason;
            session_pl->data1 = payload->payload.session_payload.data.data1;
            session_pl->data2 = payload->payload.session_payload.data.data2;
            session_pl->last_error = payload->payload.session_payload.last_error;
        }
        else
        {
            EPGE_DBG(("Error while fetching the locator type"));
        }
        break;
#endif

    default:
        break;
    }

    if (OK == status)
    {
        status = APISendSelfEvent(AP_EV_MISC_PPM_EVENT, &ppm_event,
                                sizeof(AP_PL_UNIFIED_PLANNER_EVENT));
        if (OK != status)
        {
            EPGE_DBG(("PPMEventNotificationCallBk : APISendSelfEvent failed"));
        }
    }

    return (PPM_API_STATUS_OK);
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_API_STATUS ReminderPropertyUpdateRespClbk(
                            PPM_API_REQUEST_HANDLE          request_handle,
                            PPM_API_USER_TAG                user_tag,
                            PPM_API_REQUEST_STATUS          request_status,
                            PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
        EPGE_DBG(("ReminderPropertyUpdateRespClbk : request_handle [%ld] request_status[%ld] user_tag[%ld]",
                  request_handle, request_status, user_tag));

        ENGAPIPPMDestroyRequest(request_handle);

        return PPM_API_STATUS_OK;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS UpdateReminderPopUpNotShown(PLANNER_EVENT_DATA *planner_event_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_HELPER_PARAMS ppm_helper_params = {0};
    PPM_API_PARAMETER ppm_params[PPM_UPDATE_REMINDER_PARAMS] = {{0}};

    if (NULL != planner_event_data->content_identifier)
    {
        ppm_params[0].item_indx = 0;
        ppm_params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
        ppm_params[0].params.content_identifier = planner_event_data->content_identifier;

        /* Seting reminder accepted as FALSE which will internally updates 'REMINDER_POPUP_IS_SHOWN' property
         * as FALSE, so will get the same reminder notifiation again.
         */
        ppm_params[1].item_indx = 0;
        ppm_params[1].parameter_type = PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED;
        ppm_params[1].params.is_reminder_accepted = FALSE;

        ppm_helper_params.operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
        ppm_helper_params.client_handle = ppm_client_handle;
        ppm_helper_params.response_clbk = ReminderPropertyUpdateRespClbk;
        ppm_helper_params.ppm_params = (PPM_API_PARAMETER *)ppm_params;
        ppm_helper_params.count = PPM_UPDATE_REMINDER_PARAMS;

        ppm_status = PPM_HELPER_Execute(&ppm_helper_params, &request_handle);

        EPGE_DBG(("UpdateReminderPopUpNotShown : PPM_HELPER_Execute ppm_status[%ld]",
                  ppm_status));
    }

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS PPMReminderNotifier(_in_ ENG_REMINDER_PAYLOAD * reminder_pl)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PLANNER_EVENT_DATA planner_event_data = {0};
    APPLICATION_TYPE app_type = A_NONE;

    EPGE_DBG(("PPMReminderNotifier : content_identifier = [%s] rem_notification_type = [%d]",
              reminder_pl->content_identifier, reminder_pl->rem_notification_type));

    app_type = ENGAPIStatesGetApplicationType();
    if (app_type == A_EPG)
    {
        planner_event_data.content_identifier = reminder_pl->content_identifier;
        planner_event_data.loc_type = reminder_pl->loc_type;
        planner_event_data.event_type = PPM_EVENT_TYPE_REMIND;
        /* extra_data[0] contains reminder notification type */
        planner_event_data.extra_data[0] = (ULONG)reminder_pl->rem_notification_type;

        if (NULL != f_planner_event_notification)
        {
            f_planner_event_notification(&planner_event_data);

            ppm_status = PPM_STATUS_OK;
        }
        else
        {
            /*
             * This is the fix done for the scenario where MW notifies reminder before application registers listener for it.
             *
             * In bootup, EPG registers listeners with MW once widget/girgit resources are loaded which gets delayed
             * sometimes, so expecting to be done in asynchronously. Meantime MW notifies reminder notification, which
             * is not handled (so that further reminder notifications also not sent from MW).
             *
             * Note: This problem observered only in debug selected
             *
             * So if listener not registered from EPG, Appengine updates back to MW(PPM) saying reminder popup not
             * shown to user.
             *
             */
            ppm_status = UpdateReminderPopUpNotShown(&planner_event_data);
        }
    }
    else if (app_type == A_ITV)
    {
        NotifyReminderToITV(reminder_pl);
    }

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS PPMRecordNotifier(_in_ ENG_RECORD_PAYLOAD *record_pl)
{
    XPVR_PROGRAM_INFO prog_info = {0};
    LOCATOR xtv_loc = {0};
    ULONG count = 0;
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PLANNER_EVENT_DATA planner_event_data = {0};
    BOOLEAN notify_epg = FALSE;
    BOOLEAN is_same_xcon = FALSE;
    BOOLEAN is_recording = FALSE;
    BOOLEAN is_same_prog_id = FALSE;

    do
    {
        if (OK !=
            APPBASE_GetLocatorFromCU(record_pl->content_identifier, &xtv_loc))
        {
            EPGE_DBG(("Failed to get LOCATOR from content_identifier [%s]",
                      record_pl->content_identifier));
            break;
        }

        /* Incase of notifications from PPS, don't suppress */
        if (ORIGIN_TYPE_REMOTE_NETWORK == xtv_loc.origin_type)
        {
            notify_epg = TRUE;
            break;
        }

        /* Incase if notifcations from LOCAL, suppress RB record status notifications */
        switch(record_pl->rec_notification_type)
        {
            case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED:
            {
                BOOKING_MODULE_LOCK;
                is_recording = LPS_API_XCtlgIsCurrentlyRecording(&xtv_loc);
                BOOKING_MODULE_UNLOCK;
                XPVR_GetProgramInfo(xtv_loc.loc.xtv_prog_id, &prog_info);
                if(is_recording == TRUE)
                {
                    for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                    {
                        if(f_rec_info[count].rec_xcon == prog_info.rec_xcon[0])
                        {
                            is_same_xcon = TRUE;
                            notify_epg = TRUE;
                            f_rec_info[count].rec_prog_id = xtv_loc.loc.xtv_prog_id;
                            break;
                        }
                        else if(f_rec_info[count].rec_prog_id == xtv_loc.loc.xtv_prog_id)
                        {
                            is_same_prog_id = TRUE;
                            notify_epg = TRUE;
                            f_rec_info[count].rec_xcon = prog_info.rec_xcon[0];
                            break;
                        }
                    }

                    if(is_same_xcon == FALSE && is_same_prog_id == FALSE)
                    {
                        for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                        {
                            if(f_rec_info[count].rec_prog_id == XPROGRAM_ID_ILLEGAL)
                            {
                                f_rec_info[count].rec_xcon = prog_info.rec_xcon[0];
                                f_rec_info[count].rec_prog_id = xtv_loc.loc.xtv_prog_id;
                                notify_epg = TRUE;
                                break;
                            }
                        }
                    }
                }
#ifdef FEATURE_BISS
                BISS_HandleRecordStartNotification(&xtv_loc,prog_info.rec_xcon[0]);
#endif /* FEATURE_BISS */
            }
            break;

            case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED:
                notify_epg = TRUE;
                /* no break, which has to perform below operation also */
            case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED:
            {
                for(count = 0; count < EPGE_MAX_NUM_TUNERS; count++)
                {
                    if(f_rec_info[count].rec_prog_id == xtv_loc.loc.xtv_prog_id)
                    {
#ifdef FEATURE_BISS
                        BISS_ClearBissRecordingServiceState(f_rec_info[count].rec_xcon);
#endif /* FEATURE_BISS */
                        f_rec_info[count].rec_prog_id = XPROGRAM_ID_ILLEGAL;
                        f_rec_info[count].rec_xcon = XCONNECTION_INVALID;
                        notify_epg = TRUE;
                        break;
                    }
                }
            }
            break;

            default:
                break;
        }
    } while (false);

    EPGE_DBG(("PPMRecordNotifier : content_identifier = [%s] rec_notification_type = [%d] " \
              "rec_reason = [%d] notify_epg[%d]", record_pl->content_identifier,
              record_pl->rec_notification_type, record_pl->rec_reason, notify_epg));

    if ((NULL != f_planner_event_notification) && (TRUE == notify_epg))
    {
        planner_event_data.content_identifier = record_pl->content_identifier;
        planner_event_data.loc_type = record_pl->loc_type;
        planner_event_data.event_type = PPM_EVENT_TYPE_RECORD;
        /* extra_data[0] contains record notification type */
        planner_event_data.extra_data[0] = (ULONG)record_pl->rec_notification_type;
        /* extra_data[1] contains record reason */
        planner_event_data.extra_data[1] = (ULONG)record_pl->rec_reason;

        f_planner_event_notification(&planner_event_data);
        ppm_status = PPM_STATUS_OK;
    }

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
static PPM_STATUS PPMUpdateNotifier(_in_ ENG_UPDATE_PAYLOAD *update_pl)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_EVENT_TYPE event_type = PPM_EVENT_TYPE_NONE;
    PLANNER_EVENT_DATA planner_event_data = {0};

    EPGE_DBG(("PPMUpdateNotifier : content_identifier = [%s] event_notification_type = [%d]",
              update_pl->content_identifier,
              update_pl->event_notification_info.event_notification_type));

    if (NULL != f_planner_event_notification)
    {
        if (PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED ==
            update_pl->event_notification_info.event_notification_type)
        {
            event_type = PPM_EVENT_TYPE_PROPERTY_CHANGED;
            /* extra_data[1] contains property type which got changed */
            planner_event_data.extra_data[1] =
                update_pl->event_notification_info.data.property_changed;
        }
        else
        {
            if (PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED ==
                update_pl->event_notification_info.event_notification_type)
            {
                event_type = PPM_EVENT_TYPE_BOOKED;
            }
            else
            {
                event_type = PPM_EVENT_TYPE_CANCELLED;
            }
            /* extra_data[1] contains booking type */
            planner_event_data.extra_data[1] = update_pl->event_notification_info.data.booking_type.type;
            /* extra_data[2] contains booking recurrence */
            planner_event_data.extra_data[2] = update_pl->event_notification_info.data.booking_type.recurrence;
            /* extra_data[3] contains booking stragtegy */
            planner_event_data.extra_data[3] = update_pl->event_notification_info.data.booking_type.strategy;
        }

        planner_event_data.content_identifier = update_pl->content_identifier;
        planner_event_data.loc_type = update_pl->loc_type;
        planner_event_data.event_type = event_type;
        /* extra_data[0] contains update notification type */
        planner_event_data.extra_data[0] = (ULONG)update_pl->event_notification_info.event_notification_type;

        f_planner_event_notification(&planner_event_data);

        ppm_status = PPM_STATUS_OK;
    }

    return ppm_status;
}

/*-----------------------------------------------------------------------------------------------*/
#if (defined FEATURE_IP_PDL || defined FEATURE_SYNC_AND_GO)
static PPM_STATUS PPMSessionNotifier(_in_ ENG_SESSION_PAYLOAD *session_pl)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PLANNER_EVENT_DATA planner_event_data = {0};

    EPGE_DBG(("PPMSessionNotifier : content_identifier = [%s] handle = [%d] session_type = [%d] reason = [%d]",
              session_pl->content_identifier, session_pl->session_handle, session_pl->type, session_pl->reason));


    /* Process session notification in PPM, for silent purchase and session playback */
    PPM_HandleSessionNotification(session_pl->content_identifier,
                                  session_pl->type, session_pl->reason,
                                  session_pl->session_handle);

    planner_event_data.content_identifier = session_pl->content_identifier;
    planner_event_data.loc_type = session_pl->loc_type;
    planner_event_data.event_type = PPM_EVENT_TYPE_SESSION_STATUS;
    /* extra_data[0] contains session type */
    planner_event_data.extra_data[0] = (ULONG)session_pl->type;
    /* extra_data[1] contains session notification reason */
    planner_event_data.extra_data[1] = (ULONG)session_pl->reason;
    /* extra_data[2] contains session last error */
    planner_event_data.extra_data[2] = (ULONG)session_pl->last_error;
    /* extra_data[3] contains session data1 */
    planner_event_data.extra_data[3] = session_pl->data1;
    /* extra_data[4] contains session data2 */
    planner_event_data.extra_data[4] = session_pl->data2;

    if (NULL != f_planner_event_notification)
    {
        f_planner_event_notification(&planner_event_data);
        ppm_status = PPM_STATUS_OK;
    }
    return ppm_status;
}
#endif

static void NotifyReminderToITV(_in_ ENG_REMINDER_PAYLOAD * reminder_pl)
{
    LOCATOR xtvlocator = {0};
    BOOLEAN itv_notify_reminder = FALSE;
    ULONG reason = AP_EV_XCATALOG_NOTIFY_REMIND;
    APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA data = {{0}};

    APPBASE_GetLocatorFromCU(reminder_pl->content_identifier, &xtvlocator);

    itv_notify_reminder = ENGAPIAppStateIsITVReminderNotificationEnabled();
    if ((reminder_pl->rem_notification_type == PPM_API_REMINDER_NOTIFICATION_TYPE_REMINDER)
        && (itv_notify_reminder == TRUE))
    {
        EPGE_DBG(("NotifyReminderToITV: Reminder notified to ITV App"));
        GetXTVReminderInfoToNotifyInteractive(
                    &xtvlocator,
                    &data);

        APPMGRInvokeOperation(APPMGR_CB_BOOK_SIGNALITVREMINDER, (void *)&data);
    }
    else
    {
        ENGAPIAppStateSetReminderLocator(&xtvlocator);
        if (reminder_pl->rem_notification_type == PPM_API_REMINDER_NOTIFICATION_TYPE_TUNE)
        {
            reason = AP_EV_XCATALOG_NOTIFY_AUTO_TUNE;
        }
        else
        {
            reason = AP_EV_XCATALOG_NOTIFY_REMIND;
        }
        EPGE_DBG(("NotifyReminderToITV: Shutdown ITV App - Reason[0x%x] ", reason));
        ENGAPIAppStateSetLastITVExitEvent(reason);
        ApplicationExitInteractive();
    }
}

static STATUS GetXTVReminderInfoToNotifyInteractive(
    _in_ LOCATOR *event_locator,
    _out_ APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA *data)
{
    STATUS                  xstatus                     = XSTATUS_ERROR;
    SCHEDULE_EVENT          event_info                  = {{0}};
    static UBYTE            event_name[APPMGR_MAX_EVENT_NAME_LEN] = {0};
    USHORT                  event_name_size         =APPMGR_MAX_EVENT_NAME_LEN;
    DVB_SERVICE_INFO        serv_info                   = {0};
    AUTO_TUNE_OPTION        auto_tune_option            = REMIND;
    XTV_BOOKING_TYPE        booking_type                = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL                   is_auto_tune                = XFALSE;
    UBYTE                   si_data                     = 0;
    UBYTE                   si_flags                        = 0;

    xstatus = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(event_locator, &event_info);
    xstatus |= ENGAPIXtvEimGetXTVEventName(event_locator, XFALSE, event_name,
                                                          &event_name_size);

    xstatus |= ENGAPIXtvEimGetXTVEventServiceInfo(event_locator, &serv_info);

    if(xstatus == OK)
    {
        data->event = event_info.evt_grid_item;
        data->event.event_name = event_name;
        data->service_ref = serv_info.serv_ref;

        si_data = event_info.evt_grid_item.event_content;

        ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

        if(si_flags & CONTENT_BIT_PPV_FLAG)
        {
            data->flags = APPMGR_BOOK_PPV_EVENT;
        }

        xstatus = STORAGE_GetAutoTuneOption(&auto_tune_option);
        if((xstatus == OK) && (auto_tune_option == AUTO_TUNE))
        {
            is_auto_tune = XTRUE;
        }
        else
        {
            xstatus = ENGAPIXtvEimGetXTVEventBookingType(event_locator, &booking_type);
            if (XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND == booking_type)
            {
                is_auto_tune = XTRUE;
            }
        }

        if(is_auto_tune == XTRUE)
        {
            data->flags |= APPMGR_BOOK_PREFER_AUTO_TUNE;
        }
    }

    return xstatus;
}
#endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */

