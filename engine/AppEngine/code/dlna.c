/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for DLNA Module                    *
*  File Name           :  dlna.c                                              *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Home N/w device discovery    *
*                         and browsing the media content there in.            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "ums_common.h"
#include "ums_bm.h"
#include "ums_cat.h"
#ifndef FEATURE_EMD_SUPPORT
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "ums_srs_dm_cbs.h"
#include "ums_srs.h"
#include "ums_srs_dm.h"
#else
#include "ums_srs_dm_cbs_dp.h"
#include "ums_srs_dm_dp.h"
#endif

    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Middleware specific headers */
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "api_srs.h"
#include "apidbm.h"
#include "apidld.h"
#include "apidlddg.h"
#include "apicontext.h"
#include "api_ffs.h"

#include "locator.h"
#include "service_common.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "navigator_internal.h"

#ifdef ENABLE_METADATA_AGGREGATOR
#include "magif.h"
#endif /* ENABLE_METADATA_AGGREGATOR */

/* CMC */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_xml.h"
#include "cmc_util.h"
#include "content_util.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"


/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"

/* AppEngine Specific */
#include "appbase.h"
#ifdef FEATURE_DATA_RETRIEVER
#include "dataretriever.h"
#endif
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dlna.h"
#include "diagnostics.h"
#include "navt_port.h"
#include "navtools.h"
#include "system.h"
#include "remotebook.h"
#include "dvbsim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "clientdef.h"

/*For Logger*/
#include "appenglog.h"

#ifdef FEATURE_MRDVR_SRS_CLIENT
#include "ucos.h"
#include "apimdm.h"
#include "mdm.h"
#endif


/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DLNA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif



/********************************* Local Macros *******************************/

#define DLNA_MAX_PARAM_BAG_SIZE (4)
#define MAX_DLNA_BROWSE_SESSIONS_SUPPORTED (MAX_DLNA_BROWSE_REQUESTS_SUPPORTED)
#define MAX_RS_ID_LEN (50)
#define MAX_OBJECT_ID_STR_LEN   (17)
#define MAX_EVENT_REF_STR_LEN (64)

/********************************* Local Structures ***************************/

/* Record schdule create state */
typedef enum _RECORD_SCHEDULE_STATE
{
    RECORD_SCHEDULE_INVALID_BOOKING_STATE,
    RECORD_SCHEDULE_BOOKING_SUCCESS,
    RECORD_SCHEDULE_SEIRES_BOOKING_SUCCESS
} RECORD_BOOKING_STATE;

typedef struct _ENG_DLNA_PARAM_BAG
{
    PARAMBAG_PARAMETER_BAG handle;
    PARAMBAG_BAG_PARAMETER params[DLNA_MAX_PARAM_BAG_SIZE];
    ULONG n_params;
} ENG_DLNA_PARAM_BAG;

typedef struct _ENG_DLNA_DEVICE_DISCOVERY_INFO
{
    NAV_OPERATION_HANDLE session_handle;
    PARAMBAG_PARAMETER_BAG param_bag_handle;
    NAV_DISCOVERY_TYPE discovery_type;
} ENG_DLNA_DEVICE_DISCOVERY_INFO;

typedef struct _ENG_DLNA_DEVICE_DISCOVERY_SESSION_LIST
{
    USHORT no_of_active_sessions;
    ENG_DLNA_DEVICE_DISCOVERY_INFO session_info[MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED];
} ENG_DLNA_DEVICE_DISCOVERY_SESSION_LIST;

typedef struct _ENG_DLNA_BROWSE_SESSION_INFO
{
    NAV_OPERATION_HANDLE session_handle;
    PARAMBAG_PARAMETER_BAG param_bag_handle;
    BOOLEAN is_updated;
} ENG_DLNA_BROWSE_SESSION_INFO;

typedef struct _ENG_DLNA_BROWSE_SESSION_LIST
{
    USHORT no_of_active_sessions;
    ENG_DLNA_BROWSE_SESSION_INFO session_info[MAX_DLNA_BROWSE_SESSIONS_SUPPORTED];
} ENG_DLNA_BROWSE_SESSION_LIST;

typedef struct _ENG_DLNA_PLAYLIST_QUERY_RESPONSE{
    BOOLEAN in_use;
    ULONG session_handle;
    NAV_PLYALIST_CALLBACK_DATA nav_callback_data;
}ENG_DLNA_PLAYLIST_QUERY_RESPONSE;

#ifdef FEATURE_MRDVR_SRS_CLIENT
typedef struct
{
    UBYTE device_udn[NAV_MAX_UDN_LEN];
}ENG_DLNA_BOOKING_SERVER_DETAILS;

#define MAX_DLNA_RECORD_SCHEDULE_REQUEST (1)

typedef struct _ENG_DLNA_RECORD_SCHEDULE_DETAILS
{
    PARAMBAG_PARAMETER_BAG      param_bag_handle;
    NAV_USER_COOKIE             user_ctx;
    NAV_INT32                   upnp_status_code;
    XTV_BOOKING_TYPE            booking_type;
    LOCATOR                     src_locator;
    ULONG                       xtv_prog_id;
    ULONG                       series_id;
    ULONG                       signup_id;
    RECORD_BOOKING_STATE        booking_state;
    XTV_EVENT_CANCEL_OPTION     cancel_option;
    BOOLEAN                     is_response_received;
} ENG_DLNA_RECORD_SCHEDULE_DETAILS;

#define PROG_ID_PREFIX                  "XPRG:"
#define DVB_TRIPLET_STRING              "%hu,%hu,%hu,%hu"
#define NUM_MAG_PROPERTY                (2)
#endif /* FEATURE_MRDVR_SRS_CLIENT */

/*************************** Static Data **************************************/
static ENG_DLNA_STB_SELF_CONFIGURATION f_dlna_self_config;

static ENG_DLNA_DEVICE_DISCOVERY_SESSION_LIST f_dev_discovery_session_list;
static ENG_DLNA_BROWSE_SESSION_LIST f_browse_session_list;
static ENG_DLNA_PLAYLIST_QUERY_RESPONSE f_playlist_query_response[MAX_DLNA_BROWSE_REQUESTS_SUPPORTED];
static NAV_USER_COOKIE f_browse_user_context;
static NAV_USER_COOKIE f_setparam_user_context;
static NAV_PARTIAL_DEVICE_INFO f_partial_dev_info; /* Used to set Dev Info to Navigator APIs using Parambag. */

static ENG_DLNA_BROWSE_RESULT f_browse_result[MAX_DLNA_BROWSE_REQUESTS_SUPPORTED];
static ENG_DLNA_DEVICE_LIST f_dlna_device_list[MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED];

/* Function pointers registered for Device discovery / Browser request call backs.*/
static BrowseResponseHandler f_browser_response_handler;
static DeviceUpdateHandler f_device_update_handler;
static DeviceDiscoveryStatusHandler f_device_discovery_status_handler;
static PlaylistQueryResponseHandler f_playlist_query_reponse_handler;

#ifdef FEATURE_MRDVR_SRS_CLIENT
static ENG_DLNA_BOOKING_SERVER_DETAILS  f_booking_server;
static ENG_DLNA_RECORD_SCHEDULE_DETAILS f_record_schedule_info[MAX_DLNA_RECORD_SCHEDULE_REQUEST];
static NAV_USER_COOKIE                  f_user_ctx = 0;
static NAV_USER_COOKIE                  f_user_ctx_aggregate = 0;
#endif  /* FEATURE_MRDVR_SRS_CLIENT */

/****************************Static Functions Declaration *********************/
static NAV_API_STATUS NavDeviceDiscoveryStatusClBk(_in_ NAV_OPERATION_HANDLE session_handle,
                                         _in_ NAV_ULONG device_number,
                                         _in_ NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                         _in_ NAV_API_TYPE api_type,
                                         _in_ NAV_USHORT upnp_error_code);

static NAV_API_STATUS NavBrowseResponseClBk(_in_ NAV_OPERATION_HANDLE session_handle,
                                          _in_ void *browse_response,
                                          _in_ NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                          _in_ NAV_API_TYPE api_type,
                                          _in_ NAV_INT32 upnp_error_code,
                                          _in_ NAV_USER_COOKIE user_ctx);

static NAV_API_STATUS NavSessionPropertiesClBk(_in_ NAV_SESSION_TYPE session_type,
                                          _in_ NAV_OPERATION_HANDLE  session_handle,
                                          _in_ NAV_SESSION_PROPERTY *properties,
                                          _in_ NAV_USHORT num_properties_requested);

static STATUS HandleDeviceDiscoveryStatus(_in_ void *payload);

static STATUS HandleBrowseRequestResponse(_in_ void *payload);
static STATUS HandleSessionPropertyQueryResponse(_in_ void *payload);
static STATUS ProcessDeviceRetrieveList(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload);
static STATUS ProcessDeviceAdded(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload);

static STATUS ProcessDeviceRemoved(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload);

static STATUS ProcessDeviceUpdated(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload);

static void NotifyDeviceDiscoveryStatus(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld,
                            _in_ ENG_DLNA_DEVICE_DISCOVERY_STATUS discovery_status);

static void NotifyDeviceUpdate(_in_ ULONG session_handle,
                        _in_ NAV_DEVICE_NOTIFY_TYPE device_update,
                        _in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static void NotifyBrowseResponse(_in_ NAV_OPERATION_HANDLE browse_session_handle,
                                 _in_ USHORT result_slot);

static ENG_DLNA_STATUS GetSessionProperty(_in_ NAV_SESSION_TYPE session_type,
                                _in_ ENG_DLNA_SESSION_PROP_QUERY_PARAMS *prop_data);

static STATUS RequestDeviceInfo(_in_ NAV_OPERATION_HANDLE discovery_session_handle,
                        _in_ NAV_USHORT device_number,
                        _in_ NAV_DEVICE_INFO_REQUEST_TYPE req_type,
                        _out_ void *dev_info,
                        _in_ ULONG info_size);

static STATUS StartDeviceDiscovery(_in_ PARAMBAG_PARAMETER_BAG param_bag_handle,
                                   _out_ ULONG *session_handle);

static STATUS AddDeviceToList(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
                        _in_ ULONG session_handle);

static STATUS RemoveDeviceFromList(_in_ ULONG device_id, _in_ ULONG session_handle,
                            _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS UpdateDeviceInList(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
                        _in_ ULONG session_handle);

static USHORT GetDeviceListSize(_in_ ULONG session_handle);

static ENG_DLNA_STATUS GetPartialDeviceInfoWithUDN(_in_ UBYTE *udn,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS GetPartialDeviceInfoWithID(_in_ ULONG device_id,
                        _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS GetPartialDeviceInfoAtIndex(_in_ ULONG session_handle,
            _in_ USHORT list_index, _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS GetPartialDeviceInfoFromUDN(_in_ ULONG session_handle, _in_ UBYTE *udn,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS FindDeviceInList(_in_ ULONG session_handle, _in_ ULONG device_number,
                                  _out_ USHORT *list_index);

#ifdef FEATURE_MRDVR_SRS_CLIENT
static ENG_DLNA_STATUS SetCreateRSParameters(_in_ ULONG param_bag_handle);
static XTV_BOOKING_STATUS ConvertNAVStatusToBookingStatus(NAV_INT32 upnp_status_code);
static void ConvertNAVStatusToBookingFailureReasonCode(
                                    NAV_INT32                   upnp_status_code,
                                    BOOKING_FAILURE_REASON_CODE *reason);

static NAV_API_STATUS NAVCreateRecordScheduleResponseCb(
                                NAV_CREATE_REC_SCHED_RESPONSE   *rs_response,
                                NAV_INT32                       upnp_status_code,
                                NAV_USER_COOKIE                 user_ctx);
static NAV_API_STATUS NAVDeleteRecordScheduleResponseCb(
                                            NAV_INT32       upnp_status_code,
                                            NAV_USER_COOKIE user_ctx);

static STATUS GetFreeRecordScheduleSlot(UBYTE *record_schedule_index);

static NAV_USER_COOKIE GetUniqueNavigatorUserContext(void);

static UBYTE GetRecordScheduleInfoIndex(NAV_USER_COOKIE  user_ctx);

static UBYTE GetRecordScheduleInfoIndexFromXTVProgID(ULONG  xtv_prog_id);

static STATUS GetRecordScheduleInfoIndexFromSignupID(ULONG  signup_id, UBYTE *record_schedule_index);

static void UpdateNavigatorRequestInfo(NAV_USER_COOKIE          user_ctx,
                                       LOCATOR                  *src_locator,
                                       XTV_BOOKING_TYPE         booking_type,
                                       PARAMBAG_PARAMETER_BAG   param_bag_handle,
                                       NAV_INT32                upnp_status_code);

static STATUS UpdateNavigatorResponse(NAV_USER_COOKIE user_ctx,
                                      NAV_INT32       upnp_status_code,
                                      BOOLEAN         *is_request_processed);

static void ResetRecordScheduleInfo(UBYTE record_schedule_index);

static void NotifyRecordScheduleStatus(
                    PL_ENG_DLNA_RECORD_SCHEDULE_STATUS *record_schedule_pl);

static void MapSRSCancelOptionFromXTVEventCancelOption(
                                XTV_EVENT_CANCEL_OPTION xtv_cancel_option,
                                SRS_CANCEL_OPTION       *srs_cancel_option);
static BOOLEAN IsBookingServerAvailable(void);
#endif  /* FEATURE_MRDVR_SRS_CLIENT */

#ifdef ENABLE_METADATA_AGGREGATOR
static void AggregationCompletedCallback(struct mag_aggregate_info *self,
                     MAG_AGGREGATE_STATUS aggregation_status);
static STATUS TriggerMagAggregateItem(UBYTE record_schedule_index, BOOLEAN insert);
static STATUS FetchEventRefFromXtvEventLocator(_in_ LOCATOR *loc, _out_ DVB_EVENT_REF *event_ref);
#endif

static void ClearDeviceList(_in_ ULONG session_handle);

static void ResetParameterBag(_in_ ENG_DLNA_PARAM_BAG *param_bag);

static void FreeBrowseResultSlots(_in_ ULONG session_handle);

static ENG_DLNA_STATUS GetLocatorFromHNDObject(ENG_DLNA_HND_OBJECT_LOC *loc, NAV_OBJECT *nav_obj);

static ENG_DLNA_STATUS CacheDeviceDiscoverySessionInfo(ENG_DLNA_DEVICE_DISCOVERY_INFO *session_info);

static void ResetDeviceDiscoverySessionInfo(_in_ USHORT session_index);

static ENG_DLNA_STATUS GetDeviceDiscoverySessionIndex(ULONG session_handle, USHORT *session_index);

static ENG_DLNA_STATUS SetBrowseSessionParameters(_in_ ULONG param_bag_handle,
    _in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings);

static ENG_DLNA_STATUS CacheBrowseSessionInfo(ENG_DLNA_BROWSE_SESSION_INFO *session_info);

static void ResetBrowseSessionInfo(_in_ USHORT session_index);

static ENG_DLNA_STATUS GetFreeBrowseResultSlot (USHORT *slot_num);

static ENG_DLNA_STATUS GetBrowseResultSlot(ULONG session_handle, ULONG user_context, USHORT *slot_num);

static ENG_DLNA_STATUS GetBrowseSessionIndex(ULONG session_handle, USHORT *session_index);

static ENG_DLNA_STATUS FillParameterBag(_in_ ENG_DLNA_PARAM_BAG *param_bag,
                                        _in_ PARAMBAG_PARAM_TYPE param_type,
                                        _in_ PARAMBAG_PARAM_DATATYPE data_type,
                                        _in_ void *param_data,
                                        _in_ ULONG data_size);
static ENG_DLNA_STATUS GetFreePlaylistQueryResponseSlot(_out_ USHORT *slot_num);

static ENG_DLNA_STATUS GetPlaylistQueryResponseSlot(_in_ ULONG session_handle,_out_ USHORT *slot_num);

static void NotifyPlayListQueryResponse(ULONG session_handle,
        _in_ NAV_PROPERTY_QUERY_STATUS query_status, _in_ NAV_PLYALIST_CALLBACK_DATA *nav_callback_data);

static void FreePlaylistQueryResponseSlot(_in_ ULONG session_handle);

static ENG_DLNA_STATUS SetPlaylistQueryParams(_out_ NAV_PLYALIST_PARAMETERS *nav_playlist_params,
 _in_ PLAYLIST_QUERY_PARAMS *playlist_query_params);

static ENG_DLNA_STATUS SetDLNASettingsToParambag(_in_ ENG_DLNA_SETTINGS *dlna_settings,
                _in_out_ ENG_DLNA_PARAM_BAG *eng_param_bag);

/* Device discovery related static function */
static STATUS GetDeviceDiscoveryFilters(_in_ USHORT dev_filter_type, _out_ NAV_DEVICE_FILTER *nav_device_filter);

#ifdef ENABLE_MR_DVR_CLIENT
/* Browse related static functions */
static STATUS GetBrowseResultObjectProperties(_in_ USHORT browse_slot);

static STATUS GetParameterFromNavTools(_in_ ULONG mrdvr_resp_handle, _in_ USHORT obj_count,
    _in_ NAVT_REQ_PROPERTY_TYPE property_type, _in_ NAVT_REQ_PROPERTY_DATA_TYPE data_type,
    _out_ void* property_value);

static STATUS GetNavObjectType(_in_ NAV_UBYTE *upnp_class, _out_ NAV_OBJECT_TYPE *obj_type);

#ifdef DLNA_BROWSE_RESULT_DEBUG
/* Function to print the browsed result values.*/
static void PrintBrowseResult(_in_ USHORT browse_slot);
#endif
#endif  /*  ENABLE_MR_DVR_CLIENT    */

static NAV_AUTHENTICATION_TYPE GetNavAuthTypeFromEngineType(
                            _in_ ENG_DLNA_AUTHENTICATION_TYPE eng_auth_type);

static NAV_SERVER_TYPE GetNavServerTypeFromEngineType(_in_ USHORT engine_type);

static void GetDeviceAuthenticationSettings(
                   _in_out_ NAV_PARAM_AUTHENTICATION_SETTINGS *auth_setting);

static ENG_DLNA_STATUS GetPartialDeviceInfoWithDrmDeviceId(_in_ UBYTE *drm_device_id,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static STATUS RequestSeriesInfoMetaData(_in_ NAV_USER_COOKIE user_ctx, _in_ LOCATOR *locator);

static STATUS FormGroupEventLocatorForHomeNetwork(_in_ ULONG series_id, _in_ ULONG signup_id, _out_ LOCATOR *group_loc);

static STATUS GetDevDiscoverySettings(_out_ ENG_DLNA_CLIENT_SETTINGS *client_dlna_settings,
                                _out_ ENG_DLNA_SETTINGS *dlna_settings, _out_ ENG_DLNA_DISCOVERY_FAILURE_REASON *reason);

static void CopyPartialDeviceInfo(_in_ NAV_DEVICE *p_device,
                                  _out_ NAV_PARTIAL_DEVICE_INFO *p_partial_dev);

/*****************************EXTERNAL FUNCTIONS *******************************/
STATUS ENGAPIDLNAConfigureDLNASettings(_in_ ENG_DLNA_SETTINGS *dlna_settings)
{
    STATUS status = ERROR;
    ENG_DLNA_PARAM_BAG eng_param_bag = {0};
    NAV_API_STATUS  navi_status = NAV_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    PARAMBAG_API_STATUS parambag_api_status = PARAMBAG_STATUS_NOT_OK;

    if (dlna_settings != NULL)
    {
        parambag_api_status = PARAMBAG_API_Create(&eng_param_bag.handle);

        if (PARAMBAG_STATUS_OK == parambag_api_status)
        {
            if (((DLNA_COMMIT_USER_AGENT | DLNA_COMMIT_DEVICE_FILTER |
                DLNA_COMMIT_AUTHENTICATION_SETTINGS) & dlna_settings->commit_mask) !=
                DLNA_COMMIT_NONE)
            {
                 dlna_status = SetDLNASettingsToParambag(dlna_settings, &eng_param_bag);
            }

            if (ENG_DLNA_OK == dlna_status)
            {
                navi_status = NAVIGATOR_API_SetCommonParameters(eng_param_bag.handle);
                EPGE_DBG(("ENGAPIDLNAConfigureDLNASettings: NAVIGATOR_API_SetCommonParameters navi_status: [%d] ", navi_status));

                if (NAV_STATUS_OK == navi_status)
                {
                    status = OK;
                    EPGE_DBG(("ENGAPIDLNAConfigureDLNASettings: success "));
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIDLNAConfigureDLNASettings: Failed. navi_status[%d] ", navi_status));
                }
            }

            PARAMBAG_API_ParameterBagDestroy(eng_param_bag.handle);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNAConfigureDLNASettings: Parambag creation Failed"));
        }
    }

    EPGE_DBG(("ENGAPIDLNAConfigureDLNASettings: return status [%d]", status));

    return status;
}

STATUS ENGAPIDLNAQuerySessionProperties(_in_ ENG_DLNA_SESSION_PROP_QUERY_PARAMS *params)
{
    STATUS status = ERROR;
    USHORT free_slot = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;

    EPGE_DBG(("ENGAPIDLNAQuerySessionProperties: "));
    if (params != NULL)
    {
        /* Check whether there exists an active Playlist Query, in process.
           Multiple playlist queries shouldn't be allowed for the same browse session. */
        dlna_status = GetPlaylistQueryResponseSlot(params->session_handle, &free_slot);

        if (dlna_status != ENG_DLNA_OK)
        {
            dlna_status = GetSessionProperty(NAV_SESSION_TYPE_BROWSE_SESSION,
                params);
            if ((dlna_status == ENG_DLNA_OK) || (dlna_status == ENG_DLNA_ASYNC))
            {
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("GetSessionProperty() Failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNAQuerySessionProperties: Multiple playlist queries "
                "made for the same browse session. Only one query is allowed at a point of time."));
        }
    }

    EPGE_DBG(("ENGAPIDLNAQuerySessionProperties: return status [%d]", status));
    return status;
}


void ENGAPIDLNARegisterPlaylistQueryResponseHandler(_in_ PlaylistQueryResponseHandler handler)
{
    f_playlist_query_reponse_handler = handler;
}

static STATUS GetDevDiscoverySettings(_out_ ENG_DLNA_CLIENT_SETTINGS *client_dlna_settings,
                      _out_ ENG_DLNA_SETTINGS *dlna_settings, _out_ ENG_DLNA_DISCOVERY_FAILURE_REASON *reason)
{
    STATUS status = ERROR;
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
    USHORT clnt_dscr_idx = 0;
#endif
    status = CLIENT_GetDLNADevDiscoverySettings(client_dlna_settings);
    EPGE_DBG(("GetDevDiscoverySettings: CLIENT_GetDLNADevDiscoverySettings status: [%d]", status));

    if (status == OK)
    {
    /*Append the household filter to the device description*/
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        *reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_DOMAIN_ID_UNAVAILABLE;
        for(clnt_dscr_idx = 0;
            ((clnt_dscr_idx < client_dlna_settings->n_device_filters) &&
             (clnt_dscr_idx < NAV_MAX_NUM_OF_DEVICE_FILTERS));
            clnt_dscr_idx++)
        {
            status |= SYSTEM_InsertDomainIdIntoBuffer(
                        dlna_settings->client_settings.device_description[clnt_dscr_idx],
                        client_dlna_settings->device_description[clnt_dscr_idx],
                        NAV_MAX_DEVICE_FILTER_LEN);
        }
        dlna_settings->client_settings.n_device_filters = client_dlna_settings->n_device_filters;
#else
        memcpy(&dlna_settings->client_settings, client_dlna_settings, sizeof(ENG_DLNA_CLIENT_SETTINGS));
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED*/
    }

    if (status == OK)
    {
        *reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_NONE;
    }

    EPGE_DBG(("GetDevDiscoverySettings: status: [%d]", status));
    return status;
}

STATUS ENGAPIDLNAStartDeviceDiscovery(_in_ NAV_DISCOVERY_TYPE dev_type, _in_ USHORT dev_filter_type,
                            _out_ ULONG *session_handle, _out_ ENG_DLNA_DISCOVERY_FAILURE_REASON *reason)
{
    STATUS status = ERROR;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    ENG_DLNA_PARAM_BAG eng_param_bag; /* memset to '0' later, to avoid Klocwork warning. :( */
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_OK;
    ENG_DLNA_CLIENT_SETTINGS client_settings = {{{0,},},};
    ENG_DLNA_DEVICE_DISCOVERY_INFO discovery_session_info = {0};
    NAV_DEVICE_FILTER nav_device_filter = {0};
    ENG_DLNA_SETTINGS dlna_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIDLNAStartDeviceDiscovery"));
    EPGE_DBG(("ENGAPIDLNAStartDeviceDiscovery: device_type[%d], filter_type[%x] ",
                       dev_type, dev_filter_type));

    if ((session_handle != NULL) && (reason != NULL) &&
        (f_dev_discovery_session_list.no_of_active_sessions < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED))
    {
        memset(&eng_param_bag, 0, sizeof(ENG_DLNA_PARAM_BAG));

        /* Initialise reason */
        *reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN;

        /* Create the Parameter Bag, to be set with Navigator for Device Discovery. */
        param_bag_status = PARAMBAG_API_Create(&eng_param_bag.handle);

        status = GetDevDiscoverySettings(&client_settings, &dlna_settings, reason);
        EPGE_DBG(("ENGAPIDLNAStartDeviceDiscovery: GetDevDiscoverySettings status=0x%X reason= %d", status, *reason));

        if (OK == status)
        {
            status = GetDeviceDiscoveryFilters(dev_filter_type, &nav_device_filter);
        }

        EPGE_DBG(("ENGAPIDLNAStartDeviceDiscovery: Number of filters set = %d status=0x%X",
                    nav_device_filter.number_of_device_filters, status));

        if ((PARAMBAG_STATUS_OK == param_bag_status) && (OK == status))
        {
            EPGE_DBG(("ENGAPIDLNAStartDeviceDiscovery: device_description[%s], "
                "device_filters[%d], discovery_timeout[%d]", client_settings.device_description,
                client_settings.n_device_filters, client_settings.discovery_timeout));

            /* Fill the input parameters in the Parameter Bag.
              * FillParameterBag() sets the parameters with PARAMBAG component,
              * on filling the DLNA_MAX_PARAM_BAG_SIZE parameters.
              */
            dlna_status = FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_DISCOVERY_TIMEOUT,
                PARAMBAG_PARAM_DATATYPE_INT, &client_settings.discovery_timeout, sizeof(ULONG));

            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE,
                PARAMBAG_PARAM_DATATYPE_INT, &f_dlna_self_config.device_type, sizeof(ULONG));

            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE,
                PARAMBAG_PARAM_DATATYPE_INT, &dev_type, sizeof(ULONG));

            /* Set the device filter with navigator. */
            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER,
                PARAMBAG_PARAM_DATATYPE_AGGREGATE, &nav_device_filter, sizeof(nav_device_filter));

            if (ENG_DLNA_OK == dlna_status)
            {
                /* If there are any unset params, Set parameters with PARAMBAG component. */
                if (eng_param_bag.n_params > 0)
                {
                    param_bag_status = PARAMBAG_API_SetParameter(eng_param_bag.handle,
                                            eng_param_bag.params, eng_param_bag.n_params);
                }

                if (PARAMBAG_STATUS_OK == param_bag_status)
                {
                    status = StartDeviceDiscovery(eng_param_bag.handle, session_handle);
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIDLNAStartDeviceDiscovery: Failed to set Parameters"
                        " .param_bag_status [%d]", param_bag_status));
                }
            }
            else
            {
                status = ERROR;
            }

            if (status == OK)
            {
                discovery_session_info.session_handle = *session_handle;
                discovery_session_info.param_bag_handle = eng_param_bag.handle;
                discovery_session_info.discovery_type = dev_type;
                CacheDeviceDiscoverySessionInfo(&discovery_session_info);
            }
            else
            {
                PARAMBAG_API_ParameterBagDestroy(eng_param_bag.handle);
                EPGE_ERROR_DBG(("ENGAPIDLNAStartDeviceDiscovery:Failed ."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNAStartDeviceDiscovery: ParamBag Creation Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDLNAStartDeviceDiscovery: Exceeded maximum allowed discovery sessions."));
    }

    EPGE_DBG(("ENGAPIDLNAStartDeviceDiscovery: returns [%d] ", status));
    EPGE_EXIT_DBG(("ENGAPIDLNAStartDeviceDiscovery"));
    return status;
}

STATUS ENGAPIDLNAStopDeviceDiscovery(_in_ ULONG session_handle)
{
    STATUS status = ERROR;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIDLNAStopDeviceDiscovery"));

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        nav_status = NAVIGATOR_API_DeviceDiscoveryStop(session_handle);
        /*
        * 1. Clear the list of DLNA devices cached in Engine.
        * 2. Destroy the Parameter bag created for Device Discovery, and reset cached session info.
        */
        if (nav_status == NAV_STATUS_OK)
        {
            ClearDeviceList(session_handle);
            PARAMBAG_API_ParameterBagDestroy(f_dev_discovery_session_list.session_info[session_index].param_bag_handle);
            ResetDeviceDiscoverySessionInfo(session_index);
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNAStopDeviceDiscovery: Failed. nav_status [%d]", nav_status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDLNAStopDeviceDiscovery: Failed. Invalid session handle"));
    }

    EPGE_DBG(("ENGAPIDLNAStopDeviceDiscovery: session_handle[%u] returns [%d]",
        session_handle, status));
    EPGE_EXIT_DBG(("ENGAPIDLNAStopDeviceDiscovery"));
    return status;
}

#ifdef FEATURE_MRDVR_SRS_CLIENT
static BOOLEAN IsBookingServerAvailable(void)
{
    BOOLEAN available = FALSE;
    NAV_DEVICE *device_info = NULL;

    device_info = (NAV_DEVICE*) APIMalloc(sizeof(NAV_DEVICE));
    if (device_info != NULL)
    {
        if (NAV_STATUS_OK == NAVIGATOR_API_GetDeviceInfoByUDN(f_booking_server.device_udn, device_info))
        {
            available = TRUE;
        }
        APIFree(device_info);
    }
    return available;
}

/*This function shall NOT be called by multiple tasks*/
STATUS ENGAPIDLNACreateRecordSchedule(_in_ LOCATOR *loc,
               _in_ XTV_BOOKING_TYPE booking_type, _out_ LONG *create_rs_status)
{
    STATUS status = ERROR;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag_handle = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_CREATE_RS_PARTS rs_parts = {0};
    UBYTE               record_schedule_index = 0;

    EPGE_DBG(("ENGAPIDLNACreateRecordSchedule called"));

    if (NULL == loc)
    {
        EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: Locator passed is NULL"));
        EPGE_DBG(("ENGAPIDLNACreateRecordSchedule Exit. Status: %d, *create_rs_status: %d",status,*create_rs_status));
        return ERROR;
    }

    if (FALSE == IsBookingServerAvailable())
    {
         EPGE_DBG(("ENGAPIDLNACreateRecordSchedule :Booking Server Unavailble"));
        /* Update the booking status as booking server unavailable */
        *create_rs_status = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
        return ERROR;
    }

    /* If Series booking requested with xtv locator (for merge series),
     * locator and booking status will be cached in Record Schedule slot and
     * series id will be requested by DataRetriver from Server box.
     * ENGAPIDLNACreateRecordSchedule() will be called after series id updated.
     */

    EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: booking_type=0x%X LocType=0x%X", booking_type, loc->loc_type));

    if ((XTV_BOOKING_TYPE_SERIES == booking_type) &&
        (LOCATOR_TYPE_XTV_EVENT == loc->loc_type) &&
        (XSTATUS_OK == LPS_API_UTIL_GetXtvProgIdFromCU(loc->content_identifier,
            &loc->loc.xtv_prog_id, sizeof(loc->loc.xtv_prog_id))) &&
        (MAX_DLNA_RECORD_SCHEDULE_REQUEST == GetRecordScheduleInfoIndexFromXTVProgID(loc->loc.xtv_prog_id)))
    {
        if (OK == GetFreeRecordScheduleSlot(&record_schedule_index))
        {
            f_record_schedule_info[record_schedule_index].src_locator = *loc;
            f_record_schedule_info[record_schedule_index].xtv_prog_id = loc->loc.xtv_prog_id;
            f_record_schedule_info[record_schedule_index].booking_type = XTV_BOOKING_TYPE_SERIES;
            f_record_schedule_info[record_schedule_index].booking_state = RECORD_SCHEDULE_BOOKING_SUCCESS;

            if (OK == RequestSeriesInfoMetaData(f_record_schedule_info[record_schedule_index].user_ctx, loc))
            {
                EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: Waiting for Data retriever callback for getting Series Id"));
                return OK;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNACreateRecordSchedule: RequestSeriesInfoMetaData: failed"));

                /* Reset the request slot */
                ResetRecordScheduleInfo(record_schedule_index);
            }
        }
    }

    if ((loc->loc_type == LOCATOR_TYPE_DVB_EVENT) ||
        (loc->loc_type == LOCATOR_TYPE_XTV_EVENT))
    {
        param_bag_status = PARAMBAG_API_Create(&param_bag_handle);
        if(param_bag_status == PARAMBAG_STATUS_OK)
        {
            dlna_status = SetCreateRSParameters(param_bag_handle);
            EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: SetCreateRSParameters status: %d",dlna_status));
        }

        if (dlna_status == ENG_DLNA_OK)
        {
            if (loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
            {
                EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: Event Ref to be booked: <%d,%d,%d,%d>",
                                                   loc->loc.evt_ref.original_network_id,
                                                   loc->loc.evt_ref.transport_stream_id,
                                                   loc->loc.evt_ref.service_id,
                                                   loc->loc.evt_ref.event_id));

                rs_parts.rs_type = NAV_RECORD_SCHEDULE_PROG_CODE;

                rs_parts.rs_parts.prog_code_parts.booking_type = NAV_BOOKING_TYPE_RECORD;
                rs_parts.rs_parts.prog_code_parts.pc_type = NAV_RS_PROG_CODE_EVENT;

                rs_parts.rs_parts.prog_code_parts.pc_details.evt_locator.network_id = loc->loc.evt_ref.original_network_id;
                rs_parts.rs_parts.prog_code_parts.pc_details.evt_locator.ts_id = loc->loc.evt_ref.transport_stream_id;
                rs_parts.rs_parts.prog_code_parts.pc_details.evt_locator.service_id = loc->loc.evt_ref.service_id;
                rs_parts.rs_parts.prog_code_parts.pc_details.evt_locator.event_id = loc->loc.evt_ref.event_id;

                if (OK != (status = GetFreeRecordScheduleSlot(&record_schedule_index)))
                {
                    EPGE_ERROR_DBG(("No user context available"));
                    status = ERROR;
                }
            }
            else if (loc->loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                /* Check the prog ID is already available in the cache */
                record_schedule_index = GetRecordScheduleInfoIndexFromXTVProgID(loc->loc.xtv_prog_id);
                if (record_schedule_index < MAX_DLNA_RECORD_SCHEDULE_REQUEST)
                {
                    rs_parts.rs_type = NAV_RECORD_SCHEDULE_SERIES_LINK;

                    rs_parts.rs_parts.ser_parts.xtv_progid = loc->loc.xtv_prog_id;
                    rs_parts.rs_parts.ser_parts.series_id = f_record_schedule_info[record_schedule_index].series_id;

                    /* Max recording not required to set from client */
                    EPGE_DBG(("CreateRecordScheduleSeries: Reusing the existing "
                            "single event booking slot: XTV Program ID[%d] and Series ID[%d]",
                            rs_parts.rs_parts.ser_parts.xtv_progid,
                            rs_parts.rs_parts.ser_parts.series_id));
                    status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("Failed to get Record Schedule Info"));
                    status = ERROR;
                }
            }

            if ((status == OK) && (record_schedule_index < MAX_DLNA_RECORD_SCHEDULE_REQUEST))
            {
                nav_status = NAVIGATOR_API_CreateRecordSchedule(
                                    param_bag_handle,
                                    &rs_parts,
                                    NAVCreateRecordScheduleResponseCb,
                                    f_record_schedule_info[record_schedule_index].user_ctx);
                EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: nav_status[%d]", nav_status));
                if (nav_status == NAV_STATUS_ASYNC)
                {
                    /* If failure response received */
                    if ((TRUE == f_record_schedule_info[record_schedule_index].is_response_received) &&
                        (NAV_EC_SUCCESS != f_record_schedule_info[record_schedule_index].upnp_status_code))
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("ENGAPIDLNACreateRecordSchedule: Error Response received"));
                    }
                }
                else
                {
                    status = ERROR;
                }

                if (OK == status)
                {
                    EPGE_DBG(("ENGAPIDLNACreateRecordSchedule: Waiting for the "
                            "response callback, User Ctx: %u",
                            f_record_schedule_info[record_schedule_index].user_ctx));

                    /* Updating the request locator */
                    UpdateNavigatorRequestInfo(f_record_schedule_info[record_schedule_index].user_ctx,
                            loc,
                            booking_type,
                            param_bag_handle,
                            NAV_STATUS_OK);
                }
                else
                {
                    EPGE_DBG(("ENGAPIDLNACreateRecordSchedule : Resetting "
                            "request details, index[%d] upnp_status_code[%d]",
                            record_schedule_index,
                            f_record_schedule_info[record_schedule_index].upnp_status_code));

                    /* Update the booking status based on error code */
                    *create_rs_status = (LONG)ConvertNAVStatusToBookingStatus(
                                                    f_record_schedule_info[record_schedule_index].upnp_status_code);

                    /* Reset the request info */
                    ResetRecordScheduleInfo(record_schedule_index);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNACreateRecordSchedule: No user context available"));
            }
        }
        /* Free the Parambag on error scenarios */
        if ((status != OK) && (param_bag_status == PARAMBAG_STATUS_OK) &&
            (param_bag_handle != PARAMBAG_INVALID_HANDLE))
        {
            /* Destroy the param bag */
            PARAMBAG_API_ParameterBagDestroy(param_bag_handle);
        }
    }

    EPGE_DBG(("ENGAPIDLNACreateRecordSchedule Exit. Status: %d, *create_rs_status: %d",
            status,*create_rs_status));
    return status;
}

static void MapSRSCancelOptionFromXTVEventCancelOption(
                                XTV_EVENT_CANCEL_OPTION xtv_cancel_option,
                                SRS_CANCEL_OPTION       *srs_cancel_option)
{
    switch (xtv_cancel_option)
    {
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
        {
            *srs_cancel_option = SRS_CANCEL_OPTION_DELETE_ALL_EPISODE;
        }
            break;
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
        {
            *srs_cancel_option = SRS_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED;
        }
            break;
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP:
        {
            *srs_cancel_option = SRS_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP;
        }
            break;
        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
        {
            *srs_cancel_option = SRS_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE;
        }
            break;
        default:
        {
            *srs_cancel_option = SRS_CANCEL_OPTION_NONE;
        }
            break;
    }
    EPGE_DBG(("MapSRSCancelOptionFromXTVEventCancelOption: xtv_cancel_option: %d *srs_cancel_option: %d",
            xtv_cancel_option, *srs_cancel_option));
}

/*This function shall NOT be called by multiple tasks*/
STATUS ENGAPIDLNADeleteRecordSchedule(_in_ LOCATOR *loc, _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ LONG *delete_rs_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag_handle = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_DELETE_RS_PARAMS del_rs_params;
    ULONG signup_id = 0;
    ULONG xtv_prog_id = 0;
    UBYTE record_schedule_index = 0;
    SRS_CANCEL_OPTION srs_cancel_option = SRS_CANCEL_OPTION_NONE;

    EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule called"));

    if ((loc == NULL) || (delete_rs_status == NULL))
    {
        EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: ERROR: Locator[%x] or "
                "delete_rs_status[%x] passed is NULL", loc, delete_rs_status));
        EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule Exit. Status: %d",status));
        return ERROR;
    }

    if (FALSE == IsBookingServerAvailable())
    {
         EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule :Booking Server Unavailble"));
        /* Update the booking status as booking server unavailable */
        *delete_rs_status = XTV_BOOKING_STATUS_BOOKING_SERVER_NOT_PRESENT;
        return ERROR;
    }

    /* If cancel requested for series, locator and cancel option will be cached
     * in Record Schedule slot and signup id will be requested by DataRetriver
     * from Server box. ENGAPIDLNADeleteRecordSchedule() will be triggered with
     * LOCATOR_TYPE_GROUP_CONTENT with the signup id.
     */
    if ((loc->loc_type == LOCATOR_TYPE_XTV_EVENT) &&
        ((cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE) ||
         (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED) ||
         (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP) ||
         (cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE)))
    {
        if (OK == GetFreeRecordScheduleSlot(&record_schedule_index))
        {
            f_record_schedule_info[record_schedule_index].src_locator = *loc;
            f_record_schedule_info[record_schedule_index].cancel_option = cancel_option;
            if (OK == RequestSeriesInfoMetaData(f_record_schedule_info[record_schedule_index].user_ctx, loc))
            {
                EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Waiting for Data retriever callback for getting Signup Id"));
                return OK;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNADeleteRecordSchedule: RequestSeriesInfoMetaData: failed"));

                /* Reset the request slot */
                ResetRecordScheduleInfo(record_schedule_index);
            }
        }
    }

    if (loc->content_identifier[0] != '\0')
    {
        EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Progid: %d (0x%x) content_identifier[%s]",
                loc->loc.xtv_prog_id,loc->loc.xtv_prog_id, loc->content_identifier));

        param_bag_status = PARAMBAG_API_Create(&param_bag_handle);
        if(param_bag_status == PARAMBAG_STATUS_OK)
        {
            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Parambag created for RS params"));
            dlna_status = SetCreateRSParameters(param_bag_handle);
            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: SetCreateRSParameters status: %d",dlna_status));
        }

        if(dlna_status == ENG_DLNA_OK)
        {
            del_rs_params.rs_id = APIMalloc(MAX_RS_ID_LEN);
            del_rs_params.secure_key = APIMalloc(MAX_RS_ID_LEN);

            if ((NULL != del_rs_params.rs_id) &&
                 (NULL != del_rs_params.secure_key))
            {
                /*
                   This should match with the ums_srs_init.c::UMS_SRSS_ParseRecordScheduleID()

                   RSS:<signup_id><cancel_option>, RSE:<xtv_prog_id><cancel_option>

                   Client side will not be aware of signup_id. We rely on cancel option passed by EPG.
                */
                switch (cancel_option)
                {
                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED:
                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP:
                    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
                    {
                        MapSRSCancelOptionFromXTVEventCancelOption(
                                                cancel_option,
                                                &srs_cancel_option);

                        if ((loc->loc_type == LOCATOR_TYPE_GROUP_CONTENT) &&
                            (XSTATUS_OK == (xstatus = LPS_API_UTIL_GetSignupIdFromCU(
                                loc->content_identifier, &signup_id, sizeof(signup_id)))))
                        {
                            /*
                             * Sample content_identifier:  GCM:uuid:444D5376-3247-4D65-6469-6863599d2473~seriesid://166~signupid://1
                             */
                            snprintf((char *)del_rs_params.rs_id,
                                     MAX_RS_ID_LEN,
                                     "RSS:%08x,%02x",
                                     (unsigned int)signup_id,
                                     (unsigned int)srs_cancel_option);   /* Signup ID obtained while browsing is expected to be passed */
                            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: signup_id:[%u], del_rs_params.rs_id:[%s]",signup_id, del_rs_params.rs_id));
                        }
                    }
                        break;

                    case XTV_EVENT_CANCEL_OPTION_DELETE:
                    {
                        if ((loc->loc_type == LOCATOR_TYPE_XTV_EVENT) &&
                             (XSTATUS_OK == (xstatus = LPS_API_UTIL_GetXtvProgIdFromCU(
                                loc->content_identifier, &xtv_prog_id, sizeof(xtv_prog_id)))))
                        {
                            /*
                             * Sample content_identifier:  PEM:uuid:444D5376-3247-4D65-6469-6863599d2473~XPRG:10874~
                             */
                            snprintf((char *)del_rs_params.rs_id,
                                     MAX_RS_ID_LEN,
                                     "RSE:%08x",
                                     (unsigned int)xtv_prog_id);   /* xtv Progid ID obtained while browsing is expected to be passed */
                            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: xtv_prog_id:[%u], del_rs_params.rs_id:[%s]",xtv_prog_id,del_rs_params.rs_id));
                        }
                    }
                        break;

                    default:
                    {
                        EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: cancel_option[%d] not handled", cancel_option));
                    }
                        break;
                }

                if (XSTATUS_OK == xstatus)
                {
                    del_rs_params.secure_key = (NAV_UBYTE *)"Authorized"; /* Temporarily stubbed until workaround until we figureout a way to delete from trusted clients*/
                    del_rs_params.secure_key_len = strlen((const char*)del_rs_params.secure_key);

                    if (signup_id != 0)
                    {
                        if (OK == (status = GetRecordScheduleInfoIndexFromSignupID(
                                            signup_id, &record_schedule_index)))
                        {
                            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Reusing "
                                    "the existing slot created, record_schedule_index[%d]",
                                    record_schedule_index));
                        }
                        else
                        {
                            status = GetFreeRecordScheduleSlot(&record_schedule_index);
                        }
                    }
                    else
                    {
                        status = GetFreeRecordScheduleSlot(&record_schedule_index);
                    }

                    if (OK == status)
                    {
                        /* Update the cancel option */
                        f_record_schedule_info[record_schedule_index].cancel_option = cancel_option;
                        nav_status = NAVIGATOR_API_DeleteRecordSchedule(
                                                param_bag_handle,
                                                &del_rs_params,
                                                NAVDeleteRecordScheduleResponseCb,
                                                f_record_schedule_info[record_schedule_index].user_ctx);
                        EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: nav_status[%d]", nav_status));
                        if (nav_status == NAV_STATUS_ASYNC)
                        {
                            /* If failure response received */
                            if ((TRUE == f_record_schedule_info[record_schedule_index].is_response_received) &&
                                (NAV_EC_SUCCESS != f_record_schedule_info[record_schedule_index].upnp_status_code))
                            {
                                status = ERROR;
                                EPGE_ERROR_DBG(("ENGAPIDLNADeleteRecordSchedule: Error Response received"));
                            }
                        }
                        else
                        {
                            status = ERROR;
                        }

                        if (OK == status)
                        {
                            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Waiting for the "
                                "response callback, User Ctx: %u", f_record_schedule_info[record_schedule_index].user_ctx));

                            /* Updating the request locator */
                            UpdateNavigatorRequestInfo(f_record_schedule_info[record_schedule_index].user_ctx,
                                    loc,
                                    0, /* BOOKING_TYPE Not used for Cancellation request Handling */
                                    param_bag_handle,
                                    NAV_STATUS_OK);
                        }
                        else
                        {
                            EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: Resetting "
                                    "request details, index[%d] upnp_status_code[%d]",
                                    record_schedule_index,
                                    f_record_schedule_info[record_schedule_index].upnp_status_code));

                            /* Update the booking status based on error code */
                            *delete_rs_status = (LONG)ConvertNAVStatusToBookingStatus(
                                                            f_record_schedule_info[record_schedule_index].upnp_status_code);

                            /* Reset the request info */
                            ResetRecordScheduleInfo(record_schedule_index);
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("No user context available"));
                    }
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule: ERROR:ENGAPIDLNADeleteRecordSchedule: APIMalloc() Failed."));
                status = ERROR;
            }

            if (NULL != del_rs_params.rs_id)
            {
                APIFree(del_rs_params.rs_id);
                del_rs_params.rs_id = NULL;
            }

            if (NULL != del_rs_params.secure_key)
            {
                APIFree(del_rs_params.secure_key);
                del_rs_params.secure_key = NULL;
            }
        }
        /* Free the Parambag on error scenarios */
        if ((status != OK) && (param_bag_status == PARAMBAG_STATUS_OK) &&
            (param_bag_handle != PARAMBAG_INVALID_HANDLE))
        {
            /* Destroy the param bag */
            PARAMBAG_API_ParameterBagDestroy(param_bag_handle);
        }
    }

    EPGE_DBG(("ENGAPIDLNADeleteRecordSchedule Exit. Status: %d, *delete_rs_status: %d",status,*delete_rs_status));
    return status;
}
#endif  /* FEATURE_MRDVR_SRS_CLIENT */

STATUS ENGAPIDLNACreateBrowseSession(_in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings,
    _out_ ULONG *browse_session_handle)
{
    STATUS status = ERROR;
    ULONG param_bag_handle = NAV_INVALID_HANDLE;
    ULONG session_handle = NAV_INVALID_HANDLE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    ENG_DLNA_BROWSE_SESSION_INFO session_info = {0};
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_NOT_OK;

    if (session_settings != NULL && browse_session_handle != NULL)
    {
        if (f_browse_session_list.no_of_active_sessions < MAX_DLNA_BROWSE_SESSIONS_SUPPORTED)
        {
            param_bag_status = PARAMBAG_API_Create(&param_bag_handle);

            if (PARAMBAG_STATUS_OK == param_bag_status)
            {
                dlna_status = SetBrowseSessionParameters(param_bag_handle, session_settings);

                if (ENG_DLNA_OK == dlna_status)
                {
                    nav_status = NAVIGATOR_API_BrowseCreateSession(&session_handle,
                                            param_bag_handle,
                                            NavBrowseResponseClBk);
                    if (NAV_STATUS_OK == nav_status)
                    {
                        /* session created successfully. Cache the Browse session
                           data with Engine. */
                        *browse_session_handle = session_handle;
                        session_info.session_handle = session_handle;
                        session_info.param_bag_handle = param_bag_handle;
                        CacheBrowseSessionInfo(&session_info);
                        status = OK;
                        EPGE_DBG(("ENGAPIDLNACreateBrowseSession:session created "
                            "successfully.session_handle[%lu]", session_handle));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIDLNACreateBrowseSession:Failed to "
                            "create Browse Session nav_status[%d]", nav_status));
                    }
                }

                if (status != OK)
                {
                    /* Destroy the Parameter bag created for this Browse Session. */
                    PARAMBAG_API_ParameterBagDestroy(param_bag_handle);
                    EPGE_DBG(("ENGAPIDLNACreateBrowseSession:Failed.Destroying ParamBag"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNACreateBrowseSession:Failed ParamBag Creation."
                    " param_bag_status [%d]", param_bag_status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNACreateBrowseSession:Failed. Exceeded Max "
                "num active sessions"));
        }
    }
    EPGE_DBG(("ENGAPIDLNACreateBrowseSession: returns [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIDLNACreateBrowseSession"));
    return status;
}

STATUS ENGAPIDLNADestroyBrowseSession(_in_ ULONG session_handle)
{
    STATUS status = ERROR;
    USHORT session_index = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIDLNADestroyBrowseSession"));
    if (session_handle != NAV_INVALID_HANDLE)
    {
        dlna_status = GetBrowseSessionIndex(session_handle, &session_index);

        if (dlna_status == ENG_DLNA_OK)
        {
            nav_status = NAVIGATOR_API_BrowseDestroySession(session_handle);

            if (nav_status == NAV_STATUS_OK)
            {
                PARAMBAG_API_ParameterBagDestroy(f_browse_session_list.session_info[session_index].param_bag_handle);
                ResetBrowseSessionInfo(session_index);
                FreeBrowseResultSlots(session_handle);
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNADestroyBrowseSession: Failed to destroy "
                    "session.nav_status [%d]", nav_status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNADestroyBrowseSession: invalid session handle.[%lu]", session_handle));
        }
    }

    if (dlna_status == ENG_DLNA_OK)
        status = OK;
    EPGE_DBG(("ENGAPIDLNADestroyBrowseSession: returns [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIDLNADestroyBrowseSession"));
    return status;
}

STATUS ENGAPIDLNAUpdateBrowseSessionSettings(_in_ ULONG browse_session_handle,
    _in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings)
{
    STATUS status = ERROR;
    USHORT session_index = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    ULONG param_bag_handle = NAV_INVALID_HANDLE;

    EPGE_ENTRY_DBG(("ENGAPIDLNAUpdateBrowseSessionSettings"));
    if (browse_session_handle != NAV_INVALID_HANDLE)
    {
        dlna_status = GetBrowseSessionIndex(browse_session_handle, &session_index);

        if (dlna_status == ENG_DLNA_OK)
        {
            param_bag_handle = f_browse_session_list.session_info[session_index].param_bag_handle;
            f_browse_session_list.session_info[session_index].is_updated = FALSE;
            dlna_status = SetBrowseSessionParameters(param_bag_handle, session_settings);
        }
    }

    if (dlna_status == ENG_DLNA_OK)
    {
        status = OK;
    }

    EPGE_DBG(("ENGAPIDLNAUpdateBrowseSessionSettings: returns [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIDLNAUpdateBrowseSessionSettings"));
    return status;
}

STATUS ENGAPIDLNABrowse(_in_ ENG_DLNA_BROWSE_REQUEST *req_params, _out_ ULONG *request_handle)
{
    STATUS status = ERROR;
    USHORT free_slot = 0;
    USHORT session_index = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_BROWSE_REQUEST browse_request = {0};
    ULONG param_bag_handle = NAV_INVALID_HANDLE;

    EPGE_ENTRY_DBG(("ENGAPIDLNABrowse"));
    if (req_params != NULL && request_handle != NULL)
    {
        if ((req_params->session_handle != NAV_INVALID_HANDLE)  &&
            (req_params->requested_count <= MAX_RESULTS_PER_DLNA_BROWSE_REQUEST))
        {
            dlna_status = GetFreeBrowseResultSlot(&free_slot);
            if (ENG_DLNA_OK == dlna_status)
            {
                browse_request.object_id = req_params->object_id;
                browse_request.starting_index = req_params->start_index;
                browse_request.requested_count = req_params->requested_count;
                browse_request.browse_flag = (NAV_BROWSE_REQUEST_TYPE)req_params->browse_type;
                browse_request.application_mem.allocated_memory = f_browse_result[free_slot].browsed_objects;
                browse_request.application_mem.allocate_size = sizeof (NAV_OBJECT) * MAX_RESULTS_PER_DLNA_BROWSE_REQUEST;

                browse_request.browse_filter.filter = &(req_params->browse_filter.object_types[0]);
                browse_request.browse_filter.number_of_filters = req_params->browse_filter.num_obj_types;

#ifdef _DEBUG
                EPGE_DBG(("ENGAPIDLNABrowse: Browse req:session_handle[%lu] object_id[%s]"
                    " starting_index[%d] requested_count[%d] browse_flag [%d]number_of_filters[%d]",
                    req_params->session_handle, browse_request.object_id,
                    browse_request.starting_index, browse_request.requested_count,
                    browse_request.browse_flag, browse_request.browse_filter.number_of_filters));
                {
                    USHORT filter_index =0;
                    while (filter_index < browse_request.browse_filter.number_of_filters)
                    {
                        EPGE_DBG(("req_params->browse_filter.object_types[%d] = %d", filter_index, req_params->browse_filter.object_types[filter_index]));
                        filter_index++;
                    }
                }
#endif
                f_browse_user_context++;
                dlna_status = GetBrowseSessionIndex(req_params->session_handle, &session_index);

                if (ENG_DLNA_OK == dlna_status)
                {
                    /*  Call NAVIGATOR_API_Browse() with Invalid Parambag Handle, unless
                        Browser Settings are updated. */
                    if (f_browse_session_list.session_info[session_index].is_updated == FALSE)
                    {
                        param_bag_handle = f_browse_session_list.session_info[session_index].param_bag_handle;
                    }

                    nav_status = NAVIGATOR_API_Browse(req_params->session_handle,
                        param_bag_handle, &browse_request, f_browse_user_context);

                    if ((NAV_STATUS_ASYNC == nav_status) || (NAV_STATUS_OK == nav_status))
                    {
                        if (f_browse_session_list.session_info[session_index].is_updated == FALSE)
                        {
                            f_browse_session_list.session_info[session_index].is_updated = TRUE;
                        }

                        f_browse_result[free_slot].in_use = TRUE; /* Locked from further usage, until freeing it. */
                        f_browse_result[free_slot].session_handle = req_params->session_handle;
                        f_browse_result[free_slot].user_context = f_browse_user_context;
                        *request_handle = f_browse_user_context;
                        status = OK;
                        EPGE_DBG(("ENGAPIDLNABrowse: browse_result_slot [%d] user_context [%d]"
                            " allocated_memory[%lu]", free_slot, f_browse_user_context,
                            f_browse_result[free_slot].browsed_objects));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ENGAPIDLNABrowse: Failed. nav_status [%d]", nav_status));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIDLNABrowse: Failed. Invalid Session handle"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIDLNABrowse: Failed. Free slot not found "));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNABrowse: Invalid Browse Session or or Invalid "
                "requested_count[%d]", req_params->requested_count));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIDLNABrowse: Invalid params"));
    }
    EPGE_DBG(("ENGAPIDLNABrowse: returns [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIDLNABrowse"));
    return status;
}

STATUS ENGAPIGetBrowseResult(_in_ USHORT slot_index,
    _out_ NAV_BROWSE_RESPONSE **browse_response,
    _out_ ENG_DLNA_HND_OBJECT_LOC *loc_list)
{
    STATUS status = ERROR;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    USHORT nav_obj_count = 0;
    USHORT loc_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIGetBrowseResult"));
    if (browse_response != NULL && loc_list != NULL && slot_index < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED)
    {
        if (TRUE == f_browse_result[slot_index].results_available)
        {
            *browse_response = &f_browse_result[slot_index].nav_response;

            for (nav_obj_count = 0;
                 nav_obj_count < f_browse_result[slot_index].nav_response.number_returned;
                 nav_obj_count++)
            {
                dlna_status = GetLocatorFromHNDObject(&loc_list[loc_count],
                        &f_browse_result[slot_index].browsed_objects[nav_obj_count]);
                /* Fill only valid Locators. */
                if (ENG_DLNA_OK == dlna_status)
                {
                    loc_list[loc_count].list_index = slot_index;
                    loc_list[loc_count].obj_index = nav_obj_count;
                    loc_count++;
                }
            }
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGetBrowseResult: Failed. slot_index[%d] ", slot_index));
        }
    }
    EPGE_DBG(("ENGAPIGetBrowseResult: return status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGetBrowseResult"));
    return status;
}

STATUS ENGAPIGetBrowseRequestResponse(_in_ USHORT slot_index, _out_ ENG_DLNA_BROWSE_RESULT **browse_result)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetBrowseRequestResponse"));
    if (browse_result != NULL && slot_index < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED)
    {
        if (TRUE == f_browse_result[slot_index].results_available)
        {
            *browse_result = &f_browse_result[slot_index];
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGetBrowseRequestResponse: Failed. slot_index[%d] ", slot_index));
        }
    }
    EPGE_DBG(("ENGAPIGetBrowseRequestResponse: return status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGetBrowseRequestResponse"));
    return status;
}

STATUS ENGAPIDLNAFreeBrowseResultSlot(_in_ USHORT slot_index)
{
    STATUS status = ERROR;

    if (TRUE == f_browse_result[slot_index].in_use)
    {
        f_browse_result[slot_index].in_use = FALSE;
        f_browse_result[slot_index].session_handle = NAV_INVALID_HANDLE;
        status = OK;
    }

    EPGE_DBG(("ENGAPIDLNAFreeBrowseResultSlot: status[%d]", status));
    return status;
}

void ENGAPIDLNARegisterDeviceUpdateHandler(_in_ DeviceUpdateHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIDLNARegisterDeviceUpdateHandler:"));
    f_device_update_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIDLNARegisterDeviceUpdateHandler"));
}

void ENGAPIDLNARegisterDeviceDiscoveryStatusHandler(_in_ DeviceDiscoveryStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIDLNARegisterDeviceDiscoveryStatusHandler,"
        " handler [%u]", handler));
    f_device_discovery_status_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIDLNARegisterDeviceDiscoveryStatusHandler"));
}

void ENGAPIDLNARegisterBrowseStatusHandler(_in_ BrowseResponseHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIDLNARegisterBrowseStatusHandler: handler [%u]", handler));
    f_browser_response_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIDLNARegisterBrowseStatusHandler"));
}

STATUS ENGAPIDLNAGetDeviceListSize(_in_ ULONG session_handle, _out_ ULONG *list_size)
{
    STATUS status = ERROR;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetDeviceListSize, session_handle [%u]", session_handle));

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        *list_size = GetDeviceListSize(session_index);
        status = OK;
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAGetDeviceListSize, list_size [%d]", *list_size));

    return status;
}

STATUS ENGAPIDLNAGetPartialDeviceInfoWithID(_in_ ULONG device_id,
                            _in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetPartialDeviceInfoWithID"));

    if (partial_dev_info != NULL)
    {
        status = GetPartialDeviceInfoWithID(device_id, partial_dev_info);
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAGetPartialDeviceInfoWithID"));

    return status;
}

STATUS ENGAPIDLNAGetPartialDeviceInfoAtIndex(_in_ ULONG session_handle,
            _in_ USHORT list_index, _in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetPartialDeviceInfoAtIndex"));

    if ((partial_dev_info != NULL) && (session_handle != NAV_INVALID_HANDLE))
    {
        status = GetPartialDeviceInfoAtIndex(session_handle, list_index, partial_dev_info);
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAGetPartialDeviceInfoAtIndex, status [%d]", status));

    return status;
}

STATUS ENGAPIDLNAGetPartialDeviceInfoFromUDN(_in_ ULONG session_handle,
            _in_ UBYTE *udn, _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetPartialDeviceInfoFromUDN"));

    if ((partial_dev_info != NULL) && (session_handle != NAV_INVALID_HANDLE)
        && (udn != NULL))
    {
        status = GetPartialDeviceInfoFromUDN(session_handle, udn, partial_dev_info);
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAGetPartialDeviceInfoFromUDN, status [%d]", status));

    return status;
}

STATUS ENGAPIDLNAGetPartialDeviceInfoFromDrmDeviceId(_in_ UBYTE *drm_device_id,
    _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetPartialDeviceInfoFromDrmdeviceId"));

    if ((partial_dev_info != NULL) && (drm_device_id != NULL))
    {
        status = GetPartialDeviceInfoWithDrmDeviceId( drm_device_id, partial_dev_info);
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAGetPartialDeviceInfoFromDrmdeviceId, status [%d]", status));
    return status;
}


STATUS ENGAPIDLNAFindDeviceInList(_in_ ULONG session_handle, _in_ ULONG device_number,
                                  _out_ USHORT *list_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDLNAFindDeviceInList"));

    if ((list_index != NULL) && (session_handle != NAV_INVALID_HANDLE))
    {
        status = FindDeviceInList(session_handle, device_number, list_index);
    }

    EPGE_EXIT_DBG(("ENGAPIDLNAFindDeviceInList, status [%d]", status));

    return status;
}

STATUS ENGAPIDLNAGetHNDObject(_in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc,
    _out_ NAV_OBJECT **nav_object)
{
    STATUS status = ERROR;
    USHORT req_list_index = 0;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetHNDObject"));

    if ((hnd_obj_loc != NULL) && (nav_object != NULL))
    {
        req_list_index = hnd_obj_loc->list_index;

        if ((req_list_index < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED) &&
            (hnd_obj_loc->obj_index <= f_browse_result[req_list_index].nav_response.number_returned))
        {
            *nav_object = &f_browse_result[req_list_index].browsed_objects[hnd_obj_loc->obj_index];
            status = OK;
        }
    }
    EPGE_DBG(("ENGAPIDLNAGetHNDObject: returns %d", status));
    EPGE_EXIT_DBG(("ENGAPIDLNAGetHNDObject"));
    return status;
}

BOOLEAN ENGAPIDLNAFindHNDObject(_in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc,
    _in_ USHORT list_index)
{
    BOOLEAN is_obj_found = FALSE;
    USHORT count= 0;
    ENG_DLNA_HND_OBJECT_LOC temp_hnd_loc = {0, {0}, 0};
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIDLNAFindHNDObject"));

    if ((hnd_obj_loc != NULL) && (list_index < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED))
    {
        if ((hnd_obj_loc->list_index == list_index) &&
            (hnd_obj_loc->obj_index <= f_browse_result[list_index].nav_response.number_returned))
        {
            /* Check at the index specified by object locator. */
            dlna_status = GetLocatorFromHNDObject(&temp_hnd_loc,
                    &f_browse_result[list_index].browsed_objects[hnd_obj_loc->obj_index]);

            if (dlna_status == ENG_DLNA_OK)
            {
                APIStrCmp(temp_hnd_loc.object_id, hnd_obj_loc->object_id, &is_obj_found);

                /* if not found, check in the full list. */
                for (count = 0; (FALSE == is_obj_found) &&
                     (count < f_browse_result[list_index].nav_response.number_returned);
                     count++)

                {
                    GetLocatorFromHNDObject(&temp_hnd_loc,
                        &f_browse_result[list_index].browsed_objects[count]);
                    if (dlna_status == ENG_DLNA_OK)
                    {
                        APIStrCmp(temp_hnd_loc.object_id, hnd_obj_loc->object_id, &is_obj_found);
                    }
                }
            }
        }

    }

    EPGE_DBG(("ENGAPIDLNAFindHNDObject: returns [%d]", is_obj_found));
    EPGE_EXIT_DBG(("ENGAPIDLNAFindHNDObject"));
    return is_obj_found;
}

STATUS ENGAPIDLNASetLastViewedPosition(_in_ UBYTE *obj_id,
                        _in_ UBYTE *device_UDN, _in_ ULONG last_viewed_position)
{
    STATUS status = ERROR;
    ULONG param_bag_handle = NAV_INVALID_HANDLE;
    ENG_DLNA_PARAM_BAG eng_param_bag = {0};
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_NOT_OK;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    ULONG dummy_value = 0;

    EPGE_ENTRY_DBG(("ENGAPIDLNASetLastViewedPosition"));

    if ((obj_id != NULL) && (device_UDN != NULL))
    {
        param_bag_status = PARAMBAG_API_Create(&param_bag_handle);

        if (PARAMBAG_STATUS_OK == param_bag_status)
        {
            eng_param_bag.handle = param_bag_handle;

            /* Sets Action Type to Set LVP to the Server. Value is ignored in this case.*/
            dlna_status = FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_SET_PARAM_LVP_AT_SERVER,
                PARAMBAG_PARAM_DATATYPE_INT, &dummy_value,
                sizeof(ULONG));

            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_SET_PARAM_LVP_INT_LVP,
                PARAMBAG_PARAM_DATATYPE_INT, &last_viewed_position,
                sizeof(ULONG));

            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_SET_PARAM_LVP_STR_OBJECT_ID,
                PARAMBAG_PARAM_DATATYPE_STRING, obj_id,
                strlen((char*)obj_id) +1);

            dlna_status |= GetPartialDeviceInfoWithUDN(device_UDN, &f_partial_dev_info);
            if (ENG_DLNA_OK == dlna_status)
            {
                dlna_status = FillParameterBag(&eng_param_bag,
                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                    PARAMBAG_PARAM_DATATYPE_AGGREGATE, &f_partial_dev_info,
                    sizeof(NAV_PARTIAL_DEVICE_INFO));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDLNASetLastViewedPosition: PARAMBAG_API_Create() Failed."
                " param_bag_status [%d]", param_bag_status));
        }

        if (ENG_DLNA_OK == dlna_status && eng_param_bag.n_params > 0)
        {
            param_bag_status = PARAMBAG_API_SetParameter(eng_param_bag.handle,
                eng_param_bag.params, eng_param_bag.n_params);
        }

        if ((PARAMBAG_STATUS_OK == param_bag_status) && (ENG_DLNA_OK == dlna_status))
        {
            f_setparam_user_context++;
            nav_status = NAVIGATOR_API_SetParameter(NAV_SESSION_TYPE_BROWSE_SESSION,
                            NAV_INVALID_HANDLE, param_bag_handle, NULL, f_setparam_user_context);
            EPGE_DBG(("ENGAPIDLNASetLastViewedPosition: NAVIGATOR_API_SetParameter returned [%d]", nav_status));
        }

        if (NAV_INVALID_HANDLE != param_bag_handle)
        {
            PARAMBAG_API_ParameterBagDestroy(param_bag_handle);
            EPGE_DBG(("ENGAPIDLNASetLastViewedPosition: Destroyed ParamBag."));
        }

        status = (NAV_STATUS_OK == nav_status)? OK : ERROR;
    }

    EPGE_DBG(("ENGAPIDLNASetLastViewedPosition: returns %d", status));
    EPGE_EXIT_DBG(("ENGAPIDLNASetLastViewedPosition"));
    return status;
}

STATUS ENGAPIDLNAGetPartialDeviceInfo(
                            _in_ UBYTE                      *udn,
                            _out_ NAV_PARTIAL_DEVICE_INFO   *partial_dev_info)
{
    STATUS      status = ERROR;
    NAV_DEVICE  *device_info = NULL;

    EPGE_ENTRY_DBG(("ENGAPIDLNAGetPartialDeviceInfo"));

    if ((partial_dev_info != NULL) && (udn != NULL))
    {
        device_info = (NAV_DEVICE*) APIMalloc(sizeof(NAV_DEVICE));
        if (device_info != NULL)
        {
            if (NAV_STATUS_OK == NAVIGATOR_API_GetDeviceInfoByUDN(udn, device_info))
            {
                CopyPartialDeviceInfo(device_info, partial_dev_info);
                status = OK;
            }
            APIFree(device_info);
        }
    }
    EPGE_DBG(("ENGAPIDLNAGetPartialDeviceInfo: returns [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIDLNAGetPartialDeviceInfo"));

    return status;
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
STATUS DLNA_Init(void)
{
    STATUS status = ERROR;
    ENG_DLNA_SETTINGS dlna_settings = {0};
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    UBYTE user_agent[ENG_MAX_USER_AGENT_LEN] = {0};
    ENG_DLNA_CLIENT_SETTINGS dlna_clnt_setting = {{{0}}, 0};
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
    USHORT clnt_dscr_idx = 0;
#endif
    ENG_DLNA_DISCOVERY_FAILURE_REASON reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN;

    EPGE_ENTRY_DBG(("DLNA_Init"));

    status = CLIENT_GetSelfDLNAConfiguration(&f_dlna_self_config);

    if (status == OK)
    {
         /* Appending the STB H/W ID and serial number */
         ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
         sprintf((char *)user_agent, (const char *)"%s%u-%lu",
                       (char*)f_dlna_self_config.user_agent,
                       hardware_diagnostics.hardwareID,
                       hardware_diagnostics.serialNumber);

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        status = SYSTEM_InsertDomainIdIntoBuffer(
                             dlna_settings.user_agent_str,
                             user_agent, ENG_MAX_USER_AGENT_LEN);
        EPGE_DBG(("DLNA_Init: SYSTEM_InsertDomainIdIntoBuffer status[%d]", status));
#else
        memcpy(dlna_settings.user_agent_str, user_agent, ENG_MAX_USER_AGENT_LEN);
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED*/

        dlna_settings.commit_mask = DLNA_COMMIT_USER_AGENT;
    }

    /*Get the client dlna settings from the client and append the household filter to the device description*/
    status |= GetDevDiscoverySettings(&dlna_clnt_setting, &dlna_settings , &reason);
    EPGE_DBG(("DLNA_Init: GetDevDiscoverySettings status:[%d] n_device_filters:[%d]",
                status, dlna_settings.client_settings.n_device_filters));

    if ((status == OK) && (&dlna_settings.client_settings.n_device_filters > 0))
    {
        dlna_settings.commit_mask |= DLNA_COMMIT_DEVICE_FILTER;
    }

    GetDeviceAuthenticationSettings(&dlna_settings.auth_setting);

    if (&dlna_settings.auth_setting.no_of_servers > 0)
    {
        dlna_settings.commit_mask |= DLNA_COMMIT_AUTHENTICATION_SETTINGS;
    }

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
    if (status == OK)
#endif
    {
        status = ENGAPIDLNAConfigureDLNASettings(&dlna_settings);
    }

    EPGE_DBG(("DLNA_Init: status  [%d]", status ));

    EPGE_EXIT_DBG(("DLNA_Init"));
    return status;
}

#ifdef ENABLE_IP_CLIENT_ONEWAY

STATUS DLNA_SetDeviceAuthenticationSettings(NAV_AUTHENTICATION_TYPE authentication_type)
{
    STATUS status = ERROR;
    ENG_DLNA_SETTINGS dlna_settings = {0};
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    UBYTE user_agent[ENG_MAX_USER_AGENT_LEN] = {0};
    ENG_DLNA_CLIENT_SETTINGS dlna_clnt_setting = {{{0}}, 0};
#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
    USHORT clnt_dscr_idx = 0;
#endif
    ENG_DLNA_DISCOVERY_FAILURE_REASON reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN;
    UBYTE                   idx = 0;
    BOOLEAN               is_update_required = FALSE;

    EPGE_ENTRY_DBG(("DLNA_SetDeviceAuthenticationSettings"));

    status = CLIENT_GetSelfDLNAConfiguration(&f_dlna_self_config);

    if (status == OK)
    {
         /* Appending the STB H/W ID and serial number */
         ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
         sprintf((char *)user_agent, (const char *)"%s%u-%lu",
                       (char*)f_dlna_self_config.user_agent,
                       hardware_diagnostics.hardwareID,
                       hardware_diagnostics.serialNumber);

#ifdef FEATURE_HOUSEHOLD_FILTER_ENABLED
        status = SYSTEM_InsertDomainIdIntoBuffer(
                             dlna_settings.user_agent_str,
                             user_agent, ENG_MAX_USER_AGENT_LEN);
        EPGE_DBG(("DLNA_SetDeviceAuthenticationSettings: SYSTEM_InsertDomainIdIntoBuffer status[%d]", status));
#else
        memcpy(dlna_settings.user_agent_str, user_agent, ENG_MAX_USER_AGENT_LEN);
#endif /* FEATURE_HOUSEHOLD_FILTER_ENABLED*/

        dlna_settings.commit_mask = DLNA_COMMIT_USER_AGENT;
    }

    /*Get the client dlna settings from the client and append the household filter to the device description*/
    status |= GetDevDiscoverySettings(&dlna_clnt_setting, &dlna_settings , &reason);
    EPGE_DBG(("DLNA_SetDeviceAuthenticationSettings: GetDevDiscoverySettings status:[%d] n_device_filters:[%d]",
                status, dlna_settings.client_settings.n_device_filters));

    if ((status == OK) && (&dlna_settings.client_settings.n_device_filters > 0))
    {
        dlna_settings.commit_mask |= DLNA_COMMIT_DEVICE_FILTER;
    }

    status = ERROR;

    GetDeviceAuthenticationSettings(&dlna_settings.auth_setting);


    if (dlna_settings.auth_setting.no_of_servers > 0)
    {
        dlna_settings.commit_mask |= DLNA_COMMIT_AUTHENTICATION_SETTINGS;

        for (idx = 0; idx < dlna_settings.auth_setting.no_of_servers; idx++)
        {
            if(dlna_settings.auth_setting.auth_settings[idx].server_type == NAV_SERVER_TYPE_MEDIAGATEWAY)
            {
                if(dlna_settings.auth_setting.auth_settings[idx].authentication_type != authentication_type)
                {
                    dlna_settings.auth_setting.auth_settings[idx].authentication_type = authentication_type;
                    is_update_required = TRUE;
                }
            }
        }
    }

    if(is_update_required == TRUE)
    {
        EPGE_DBG(("DLNA_SetDeviceAuthenticationSettings is_update_required  [%d]",is_update_required));
        status = ENGAPIDLNAConfigureDLNASettings(&dlna_settings);
    }

    EPGE_DBG(("DLNA_SetDeviceAuthenticationSettings: status  [%d]", status ));

    EPGE_EXIT_DBG(("DLNA_SetDeviceAuthenticationSettings"));
    return status;
}

#endif

/* Function to initialize unitialized global variables */
void DLNA_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("DLNA_InitGlobals"));

    memset(&f_dlna_self_config, 0, sizeof(ENG_DLNA_STB_SELF_CONFIGURATION));
    memset(&f_dev_discovery_session_list, 0, sizeof(ENG_DLNA_DEVICE_DISCOVERY_SESSION_LIST));
    memset(&f_browse_session_list, 0, sizeof(ENG_DLNA_BROWSE_SESSION_LIST));
    memset(f_browse_result, 0, MAX_DLNA_BROWSE_REQUESTS_SUPPORTED * sizeof(ENG_DLNA_BROWSE_RESULT));
    memset(f_dlna_device_list, 0, MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED * sizeof(ENG_DLNA_DEVICE_LIST));
#ifdef FEATURE_MRDVR_SRS_CLIENT
    memset(f_record_schedule_info, 0, MAX_DLNA_RECORD_SCHEDULE_REQUEST * sizeof(ENG_DLNA_RECORD_SCHEDULE_DETAILS));
#endif

    EPGE_EXIT_DBG(("DLNA_InitGlobals"));
}

#ifdef ENABLE_METADATA_AGGREGATOR
static void AggregationCompletedCallback(struct mag_aggregate_info *self,
                     MAG_AGGREGATE_STATUS aggregation_status)
{
    ENG_DLNA_PAYLOAD pld = {0};
    UBYTE record_schedule_index = GetRecordScheduleInfoIndex(f_user_ctx_aggregate);

    EPGE_DBG(("AggregationCompletedCallback: aggregation_status[%d] "
        "aggregate_type[%d] nav_ctx[%d] upnp_status_code[%d]",
        aggregation_status, self->aggregate_type, f_user_ctx_aggregate,
        f_record_schedule_info[record_schedule_index].upnp_status_code));

    pld.event = DLNA_EV_RECORD_SCHEDULE_STATUS_AGGREGATE;
    pld.data.record_schedule_pl.upnp_error_code =
                f_record_schedule_info[record_schedule_index].upnp_status_code;
    pld.data.record_schedule_pl.user_ctx = f_user_ctx_aggregate;
    pld.data.record_schedule_pl.type =
        (MAG_AGGREGATE_TYPE_INSERT == self->aggregate_type) ?
            ENG_RECORD_SCHEDULE_TYPE_CREATE : ENG_RECORD_SCHEDULE_TYPE_DELETE;

    (void) APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION,
                        &pld, sizeof(ENG_DLNA_PAYLOAD));
}

static STATUS TriggerMagAggregateItem(UBYTE record_schedule_index, BOOLEAN insert)
{
    STATUS              status = ERROR;
    MAG_STATUS          mag_status = MAG_STATUS_ERR;
    MAG_AGGREGATE_INFO  aggregate_info = {0};
    MAG_PROPERTY_INFO   property[NUM_MAG_PROPERTY] = {{0}};
    DVB_EVENT_REF       event_ref = {0};
    ULONG               xtv_prog_id = 0;
    BOOLEAN             property_mem_allocated = TRUE;
    UBYTE               *content_identifier = f_record_schedule_info[record_schedule_index].src_locator.content_identifier;

    EPGE_DBG(("TriggerMagAggregateItem: content_identifier[%s] insert[%d]",
                content_identifier, insert));

    /* TODO: Need to pass the user context information to MAG and get it from cb */
    f_user_ctx_aggregate = f_record_schedule_info[record_schedule_index].user_ctx;

    if ((FALSE == insert) &&
        (f_record_schedule_info[record_schedule_index].cancel_option ==
            XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE))
    {
        EPGE_DBG(("TriggerMagAggregateItem: No need to remove the entry when "
            "Application asked to remove series with Retain Series (booked)"));

        aggregate_info.aggregate_type = MAG_AGGREGATE_TYPE_DELETE;

        /* Posting aggregation completed */
        AggregationCompletedCallback(&aggregate_info, MAG_AGGREGATE_STATUS_SUCCESS);
        return OK;
    }

    aggregate_info.source = MAG_CONTENT_SOURCE_MRDVR;
    aggregate_info.num_of_property = NUM_MAG_PROPERTY;

    property[0].property_id = DATA_UTIL_PROPERTY_UDN;
    property[0].property_value.string.string_type = MAG_STRING_TYPE_PLAIN_STRING;
    property[0].property_value.string.string_data.plain_string.string_len =
                                        strlen((const char*)f_booking_server.device_udn);
    property[0].property_value.string.string_data.plain_string.pString =
                                        (char *)f_booking_server.device_udn;

    if (insert)
    {
        if (OK == CU_GetContentReference(content_identifier,
            CU_GET_REF_TYPE_PROGRAM_ID, (void *)&xtv_prog_id, sizeof(ULONG)))
        {
            /* Get dvb event ref from xprog id */
            status = FetchEventRefFromXtvEventLocator(&f_record_schedule_info[record_schedule_index].src_locator, &event_ref);
        }
        else if (OK == CU_GetContentReference(content_identifier,
            CU_GET_REF_TYPE_EVENT_REF, (void *)&event_ref, sizeof(DVB_EVENT_REF)))
        {
            /* dvb event ref parsed from content identifier */
            status = OK;
        }
        else
        {
            status = ERROR;
        }

        if(status == OK)
        {
            status = ERROR;

            aggregate_info.aggregate_type = MAG_AGGREGATE_TYPE_INSERT;

            property[1].property_id = DATA_UTIL_PROPERTY_LOCATOR_EVENT;
            property[1].property_value.string.string_type = MAG_STRING_TYPE_PLAIN_STRING;
            property[1].property_value.string.string_data.plain_string.string_len =
            snprintf(0, 0, DVB_TRIPLET_STRING,
                    event_ref.original_network_id,
                    event_ref.transport_stream_id,
                    event_ref.service_id,
                    event_ref.event_id);

            property[1].property_value.string.string_data.plain_string.pString = \
            APIMalloc(property[1].property_value.string.string_data.plain_string.string_len + 1);
            if (NULL != property[1].property_value.string.string_data.plain_string.pString)
            {
                property[1].property_value.string.string_data.plain_string.string_len =
                snprintf(property[1].property_value.string.string_data.plain_string.pString,
                        property[1].property_value.string.string_data.plain_string.string_len + 1,
                        DVB_TRIPLET_STRING,
                        event_ref.original_network_id,
                        event_ref.transport_stream_id,
                        event_ref.service_id,
                        event_ref.event_id);
                EPGE_DBG(("len[%d] string[%s] evt_ref %lu,%lu,%lu,%lu",
                            property[1].property_value.string.string_data.plain_string.string_len,
                            property[1].property_value.string.string_data.plain_string.pString,
                            event_ref.original_network_id,
                            event_ref.transport_stream_id,
                            event_ref.service_id,
                            event_ref.event_id));
                status = OK;
            }
        }

    }
    else
    {
        aggregate_info.aggregate_type = MAG_AGGREGATE_TYPE_DELETE;

        if (OK == CU_GetContentReference(content_identifier,
                CU_GET_REF_TYPE_SERIES_ID, (void *)&xtv_prog_id, sizeof(xtv_prog_id)))
        {
            property[1].property_id = DATA_UTIL_PROPERTY_SERIES_ID;
            property[1].property_value.ulong_value = xtv_prog_id;

            property_mem_allocated = FALSE; /* Memory is not allocated for this property */

            EPGE_DBG(("TriggerMagAggregateItem: series_id[%d] cancel_option[%d]",
                    xtv_prog_id, f_record_schedule_info[record_schedule_index].cancel_option));

            status = OK;
        }
        else if (OK == CU_GetContentReference(content_identifier,
                CU_GET_REF_TYPE_PROGRAM_ID, (void *)&xtv_prog_id, sizeof(xtv_prog_id)))
        {
            property[1].property_id = DATA_UTIL_PROPERTY_OBJECT_ID;
            property[1].property_value.string.string_type = MAG_STRING_TYPE_PLAIN_STRING;
            property[1].property_value.string.string_data.plain_string.string_len =
                snprintf(0, 0, PROG_ID_PREFIX"%lu", xtv_prog_id);

            property[1].property_value.string.string_data.plain_string.pString = \
                APIMalloc(property[1].property_value.string.string_data.plain_string.string_len + 1);
            if (NULL != property[1].property_value.string.string_data.plain_string.pString)
            {
                property[1].property_value.string.string_data.plain_string.string_len =
                    snprintf(property[1].property_value.string.string_data.plain_string.pString,
                        property[1].property_value.string.string_data.plain_string.string_len + 1,
                        PROG_ID_PREFIX"%lu", xtv_prog_id);
                EPGE_DBG(("TriggerMagAggregateItem: len[%d] string[%s] evt_ref %lu,%lu,%lu,%lu",
                        property[1].property_value.string.string_data.plain_string.string_len,
                        property[1].property_value.string.string_data.plain_string.pString,
                        xtv_prog_id));

                status = OK;
            }
        }
    }

    if (OK == status)
    {
        aggregate_info.property = property;
        aggregate_info.aggregation_complete_cb = AggregationCompletedCallback;

        mag_status = MAG_AggregateItem(&aggregate_info);
        EPGE_DBG(("TriggerMagAggregateItem: MAG_AggregateItem: status[%X] udn[%s]",
                mag_status, property[0].property_value.string.string_data.plain_string.pString));

        status = (mag_status == MAG_STATUS_OK) ? OK : ERROR;

        if ((TRUE == property_mem_allocated) &&
            (NULL != property[1].property_value.string.string_data.plain_string.pString))
        {
            APIFree(property[1].property_value.string.string_data.plain_string.pString);
        }
    }
    return status;
}

static STATUS FetchEventRefFromXtvEventLocator(_in_ LOCATOR *loc, _out_ DVB_EVENT_REF *event_ref)
{
    STATUS                       status = ERROR;
    ULONG                        num_of_data = 1;
    API_MDM_Request_Handle       request_hndl;
    API_MDM_CACHE_REQUEST_INFO   req_info = {0};
    API_MDM_DATA                 req_metadata = {0};
    API_MDM_FILTER_CONFIG_PARAMS filter_params = {0};
    API_MDM_SERIES_DETAILS       series_details = {0};
    SYSTEMSTRING_Handle          sysstr_handle = SYSTEMSTRING_NULL_HANDLE;
    UBYTE                        event_ref_string[MAX_EVENT_REF_STR_LEN];

    filter_params.filter_type = API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER;
    filter_params.config_info.type = API_MDM_SET_TYPE_SET;
    filter_params.config_info.num_of_values = 1;
    filter_params.config_info.p_config_value = &(loc->content_identifier);

    req_info.num_filters     = 1;
    req_info.p_filter_params = &filter_params;
    req_info.request_count   = 1;
    req_info.request_index   = 0;

    status = ENGAPIMDMRequestCacheInfo(&request_hndl, &req_info);
    if(status == MDM_STATUS_OK)
    {
        req_metadata.metadata_property_type = API_MDM_METADATA_PROGRAM_ID;
        req_metadata.request_data_ptr.p_extended_content_data = &sysstr_handle;
        status = ENGAPIMDMRetrieveCacheInfo(request_hndl, 0, &num_of_data, &req_metadata);

        if(status == MDM_STATUS_OK)
        {
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(sysstr_handle, event_ref_string, MAX_EVENT_REF_STR_LEN);
            EPGE_DBG(("FetchEventRefFromXtvEventLocator: "
                    "ENGAPICmcUtilGetCByteArrayFromSystemString: status[0x%X] "
                    "event_ref_string[%s]", status, event_ref_string));

            if(status == MDM_STATUS_OK)
            {
                sscanf((const char *)event_ref_string, DVB_TRIPLET_STRING,
                                        &event_ref->original_network_id,
                                        &event_ref->transport_stream_id,
                                        &event_ref->service_id,
                                        &event_ref->event_id);
            }
            (void)SYSTEMSTRING_Destroy(sysstr_handle);
            status = OK;
        }
    }
    EPGE_DBG(("FetchEventRefFromXtvEventLocator: OrigNWID[%u] TSID[%u] SERVID[%u] EventID[%u] Status[%d]",
                        event_ref->original_network_id,
                        event_ref->transport_stream_id,
                        event_ref->service_id,
                        event_ref->event_id,
                        status));
    return status;
}
#endif /* ENABLE_METADATA_AGGREGATOR */

STATUS DLNA_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS              status = ERROR;
    ENG_DLNA_PAYLOAD    *pld = (ENG_DLNA_PAYLOAD *) payload;
#ifdef FEATURE_MRDVR_SRS_CLIENT
    UBYTE               record_schedule_index = 0;
    LONG                delete_rs_status = 0;
    LONG                create_rs_status = 0;
    LOCATOR             xtv_event_loc;
    LOCATOR             group_loc;
#endif

    if (pld != NULL)
    {
        EPGE_DBG(("DLNA_Handler: pld->event [%d]", pld->event));
        switch (pld->event)
        {
        case DLNA_EV_DEV_DISCOVERY_STATUS:
            status = HandleDeviceDiscoveryStatus((PL_ENG_DLNA_DEV_DISCOVERY_EVENT *) &(pld->data.discovery_pl));
            break;
        case DLNA_EV_BROWSE_REQ_RESPONSE:
            status = HandleBrowseRequestResponse((PL_ENG_DLNA_BROWSE_RESPONSE *) &(pld->data.browse_pl));
            break;
        case DLNA_EV_SESSION_PROP_QUERY_RESPONSE:
            status = HandleSessionPropertyQueryResponse((PL_ENG_DLNA_SESSION_PROPERTIES *) &(pld->data.session_pl));
            break;

#ifdef FEATURE_MRDVR_SRS_CLIENT
        case DLNA_EV_RECORD_SCHEDULE_STATUS:
#ifdef ENABLE_METADATA_AGGREGATOR
            record_schedule_index = GetRecordScheduleInfoIndex(
                                            pld->data.record_schedule_pl.user_ctx);
            EPGE_DBG(("DLNA_EV_RECORD_SCHEDULE_STATUS: record_schedule_index[%d] upnp_status_code[%d]",
                    record_schedule_index, f_record_schedule_info[record_schedule_index].upnp_status_code));

            if (NAV_EC_SUCCESS == f_record_schedule_info[record_schedule_index].upnp_status_code)
            {
                if (ENG_RECORD_SCHEDULE_TYPE_CREATE == pld->data.record_schedule_pl.type)
                {
                    if(f_record_schedule_info[record_schedule_index].booking_state == RECORD_SCHEDULE_INVALID_BOOKING_STATE)
                    {
                        f_record_schedule_info[record_schedule_index].booking_state = RECORD_SCHEDULE_BOOKING_SUCCESS;
                        f_record_schedule_info[record_schedule_index].xtv_prog_id = pld->data.record_schedule_pl.xtv_prog_id;
                    }
                    else
                    {
                        f_record_schedule_info[record_schedule_index].booking_state = RECORD_SCHEDULE_SEIRES_BOOKING_SUCCESS;
                        f_record_schedule_info[record_schedule_index].signup_id = pld->data.record_schedule_pl.signup_id;
                        EPGE_DBG(("DLNA_Handler: Series booking Success: XTV Signup ID[%d]",
                                    f_record_schedule_info[record_schedule_index].signup_id));
                    }
                }

                if ((f_record_schedule_info[record_schedule_index].booking_type == XTV_BOOKING_TYPE_SERIES) &&
                    (f_record_schedule_info[record_schedule_index].booking_state == RECORD_SCHEDULE_BOOKING_SUCCESS))
                {
                    memset(&xtv_event_loc, 0x00, sizeof(LOCATOR));

                    status = APPBASE_CreateXTVEventLocatorForHomeNetwork(
                                        f_record_schedule_info[record_schedule_index].xtv_prog_id,
                                        f_booking_server.device_udn,
                                        &xtv_event_loc);
                    if (OK == status)
                    {
                        status = RequestSeriesInfoMetaData(pld->data.record_schedule_pl.user_ctx, &xtv_event_loc);
                    }
                    if (OK == status)
                    {
                        /* Waiting for getting the Data retriever callback */
                        EPGE_DBG(("DLNA_Handler: Waiting for Data retriever callback for getting Series Id"));
                    }
                    else
                    {
                        /* Destroy the param bag used for single record booking */
                        if (PARAMBAG_INVALID_HANDLE !=
                                f_record_schedule_info[record_schedule_index].param_bag_handle)
                        {
                            PARAMBAG_API_ParameterBagDestroy(
                                f_record_schedule_info[record_schedule_index].param_bag_handle);
                            f_record_schedule_info[record_schedule_index].param_bag_handle = PARAMBAG_INVALID_HANDLE;
                        }

                        EPGE_DBG(("DLNA_Handler: Failed to fetch series data...Notify to EPG Booking failed in Async context"));
                        XTVSIM_NotifyXTVEventStatus(f_record_schedule_info[record_schedule_index].src_locator,
                                        RECORD_SCHEDULE_STATUS_BOOKING_FAILED,
                                        create_rs_status);
                    }
                }
                else if (OK == TriggerMagAggregateItem(record_schedule_index,
                            (ENG_RECORD_SCHEDULE_TYPE_CREATE == pld->data.record_schedule_pl.type) ? TRUE : FALSE))
                {
                    /* Waiting for the cache update callback */
                    EPGE_DBG(("DLNA_Handler: Waiting for the Aggregate callback"));
                }
                else
                {
                    NotifyRecordScheduleStatus(&(pld->data.record_schedule_pl));
                }
            }
            /* Since the enry is not available in the server, remove the cache entry */
            else if ((UPNP_ERROR_CODE_NO_SUCH_RECORDING == f_record_schedule_info[record_schedule_index].upnp_status_code)
                    && (OK == TriggerMagAggregateItem(record_schedule_index, FALSE)))
            {
                /* Waiting for the cache update callback */
                EPGE_DBG(("DLNA_Handler: Waiting for the Aggregate callback"));
            }
            else
#endif
            {
                NotifyRecordScheduleStatus(&(pld->data.record_schedule_pl));
            }
            status = OK;
            break;

        case DLNA_EV_RECORD_SCHEDULE_STATUS_AGGREGATE:
            EPGE_DBG(("DLNA_Handler: DLNA_EV_RECORD_SCHEDULE_STATUS_AGGREGATE done. Notifying EPG"));
            NotifyRecordScheduleStatus(&(pld->data.record_schedule_pl));
            status = OK;
            break;

        case DLNA_EV_RECORD_SCHEDULE_STATUS_METADATA_RESPONSE:
            record_schedule_index = GetRecordScheduleInfoIndex(
                                            pld->data.record_schedule_pl.user_ctx);
            if (((f_record_schedule_info[record_schedule_index].cancel_option == XTV_EVENT_CANCEL_OPTION_NONE)
                    && (pld->data.record_schedule_pl.series_id != 0)) ||
                ((f_record_schedule_info[record_schedule_index].cancel_option != XTV_EVENT_CANCEL_OPTION_NONE)
                    && (pld->data.record_schedule_pl.signup_id != 0)))
            {
                f_record_schedule_info[record_schedule_index].series_id = pld->data.record_schedule_pl.series_id;
                f_record_schedule_info[record_schedule_index].signup_id = pld->data.record_schedule_pl.signup_id;

                if ((f_record_schedule_info[record_schedule_index].booking_type == XTV_BOOKING_TYPE_SERIES) &&
                    (f_record_schedule_info[record_schedule_index].booking_state == RECORD_SCHEDULE_BOOKING_SUCCESS))
                {
                    EPGE_DBG(("DLNA_Handler: Book for series after single booking done"));

                    /* Destroy the param bag used for single record booking */
                    if (PARAMBAG_INVALID_HANDLE !=
                            f_record_schedule_info[record_schedule_index].param_bag_handle)
                    {
                        PARAMBAG_API_ParameterBagDestroy(
                            f_record_schedule_info[record_schedule_index].param_bag_handle);
                        f_record_schedule_info[record_schedule_index].param_bag_handle = PARAMBAG_INVALID_HANDLE;
                    }

                    status = APPBASE_CreateXTVEventLocatorForHomeNetwork(
                                        f_record_schedule_info[record_schedule_index].xtv_prog_id,
                                        f_booking_server.device_udn,
                                        &xtv_event_loc);
                    if (OK == status)
                    {
                        status = ENGAPIDLNACreateRecordSchedule(&xtv_event_loc,
                                                        f_record_schedule_info[record_schedule_index].booking_type,
                                                        &create_rs_status);
                    }

                    if (status != OK)
                    {
                        EPGE_DBG(("DLNA_Handler: Failed to convert series Booking...Notify to EPG Booking failed in Async context"));
                        XTVSIM_NotifyXTVEventStatus(f_record_schedule_info[record_schedule_index].src_locator,
                                        RECORD_SCHEDULE_STATUS_BOOKING_FAILED,
                                        create_rs_status);
                    }
                }
                else
                {
                    memset(&group_loc, 0x00, sizeof(LOCATOR));

                    status = FormGroupEventLocatorForHomeNetwork(
                                    f_record_schedule_info[record_schedule_index].series_id,
                                    f_record_schedule_info[record_schedule_index].signup_id,
                                    &group_loc);
                    if (OK == status)
                    {
                        status = ENGAPIDLNADeleteRecordSchedule(&group_loc,
                                    f_record_schedule_info[record_schedule_index].cancel_option, &delete_rs_status);
                    }

                    if (OK != status)
                    {
                        EPGE_DBG(("DLNA_Handler: Failed to delete Booking...Notify to EPG Booking failed in Async context"));
                        XTVSIM_NotifyXTVEventStatus(f_record_schedule_info[record_schedule_index].src_locator,
                                        RECORD_SCHEDULE_STATUS_CANCELLATION_FAILED,
                                        FAILURE_REASON_UNKNOWN);
                    }
                }
            }
#ifdef ENABLE_METADATA_AGGREGATOR
            /* Since the enry is not available in the server, remove the cache entry */
            else if ((UPNP_ERROR_CODE_NO_SUCH_RECORDING == f_record_schedule_info[record_schedule_index].upnp_status_code)
                    && (OK == TriggerMagAggregateItem(record_schedule_index, FALSE)))
            {
                /* Waiting for the cache update callback */
                EPGE_DBG(("DLNA_Handler: Waiting for the Aggregate callback"));
            }
#endif /* ENABLE_METADATA_AGGREGATOR */
            else
            {
                EPGE_DBG(("DLNA_Handler: Failed to get DR data...Notify to EPG Booking failed in Async context"));
                NotifyRecordScheduleStatus(&(pld->data.record_schedule_pl));
            }
            break;
#endif /* FEATURE_MRDVR_SRS_CLIENT */
        default:
            break;
        }
    }

    EPGE_DBG(("DLNA_Handler: returns %d", status));
    return status;
}

STATUS DLNA_UpdateObjectProperties(_in_ ULONG property_type,
                         _in_ UBYTE *content_id, _in_ void *property_value)
{
    STATUS status = ERROR;
    UBYTE udn[NAV_MAX_UDN_LEN] = {0};
    UBYTE object_id[NAV_MAX_URI_LEN] = {0};
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SET_PARAMETER nav_set_param = {0};
#ifdef DLNA_UPDATE_PROPERTY_DEBUG
    USHORT byte_index = 0;
#endif

    EPGE_ENTRY_DBG(("DLNA_UpdateObjectProperties"));

    if ((NULL != content_id) && (NULL != property_value) &&
        (DLNA_PROPERRTY_TYPE_NONE < property_type &&
         property_type < DLNA_PROPERRTY_TYPE_LAST))
    {
        EPGE_DBG(("DLNA_UpdateObjectProperties: property_type[%d]"
          "content_id[%s] *property_value[0X%x]", property_type, content_id, property_value));

        status = CU_GetContentReference(content_id,
                        CU_GET_REF_TYPE_UDN, udn, NAV_MAX_UDN_LEN);
        status |= CU_GetContentReference(content_id,
                        CU_GET_REF_TYPE_OBJECT_ID, object_id, NAV_MAX_URI_LEN);

        EPGE_DBG(("DLNA_UpdateObjectProperties:CU_GetContentReference status [%d]", status));

        if (status == OK)
        {
            memcpy(nav_set_param.udn, udn, NAV_MAX_UDN_LEN);
            memcpy(nav_set_param.object_id, object_id, NAV_MAX_URI_LEN);

            switch (property_type)
            {
                case DLNA_PROPERRTY_TYPE_LVP:
                    nav_set_param.set_param_type = NAV_SET_PARAMETER_LVP;
                    sprintf((char *)nav_set_param.string_value, "%ld", (LONG)(*((LONG*)property_value)));
                    break;

                case DLNA_PROPERRTY_TYPE_IS_FULLY_VIEWED:
                    nav_set_param.set_param_type = NAV_SET_PARAMETER_FULLY_VIEW_STATUS;
                    sprintf((char *)nav_set_param.string_value, "%d", (*((BOOLEAN*)property_value)));
                    break;

                case DLNA_PROPERRTY_TYPE_IS_VIEWED:
                    nav_set_param.set_param_type = NAV_SET_PARAMETER_VIEW_STATUS;
                    sprintf((char *)nav_set_param.string_value, "%d", (*((BOOLEAN*)property_value)));
                    break;

#ifdef FEATURE_HEP_BILL_ON_VIEW
                case DLNA_PROPERRTY_TYPE_VIEWED_REPORTED:
                    nav_set_param.set_param_type = NAV_SET_PARAMETER_REPORTED_VIEWED;
                    ((XTV_EVENT_REPORTED_VIEWED_INFO*)property_value)->report_status =
                                                              HEP_VIEW_REPORT_STATUS_INVALID;

                    CMC_UTIL_ConvertBytesToHexString((UBYTE*)property_value,
                        sizeof(XTV_EVENT_REPORTED_VIEWED_INFO),
                        (UBYTE*)nav_set_param.string_value, NAV_MAX_STR_LEN);
    #ifdef DLNA_UPDATE_PROPERTY_DEBUG
                    EPGE_DBG(("DLNA_UpdateObjectProperties: REPORTED_VIEWED property."));
                    for(byte_index = 0; byte_index < NAV_MAX_STR_LEN; byte_index++)
                    {
                        EPGE_DBG(("0x%x ", nav_set_param.string_value[byte_index]));
                    }
                    EPGE_DBG(("DLNA_UpdateObjectProperties: REPORTED_VIEWED property value : "));
                    for(byte_index = 0; byte_index < sizeof(XTV_EVENT_REPORTED_VIEWED_INFO); byte_index++)
                    {
                       EPGE_DBG(("0x%x ", ((UBYTE*)property_value)[byte_index]));
                    }
    #endif /* DLNA_UPDATE_PROPERTY_DEBUG */
                    break;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

                default:
                    status = ERROR;
                    EPGE_ERROR_DBG(("DLNA_UpdateObjectProperties invalid property type"));
                    break;
            }
        }

        if (status == OK)
        {
            EPGE_DBG(("DLNA_UpdateObjectProperties:Value: [%s]", nav_set_param.string_value));
            /* Session handle is sent as invalid since Navigator is not
               using the handle. Also since engine is not intrested in
               callback notification its also set as NULL */
            nav_status = NAVIGATOR_API_SetObjectValue(NAV_INVALID_HANDLE,
                                     NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                     &nav_set_param, NULL, f_setparam_user_context);

            if ((nav_status != NAV_STATUS_OK) && (nav_status != NAV_STATUS_ASYNC))
            {
                status = ERROR;
            }
        }
    }

    EPGE_DBG(("DLNA_UpdateObjectProperties: status [%d]", status));
    EPGE_EXIT_DBG(("DLNA_UpdateObjectProperties"));
    return status;
}

#ifdef FEATURE_MRDVR_SRS_CLIENT

STATUS DLNA_SetBookingServerDetails(UBYTE *device_udn)
{
#ifdef ENABLE_METADATA_AGGREGATOR
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    MAG_USHORT cnt = 0;
    MAG_MONITOR_SERVER_INFO serv_info = {{0}};
#endif

    EPGE_DBG(("DLNA_SetBookingServerDetails: Booking server set with DLNA. UDN: [%s]",device_udn));
    memcpy(f_booking_server.device_udn,device_udn,NAV_MAX_UDN_LEN);

#ifdef ENABLE_METADATA_AGGREGATOR
    /* Server count is set as 1 as we support only 1 server from EPG for cache currently */
    cnt = 1;
    strncpy((char *)serv_info.udn, (const char *)f_booking_server.device_udn, MAG_MAX_UDN_LEN);
    ret_status = MAG_SetServerListToMonitor(&serv_info, cnt);
    if(ret_status != MAG_STATUS_OK)
    {
        EPGE_DBG(("MAG_SetServerListToMonitor: FAIL status [%x]", ret_status));
    }
#endif
    return OK;
}

#endif  /* FEATURE_MRDVR_SRS_CLIENT */

/***************************STATIC FUNCTIONS***********************************/
/*callback function to get device discovery status*/
static NAV_API_STATUS NavDeviceDiscoveryStatusClBk(NAV_OPERATION_HANDLE session_handle,
                                             NAV_ULONG device_number,
                                             NAV_DEVICE_NOTIFY_TYPE notification,
                                             NAV_API_TYPE api_type,
                                             NAV_USHORT upnp_error_code)
{
    ENG_DLNA_PAYLOAD pld = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("NavDeviceDiscoveryStatusClBk"));

    pld.event = DLNA_EV_DEV_DISCOVERY_STATUS;
    pld.data.discovery_pl.discovery_session_handle = session_handle;
    pld.data.discovery_pl.device_number = device_number;
    pld.data.discovery_pl.notification = notification;
    pld.data.discovery_pl.api_type = api_type;
    pld.data.discovery_pl.upnp_error_code = upnp_error_code;

    status = APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION, &pld, sizeof(ENG_DLNA_PAYLOAD));

     EPGE_DBG(("NavDeviceDiscoveryStatusClBk: session_handle[0x%x] device_number[%d]",
        session_handle, device_number));

    EPGE_EXIT_DBG(("NavDeviceDiscoveryStatusClBk"));

    return (status == OK)? NAV_STATUS_OK: NAV_STATUS_NOT_OK;
}

static NAV_API_STATUS NavBrowseResponseClBk(NAV_OPERATION_HANDLE session_handle,
                                      void *browse_response,
                                      NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                      NAV_API_TYPE api_type,
                                      NAV_INT32 upnp_error_code,
                                      NAV_USER_COOKIE user_ctx)
{
    STATUS status = ERROR;
    ENG_DLNA_PAYLOAD pld = {0};

    EPGE_ENTRY_DBG(("NavBrowseResponseClBk"));
    if (browse_response != NULL)
    {
        pld.event = DLNA_EV_BROWSE_REQ_RESPONSE;
        pld.data.browse_pl.browse_session_handle = session_handle;
        pld.data.browse_pl.browse_response = *(NAV_BROWSE_RESPONSE *)browse_response;
        pld.data.browse_pl.ntfy_type = ntfy_type;
        pld.data.browse_pl.api_type = api_type;
        pld.data.browse_pl.upnp_error_code = upnp_error_code;
        pld.data.browse_pl.user_ctx = user_ctx;

        status = APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION, &pld, sizeof(ENG_DLNA_PAYLOAD));
        EPGE_DBG(("NavBrowseResponseClBk:session_handle[%lu]", session_handle));
    }
    else
    {
        EPGE_ERROR_DBG(("NavBrowseResponseClBk: browse_response NULL !"));
    }
    EPGE_EXIT_DBG(("NavBrowseResponseClBk"));

    return (status == OK)? NAV_STATUS_OK: NAV_STATUS_NOT_OK;
}

static NAV_API_STATUS NavSessionPropertiesClBk(NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested)
{
    ENG_DLNA_PAYLOAD pld = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("NavSessionPropertiesClBk"));
    if (properties != NULL)
    {
        pld.event = DLNA_EV_SESSION_PROP_QUERY_RESPONSE;
        pld.data.session_pl.session_type = session_type;
        pld.data.session_pl.session_handle = session_handle;
        memcpy( &pld.data.session_pl.properties, properties, sizeof(NAV_SESSION_PROPERTY));
        pld.data.session_pl.num_properties_requested = num_properties_requested;
        pld.data.session_pl.user_ctx = 0;

        status = APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION, &pld, sizeof(ENG_DLNA_PAYLOAD));
    }
    EPGE_DBG(("NavSessionPropertiesClBk: session_handle[%lu]", session_handle));
    EPGE_EXIT_DBG(("NavSessionPropertiesClBk"));

    return (status == OK)? NAV_STATUS_OK: NAV_STATUS_NOT_OK;
}

static void GetDeviceAuthenticationSettings(
                 _in_out_ NAV_PARAM_AUTHENTICATION_SETTINGS *auth_setting)
{
    UBYTE idx = 0;
    USHORT num_filters = 0;
    ENG_DLNA_DEVICE_DISCOVERY_CONFIG *dev_disc_config = NULL;
#ifdef ENABLE_IP_CLIENT_ONEWAY
    VGDRM_DRMA_STATUS activation_status = VGDRM_DRMA_STATUS_ERROR;
#endif

    num_filters = CLIENT_NumDLNADeviceDiscoveryConfiguration();
    EPGE_DBG(("GetDeviceAuthenticationSettings: Number of device filters:[%d]", num_filters));

    num_filters = (num_filters > NAV_MAX_NUM_OF_DEVICE_FILTERS) ?
        NAV_MAX_NUM_OF_DEVICE_FILTERS : num_filters;

    for (idx = 0; idx < num_filters; idx++)
    {
        dev_disc_config = NULL;
        CLIENT_GetDLNADeviceDiscoveryConfiguration(idx, &dev_disc_config);

        if (NULL != dev_disc_config)
        {
            EPGE_DBG(("GetDeviceAuthenticationSettings:idx[%d] dev_filter[%d], auth type:[%d]",
                       idx, dev_disc_config->dev_filter_type,
            dev_disc_config->authentication_type));

#ifdef ENABLE_IP_CLIENT_ONEWAY
            /*In case of one way DRM activation if DRM not active divce discovery shall happen using dummy authentication,
                        after that MGWClient shall initiate SAC4 once DRM is activated*/
            if(OK == APIDRMGetActivationStatus(&activation_status))
            {
                if( (activation_status != VGDRM_DRMA_STATUS_ACTIVATED) &&
                    (dev_disc_config->dev_filter_type == DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIAGATEWAY) &&
                    (dev_disc_config->authentication_type != ENG_DLNA_AUTHENTICATION_TYPE_NONE))
                {
                    dev_disc_config->authentication_type = ENG_DLNA_AUTHENTICATION_TYPE_NONE;
                }
            }
#endif
            auth_setting->no_of_servers++;
            auth_setting->auth_settings[idx].authentication_type =
                GetNavAuthTypeFromEngineType(dev_disc_config->authentication_type);
            auth_setting->auth_settings[idx].server_type =
                GetNavServerTypeFromEngineType(dev_disc_config->dev_filter_type);
        }
    }
}

static NAV_SERVER_TYPE GetNavServerTypeFromEngineType(_in_ USHORT engine_type)
{
    NAV_SERVER_TYPE nav_server_type = NAV_SERVER_TYPE_INVALID;

    switch(engine_type)
    {
        case DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIASHARE:
            nav_server_type = NAV_SERVER_TYPE_MEDIASHARE;
            break;
        case DLNA_DEV_DISCOVERY_FILTER_MASK_MRDVR:
            nav_server_type = NAV_SERVER_TYPE_MRDVR;
            break;
        case DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIAGATEWAY:
            nav_server_type = NAV_SERVER_TYPE_MEDIAGATEWAY;
            break;
        case DLNA_DEV_DISCOVERY_FILTER_MASK_VIDEOSCAPE:
            nav_server_type = NAV_SERVER_TYPE_VIDEOSCAPE;
            break;
        default :
            nav_server_type = NAV_SERVER_TYPE_INVALID;
            break;
    }

    return nav_server_type;
}

static NAV_AUTHENTICATION_TYPE GetNavAuthTypeFromEngineType(_in_ ENG_DLNA_AUTHENTICATION_TYPE eng_auth_type)
{
    NAV_AUTHENTICATION_TYPE nav_auth_type = NAV_AUTHENTICATION_TYPE_NONE;

    switch(eng_auth_type)
    {
        case ENG_DLNA_AUTHENTICATION_TYPE_SAC4:
            nav_auth_type = NAV_AUTHENTICATION_TYPE_SAC4;
            break;
        default :
            nav_auth_type = NAV_AUTHENTICATION_TYPE_NONE;
            break;
    }

    return nav_auth_type;
}

static ENG_DLNA_STATUS SetDLNASettingsToParambag(_in_ ENG_DLNA_SETTINGS *dlna_settings,
                _in_out_ ENG_DLNA_PARAM_BAG *eng_param_bag)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_OK;
    NAV_DEVICE_FILTER device_filter = {0};
    USHORT filter_count = 0;
    PARAMBAG_API_STATUS parambag_api_status = PARAMBAG_STATUS_OK;
    USHORT usr_agnt_len = 0;

    if ((dlna_settings->commit_mask & DLNA_COMMIT_USER_AGENT) == DLNA_COMMIT_USER_AGENT)
    {
        APIStrLen(dlna_settings->user_agent_str,  &usr_agnt_len);

        dlna_status |= FillParameterBag(eng_param_bag,
                                NAV_PARAM_TYPE_GENERIC_USER_AGENT,
                                PARAMBAG_PARAM_DATATYPE_STRING,
                                dlna_settings->user_agent_str,  usr_agnt_len);
        EPGE_DBG(("SetDLNASettingsToParambag: user_agent_st [%s]", dlna_settings->user_agent_str));
        EPGE_DBG(("SetDLNASettingsToParambag: usr_agnt_len [%d]", usr_agnt_len));
        EPGE_DBG(("SetDLNASettingsToParambag: DLNA_COMMIT_USER_AGENT dlna_status:%d ", dlna_status));
    }

    if ((dlna_settings->commit_mask & DLNA_COMMIT_DEVICE_FILTER) == DLNA_COMMIT_DEVICE_FILTER)
    {
        device_filter.number_of_device_filters = dlna_settings->client_settings.n_device_filters;
        EPGE_DBG(("SetDLNASettingsToParambag: DLNA_COMMIT_DEVICE_FILTER number_of_device_filters:%d ", device_filter.number_of_device_filters));

        for (filter_count = 0; filter_count < device_filter.number_of_device_filters; filter_count++)
        {
                APIStrLen(dlna_settings->client_settings.device_description[filter_count],
                                   (USHORT*)&(device_filter.device_filters[filter_count].string_len));

                EPGE_DBG(("SetDLNASettingsToParambag: string_len:%d ", device_filter.device_filters[filter_count].string_len));

                memcpy(device_filter.device_filters[filter_count].string,
                    dlna_settings->client_settings.device_description[filter_count],
                    device_filter.device_filters[filter_count].string_len);
               EPGE_DBG(("SetDLNASettingsToParambag: string:%s ", device_filter.device_filters[filter_count].string));
         }

         dlna_status |= FillParameterBag(eng_param_bag,
                                NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER,
                                PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                &(device_filter),
                                sizeof(NAV_DEVICE_FILTER));
        EPGE_DBG(("SetDLNASettingsToParambag: FillParameterBag dlna_status:%d ", dlna_status));
    }

    if ((dlna_settings->commit_mask & DLNA_COMMIT_AUTHENTICATION_SETTINGS) ==
              DLNA_COMMIT_AUTHENTICATION_SETTINGS)
    {
        dlna_status |= FillParameterBag(eng_param_bag,
                                        NAV_PARAM_TYPE_AUTHENTICATION_SETTINGS,
                                        PARAMBAG_PARAM_DATATYPE_AGGREGATE,
                                        &dlna_settings->auth_setting, sizeof(NAV_PARAM_AUTHENTICATION_SETTINGS));
        EPGE_DBG(("SetDLNASettingsToParambag: DLNA_COMMIT_AUTHENTICATION_SETTINGS dlna_status:%d ", dlna_status));
    }

    if ((ENG_DLNA_OK == dlna_status) && (eng_param_bag->n_params > 0))
    {
            parambag_api_status = PARAMBAG_API_SetParameter(eng_param_bag->handle,
                eng_param_bag->params, eng_param_bag->n_params);
            EPGE_DBG(("SetDLNASettingsToParambag: PARAMBAG_API_SetParameter parambag_api_status:[%d] ", parambag_api_status));

            if (parambag_api_status != PARAMBAG_STATUS_OK)
            {
                dlna_status = ENG_DLNA_NOT_OK;
                EPGE_ERROR_DBG(("SetDLNASettingsToParambag dlna_status = %ul",dlna_status));
            }
    }

    EPGE_DBG(("SetDLNASettingsToParambag: dlna_status:%d ", dlna_status));

    return dlna_status;
}

static STATUS HandleDeviceDiscoveryStatus(_in_ void *payload)
{
    STATUS status = ERROR;
    PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld = (PL_ENG_DLNA_DEV_DISCOVERY_EVENT *) payload;

    EPGE_DBG(("HandleDeviceDiscoveryStatus: device_number %d pld->notification [%d]",
        pld->device_number, pld->notification));

    switch (pld->notification)
    {
    case NAV_DEV_ADDED_COMPATIBLE:
        status = ProcessDeviceAdded(pld);
        break;
    case NAV_DEV_REMOVED:
        status = ProcessDeviceRemoved(pld);
        break;
    case NAV_DEV_UPDATE:
        status = ProcessDeviceUpdated(pld);
        break;
    /* For a device discovery initiated by EPG, if the list of devices already
       available with Navigator, NAV_DEV_RETRIEVE_LIST will be returned as
       an asynchronous response. */
    case NAV_DEV_RETRIEVE_LIST:
        status = ProcessDeviceRetrieveList(pld);
        break;
    case NAV_DEV_DISCOVERY_TIMEOUT:
        NotifyDeviceDiscoveryStatus(pld, DISCOVERY_COMPLETED);
        status = OK;
        break;
    case NAV_DEV_DISCOVERY_FAILED:
        NotifyDeviceDiscoveryStatus(pld, DISCOVERY_FAILED);
        status = OK;
        break;
    default:
        EPGE_DBG(("HandleDeviceDiscoveryStatus: Unhandled device notification. "));
        break;
    }

    EPGE_DBG(("HandleDeviceDiscoveryStatus: returns %d", status));
    return status;
}

static STATUS HandleBrowseRequestResponse(_in_ void *payload)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    PL_ENG_DLNA_BROWSE_RESPONSE *pld = (PL_ENG_DLNA_BROWSE_RESPONSE*) payload;
    NAV_BROWSE_RESPONSE nav_browse_response = pld->browse_response;

    /* Check for the validity of Browse Response. */
    dlna_status = GetBrowseResultSlot(pld->browse_session_handle, pld->user_ctx, &slot);

    EPGE_DBG(("HandleBrowseRequestResponse: Result slot[%d] browse_session_handle[%lu] "
        "user_ctx[%lu] resultcount[%d] total_count[%d] ntfy_type[%d]", slot,
        pld->browse_session_handle, pld->user_ctx, nav_browse_response.number_returned,
        nav_browse_response.total_count, pld->ntfy_type));
    if (ENG_DLNA_OK == dlna_status)
    {
        /* Copy the Browse response from Navigator */
        memcpy(&f_browse_result[slot].nav_response, &nav_browse_response, sizeof(NAV_BROWSE_RESPONSE));

        /* MediaShare response is populated by Navigator.*/
        if ((NAV_MEDIASHARE_RESPONSE == nav_browse_response.type) &&
            (nav_browse_response.p_dlna_object == f_browse_result[slot].browsed_objects))
        {
            EPGE_DBG(("HandleBrowseRequestResponse: MediaShare Response... Do nothing!"));
            status = OK;
        }
#ifdef ENABLE_MR_DVR_CLIENT
        /* If Browse response is MRDVR, for the number of objects returned
           extract the properties individually. */
        else if (NAV_MRDVR_RESPONSE == nav_browse_response.type)
        {
            EPGE_DBG(("HandleBrowseRequestResponse: Number of results retrieved before[%d]"
                "pld->ntfy_type[%d]",f_browse_result[slot].nav_response.number_returned,
                pld->ntfy_type));

            if ((pld->ntfy_type == NAV_BROWSE_OK) &&
               (f_browse_result[slot].nav_response.number_returned > 0))
            {
                status = GetBrowseResultObjectProperties(slot);
            }
            else
            {
                status = OK;
                /* If we select a server which doesnt have ethernet connection
                   the number of objects returned will be zero. */
                f_browse_result[slot].nav_response.number_returned = 0;
            }
            NAVTOOLS_API_DestroyRespHandle(f_browse_result[slot].nav_response.mrdvr_resp_handle);
            EPGE_DBG(("HandleBrowseRequestResponse: Number of results retrieved after[%d]",
                       f_browse_result[slot].nav_response.number_returned));
        }
#endif  /* ENABLE_MR_DVR_CLIENT */
        else
        {
            ENGAPIDLNAFreeBrowseResultSlot(slot);
            EPGE_DBG(("HandleBrowseRequestResponse: Invalid pointer! browsed_objects[%p]"
                "p_dlna_object[%p]", f_browse_result[slot].browsed_objects,
                nav_browse_response.p_dlna_object));
        }

        if (OK == status)
        {
            f_browse_result[slot].results_available = TRUE;
            f_browse_result[slot].ntfy_type =  pld->ntfy_type;
            f_browse_result[slot].api_type = pld->api_type;
            f_browse_result[slot].upnp_error_code = pld->upnp_error_code;

            NotifyBrowseResponse(pld->browse_session_handle, slot);
        }
    }

    EPGE_DBG(("HandleBrowseRequestResponse: return status %d", status));
    return status;
}

static STATUS HandleSessionPropertyQueryResponse(_in_ void *payload)
{
    USHORT slot_num = 0;
    STATUS status = ERROR;
    ENG_DLNA_STATUS dlna_status =ENG_DLNA_NOT_OK;
    NAV_PLYALIST_PARAMETERS *playlist_params = NULL;
    PL_ENG_DLNA_SESSION_PROPERTIES *pld = NULL;

    if (NULL != payload)
    {
        pld = (PL_ENG_DLNA_SESSION_PROPERTIES *) payload;

        EPGE_DBG(("HandleSessionPropertyQueryResponse: pld->properties.type [%d]", pld->properties.type));

        switch (pld->properties.type)
        {
        case NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS:
        {
            playlist_params = (NAV_PLYALIST_PARAMETERS *)pld->properties.data.aggr_data.data;
            dlna_status = GetPlaylistQueryResponseSlot(pld->session_handle, &slot_num);

            if (dlna_status  == ENG_DLNA_OK)
            {
                if (&f_playlist_query_response[slot_num].nav_callback_data
                        == playlist_params->application_mem.allocated_memory)
                {
                    EPGE_DBG(("HandleSessionPropertyQueryResponse: pld->properties.status [%d]"
                        "total_count [%d], index_of_file [%d]", pld->properties.status,
                        f_playlist_query_response[slot_num].nav_callback_data.total_count,
                        f_playlist_query_response[slot_num].nav_callback_data.index_of_file));

                    NotifyPlayListQueryResponse(pld->session_handle, pld->properties.status,
                        &f_playlist_query_response[slot_num].nav_callback_data);
                    status = OK;
                }
                else
                {
                    EPGE_ERROR_DBG(("HandleSessionPropertyQueryResponse: Invalid Buffer Pointer!"
                        " Memory provided by Engine [%u], Memory given in Navigator response [%u]",
                        pld->properties.status, &f_playlist_query_response[slot_num].nav_callback_data,
                        playlist_params->application_mem.allocated_memory));
                }
                FreePlaylistQueryResponseSlot(pld->session_handle);
            }
            else
            {
                EPGE_ERROR_DBG(("HandleSessionPropertyQueryResponse: Invalid Resposne."
                    " No query response is awaited for session handle [%u]", pld->session_handle));
            }
        }
        break;

        default:
            EPGE_ERROR_DBG(("HandleSessionPropertyQueryResponse: Unhandled "
                    "session property: type[%d]", pld->properties.type));
            break;
        }
    }

    EPGE_DBG(("HandleSessionPropertyQueryResponse: return status %d", status));
    return status;
}

static STATUS ProcessDeviceRetrieveList(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_USHORT device_count = 0;
    NAV_ULONG count = 0;
    NAV_DEVICE_LIST_REQUEST device_list_req = {0,};
    ENG_DLNA_SESSION_PROP_QUERY_PARAMS query_params = {0};
    NAV_PARTIAL_DEVICE_INFO *dev_info_list = NULL;

    /*
    * On getting device list ready notification,
    *  1. Get the number of devices already retrieved.
    *  2. If retrieved count is greater than 0, in a loop for those count execute
    *     step 3 else execute step 4.
    *  3. Query the dev info from CORE and update in the Engine device cache.
    *  4. Notify to EPG with status as Discovery Completed.
    */
    query_params.session_handle = payload->discovery_session_handle;
    query_params.property_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT;
    query_params.property_params.int_value = 0;
    dlna_status = GetSessionProperty(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                    &query_params);

    device_count = (NAV_USHORT)query_params.property_params.int_value;

    /* NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT is a synchronous property. */
    if ((ENG_DLNA_OK == dlna_status) && (0 < device_count))
    {
        EPGE_DBG(("ProcessDeviceRetrieveList:  count: [%d]", device_count));

        device_list_req.starting_index = 0;
        device_list_req.requested_count = (NAV_USHORT)device_count;
        device_list_req.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        device_list_req.application_mem.allocated_memory =
            APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count);

        device_list_req.application_mem.allocate_size =
            sizeof(NAV_PARTIAL_DEVICE_INFO) * device_count;

        if (NULL != device_list_req.application_mem.allocated_memory)
        {
            memset(&query_params, 0, sizeof(ENG_DLNA_SESSION_PROP_QUERY_PARAMS));
            query_params.property_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC;
            query_params.session_handle = payload->discovery_session_handle;
            query_params.property_params.aggr_data.data = (void *)&device_list_req;
            query_params.property_params.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

            dlna_status = GetSessionProperty(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                            &query_params);

            /* NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC is a synchronous
               request and hence should return the device list synchronously. */
            if (ENG_DLNA_OK == dlna_status)
            {
                /* Partial Device Info available, hence add the devices to the
                   Engine cache. */
                dev_info_list = (NAV_PARTIAL_DEVICE_INFO *) device_list_req.application_mem.allocated_memory;
                for (count = 0; count < device_count; count++)
                {
                    AddDeviceToList(&dev_info_list[count], payload->discovery_session_handle);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ProcessDeviceRetrieveList: GetSessionProperty() failed "
                    "for NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC property."));
            }

            /* Free the memory allocated for the partial device info list. */
            APIFree(device_list_req.application_mem.allocated_memory);
            device_list_req.application_mem.allocated_memory = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessDeviceRetrieveList: APIMalloc() Failed."));
            dlna_status = ENG_DLNA_NOT_OK;
        }
    }
    else if ((ENG_DLNA_OK == dlna_status) && (0 == device_count))
    {
        EPGE_DBG(("ProcessDeviceRetrieveList:  count: [%d], Notify EPG with discovery status as completed",
            device_count));
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessDeviceRetrieveList: GetSessionProperty() failed "
            "for NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT property: status: [%d]"
            " device_count: [%d]", dlna_status, device_count));
    }

    if (ENG_DLNA_OK == dlna_status)
    {
        /* Notify device discovery status to EPG. */
        NotifyDeviceDiscoveryStatus(payload, DISCOVERY_COMPLETED);
    }
    else
    {
        /* Notify device discovery status to EPG. */
        NotifyDeviceDiscoveryStatus(payload, DISCOVERY_FAILED);
    }

    return ((ENG_DLNA_OK == dlna_status) ? OK : ERROR);
}

static STATUS ProcessDeviceAdded(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload)
{
    STATUS status = ERROR;
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info = NULL;

    partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*) APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

    if (NULL != partial_dev_info)
    {
        /*
        * On addition of new device,
        *  1. query the dev info from CORE and
        *  2. if the info is available, notify to EPG.
        */
        status = RequestDeviceInfo(payload->discovery_session_handle,
                        payload->device_number,
                        NAV_DEVICE_INFO_PARTIAL,
                        partial_dev_info,
                        sizeof(NAV_PARTIAL_DEVICE_INFO));

        if (status == OK)
        {
            EPGE_DBG(("ProcessDeviceAdded:  Dev Num:[%d], Dev Name:[%s] control_url:[%s]"
                "\nmodel_number:[%s] \nUDN:[%s] auth_status:[%d] drm_device_id:[%s]", partial_dev_info->device_number,
                partial_dev_info->friendly_name, partial_dev_info->control_url,
                partial_dev_info->model_number,partial_dev_info->udn, partial_dev_info->auth_status,partial_dev_info->drm_device_id));

            AddDeviceToList(partial_dev_info, payload->discovery_session_handle);

            NotifyDeviceUpdate(payload->discovery_session_handle, NAV_DEV_ADDED_COMPATIBLE,
                partial_dev_info);
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessDeviceAdded: Failed to notify EPG."));
        }

        APIFree(partial_dev_info);
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessNewDeviceAdded: Failed Memory allocation"));
    }

    EPGE_DBG(("ProcessNewDeviceAdded: return status [%d]", status));
    return status;
}

static STATUS ProcessDeviceRemoved(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload)
{
    STATUS status = ERROR;
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info = NULL;

    partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*) APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
    if (NULL != partial_dev_info)
    {
        status = RemoveDeviceFromList(payload->device_number,
                                    payload->discovery_session_handle, partial_dev_info);
        NotifyDeviceUpdate(payload->discovery_session_handle, payload->notification, partial_dev_info);
        APIFree(partial_dev_info);
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessDeviceRemoved: Failed Memory allocation"));
    }

    return status;
}

static STATUS ProcessDeviceUpdated(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *payload)
{
    STATUS status = ERROR;
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info = NULL;

    partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*) APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

    if (NULL != partial_dev_info)
    {
        status = RequestDeviceInfo(payload->discovery_session_handle,
                        payload->device_number,
                        NAV_DEVICE_INFO_PARTIAL,
                        partial_dev_info,
                        sizeof(NAV_PARTIAL_DEVICE_INFO));

        if (status == OK)
        {
            EPGE_DBG(("ProcessDeviceUpdated:  Dev Num [%d], Dev"
                " Name [%s] \ncontrol_url [%s] \nmodel_number[%s] ",
                partial_dev_info->device_number, partial_dev_info->friendly_name,
                partial_dev_info->control_url, partial_dev_info->model_number));

            UpdateDeviceInList(partial_dev_info, payload->discovery_session_handle);
            NotifyDeviceUpdate(payload->discovery_session_handle, NAV_DEV_UPDATE,
                partial_dev_info);
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessDeviceUpdated: Failed to notify EPG."));
        }

        APIFree(partial_dev_info);
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessDeviceUpdated: Failed Memory allocation"));
    }

    EPGE_DBG(("ProcessDeviceUpdated: return status [%d]", status));
    return status;
}

static STATUS StartDeviceDiscovery(_in_ PARAMBAG_PARAMETER_BAG param_bag_handle,
                                   _out_ ULONG *session_handle)
{
    STATUS status = ERROR;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    EPGE_IPC_MILESTONE_DBG(("IPCMSB StartDeviceDiscovery"));

    nav_status = NAVIGATOR_API_DeviceDiscoveryStart(session_handle, param_bag_handle,
                                NavDeviceDiscoveryStatusClBk);

    /*Starting Device discovery is async in navigator*/
    if (NAV_STATUS_ASYNC == nav_status)
    {
        status = OK;
        EPGE_DBG(("StartDeviceDiscovery: Session created successfully."
            " Session_handle [%u]", *session_handle));
    }
    else
    {
        EPGE_ERROR_DBG(("StartDeviceDiscovery: failed to start Discovery"
            " .nav_status [%d]", nav_status));
    }
    return status;
}

static ENG_DLNA_STATUS FillParameterBag(_in_ ENG_DLNA_PARAM_BAG *param_bag,
                                        _in_ PARAMBAG_PARAM_TYPE param_type,
                                        _in_ PARAMBAG_PARAM_DATATYPE data_type,
                                        _in_ void *param_data,
                                        _in_ ULONG data_size)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_OK;
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_NOT_OK;

    param_bag->params[param_bag->n_params].type = param_type;
    param_bag->params[param_bag->n_params].data_type = data_type;

    switch (data_type)
    {
    case PARAMBAG_PARAM_DATATYPE_INT:
        param_bag->params[param_bag->n_params].data.int_value = *(PARAMBAG_UINT32*) param_data;
        break;
    case PARAMBAG_PARAM_DATATYPE_STRING:
        param_bag->params[param_bag->n_params].data.string_data.string = (PARAMBAG_UBYTE *) param_data;
        param_bag->params[param_bag->n_params].data.string_data.string_len = data_size;
        break;
    case PARAMBAG_PARAM_DATATYPE_AGGREGATE:
        param_bag->params[param_bag->n_params].data.aggr_data.data = param_data;
        param_bag->params[param_bag->n_params].data.aggr_data.data_len = data_size;
        break;
    default:
        EPGE_DBG(("FillParameterBag: Invalid data type"));
        dlna_status = ENG_DLNA_NOT_OK;
        break;
    }
    param_bag->n_params++;

    /* Instead of setting the parameters individually, we are setting the
     * parameters as chunks of DLNA_MAX_PARAM_BAG_SIZE.
     */
    if (param_bag->n_params == DLNA_MAX_PARAM_BAG_SIZE)
    {
        param_bag_status = PARAMBAG_API_SetParameter(param_bag->handle,
            param_bag->params, param_bag->n_params);
        ResetParameterBag(param_bag);

        if (PARAMBAG_STATUS_OK != param_bag_status)
        {
            dlna_status = ENG_DLNA_PARAM_SET_FAILED;
        }
    }

    EPGE_DBG(("FillParameterBag: return status [%d]", dlna_status));
    return dlna_status;
}

static void ResetParameterBag(_in_ ENG_DLNA_PARAM_BAG *param_bag)
{
    param_bag->n_params = 0;
    memset(param_bag->params, 0, sizeof(PARAMBAG_BAG_PARAMETER) * DLNA_MAX_PARAM_BAG_SIZE);
}

static ENG_DLNA_STATUS SetBrowseSessionParameters(_in_ ULONG param_bag_handle,
    _in_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    ENG_DLNA_PARAM_BAG eng_param_bag; /* memset to '0' later, to avoid Klocwork warning. :( */
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_OK;
    STATUS status = ERROR;

    if (param_bag_handle != NAV_INVALID_HANDLE)
    {
        memset(&eng_param_bag, 0, sizeof(ENG_DLNA_PARAM_BAG));
        eng_param_bag.handle = param_bag_handle;

        dlna_status = FillParameterBag(&eng_param_bag,
            NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE,
            PARAMBAG_PARAM_DATATYPE_INT, &f_dlna_self_config.device_type,
            sizeof(ULONG));

        dlna_status |= FillParameterBag(&eng_param_bag,
            NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE,
            PARAMBAG_PARAM_DATATYPE_STRING, session_settings->accept_lang,
            strlen((char*)session_settings->accept_lang));

        dlna_status |= FillParameterBag(&eng_param_bag,
            NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA,
            PARAMBAG_PARAM_DATATYPE_AGGREGATE, &session_settings->sort_criteria,
            sizeof(NAV_PARAM_SORT_CRITERIA));

        status = GetPartialDeviceInfoWithID(session_settings->device_id, &f_partial_dev_info);
        if (OK == status)
        {
            dlna_status |= FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                PARAMBAG_PARAM_DATATYPE_AGGREGATE, &f_partial_dev_info,
                sizeof(NAV_PARTIAL_DEVICE_INFO));
        }

        EPGE_DBG(("SetBrowseSessionParameters:\n device_type [%d]\n accept_lang [%s]\n"
            " sort_order [%d]\n type_of_sort [%d]", f_dlna_self_config.device_type,
            session_settings->accept_lang, session_settings->sort_criteria.sort_order,
            session_settings->sort_criteria.type_of_sort));

        if (ENG_DLNA_OK == dlna_status && eng_param_bag.n_params > 0)
        {
            param_bag_status = PARAMBAG_API_SetParameter(eng_param_bag.handle,
                eng_param_bag.params, eng_param_bag.n_params);
        }

        if (PARAMBAG_STATUS_OK != param_bag_status)
        {
            dlna_status = ENG_DLNA_PARAM_SET_FAILED;
        }
    }

    return dlna_status;
}

static void NotifyDeviceDiscoveryStatus(_in_ PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld,
                            _in_ ENG_DLNA_DEVICE_DISCOVERY_STATUS discovery_status)

{
    EPGE_DBG(("NotifyDeviceDiscoveryStatus: dev_discovery_status [%d], api_type = [%d], upnp_error_code = [%d]",
        discovery_status, pld->api_type, pld->upnp_error_code));

    if (f_device_discovery_status_handler != NULL)
    {
        f_device_discovery_status_handler(pld, discovery_status);
    }
}

static void NotifyDeviceUpdate(_in_ ULONG session_handle,
    _in_ NAV_DEVICE_NOTIFY_TYPE device_update,
    _in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    EPGE_DBG(("NotifyDeviceUpdate: device_update [%d]", device_update));

    if (f_device_update_handler != NULL)
    {
        f_device_update_handler(session_handle, device_update, partial_dev_info);
    }
}

static void NotifyBrowseResponse(_in_ NAV_OPERATION_HANDLE browse_session_handle,
                                 _in_ USHORT result_slot)
{

    if (f_browser_response_handler != NULL)
    {
        f_browser_response_handler(browse_session_handle, result_slot);
    }
}

static void NotifyPlayListQueryResponse(_in_ ULONG session_handle,
    _in_ NAV_PROPERTY_QUERY_STATUS query_status, _in_ NAV_PLYALIST_CALLBACK_DATA *nav_callback_data)
{

    if (f_playlist_query_reponse_handler != NULL)
    {
        f_playlist_query_reponse_handler(session_handle, query_status, nav_callback_data);
    }
}

static ENG_DLNA_STATUS GetSessionProperty(_in_ NAV_SESSION_TYPE session_type,
                                _in_out_ ENG_DLNA_SESSION_PROP_QUERY_PARAMS *prop_data)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_USHORT num_properties_requested = 1;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SESSION_PROPERTY session_properties = {0,};
    NAV_PLYALIST_PARAMETERS playlist_params = {{0}};

    EPGE_DBG(("GetSessionProperty: property_type: [%d]",
        prop_data->property_type));
    session_properties.type = prop_data->property_type;

    switch (session_properties.type)
    {
    case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT:
        {
            dlna_status = ENG_DLNA_OK;
            break;
        }

    case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST:
    case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC:
        {
            /* Structure copy. */
            session_properties.data.aggr_data.data = prop_data->property_params.aggr_data.data;
            session_properties.data.aggr_data.data_len = prop_data->property_params.aggr_data.data_len;
            dlna_status = ENG_DLNA_OK;
            break;
        }

    case NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS:
        {
            dlna_status = SetPlaylistQueryParams(&playlist_params,
                &(prop_data->property_params.playlist_query_params));
            if (dlna_status == ENG_DLNA_OK)
            {
                session_properties.data.aggr_data.data = &playlist_params;
                session_properties.data.aggr_data.data_len = sizeof(playlist_params);
            }
        }

    default:
        {
            EPGE_ERROR_DBG(("GetSessionProperty: Unknown property type: [%d] passed",
                session_properties.type));
            break;
        }
    }

    if (dlna_status == ENG_DLNA_OK)
    {
        nav_status = NAVIGATOR_API_GetSessionProperties(session_type,
                                         prop_data->session_handle,
                                         &session_properties,
                                         num_properties_requested,
                                         NavSessionPropertiesClBk);

        EPGE_DBG(("GetSessionProperty: NAVIGATOR_API_GetSessionProperties()"
            " returns nav_status [%d] session_properties.status: [%d]",
            nav_status, session_properties.status));

        if (nav_status == NAV_STATUS_OK)
        {
            if (session_properties.status == NAV_QUERY_STATUS_OK)
            {
                dlna_status = ENG_DLNA_OK;

                if (prop_data->property_type == NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT)
                {
                    prop_data->property_params.int_value =
                        session_properties.data.int_value;
                }
            }
            else if (session_properties.status == NAV_QUERY_STATUS_ASYNC)
            {
                dlna_status = ENG_DLNA_ASYNC;
            }
            else
            {
                EPGE_ERROR_DBG(("GetSessionProperty: Unhandled session Property status: [%d]",
                    session_properties.status));
                dlna_status = ENG_DLNA_NOT_OK;
            }
        }
        else if (nav_status == NAV_STATUS_ASYNC)
        {
            dlna_status = ENG_DLNA_ASYNC;
        }
        else
        {
            EPGE_ERROR_DBG(("GetSessionProperty: Failed. API status [%d]",
                nav_status));
            dlna_status = ENG_DLNA_NOT_OK;
        }
    }

    EPGE_DBG(("GetSessionProperty: status [%d]", dlna_status));
    return dlna_status;
}

static STATUS RequestDeviceInfo(_in_ NAV_OPERATION_HANDLE discovery_session_handle,
                    _in_ NAV_USHORT device_number,
                    _in_ NAV_DEVICE_INFO_REQUEST_TYPE req_type,
                    _out_ void *dev_info,
                    _in_ ULONG info_size)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    NAV_DEVICE_INFO_REQUEST device_info_req = {0};
    ENG_DLNA_SESSION_PROP_QUERY_PARAMS query_params = {0};

    EPGE_DBG(("RequestDeviceInfo: device_number [%d]", device_number));

    device_info_req.device_number = device_number;
    device_info_req.type_of_request = req_type;
    device_info_req.application_mem.allocated_memory = dev_info;
    device_info_req.application_mem.allocate_size = info_size;

    query_params.property_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
    query_params.session_handle = discovery_session_handle;
    query_params.property_params.aggr_data.data = (void *)&device_info_req;
    query_params.property_params.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

    dlna_status = GetSessionProperty(NAV_SESSION_TYPE_DISCOVERY_SESSION,
        &query_params);

    EPGE_DBG(("RequestDeviceInfo: status [%d]", dlna_status));
    return ((ENG_DLNA_OK == dlna_status) ? OK : ERROR);
}

static STATUS AddDeviceToList(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
    _in_ ULONG session_handle)
{
    STATUS status = ERROR;
    ENG_DLNA_DEVICE *new_device_node = NULL;
    ENG_DLNA_DEVICE *current_device_ptr = NULL;
    USHORT session_index = 0;

    EPGE_DBG(("AddDeviceToList"));

    new_device_node = (ENG_DLNA_DEVICE*)APIMalloc(sizeof(ENG_DLNA_DEVICE));

    if (new_device_node != NULL)
    {
        memcpy(&new_device_node->partial_dev_info,
                partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
        new_device_node->next = NULL;

        if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
        {
            if (f_dlna_device_list[session_index].device_list_head == NULL)
            {
                EPGE_DBG(("AddDeviceToList: Device list is empty. Appending New node at Head."));
                f_dlna_device_list[session_index].device_count = 0; /* for safety */

                f_dlna_device_list[session_index].device_list_head = new_device_node;
            }
            else
            {
                current_device_ptr = f_dlna_device_list[session_index].device_list_head;

                while(current_device_ptr->next != NULL)
                {
                    current_device_ptr = current_device_ptr->next;
                }

                current_device_ptr->next = new_device_node;
            }
            f_dlna_device_list[session_index].device_count++;

            EPGE_DBG(("AddDeviceToList: Current Device list size [%d]", f_dlna_device_list[session_index].device_count));
            status = OK;
        }
    }

    return status;
}

static STATUS RemoveDeviceFromList(_in_ ULONG device_id, _in_ ULONG session_handle,
    _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;
    BOOLEAN device_found = FALSE;
    ENG_DLNA_DEVICE *last_device_ptr = NULL;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    USHORT session_index = 0;

    EPGE_DBG((" RemoveDeviceFromList"));

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            device_ptr = last_device_ptr = f_dlna_device_list[session_index].device_list_head;

            while (device_ptr != NULL)
            {
                if (device_ptr->partial_dev_info.device_number == device_id)
                {
                    device_found = TRUE;
                    break;
                }
                else
                {
                    last_device_ptr = device_ptr ;
                    device_ptr = device_ptr->next;
                }
            }
        }

        if (TRUE == device_found)
        {
            memcpy(partial_dev_info, &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
            if (device_ptr == f_dlna_device_list[session_index].device_list_head)
            {
                EPGE_DBG((" Head node is being removed from the device list"));
                f_dlna_device_list[session_index].device_list_head = f_dlna_device_list[session_index].device_list_head->next;
            }
            else
            {
                last_device_ptr->next = device_ptr->next;
            }
            f_dlna_device_list[session_index].device_count--;
            APIFree(device_ptr);
            device_ptr =  NULL;
            status = OK;
        }
        else
        {
            EPGE_DBG(("RemoveDeviceFromList(): Device not found in the List"));
        }
    }

    EPGE_DBG(("RemoveDeviceFromList(): list size[%d] return status [%d]",
        f_dlna_device_list[session_index].device_count, status));
    return status;
}

static STATUS UpdateDeviceInList(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info, _in_ ULONG session_handle)
{
    STATUS status = ERROR;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    BOOLEAN device_found = FALSE;
    USHORT session_index = 0;

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            for (device_ptr = f_dlna_device_list[session_index].device_list_head;
                    device_ptr != NULL && !device_found;
                    device_ptr = device_ptr->next)
            {
                if (device_ptr->partial_dev_info.device_number == partial_dev_info->device_number)
                {
                    device_found = TRUE;
                    break;
                }
            }
        }

        if (TRUE == device_found)
        {
            memcpy(&device_ptr->partial_dev_info, partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
            status = OK;
        }
    }

    return status;
}

static void ClearDeviceList(_in_ ULONG session_handle)
{
    ENG_DLNA_DEVICE *curr_device_ptr = NULL;
    ENG_DLNA_DEVICE *next_device_ptr = NULL;
    USHORT session_index = 0;

    EPGE_DBG(("ClearDeviceList: session_handle [0x%x]", session_handle));
    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            curr_device_ptr = f_dlna_device_list[session_index].device_list_head;

            while (curr_device_ptr != NULL)
            {
                next_device_ptr = curr_device_ptr->next;
                APIFree(curr_device_ptr);
                curr_device_ptr = next_device_ptr;
            }

            f_dlna_device_list[session_index].device_list_head = NULL;
        }

        f_dlna_device_list[session_index].device_count = 0;
    }
}

static USHORT GetDeviceListSize(_in_ ULONG session_index)
{
    USHORT dev_list_size = 0;

    if ((session_index < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED) &&
        (f_dlna_device_list[session_index].device_list_head != NULL))
    {
        dev_list_size = f_dlna_device_list[session_index].device_count;
    }

    return dev_list_size;
}

static ENG_DLNA_STATUS GetPartialDeviceInfoWithUDN(_in_ UBYTE *udn,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    BOOLEAN device_found = FALSE;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED; count++)
    {
        if (f_dlna_device_list[count].device_list_head != NULL)
        {
            for (device_ptr = f_dlna_device_list[count].device_list_head; device_ptr != NULL;
                    device_ptr = device_ptr->next)
            {
                if (strcmp((char*)device_ptr->partial_dev_info.udn, (char*)udn) == 0)
                {
                    device_found = TRUE;
                    break;
                }
            }
            if (TRUE == device_found)
            {
                memcpy(partial_dev_info, &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                dlna_status = ENG_DLNA_OK;
                break;
            }
        }
    }

    return dlna_status;
}

static STATUS GetPartialDeviceInfoWithID(_in_ ULONG device_id,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;
    BOOLEAN device_found = FALSE;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED; count++)
    {
        if (f_dlna_device_list[count].device_list_head != NULL)
        {
            for (device_ptr = f_dlna_device_list[count].device_list_head; device_ptr != NULL;
                    device_ptr = device_ptr->next)
            {
                if (device_ptr->partial_dev_info.device_number == device_id)
                {
                    device_found = TRUE;
                    break;
                }
            }
            if (TRUE == device_found)
            {
                memcpy(partial_dev_info, &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                status = OK;
                break;
            }
        }
    }

    return status;
}

static STATUS GetPartialDeviceInfoAtIndex(_in_ ULONG session_handle, _in_ USHORT list_index,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    USHORT device_count = 0;
    USHORT session_index = 0;

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            device_ptr = f_dlna_device_list[session_index].device_list_head;
            for (device_count =0; (device_ptr != NULL) && (device_count < list_index);
                 device_count++)
            {
                device_ptr = device_ptr->next;
            }

            if ((device_count == list_index) && (NULL != device_ptr))
            {
                memcpy(partial_dev_info, &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                status = OK;
            }
        }
    }

    EPGE_DBG(("GetPartialDeviceInfoAtIndex: Exits with status [%d] list_index[%d]", status, list_index));
    return status;
}

/* Retrieve the partial device info from the given device UDN */
static STATUS GetPartialDeviceInfoFromUDN(_in_ ULONG session_handle, _in_ UBYTE *udn,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    BOOLEAN device_found = FALSE;
    USHORT session_index = 0;

    EPGE_DBG(("GetPartialDeviceInfoFromUDN: url [%s] ", udn));

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            for (device_ptr = f_dlna_device_list[session_index].device_list_head; device_ptr != NULL;
                    device_ptr = device_ptr->next)
            {
                if (strcmp((char*)device_ptr->partial_dev_info.udn, (char*)udn) == 0)
                {
                    device_found = TRUE;
                    break;
                }
            }
            if (TRUE == device_found)
            {
                memcpy(partial_dev_info, &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                status = OK;
            }
        }
    }

    EPGE_DBG(("GetPartialDeviceInfoFromUDN: Exits with status [%d] ", status));
    return status;
}

static STATUS FindDeviceInList(_in_ ULONG session_handle, _in_ ULONG device_number,
                                  _out_ USHORT *list_index)
{
    STATUS status = ERROR;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    USHORT device_count = 0;
    USHORT session_index = 0;

    if (GetDeviceDiscoverySessionIndex(session_handle, &session_index) == ENG_DLNA_OK)
    {
        if (f_dlna_device_list[session_index].device_list_head != NULL)
        {
            device_ptr = f_dlna_device_list[session_index].device_list_head;
            for (device_count = 0; (device_ptr != NULL); device_count++)
            {
                if (device_ptr->partial_dev_info.device_number == device_number)
                {
                    *list_index = device_count;
                    status = OK;
                    break;
                }
                device_ptr = device_ptr->next;
            }
        }
    }

    EPGE_DBG(("FindDeviceInList: Exits with status [%d] list_index[%d]", status, *list_index));
    return status;
}

static  ENG_DLNA_STATUS GetFreeBrowseResultSlot (USHORT *slot_num)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if (FALSE == f_browse_result[count].in_use)
        {
            *slot_num = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }
    return dlna_status;
}

static ENG_DLNA_STATUS GetBrowseResultSlot(_in_ ULONG session_handle,
    _in_ ULONG user_ctx, _out_ USHORT *slot_num)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if ((TRUE == f_browse_result[count].in_use) &&
            (f_browse_result[count].session_handle == session_handle) &&
            (f_browse_result[count].user_context == user_ctx))
        {
            *slot_num = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static ENG_DLNA_STATUS GetBrowseSessionIndex(ULONG session_handle, USHORT *session_index)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if (f_browse_session_list.session_info[count].session_handle == session_handle)
        {
            *session_index = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static void FreeBrowseResultSlots(_in_ ULONG session_handle)
{
    USHORT count = 0;

    /* Remove all result slots corresponding to this session*/
    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if ((f_browse_result[count].in_use == TRUE) &&
            (f_browse_result[count].session_handle == session_handle))
        {
            ENGAPIDLNAFreeBrowseResultSlot(count);
        }
    }
}

static ENG_DLNA_STATUS CacheBrowseSessionInfo(ENG_DLNA_BROWSE_SESSION_INFO *session_info)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_BROWSE_SESSIONS_SUPPORTED; count++)
    {
        if (NAV_INVALID_HANDLE == f_browse_session_list.session_info[count].session_handle)
        {
            f_browse_session_list.session_info[count].session_handle = session_info->session_handle;
            f_browse_session_list.session_info[count].param_bag_handle = session_info->param_bag_handle;
            f_browse_session_list.session_info[count].is_updated = TRUE;
            f_browse_session_list.no_of_active_sessions++;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static void ResetBrowseSessionInfo(_in_ USHORT session_index)
{
    f_browse_session_list.session_info[session_index].session_handle = NAV_INVALID_HANDLE;
    f_browse_session_list.session_info[session_index].param_bag_handle = NAV_INVALID_HANDLE;
    f_browse_session_list.no_of_active_sessions--;
}

static ENG_DLNA_STATUS CacheDeviceDiscoverySessionInfo(ENG_DLNA_DEVICE_DISCOVERY_INFO *session_info)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED; count++)
    {
        if (NAV_INVALID_HANDLE == f_dev_discovery_session_list.session_info[count].session_handle)
        {
            f_dev_discovery_session_list.session_info[count].session_handle = session_info->session_handle;
            f_dev_discovery_session_list.session_info[count].param_bag_handle = session_info->param_bag_handle;
            f_dev_discovery_session_list.session_info[count].discovery_type = session_info->discovery_type;
            f_dev_discovery_session_list.no_of_active_sessions++;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    EPGE_DBG(("CacheDeviceDiscoverySessionInfo: dlna_status [%d]", dlna_status));
    return dlna_status;
}

static void ResetDeviceDiscoverySessionInfo(_in_ USHORT session_index)
{
    memset(&f_dev_discovery_session_list.session_info[session_index], 0, sizeof(ENG_DLNA_DEVICE_DISCOVERY_INFO));
    f_dev_discovery_session_list.no_of_active_sessions--;
}

static ENG_DLNA_STATUS GetDeviceDiscoverySessionIndex(ULONG session_handle, USHORT *session_index)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;

    for (count = 0; count < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED; count++)
    {
        if (f_dev_discovery_session_list.session_info[count].session_handle == session_handle)
        {
            *session_index = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static ENG_DLNA_STATUS GetLocatorFromHNDObject(_out_ ENG_DLNA_HND_OBJECT_LOC *loc, _in_ NAV_OBJECT *nav_obj)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    UBYTE *object_id = NULL;

    switch(nav_obj->type)
    {
    case CDS_DUMMY:
        break;

    case CDS_ITEM:
        object_id = nav_obj->generic_object.item.object.id;
        break;

    case CDS_AUDIO_ITEM:
        object_id = nav_obj->generic_object.audio_item.item.object.id;
        break;

    case CDS_MUSIC_TRACK:
        object_id = nav_obj->generic_object.music_track.audio_item.item.object.id;
        break;

    case CDS_AUDIO_BROADCAST:
        object_id = nav_obj->generic_object.audio_broadcast.audio_item.item.object.id;
        break;

    case CDS_AUDIO_BOOK:
        object_id = nav_obj->generic_object.audio_book.audio_item.item.object.id;
        break;

    case CDS_VIDEO_ITEM:
        object_id = nav_obj->generic_object.video_item.item.object.id;
        break;

    case CDS_MOVIE:
        object_id = nav_obj->generic_object.movie.video_item.item.object.id;
        break;

    case CDS_VIDEO_BROADCAST:
        object_id = nav_obj->generic_object.video_broadcast.video_item.item.object.id;
        break;

    case CDS_MUSIC_VIDEOCLIP:
        object_id = nav_obj->generic_object.music_videoclip.video_item.item.object.id;
        break;

    case CDS_IMAGE_ITEM:
        object_id = nav_obj->generic_object.image_item.item.object.id;
        break;

    case CDS_PHOTO:
        object_id = nav_obj->generic_object.photo.image_item.item.object.id;
        break;

    case CDS_PLAYLIST_ITEM:
        object_id = nav_obj->generic_object.playlist_item.item.object.id;
        break;

    case CDS_TEXT_ITEM:
        object_id = nav_obj->generic_object.text_item.item.object.id;
        break;

    case CDS_CONTAINER:
            object_id = nav_obj->generic_object.container.object.id;
            break;

    case CDS_ALBUM:
        object_id = nav_obj->generic_object.album.container.object.id;
        break;

    case CDS_PHOTO_ALBUM:
        object_id = nav_obj->generic_object.photo_album.album.container.object.id;
        break;

    case CDS_MUSIC_ALBUM:
        object_id = nav_obj->generic_object.music_album.album.container.object.id;
        break;

    case CDS_GENRE:
        object_id = nav_obj->generic_object.genre.container.object.id;
        break;

    case CDS_MUSIC_GENRE:
        object_id = nav_obj->generic_object.music_genre.genre.container.object.id;
        break;

    case CDS_MOVIE_GENRE:
        object_id = nav_obj->generic_object.movie_genre.genre.container.object.id;
        break;

    case CDS_PLAYLIST_CONTAINER:
        object_id = nav_obj->generic_object.playlist_container.container.object.id;
        break;

    case CDS_PERSON:
        object_id = nav_obj->generic_object.person.container.object.id;
        break;

    case CDS_MUSIC_ARTIST:
        object_id = nav_obj->generic_object.music_artist.person.container.object.id;
        break;

    case CDS_STORAGE_SYSTEM:
        object_id = nav_obj->generic_object.storage_system.container.object.id;
        break;

    case CDS_STORAGE_VOLUME:
        object_id = nav_obj->generic_object.storage_volume.container.object.id;
        break;

    case CDS_STORAGE_FOLDER:
    case PRIVATE_AUDIO_ROOT:
    case PRIVATE_VIDEO_ROOT:
    case PRIVATE_IMAGE_ROOT:
    case PRIVATE_INTERNET_ROOT:
    case PRIVATE_FOLDER_ROOT:
    case PRIVATE_GENRE_ROOT:
    case PRIVATE_PUBLISHER_ROOT:
    case PRIVATE_ALBUM_ROOT:
    case PRIVATE_PLAYLIST_ROOT:
    case PRIVATE_ARTIST_ROOT:
    case PRIVATE_DATE_ROOT:
    case PRIVATE_ALL_ROOT:
        object_id = nav_obj->generic_object.storage_folder.container.object.id;
        break;

    default:
        EPGE_DBG(("GetLocatorFromHNDObject: Invalid Object Type "));
        break;
    }

    if (object_id != NULL)
    {
        memcpy(loc->object_id, object_id, NAV_MAX_STR_LEN);
        loc->object_type = nav_obj->type;
        loc->loc_type = LOCATOR_TYPE_HND_OBJECT;
        dlna_status = ENG_DLNA_OK;
    }
    else
    {
        loc->loc_type = LOCATOR_TYPE_UNKNOWN;
        dlna_status = ENG_DLNA_UNKNOWN_NAV_OBJECT;
    }

    return dlna_status;
}

static ENG_DLNA_STATUS SetPlaylistQueryParams(_out_ NAV_PLYALIST_PARAMETERS *nav_playlist_params,
    _in_ PLAYLIST_QUERY_PARAMS *playlist_query_params)
{
    USHORT free_slot = ENG_DLNA_INVALID_INDEX;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;

    if (playlist_query_params->hnd_object != NULL && playlist_query_params->browse_req_params != NULL)
    {
        dlna_status = GetFreePlaylistQueryResponseSlot(&free_slot);
        if (dlna_status == ENG_DLNA_OK)
        {
            /*The same browse request params should be used by application to do
            * filtered browsing with the index from this playlist response*/
            nav_playlist_params->type_of_data_to_search =
                playlist_query_params->browse_req_params->browse_filter.object_types[0];
            nav_playlist_params->parent_object_id.string =
                playlist_query_params->browse_req_params->object_id;
            nav_playlist_params->parent_object_id.string_len =
                strlen((const char *)playlist_query_params->browse_req_params->object_id) + 1 ;
            nav_playlist_params->name_of_file.string = playlist_query_params->hnd_object->title;
            nav_playlist_params->name_of_file.string_len=
                strlen((const char *)playlist_query_params->hnd_object->title) + 1;

            /*sorting is not yet supported in navigator*/
            nav_playlist_params->sort_values = NULL;
            nav_playlist_params->number_of_sort_types = 0;

            nav_playlist_params->application_mem.allocated_memory = &(f_playlist_query_response[free_slot].nav_callback_data);
            f_playlist_query_response[free_slot].in_use = TRUE;
            f_playlist_query_response[free_slot].session_handle = playlist_query_params->browse_req_params->session_handle;

            nav_playlist_params->application_mem.allocate_size = sizeof(NAV_PLYALIST_CALLBACK_DATA);

            EPGE_DBG(("SetPlaylistQueryParams:playlist_params.name_of_file[%s]\n"
                "parent_object_id[%s]\ntype_of_data_to_search[%d]", nav_playlist_params->name_of_file.string,
                nav_playlist_params->parent_object_id.string, nav_playlist_params->type_of_data_to_search));
        }
        else
        {
            EPGE_ERROR_DBG(("SetPlaylistQueryParams: There are no free slots available for query."));
        }

    }

    return dlna_status;
}


static  ENG_DLNA_STATUS GetFreePlaylistQueryResponseSlot (_out_ USHORT *slot_num)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if (FALSE == f_playlist_query_response[count].in_use)
        {
            *slot_num = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static ENG_DLNA_STATUS GetPlaylistQueryResponseSlot(_in_ ULONG session_handle,_out_ USHORT *slot_num)
{
    USHORT count = 0;
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_SLOT_NOT_FOUND;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if ((TRUE == f_playlist_query_response[count].in_use) &&
            (f_playlist_query_response[count].session_handle == session_handle))
        {
            *slot_num = count;
            dlna_status = ENG_DLNA_OK;
            break;
        }
    }

    return dlna_status;
}

static void FreePlaylistQueryResponseSlot(_in_ ULONG session_handle)
{
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_BROWSE_REQUESTS_SUPPORTED; count++)
    {
        if (f_playlist_query_response[count].session_handle == session_handle)
        {
            f_playlist_query_response[count].in_use = FALSE;
            f_playlist_query_response[count].session_handle = NAV_INVALID_HANDLE;
            memset(&(f_playlist_query_response[count].nav_callback_data), 0, sizeof(NAV_PLYALIST_CALLBACK_DATA));
        }
    }
}

/************** Device Discovery - start ***************/
/* Function to retrieve the client settings & populate the filter to be set to the navigator.*/
static STATUS GetDeviceDiscoveryFilters(_in_ USHORT dev_filter_type, _out_ NAV_DEVICE_FILTER *nav_device_filter)
{
    USHORT length       = 0;
    UBYTE  idx          = 0;
    STATUS status       = ERROR;
    USHORT num_filters  = 0;
    USHORT dev_index    = 0;
    ENG_DLNA_DEVICE_DISCOVERY_CONFIG *dev_disc_config = NULL;

    num_filters = CLIENT_NumDLNADeviceDiscoveryConfiguration();
    EPGE_DBG(("GetDeviceDiscoveryFilters: Number of device filters defined in client config = %d, out of MAX = %d",
                num_filters, NAV_MAX_NUM_OF_DEVICE_FILTERS));
    num_filters = (num_filters > NAV_MAX_NUM_OF_DEVICE_FILTERS) ? NAV_MAX_NUM_OF_DEVICE_FILTERS : num_filters;

    for (idx = 0; idx < num_filters; idx++)
    {
        dev_disc_config = NULL;
        status = CLIENT_GetDLNADeviceDiscoveryConfiguration(idx, &dev_disc_config);
        EPGE_DBG(("GetDeviceDiscoveryFilters: dev_filter[%d].filter_index = %d , filter_name = %s",
                           idx, dev_disc_config->dev_filter_type, dev_disc_config->dev_filter_name));

        if (NULL != dev_disc_config)
        {
            /* Check if the filter mask retrieved is set */
            if (dev_filter_type & dev_disc_config->dev_filter_type)
            {
                nav_device_filter->number_of_device_filters++;

                APIStrLen((UBYTE *)dev_disc_config->dev_filter_name, &length);
                if(length >= NAV_MAX_DEVICE_FILTER_LEN)
                {
                    length = NAV_MAX_DEVICE_FILTER_LEN -1;
                }
                nav_device_filter->device_filters[dev_index].string_len = length;

                APIStrnCpy((UBYTE*)&nav_device_filter->device_filters[dev_index].string,
                                    (const UBYTE *)dev_disc_config->dev_filter_name, length);
                nav_device_filter->device_filters[dev_index].string[length] = '\0';

                EPGE_DBG(("GetDeviceDiscoveryFilters: Added filter_name = %s, string length = %d as it matched filter mask 0x%x",
                                   nav_device_filter->device_filters[dev_index].string, length, dev_filter_type));
                dev_index++;
            }
        }
    }

    return status;
}

static ENG_DLNA_STATUS GetPartialDeviceInfoWithDrmDeviceId(_in_ UBYTE *drm_device_id,
                                _out_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    BOOLEAN device_found = FALSE;
    ENG_DLNA_DEVICE *device_ptr = NULL;
    int str_operation_ret_status = EOK;
    USHORT count = 0;

    for (count = 0; count < MAX_DLNA_DEVICE_DISCOVERY_SESSIONS_SUPPORTED; count++)
    {
        if (f_dlna_device_list[count].device_list_head != NULL)
        {
            for (device_ptr = f_dlna_device_list[count].device_list_head; device_ptr != NULL;
                    device_ptr = device_ptr->next)
            {
                if (ERR_IS_OK(strcmp_s((char*)device_ptr->partial_dev_info.drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN,
                    (const char *) drm_device_id, &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    device_found = TRUE;
                    break;
                }
            }
            if (TRUE == device_found)
            {
                memcpy_s(partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO), &device_ptr->partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                dlna_status = ENG_DLNA_OK;
                break;
            }
        }
    }

    return dlna_status;
}
/************** Device Discovery - end ***************/

#ifdef ENABLE_MR_DVR_CLIENT
/************** MRDVR - start ***************/
/* Function to retrieve the properties for each of the browsed objects*/
static STATUS GetBrowseResultObjectProperties(_in_ USHORT browse_slot)
{
    USHORT obj_count = 0;
    STATUS status = ERROR;

    EPGE_DBG(("GetBrowseResultObjectProperties: browse_slot[%p]", browse_slot));
    for (obj_count = 0; obj_count < f_browse_result[browse_slot].nav_response.number_returned; obj_count++)
    {
        /* Extract the uPnP class */
        status = GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_CLASS, DATATYPE_SYSTEM_STRING,
                    f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.class);

        /* Populate the object type */
        GetNavObjectType(f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.class,
                         &f_browse_result[browse_slot].browsed_objects[obj_count].type);

        /* Extract the title */
        status |= GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_TITLE, DATATYPE_SYSTEM_STRING,
                    f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.title);

        /* Extract the object ID */
        status |= GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING,
                    f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.id);

        /* Extract the parent ID */
        status |= GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_PARENT_ID, DATATYPE_SYSTEM_STRING,
                    f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.parent_id);

        /* Extract the restricted field */
        status |= GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_RESTRICTED, DATATYPE_BOOL,
                    &f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.restricted);

        /* Extract the searchable field */
        status |= GetParameterFromNavTools(f_browse_result[browse_slot].nav_response.mrdvr_resp_handle,
                    obj_count, PARAM_TYPE_SEARCHABLE, DATATYPE_BOOL,
                    &f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.searchable);

        if(status == ERROR)
        {
           f_browse_result[browse_slot].nav_response.number_returned = obj_count;
           status = OK;
           break;
        }
    }

#ifdef DLNA_BROWSE_RESULT_DEBUG
    PrintBrowseResult(browse_slot);
#endif

    EPGE_DBG(("GetBrowseResultObjectProperties: Return status [%d]", status));
    return status;
}

/* This function currently supports only DATATYPE_SYSTEM_STRING & DATATYPE_BOOL.
It can be extended to support other data types when needed. */
static STATUS GetParameterFromNavTools(_in_ NAV_ULONG mrdvr_resp_handle, _in_ USHORT obj_count,
    _in_ NAVT_REQ_PROPERTY_TYPE property_type, _in_ NAVT_REQ_PROPERTY_DATA_TYPE data_type,
    _out_ void* property_value)
{
    NAV_API_STATUS  nav_status = NAV_STATUS_NOT_OK;
    NAVT_REQUESTED_DATA_TYPES data = {0};
    STATUS status = ERROR;

    if (NULL != property_value)
    {
        nav_status = NAVTOOLS_API_GetParameter_AtIndex(mrdvr_resp_handle,
                                                     obj_count,
                                                     1,
                                                     property_type,
                                                     data_type,
                                                     &data);


        if (NAV_STATUS_OK == nav_status)
        {
            switch(data_type)
            {
                case DATATYPE_SYSTEM_STRING:
                    status = ENGAPICmcUtilGetCByteArrayFromSystemString(data.sys_string,
                                                            (NAV_UBYTE*)property_value, NAV_MAX_STR_LEN);
                    if (ERROR == status)
                    {
                        EPGE_DBG(("GetParameterFromNavTools: Failed to retrieve property_type [%d]",
                            property_type));
                    }
                    /* Destroy the system string created when fetching
                       SYSTEM_STRING property. */
                    SYSTEMSTRING_Destroy(data.sys_string);
                break;

                case DATATYPE_BOOL:
                    *((NAV_BOOL*)property_value) = (NAVT_BOOL)data.bool_value;
                    status = OK;
                break;

                default:
                    EPGE_DBG(("GetParameterFromNavTools: Data type [%d] is not supported!", data_type));
                    status = OK;
                break;
            }
        }
    }

    EPGE_DBG(("GetParameterFromNavTools: Return status [%d]", status));
    return status;
}

/* Function to retrieve the object type based on the class */
static STATUS GetNavObjectType(_in_ NAV_UBYTE *upnp_class, _out_ NAV_OBJECT_TYPE *obj_type)
{
    STATUS status = OK;
    EPGE_DBG(("GetNavObjectType: upnp_class = %s", upnp_class));

    /* standard container types */

    if((strcmp((const char *)upnp_class, "object.container") == 0) ||
        (strcmp((const char *)upnp_class, "object.container.epgContainer") == 0))
    {
        *obj_type = CDS_CONTAINER;
    }
    else if(strcmp((const char *)upnp_class, "object.container.person") == 0)
    {
        *obj_type = CDS_PERSON;
    }
    else if(strcmp((const char *)upnp_class, "object.container.album") == 0)
    {
        *obj_type = CDS_ALBUM;
    }
    else if(strcmp((const char *)upnp_class, "object.container.playlistContainer") == 0)
    {
        *obj_type = CDS_PLAYLIST_CONTAINER;
    }
    else if(strcmp((const char *)upnp_class, "object.container.genre") == 0)
    {
        *obj_type = CDS_GENRE;
    }
    else if(strcmp((const char *)upnp_class, "object.container.storageSystem") == 0)
    {
        *obj_type = CDS_STORAGE_SYSTEM;
    }
    else if(strcmp((const char *)upnp_class, "object.container.storageVolume") == 0)
    {
        *obj_type = CDS_STORAGE_VOLUME;
    }
    else if(strcmp((const char *)upnp_class, "object.container.storageFolder") == 0)
    {
        *obj_type = CDS_STORAGE_FOLDER;
    }
    else if(strcmp((const char *)upnp_class, "object.container.person.musicArtist") == 0)
    {
        *obj_type = CDS_MUSIC_ARTIST;
    }
    else if(strcmp((const char *)upnp_class, "object.container.album.photoAlbum") == 0)
    {
        *obj_type = CDS_PHOTO_ALBUM;
    }
    else if(strcmp((const char *)upnp_class, "object.container.album.musicAlbum") == 0)
    {
        *obj_type = CDS_MUSIC_ALBUM;
    }
    else if(strcmp((const char *)upnp_class, "object.container.genre.musicGenre") == 0)
    {
        *obj_type = CDS_MUSIC_GENRE;
    }
    else if(strcmp((const char *)upnp_class, "object.container.genre.movieGenre") == 0)
    {
        *obj_type = CDS_MOVIE_GENRE;
    }
    /* private container types */
    else if(strcmp((const char *)upnp_class, "object.container.audioRoot") == 0)
    {
        *obj_type = PRIVATE_AUDIO_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.videoRoot") == 0)
    {
        *obj_type = PRIVATE_VIDEO_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.imageRoot") == 0)
    {
        *obj_type = PRIVATE_IMAGE_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.internetRoot") == 0)
    {
        *obj_type = PRIVATE_INTERNET_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.folderRoot") == 0)
    {
        *obj_type = PRIVATE_FOLDER_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.genreRoot") == 0)
    {
        *obj_type = PRIVATE_GENRE_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.publisherRoot") == 0)
    {
        *obj_type = PRIVATE_PUBLISHER_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.albumRoot") == 0)
    {
        *obj_type = PRIVATE_ALBUM_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.playlistRoot") == 0)
    {
        *obj_type = PRIVATE_PLAYLIST_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.artistRoot") == 0)
    {
        *obj_type = PRIVATE_ARTIST_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.dateRoot") == 0)
    {
        *obj_type = PRIVATE_DATE_ROOT;
    }
    else if(strcmp((const char *)upnp_class, "object.container.allRoot") == 0)
    {
        *obj_type = PRIVATE_ALL_ROOT;
    }
    /* ITEM TYPES */
    else if(strcmp((const char *)upnp_class, "object.item") == 0)
    {
        *obj_type = CDS_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.audioItem") == 0)
    {
        *obj_type = CDS_AUDIO_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.imageItem") == 0)
    {
        *obj_type = CDS_IMAGE_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.playlistItem") == 0)
    {
        *obj_type = CDS_PLAYLIST_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.textItem") == 0)
    {
        *obj_type = CDS_TEXT_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.videoItem") == 0)
    {
        *obj_type = CDS_VIDEO_ITEM;
    }
    else if(strcmp((const char *)upnp_class, "object.item.audioItem.audioBook") == 0)
    {
        *obj_type = CDS_AUDIO_BOOK;
    }
    else if(strcmp((const char *)upnp_class, "object.item.audioItem.audioBroadcast") == 0)
    {
        *obj_type = CDS_AUDIO_BROADCAST;
    }
    else if(strcmp((const char *)upnp_class, "object.item.audioItem.musicTrack") == 0)
    {
        *obj_type = CDS_MUSIC_TRACK;
    }
    else if(strcmp((const char *)upnp_class, "object.item.imageItem.photo") == 0)
    {
        *obj_type = CDS_PHOTO;
    }
    else if(strcmp((const char *)upnp_class, "object.item.videoItem.musicVideoClip") == 0)
    {
        *obj_type = CDS_MUSIC_VIDEOCLIP;
    }
    else if(strcmp((const char *)upnp_class, "object.item.videoItem.movie") == 0)
    {
        *obj_type = CDS_MOVIE;
    }
    else if(strcmp((const char *)upnp_class, "object.item.videoItem.videoBroadcast") == 0)
    {
        *obj_type = CDS_VIDEO_BROADCAST;
    }
    else
    {
        *obj_type = CDS_DUMMY;
        status = ERROR;
    }

    EPGE_DBG(("GetNavObjectType: Return status [%d]", status));
    return status;
}

#ifdef DLNA_BROWSE_RESULT_DEBUG
static void PrintBrowseResult(_in_ USHORT browse_slot)
{
    USHORT obj_count = 0;

    for (obj_count = 0; obj_count < f_browse_result[browse_slot].nav_response.number_returned; obj_count++)
    {
        EPGE_DBG(("PrintBrowseResult:  RESULT------>"));
        EPGE_DBG(("OBJECT TYPE [%d]",
            f_browse_result[browse_slot].browsed_objects[obj_count].type));
        EPGE_DBG(("CLASS [%s]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.class));
        EPGE_DBG(("TITLE [%s]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.title));
        EPGE_DBG(("OBJECT ID [%s]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.id));
        EPGE_DBG(("PARENT ID [%s]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.parent_id));
        EPGE_DBG(("RESTRICTED [%d]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.object.restricted));
        EPGE_DBG(("SEARCHABLE [%d]",
            f_browse_result[browse_slot].browsed_objects[obj_count].generic_object.container.searchable));
    }
}
#endif  /*  DLNA_BROWSE_RESULT_DEBUG    */

/************** MRDVR - end ***************/
#endif  /*  ENABLE_MR_DVR_CLIENT */

#ifdef FEATURE_MRDVR_SRS_CLIENT
static ENG_DLNA_STATUS SetCreateRSParameters(_in_ ULONG param_bag_handle)
{
    ENG_DLNA_STATUS dlna_status = ENG_DLNA_NOT_OK;
    ENG_DLNA_PARAM_BAG eng_param_bag; /* memset to '0' later, to avoid Klocwork warning. :( */
    PARAMBAG_API_STATUS param_bag_status = PARAMBAG_STATUS_OK;
    UBYTE server_udn_length = 0;

    EPGE_DBG(("SetCreateRSParameters called"));

    if (param_bag_handle != NAV_INVALID_HANDLE)
    {
        memset(&eng_param_bag, 0, sizeof(ENG_DLNA_PARAM_BAG));
        eng_param_bag.handle = param_bag_handle;

        if((server_udn_length = strlen((char *)f_booking_server.device_udn)) > 0)
        {
            dlna_status = FillParameterBag(&eng_param_bag,
                NAV_PARAM_TYPE_DEVICE_ID,
                PARAMBAG_PARAM_DATATYPE_STRING,f_booking_server.device_udn,server_udn_length);

            EPGE_DBG(("SetCreateRSParameters: UDN of the device selected [%s]",f_booking_server.device_udn));
        }
        else
        {
            EPGE_DBG(("SetCreateRSParameters: Device with SRS enabled is not found"));
        }


        if (ENG_DLNA_OK == dlna_status && eng_param_bag.n_params > 0)
        {
            param_bag_status = PARAMBAG_API_SetParameter(eng_param_bag.handle,
                eng_param_bag.params, eng_param_bag.n_params);
        }

        if (PARAMBAG_STATUS_OK != param_bag_status)
        {
            dlna_status = ENG_DLNA_PARAM_SET_FAILED;
        }
    }
    return dlna_status;
}

static XTV_BOOKING_STATUS ConvertNAVStatusToBookingStatus(NAV_INT32 upnp_status_code)
{
    XTV_BOOKING_STATUS booking_status = XTV_BOOKING_STATUS_NONE;

    switch (upnp_status_code)
    {
        case UPNP_ERROR_CODE_TOO_MANY_RECORDS:
        {
            booking_status = XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT;
        }
            break;
        case UPNP_ERROR_CODE_TIME_NOT_AVAILABLE:
        {
            booking_status = XTV_BOOKING_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
        }
            break;
        case UPNP_ERROR_CODE_CARD_NOT_PRESENT:
        {
            booking_status = XTV_BOOKING_STATUS_CARD_NOT_INSERTED;
        }
            break;
        default:
        {
            EPGE_DBG(("ConvertNAVStatusToBookingStatus: Code: %d Default Case", upnp_status_code));
        }
            break;
    }
    return booking_status;
}

static void ConvertNAVStatusToBookingFailureReasonCode(
                                    NAV_INT32                   upnp_status_code,
                                    BOOKING_FAILURE_REASON_CODE *reason_code)
{
    switch (upnp_status_code)
    {
        case UPNP_ERROR_CODE_INVALID_SYNTAX:
        {
            *reason_code = FAILURE_REASON_INVALID_REQUEST;
        }
            break;

        case UPNP_ERROR_CODE_NO_SUCH_RECORDING:
        {
            *reason_code = FAILURE_REASON_NO_SUCH_BOOKING;
        }
            break;

        case UPNP_ERROR_CODE_CONFLICT:
        {
            *reason_code = FAILURE_REASON_CONFLICT_EXISTS;
        }
            break;

        case UPNP_ERROR_CODE_NO_MEDIA:
        {
            *reason_code = FAILURE_REASON_DISK_NOT_CONNECTED;
        }
            break;

        case UPNP_ERROR_CODE_MEDIA_NO_SPACE:
        {
            *reason_code = FAILURE_REASON_DISK_FULL;
        }
            break;

        case UPNP_ERROR_CODE_MEDIA_ERROR:
        {
            *reason_code = FAILURE_REASON_DISK_ERROR;
        }
            break;

        case UPNP_ERROR_CODE_PURCHASE_REQUIRED:
        {
            *reason_code = FAILURE_REASON_PURCHASE_REQUIRED;
        }
            break;

        case UPNP_ERROR_CODE_PURCHASE_FAILED:
        {
            *reason_code = FAILURE_REASON_PURCHASE_FAILED;
        }
            break;

        case UPNP_ERROR_CODE_TOO_MANY_RECORDS:
        {
            *reason_code = FAILURE_REASON_MAX_BOOKINGS_REACHED;
        }
            break;

        case UPNP_ERROR_CODE_SERVICE_NOT_AUTHORIZED:
        {
            *reason_code = FAILURE_REASON_INVALID_SUBSCRIPTION;
        }
            break;

        case UPNP_ERROR_CODE_ASSET_INFO_INCORRECT:
        {
            *reason_code = FAILURE_REASON_INVALID_LOCATOR;
        }
            break;

        case UPNP_ERROR_CODE_NO_PDL_SUBSCRIPTION:
        {
            *reason_code = FAILURE_REASON_NO_PDL_SUBSCRIPTION;
        }
            break;

        case UPNP_ERROR_CODE_CARD_NOT_PRESENT:
        {
            *reason_code = FAILURE_REASON_CARD_NOT_PRESENT;
        }
            break;

        case UPNP_ERROR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT:
        {
            *reason_code = FAILURE_REASON_PURCHASE_FAILED_INSUFFICIENT_CREDIT;
        }
            break;

        case UPNP_ERROR_CODE_PURCHASE_FAILED_CARD_ERROR:
        {
            *reason_code = FAILURE_REASON_PURCHASE_FAILED_CARD_ERROR;
        }
            break;

        case UPNP_ERROR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL:
        {
            *reason_code = FAILURE_REASON_PURCHASE_FAILED_PPV_SLOTS_FULL;
        }
            break;

        case UPNP_ERROR_CODE_ITEM_CURRENTLY_PLAYING:
        {
            *reason_code = FAILURE_REASON_ITEM_CURRENTLY_PLAYING;
        }
            break;

        case UPNP_ERROR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR:
        {
            *reason_code = FAILURE_REASON_CANNOT_PROCESS_OFFER_CARD_ERROR;
        }
            break;

        case UPNP_ERROR_CODE_TIME_NOT_AVAILABLE:
        {
            *reason_code = FAILURE_REASON_TIME_NOT_AVAILABLE;
        }
            break;

        case UPNP_ERROR_CODE_IPPV_PURCHASE_NOT_AVAILABLE:
        {
            *reason_code = FAILURE_REASON_IPPV_PURCHASE_NOT_AVAILABLE;
        }
            break;

        case UPNP_ERROR_CODE_ACTIVE_RECORD_TASK:
        {
            *reason_code = FAILURE_REASON_ACTIVE_RECORDING;
        }
            break;

        case UPNP_ERROR_CODE_CANNOT_PROCESS_THE_REQUEST:
        {
            *reason_code = FAILURE_REASON_CAN_NOT_PROCESS_REQUEST;
        }
            break;

        case NAV_EC_TIMEDOUT:
        {
            *reason_code = FAILURE_REASON_TIME_OUT;
        }
            break;

        case NAV_EC_SUCCESS:
        {
            *reason_code = FAILURE_REASON_NONE;
        }
            break;

        case UPNP_ERROR_CODE_RESOURCE_ERROR:
        case NAV_EC_NETWORK_ERROR:
        case NAV_EC_SOCKET_CONNECT:
        case NAV_EC_SOCKET_ERROR:
        case NAV_EC_SOCKET_WRITE:
        case NAV_EC_SOCKET_READ:
        case NAV_EC_CANCELED:
        {
            *reason_code = FAILURE_REASON_NETWORK_ERROR;
        }
            break;

        case UPNP_ERROR_CODE_OBJECT_RESTRICTED:
        {
            *reason_code = FAILURE_REASON_RESTRICTED_OBJECT;
        }
            break;

        case UPNP_ERROR_CODE_ACTION_FAILED:
        default:
        {
            *reason_code = FAILURE_REASON_UNKNOWN;
            EPGE_DBG(("ConvertNAVStatusToBookingFailureReasonCode: Code: %d.. Default Case",upnp_status_code));
        }
            break;
    }
    EPGE_DBG(("ConvertNAVStatusToBookingFailureReasonCode: "
        "upnp_status_code:[0x%X] reason_code: %d",upnp_status_code,*reason_code));
}

static NAV_API_STATUS NAVCreateRecordScheduleResponseCb(
                                NAV_CREATE_REC_SCHED_RESPONSE   *rs_response,
                                NAV_INT32                       upnp_status_code,
                                NAV_USER_COOKIE                 user_ctx)
{
    STATUS status = ERROR;
    BOOLEAN is_request_processed = FALSE;
    ENG_DLNA_PAYLOAD pld = {0};

    status = UpdateNavigatorResponse(user_ctx,
                        upnp_status_code, &is_request_processed);
    EPGE_DBG(("NAVCreateRecordScheduleResponseCb: upnp_status_code[%d] "
            "user_ctx[%u] status[%u] is_request_processed[%u]",
            upnp_status_code,user_ctx, status, is_request_processed));
    /* Do asyn notify only when request completed (is_request_processed) */
    if ((OK == status) && (TRUE == is_request_processed))
    {
        pld.event = DLNA_EV_RECORD_SCHEDULE_STATUS;
        pld.data.record_schedule_pl.upnp_error_code = upnp_status_code;
        pld.data.record_schedule_pl.user_ctx = user_ctx;
        pld.data.record_schedule_pl.type = ENG_RECORD_SCHEDULE_TYPE_CREATE;

        /* rs_response will be NULL on error scenario */
        if (NULL != rs_response)
        {
            EPGE_DBG(("NAVCreateRecordScheduleResponseCb: rs_id[%s]", rs_response->rs_id));
            if(!strncmp((const char *)rs_response->rs_id, (const char *)"RSE:", 4))
            {
                sscanf((const char *)rs_response->rs_id, "RSE:%X", &pld.data.record_schedule_pl.xtv_prog_id);
            }
            else if(!strncmp((const char *)rs_response->rs_id, (const char *)"RSS:", 4))
            {
                sscanf((const char *)rs_response->rs_id, "RSS:%X", &pld.data.record_schedule_pl.signup_id);
            }
        }
        status = APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION,
                            &pld, sizeof(ENG_DLNA_PAYLOAD));
    }
    return (status == OK) ? NAV_STATUS_OK : NAV_STATUS_NOT_OK;
}

static NAV_API_STATUS NAVDeleteRecordScheduleResponseCb(
                                            NAV_INT32       upnp_status_code,
                                            NAV_USER_COOKIE user_ctx)
{
    STATUS status = ERROR;
    BOOLEAN is_request_processed = FALSE;
    ENG_DLNA_PAYLOAD pld = {0};

    status = UpdateNavigatorResponse(user_ctx,
                            upnp_status_code, &is_request_processed);
    EPGE_DBG(("NAVDeleteRecordScheduleResponseCb: upnp_status_code[%d] "
            "user_ctx[%u] status[%u] is_request_processed[%u]",
            upnp_status_code,user_ctx, status, is_request_processed));
    /* Do asyn notify only when request completed (is_request_processed) */
    if ((OK == status) && (TRUE == is_request_processed))
    {
        pld.event = DLNA_EV_RECORD_SCHEDULE_STATUS;
        pld.data.record_schedule_pl.upnp_error_code = upnp_status_code;
        pld.data.record_schedule_pl.user_ctx = user_ctx;
        pld.data.record_schedule_pl.type = ENG_RECORD_SCHEDULE_TYPE_DELETE;

        status = APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION,
                        &pld, sizeof(ENG_DLNA_PAYLOAD));
    }
    return (status == OK) ? NAV_STATUS_OK : NAV_STATUS_NOT_OK;
}

STATUS ENGAPIDLNAGetBookingLocator(NAV_USER_COOKIE user_ctx,
                                   LOCATOR         *src_locator)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    if (NULL == src_locator)
    {
        return status;
    }

    EPGE_DBG(("ENGAPIDLNAGetBookingLocator: user_ctx[%d]", user_ctx));

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (user_ctx == f_record_schedule_info[loop_idx].user_ctx)
        {
            memcpy(src_locator,
                   &f_record_schedule_info[loop_idx].src_locator,
                   sizeof(LOCATOR));
            status = OK;
            break;
        }
    }
    EPGE_DBG(("ENGAPIDLNAGetBookingLocator Exit. Status: %d",status));
    return status;
}

static NAV_USER_COOKIE GetUniqueNavigatorUserContext(void)
{
    return (++ f_user_ctx);
}

static STATUS GetFreeRecordScheduleSlot(UBYTE *record_schedule_index)
{
    STATUS  status = ERROR;
    UBYTE   loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (0 == f_record_schedule_info[loop_idx].user_ctx)
        {
            f_record_schedule_info[loop_idx].user_ctx = GetUniqueNavigatorUserContext();
            f_record_schedule_info[loop_idx].booking_state = RECORD_SCHEDULE_INVALID_BOOKING_STATE;
            f_record_schedule_info[loop_idx].upnp_status_code = UPNP_ERROR_CODE_NO_SUCH_RECORDING;
            f_record_schedule_info[loop_idx].cancel_option = XTV_EVENT_CANCEL_OPTION_NONE;
            f_record_schedule_info[loop_idx].is_response_received = FALSE;
            *record_schedule_index = loop_idx;
            status = OK;
            break;
        }
    }
    return status;
}

static UBYTE GetRecordScheduleInfoIndex(NAV_USER_COOKIE  user_ctx)
{
    UBYTE loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (user_ctx == f_record_schedule_info[loop_idx].user_ctx)
        {
            break;
        }
    }
    return loop_idx;
}

static UBYTE GetRecordScheduleInfoIndexFromXTVProgID(ULONG  xtv_prog_id)
{
    UBYTE loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (xtv_prog_id == f_record_schedule_info[loop_idx].xtv_prog_id)
        {
            break;
        }
    }
    return loop_idx;
}

static STATUS GetRecordScheduleInfoIndexFromSignupID(ULONG  signup_id, UBYTE *record_schedule_index)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (signup_id == f_record_schedule_info[loop_idx].signup_id)
        {
            *record_schedule_index = loop_idx;
            status = OK;
            break;
        }
    }
    return status;
}

static void UpdateNavigatorRequestInfo(NAV_USER_COOKIE          user_ctx,
                                       LOCATOR                  *src_locator,
                                       XTV_BOOKING_TYPE         booking_type,
                                       PARAMBAG_PARAMETER_BAG   param_bag_handle,
                                       NAV_INT32                upnp_status_code)
{
    UBYTE loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (user_ctx == f_record_schedule_info[loop_idx].user_ctx)
        {
            /* Update source locator only on fresh booking */
            if(f_record_schedule_info[loop_idx].booking_state == RECORD_SCHEDULE_INVALID_BOOKING_STATE)
            {
                f_record_schedule_info[loop_idx].src_locator = *src_locator;
            }
            f_record_schedule_info[loop_idx].booking_type = booking_type;
            f_record_schedule_info[loop_idx].param_bag_handle = param_bag_handle;
            f_record_schedule_info[loop_idx].upnp_status_code = upnp_status_code;
            break;
        }
    }
}

/*
 * *is_request_processed hold TRUE when request ENGAPIDLNACreateRecordSchedule()/
 * ENGAPIDLNADeleteRecordSchedule() not yet completed.
 */
static STATUS UpdateNavigatorResponse(NAV_USER_COOKIE user_ctx,
                                      NAV_INT32       upnp_status_code,
                                      BOOLEAN         *is_request_processed)
{
    STATUS status = ERROR;
    UBYTE loop_idx = 0;

    for (; loop_idx < MAX_DLNA_RECORD_SCHEDULE_REQUEST; loop_idx ++)
    {
        if (user_ctx == f_record_schedule_info[loop_idx].user_ctx)
        {
            f_record_schedule_info[loop_idx].is_response_received = TRUE;
            f_record_schedule_info[loop_idx].upnp_status_code = upnp_status_code;
            if (f_record_schedule_info[loop_idx].src_locator.loc_type != LOCATOR_TYPE_UNKNOWN)
            {
                *is_request_processed = TRUE;
            }
            status = OK;
            break;
        }
    }
    return status;
}

static void ResetRecordScheduleInfo(UBYTE record_schedule_index)
{
    /* Destroy the param bag */
    if (PARAMBAG_INVALID_HANDLE !=
            f_record_schedule_info[record_schedule_index].param_bag_handle)
    {
        PARAMBAG_API_ParameterBagDestroy(
            f_record_schedule_info[record_schedule_index].param_bag_handle);
    }
    /* Reset the request details as request failed */
    memset(&f_record_schedule_info[record_schedule_index],
           0x00,
           sizeof(ENG_DLNA_RECORD_SCHEDULE_DETAILS));
}

static void NotifyRecordScheduleStatus(
                    PL_ENG_DLNA_RECORD_SCHEDULE_STATUS *record_schedule_pl)
{
    LOCATOR src_locator;
    XULONG  notification_reason;
    XULONG  extra_info;
    UBYTE   record_schedule_index = 0;

    record_schedule_index = GetRecordScheduleInfoIndex(
                                record_schedule_pl->user_ctx);

    if (record_schedule_index < MAX_DLNA_RECORD_SCHEDULE_REQUEST)
    {
        if (NAV_EC_SUCCESS == f_record_schedule_info[record_schedule_index].upnp_status_code)
        {
            extra_info = f_record_schedule_info[record_schedule_index].booking_type;

            notification_reason = (XTV_EVENT_CANCEL_OPTION_NONE == f_record_schedule_info[record_schedule_index].cancel_option) ?
                    RECORD_SCHEDULE_STATUS_BOOKING_SUCCESS : RECORD_SCHEDULE_STATUS_CANCELLATION_SUCCESS;
        }
        else
        {
            ConvertNAVStatusToBookingFailureReasonCode(
                    f_record_schedule_info[record_schedule_index].upnp_status_code,
                    (BOOKING_FAILURE_REASON_CODE *)&extra_info);

            notification_reason = (XTV_EVENT_CANCEL_OPTION_NONE == f_record_schedule_info[record_schedule_index].cancel_option) ?
                    RECORD_SCHEDULE_STATUS_BOOKING_FAILED : RECORD_SCHEDULE_STATUS_CANCELLATION_FAILED;
        }

        /* User context information will be passed and further used in
         * ENGAPIDLNAGetBookingLocator() for booking/cancellation.
         */
        src_locator.loc.xtv_prog_id = record_schedule_pl->user_ctx;

        EPGE_DBG(("NotifyRecordScheduleStatus: user_ctx[%d] Reason[%d] extraInfo[%d] upnp_status_code[%d]",
                    record_schedule_pl->user_ctx, notification_reason, extra_info,
                    f_record_schedule_info[record_schedule_index].upnp_status_code));

        XTVSIM_NotifyXTVEventStatus(src_locator,
                                    notification_reason,
                                    extra_info);

        /* Reset the request info */
        ResetRecordScheduleInfo(record_schedule_index);
    }
}

static void SeriesInfoMetadataResponseHandler(_in_ DR_RESPONSE *response)
{
    STATUS              status = ERROR;
    ENG_DLNA_PAYLOAD    pld = {0};
    DR_DATA             dr_data = {{{{0}}}};

    EPGE_DBG(("SeriesInfoMetadataResponseHandler: client_tag[%d] response_status[%d] request_id[%d]",
        response->client_tag, response->response_status, response->request_id));

    if (response->response_status == DR_RESPONSE_STATUS_SUCCESS)
    {
        /* FETCH DATA */
        status = DATARETRIEVER_FetchData(response->request_id, &dr_data);
        EPGE_DBG(("SeriesInfoMetadataResponseHandler: DATARETRIEVER_FetchData: "
                "status[%d] series_id[%d] signup_id[%d]", status, dr_data.series_info.series_id,
                dr_data.series_info.signup_id));
        if (OK != status)
        {
            dr_data.series_info.series_id = 0;
            dr_data.series_info.signup_id = 0;
        }
    }

    status = DATARETRIEVER_DestroyRequest(response->request_id);
    EPGE_DBG(("SeriesInfoMetadataResponseHandler: DATARETRIEVER_DestroyRequest: request_id[%d]", response->request_id));

    pld.event = DLNA_EV_RECORD_SCHEDULE_STATUS_METADATA_RESPONSE;
    pld.data.record_schedule_pl.user_ctx = response->client_tag;
    pld.data.record_schedule_pl.series_id = dr_data.series_info.series_id;
    pld.data.record_schedule_pl.signup_id = dr_data.series_info.signup_id;

    (void) APISendSelfEvent(AP_EV_MISC_DLNA_NOTIFICATION,
                        &pld, sizeof(ENG_DLNA_PAYLOAD));
}

static STATUS RequestSeriesInfoMetaData(_in_ NAV_USER_COOKIE user_ctx, _in_ LOCATOR *locator)
{
    STATUS          status = ERROR;
    DR_REQUEST_ID   req_id = INVALID_DR_REQUEST_ID;
    DR_FILTER       dr_filter[1] = {{0}};
    DR_REQUEST      request = {0};

    dr_filter[request.num_filters].filter_type = DR_FILTER_TYPE_LOCATOR;
    dr_filter[request.num_filters].filter_data = (void *)locator;
    request.num_filters++;

    request.request_type = DR_REQ_TYPE_SERIES_INFO_DATA;
    request.filter_array = dr_filter;
    request.sub_req_type = DR_SUB_REQ_TYPE_NONE;

    /* create DR Request for Base content properties */
    status = DATARETRIEVER_RequestData(&request, user_ctx,
                        SeriesInfoMetadataResponseHandler, &req_id);
    EPGE_DBG(("RequestSeriesInfoMetaData: DR RequestId[%d] status[%d] user_ctx[%d] xtv_prog_id[%d]",
            req_id, status, user_ctx, locator->loc.xtv_prog_id));
    return status;
}

static STATUS FormGroupEventLocatorForHomeNetwork(_in_ ULONG series_id, _in_ ULONG signup_id, _out_ LOCATOR *group_loc)
{
    STATUS                  status = ERROR;
    NAV_UBYTE               udn_buffer[NAV_MAX_UDN_LEN];
    CU_MRDVR_CONTENT_REF    content_ref;

    group_loc->loc_type = LOCATOR_TYPE_GROUP_CONTENT;
    group_loc->origin_type = ORIGIN_TYPE_HOME_NETWORK;

    memset(&content_ref, 0x00, sizeof(CU_MRDVR_CONTENT_REF));
    memset(udn_buffer, 0x00, sizeof(NAV_MAX_UDN_LEN));

    /* Form UDN value */
    content_ref.udn = udn_buffer;
    APIStrnCpy((UBYTE *)content_ref.udn, f_booking_server.device_udn, NAV_MAX_UDN_LEN);

    content_ref.group_content_id = &series_id;
    content_ref.signup_id = &signup_id;

    status = CU_CreateContentIdentifier(
                            CU_CONTENT_SOURCE_MRDVR,
                            CU_CONTENT_TYPE_GROUP,
                            &content_ref,
                            group_loc->content_identifier,
                            EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("FormGroupEventLocatorForHomeNetwork: CU_CreateContentIdentifier: "
            "status[%d] udn[%s] content_identifier[%s]",
            status, content_ref.udn, group_loc->content_identifier));

    return status;
}
#endif /* FEATURE_MRDVR_SRS_CLIENT */

static void CopyPartialDeviceInfo(_in_ NAV_DEVICE *p_device,
                                  _out_ NAV_PARTIAL_DEVICE_INFO *p_partial_dev)
{
    p_partial_dev->device_number = p_device->device_number;
    p_partial_dev->cds_service_handle = p_device->cds_service_handle;
    p_partial_dev->srs_service_handle = p_device->srs_service.service_handle;
    p_partial_dev->x_md_service_handle = p_device->metadata_service.service_handle;
    p_partial_dev->upnp_wrap_client_handle = p_device->upnp_wrap_client_handle;
    p_partial_dev->auth_status = p_device->auth_status;
    p_partial_dev->port_no = p_device->device.port_no;
    p_partial_dev->avt_service_handle = p_device->avt_service_handle;
    p_partial_dev->cm_service_handle = p_device->cm_service_handle;
    p_partial_dev->bms_service_handle = p_device->bms_service_handle;
    memcpy(p_partial_dev->dev_ip_address,(p_device->device).dev_ip_address, NAV_MAX_IP_LEN);
    memcpy(p_partial_dev->device_type,(p_device->device).device_type, NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->friendly_name,(p_device->device).friendly_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->model_number,(p_device->device).model_number,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->manufacturer_name,(p_device->device).manufacturer_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->stb_feature_list,(p_device->device).stb_feature_list,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->control_url,(p_device->device_specific_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->config_url,(p_device->device).config_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->metadata_service_url,(p_device->metadata_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->udn, (p_device->device).udn, NAV_MAX_UDN_LEN);
    memcpy(p_partial_dev->drm_device_id, (p_device->device).drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN);
}
#endif /* FEATURE_MEDIA_EXTENDER */

