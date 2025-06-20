/******************************************************************************
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for DLNA Module                    *
*  File Name           :  mgwclient.c                                         *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with MGW server discovery         *
*                         and getting the services of it.                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"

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
#include "apidev.h"
#include "apigui.h"
#include "apidbm.h"
#include "apidld.h"
#include "apidlddg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "api_upnp.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "apimodem.h"

#include "locator.h"
#include "service_common.h"

/* CMC */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "navigator_internal.h"

#include "vwss_api_types.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vwsc_common.h"
#include "vwss_sp_cmaf_services.h"

/* HTTP wrapper */
#include "http_api.h"
#include "http_api_async.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Specific */
#include "appip.h"
#include "appbase.h"
#include "appevent.h"
#include "appe_sysutil.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dlna.h"
#include "parental.h"
#include "videoguard.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "ip.h"
#include "http_client.h"
#include "upnpclient.h"
#include "mgwclient.h"
#include "streamstate.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/*For Logger*/
#include "appenglog.h"
#include "navigator_ca.h"
#if defined(ENABLE_MGW_IPC_TIME_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
#include "ucos.h"
#include "apirtc.h"
#include "rtc.h"
#include "vwss_sp_common.h"
#include "vwss_sp_middleware_api.h"
#include "dvbsim.h"
#endif /* defined(ENABLE_MGW_IPC_TIME_SUPPORT) || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT) */

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
#include "coreid.h"
#include "hdivideo.h"
#include "dldcore.h"
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
#include <curl/curl.h>
#include "vwss_sp_common.h"
#include "vwss_sp_middleware_api.h"

#include "apimhsi.h"
#include "ibsi.h"
#include "db_client_api.h"

#ifdef ENABLE_EMD_SUPPORT
#include "dp_common.h"
#include "dp_api.h"
#include "dp_db_service.h"
#include "service_api.h"
#include "dbsadapter.h"
#endif /* ENABLE_EMD_SUPPORT */
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT)
#include "vwss_util.h"
#include "vwss_sp_util.h"
#include "rnc_msg.h"
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#include "vwss_sp_ref_devices.h"
#include "hnsm_api.h"

#ifdef FEATURE_MOCA_SUPPORT
#include "moca_api.h"
#include "xmoca.h"
#include "moca.h"
#endif

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_MGWCLIENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*To be removed*/
#define MGWCLIENT_SERVICE_URL_MAX_LEN       (256)
#define MGW_JSON_RESPONSE_FIELD_SERVER      "server"
#define MGW_JSON_RESPONSE_FIELD_FUNC      "function"
#define MGW_JSON_RESPONSE_FIELD_URI         "uri"

#define MGW_JSON_RESPONSE_DCTAP_SERVER_NAME "ctap"
#define MGW_JSON_RESPONSE_PLANNER_FUNC_NAME "planner"
#ifdef ENABLE_IP_CLIENT_ONEWAY
static MGW_DEVICE_INFO f_mgw_device_info = { 0 };
#endif/*ENABLE_IP_CLIENT_ONEWAY*/

/*To be removed HTTP Response data types. */
typedef enum _response_data_type
{
    RESPONSE_DATA_TYPE_HEADER,            /* HTTP response data type for header */
    RESPONSE_DATA_TYPE_BODY               /* HTTP response data type for body */
}RESPONSE_DATA_TYPE;

typedef enum _MGWCLIENT_Service_Type
{
    MGWCLIENT_SERVICE_TYPE_DCTAP,
    MGWCLIENT_SERVICE_TYPE_MAX
} MGWCLIENT_SERVICE_TYPE;

typedef enum _DISCOVERY_DEPENDECY_MASK
{
    DISC_DEP_NO_SRV_READY = 0x0,
    DISC_DEP_UNPNP_SERVICE_READY = 0x01,
    DISC_DEP_DRM_SERVICE_READY = 0x02,
    DISC_DEP_HTTP_READY = 0x04,
    DISC_DEP_ALL_SERVICE_READY = 0x07,
} DISCOVERY_DEPENDECY_MASK;

typedef enum _MGWCLIENT_STATE_MASK
{
    MGWCLIENT_STATE_NONE_MASK                   = 0x00,
    MGWCLIENT_STATE_GW_CONNECTED_MASK           = 0x01,
    MGWCLIENT_STATE_SERVICE_DB_ACQ_MASK         = 0x02,
    MGWCLIENT_STATE_GW_DISCOVERED_MASK          = 0x04
} MGWCLIENT_STATE_MASK;

/*To be removed*/
typedef struct _ENG_MGW_Service_details
{
    MGWCLIENT_SERVICE_TYPE service_type;
    UBYTE url[MGWCLIENT_SERVICE_URL_MAX_LEN];
    ULONG time_out;
} ENG_MGW_SERVICE_DETAILS;

/*To be removed*/
typedef struct _ENG_MGW_list
{
    ENG_MGW_SERVICE_DETAILS *service_list;
    UBYTE num_of_services;
} ENG_MGW_SERVICE_LIST;


/* payload of MGWCLIENT HTTP response. */
typedef struct _MGWCLIENT_http_response
{
    uint8_t                     *response_buffer;       /* Response data buffer */
    uint32_t                    buffer_size;            /* Response buffer size */
    RESPONSE_DATA_TYPE          resp_type;              /* Response data type. */
    ULONG                       discovery_session_hanlde;         /* Handle of MGWCLIENT request */
}MGWCLIENT_HTTP_RESPONSE;

/* Payload for MGWCLIENT HTTP async response. */
typedef struct MGWCLIENT_http_async_response
{
    HTTP_API_ASYNC_Event_t      event;               /* Async event type of HTTP response. */
    SYSTEM_STATUS               status;              /* Status of HTTP response. */
    HTTP_API_Handle_t           *http_session_hdl;   /* Session handle of HTTP. */
    ULONG                       user_data;          /* Device number which is identified bt navigator */
}MGWCLIENT_HTTP_ASYNC_RESPONSE;

#ifdef ENABLE_IP_CLIENT_ONEWAY
typedef struct _MGWCLIENT_TIMER_INFO
{
    BOOLEAN         is_timer_required;
    ULONG           timer_id;
    ULONG           delay;
    TIMER_CALLBACK  callback_function;
}MGWCLIENT_TIMER_INFO;
#endif

#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) \
|| defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
#define RNC_MAX_PAYLOAD_SIZE                    ( SYSTEMITC_API_MAX_PAYLOAD_SIZE - 16 )
typedef struct _rnc_event_notify_payload
{
    RNC_MSG_H message_hdl;
    TMS_MSG_TARGET_ID function_id;
} RNC_EVENT_NOTIFY_PAYLOAD;
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
|| ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT*/

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
#define MGWCLIENT_JSON_PARAM_MAX_LEN            16
#define MGWCLIENT_INVALID_DOWNLOAD_TYPE         0xFD
#define MGWCLIENT_INVALID_DOWNLOAD_MODE         0xFF

typedef struct _IPC_STB_RX_TYPE
{
    UBYTE manufacturer_id;
    UBYTE model_id;
    UBYTE hardware_id;
}IPC_STB_RX_TYPE;
#endif /* ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT */

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
typedef struct _db_info_list_status
{
    char db_name[MHSI_MAX_FILE_NAME_LENGTH];
    IBSI_DIR_DB_TYPE db_type;
    BOOLEAN is_in_use;
    BOOLEAN is_available;
    BOOLEAN notify_client;
} DB_INFO_LIST_STATUS;

typedef struct _SERVICE_DB_UPDATE_STATUS
{
    SERVICE_LIST_SOURCE source;
    SERVICE_LIST_STATUS status;
    USHORT              table_mask;
}SERVICE_DB_UPDATE_STATUS;

typedef enum _MGWCLIENT_TMS_NOTIFICATION_TYPE
{
    MGWCLIENT_TMS_NOTIFICATION_NONE,
    MGWCLIENT_TMS_NOTIFICATION_GW_STATUS,
    MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS,
    MGWCLIENT_TMS_NOTIFICATION_SERV_DB_UPDATE
}MGWCLIENT_TMS_NOTIFICATION_TYPE;

typedef struct _MGWCLIENT_TMS_NOTIFICATION
{
    MGWCLIENT_TMS_NOTIFICATION_TYPE notification_type;
    union
    {
        GATEWAY_STATUS                      gw_status;
        SERVICE_DB_UPDATE_STATUS            service_db_update_status;
        MGW_CLIENT_AUTHENTICATION_STATUS    auth_status;
    } notification;
} MGWCLIENT_TMS_NOTIFICATION;

#ifndef DIRECTORY_DB_FILE_NAME_PREFIX
#define DIRECTORY_DB_FILE_NAME_PREFIX           "directory"
#endif

#define MGW_MAX_NUMBER_OF_DB_FILES  (2 *MHSI_MAXIMUM_NUMBER_FILES)

#define MGW_DB_INFO_PARAM_STRING_LENGTH (25)

#ifdef ENABLE_IP_CLIENT_ONEWAY
#define MGWCLIENT_TIMER_FETCH_DB_RETRY_DELAY  (20000)
#define MGWCLIENT_TIMER_IP_TRANSITION_DELAY  (1000)
#endif

#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

#define INVALID_CMAF_SERVICE_ID              (0xFFFFFFFFU)

#define IPV4_ADDR_MAX_LEN                           (20)
#define GATEWAY_PING_TIME_OUT                       (1)    /* Time out in Seconds */
#define GATEWAY_PING_MAX_RETRIES                    (0)

/*Static defines*/
/* To be removed The buffer pointer to store the HTTP response data */
static uint8_t *f_http_response_buffer = NULL;
static uint32_t f_http_response_buffer_len = 0;
#define MGW_INVALID_DEVICE_ID   (0U)
#define IS_MGW_DISCOVERY_STARTED (f_discovery_handle != NAV_INVALID_HANDLE)? TRUE:FALSE

/* MGW discovery session handle */
static ULONG f_discovery_handle = NAV_INVALID_HANDLE;
/* The device number from Navigator, caching only one device number.
 * If client founds more than one mgw device in home n/w, needs to enhance
 * this caching to store all the device numbers.
 */
static ULONG f_discovered_device_number = MGW_INVALID_DEVICE_ID;
static ULONG f_registered_device_number = MGW_INVALID_DEVICE_ID;
static UPNP_STATUS f_upnp_mgr_status = UPNP_STATUS_UNDEF;
static ULONG f_cmaf_service_id[VWSS_SP_MAX_CMAF_SERVICES];

static MEDIASERVER_SETTINGS f_media_server_settings= {0};
static MgwConnectCallback f_tms_mgw_connect_callback = NULL;
static MgwClientAuthenticationStatusCallback f_tms_mgw_client_authentication_status_callback = NULL;
static ServiceDBUpdateClBk f_tms_servicedb_update_callback = NULL;
static MgwSysStateCallback f_tms_mgw_sys_state_callback = NULL;

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static uint8_t *f_dbinfo_http_response_buffer = NULL;
static uint32_t f_dbinfo_http_response_buffer_len = 0;
static NAV_UBYTE f_dev_ip_address[NAV_MAX_IP_LEN];
static DB_INFO_LIST_STATUS *f_db_info_list = NULL;

#ifdef ENABLE_IP_CLIENT_ONEWAY
static BOOLEAN f_is_set_server_url_attribute_done = FALSE;
static BOOLEAN f_is_sac4_authentication_done = FALSE;
#endif  /*ENABLE_IP_CLIENT_ONEWAY*/
static UBYTE f_mgw_ip_address[IPV4_ADDR_MAX_LEN] = { 0 };

#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */

static UBYTE f_mgw_client_state = MGWCLIENT_STATE_NONE_MASK;
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
static LONG f_last_tot_offset = -1;
#endif
/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static STATUS GatewayStatusListenerClbk(const UBYTE* device_udn,
                                                GATEWAY_STATUS_INFO *info);
static void MGWDiscoveryMonitoringHandler(ULONG session_handle,
    NAV_DEVICE_NOTIFY_TYPE device_update, NAV_PARTIAL_DEVICE_INFO *partial_dev_info);

static void MGWDeviceUPNPMGRStatusHandler(ULONG upnp_mgr_status);
static STATUS MGWStopDiscovery(void);
static STATUS MGWStartDiscovery(void);
static void PrintMGWGatewaydeviceInfo(_in_ MGW_DEVICE_INFO *mgw_device_info);
static BOOLEAN MGWCheckPreconditionForDiscovery(void);
static void CopyDefaultMediaserverSetting(_in_ MEDIASERVER_SETTINGS *desc_media_server_settings,
                                          _out_ MEDIASERVER_SETTINGS *src_media_server_settings);
static void CopyMgwDeviceforFromPartialInfo(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
            _out_ MGW_DEVICE_INFO *mgw_device_info);
static BOOLEAN MGWCLIENT_IsDeviceAuthroized(NAV_PARTIAL_DEVICE_INFO *partial_dev_info);
static BOOLEAN IsSetupdoneAndDeviceStoredAsSame(_in_ UBYTE *device_id,
                                                _in_ UBYTE *stored_device_id);
static STATUS MGWCLIENT_GetUDNFromDrmDeviceId(UBYTE *drm_device_id, UBYTE *device_udn);
static STATUS MGWCLIENT_Connect(_in_ MEDIASERVER_SETTINGS *media_server_settings);
static void NotifyTMS(MGWCLIENT_TMS_NOTIFICATION notification);
static SYSTEM_STATUS HandleXmppConnectionStatus(void * buffer);
static void HandleGatewayDisconnectionStatus(GATEWAY_STATUS gw_status);

/*To be removed*/
static STATUS ParseJsonResponseInfo(ENG_MGW_SERVICE_LIST *service_list,
    uint8_t *body_buffer);
static STATUS HandleResponse(MGWCLIENT_HTTP_ASYNC_RESPONSE *async_resp);
static STATUS RegisterMGWServices(ENG_MGW_SERVICE_LIST *service_list);
static void MGWCLIENT_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *userData);
static size_t MGWCLIENT_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static size_t MGWCLIENT_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static void UpdateMgwIPAddress(unsigned char *gw_ip_address);
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
static SYSTEM_STATUS ParseJsonBufferAndUpdateTime(void * buffer);
static size_t HttpWriteCBForDateAndTime(char *buffer, size_t size, size_t nmemb
        , void *userdata);
static size_t HttpHeaderCBForDateAndTime(void *ptr, size_t size, size_t nmemb
    , void *prv_data);
static void HttpAsyncNotificationCBForDateAndTime(
                HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event
                , SYSTEM_STATUS status, void *userData );
#ifdef ENABLE_IP_CLIENT_ONEWAY
static ULONG f_ip_transition_timer = 0;
static STATUS IPTransitionTimerCallback(_in_ TAG user_data);
static STATUS MGWClientGetTimeFromGw(NAV_UBYTE *dev_ip_address, NAV_ULONG device_number);
#endif  /*ENABLE_IP_CLIENT_ONEWAY*/
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) \
|| defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
static void RNCListenerCB(_in_ TMS_MSG_TARGET_ID function_id, _in_ RNC_MSG_H msg_h,
                _in_ RNC_MSG_EVENT_TYPE event_type, _in_ RNC_MSG_EVENT_PAYLOAD *event_payload,
                _in_ uint32_t prv_data);
static void HandleRNCEvent(_in_ RNC_EVENT_NOTIFY_PAYLOAD *payload);
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT || ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT*/

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
static void MGWCLIENTFetchSwVersionUpdateFromGW(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info);
static void MGWCLIENTPrepareAndQuerySwVersion(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info, UBYTE manufacturer_id, UBYTE model_id, UBYTE hardware_id);
static SYSTEM_STATUS MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails(void *json_buffer, IPC_STB_RX_TYPE *ipx_rx_type);
static size_t HttpWriteCBForIpcSwVer(char *buffer, size_t size, size_t nmemb, void *userdata);

static size_t HttpHeaderCBForIpcSwVer(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void HttpAsyncNotificationCBForIpcSwVer(HTTP_API_Handle_t *session_handle,
                HTTP_API_ASYNC_Event_t event,
                SYSTEM_STATUS status, void *userData );
static UBYTE MGWCLIENTMapDownloadMode(const char *download_mode);
static UBYTE MGWCLIENTMapDownloadType(const char *download_type);
#endif /* ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT */

static SYSTEM_STATUS ParseXMPPJsonBufferAndExtractSystemState(_in_ void * buffer);
static void NotifyMGWSysStateChange(_in_ MGW_SYSTEM_STATE mgw_sys_state);

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static size_t HttpWriteCBForDBInfo(char *buffer, size_t size, size_t nmemb, void *userdata);
static size_t HttpHeaderCBForDBInfo(void *ptr, size_t size,size_t nmemb, void *prv_data);
static void HttpAsyncNotificationCBForDBInfo(HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event,
                        SYSTEM_STATUS status, void *userData );
/*Method makes async call to fetch directory db names via ref/xmpp from gateway box*/
static void FetchDBInfo(_in_ BOOLEAN is_xmpp_request);
/*Method makes the HTTP curl requrest to download the files*/
static STATUS HTTPCurlDownload(_in_ char *db_name, _in_ char *db_path);
static size_t HTTPCurlWriteData(void *ptr, size_t size, size_t nmemb, FILE *stream);
static STATUS HandleDBInfoResponse(MGWCLIENT_HTTP_ASYNC_RESPONSE *payload);
static void UpdateFavouriteChannelsFromNvramToDB(void);
static void UpdateBlockedChannelsFromNvramToDB(void);
static void UpdateServiceDB(BOOLEAN ltv_service_notify);
static SYSTEM_STATUS ParseJsonBufferAndFetchDB(void * buffer, BOOLEAN is_xmpp_request);
static SYSTEM_STATUS ParseXMPPJsonBufferAndFetchDB(void * buffer);
static void DeleteDBFile(char* file_name, char* db_path);
static void DeleteAllCurrentDBList(void);

#ifdef ENABLE_IP_CLIENT_ONEWAY
extern void VGDRM_SetServerURLAttributes (unsigned char *gw_ip_address);
static STATUS MGWClient_StartSac4Authentication(void);
static STATUS MGWClient_StopSac4Authentication(void);
static NAV_CA_STATUS MGWClientSac4Cb(NAV_AUTHENTICATION_STATUS auth_status,NAV_UBYTE *p_udn);
static void MGWCLIENTCheckAndConnectToMGW(NAV_PARTIAL_DEVICE_INFO *partial_dev_info);
static void MGWClientPerformAuthentication(void);
static MGW_CLIENT_PROXIMITY_STATUS MGWClientGetProximityStatusFromNavAuthStatus(
                                                NAV_AUTHENTICATION_STATUS auth_status);
static MGW_CLIENT_PROXIMITY_STATUS MGWClientGetProximityStatusFromDeviceAuthStatus(
                                                NAV_DEVICE_AUTH_STATUS auth_status);
static STATUS FetchDbRetryTimerCallback(_in_ TAG user_data);
static MGWCLIENT_TIMER_INFO f_fetch_db_retry_timer =    {
                                                            FALSE,
                                                            INVALID_TIMER_ID,
                                                            MGWCLIENT_TIMER_FETCH_DB_RETRY_DELAY,
                                                            FetchDbRetryTimerCallback
                                                        };
static STATUS RetriggerIPAcquisitionIfRequired(void);
#endif  /*ENABLE_IP_CLIENT_ONEWAY*/

#if (defined _DEBUG  || defined WIN32)
static void PrintCurrentDBInfoList(void);
#endif  /*(defined _DEBUG  || defined WIN32) */

#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */


/***************************** EXTERNAL FUNCTIONS *******************************/

STATUS ENGAPIMGWClientGetDiscoveredDevices(_out_ MGW_DEVICE_INFO *mgw_device_info,
    _out_ ULONG *device_cnt)
{
    STATUS status = ERROR;
    USHORT device_idx;
    ULONG list_size = 0;
    ULONG copied_device_count = 0;
    NAV_PARTIAL_DEVICE_INFO* partial_dev_info = NULL ;

    EPGE_ENTRY_DBG(("ENGAPIMGWClientGetDiscoveredDevices"));

    if ((mgw_device_info == NULL) || (device_cnt == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIMGWClientGetDiscoveredDevices:: Device or count is null "));
        return status;
    }

    /* If search is already started then give the device list  */
    if (TRUE == IS_MGW_DISCOVERY_STARTED)
    {
        if (OK == ENGAPIDLNAGetDeviceListSize(f_discovery_handle, &list_size))
        {
            EPGE_DBG(("total MGW devices discovered in network [%d] and size passed by VWS [%d]\n",
                list_size, *device_cnt));

            partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

            for (device_idx = 0; (device_idx < list_size) &&
                (device_idx < *device_cnt); device_idx++)
            {
                if (OK == ENGAPIDLNAGetPartialDeviceInfoAtIndex(f_discovery_handle,
                            device_idx,partial_dev_info))
                {
                    CopyMgwDeviceforFromPartialInfo(partial_dev_info, &(mgw_device_info[device_idx]));
                    PrintMGWGatewaydeviceInfo(&(mgw_device_info[device_idx]));
                    copied_device_count++;
                }
            }
            if(partial_dev_info != NULL)
            {
                 APIFree(partial_dev_info);
                 partial_dev_info = NULL;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIMGWClientGetDiscoveredDevices Start of MGW devicehas not stated "));
    }

    *device_cnt = copied_device_count;
    status = OK;

    EPGE_DBG(("ENGAPIMGWClientGetDiscoveredDevices:f_discovery_handle :[%d] "
        "status [%d], final number of devices[%d]",
        f_discovery_handle, status, *device_cnt));
    EPGE_EXIT_DBG(("ENGAPIMGWClientGetDiscoveredDevices"));
    return status;
}

STATUS ENGAPIMGWClientConnectToGateway(_in_ MGW_DEVICE_INFO *mgw_device_info)
{
    STATUS                      status = ERROR;
    MEDIASERVER_SETTINGS        media_server_settings = {0};
#ifdef ENABLE_IP_CLIENT_ONEWAY
    NAV_PARTIAL_DEVICE_INFO*    partial_dev_info = NULL;
#endif /* ENABLE_IP_CLIENT_ONEWAY*/

    EPGE_ENTRY_DBG(("ENGAPIMGWClientConnectToGateway"));

    if (mgw_device_info == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIMGWClientConnectToGateway:: mgw_device_info is null"));
        return status;
    }

#ifdef ENABLE_IP_CLIENT_ONEWAY

    /*Application is passing DRM device id as GW udn, storing GW udn/uuid separately */
    MGWCLIENT_GetUDNFromDrmDeviceId(mgw_device_info->device_udn, media_server_settings.device_uuid);

    media_server_settings.device_type = MEDIAGATEWAY_SERVER;
    status = (ERR_IS_NOTOK(strcpy_s((char *)media_server_settings.device_udn,
    EPGE_NV_MAX_UDN_SIZE, (const char *)mgw_device_info->device_udn)))?
    ERROR : OK;

    status |= (ERR_IS_NOTOK(strcpy_s((char *)media_server_settings.friendly_name,
    EPGE_NV_MAX_FRIENDLY_NAME_SIZE, (const char *)mgw_device_info->friendly_name)))?
    ERROR : OK;

    EPGE_DBG(("ENGAPIMGWClientConnectToGateway : device info -\n\t\t drm device id [%s] \n\t\t uuid [%s] \n\t\t friendly name [%s]",
                media_server_settings.device_udn, media_server_settings.device_uuid, media_server_settings.friendly_name));

    if (status == OK)
    {
        if(OK == (status = ENGAPIStorageSetMediaServerSettings(&media_server_settings)))
        {
            CopyDefaultMediaserverSetting(&f_media_server_settings,&media_server_settings);
        }
    }

    if (f_media_server_settings.device_uuid != NULL)
    {
        partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(partial_dev_info != NULL)
        {
            status = ENGAPIDLNAGetPartialDeviceInfoFromUDN( f_discovery_handle,
                                                            f_media_server_settings.device_uuid,
                                                            partial_dev_info);
            if (status == OK)
            {
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
                MGWClientGetTimeFromGw(partial_dev_info->dev_ip_address, partial_dev_info->device_number);
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */
            }

            APIFree(partial_dev_info);
            partial_dev_info = NULL;
        }
    }

    memcpy(&f_mgw_device_info,mgw_device_info,sizeof(MGW_DEVICE_INFO));

#else
    status = MGWCLIENT_Connect_To_GateWay(mgw_device_info);
#endif /*ENABLE_IP_CLIENT_ONEWAY*/


    EPGE_DBG(("ENGAPIMGWClientConnectToGateway: return status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIMGWClientConnectToGateway"));
    return status;
}


STATUS ENGAPIMGWClientGetState(UBYTE *mgw_client_state)
{
    STATUS status = ERROR;

    if(mgw_client_state != NULL)
    {
        *mgw_client_state = f_mgw_client_state;
        EPGE_DBG(("ENGAPIMGWClientGetState: MGW Client state [%d]", *mgw_client_state));
        status = OK;
    }

    return status;
}

void ENGAPIMGWClientNotifyLangChange(void)
{
    if(TRUE == ENGAPIStorageIsSetupDone())
    {
        DeleteAllCurrentDBList();

        /*fetching the fresh DB info list from GW*/
        FetchDBInfo(FALSE);
    }
}

STATUS MGWCLIENT_Connect_To_GateWay (_in_ MGW_DEVICE_INFO *mgw_device_info)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS media_server_settings = {0};
    EPGE_ENTRY_DBG(("MGWCLIENT_Connect_To_GateWay"));


    media_server_settings.device_type = MEDIAGATEWAY_SERVER;

    /*Application is passing DRM device id as GW udn, storing GW udn/uuid separately */
    MGWCLIENT_GetUDNFromDrmDeviceId(mgw_device_info->device_udn, media_server_settings.device_uuid);

    status = (ERR_IS_NOTOK(strcpy_s((char *)media_server_settings.device_udn,
    EPGE_NV_MAX_UDN_SIZE, (const char *)mgw_device_info->device_udn)))?
    ERROR : OK;

    status |= (ERR_IS_NOTOK(strcpy_s((char *)media_server_settings.friendly_name,
    EPGE_NV_MAX_FRIENDLY_NAME_SIZE, (const char *)mgw_device_info->friendly_name)))?
    ERROR : OK;

    if (status == OK)
    {
        if(OK == (status = ENGAPIStorageSetMediaServerSettings(&media_server_settings)))
        {
            status = MGWCLIENT_Connect(&media_server_settings);
        }
        else
        {
            EPGE_ERROR_DBG(("MGWCLIENT_Connect_To_GateWay:: Nvram write failed"));
        }
    }

    EPGE_DBG(("MGWCLIENT_Connect_To_GateWay: return status [%d]", status));
    EPGE_EXIT_DBG(("MGWCLIENT_Connect_To_GateWay"));
    return status;
}
#ifdef ENABLE_IP_CLIENT_ONEWAY
/*Map NAV_AUTHENTICATION_STATUS to MGW_CLIENT_PROXIMITY_STATUS*/
static MGW_CLIENT_PROXIMITY_STATUS MGWClientGetProximityStatusFromNavAuthStatus(
                                                NAV_AUTHENTICATION_STATUS auth_status)
{
    MGW_CLIENT_PROXIMITY_STATUS proximity_status = MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR;

    switch (auth_status)
    {
        case NAV_AUTHENTICATION_SUCCESS:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_AUTHORISED;
            break;

        case NAV_AUTHENTICATION_DUMMY:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_NOT_REQUIRED;
            break;

        case NAV_AUTHENTICATION_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_ERROR;
            break;

        case NAV_AUTHENTICATION_USER_CREDENTIALS_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_USER_CREDENTIALS_ERROR;
            break;

        case NAV_AUTHENTICATION_COMMUNICATION_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_COMMUNICATION_ERROR;
            break;

        case NAV_AUTHENTICATION_INVALID_CREDENTIALS_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_INVALID_CREDENTIALS_ERROR;
            break;

        case NAV_AUTHENTICATION_SEC_DEVICE_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SEC_DEVICE_ERROR;
            break;

        case NAV_AUTHENTICATION_DEVICE_PROBLEM_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_DEVICE_PROBLEM_ERROR;
            break;

        case NAV_AUTHENTICATION_NUM_OF_DEVICES_EXCEED_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
            break;

        case NAV_AUTHENTICATION_SECURITY_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SECURITY_ERROR;
            break;

        case NAV_AUTHENTICATION_TIMEOUT_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_TIMEOUT_ERROR;
            break;

        case NAV_AUTHENTICATION_SERVER_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SERVER_ERROR;
            break;

        case NAV_AUTHENTICATION_OUT_OF_RESOURCE:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_OUT_OF_RESOURCE;
            break;

        case NAV_AUTHENTICATION_SERVER_BUSY:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SERVER_BUSY;
            break;

        case NAV_AUTHENTICATION_UNKNOWN_ERROR:
        default:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR;
            break;
    }

    return proximity_status;
}

/*Map NAV_DEVICE_AUTH_STATUS to MGW_CLIENT_PROXIMITY_STATUS*/
static MGW_CLIENT_PROXIMITY_STATUS MGWClientGetProximityStatusFromDeviceAuthStatus(
                                                NAV_DEVICE_AUTH_STATUS auth_status)
{
    MGW_CLIENT_PROXIMITY_STATUS proximity_status = MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR;

    switch (auth_status)
    {
        case NAV_DEVICE_AUTH_STATUS_AUTHORISED:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_AUTHORISED;
            break;

        case NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_NOT_REQUIRED;
            break;

        case NAV_DEVICE_AUTH_STATUS_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_USER_CREDENTIALS_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_USER_CREDENTIALS_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_COMMUNICATION_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_COMMUNICATION_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_INVALID_CREDENTIALS_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_INVALID_CREDENTIALS_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_SEC_DEVICE_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SEC_DEVICE_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_DEVICE_PROBLEM_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_DEVICE_PROBLEM_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_NUM_OF_DEVICES_EXCEED_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_SECURITY_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SECURITY_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_TIMEOUT_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_TIMEOUT_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_SERVER_ERROR:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SERVER_ERROR;
            break;

        case NAV_DEVICE_AUTH_STATUS_OUT_OF_RESOURCE:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_OUT_OF_RESOURCE;
            break;

        case NAV_DEVICE_AUTH_STATUS_SERVER_BUSY:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_SERVER_BUSY;
            break;

        case NAV_DEVICE_AUTH_STATUS_UNKNOWN_ERROR:
        default:
            proximity_status = MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR;
            break;
    }

    return proximity_status;
}

static NAV_CA_STATUS MGWClientSac4Cb(NAV_AUTHENTICATION_STATUS auth_status,NAV_UBYTE *p_udn)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS media_server_settings = {0};
    MGWCLIENT_TMS_NOTIFICATION notification = {0};

    EPGE_DBG(("MGWClientSac4Cb : auth status [%d]", auth_status));

    DLNA_SetDeviceAuthenticationSettings(NAV_AUTHENTICATION_TYPE_SAC4);

    if(auth_status != NAV_AUTHENTICATION_DUMMY)
    {
        /* If not dummy authentication notify proximity status to QML */
        notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
        notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS;
        notification.notification.auth_status.status.proximity_status =
                                 MGWClientGetProximityStatusFromNavAuthStatus(auth_status);
        NotifyTMS(notification);
    }

    status = ENGAPIStorageGetMediaServerSettings(&media_server_settings);

    if( (auth_status == NAV_AUTHENTICATION_SUCCESS) &&
        (status == OK) &&
        ((f_mgw_client_state & MGWCLIENT_STATE_GW_CONNECTED_MASK) != MGWCLIENT_STATE_GW_CONNECTED_MASK))
    {
        MGWCLIENT_Connect(&media_server_settings);
    }

    return NAV_CA_STATUS_OK;
}

static STATUS MGWClient_StartSac4Authentication(void)
{
    NAV_DEVICE *device_info = NULL;
    STATUS status = ERROR;
    MGWCLIENT_TMS_NOTIFICATION notification = {0};

    EPGE_DBG(("MGWClient_StartSac4Authentication :  "));
    device_info = (NAV_DEVICE*) APIMalloc(sizeof(NAV_DEVICE));
    if (device_info != NULL)
    {
        if ((NAV_STATUS_OK == NAVIGATOR_API_GetDeviceInfoByUDN(f_media_server_settings.device_uuid, device_info)) &&
            (f_is_set_server_url_attribute_done == TRUE))
        {
            /* Notify proximity initiated to QML */
            notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
            notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS;
            notification.notification.auth_status.status.proximity_status = MGW_CLIENT_PROXIMITY_STATUS_INITIATED;
            NotifyTMS(notification);

            if((status = NAV_CA_StartAuthentication(device_info->device.dev_ip_address,
                                                device_info->device.port_no,
                                                device_info->device.udn,
                                                MGWClientSac4Cb)) == NAV_CA_STATUS_OK)
            {
                f_is_sac4_authentication_done = TRUE;
            }

            EPGE_DBG(("MGWClient_StartSac4Authentication : NAV_CA_StartAuthentication(ip %s, port %d) status :%d",
                        device_info->device.dev_ip_address,device_info->device.port_no, status));
        }
        APIFree(device_info);
    }
    return status;
}

static STATUS MGWClient_StopSac4Authentication(void)
{
    STATUS status = ERROR;

    if(f_is_sac4_authentication_done == TRUE)
    {
        if((status = NAV_CA_StopAuthentication(f_media_server_settings.device_uuid)) == NAV_CA_STATUS_OK)
        {
            f_is_sac4_authentication_done = FALSE;
        }
        EPGE_DBG(("MGWClient_StopSac4Authentication : NAV_CA_StopAuthentication status :%d",status));
    }
    return status;
}

void MGWCLIENT_UpdateDRMAStatus(VGDRM_DRMA_STATUS drma_status)
{
    XCONNECTION                 xconnection;
    STREAM_TYPE                 stream_type;
    MGWCLIENT_TMS_NOTIFICATION  notification = {0};

    EPGE_DBG(("MGWCLIENT_UpdateDRMAStatus : drma_status = 0x%X", drma_status));

    /* Notify DRM status to QML */
    notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
    notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_DRM_STATUS;
    notification.notification.auth_status.status.drm_status = drma_status;
    NotifyTMS(notification);

    MGWClient_StopSac4Authentication(); /*On DRM status change stop SAC4, on DRM activation SAC4 shall be initiated*/

    if(drma_status & VGDRM_DRMA_STATUS_ACTIVATED)
    {
        MGWClient_StartSac4Authentication();
    }
    else
    {
        if( (OK == ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type)) &&
            (xconnection != XCONNECTION_INVALID))
        {
            /*Stop the current streaming aswell*/
            ENGAPIStreamStateStopDecoder();
            /*This API call shall be removed once proper refactoring is done for connection ID clean up in HNSM*/
            XMW_HNSMC_ClearConnectionID();
        }
    }
}

/*Called from MGWCLIENT_NewDeviceFound --to check if connect to MGW can be called*/
static void MGWCLIENTCheckAndConnectToMGW(NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    MGWCLIENT_TMS_NOTIFICATION      notification = {0};
    VGDRM_DRMA_STATUS               activation_status = VGDRM_DRMA_STATUS_ERROR;

    APIDRMGetActivationStatus(&activation_status);  /*Get MGW Client box DRM status */

    if(
        (TRUE == MGWCLIENT_IsDeviceAuthroized(partial_dev_info)) && /* SAC4 authorized on discovery*/
        (f_is_set_server_url_attribute_done == TRUE) &&             /* Time is acquired & MGW ip is set with DRM*/
        ((f_mgw_client_state & MGWCLIENT_STATE_GW_CONNECTED_MASK) != MGWCLIENT_STATE_GW_CONNECTED_MASK) && /*Not connected with MGW*/
        (activation_status & VGDRM_DRMA_STATUS_ACTIVATED)           /*DRM is activated*/
      )
    {
        /* Notify DRM activation status to QML*/
        notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
        notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_DRM_STATUS;
        notification.notification.auth_status.status.drm_status = activation_status;
        NotifyTMS(notification);

        /* Notify proximity status to QML */
        notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
        notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS;
        notification.notification.auth_status.status.proximity_status =
                                    MGWClientGetProximityStatusFromDeviceAuthStatus(partial_dev_info->auth_status);
        NotifyTMS(notification);

        /*On DRM activated and SAC4 success call connect to GW */
        EPGE_DBG(("MGWCLIENTCheckAndConnectToMGW : MGWCLIENT_Connect called"));
        MGWCLIENT_Connect(&f_media_server_settings);
    }
}

#endif

void ENGAPIRegisterTMSMgwConnectHandler(_in_ MgwConnectCallback handler)
{
    EPGE_DBG(("ENGAPIRegisterTMSMgwConnectHandler handler 0x%x",handler));
    f_tms_mgw_connect_callback = handler;
    return;
}

void ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler(_in_ MgwClientAuthenticationStatusCallback handler)
{
    EPGE_DBG(("ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler handler 0x%x",handler));
    f_tms_mgw_client_authentication_status_callback = handler;
    return;
}

void ENGAPIRegisterTMSServiceDBUpdateHandler(_in_ ServiceDBUpdateClBk handler)
{
    EPGE_DBG(("ENGAPIRegisterTMSServiceDBUpdateHandler : handler 0x%x ", handler));
    f_tms_servicedb_update_callback = handler;
}

STATUS ENGAPIMGWClientGetCurrentMgwInfo(MEDIASERVER_SETTINGS *media_server_settings,
                                            UBYTE *mgw_ip_address,USHORT mgw_ip_add_length ,USHORT *mgw_port_no)
{
    STATUS status = ERROR;
    NAV_DEVICE *device_info = NULL;

    if ((media_server_settings != NULL) && (mgw_ip_address !=NULL) &&
        (mgw_port_no != NULL) && (mgw_ip_add_length != 0))
    {
        if(OK == MGWCLIENT_GetMediaServerSettings(media_server_settings))
        {
            device_info = (NAV_DEVICE*) APIMalloc(sizeof(NAV_DEVICE));
            if ((device_info != NULL))
            {
                if(NAV_STATUS_OK == NAVIGATOR_API_GetDeviceInfoByUDN(media_server_settings->device_udn, device_info))
                {
                    memcpy_s((void *)mgw_ip_address, mgw_ip_add_length, device_info->device.dev_ip_address,NAV_MAX_IP_LEN);
                    *mgw_port_no = device_info->device.port_no;
                    status = OK;
                }
                else
                {
                     EPGE_ERROR_DBG(("ENGAPIMGWClientGetCurrentMgwInfo: Failed to get device details "));
                     status = ERROR;
                }
                APIFree(device_info);
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIMGWClientGetCurrentMgwInfo: Memory allocation failed "));
                status = ERROR;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIMGWClientGetCurrentMgwInfo: MGWCLIENT_GetMediaServerSettings failed "));
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIMGWClientGetCurrentMgwInfo : Parameter Error "));
        status = ERROR;
    }

    return status;
}

void ENGAPIRegisterTMSMgwSysStateHandler(_in_ MgwSysStateCallback handler)
{
    EPGE_DBG(("ENGAPIRegisterTMSMgwSysStateHandler: handler 0x%x ", handler));
    f_tms_mgw_sys_state_callback = handler;
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void MGWCLIENT_Init(void)
{
#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) \
    || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
    uint32_t listener_handle = 0;
    RNC_MSG_STAT rnc_status;
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT ||
ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT */
    uint16_t ser_idx = 0;

    EPGE_ENTRY_DBG(("ENGAPIMGWCLIENT_Init"));

    #if !(MAX_MGW_DEVICE_STR_LEN == NAV_MAX_STR_LEN)
        #error "MAX_MGW_DEVICE_STR_LEN & NAV_MAX_STR_LEN should be equal"
    #endif

    #if !(MAX_MGW_DEVICE_UDN_LEN == NAV_MAX_UDN_LEN)
        #error "MAX_MGW_DEVICE_UDN_LEN & NAV_MAX_UDN_LEN should be equal"
    #endif

    #if !(MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN == NAV_MAX_DRM_DEVICE_ID_LEN)
        #error "MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN & NAV_MAX_DRM_DEVICE_ID_LEN should be equal"
    #endif

    /* To intialise the HTTP client for AppEngine */
    if (OK != HTTPCLIENT_Initialise())
    {
        EPGE_ERROR_DBG(("HTTP initialisation failed"));
    }
    /* To create CMC SYSUTIL context to utilise the JSON parsing
     * and DLIST functionalities from CMC
     */
    else if (SYSTEMUTIL_STATUS_OK != APPENGINE_CreateSysUtilContext())
    {
        EPGE_ERROR_DBG(("System context creation failed for AppEngine"));
    }
    else
    {
        /* Callbck registered to get the UPNP MGR status */
        ENGAPIUPNPClientRegisterStatusHandler(MGWDeviceUPNPMGRStatusHandler);
        /* Callbck registered to get the discovery update status  */
        ENGAPIDLNARegisterDeviceUpdateHandler(MGWDiscoveryMonitoringHandler);
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
        rnc_status = RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID_MGW_TOT_UPDATE,
                                            RNCListenerCB, 0, &listener_handle);
        if ((RNC_MSG_STATUS_OK != rnc_status) \
                        || (listener_handle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL))
        {
            EPGE_DBG (("ERROR:: Failed to Register RNC_MSG_RegisterEventListener"));
        }
#endif /*ENABLE_MGW_IPC_TIME_SUPPORT*/

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
            rnc_status = RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID_SOFTWARE_UPDATE,
                                                RNCListenerCB, 0, &listener_handle);
            if ((RNC_MSG_STATUS_OK != rnc_status) \
                            || (listener_handle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL))
            {
                EPGE_DBG (("ERROR:: Failed to Register RNC_MSG_RegisterEventListener"));
            }
#endif /*ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT*/

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
        rnc_status = RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID_DB_INFO,
                                            RNCListenerCB, 0, &listener_handle);
        if ((RNC_MSG_STATUS_OK != rnc_status) \
                        || (listener_handle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL))
        {
            EPGE_DBG (("ERROR:: Failed to Register RNC_MSG_RegisterEventListener"));
        }
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
        rnc_status = RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID_XMPP_CONNECTION_STATUS,
                                        RNCListenerCB, 0, &listener_handle);
        if ((RNC_MSG_STATUS_OK != rnc_status) \
                    || (listener_handle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL))
        {
            EPGE_DBG (("ERROR:: Failed to Register RNC_MSG_RegisterEventListener"));
        }

        rnc_status = RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID_XMPP_SYSTEM_STATE,
                                            RNCListenerCB, 0, &listener_handle);
        if ((RNC_MSG_STATUS_OK != rnc_status) \
                        || (listener_handle == RNC_MSG_EVENT_LISTENER_H_ILLEGAL))
        {
            EPGE_DBG (("ERROR:: Failed to Register RNC_MSG_RegisterEventListener"));
        }
    }

    for (ser_idx = 0; ser_idx < VWSS_SP_MAX_CMAF_SERVICES; ser_idx++)
    {
        f_cmaf_service_id[ser_idx] = INVALID_CMAF_SERVICE_ID;
    }

    EPGE_EXIT_DBG(("ENGAPIMGWCLIENT_Init "));
}

STATUS MGWCLIENT_HandleDiscoveryOperation(void)
{
    STATUS status = ERROR;

    if (TRUE == MGWCheckPreconditionForDiscovery())
    {
        EPGE_DBG(("MGWCLIENT_HandleDiscoveryOperation StartMGWDiscovery "));
        status = MGWStartDiscovery();
    }
    else
    {
        EPGE_DBG(("MGWCLIENT_HandleDiscoveryOperation StopMGWDiscovery "));
        status = MGWStopDiscovery();
    }

    EPGE_DBG(("MGWCLIENT_HandleDiscoveryOperation status is [%x]", status));
    return status;

}
/* This canbe used latter So kept the code   */
STATUS MGWCLIENT_EventHandler(ULONG event, void *payload)
{
    STATUS status = ERROR;
    GATEWAY_STATUS_INFO *status_info = (GATEWAY_STATUS_INFO *)payload;

    EPGE_ENTRY_DBG(("MGWCLIENT_EventHandler"));
    EPGE_DBG(("MGWCLIENT_EventHandler event 0x%08x", event));

    switch(event)
    {
        case AP_EV_MISC_HTTP_ASYNC_RESP_CB:
            status = HandleResponse((MGWCLIENT_HTTP_ASYNC_RESPONSE *)payload);
            break;
       case AP_EV_MISC_GATEWAY_STATUS_EVENT:
        {
            if(status_info->status == GATEWAY_STATUS_AVAILABLE)
            {
                EPGE_DBG(("MGWCLIENT_EventHandler Gateway connected received"));
                MGWCLIENT_NotifyGatewayConnected();
            }
            else if(status_info->status == GATEWAY_STATUS_NOT_AVAILABLE)
            {
                EPGE_DBG(("MGWCLIENT_EventHandler Gateway disconnected received"));
                HandleGatewayDisconnectionStatus(status_info->status);
            }
        }
        break;

#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) \
    || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
       case AP_EV_MISC_MGW_DB_INFO_CHANGED:
       case AP_EV_MISC_MGW_TIME_CHANGED_CB:
       case AP_EV_MISC_IPC_SW_UPDATE_EVENT:
       case AP_EV_MISC_XMPP_CONNECTION_STATUS_CB:
       case AP_EV_MISC_MGW_SYSTEM_STATE_EVENT:
        {
            HandleRNCEvent((RNC_EVENT_NOTIFY_PAYLOAD *)payload);
        }
        break;
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT ||
        ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT */


#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
        case AP_EV_MISC_MGW_DB_INFO_HTTP_ASYNC_RESP_CB:
         {
             status = HandleDBInfoResponse((MGWCLIENT_HTTP_ASYNC_RESPONSE *)payload);
         }
         break;
#endif /*FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT*/

#ifdef ENABLE_IP_CLIENT_ONEWAY
        case AP_EV_MISC_START_ONE_WAY_DRM_AUTH_EVENT:
            MGWClientPerformAuthentication();
        break;
#endif

        default:
            break;
    }

    EPGE_EXIT_DBG(("status : %d", status));
    return status;
}

STATUS MGWCLIENT_GetMediaServerSettings(MEDIASERVER_SETTINGS *media_server_settings)
{
    STATUS status = ERROR;
#ifndef ENABLE_IP_CLIENT_ONEWAY
    UBYTE device_udn[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UDN_SIZE)];
#endif

    if((media_server_settings != NULL) &&
       (f_media_server_settings.device_type == MEDIAGATEWAY_SERVER) &&
       (f_media_server_settings.device_udn != NULL))
    {
        /*In Nvram, Drm device id is stored , But for tunning we need UDN
           So conversion is required */
#ifdef ENABLE_IP_CLIENT_ONEWAY
        CopyDefaultMediaserverSetting(media_server_settings, &f_media_server_settings);
        strcpy_s((char *)media_server_settings->device_udn,EPGE_NV_MAX_UDN_SIZE,(const char *)f_media_server_settings.device_uuid);
        status = OK;
#else
        status = MGWCLIENT_GetUDNFromDrmDeviceId(f_media_server_settings.device_udn, device_udn);
        if (status == OK)
        {
            CopyDefaultMediaserverSetting(media_server_settings, &f_media_server_settings);
            strcpy_s ((char *)media_server_settings->device_udn, EPGE_NV_MAX_UDN_SIZE, (const char *) device_udn);
        }
#endif
    }

    EPGE_DBG(("MGWCLIENT_GetMediaServerSettings: device udn %s return status[%d]", media_server_settings->device_udn, status));
    return status;
}

static BOOLEAN MGWCLIENT_IsDeviceAuthroized(NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    BOOLEAN is_authorized = FALSE;

    EPGE_IPC_MILESTONE_DBG(("IPCMSLS Discovery START 0-2 MGWCLIENT_IsDeviceAuthroized"));

    if (NAV_DEVICE_AUTH_STATUS_AUTHORISED == partial_dev_info->auth_status)
    {
        f_discovered_device_number = partial_dev_info->device_number;
        is_authorized = TRUE;
    }
    else
    {
        EPGE_ERROR_DBG(("MGWCLIENT_IsDeviceAuthroized Device Not authroized status [%d]",
            partial_dev_info->auth_status));
    }

    EPGE_DBG(("MGWCLIENT_IsDeviceAuthroized  return [%d]", is_authorized));
    return is_authorized;
}

static STATUS MGWCLIENT_GetUDNFromDrmDeviceId(UBYTE *drm_device_id, UBYTE *device_udn)
{
    STATUS status = ERROR;
    USHORT device_idx;
    ULONG device_cnt = 0;
    int str_operation_ret_status = EOK;
    NAV_PARTIAL_DEVICE_INFO* partial_dev_info = NULL;

    if (OK == (status = ENGAPIDLNAGetDeviceListSize(f_discovery_handle, &device_cnt)))
    {
        EPGE_DBG(("total MGW devices discovered in network [%d]\n", device_cnt));

        partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        for (device_idx = 0; (device_idx < device_cnt) &&
            (device_idx < MAX_MGW_DEVICE_DISCOVERED_SUPPORTED); device_idx++)
        {
            if (OK == ENGAPIDLNAGetPartialDeviceInfoAtIndex(f_discovery_handle,
                    device_idx, partial_dev_info))
            {
                if(ERR_IS_OK(strcmp_s((char*)partial_dev_info->drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN,
                (const char *) drm_device_id, &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    strcpy_s ((char *)device_udn, EPGE_NV_MAX_UDN_SIZE,
                        (const char *) partial_dev_info->udn);
                    status = OK;
                    break;
                }
            }
        }
        if(partial_dev_info != NULL)
        {
             APIFree(partial_dev_info);
             partial_dev_info = NULL;
        }
    }

    EPGE_DBG(("MGWCLIENT_GetUDNFromDrmDeviceId: drm_device_id [%s] device_udn [%s] status[%d]",
        drm_device_id,device_udn, status));
    return status;
}

static STATUS MGWCLIENT_Connect(_in_ MEDIASERVER_SETTINGS *media_server_settings)
{
    STATUS status = ERROR;
#ifndef ENABLE_IP_CLIENT_ONEWAY
    UBYTE device_udn[SAFE_ARRAY_SIZE(EPGE_NV_MAX_UDN_SIZE)];
#endif

    if((media_server_settings->device_type == MEDIAGATEWAY_SERVER) &&
       (media_server_settings->device_udn != NULL))
    {
#ifdef ENABLE_IP_CLIENT_ONEWAY
        if((status = APIConnectToGateway(media_server_settings->device_uuid, GatewayStatusListenerClbk)) == OK)
        {
            CopyDefaultMediaserverSetting(&f_media_server_settings,media_server_settings);
        }
#else
      status = MGWCLIENT_GetUDNFromDrmDeviceId(media_server_settings->device_udn , device_udn);
      if (status == OK)
      {
            status = APIConnectToGateway(device_udn, GatewayStatusListenerClbk);
            if (status == OK)
            {
                CopyDefaultMediaserverSetting(&f_media_server_settings,media_server_settings);
            }
       }
#endif
    }
    EPGE_DBG(("MGWCLIENT_Connect status  [0%d] ", status));
    return status;
}

static STATUS MGWCLIENT_NewDeviceFound(NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS media_server_settings = {0};

    status = ENGAPIStorageGetMediaServerSettings(&media_server_settings);

    EPGE_DBG(("MGWCLIENT_NewDeviceFound : new dev info [drm_device_id %s device_udn/uuid %s auth_status %d]",
                partial_dev_info->drm_device_id, partial_dev_info->udn, partial_dev_info->auth_status));

    EPGE_DBG(("MGWCLIENT_NewDeviceFound : stored dev info [drm_device_id %s device_udn/uuid %s friendly_name %s]",
                media_server_settings.device_udn, media_server_settings.device_uuid, media_server_settings.friendly_name));

    f_mgw_client_state |= MGWCLIENT_STATE_GW_DISCOVERED_MASK;
    if (OK == status)
    {
#ifdef ENABLE_IP_CLIENT_ONEWAY
        /*In case of one way DRM activation - compare UDN/UUID in place of DRM device ID*/
        if (TRUE == IsSetupdoneAndDeviceStoredAsSame(partial_dev_info->udn,media_server_settings.device_uuid))
#else
        if (TRUE == IsSetupdoneAndDeviceStoredAsSame(partial_dev_info->drm_device_id,
            media_server_settings.device_udn))
#endif
        {
#ifdef ENABLE_IP_CLIENT_ONEWAY
            CopyDefaultMediaserverSetting(&f_media_server_settings,&media_server_settings);
            MGWCLIENTCheckAndConnectToMGW(partial_dev_info);
            /*For one way DRM update time so that it can set time and MGW IP to DRM*/
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
            MGWClientGetTimeFromGw(partial_dev_info->dev_ip_address, partial_dev_info->device_number);
#endif
#else
            if (TRUE == MGWCLIENT_IsDeviceAuthroized(partial_dev_info))
            {
                status = MGWCLIENT_Connect(&media_server_settings);
            }
#endif
        }
    }

    EPGE_DBG(("MGWCLIENT_NewDeviceFound exit status  %d", status));
    return status;
}
/* Function to start MGW discovery other than Java applications */
static STATUS MGWStartDiscovery(void)
{
    STATUS status = ERROR;
    ENG_DLNA_DISCOVERY_FAILURE_REASON reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN;

    EPGE_ENTRY_DBG(("MGWStartDiscovery"));

    /* If search is already started no need to trigger the search session again */
    if (FALSE == IS_MGW_DISCOVERY_STARTED)
    {
        if (OK == (status = ENGAPIDLNAStartDeviceDiscovery(DLNA_DISCOVER_DMS,
                                        DLNA_DEV_DISCOVERY_FILTER_MASK_MEDIAGATEWAY,
                                        &f_discovery_handle, &reason)))
        {
            EPGE_IPC_MILESTONE_DBG(("IPCMSLS Discovery START 0-0 MGWStartDiscovery"));
            EPGE_DBG(("MGWStartDiscovery MGW device Search is started with session_handle [0x%08X]",
                f_discovery_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("MGWStartDiscovery Start of MGW device Search is failed with status %d", status));
            f_discovery_handle = NAV_INVALID_HANDLE;
        }
    }
    else
    {
        EPGE_DBG(("MGWStartDiscovery Search is already started "));
        status = OK;
    }

    EPGE_EXIT_DBG(("status : %d", status));
    return status;
}

static STATUS MGWStopDiscovery(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("MGWStopDiscovery"));

    if (TRUE == IS_MGW_DISCOVERY_STARTED)
    {
        if (OK == (status = ENGAPIDLNAStopDeviceDiscovery(f_discovery_handle)))
        {
            EPGE_DBG(("MGWStopDiscovery MGW device is stoped with session_handle [0x%08X]",f_discovery_handle));

            f_discovery_handle = NAV_INVALID_HANDLE;
            f_discovered_device_number = MGW_INVALID_DEVICE_ID;
            f_registered_device_number = MGW_INVALID_DEVICE_ID;
        }
        else
        {
            EPGE_ERROR_DBG(("MGWStopDiscovery Stop of MGW device Search is failed"
                " with status %d", status));
        }
    }
    else
    {
        EPGE_DBG(("MGWStopDiscovery No discovery session is running  "));
        status = OK;
    }

    EPGE_EXIT_DBG(("MGWStopDiscovery return status : %d", status));
    return status;
}

static STATUS GatewayStatusListenerClbk(const UBYTE* device_udn,
                                                GATEWAY_STATUS_INFO *info)
{
    STATUS status = ERROR;
    GATEWAY_STATUS_INFO status_info = {0};

    EPGE_DBG(("GatewayStatusListenerClbk: data_payload: [%x],", info));

    if((device_udn != NULL) & (info != NULL))
    {
        status_info = *info;

        EPGE_DBG(("GatewayStatusListenerClbk: posting AP_EV_MISC_GATEWAY_STATUS_EVENT"));

        status = APISendSelfEvent(AP_EV_MISC_GATEWAY_STATUS_EVENT, &status_info,
                            sizeof(GATEWAY_STATUS_INFO));
        EPGE_DBG(("GatewayStatusListenerClbk: APISendSelfEvent:status[%d]",status));
        if(status != OK)
        {
            EPGE_ERROR_DBG(("GatewayStatusListenerClbk: APISendSelfEvent:Failed"));
        }
    }
    return OK;
}

static void MGWDiscoveryMonitoringHandler(ULONG session_handle,
    NAV_DEVICE_NOTIFY_TYPE device_update, NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    EPGE_ENTRY_DBG(("MGWDiscoveryMonitoringHandler"));

    EPGE_DBG(("Received device_update = %d session_handle %d ", device_update, session_handle));

    /* Checking whether this discovery session is triggred by this client */
    if (session_handle == f_discovery_handle)
    {
        switch(device_update)
        {
            case NAV_DEV_DISCOVERY_FAILED:
               EPGE_DBG(("NAV_DEV_DISCOVERY_FAILED"));
                break;

            case NAV_DEV_ADDED_COMPATIBLE:
                EPGE_DBG(("NAV_DEV_ADDED_COMPATIBLE notification reached with config_url %s",
                    partial_dev_info->config_url));
                EPGE_IPC_MILESTONE_DBG(("IPCMSLS Discovery START 0-1 MGWDiscoveryMonitoringHandler"));
                /* Checking the device number to avoid registering the same device */
                if (f_discovered_device_number == partial_dev_info->device_number)
                {
                    EPGE_DBG(("Device already added "));
                }
                else
                {
                    MGWCLIENT_NewDeviceFound(partial_dev_info);
                }
                break;

            /* Needs to deregister the services of the device which is removed */
            case NAV_DEV_REMOVED:
                EPGE_DBG(("NAV_DEV_REMOVED "));
                break;

            case NAV_DEV_DISCOVERY_STOPPED:
                EPGE_DBG(("NAV_DEV_REMOVED "));
                break;
            default:
                EPGE_DBG(("Unhandled discovery status [%d]", device_update));
                break;
        }
    }
    EPGE_EXIT_DBG(("OK"));
    return;
}

static void MGWDeviceUPNPMGRStatusHandler(ULONG upnp_mgr_status)
{
    EPGE_ENTRY_DBG(("MGWDeviceUPNPMGRStatusHandler"));

    EPGE_DBG((" upnp_mgr_status [0x%d] f_upnp_mgr_status [%d]", upnp_mgr_status, f_upnp_mgr_status));

    if (f_upnp_mgr_status != upnp_mgr_status)
    {
        f_upnp_mgr_status = upnp_mgr_status;
        MGWCLIENT_HandleDiscoveryOperation();
    }
}

static BOOLEAN MGWCheckPreconditionForDiscovery(void)
{
    STATUS status = ERROR;
    DISCOVERY_DEPENDECY_MASK disc_dep_mask = DISC_DEP_NO_SRV_READY;
    ULONG ip_connection_state = COMM_LINK_ERROR;
    VGDRM_ACTIVE_SERVICE active_services = 0;
    BOOLEAN discovery_to_be_started = FALSE;

    ENGAPIUPNPClientGetUPNPStatus((ULONG *)&f_upnp_mgr_status);
    if (f_upnp_mgr_status == UPNP_STATUS_RUNNING)
    {
        disc_dep_mask |= DISC_DEP_UNPNP_SERVICE_READY;
    }

    /* Check for ethernet connectivity and card pairing. */
    status = ENGAPIGetIPConnectionState(RETURN_PATH_ETHERNET, 0, &ip_connection_state);
    EPGE_DBG(("MGWCheckPreconditionForDiscovery: ip_connection_state %d status: %d",
        ip_connection_state, status));

    if ((status == OK) && (ip_connection_state == COMM_LINK_CONNECTED))
    {
        disc_dep_mask |= DISC_DEP_HTTP_READY;
    }

    status = ENGAPIVideoguardGetDRMActiveServices(&active_services);
    EPGE_DBG(("MGWCheckPreconditionForDiscovery: active_services %d status: %d f_upnp_mgr_status %d",
        active_services, status,f_upnp_mgr_status));
    if ((status == OK) && (active_services & (VGDRM_ACTIVE_SERVICE_HN_SAC | VGDRM_ACTIVE_SERVICE_HEADEND_SAC)))
    {
        disc_dep_mask |= DISC_DEP_DRM_SERVICE_READY;
    }

    if ((disc_dep_mask & DISC_DEP_UNPNP_SERVICE_READY) == DISC_DEP_UNPNP_SERVICE_READY)
    {
        discovery_to_be_started = TRUE;
    }

    EPGE_DBG(("MGWCheckPreconditionForDiscovery: should be started [%s] mask [%x]",
        (discovery_to_be_started == TRUE)?"TRUE":"FALSE", disc_dep_mask));
    return discovery_to_be_started;
}

static void PrintMGWGatewaydeviceInfo(_in_ MGW_DEVICE_INFO *mgw_device_info)
{

    EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~PrintMGWGatewaydeviceInfo~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));

    EPGE_DBG(("device friendly name [%s]", mgw_device_info->friendly_name));
    EPGE_DBG(("device udn [%s]", mgw_device_info->device_udn));
    EPGE_DBG(("device drm device id [%s]", mgw_device_info->drm_device_id));
    EPGE_DBG(("device auth status [%d]", mgw_device_info->auth_status));

    EPGE_DBG(("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"));

}

static void CopyMgwDeviceforFromPartialInfo(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info,
            _out_ MGW_DEVICE_INFO *mgw_device_info)

                {
    strcpy_s ((char *)mgw_device_info->friendly_name, MAX_MGW_DEVICE_STR_LEN,
                (const char *) partial_dev_info->friendly_name);

    strcpy_s ((char *)mgw_device_info->device_udn, MAX_MGW_DEVICE_UDN_LEN,
                (const char *) partial_dev_info->udn);

    strcpy_s ((char *)mgw_device_info->drm_device_id, MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN,
                (const char *) partial_dev_info->drm_device_id);

    mgw_device_info->auth_status = \
        (partial_dev_info->auth_status == NAV_DEVICE_AUTH_STATUS_AUTHORISED)? TRUE: FALSE;
}

static void CopyDefaultMediaserverSetting(_out_ MEDIASERVER_SETTINGS *desc_media_server_settings,
                                          _in_ MEDIASERVER_SETTINGS *src_media_server_settings)
{
    desc_media_server_settings->device_type = src_media_server_settings->device_type;

    strcpy_s ((char *)desc_media_server_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE,
                (const char *) src_media_server_settings->friendly_name);

    strcpy_s ((char *)desc_media_server_settings->device_udn, EPGE_NV_MAX_UDN_SIZE,
                (const char *) src_media_server_settings->device_udn);

    strcpy_s ((char *)desc_media_server_settings->device_uuid, EPGE_NV_MAX_UUID_SIZE,
                (const char *) src_media_server_settings->device_uuid);
}

static BOOLEAN IsSetupdoneAndDeviceStoredAsSame(_in_ UBYTE *device_id,
                                                _in_ UBYTE *stored_device_id)
{
    BOOLEAN is_setup_done = FALSE;
    BOOLEAN is_same = FALSE;
    int str_operation_ret_status = EOK;

    if ((OK == STORAGE_IsBoxSetupDone(&is_setup_done)) && (is_setup_done == TRUE))
    {
#ifdef ENABLE_IP_CLIENT_ONEWAY
        /*In case of one way DRM activation - compare UDN/UUID in place of DRM device ID*/
        if (ERR_IS_OK(strcmp_s((char*)stored_device_id, EPGE_NV_MAX_UUID_SIZE,
           (const char *) device_id, &str_operation_ret_status)) && (!str_operation_ret_status))
#else
        if (ERR_IS_OK(strcmp_s((char*)stored_device_id, EPGE_NV_MAX_UDN_SIZE,
           (const char *) device_id, &str_operation_ret_status)) && (!str_operation_ret_status))
#endif
        {
            is_same = TRUE;
        }
    }
    else
    {
        EPGE_DBG(("IsSetupdoneAndDeviceStoredAsSame nvram read failed is_setup_done %d", is_setup_done));
    }

    EPGE_DBG(("IsSetupdoneAndDeviceStoredAsSame is_same [%s]",
        (is_same == TRUE)? "TRUE":"FALSE"));
    return is_same;
}

/*******Below code will temporary and ;latter will be deleted ********************************/

void MGWCLIENT_NotifyGatewayConnected(void)
{
    STATUS status = ERROR;
    NAV_PARTIAL_DEVICE_INFO* partial_dev_info = NULL;
    MGWCLIENT_TMS_NOTIFICATION notification = {0};
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
    char url[MGWCLIENT_SERVICE_URL_MAX_LEN]={0};
    VWSC_SERVER_t   *server = NULL;
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

    EPGE_DBG(("MGWCLIENT_NotifyGatewayConnected"));

    if (f_media_server_settings.device_udn != NULL)
    {

        partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(partial_dev_info != NULL)
        {
#ifdef ENABLE_IP_CLIENT_ONEWAY
            /*In case of one way DRM activation use UDN/UUID to get partial device info*/
            status = ENGAPIDLNAGetPartialDeviceInfoFromUDN( f_discovery_handle,
                                                            f_media_server_settings.device_uuid,
                                                            partial_dev_info);
#else
            status =  ENGAPIDLNAGetPartialDeviceInfoFromDrmDeviceId(f_media_server_settings.device_udn,
                                                                    partial_dev_info);
#endif
            if (status == OK)
            {
                f_mgw_client_state |= MGWCLIENT_STATE_GW_CONNECTED_MASK;
                /* Notify CONNECTED notification to QML */
                notification.notification.gw_status = GATEWAY_STATUS_AVAILABLE;
                notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_GW_STATUS;
                NotifyTMS(notification);

                f_discovered_device_number = partial_dev_info->device_number;

                EPGE_DBG(("MGWCLIENT_NotifyGatewayConnected HTTPCLIENT_SendAsyncRequest Gateway IP[%s]", partial_dev_info->dev_ip_address));
                if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)partial_dev_info->config_url,
                                                MGWCLIENT_HttpAsyncNotificationCB,
                                                MGWCLIENT_HttpWriteCB,
                                                MGWCLIENT_HttpHeaderCB,
                                                APPENG_HTTP_REQUEST_METHOD_GET,
                                                partial_dev_info->device_number,
                                                NULL, 0U, NULL))
                {
                    EPGE_ERROR_DBG(("Sending http request failed"));
                }

                /* Update all the related components with the IP address */
                UpdateMgwIPAddress(partial_dev_info->dev_ip_address);

#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
                server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);

                snprintf((char*)url, MGWCLIENT_SERVICE_URL_MAX_LEN, "%s://%s:%u/%s/%s/%s"
                                , server->scheme
                                , partial_dev_info->dev_ip_address
                                , server->portnum
                                , MW_REQUEST_API_STARTS_WITH
                                , MW_REQUEST_API_CLIENT
                                , MW_REQUEST_API_TIME);

                EPGE_DBG (("HTTPCLIENT_SendAsyncRequest URL <%s>", url));
                if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                                HttpAsyncNotificationCBForDateAndTime,
                                                HttpWriteCBForDateAndTime,
                                                HttpHeaderCBForDateAndTime,
                                                APPENG_HTTP_REQUEST_METHOD_GET,
                                                partial_dev_info->device_number,
                                                NULL, 0U, NULL))
                {
                    EPGE_ERROR_DBG(("Sending http request failed for time fetch"));
                }
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
            MGWCLIENTFetchSwVersionUpdateFromGW(partial_dev_info);
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
                memcpy_s((void *)f_dev_ip_address, NAV_MAX_IP_LEN, partial_dev_info->dev_ip_address,
                        NAV_MAX_IP_LEN);
                DeleteAllCurrentDBList();

                /*fetching the fresh DB info list from GW*/
                FetchDBInfo(FALSE);

#ifdef ENABLE_IP_CLIENT_ONEWAY
                /*Make the flag TRUE so that if DB not acquired first time retry after sometime*/
                f_fetch_db_retry_timer.is_timer_required = TRUE;
#endif  /*ENABLE_IP_CLIENT_ONEWAY*/

#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
            }
            APIFree(partial_dev_info);
            partial_dev_info = NULL;
        }
    }
}

/*******************************************************************************
 *  Function Name : MGWCLIENT_HttpWriteCB
 *  Description   : Callback called by the HTTP library to store response data
 *                  received from MGW server
 *
 *  Parameters    : [in] buffer => Buffer containing the response
 *                  [in] size => Size(in bytes) of each item in buffer
 *                  [in] nitems => Number of items in the buffer.
 *                  [in] outstream => User argument passed while making the request
 *
 *  Changes       :
 *  Returns       : The number of bytes from the buffer which is processed
 ******************************************************************************/
static size_t MGWCLIENT_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t bytes = 0;
    size_t realloc_size = 0U;

    EPGE_ENTRY_DBG(("MGWCLIENT_HttpWriteCB"));

    bytes = (size * nitems);
    EPGE_DBG(("Received http response bytes [%ld]", realloc_size));

    if ((bytes > 0)&&(buffer != NULL))
    {
        if (NULL != f_http_response_buffer)
        {
            realloc_size = f_http_response_buffer_len + bytes;
            /* Reallocating the buffer if response data comes chunk by chunk */
            f_http_response_buffer = APIRealloc(f_http_response_buffer, realloc_size);
        }
        else
        {
            /* Considers the first chunk of http response */
            f_http_response_buffer = APIMalloc(bytes);
        }

        if (f_http_response_buffer != NULL)
            {
            /* Copy the chunk received newly from the 'buffer' */
            memcpy((f_http_response_buffer + f_http_response_buffer_len),
                    buffer, bytes);
            f_http_response_buffer_len += bytes;
        }
        else
        {
            bytes = 0;
            EPGE_ERROR_DBG(("HTTP Response buffer memory allocation failed, size:%u",bytes));
        }
    }

    EPGE_EXIT_DBG(("bytes %d",bytes));
    return bytes;
}

/*******************************************************************************
 *  Function Name : MGWCLIENT_HttpHeaderCB
 *  Description   : Callback called by the HTTP library to store header data
 *                  received from MGW server
 *
 *  Parameters    : [in] buffer => Buffer containing the response
 *                  [in] size => Size(in bytes) of each item in buffer
 *                  [in] nitems => Number of items in the buffer.
 *                  [in] outstream => User argument passed while making the request
 *
 *  Changes       :
 *  Returns       : The number of bytes from the buffer which is processed
 ******************************************************************************/
static size_t MGWCLIENT_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    /* The processed bytes should be returned to HTTP client to get further response */
    return (size * nitems);
}

/*******************************************************************************
 *  Function Name : MGWCLIENT_HttpAsyncNotificationCB
 *  Description   : Called by HTTP library on completion of a request processing.
 *                  Invocation of this callback indicates that the complete response/HTTP error
 *                  for a request is received.
 *
 *  Parameters    : [in] sessionHandle => HTTP Session handle
 *                  [in] event => HTTP status event
 *                  [in] status =>
 *                  [in] userData => user data passed while making the request
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void MGWCLIENT_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *userData)
{
    MGWCLIENT_HTTP_ASYNC_RESPONSE *async_response = NULL;

    EPGE_ENTRY_DBG(("MGWCLIENT_HttpAsyncNotificationCB"));

    async_response = (MGWCLIENT_HTTP_ASYNC_RESPONSE *)APIMalloc(sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE));
    if (async_response != NULL)
    {
        async_response->http_session_hdl = sessionHandle;
        async_response->event = event;
        async_response->status = status;
        async_response->user_data = (ULONG)userData;

        if (OK != APISendSelfEvent(AP_EV_MISC_HTTP_ASYNC_RESP_CB,
                    async_response, sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE)))
        {
            EPGE_ERROR_DBG(("Error in posting event to MGWCLIENT task"));
        }

        APIFree(async_response);
        async_response = NULL;
    }

    EPGE_EXIT_DBG(("Exit"));
    return;
}

/*******************************************************************************
 *  Function Name : ParseAndUpdateErrorResponseInfo
 *  Description   : This function updates error response information using
 *                  HTTP JSON error response.
 *
 *  Parameters    : [in/out]response => Response info structure reference
 *                  [in]body_buffer => Response body buffer
 *  Changes       :
 *  Returns       : STATUS_OK => Error Response is udpated
 *                  STATUS_NOT_OK =>Error Response is not udpated
 ******************************************************************************/
static STATUS ParseJsonResponseInfo(ENG_MGW_SERVICE_LIST *service_list,
    uint8_t *body_buffer)
{
    STATUS         status = ERROR;
    SYSTEMUTIL_JSON_Item    root_obj = NULL;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    const char *service_name = NULL;
    const char *func_name = NULL;
    const char *service_url = NULL;
    const char *func_url = NULL;
    uint32_t arr_size = 0;
    uint16_t arr_idx = 0;
    uint16_t ser_idx = 0;
    ENG_MGW_SERVICE_DETAILS *service_details = NULL;

    EPGE_ENTRY_DBG(("ParseJsonResponseInfo"));

    do {
        if (NULL == service_list)
        {
            EPGE_ERROR_DBG(("NULL argumenet"));
            break;
        }

        /* Parsing the MGW JSON response data */
        /* Response would be => '[{"server" : "cmdc", "uri" : "http://xx.xx.xx.xx:yyyy/dctap", "timeout" : 60}]*/
        root_obj = SYSTEMUTIL_JSON_Parse((const char *)body_buffer, APPENGINE_GetSysUtilContext());
        if (NULL == root_obj)
        {
            EPGE_ERROR_DBG(("Got NULL Service Root object !"));
            break;
        }
        EPGE_DBG(("Got Service Root object !"));
        get_type = SYSTEMUTIL_JSON_Item_GetType(root_obj);

        if (get_type != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            EPGE_ERROR_DBG(("Got ARRAY Service Root object !"));
            break;
        }

        status = OK;
        arr_size = SYSTEMUTIL_JSON_Array_GetSize(root_obj);

        EPGE_DBG(("Number of services exposed from server : %d", arr_size));
        if (arr_size < 0)
        {
            EPGE_ERROR_DBG(("Got EMPTY Service Array object !"));
            break;
        }

        service_details = (ENG_MGW_SERVICE_DETAILS *)APIMalloc(arr_size * sizeof(ENG_MGW_SERVICE_DETAILS));

        if (NULL == service_details)
        {
            EPGE_ERROR_DBG(("Memory allocation failed !!!!!!!!"));
            break;
        }
        else
        {
            memset_s(service_details, arr_size * sizeof(ENG_MGW_SERVICE_DETAILS), 0x0, arr_size * sizeof(ENG_MGW_SERVICE_DETAILS));
        }

        for(arr_idx = 0; arr_idx < arr_size; arr_idx++)
        {
            if (NULL == (array_obj = SYSTEMUTIL_JSON_Array_GetItem(root_obj,
                                        arr_idx)))
            {
                EPGE_ERROR_DBG(("!!!!!!SYSTEMUTIL_JSON_Array_GetItem() returns NULL object!!!!!!!"));
                continue;
            }
            service_name = NULL;
            func_name = NULL;

            if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(array_obj, MGW_JSON_RESPONSE_FIELD_SERVER)))
            {
                service_name = SYSTEMUTIL_JSON_Item_GetString(json_obj);
                /* Checking the dctap service name */
                if ((NULL != service_name) && (0 == strcmp (service_name, MGW_JSON_RESPONSE_DCTAP_SERVER_NAME)))
                {
                    EPGE_DBG(("Got ctap service info "));
                    json_obj = SYSTEMUTIL_JSON_Object_GetItem(array_obj, MGW_JSON_RESPONSE_FIELD_URI);
                    if (NULL != json_obj)
                    {
                        service_url = SYSTEMUTIL_JSON_Item_GetString(json_obj);
                        memcpy(service_details[ser_idx++].url, service_url, strlen(service_url));
                        EPGE_DBG(("CTAP server url %s \n", service_url));
                    }
                }
                EPGE_DBG((" server name %s ", service_name));
            }
            else if (NULL != (json_obj = SYSTEMUTIL_JSON_Object_GetItem(array_obj, MGW_JSON_RESPONSE_FIELD_FUNC)))
            {
                func_name = SYSTEMUTIL_JSON_Item_GetString(json_obj);
                EPGE_DBG((" function name %s ", func_name));
                if ((NULL != func_name) && (0 == strcmp (func_name, MGW_JSON_RESPONSE_PLANNER_FUNC_NAME)))
                {
                    EPGE_DBG(("Got planner function info "));
                    json_obj = SYSTEMUTIL_JSON_Object_GetItem(array_obj, MGW_JSON_RESPONSE_FIELD_URI);
                    if (NULL != json_obj)
                    {
                        func_url = SYSTEMUTIL_JSON_Item_GetString(json_obj);
                        memcpy(service_details[ser_idx++].url, func_url, strlen(func_url));
                        EPGE_DBG(("PLANNER func url %s \n", func_url));
                    }
                }
            }
        }
        service_list->service_list = service_details;
        service_list->num_of_services = ser_idx;
    } while(0);

    if (root_obj != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(root_obj);
    }

    EPGE_EXIT_DBG(("status %d ", status));
    return status;
}

static STATUS RegisterMGWServices(ENG_MGW_SERVICE_LIST *service_list)
{
    SP_REGISTER_SERVICE_PARAMS *register_params = NULL;
    ULONG port_no = 0U;
    char* parse_buf_start = NULL;
    char* parse_buf_end = NULL;
    UBYTE ser_idx = 0;

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    EPGE_ENTRY_DBG(("RegisterMGWServices"));

    register_params = APIMalloc(sizeof(SP_REGISTER_SERVICE_PARAMS));

    for (ser_idx = 0; ser_idx < VWSS_SP_MAX_CMAF_SERVICES; ser_idx++)
    {
        if(f_cmaf_service_id[ser_idx] != INVALID_CMAF_SERVICE_ID)
        {
            status = VWSS_SP_CMAF_SERVICES_DeregisterService(f_cmaf_service_id[ser_idx]);
            EPGE_DBG(("VWSS_SP_CMAF_SERVICES_DeregisterService vws status [0x%08x] f_cmaf_service_id [%d]",
            status, f_cmaf_service_id[ser_idx]));
            f_cmaf_service_id[ser_idx] = INVALID_CMAF_SERVICE_ID;
        }
    }

    if (NULL != register_params)
    {
        for (ser_idx = 0; ser_idx < service_list->num_of_services; ser_idx++)
        {
            memset(register_params, 0x0, (sizeof(SP_REGISTER_SERVICE_PARAMS)));

            /* the uri Ex: 'http://192.169.0.1:8000/ctap' */
            EPGE_DBG(("url [%s]", service_list->service_list[ser_idx].url));

            parse_buf_start = strchr((const char *)service_list->service_list[ser_idx].url,':');
            parse_buf_start += strlen("://");

            parse_buf_end = strchr((const char *)parse_buf_start, ':'); /*there's port in uri*/

            if (NULL == parse_buf_end)
            {
                parse_buf_end = strchr((const char *)parse_buf_start, '/'); /*no port in uri*/
            }
            else
            {
                /* Fetching port number */
                sscanf(parse_buf_end + 1, "%4u", (unsigned int *)&port_no);
            }
            register_params->port = port_no;
            /* Copying ip addresss '192.169.0.1' */
            strncpy((char *)register_params->ipAddress, parse_buf_start,(parse_buf_end - parse_buf_start));

            /* Finding service name */
            parse_buf_start = strchr(parse_buf_start, '/');
            parse_buf_start += 1;
            /* Copying service name ex: 'ctap' */
            strncpy((char *)register_params->service, parse_buf_start, strlen(parse_buf_start));
            strcpy((char *)register_params->type, "ipv4");

            EPGE_DBG(("ip_address[%s] port[%d] service name[%s]",
                register_params->ipAddress,
                register_params->port,
                register_params->service));

            status = VWSS_SP_CMAF_SERVICES_RegisterService(register_params, &(f_cmaf_service_id[ser_idx]));
            EPGE_DBG(("VWSS_SP_CMAF_SERVICES_RegisterService vws status [0x%08x] f_cmaf_service_id [%d]",
                status, f_cmaf_service_id[ser_idx]));
        }
    }
    APIFree(register_params);

    return ((status == VWSS_API_STATUS_OK) ? OK : ERROR);
}

static STATUS HandleResponse(MGWCLIENT_HTTP_ASYNC_RESPONSE *async_resp)
{
    STATUS status = ERROR;
    ENG_MGW_SERVICE_LIST service_list = {0};

    EPGE_ENTRY_DBG(("HandleResponse"));
    do
    {
        if (NULL == async_resp)
        {
            EPGE_ERROR_DBG(("payload is NULL !!!"));
            break;
        }

        EPGE_DBG(("HandleResponse http async event %d", async_resp->event));

        if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == async_resp->event)
        {
            if (NULL == f_http_response_buffer)
            {
                EPGE_ERROR_DBG((" Response buffer is NULL/No valid payload in Http response "));
            }
            /* Checking the services of that particular device is already registered as endpoints */
            else if (f_registered_device_number == async_resp->user_data)
            {
                /* Needs to check: if any updates in device configuration then deregister previous endpoints
                 * and register new services as new endpoints
                 */
                EPGE_DBG(("Configuration details already registered with App services for device number[%d]",
                    f_registered_device_number));
            }
            else if (OK != (status = ParseJsonResponseInfo(&service_list, f_http_response_buffer)))
            {
                EPGE_ERROR_DBG((" Json parsing ERROR staus %d ", status));
            }
            else if (OK != (status = RegisterMGWServices(&service_list)))
            {
                EPGE_ERROR_DBG((" registering MGW service failed status %d ", status));
            }
            else
            {
                /* Remembering the device number which gets registered as endpoint.
                 *
                 * As of now caching only one device number and it has to be enhanced if usecase
                 * comes where IP client can discover more than one MGW device in home n/w.
                 */
                f_registered_device_number = async_resp->user_data;
                EPGE_DBG(("Configuration details registered with App services for device number[%d]",
                    f_registered_device_number));
            }
        }
        else
        {
            /* If getting response data from MGW server fails, retry is not done again here.
             * Because MGW device monitoring will be continued in Navigator and expecting
             * callback saying MGW device back.
             */
            EPGE_ERROR_DBG(("Interruption in downloading the response %d", async_resp->event));
        }

        /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
        if (NULL != async_resp->http_session_hdl)
        {
            HTTP_API_SessionDestroy(async_resp->http_session_hdl);
        }

    } while(FALSE);

    if (NULL != service_list.service_list)
    {
        APIFree(service_list.service_list);
        service_list.service_list = NULL;
    }

    if ((f_http_response_buffer != NULL) &&
        (async_resp->user_data == f_registered_device_number))
    {
        APIFree(f_http_response_buffer);
        f_http_response_buffer = NULL;
        f_http_response_buffer_len = 0;
    }

    EPGE_EXIT_DBG(("status %d ", status));
    return status;
}

static void NotifyTMS(MGWCLIENT_TMS_NOTIFICATION notification)
{
    MGW_DEVICE_INFO device_info;

#ifndef ENABLE_IP_CLIENT_ONEWAY
    /* Below delay should be removed once queue mechanism is implemented for QT to receive notifications */
    EPGE_DBG(("NotifyTMS : sleeping for some seconds then calling AppengTMSMgwConnectCallback \n"));
    sleep(3);
#endif

    switch(notification.notification_type)
    {
        case MGWCLIENT_TMS_NOTIFICATION_GW_STATUS :
            strcpy_s ((char *)device_info.friendly_name, MAX_MGW_DEVICE_STR_LEN,
                        (const char *) f_media_server_settings.friendly_name);

            /* In f_media_server_settings, drm_device_id is stored in device_udn */
            strcpy_s ((char *)device_info.drm_device_id, MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN,
                        (const char *) f_media_server_settings.device_udn);

            EPGE_DBG(("NotifyTMS : Gateway status notification callback with GW state %d GW name[%s] GW drm_id[%s] \n",
                        notification.notification.gw_status,
                        device_info.friendly_name,
                        device_info.drm_device_id));

            f_tms_mgw_connect_callback (notification.notification.gw_status, &device_info);
            break;

        case MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS :
            EPGE_DBG(("NotifyTMS : client authentication status notification callback for %d \n",
                        notification.notification.auth_status.notification_type));

            if(f_tms_mgw_client_authentication_status_callback != NULL)
            {
               f_tms_mgw_client_authentication_status_callback(notification.notification.auth_status);
            }
            break;

        case MGWCLIENT_TMS_NOTIFICATION_SERV_DB_UPDATE :
            EPGE_DBG(("NotifyTMS : Gateway serv db update notification callback with source %d status %d table_mask %d \n",
                        notification.notification.service_db_update_status.source,
                        notification.notification.service_db_update_status.status,
                        notification.notification.service_db_update_status.table_mask));

            f_tms_servicedb_update_callback(notification.notification.service_db_update_status.source,
                                            notification.notification.service_db_update_status.status,
                                            notification.notification.service_db_update_status.table_mask);
            break;

        default :
            break;
    }

    return ;
}


#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static size_t HTTPCurlWriteData(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    size_t written = fwrite(ptr, size, nmemb, stream);
    return written;
}

static STATUS HTTPCurlDownload(char *db_name, char *db_path)
{
    STATUS status = OK;
    CURL *curl;
    FILE *fp;
    CURLcode res;
    char url[MGWCLIENT_SERVICE_URL_MAX_LEN]={0};
    char out_filename[FILENAME_MAX] = {0};
    char buffer[FILENAME_MAX] = {0};
    int str_op_status = EOK;

    if ((db_name == NULL) || (db_path == NULL))
    {
        EPGE_ERROR_DBG(("Input params is/are NULL"));
        return ERROR;
    }

    curl = curl_easy_init();
    if (curl)
    {
        snprintf((char*)buffer, FILENAME_MAX, "%s.db", DP_SERVICE_DB_NAME);
        if ((ERR_IS_OK(strcmp_s((char*)db_name, FILENAME_MAX,
           buffer, &str_op_status)) && (!str_op_status)))
        {
            snprintf((char*)out_filename, FILENAME_MAX, "%s%snew_%s", MGW_TEMP_STORAGE_PATH, db_path, db_name);
        }

        else
        {
            snprintf((char*)out_filename, FILENAME_MAX, "%s%s%s", MGW_TEMP_STORAGE_PATH, db_path, db_name);
        }

        sprintf((char*)url,"http://%s%s%s",f_dev_ip_address,db_path, db_name);

        EPGE_DBG(("Downloading %s at %s [Url - %s]", db_name, out_filename, url));
        fp = fopen(out_filename,"wb");
        if(fp == NULL)
        {
            EPGE_ERROR_DBG((" Can't open file : %s", out_filename));
            curl_easy_cleanup(curl);
            return ERROR;
        }
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, HTTPCurlWriteData);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, DB_DOWNLOAD_TIMEOUT);
        curl_easy_setopt(curl, CURLOPT_FAILONERROR, true);
        res = curl_easy_perform(curl);
        if(res != CURLE_OK)
        {
            EPGE_ERROR_DBG((" Curl perform failed(error-%s [%d]) for %s",curl_easy_strerror(res),res,
                        out_filename));
            status = ERROR;
        }
        /* cleanup */
        curl_easy_cleanup(curl);
        if (fsync(fileno(fp)) != 0)
        {
            EPGE_ERROR_DBG(("FSync Failed errno<%d>", errno));
        }
        fclose(fp);
        if (status != OK)
        {
            /*Removing/Deleting the file as file download has failed*/
            remove(out_filename);
        }
    }
    return status;
}
#endif /*FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT*/

static void UpdateMgwIPAddress(unsigned char *gw_ip_address)
{
    VWSC_Update_ServerIPAddress(VWSC_SERVER_GATEWAY , gw_ip_address);

    RNC_Update_ServerIPAddress(gw_ip_address);
    memset_s(f_mgw_ip_address,IPV4_ADDR_MAX_LEN,0,IPV4_ADDR_MAX_LEN);
    strcpy_s ((char *)f_mgw_ip_address, IPV4_ADDR_MAX_LEN, (const char *)gw_ip_address);
}

#ifdef ENABLE_IP_CLIENT_ONEWAY
static void MGWClientPerformAuthentication(void)
{
    NAV_PARTIAL_DEVICE_INFO         *partial_dev_info = NULL;
    MGWCLIENT_TMS_NOTIFICATION      notification = {0};
    VGDRM_DRMA_STATUS               activation_status = VGDRM_DRMA_STATUS_ERROR;

    APIDRMGetActivationStatus(&activation_status);  /*Get MGW Client box DRM status */

    /* Notify DRM activation status to QML*/
    notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
    notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_DRM_STATUS;
    notification.notification.auth_status.status.drm_status = activation_status;
    NotifyTMS(notification);

    partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

    if(partial_dev_info != NULL)
    {
        if(OK == ENGAPIDLNAGetPartialDeviceInfoFromUDN( f_discovery_handle,
                                                        f_media_server_settings.device_uuid,
                                                        partial_dev_info))
        {
            if(NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED != partial_dev_info->auth_status)
            {
                f_is_sac4_authentication_done = TRUE; /*If not dummy authentication, SAC4 is done on device discovery*/
            }

            EPGE_DBG(("MGWClientPerformAuthentication : VGDRM_SetServerURLAttributes called with ip %s",
                        partial_dev_info->dev_ip_address));

            VGDRM_SetServerURLAttributes(partial_dev_info->dev_ip_address);
            f_is_set_server_url_attribute_done = TRUE;

            if(!(activation_status & VGDRM_DRMA_STATUS_ACTIVATED))
            {
                /* Notify DRM activation initiated to QML when DRM is not activated*/
                notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
                notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_DRM_INIT_STATUS;
                notification.notification.auth_status.status.drm_init_status = MGW_CLIENT_DRM_INIT_OK;
                NotifyTMS(notification);
            }
            else
            {
                if(partial_dev_info->auth_status != NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED)
                {
                    /* If DRM active and not dummy authentication notify proximity status to QML */
                    notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_CLIENT_AUTHENTICATION_STATUS;
                    notification.notification.auth_status.notification_type = MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS;
                    notification.notification.auth_status.status.proximity_status =
                                    MGWClientGetProximityStatusFromDeviceAuthStatus(partial_dev_info->auth_status);
                    NotifyTMS(notification);
                }
            }

            if ((TRUE == MGWCLIENT_IsDeviceAuthroized(partial_dev_info)) &&
                (activation_status & VGDRM_DRMA_STATUS_ACTIVATED))
            {
                /*On DRM activated and SAC4 success call connect to GW */
                EPGE_DBG(("MGWClientPerformAuthentication : MGWCLIENT_Connect called"));
                MGWCLIENT_Connect(&f_media_server_settings);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("MGWClientPerformAuthentication : ENGAPIDLNAGetPartialDeviceInfoFromDrmDeviceId failed"));
        }

        APIFree(partial_dev_info);
        partial_dev_info = NULL;

    }
    else
    {
        EPGE_ERROR_DBG(("MGWClientPerformAutentication : partial_dev_info is NULL"));
    }

}
#endif

#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
static size_t HttpWriteCBForDateAndTime(char *buffer, size_t size, size_t nmemb
                                , void *userdata)
{
    uint32_t                    length = size * nmemb;
    uint32_t                    alloc_size;
    uint32_t                    buffer_len = 0;
    char                        *buffer_local = NULL;
#ifdef ENABLE_IP_CLIENT_ONEWAY
    ULONG                       payload = 0;
#endif
    EPGE_DBG(("HttpWriteCBForDateAndTime Length=%d", length));

    alloc_size = length + 1u;
    buffer_local = (char*)APIMalloc((uint32_t)alloc_size );
    if(buffer_local)
    {
        SYSTEM_STATUS   status;
        memcpy( &(buffer_local[buffer_len]), buffer, length );
        buffer_len += ((int)length);
        buffer_local[ buffer_len ] = 0;
        EPGE_DBG(("Date And Time Write CB Chunk -> %s",buffer_local));

        status = ParseJsonBufferAndUpdateTime((void *)buffer_local);
        if (status !=VWSS_API_STATUS_OK)
        {
            EPGE_DBG(("Date And Time Json Parse Buffer Status %x", status));
        }
#ifdef ENABLE_IP_CLIENT_ONEWAY
        else if(f_is_set_server_url_attribute_done == FALSE)
        {
            APISendSelfEvent(AP_EV_MISC_START_ONE_WAY_DRM_AUTH_EVENT,(void *)&payload, sizeof(payload));
        }
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("Memmory Alloc failed Alloc Size=%d", alloc_size));
        buffer_len = 0;
        length = 0u;
    }

    if (buffer_local)
    {
        APIFree(buffer_local);
    }

    return length;
}

static size_t HttpHeaderCBForDateAndTime(void *ptr, size_t size, size_t nmemb
                                                                                            , void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForDateAndTime(
                        HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event,
                        SYSTEM_STATUS status, void *userData )
{
    EPGE_DBG(("HttpAsyncNotificationCBForDateAndTime is called event [%d] status[%x]"
                    , event, status));

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
    }
    return;
}

static SYSTEM_STATUS ParseJsonBufferAndUpdateTime(void * buffer)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    USHORT utcMJD = 0;
    ULONG seconds = 0;
    LONG localOffset = 0;

    EPGE_DBG(("ParseJsonBufferAndUpdateTime"));

    do
    {
        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", buffer, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        EPGE_DBG(("VWSS_UTIL_InitSystemUtilJson: [%s]", SYSTEMUTIL_JSON_Print(root_obj,ctx)));

        json_item =SYSTEMUTIL_JSON_Object_GetItem(root_obj, JSON_REF_TIME_COMPONENT);

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                        JSON_REF_TIME_MJD,
                                        (void *)&utcMJD)))
        {
            EPGE_ERROR_DBG(("MJD Time info is not available in payload"));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                        JSON_REF_TIME_SECONDS,
                                        (void *)&seconds)))
        {
            EPGE_ERROR_DBG(("UTC Seconds  info is not available in payload"));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                        JSON_REF_TIME_LOCAL_OFFSET,
                                        (void *)&localOffset)))
        {
            EPGE_ERROR_DBG(("UTC local offset info is not available in payload"));
        }

        EPGE_DBG(("Parsed MJD = %d Seconds=%u Local Offset=%u", utcMJD, seconds, localOffset));
        if (f_last_tot_offset != localOffset)
        {
            f_last_tot_offset = localOffset;
            if (OK != APISetLocalTimeOffsetSeconds(localOffset))
            {
                EPGE_ERROR_DBG(("Failed to set APISetLocalTimeOffsetSeconds"));
                break;
            }
            COUNTRY_CODE country;
            memset_s(country.country,sizeof(country.country),0,sizeof(country.country));
            if(OK != APISetTOTOffsetReceivedFromGatway(country,0xFF,localOffset))
            {
                EPGE_ERROR_DBG(("Failed to notify TOTOffsetReceivedFromGatway"));
            }
        }
        if (utcMJD)
        {
            if (OK != APISetNewRTCTime(utcMJD,seconds, RTC_SOURCE_MGW))
            {
                EPGE_ERROR_DBG(("Failed to set APISetNewRTCTime"));
            }
        }
    }while(FALSE);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(root_obj);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    EPGE_DBG(("status %d ", status));
    return status;

}
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT */

#if defined (ENABLE_MGW_IPC_TIME_SUPPORT) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) \
    || defined(ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT)
static void RNCListenerCB(_in_ TMS_MSG_TARGET_ID function_id,
    _in_ RNC_MSG_H message_hdl, _in_ RNC_MSG_EVENT_TYPE event_type,
    _in_ RNC_MSG_EVENT_PAYLOAD *event_payload, _in_ uint32_t prv_data )
{
    SYSTEM_STATUS status;
    RNC_EVENT_NOTIFY_PAYLOAD payload = {0};
    ULONG event = 0;

    if (event_type == E_RNC_MSG_EVENT_TYPE_NEW_MSG)
    {
        EPGE_DBG(("Message handle 0x%x Target ID<%x>", message_hdl, function_id));
        payload.message_hdl = message_hdl;
        payload.function_id = function_id;
        switch (payload.function_id)
        {
            case TMS_MSG_TARGET_ID_MGW_TOT_UPDATE:
                event = AP_EV_MISC_MGW_TIME_CHANGED_CB;
                break;

            case TMS_MSG_TARGET_ID_SOFTWARE_UPDATE:
                event = AP_EV_MISC_IPC_SW_UPDATE_EVENT;
                break;

            case TMS_MSG_TARGET_ID_DB_INFO:
                event = AP_EV_MISC_MGW_DB_INFO_CHANGED;
                break;

            case TMS_MSG_TARGET_ID_XMPP_CONNECTION_STATUS:
                event = AP_EV_MISC_XMPP_CONNECTION_STATUS_CB;
                break;

            case TMS_MSG_TARGET_ID_XMPP_SYSTEM_STATE:
                event = AP_EV_MISC_MGW_SYSTEM_STATE_EVENT;
                break;

            default:
                EPGE_DBG(("Unhandled target ID"));
                break;
        }
        if (event != 0)
        {
            status = APISendSelfEvent(event, &payload, sizeof(RNC_EVENT_NOTIFY_PAYLOAD));
            if (status != OK)
            {
                EPGE_ERROR_DBG(("APISendSelfEvent Failed for AP_EV_MISC_MGW_TIME_CHANGED_CB Evt"));
            }
        }
    }
    else
    {
        EPGE_DBG(("Ignoring RNC message type %d Target ID<%x>",
            event_type, function_id));
    }
    return;
}

static void HandleRNCEvent(_in_ RNC_EVENT_NOTIFY_PAYLOAD *payload)
{
    uint32_t msg_buffer_size;
    UBYTE *buffer = NULL;
    int buffer_size;

    if (payload == NULL)
    {
        EPGE_ERROR_DBG(("HandleRNCEvent:: Error Invalid payload"));
        return;
    }

    buffer = (UBYTE *)APIMalloc(RNC_MAX_PAYLOAD_SIZE);
    if (buffer != NULL)
    {
        memset_s(buffer, (rsize_t) RNC_MAX_PAYLOAD_SIZE, 0x00, (rsize_t) RNC_MAX_PAYLOAD_SIZE);
        if ((RNC_MSG_GetBodySize(payload->message_hdl, &msg_buffer_size) == RNC_MSG_STATUS_OK))
        {
            if (msg_buffer_size > RNC_MAX_PAYLOAD_SIZE)
            {
                EPGE_ERROR_DBG(("HandleRNCEvent: Msg Buffer Size %d is more...Max Size should be %d",
                    msg_buffer_size, RNC_MAX_PAYLOAD_SIZE ));
            }
            else
            {
                buffer_size = (int)msg_buffer_size;
                if ((RNC_MSG_CopyBodyToBuf(payload->message_hdl, &buffer_size,buffer))
                                    == RNC_MSG_STATUS_OK )
                {
                    buffer[buffer_size] = 0U;
                    switch(payload->function_id)
                    {
                        case TMS_MSG_TARGET_ID_MGW_TOT_UPDATE:
                            EPGE_DBG(("Event rec'd for Target ID TMS_MSG_TARGET_ID_TOT_UPDATE"));
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
                            if (VWSS_API_STATUS_OK != ParseJsonBufferAndUpdateTime((void *)buffer))
#endif
                            {
                                EPGE_ERROR_DBG(("Failed to parse ParseJsonBufferAndUpdateTime"));
                            }
                            break;

                        case TMS_MSG_TARGET_ID_SOFTWARE_UPDATE:
                            EPGE_DBG(("Event rec'd for Target ID TMS_MSG_TARGET_ID_SOFTWARE_UPDATE"));
#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
                            if(MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails((void *)buffer, NULL) != \
                                            VWSS_API_STATUS_OK)
#endif
                            {
                                EPGE_ERROR_DBG(("MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails Failed"));
                            }
                            break;

                        case TMS_MSG_TARGET_ID_DB_INFO:
                            /*f_db_info_list is NULL indicates no db collected through connected notification, better collect
                                                    updated db through connected notification in place of crashing the box*/
                            if(f_db_info_list)
                            {
                                EPGE_DBG(("Event rec'd for Target ID TMS_MSG_TARGET_ID_DB_INFO %s",
                                    (char *)buffer));
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
                                if (VWSS_API_STATUS_OK != ParseXMPPJsonBufferAndFetchDB((void *)buffer))
#endif /* FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT */
                                {
                                    EPGE_ERROR_DBG(("Failed to parse ParseXMPPJsonBufferAndFetchDB"));
                                }
                            }
                            break;

                        case TMS_MSG_TARGET_ID_XMPP_CONNECTION_STATUS:
                            if (VWSS_API_STATUS_OK != HandleXmppConnectionStatus((void *)buffer))
                            {
                                EPGE_ERROR_DBG(("Failed to parse Xmpp Connection Status"));
                            }
                            break;

                        case TMS_MSG_TARGET_ID_XMPP_SYSTEM_STATE:
                            if (VWSS_API_STATUS_OK != ParseXMPPJsonBufferAndExtractSystemState((void *)buffer))
                            {
                                EPGE_ERROR_DBG(("Failed to parse ParseXMPPJsonBufferAndExtractSystemState"));
                            }
                            break;

                        default:
                            EPGE_DBG(("Unhandled RNC target id [%d]", payload->function_id));
                            break;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("Failed RNC_MSG_CopyBodyToBuf to copy message"));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to get RNC_MSG_GetBodySize"));
        }

        if (RNC_MSG_FreeHandle(payload->message_hdl) != RNC_MSG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("Failed to free the RNC message handle"));
        }
        APIFree(buffer);
    }
    return;
}
#endif /* ENABLE_MGW_IPC_TIME_SUPPORT || FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT ||
    ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT*/

#ifdef ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT
static void MGWCLIENTFetchSwVersionUpdateFromGW(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    RX_TYPE rx_type = {0};

    GetIrdType(&rx_type);

    if(rx_type.model_id != 0)
    {
        MGWCLIENTPrepareAndQuerySwVersion(partial_dev_info, rx_type.manufacturer_id, rx_type.model_id, rx_type.hardware_id);
        EPGE_DBG(("MGWCLIENTFetchSwVersionUpdateFromGW : Call REF for Main SW"));
    }
#ifdef ENHANCED_BOOTLOADER
    if(rx_type.model_id_bl2 != 0)
    {
        MGWCLIENTPrepareAndQuerySwVersion(partial_dev_info, rx_type.manufacturer_id, rx_type.model_id_bl2, rx_type.hardware_id);
        EPGE_DBG(("MGWCLIENTFetchSwVersionUpdateFromGW : Call REF for BL2 SW"));
    }
#endif
}

static void MGWCLIENTPrepareAndQuerySwVersion(_in_ NAV_PARTIAL_DEVICE_INFO *partial_dev_info, UBYTE manufacturer_id, UBYTE model_id, UBYTE hardware_id)
{
    char            url[MGWCLIENT_SERVICE_URL_MAX_LEN]={0};
    VWSC_SERVER_t   *server = NULL;
    IPC_STB_RX_TYPE *ipc_rx_type = NULL;

    if(manufacturer_id == 0 || model_id == 0 || hardware_id == 0)
    {
        EPGE_ERROR_DBG(("MGWCLIENTPrepareAndQuerySwVersion : Wrong input parameter"));
        return;
    }

    ipc_rx_type = (IPC_STB_RX_TYPE *)APIMalloc(sizeof(IPC_STB_RX_TYPE));

    if(ipc_rx_type)
    {
        ipc_rx_type->hardware_id = hardware_id;
        ipc_rx_type->manufacturer_id = manufacturer_id;
        ipc_rx_type->model_id = model_id;

        server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);

        sprintf((char*)url,"%s://%s:%u/%s/%s/%s?%s=%d&%s=%d&%s=%d"
                                    , server->scheme
                                    , partial_dev_info->dev_ip_address
                                    , server->portnum
                                    , MW_REQUEST_API_STARTS_WITH
                                    , MW_REQUEST_API_CLIENT
                                    , MW_REQUEST_API_BOOTSTRAP
                                    , MW_API_BOOTSTRAP_MANUFACTURER_ID, manufacturer_id
                                    , MW_API_BOOTSTRAP_MODEL_ID, model_id
                                    , MW_API_BOOTSTRAP_HARDWARE_ID, hardware_id);
        EPGE_DBG (("HTTPCLIENT_SendAsyncRequest URL <%s>", url));
        if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                        HttpAsyncNotificationCBForIpcSwVer,
                                        HttpWriteCBForIpcSwVer,
                                        HttpHeaderCBForIpcSwVer,
                                        APPENG_HTTP_REQUEST_METHOD_GET,
                                        (ULONG)ipc_rx_type,
                                        NULL, 0U, NULL))
        {
            EPGE_ERROR_DBG(("Sending http request failed for time fetch"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Memory allocation failed for IPC_STB_RX_TYPE"));
    }
}

static size_t HttpWriteCBForIpcSwVer(char *buffer, size_t size, size_t nmemb, void *userData)
{
    uint32_t length = size * nmemb;
    uint32_t  alloc_size;
    uint32_t buffer_len = 0;
    char  *buffer_local = NULL;

    EPGE_DBG(("HttpWriteCBForIpcSwVer Length=%d", length));

    alloc_size = length + 1u;
    buffer_local = (char*)APIMalloc((uint32_t)alloc_size );
    if(buffer_local)
    {
        memcpy( &(buffer_local[buffer_len]), buffer, length );
        buffer_len += ((int)length);
        buffer_local[ buffer_len ] = 0;
        EPGE_DBG(("IPC SW Version Write CB Chunk -> %s",buffer_local));
        if(MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails(buffer_local, (IPC_STB_RX_TYPE *)userData) != VWSS_API_STATUS_OK)
        {
            EPGE_ERROR_DBG(("MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Memory allocation failed Alloc Size=%d", alloc_size));
        buffer_len = 0;
        length = 0u;
    }

    if(userData)
    {
        APIFree(userData);
    }

    if (buffer_local)
    {
        APIFree(buffer_local);
    }

    return length;
}

static size_t HttpHeaderCBForIpcSwVer(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForIpcSwVer(
                HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event,
                SYSTEM_STATUS status, void *userData )
{
    EPGE_DBG(("HttpAsyncNotificationCBForIpcSwVer is called event [%d] status[%x]", event, status));

    if(userData)
    {
        APIFree(userData); /* Free the memory incase it's not freed */
    }

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
    }
    return;
}

static SYSTEM_STATUS MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails(void *json_buffer, IPC_STB_RX_TYPE *ipx_rx_type)
{
    SYSTEM_STATUS           status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item    json_item = NULL;
    SYSTEMUTIL_JSON_Item    json_root = NULL;
    SYSTEMUTIL_CTX_Context  ctx;
    char                    temp_str[MGWCLIENT_JSON_PARAM_MAX_LEN] = {0};
    uint32_t                temp_var = 0;
    IPC_STB_SW_DOWNLOAD_INFO ipc_sw_download_info = {0};
    VWSC_SERVER_t           *server = NULL;

    EPGE_ENTRY_DBG(("MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails"));

    do
    {
        if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)json_buffer)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_buffer, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        EPGE_DBG(("VWSS_UTIL_InitSystemUtilJson: [%s]", SYSTEMUTIL_JSON_Print(json_root, ctx)));

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_DOWNLOAD_MODE, (void *)&temp_str)))
        {
            EPGE_ERROR_DBG(("Download Mode is not available in payload"));
        }
        else
        {
            ipc_sw_download_info.download_mode = MGWCLIENTMapDownloadMode(temp_str);
            EPGE_DBG(("Download Mode in payload = %s [0x%x]", temp_str, ipc_sw_download_info.download_mode));
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_DOWNLOAD_TYPE, (void *)&temp_str)))
        {
            EPGE_ERROR_DBG(("Download Type is not available in payload"));
        }
        else
        {
            ipc_sw_download_info.download_type = MGWCLIENTMapDownloadType(temp_str);
            EPGE_DBG(("Download Type in payload = %s [0x%x]", temp_str, ipc_sw_download_info.download_type));
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_DOWNLOAD_VERSION, (void *)&temp_var)))
        {
            EPGE_ERROR_DBG(("Download Version is not available in payload"));
        }
        else
        {
            EPGE_DBG(("Download Version in payload = 0x%x", temp_var));
            ipc_sw_download_info.version = (USHORT)temp_var;
        }
        if(ipx_rx_type != NULL)
        {
            /* This means that we made a REF query and parsing the REF response. As we already have RX detail. Fill from there */
            ipc_sw_download_info.manufacturer_id = ipx_rx_type->manufacturer_id;
            ipc_sw_download_info.model_id = ipx_rx_type->model_id;
            ipc_sw_download_info.hardware_id = ipx_rx_type->hardware_id;
            EPGE_DBG(("PreFilled Values are Manufacturer -0x%x ModelId -0x%x HadwareID -0x%x", ipc_sw_download_info.manufacturer_id, ipc_sw_download_info.model_id, ipc_sw_download_info.hardware_id));
        }
        else
        {
            /* This is XMPP notification, read from the response and fill the values */
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_MANUFACTURER_ID, (void *)&temp_var)))
            {
                EPGE_ERROR_DBG(("Manufacturer ID is not available in payload"));
            }
            else
            {
                EPGE_DBG(("Manufacturer ID in payload = 0x%x", temp_var));
                ipc_sw_download_info.manufacturer_id = (UBYTE)temp_var;
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_MODEL_ID, (void *)&temp_var)))
            {
                EPGE_ERROR_DBG(("Model ID is not available in payload"));
            }
            else
            {
                EPGE_DBG(("Model ID in payload = 0x%x", temp_var));
                ipc_sw_download_info.model_id = (UBYTE)temp_var;
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_root,
                                        MW_API_BOOTSTRAP_HARDWARE_ID, (void *)&temp_var)))
            {
                EPGE_ERROR_DBG(("Hardware ID is not available in payload"));
            }
            else
            {
                EPGE_DBG(("Hardware ID in payload = 0x%x", temp_var));
                ipc_sw_download_info.hardware_id = (UBYTE)temp_var;
            }
        }
        /* Fetch the Gateway IP address details, as files are hosted in TFTP server */
        server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);
        if(server && server->name)
        {
            EPGE_DBG(("VWSC_GET_UHE_SERVER Name [%s] ", server->name, server->url));
            strncpy_s((char *)ipc_sw_download_info.gateway_ip_address, IP_ADDRESS_STRING_LENGTH,
                               (char*)server->name, (IP_ADDRESS_STRING_LENGTH - 1));
        }
        DLDIPC_HandleIpcSwDldInfo(&ipc_sw_download_info);

    }while(FALSE);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    EPGE_EXIT_DBG(("MGWCLIENTParseJsonBufferAndExtractSWUpdateDetails "));
    return status;
}

static UBYTE MGWCLIENTMapDownloadType(const char *download_type)
{
    int   safec_ret_status = EOK;
    UBYTE sw_download_type = MGWCLIENT_INVALID_DOWNLOAD_TYPE;

    if(ERR_IS_OK(strncmp_s((char *)download_type, strlen(download_type),
        MW_API_BOOTSTRAP_DOWNLOAD_TYPE_SECOND_LOADER, strlen(MW_API_BOOTSTRAP_DOWNLOAD_TYPE_SECOND_LOADER),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_type = SECOND_LOADER_DOWNLOAD_TYPE;
    }
    else if(ERR_IS_OK(strncmp_s((char *)download_type, strlen(download_type),
        MW_API_BOOTSTRAP_DOWNLOAD_TYPE_MAIN_SOFTWARE, strlen(MW_API_BOOTSTRAP_DOWNLOAD_TYPE_MAIN_SOFTWARE),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_type = DISASTER_MAIN_SOFTWARE_DOWNLOAD_TYPE;
    }
    else if(ERR_IS_OK(strncmp_s((char *)download_type, strlen(download_type),
        MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RESIDENT_SOFTWARE, strlen(MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RESIDENT_SOFTWARE),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_type = RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD;
    }
    else if(ERR_IS_OK(strncmp_s((char *)download_type, strlen(download_type),
        MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RUNTIME, strlen(MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RUNTIME),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_type = RUN_TIME_DOWNLOAD;
    }

    return sw_download_type;
}

static UBYTE MGWCLIENTMapDownloadMode(const char *download_mode)
{
    int   safec_ret_status = EOK;
    UBYTE sw_download_mode = MGWCLIENT_INVALID_DOWNLOAD_MODE;

    if(ERR_IS_OK(strncmp_s((char *)download_mode, strlen(download_mode),
        MW_API_BOOTSTRAP_DOWNLOAD_MODE_IMMEDIATE, strlen(MW_API_BOOTSTRAP_DOWNLOAD_MODE_IMMEDIATE),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_mode = IMMEDIATE_COMMENCEMENT;
    }
    else if(ERR_IS_OK(strncmp_s((char *)download_mode, strlen(download_mode),
        MW_API_BOOTSTRAP_DOWNLOAD_MODE_NORMAL, strlen(MW_API_BOOTSTRAP_DOWNLOAD_MODE_NORMAL),&safec_ret_status)) && !(safec_ret_status))
    {
        sw_download_mode = GET_USER_PERMISSION;
    }

    return sw_download_mode;
}
#endif /* ENABLE_MGW_IPC_SW_DLD_CLIENT_SUPPORT */

static void HandleGatewayDisconnectionStatus(GATEWAY_STATUS gw_status)
{
    MGWCLIENT_TMS_NOTIFICATION notification = {0};
#ifdef FEATURE_MOCA_SUPPORT
    MOCA_DEVICE_INFO    dev_info = {0};
    STATUS status = ERROR;
#endif

    EPGE_DBG(("HandleGatewayDisconnectionStatus : f_mgw_client_state [%d]", f_mgw_client_state));
    if(f_mgw_client_state != MGWCLIENT_STATE_NONE_MASK)
    {
        f_mgw_client_state = MGWCLIENT_STATE_NONE_MASK;
        notification.notification.gw_status = GATEWAY_STATUS_NOT_AVAILABLE;
        notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_GW_STATUS;
        NotifyTMS(notification);
        DeleteAllCurrentDBList();
#ifdef ENABLE_IP_CLIENT_ONEWAY
    f_is_sac4_authentication_done = FALSE;
    f_is_set_server_url_attribute_done = FALSE;

#ifdef FEATURE_MOCA_SUPPORT
    status = ENGAPIMoCAGetDeviceInfo(&dev_info);
    EPGE_DBG(("HandleGatewayDisconnectionStatus : dev_info.linkStatus [%d]", dev_info.linkStatus));
    if(status == OK && dev_info.linkStatus == XMOCA_INTERFACE_STATE_LINK_UP)
    {
        RetriggerIPAcquisitionIfRequired();
    }
#endif
#endif
    }
}

#ifdef ENABLE_IP_CLIENT_ONEWAY
static STATUS RetriggerIPAcquisitionIfRequired(void)
{
    ULONG ping_handle = 0;
    STATUS status = ERROR;
    TIMERUTIL_StartTimer(&f_ip_transition_timer,
                             MGWCLIENT_TIMER_IP_TRANSITION_DELAY,
                             IPTransitionTimerCallback,
                             NULL);

    EPGE_DBG(("RetriggerIPAcquisitionIfRequired : TIMERUTIL_StartTimer called"));
    return status;
}

static STATUS IPTransitionTimerCallback(_in_ TAG user_data)
{
    if(f_mgw_client_state == MGWCLIENT_STATE_NONE_MASK)
    {
        EPGE_DBG(("IPTransitionTimerCallback: unable to connect to server so calling APIOfsRetriggerIPAcquisition"));
        APIOfsRetriggerIPAcquisition();
    }
}
#endif

static SYSTEM_STATUS HandleXmppConnectionStatus(void * buffer)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    int str_operation_ret_status = EOK;
    char temp_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    do{
        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("HandleXmppConnectionStatus : json util init failed"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        EPGE_DBG(("HandleXmppConnectionStatus : json body [%s]", SYSTEMUTIL_JSON_Print(root_obj,ctx)));

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj,
                                        JSON_RESULT_FIELD_EVENT_STATE, (void *)&temp_str)))
        {
            EPGE_ERROR_DBG(("HandleXmppConnectionStatus : get state item failed"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (ERR_IS_OK(strcmp_s(temp_str,strlen(MW_API_XMPP_STATUS_CONNECTED), MW_API_XMPP_STATUS_CONNECTED, \
                    &str_operation_ret_status)) && (!str_operation_ret_status))
        {
#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
            /*Fetching the fresh DB info list from GW once IPC xmpp login is success*/
            FetchDBInfo(FALSE);
#endif
        }
    }while(0);

    if(root_obj != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(root_obj);
        VWSS_UTIL_TermSystemUtilJson(&ctx);
    }

    return status;
}

static SYSTEM_STATUS ParseXMPPJsonBufferAndExtractSystemState(_in_ void *buffer)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    int str_operation_ret_status = EOK;
    char sys_status[VWS_TEMP_STRING_LENGTH_32B] = {0};

    EPGE_DBG(("ParseXMPPJsonBufferAndExtractSystemState"));
    do
    {
        if (!(json_root = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", buffer, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        EPGE_DBG(("VWSS_UTIL_InitSystemUtilJson: [%s]", SYSTEMUTIL_JSON_Print(json_root, ctx)));

        /* Check for MGW HDD format status and notify if it's available and in-progress */
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
            json_root, REF_DEVICES_HDD_FORMAT_STATUS, (void *)&sys_status)))
        {
            EPGE_ERROR_DBG(("HDD system state is not available in payload"));
        }
        else
        {
            EPGE_DBG(("XMPP HDD system status is = %s", sys_status));
            if (ERR_IS_OK(strcmp_s(sys_status,strlen(REF_DEVICES_HDD_FORMAT_INPROGRESS), \
                REF_DEVICES_HDD_FORMAT_INPROGRESS, &str_operation_ret_status)) \
                && (!str_operation_ret_status))
            {
                NotifyMGWSysStateChange(MGW_SYSTEM_STATE_HDD_FORMAT);
            }
        }

        /* Check for MGW NVRAM reset status and notify if it's available and in-progress */
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
            json_root, REF_DEVICES_NVRAM_RESET_STATUS, (void *)&sys_status)))
        {
            EPGE_ERROR_DBG(("NVRAM reset system state is not available in payload"));
        }
        else
        {
            EPGE_DBG(("XMPP NVRAM reset system status is = %s", sys_status));
            if (ERR_IS_OK(strcmp_s(sys_status,strlen(REF_DEVICES_NVRAM_RESET_INPROGRESS), \
                REF_DEVICES_NVRAM_RESET_INPROGRESS, &str_operation_ret_status)) \
                && (!str_operation_ret_status))
            {
                NotifyMGWSysStateChange(MGW_SYSTEM_STATE_NVRAM_RESET);
            }
        }
    }while(FALSE);

    /* Destroy JSON items */
    if(json_root != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
        VWSS_UTIL_TermSystemUtilJson(&ctx);
    }

    EPGE_DBG(("ParseXMPPJsonBufferAndExtractSystemState : status %u ", status));
    return status;
}

static void NotifyMGWSysStateChange(_in_ MGW_SYSTEM_STATE mgw_sys_state)
{
    EPGE_DBG(("NotifyMGWSysStateChange mgw_sys_state %d", mgw_sys_state));
    f_tms_mgw_sys_state_callback (mgw_sys_state);
}

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
static void FetchDBInfo(_in_ BOOLEAN is_xmpp_request)
{
    STATUS status = ERROR;
    char url[MGWCLIENT_SERVICE_URL_MAX_LEN]={0};
    VWSC_SERVER_t *server = NULL;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    ISO639 language = {{'e','n','g'}};

    status =  STORAGE_API_GetGeneralSettings(&nvram_data);
    if (status == OK)
    {
        language = nvram_data.box_language;
    }
    else
    {
        /*If nvram read fails setting the box defualt language*/
        status = CLIENT_getDefaultBoxLang (&language);
    }

    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);
    snprintf((char*)url, MGWCLIENT_SERVICE_URL_MAX_LEN, "%s://%s:%u/%s/%s/%s?%s=%c%c%c"
                                , server->scheme
                                , f_dev_ip_address
                                , server->portnum
                                , MW_REQUEST_API_STARTS_WITH
                                , MW_REQUEST_API_CLIENT
                                , MW_REQUEST_API_DBINFO
                                , MW_API_DBINFO_QUERY_LANGUAGE
                                , language.lang[0]
                                , language.lang[1]
                                , language.lang[2]);
    EPGE_DBG (("HTTPCLIENT_SendAsyncRequest URL <%s>", url));
    if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                    HttpAsyncNotificationCBForDBInfo,
                                    HttpWriteCBForDBInfo,
                                    HttpHeaderCBForDBInfo,
                                    APPENG_HTTP_REQUEST_METHOD_GET,
                                    is_xmpp_request,
                                    NULL, 0U, NULL))
    {
        EPGE_ERROR_DBG(("Sending http request failed for time fetch"));
    }
}

static size_t HttpWriteCBForDBInfo(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    size_t length = 0;
    size_t realloc_size = 0U;
    size_t buffer_len = 0U;

    length = (size * nmemb);
    EPGE_DBG(("HttpWriteCBForDBInfo Response Length=%d previous buffer length=%d", length,
                f_dbinfo_http_response_buffer_len));

    if ((length > 0)&&(buffer != NULL))
    {
        if (NULL != f_dbinfo_http_response_buffer)
        {
            realloc_size = f_dbinfo_http_response_buffer_len + length;
            /* Reallocating the buffer if response data comes chunk by chunk */
            f_dbinfo_http_response_buffer = APIRealloc(f_dbinfo_http_response_buffer, realloc_size);
            buffer_len = realloc_size;
        }
        else
        {
            /* Considers the first chunk of http response */
            f_dbinfo_http_response_buffer = APIMalloc(length);
            buffer_len = length;
        }

        if (f_dbinfo_http_response_buffer != NULL)
        {
            /* Copy the chunk received newly from the 'buffer' */
            memcpy_s((f_dbinfo_http_response_buffer + f_dbinfo_http_response_buffer_len),
                buffer_len, buffer, length);
            f_dbinfo_http_response_buffer_len += length;
        }
        else
        {
            length = 0;
            EPGE_ERROR_DBG(("HTTP Response buffer memory allocation failed, Alloc size:%u",length));
        }
    }
    return length;
}

static size_t HttpHeaderCBForDBInfo(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForDBInfo( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    MGWCLIENT_HTTP_ASYNC_RESPONSE *async_response = NULL;

    EPGE_DBG(("HttpAsyncNotificationCBForDBInfo is called event [%d] status[%x]",
        event,status));

    async_response = (MGWCLIENT_HTTP_ASYNC_RESPONSE *)APIMalloc(
        sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE));
    if (async_response != NULL)
    {
        memset_s((void *) async_response, sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE), 0x00,
                        sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE));
        async_response->http_session_hdl = session_handle;
        async_response->event = event;
        async_response->status = status;
        async_response->user_data = (ULONG)userData;

        if (OK != APISendSelfEvent(AP_EV_MISC_MGW_DB_INFO_HTTP_ASYNC_RESP_CB,
                    async_response, sizeof(MGWCLIENT_HTTP_ASYNC_RESPONSE)))
        {
            EPGE_ERROR_DBG(("Error in posting event to MGWCLIENT task"));
        }

        APIFree(async_response);
        async_response = NULL;
    }
    return;
}

static STATUS HandleDBInfoResponse(MGWCLIENT_HTTP_ASYNC_RESPONSE *async_resp)
{
    STATUS status = ERROR;
    SYSTEM_STATUS parsing_status = VWSS_API_STATUS_ERROR;

    EPGE_DBG(("HandleDBInfoResponse"));

    do
    {
        if (NULL == async_resp)
        {
            EPGE_ERROR_DBG(("payload is NULL !!!"));
            break;
        }

        EPGE_DBG(("HandleDBInfoResponse http async event %d", async_resp->event));

        if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == async_resp->event)
        {
            if (NULL == f_dbinfo_http_response_buffer)
            {
                EPGE_ERROR_DBG((" Response buffer is NULL/No valid payload in Http response "));
            }
            else
            {
                parsing_status = ParseJsonBufferAndFetchDB(f_dbinfo_http_response_buffer,
                            async_resp->user_data);
                EPGE_DBG(("DB Info Json parsing status 0x%x ", parsing_status));
            }
        }
        else
        {
            /* If getting response data from MGW server fails, retry is not done
             * again here. Because MGW device monitoring will be continued in
             * Navigator and expecting callback saying MGW device back.
             */
            EPGE_ERROR_DBG(("Interruption in downloading the response %d", async_resp->event));
        }

        /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
        if (NULL != async_resp->http_session_hdl)
        {
            HTTP_API_SessionDestroy(async_resp->http_session_hdl);
        }
    } while(FALSE);

    if (f_dbinfo_http_response_buffer != NULL)
    {
        APIFree(f_dbinfo_http_response_buffer);
        f_dbinfo_http_response_buffer = NULL;
        f_dbinfo_http_response_buffer_len = 0;
    }
    if (parsing_status == VWSS_API_STATUS_OK)
    {
        status = OK;
    }
    EPGE_DBG(("status %d ", status));
    return status;
}

static void UpdateFavouriteChannelsFromNvramToDB(void)
{
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if( DP_API_STATUS_OK !=
        (status = DBS_API_UpdateList(DBSAdapter_GetClientHandle(), DBS_DB_FAVDB)))
    {
        EPGE_ERROR_DBG(("DBS_API_UpdateList failed: status[%u]", status));
    }
#endif
}

static void UpdateBlockedChannelsFromNvramToDB(void)
{
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if( DP_API_STATUS_OK !=
        (status = DBS_API_UpdateList(DBSAdapter_GetClientHandle(), DBS_DB_BLKDB)))
    {
        EPGE_ERROR_DBG(("DBS_API_UpdateList failed: status[%u]", status));
    }
#endif
}

#ifdef ENABLE_IP_CLIENT_ONEWAY
static STATUS FetchDbRetryTimerCallback(_in_ TAG user_data)
{
#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
    NAV_PARTIAL_DEVICE_INFO* partial_dev_info = NULL;
#endif

    if(f_fetch_db_retry_timer.timer_id != INVALID_TIMER_ID)
    {
        f_fetch_db_retry_timer.timer_id = INVALID_TIMER_ID;

#ifdef ENABLE_MGW_IPC_TIME_SUPPORT
            /*at first fetch service db not acquired, so time may be not proper, get the time again*/
            partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
            if(partial_dev_info != NULL)
            {

                if(OK == ENGAPIDLNAGetPartialDeviceInfoFromUDN( f_discovery_handle,
                                                                f_media_server_settings.device_uuid,
                                                                partial_dev_info))
                {
                    MGWClientGetTimeFromGw(partial_dev_info->dev_ip_address, partial_dev_info->device_number);
                }

                APIFree(partial_dev_info);
                partial_dev_info = NULL;
            }
#endif
        EPGE_DBG(("FetchDbRetryTimerCallback call FetchDBInfo on timer expire"));
        FetchDBInfo(FALSE);
    }

    return OK;
}
#endif /*ENABLE_IP_CLIENT_ONEWAY*/

static void UpdateServiceDB(BOOLEAN ltv_service_notify)
{
#ifdef ENABLE_EMD_SUPPORT
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    char buffer[FILENAME_MAX] = {0};
    MGWCLIENT_TMS_NOTIFICATION notification = {0};

    snprintf((char*)buffer, FILENAME_MAX, "%s%snew_%s.db", MGW_TEMP_STORAGE_PATH, MGW_RAM_STORAGE_PATH, DP_SERVICE_DB_NAME);

    if(DP_API_STATUS_OK !=
        (status = DBS_API_CommitList(DBSAdapter_GetClientHandle(), buffer, DBS_DB_SERDB)))
    {
        EPGE_ERROR_DBG(("DBS_API_CommitList failed: status[%u]", status));
    }
    else
    {
        if(ENGAPIDvbSimGetNumberOfServices(SATELLITE_FRONTEND))
        {
            f_mgw_client_state |= MGWCLIENT_STATE_SERVICE_DB_ACQ_MASK;
            /*Send LTV notification to UI on service db update upon NIT/BAT update*/
            if(ltv_service_notify)
            {
                notification.notification.service_db_update_status.source = SOURCE_HOME_NETWORK;
                notification.notification.service_db_update_status.status = STATUS_SUCCESS;
                /*Currently table_mask is not handled by appeng_tms, so passing 0*/
                notification.notification.service_db_update_status.table_mask = 0;
                notification.notification_type = MGWCLIENT_TMS_NOTIFICATION_SERV_DB_UPDATE;
                NotifyTMS(notification);
            }
#ifdef ENABLE_IP_CLIENT_ONEWAY
            if(f_fetch_db_retry_timer.timer_id != INVALID_TIMER_ID)
            {
                TIMERUTIL_StopTimer(f_fetch_db_retry_timer.timer_id);
                f_fetch_db_retry_timer.timer_id = INVALID_TIMER_ID;
            }
#endif
        }
#ifdef ENABLE_IP_CLIENT_ONEWAY
        else if(f_fetch_db_retry_timer.is_timer_required)
        {
            /*Mark the flag FALSE so that in no signal condition retry shall not be continued*/
            f_fetch_db_retry_timer.is_timer_required = FALSE;
            /*As service db not acquired, try to acquire after some time*/
            if(f_fetch_db_retry_timer.timer_id == INVALID_TIMER_ID)
            {
                EPGE_DBG(("UpdateServiceDB : as service db empty starting timer to retry after sometime"));
                TIMERUTIL_StartTimer(&f_fetch_db_retry_timer.timer_id,
                                    f_fetch_db_retry_timer.delay,
                                    f_fetch_db_retry_timer.callback_function,
                                    NULL);
            }
        }
#endif /*ENABLE_IP_CLIENT_ONEWAY*/
    }

    snprintf((char*)buffer, FILENAME_MAX, "new_%s.db", DP_SERVICE_DB_NAME);
    DeleteDBFile(buffer, MGW_RAM_STORAGE_PATH);
#endif
}

static SYSTEM_STATUS ParseJsonBufferAndFetchDB(void * buffer, BOOLEAN is_xmpp_request)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = {0};
    char db_status[MGW_DB_INFO_PARAM_STRING_LENGTH] = {0};
    char db_type[MGW_DB_INFO_PARAM_STRING_LENGTH] = {0};
    char *sub_string = NULL;
    uint32_t array_size = 0;
    uint32_t db_idx = 0, tmp_db_idx =0, current_db_idx = 0;
    uint32_t acquired_db_count = 0;
    DB_INFO_LIST_STATUS *temp_db_name_list = NULL;
    int str_operation_ret_status = EOK;
    BOOLEAN is_file_found = FALSE;

    EPGE_DBG(("ParseJsonBufferAndFetchDB"));

    do
    {
        temp_db_name_list = (DB_INFO_LIST_STATUS*)APIMalloc(
                sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES);
        if (NULL == temp_db_name_list)
        {
            EPGE_ERROR_DBG(("APIMalloc Failed for size =%d",
                (sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES)));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        memset_s((void *)temp_db_name_list, \
            (sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES), 0x00, \
            (sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES));

        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("VWSS_UTIL_InitSystemUtilJson error, body=%s, %p",
                buffer, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        EPGE_DBG(("VWSS_UTIL_InitSystemUtilJson: [%s]", SYSTEMUTIL_JSON_Print(root_obj,ctx)));

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(root_obj,
                    MW_API_DBINFO_AVAILABLE_DBS, (void *)&json_item)))
        {
            EPGE_ERROR_DBG(("Available DB Info param not found"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item);
        if (array_size == 0)
        {
            EPGE_ERROR_DBG(("Available DB Info array size is zero"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        for (db_idx = 0; db_idx < array_size; db_idx++)
        {
            json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, db_idx);
            if (NULL == json_array_item)
            {
                EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Array_GetItem is Failed"));
               /*Error occured download should not happen, so make acquired_db_count as zero*/
                acquired_db_count = 0;
                status = VWSS_API_STATUS_INVALID_PARAMETER;
                break;
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_array_item,
                                MW_API_DBINFO_DB_NAME, (void *)&db_name)))
            {
                EPGE_ERROR_DBG(("DB name info is not available in payload"));
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_array_item,
                                MW_API_DBINFO_DB_STATUS, (void *)&db_status)))
            {
                EPGE_ERROR_DBG(("DB Acquisition status is not available in payload"));
            }

            if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON( json_array_item,
                                MW_API_DBINFO_DB_TYPE, (void *)&db_type)))
            {
                EPGE_ERROR_DBG(("DB Type is not available in payload"));
            }

            if(ERR_IS_OK(strcmp_s((char*)db_type, \
                MGW_DB_INFO_PARAM_STRING_LENGTH, MW_API_DBINFO_DB_TYPE_SERVICE, \
                &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                /* Check for service DB acquired status*/
                if(ERR_IS_OK(strcmp_s((char*)db_status, MGW_DB_INFO_PARAM_STRING_LENGTH,\
                     MW_API_DBINFO_DB_STATUS_ACQUIRED, &str_operation_ret_status)) \
                     && (!str_operation_ret_status) && (is_xmpp_request == FALSE))
                {
                    /* Dowload Service DB.*/
                    EPGE_DBG(("Downloading - %s at %s", db_name, MGW_RAM_STORAGE_PATH));
                    status = HTTPCurlDownload(db_name, MGW_RAM_STORAGE_PATH);
                    if (status != OK)
                    {
                        EPGE_ERROR_DBG(("%s download failed", DB_IBSI_SERVICE_DB_NAME));
                    }
                    else
                    {
                        /* GW's favourites and blocked channels are displayed
                         * in IPC while copyig DB from gateway to IPC.For
                         * avoiding that, overwriting NVRAM data (favourites and
                         * blocked channels) in db to maintain favourites and
                         * blocked channels separately in IPC
                         */
                        UpdateServiceDB(TRUE);
                        UpdateFavouriteChannelsFromNvramToDB();
                        UpdateBlockedChannelsFromNvramToDB();
                    }
                }
            }
            else
            {
                /* Check for other DBs acquired status*/
                if (ERR_IS_OK(strcmp_s((char*)db_status, \
                MGW_DB_INFO_PARAM_STRING_LENGTH, MW_API_DBINFO_DB_STATUS_ACQUIRED, \
                &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    /*Build the local list (temp_db_name_list) for acquired
                    DBs for DB download*/
                    strcpy_s ((char *)temp_db_name_list[acquired_db_count].db_name, \
                        MHSI_MAX_FILE_NAME_LENGTH, (const char *) db_name);
                    if (ERR_IS_OK(strcmp_s((char*)db_type, \
                        MGW_DB_INFO_PARAM_STRING_LENGTH, MW_API_DBINFO_DB_TYPE_RMD, \
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        temp_db_name_list[acquired_db_count].db_type
                            = IBSI_DIR_DB_RMD;
                    }
                    else
                    {
                        temp_db_name_list[acquired_db_count].db_type
                            = IBSI_DIR_DB_BASIC;
                    }
                    ++acquired_db_count;
                }
            }
        }

        if (f_db_info_list == NULL)
        {
            f_db_info_list = (DB_INFO_LIST_STATUS*)APIMalloc(
                    sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES);
            if (NULL != f_db_info_list)
            {
                memset_s((void *)f_db_info_list, \
                    sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES, \
                    0x00, sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES);

                for (db_idx = 0; db_idx < acquired_db_count; db_idx++)
                {
                    /*Downloading Directory DBs and other IBSI (BASIC and RMD) DBs*/
                    EPGE_DBG(("Downloading DBs %s at %s", \
                        temp_db_name_list[db_idx].db_name, MGW_DCMP_STORAGE_PATH));
                    status = HTTPCurlDownload(temp_db_name_list[db_idx].db_name,
                        MGW_DCMP_STORAGE_PATH);
                    if (status != OK)
                    {
                        EPGE_ERROR_DBG(("%s download failed",
                            temp_db_name_list[db_idx].db_name));
                    }
                    else
                    {
                        /*Copy DB info from local to global list and notify to clients*/
                        strcpy_s ((char *)f_db_info_list[db_idx].db_name, \
                            MHSI_MAX_FILE_NAME_LENGTH, \
                            (const char *) temp_db_name_list[db_idx].db_name);
                        f_db_info_list[db_idx].db_type = temp_db_name_list[db_idx].db_type;
                        f_db_info_list[db_idx].is_in_use = TRUE;
                        f_db_info_list[db_idx].is_available = FALSE;
                        EPGE_DBG(("MGW Connect REF Response updated DB %s in global list",
                            temp_db_name_list[db_idx].db_name));
                        temp_db_name_list[db_idx].notify_client = TRUE;
                    }
                }
            }
            else
            {
                EPGE_ERROR_DBG(("APIMalloc Failed for size =%d",
                    (sizeof(DB_INFO_LIST_STATUS) * MGW_MAX_NUMBER_OF_DB_FILES)));
                status = VWSS_API_STATUS_ERROR;
            }
        }
        /* this condition check is added to avoid an error case where REF
        response for number of DBs available in GW is returning as zero, so in
        that case we shouldn't be deleting any files */
        else if (acquired_db_count > 0)
        {
            /*Compare new DB list with global DB list and initiate DB download
            for DBs which are not present in global list */
            for (db_idx = 0; db_idx < acquired_db_count; db_idx++)
            {
                is_file_found = FALSE;
                for (tmp_db_idx = 0; tmp_db_idx < MGW_MAX_NUMBER_OF_DB_FILES; tmp_db_idx++)
                {
                    if ((f_db_info_list[tmp_db_idx].is_in_use == TRUE) && \
                        (f_db_info_list[tmp_db_idx].is_available == FALSE) && \
                        (ERR_IS_OK(strcmp_s((char*)temp_db_name_list[db_idx].db_name, \
                        IBSI_MAX_FILE_NAME_LENGTH, f_db_info_list[tmp_db_idx].db_name, \
                        &str_operation_ret_status)) && (!str_operation_ret_status)))
                    {
                        is_file_found = TRUE;
                        f_db_info_list[tmp_db_idx].is_available = TRUE;
                        EPGE_DBG(("Acquired DB Cnt=%d Skipping DB %s download" \
                            "already available in list", acquired_db_count,
                            temp_db_name_list[db_idx].db_name));
                        break;
                    }
                }
                if (is_file_found == FALSE)
                {
                    /* Dowload IBSI (BASIC and RMD) DBs which were not found in
                    global list*/
                    EPGE_DBG(("DB is not found in global list !!! " \
                        "Downloading IBSI DB %s at %s",
                        temp_db_name_list[db_idx].db_name, MGW_DCMP_STORAGE_PATH));
                    status = HTTPCurlDownload(temp_db_name_list[db_idx].db_name,
                        MGW_DCMP_STORAGE_PATH);
                    if (status != OK)
                    {
                        EPGE_ERROR_DBG(("%s download failed",
                            temp_db_name_list[db_idx].db_name));
                    }
                    else
                    {
                        /*Updating the global DB info list */
                        for (current_db_idx = 0;
                             current_db_idx < MGW_MAX_NUMBER_OF_DB_FILES;
                             current_db_idx++)
                        {
                            if (f_db_info_list[current_db_idx].is_in_use == FALSE)
                            {
                                /*Copying DB info to global list and notify to clients*/
                                strcpy_s ((char *)f_db_info_list[current_db_idx].db_name, \
                                    MHSI_MAX_FILE_NAME_LENGTH, \
                                    (const char *) temp_db_name_list[db_idx].db_name);
                                f_db_info_list[current_db_idx].db_type
                                    = temp_db_name_list[db_idx].db_type;
                                f_db_info_list[current_db_idx].is_in_use = TRUE;
                                f_db_info_list[current_db_idx].is_available = TRUE;
                                EPGE_DBG(("REF Response updated DB %s in global list",
                                    temp_db_name_list[db_idx].db_name));
                                temp_db_name_list[db_idx].notify_client = TRUE;
                                break;
                            }
                        }
#if (defined _DEBUG  || defined WIN32)
                        PrintCurrentDBInfoList();
#endif
                    }
                }
            }
            /* Compare global db list with new list and delete the files/dbs
            which are not present in the new list except directory DBs since
            directory DBs will be deleted in the XMPP event itself */
            for (tmp_db_idx = 0; tmp_db_idx < MGW_MAX_NUMBER_OF_DB_FILES; tmp_db_idx++)
            {
                if ((f_db_info_list[tmp_db_idx].is_in_use == TRUE ) && \
                    (f_db_info_list[tmp_db_idx].is_available== FALSE) && \
                    (ESRCH == strstr_s( f_db_info_list[tmp_db_idx].db_name, \
                    MHSI_MAX_FILE_NAME_LENGTH, \
                    DIRECTORY_DB_FILE_NAME_PREFIX, \
                    strlen(DIRECTORY_DB_FILE_NAME_PREFIX), \
                    &sub_string) && (!sub_string)))
                {
                    EPGE_DBG(("REF Response deleting DB %s", \
                        f_db_info_list[tmp_db_idx].db_name));
                    DeleteDBFile(f_db_info_list[tmp_db_idx].db_name,
                        MGW_DCMP_STORAGE_PATH);
                    /*Remove DB info from global list and notify to clients*/
                    memset_s((void *)f_db_info_list[tmp_db_idx].db_name,
                        MHSI_MAX_FILE_NAME_LENGTH, 0x00, MHSI_MAX_FILE_NAME_LENGTH);
                    f_db_info_list[tmp_db_idx].is_in_use = FALSE;
                    f_db_info_list[tmp_db_idx].db_type = IBSI_DIR_DB_BASIC;
                }
                else if (f_db_info_list[tmp_db_idx].is_in_use == TRUE )
                {
                    /*Resetting this flag (is_available) here since the same
                    flag will be used for next REF response*/
                    f_db_info_list[tmp_db_idx].is_available = FALSE;
                }
            }
        }
        for (db_idx = 0; db_idx < acquired_db_count; db_idx++)
        {
            if (temp_db_name_list[db_idx].notify_client == TRUE)
            {
                IBSI_NotifyDBStatusUpdate(temp_db_name_list[db_idx].db_name, IBSI_DB_OPEN, \
                    temp_db_name_list[db_idx].db_type );
                EPGE_DBG(("Client Notified for %s DB Type=%s", temp_db_name_list[db_idx].db_name, \
                        (temp_db_name_list[db_idx].db_type == IBSI_DIR_DB_BASIC) ? "BASIC" : "RMD"));
            }
        }
    }while(FALSE);

    if (temp_db_name_list)
    {
        APIFree(temp_db_name_list);
    }
    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(root_obj);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    EPGE_DBG(("ParseJsonBufferAndFetchDB : return : status = 0x%x", status));
    return status;
}

static SYSTEM_STATUS ParseXMPPJsonBufferAndFetchDB(void * buffer)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_JSON_Item json_array_item = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = {0};
    char db_status[MGW_DB_INFO_PARAM_STRING_LENGTH] = {0};
    char db_type[MGW_DB_INFO_PARAM_STRING_LENGTH] = {0};
    char db_source[MGW_DB_INFO_PARAM_STRING_LENGTH] = {0};
    char *sub_string = NULL;
    uint32_t array_size = 0;
    uint32_t db_idx = 0;
    uint32_t current_db_idx = 0;
    int str_operation_ret_status = EOK;

    EPGE_DBG(("ParseXMPPJsonBufferAndFetchDB"));

    do
    {
        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("VWSS_UTIL_InitSystemUtilJson error, body=%s, %p",\
                buffer, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        EPGE_DBG(("VWSS_UTIL_InitSystemUtilJson: [%s]", \
            SYSTEMUTIL_JSON_Print(root_obj,ctx)));

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                root_obj, MW_API_DBINFO_AVAILABLE_DBS, (void *)&json_item)))
        {
            EPGE_ERROR_DBG(("Available DB Info param not found"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        array_size = SYSTEMUTIL_JSON_Array_GetSize(json_item);
        if (array_size == 0)
        {
            EPGE_ERROR_DBG(("Available DB Info array size is zero"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        for (db_idx = 0; db_idx < array_size; db_idx++)
        {
            json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json_item, db_idx);
            if (NULL != json_array_item)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array_item, MW_API_DBINFO_DB_NAME, (void *)&db_name)))
                {
                    EPGE_ERROR_DBG(("DB name info is not available in payload"));
                }
                else
                {
                    EPGE_DBG(("XMPP DB name in payload = %s", db_name));
                }

                if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array_item, MW_API_DBINFO_DB_STATUS, (void *)&db_status)))
                {
                    EPGE_ERROR_DBG(("DB Acquisition status is not available in payload"));
                }
                else
                {
                    EPGE_DBG(("XMPP DB Acquisition status is in payload = %s", \
                        db_status));
                }

                if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                    json_array_item, MW_API_DBINFO_DB_TYPE, (void *)&db_type)))
                {
                    EPGE_ERROR_DBG(("DB Type is not available in payload"));
                }
                else
                {
                    EPGE_DBG(("XMPP DB Type status is in payload = %s", db_type));
                }
                if (ERR_IS_OK(strcmp_s((char*)db_type, \
                    MGW_DB_INFO_PARAM_STRING_LENGTH, MW_API_DBINFO_DB_TYPE_SERVICE, \
                    &str_operation_ret_status)) && (!str_operation_ret_status))
                {
                    if (ERR_IS_OK(strcmp_s((char*)db_status, \
                        MGW_DB_INFO_PARAM_STRING_LENGTH, \
                        MW_API_DBINFO_DB_STATUS_ACQUIRED, \
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        /* Dowload Service DB.*/
                        EPGE_DBG(("Downloading Service DB %s at %s",
                                                db_name, MGW_RAM_STORAGE_PATH));
                        status = HTTPCurlDownload(db_name, MGW_RAM_STORAGE_PATH);
                        if (status != OK)
                        {
                            EPGE_ERROR_DBG(("%s download failed",
                                DB_IBSI_SERVICE_DB_NAME));
                        }
                        else
                        {
                            /* GW's favourites and blocked channels are displayed
                            in IPC while copyig DB from gateway to IPC.For avoiding
                            that, overwriting NVRAM data (favourites and
                            blocked channels) in db to maintain favourites and
                            blocked channels separately in IPC*/
                            if (SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(
                                    json_array_item, MW_API_DBINFO_DB_SOURCE_NAME, (void *)&db_source)))
                            {
                                /*Send LTV notification to UI on service db update upon NIT/BAT update*/
                                if (ERR_IS_OK(strcmp_s((char*)db_source, \
                                        MGW_DB_INFO_PARAM_STRING_LENGTH, \
                                        MW_API_DBINFO_DB_SOURCE_SDT, \
                                        &str_operation_ret_status)) && (!str_operation_ret_status))
                                {
                                    UpdateServiceDB(FALSE);
                                }
                                else
                                {
                                    UpdateServiceDB(TRUE);
                                }
                            }
                            UpdateFavouriteChannelsFromNvramToDB();
                            UpdateBlockedChannelsFromNvramToDB();
                        }
                        /*Fetch the fresh DB list from the GW and depends upon
                        the differnce between the gloabl list in IPC and new
                        list download or delete the dbs in IPC*/
                        FetchDBInfo(TRUE);
                    }
                }
                else if (EOK == strstr_s( db_name, IBSI_MAX_FILE_NAME_LENGTH, \
                        DIRECTORY_DB_FILE_NAME_PREFIX, \
                        strlen(DIRECTORY_DB_FILE_NAME_PREFIX),
                        &sub_string) && (sub_string))
                    {
                    if (ERR_IS_OK(strcmp_s((char*)db_status, \
                        MGW_DB_INFO_PARAM_STRING_LENGTH, \
                        MW_API_DBINFO_DB_STATUS_ACQUIRED, \
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        /* Download Directory DB */
                        EPGE_DBG(("Downloading Directory DB  %s at %s", \
                            db_name, MGW_DCMP_STORAGE_PATH));
                        status = HTTPCurlDownload(db_name, MGW_DCMP_STORAGE_PATH);
                        if (status != OK)
                        {
                            EPGE_ERROR_DBG(("%s download failed", db_name));
                        }
                        else
                        {
                            for (current_db_idx = 0; \
                                 current_db_idx < MGW_MAX_NUMBER_OF_DB_FILES; \
                                 current_db_idx++)
                            {
                                if (f_db_info_list[current_db_idx].is_in_use == FALSE)
                                {
                                    /*Copy DB info to global list and notify to clients*/
                                    strcpy_s ((char *)f_db_info_list[current_db_idx].db_name, \
                                        MHSI_MAX_FILE_NAME_LENGTH, (const char *) db_name);
                                    if (ERR_IS_OK(strcmp_s((char*)db_type, \
                                        MGW_DB_INFO_PARAM_STRING_LENGTH, \
                                        MW_API_DBINFO_DB_TYPE_RMD, \
                                        &str_operation_ret_status)) \
                                        && (!str_operation_ret_status))
                                    {
                                        f_db_info_list[current_db_idx].db_type \
                                            =IBSI_DIR_DB_RMD;
                                    }
                                    else
                                    {
                                        f_db_info_list[current_db_idx].db_type \
                                            =IBSI_DIR_DB_BASIC;
                                    }
                                    f_db_info_list[current_db_idx].is_in_use = TRUE;
                                    f_db_info_list[current_db_idx].is_available = FALSE;
                                    EPGE_DBG(("XMPP Response updated Dir DB %s in global list", \
                                        db_name));
                                    IBSI_NotifyDBStatusUpdate(db_name, IBSI_DB_OPEN,
                                            f_db_info_list[current_db_idx].db_type);
                                    break;
                                }
                            }
                        }
                    }
                    else if (ERR_IS_OK(strcmp_s((char*)db_status, \
                        MGW_DB_INFO_PARAM_STRING_LENGTH, MW_API_DBINFO_DB_STATUS_DELETED, \
                        &str_operation_ret_status)) && (!str_operation_ret_status))
                    {
                        EPGE_DBG(("XMPP Response Deleting DB %s", db_name));
                        DeleteDBFile(db_name, MGW_DCMP_STORAGE_PATH);
                        for (current_db_idx = 0; \
                             current_db_idx < MGW_MAX_NUMBER_OF_DB_FILES; \
                             current_db_idx++)
                        {
                            if ((f_db_info_list[current_db_idx].is_in_use == TRUE) && \
                                (ERR_IS_OK(strcmp_s((char*)f_db_info_list[current_db_idx].db_name, \
                                IBSI_MAX_FILE_NAME_LENGTH, db_name, \
                                &str_operation_ret_status)) && (!str_operation_ret_status)))
                            {
                                EPGE_DBG(("XMPP Response deleting DB %s in global list", db_name));
                                /*removing DB info from global list and notify to clients*/
                                memset_s((void *)f_db_info_list[current_db_idx].db_name,
                                    MHSI_MAX_FILE_NAME_LENGTH, 0x00, MHSI_MAX_FILE_NAME_LENGTH);
                                f_db_info_list[current_db_idx].is_in_use = FALSE;
                                f_db_info_list[current_db_idx].is_available = FALSE;
                                f_db_info_list[current_db_idx].db_type = IBSI_DIR_DB_BASIC;
                                if (ERR_IS_OK(strcmp_s((char*)db_type, \
                                        MGW_DB_INFO_PARAM_STRING_LENGTH, \
                                        MW_API_DBINFO_DB_TYPE_RMD, \
                                        &str_operation_ret_status)) \
                                        && (!str_operation_ret_status))
                                {
                                    IBSI_NotifyDBStatusUpdate(db_name, \
                                        IBSI_DB_CLOSE, IBSI_DIR_DB_RMD);
                                }
                                else
                                {
                                    IBSI_NotifyDBStatusUpdate(db_name, \
                                        IBSI_DB_CLOSE, IBSI_DIR_DB_BASIC);
                                }
                                break;
                            }
                        }
                    }
                }
                else
                {
                    /*Fetch the fresh DB list from the GW and depends upon the
                    differnce between the gloabl list in IPC and new list
                    download or delete the dbs in IPC*/
                    FetchDBInfo(TRUE);
                }
            }
        }
    }while(FALSE);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(root_obj);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    EPGE_DBG(("ParseXMPPJsonBufferAndFetchDB : return : status = 0x%x", status));
    return status;
}

static void DeleteAllCurrentDBList(void)
{
    uint32_t db_idx = 0;
    char *sub_string = NULL;

    if (f_db_info_list)
    {
        for (db_idx = 0; db_idx < MGW_MAX_NUMBER_OF_DB_FILES; db_idx++)
        {
            if (f_db_info_list[db_idx].is_in_use == TRUE)
            {
                EPGE_DBG(("MGW Connect deleting DBs %s", f_db_info_list[db_idx].db_name));
                DeleteDBFile(f_db_info_list[db_idx].db_name, MGW_DCMP_STORAGE_PATH);
                /* If the deleted DB file is directory DB then
                notify to the clients about it*/
                if (EOK == strstr_s( f_db_info_list[db_idx].db_name, MHSI_MAX_FILE_NAME_LENGTH, \
                    DIRECTORY_DB_FILE_NAME_PREFIX, strlen(DIRECTORY_DB_FILE_NAME_PREFIX), \
                    &sub_string) && (sub_string))
                {
                    IBSI_NotifyDBStatusUpdate( f_db_info_list[db_idx].db_name, IBSI_DB_CLOSE, \
                        f_db_info_list[db_idx].db_type);
                }
            }
        }
        APIFree(f_db_info_list);
        f_db_info_list = NULL;
    }
}

static void DeleteDBFile(char* file_name, char *db_path)
{
    char out_filename[FILENAME_MAX] = {0};

    sprintf((char*)out_filename,"%s%s%s", MGW_TEMP_STORAGE_PATH, db_path, file_name);

    if(OK == unlink(out_filename))
    {
        EPGE_DBG(("Unlink success for file = %s", file_name));
    }
    else
    {
        /* Check if the failure is because of other than "file not present" */
        if (errno != ENOENT)
        {
            EPGE_ERROR_DBG(("Unlink Failed for %s status errno: 0x%x",
                out_filename, errno));
        }
        else
        {
            EPGE_ERROR_DBG(("Unlink Failed for %s because the file is already deleted",
                out_filename));
        }
    }
}

#if defined(ENABLE_MGW_IPC_TIME_SUPPORT)&&defined(ENABLE_IP_CLIENT_ONEWAY)
static STATUS MGWClientGetTimeFromGw(NAV_UBYTE *dev_ip_address, NAV_ULONG device_number)
{
    VWSC_SERVER_t *server = NULL;
    char url[MGWCLIENT_SERVICE_URL_MAX_LEN]={0};
    STATUS status = OK;

    /* Update all the related components with the IP address */
    UpdateMgwIPAddress(dev_ip_address);
    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_GATEWAY);

    snprintf((char*)url, MGWCLIENT_SERVICE_URL_MAX_LEN, "%s://%s:%u/%s/%s/%s"
                    , server->scheme
                    , dev_ip_address
                    , server->portnum
                    , MW_REQUEST_API_STARTS_WITH
                    , MW_REQUEST_API_CLIENT
                    , MW_REQUEST_API_TIME);

    EPGE_DBG (("MGWClientGetTimeFromGw : get time with URL <%s>", url));

    if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)url,
                                    HttpAsyncNotificationCBForDateAndTime,
                                    HttpWriteCBForDateAndTime,
                                    HttpHeaderCBForDateAndTime,
                                    APPENG_HTTP_REQUEST_METHOD_GET,
                                    device_number,
                                    NULL, 0U, NULL))
    {
        EPGE_ERROR_DBG(("MGWClientGetTimeFromGw : Sending http request failed for time fetch"));
    }

    return status;
}
#endif  /*ENABLE_MGW_IPC_TIME_SUPPORT and ENABLE_IP_CLIENT_ONEWAY*/

#if (defined _DEBUG  || defined WIN32)
static void PrintCurrentDBInfoList()
{
    uint32_t db_idx = 0;

    for (db_idx = 0; db_idx < MGW_MAX_NUMBER_OF_DB_FILES; db_idx++)
    {
        if (f_db_info_list[db_idx].is_in_use == TRUE)
        {
            EPGE_DBG(("DB_INFO_LIST_STATUS{Name=%s Type=%s InUse=%d IsAvailable=%d}",
                f_db_info_list[db_idx].db_name,
                ((f_db_info_list[db_idx].db_type == IBSI_DIR_DB_RMD) ? "RMD" : "BASIC"),
                f_db_info_list[db_idx].is_in_use,
                f_db_info_list[db_idx].is_available));
        }
    }
}
#endif /*(defined _DEBUG  || defined WIN32)*/

#endif /* FEATURE_MGW_CLIENT_DB_DOWNLOAD_SUPPORT */
#endif /* FEATURE_MEDIA_GATEWAY_CLIENT */

