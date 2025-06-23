/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface fot syncing UPM in headend with    *
                         NVRAM                                                *
*  File Name           :  cloud_sync.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  In IVP project a box can be either in Connected mode*
*                       Or in TLC (Temporary Loss of Connection) mode. In both*
*                       modes "Settings" is serviced via dCTAP. In connected  *
*                       mode dCTAP takes care of updating UPM settings but in *
*                       TLC mode it sets the dirty flag in NVRAM. This module *
*                       updates such setting to headend upon gaining network  *
*                       connection.                                           *
*                                                                             *
*                       Supported 'sync' values are defined in                *
*                       code/storage_api/include/storage_api.h:               *
*                       E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK                *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"

#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* Middleware specific headers */
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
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
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
/*clientdef.h dependencies*/
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "networksearch.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "dlna.h"
#include "storage.h"
#include "blocked.h"
#include "streamstate.h"
#include "favourites.h"
#include "dvbsim.h"
#include "epgads.h"
#include "system.h"
#include "gimtypes.h"
#include "onsim.h"
#include "autofav.h"
#include "profile.h"
#include "lpsapi_remotebook.h"
#include "clientdef.h"
#include "appevent.h"
#include "servicequery.h"

/* CMC */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "vwsc_common.h"
#include "vws_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dpp_service_api.h"
#include "service_api.h"
#include "dbsadapter.h"
#include "vwss_sp_common.h"
#include "vwss_sp_util.h"
#include "dp_common.h"
#include "appe_sysutil.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"

#include "cloud_sync.h"
/*For Logger*/
#include "appenglog.h"

#ifdef ENABLE_CLOUD_SYNC
#include "cloudsync.h"
#endif

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CLOUDSYNC_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef IVP_CLOUD_SYNC_DEBUG_WITH_PRINTF
#define EPGE_ERROR_DBG(param)  printf("CloudSync [ERR]: [%s:%d] :",__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
#define EPGE_DBG(param)  printf("CloudSync [DBG]: [%s:%d] :",__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
#endif

/*
#define EPGE_ENTRY_DBG(param)  printf("Entry: %s:%s:%d : ",__FILE__,__FUNCTION__,__LINE__);printf("\n");fflush(stdout);
#define EPGE_EXIT_DBG(param)   printf("Exit: %s:%s:%d :",__FILE__,__FUNCTION__,__LINE__);printf("\n");fflush(stdout);
#define EPGE_ERROR_DBG(param)  printf("ERR: %s:%s:%d :",__FILE__,__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
#define EPGE_DBG(param)        printf("Dbg: %s:%s:%d :",__FILE__,__FUNCTION__,__LINE__); printf param; printf("\n");fflush(stdout);
*/

/*Internal*/
typedef enum _CLOUDSYNC_HTTP_REQ_TYPE
{
 CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET=1,
 CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_PUT,
 CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_GET,
 CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_PUT,
 CLOUDSYNC_HTTP_REQ_TYPE_PREFERENCES_POST,
 CLOUDSYNC_HTTP_REQ_TYPE_DEPLOYMENTMODE_PUT,
 CLOUDSYNC_HTTP_REQ_TYPE_ACTIVE_PROFILE_GET,
 CLOUDSYNC_HTTP_REQ_TYPE_PROFILES_GET,
 CLOUDSYNC_HTTP_REQ_TYPE_AVATAR_GET
}CLOUDSYNC_HTTP_REQ_TYPE;

#define INVALID_BOUQUET_ID              (0xFFFF)
#define INVALID_BOUQUET_VERSION         (0xFF)
#define IS_DEFAULT_PROFILE(X)           (X == 0)
#define IS_EMPTY_CLOUD_PROFILE(X)       (X == '\0')
#define DEFAULT_AVATAR_ID               "DEFAULT"
#define DEFAULT_AVATAR_ID_LEN           (7)

#define USER_PROFILE_FAV_CHANNELID                      "id"
#define USER_PROFILE_CHANNELID                          "channelId"
#define USER_PROFILE_TIMELOCKED                         "isTimeLocked"
#define USER_PROFILE_JSON_FIELD_ACTIVE_USERPROFILE      "activeUserProfile"
#define USER_PROFILE_JSON_FIELD_USER_PROFILE_ID         "userProfileId"
#define USER_PROFILE_JSON_FIELD_USER_PROFILE_SETTINGS   "userProfileSettings"
#define USER_PROFILE_JSON_FIELD_IS_DEFAULT              "isDefault"
#define USER_PROFILE_DISPLAY_NAME                       "displayName"
#define USER_PROFILE_AVATAR_ID                          "avatarId"
#define USER_PROFILE_AVATAR_MEDIA                        "media"
#define USER_PROFILE_AVATAR_URL                          "url"

#define IS_SAME_STR(X,XLEN,Y,YLEN,indicator)    (ERR_IS_OK(strncmp_s((const char *)X,\
                                                    (rsize_t)XLEN, (const char *)Y,\
                                                    (rsize_t)YLEN, &indicator)) && !indicator)

/*Data specific for each request.*/
typedef struct _CLOUDSYNC_USERDATA
{
    CLOUDSYNC_HTTP_REQ_TYPE req_type;
    USHORT              progress;               /*corresponding 'E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK' bit(s)*/
    bool                single_action;          /* FALSE for sync from nwm; TRUE to update single property */
    size_t              response_payload_len;
    size_t              request_payload_offset;
    HTTP_API_Slist_t *  header_list;
    char *              response_payload;       /*payload received in 'CloudSync_HttpWriteCB' callback*/
    char *              request_payload;        /*PUT or POST payload used to make the request. This is
                                                      the payload read in 'AsyncCBForReadPutPayload' for
                                                      PUT requests*/
} CLOUDSYNC_USERDATA;

typedef struct _CLOUDSYNC_PROGRESS
{
    USHORT  nvram_sync_bits;      /*'NVRAM_GENERAL_SETTINGS_EX::cloud_sync_flag' value retrieved from NvRam*/
    USHORT  pending_sync_items;   /*items that are currently being synced*/
    BOOLEAN is_sek_updated;       /* will be true if service key is populated in Service Db */
    BOOLEAN forced_sync;          /*true if sync trigerred by 'AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC' event*/
    BOOLEAN process_pending_sync; /*handles scenario:
                                   *forced sync in progress --> network switch --> nwm notification
                                   *Although a rare scenario, without this box will continue to be in TLC mode.*/
}CLOUDSYNC_PROGRESS;

#define CLOUDSYNC_TIMER_RANGE_CONSTANT  (100) /*Seconds*/
#ifndef CLOUDSYNC_FORCED_SYNC_TIMER_DELAY_IN_MINS
#define CLOUDSYNC_FORCED_SYNC_TIMER_DELAY_IN_MINS (180) /*minutes*/
#endif

#define CLOUDSYNC_DEPMODE_SYNC_TIMER_INITIAL_DELAY_IN_MINS  5
#define CLOUDSYNC_DEPMODE_SYNC_TIMER_DELAY_IN_MINS          10

#define INVALID_CLOUD_SYNC_EVENT   0
#define CLOUD_SETTINGS_URL         "http://localhost:%d/ctap/r1.3.0/userProfiles/me/settings"
#define CLOUD_SETTINGS_FAV_URL     "http://localhost:%d/ctap/r1.3.0/userProfiles/me/settings/favoriteChannels"
#define CLOUD_SETTINGS_BLOCK_URL   "http://localhost:%d/ctap/r1.3.0/userProfiles/me/settings/lockedChannels"
#define CLOUD_SETTINGS_DEPMODE_URL "http://localhost:%d/ctap/r1.3.0/devices/me/settings/deploymentMode"
#define CLOUD_SETTINGS_PROFILE_URL "http://localhost:%d/ctap/r1.3.0/userProfiles"
#define CLOUD_SETTINGS_AVATAR_URL  "http://localhost:%d/ctap/r1.3.0/platform/avatars"
#define CLOUD_SETTINGS_DEVICE_INFO "http://localhost:%d/ctap/r1.3.0/devices/me"

/*Off the 3 sync request payloads , [general settings - favorites channels - blocked channels],
 *blocked channels can potentially have the biggest payload.
 *
 *An example payload containing 1 blocked channel is:
 *
 *[{"channelId":"208","isTimeLocked":false}]
 * payload length = 42 charecters
 *
 *If we extrapolate this to 100 blocked channels, the payload length would be 4,101 charecters
 *which is approximatly 4KB, assuming 3 digit channel numbers. But the max blocked channels is
 *a 'client.h' configuration (EPGE_NV_MAX_BLOCKED_SERVICES), which can be > 100.
 *
 *Currently if payload length >= CS_CLOUD_REQ_BUFFER_MAX_LEN, that request is cancled.
 *TODO: In case this problem needs to be addressed, either (1) limit the number of channels a user
 * can block. or (2) sync blocked channels in smaller cunks until all channels
 * are synced.
 */
#define CS_CLOUD_REQ_BUFFER_MAX_LEN (5*1024)

#define ENABLE_ADULT_FILTER       "true"
#define DISABLE_ADULT_FILTER      "false"

#define MAX_SYNC_PARENTAL_MAPPING_TABLE_SIZE (10)

#define CS_PREFERENCES_SYNC_MASKS(flags) (flags & \
                                                             (E_NV_GSEX_CS_UI_LANG_BIT_MASK | \
                                                              E_NV_GSEX_CS_AUDIO_LANG_BIT_MASK | \
                                                              E_NV_GSEX_CS_SUBTITLE_LANG_BIT_MASK | \
                                                              E_NV_GSEX_CS_SUBTITLE_PRESENT_BIT_MASK | \
                                                              E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK | \
                                                              E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK))

#define DEPLOYMENT_MODE_DTH_STR                   "dth"
#define DEPLOYMENT_MODE_IPMDU_STR                 "ipMDU"
#define DEPLOYMENT_MODE_IPTVUNICAST_STR           "iptvUnicast"

#define JSON_REF_DEVICE_DEPLOYMENT_MODE           "deploymentMode"

#define PERFORM_STANDALONE_UPDATE          0xA5A5

typedef enum _DEPMODE_TIMERSTATUS
{
    DEPMODE_TIMERSTATUS_UNINITIALISED,
    DEPMODE_TIMERSTATUS_RANDOMIZED,
    DEPMODE_TIMERSTATUS_REGULAR
}DEPMODE_TIMERSTATUS;

typedef enum _PROFILE_SYNC_TYPE
{
    PROFILE_SYNC_TYPE_INVALID,
    PROFILE_SYNC_TYPE_GET_ACTIVE_PROFILE,
    PROFILE_SYNC_TYPE_GET_PROFILES,
    PROFILE_SYNC_TYPE_AVATAR_IMAGES
} PROFILE_SYNC_TYPE;

typedef struct _PROFILE_INFO
{
    char    *cloud_profile_id;
    char    *display_name;
    char    *avatar_id;
    bool    is_default;
} PROFILE_INFO;

static UBYTE f_settings_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_fav_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_block_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_deployment_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_get_device_info_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_profile_url[VWS_MAX_URI_LEN] = {0};
static UBYTE f_settings_avatar_url[VWS_MAX_URI_LEN] = {0};
static VWS_NWM_SYNCHRONIZATION_HANDLE f_syncronization_client_handle = VWS_NWM_INVALID_SYNCHRONIZATION_HANDLE;

static CLOUDSYNC_PROGRESS f_sync_progress = {0,0,FALSE,FALSE};
static ULONG f_cloudsync_timer_id = API_TIMER_ID_INVALID;
static ULONG f_depmodesync_timer_id = API_TIMER_ID_INVALID;
static ULONG f_favorite_cloudsync_timer_id = API_TIMER_ID_INVALID;
static DEPMODE_TIMERSTATUS f_depmode_update_delay = DEPMODE_TIMERSTATUS_UNINITIALISED;

static BOOLEAN f_is_random_delay_needed = FALSE;

/* Active user profile id */
static UBYTE f_active_cloud_profile_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)] = {0};
/* Avatar Id of the user for the Avatar image to be downloaded */
static UBYTE f_avatar_id[EPGE_NV_MAX_NUM_USERS][EPGE_NV_MAX_AVATAR_ID] = {0};

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
static USHORT f_bouquet_id = INVALID_BOUQUET_ID;
static UBYTE f_bouquet_version = INVALID_BOUQUET_VERSION;
static DBC_CLIENT_HANDLE f_cloud_sync_client_handle = DP_API_INVALID_HANDLE;

static SYSTEM_STATUS RegisterForSekUpdate(void);
static BOOLEAN DidBATVersionChange(void);
static void SekUpdateCallbackHandler( DBC_CLIENT_HANDLE client_handle,
                                  uint32_t event,
                                  void * payload);
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE */

static void CleanUpUserData(CLOUDSYNC_USERDATA **user_data_ptr_ptr);
static CLOUDSYNC_USERDATA* CreateUserDataBuffer(void);
static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len);
static SYSTEM_STATUS GetParentalRatingThreshold(UBYTE *rating);
static SYSTEMUTIL_JSON_Item GetUserProfileSyncPayload(USHORT *progress);
static SYSTEMUTIL_JSON_Item GetDeploymentmodeSyncPayload(void);
static size_t CloudSync_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static size_t CloudSync_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static void CloudSync_AsyncCB(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data);
static void CheckAndPerformSync(USHORT mandatory_sync_bits);
static void HandleHttpResponse(CLOUDSYNC_USERDATA *user_data);
static SYSTEM_STATUS FormSyncURLs(void);

static size_t AsyncCBForReadPutPayload(char *buffer, size_t size, size_t nitems, void *instream);
static void SyncUserPreferences(void);
static SYSTEM_STATUS UpdateFavOrBlockedChannelsInCloud(_in_ char *payload, _in_ CLOUDSYNC_HTTP_REQ_TYPE req_type);
static void NWMSynchronizationCallback(VWS_NWM_SYNC_EVENT event);
static SYSTEM_STATUS CheckAndAddFavChannelsInNvram(char **cloud_fav_list, SYSTEMUTIL_CTX_Context ctx,
    uint32_t cloud_channels_count, BOOLEAN any_nvram_activity_occured);
static SYSTEM_STATUS CheckAndAddBlockedChannelsInNvram(char **cloud_block_list, SYSTEMUTIL_CTX_Context ctx,
    uint32_t cloud_channels_count, BOOLEAN any_nvram_activity_occured);
static BOOLEAN AddLcnToNvramFavoriteList(_in_ NVRAM_FAVORITE_CHANNEL *nv_fav_channels,_in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram);
static BOOLEAN IsLcnInNvRamFavList(_in_ NVRAM_FAVORITE_CHANNEL *nv_fav_channels,_in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram);
static BOOLEAN AddLcnToNvramBlockedList(_in_ NVRAM_BLOCKED_CHANNEL *nv_block_channels,_in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram);
static BOOLEAN IsLcnInNvRamBlockedList(_in_ NVRAM_BLOCKED_CHANNEL *nv_block_channels,_in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram);
int32_t ChannelNodeDataMatchKeyFunc(const void *data, const void *key);
static SYSTEM_STATUS ParseCloudPayloadAndProcessSyncRequest(char *buffer, size_t buffer_len,
                            char **channels_payload, CLOUDSYNC_HTTP_REQ_TYPE req_type);
static STATUS PostSelfCloudSyncEvent(ULONG event);
static ULONG FindPendingItemToBeSyncedToCloud(void);
static void CleanUpJsonItem(_in_ SYSTEMUTIL_JSON_Item cloud_channel_array,
                            _in_ SYSTEMUTIL_JSON_Item combined_channel_array,
                            _in_ SYSTEMUTIL_DLIST_List_t list);
static SYSTEM_STATUS AddFavChannelsFromNVRAMToCloudList(SYSTEMUTIL_DLIST_List_t list,
                                SYSTEMUTIL_CTX_Context ctx, BOOLEAN *is_item_added_to_list);
static SYSTEM_STATUS AddBlockChannelsFromNVRAMToCloudList(SYSTEMUTIL_DLIST_List_t list,
                                SYSTEMUTIL_CTX_Context ctx, BOOLEAN *is_item_added_to_list);
static SYSTEM_STATUS ProcessFavoriteChannelsSyncRequest(SYSTEMUTIL_DLIST_List_t list,
                                                                SYSTEMUTIL_CTX_Context ctx,
                                                                char **cloud_channels_list,
                                                                uint32_t cloud_channels_count,
                                                                char **channels_payload,
                                                                BOOLEAN any_nvram_activity_occured);
static SYSTEM_STATUS ProcessBlockedChannelsSyncRequest(SYSTEMUTIL_DLIST_List_t list,
                                                                SYSTEMUTIL_CTX_Context ctx,
                                                                char **cloud_channels_list,
                                                                uint32_t cloud_channels_count,
                                                                char **channels_payload,
                                                                BOOLEAN any_nvram_activity_occured);
static SYSTEMUTIL_JSON_Item PrepareFavoriteChannelsCloudPayload(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item PrepareBlockedChannelsCloudPayload(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx);
static SYSTEM_STATUS AddItemToCloudList(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx, char *item_value);
static STATUS UpdateSyncProgress(USHORT sync_flag);
static BOOLEAN IsSystemStatusOK(uint32_t status);

static void GetCurrentTunedLiveChannel(_out_ USHORT *current_ch_lcn);

static void NotifySyncCompletion(BOOLEAN start_timer);
static void AttemptNextStep(BOOLEAN abort, BOOLEAN update_nvram, BOOLEAN attempt_next, USHORT sync_flag);
static STATUS RandomRetryTimerExpiryCallback(TAG param);
static STATUS DepmodeRetryTimerExpiryCallback(TAG param);
static void StartRandomForcedSyncTimer(void);
static void StopRandomForcedSyncTimer(void);
static void PerformForcedSync(USHORT sync_bits);
static void SetSrandSeed(void);
static void StartDeploymentModeSyncTimer(void);
static void StartRandomFavoriteCloudSyncTimer(TAG is_force_sync);
static STATUS RandomCloudSyncTimerElapsed(TAG param);
static void SetRandomCloudSyncNeed(BOOLEAN flag);
static BOOLEAN GetRandomCloudSyncNeed(void);
static void SyncProfiles(_in_ PROFILE_SYNC_TYPE profile_type);
static void AddAvatarImageToDownload(_in_ USHORT user_id,
                    _in_ UBYTE *avatar_file_name, _in_ UBYTE *nv_avatar_id,
                    _in_ UBYTE *cloud_avatar_id);

/*Internal functions*/
static BOOLEAN IsSystemStatusOK(uint32_t status)
{/*SYSTEM_STATUS_IS_OK(status) fails for 'SYSTEM_STATUS_NOT_OK' hence this utility.*/
    BOOLEAN ret = FALSE;

    if(SYSTEM_STATUS_NOT_OK != status && SYSTEM_STATUS_IS_OK(status))
    {
        ret = TRUE;
    }

    EPGE_DBG(("IsSystemStatusOK %d", ret));
    return ret;
}

static void CleanUpUserData(CLOUDSYNC_USERDATA **user_data_ptr_ptr)
{
    CLOUDSYNC_USERDATA *user_data = NULL;

    EPGE_ENTRY_DBG(("CleanUpUserData"));

    if (!user_data_ptr_ptr || !(user_data = *user_data_ptr_ptr))
    {
        EPGE_ERROR_DBG(("NULL input, ignoring silently."));
    }
    else
    {
        if(user_data->header_list)
        {
            HTTP_API_SlistFreeAll(user_data->header_list);
            user_data->header_list = NULL;
        }
        if(user_data->response_payload)
        {
            APIFree(user_data->response_payload);
            user_data->response_payload = NULL;
        }
        if(user_data->request_payload)
        {
            APPENGINE_GetSysUtilContext()->freeFn(user_data->request_payload);
            user_data->request_payload = NULL;
        }

        APIFree(user_data);
        user_data = NULL;
        *user_data_ptr_ptr = NULL;
        EPGE_DBG(("cleaned up user data buffer"));
    }

    EPGE_EXIT_DBG(("CleanUpUserData"));
}

static CLOUDSYNC_USERDATA* CreateUserDataBuffer()
{
    CLOUDSYNC_USERDATA *user_data = NULL;

    EPGE_ENTRY_DBG(("CreateUserDataBuffer"));

    user_data = APIMalloc(sizeof(CLOUDSYNC_USERDATA));
    if(user_data)
    {
        memset_s(user_data, sizeof(CLOUDSYNC_USERDATA), 0x0, sizeof(CLOUDSYNC_USERDATA));
    }

    EPGE_DBG(("CreateUserDataBuffer user_data ptr [0x%p]",user_data));
    EPGE_EXIT_DBG(("CreateUserDataBuffer"));
    return user_data;
}

static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len)
{
    USHORT count = 0U;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Slist_t *header_list_tmp = NULL;

    EPGE_ENTRY_DBG(("CreateSlist"));

    for(;count < headers_len;count++)
    {
        header_list_tmp = header_list;
        if(!(header_list = HTTP_API_SlistAppend(header_list,headers[count])))
        {
            /*its OK to pass NULL, its handled gracefully.*/
            HTTP_API_SlistFreeAll(header_list_tmp);
            header_list_tmp = NULL;
            EPGE_ERROR_DBG(("HTTP_API_SlistAppend failed for header : %s",headers[count]));
            break;
        }
    }

    EPGE_DBG(("CreateSlist ptr [0x%p]",header_list));
    EPGE_EXIT_DBG(("CreateSlist"));

    return header_list;
}

/*Helper functions to get data to form JSON payload*/
static SYSTEM_STATUS GetParentalRatingThreshold(_out_ UBYTE *rating)
{
    SYSTEM_STATUS status = ERROR; /* 500 INT_SERVER_ERROR */
    UBYTE       max_rating  = CLIENT_GetMaxParentalRatingValue();
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STORAGE_PARENTAL_SETTINGS parental_settings = {0};
#ifdef ALIGN_WITH_OVP
    USHORT ivp_parental_values[MAX_SYNC_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT card_parental_values[MAX_SYNC_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT size = MAX_SYNC_PARENTAL_MAPPING_TABLE_SIZE;
    USHORT loop_index = 0;
    STATUS client_ret_status = ERROR;
#endif /* ALIGN_WITH_OVP */

    EPGE_ENTRY_DBG(("GetParentalRatingThreshold"));

    if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
    {
        if (OK == (status =  STORAGE_API_GetParentalSettings(&parental_settings)))
        {
            *rating = parental_settings.parental_rating;
            status = OK;
        }
    }
    else
    {
        gca_status = APICaUserGetParentalRating(CA_SUPER_USER_ID, rating);
        if (gca_status == GCA_OK)
        {
            status = OK;
        }
        else if (gca_status == GCA_CARD_NOT_INSERTED || gca_status == GCA_CARD_ERROR
            || gca_status == GCA_CARD_NOT_VALID || gca_status == GCA_CARD_NOT_READY_YET)
        {
            /* If Card related error, then send 403 CA_ERROR */
            status = ERROR;
            EPGE_ERROR_DBG(("Getting Parental rating threshold from CA got Failed"));
        }
    }

    if (*rating > max_rating)
    {
        *rating = max_rating;
    }

#ifdef ALIGN_WITH_OVP
    if(status == OK)
    {
        client_ret_status = CLIENT_GetIvpParentalMappingTable((USHORT *)ivp_parental_values, (USHORT *)card_parental_values, &size);
        if((client_ret_status == OK) && size)
        {
            for(loop_index = 0;loop_index < size; loop_index++)
            {
                if(card_parental_values[loop_index] == *rating)
                {
                    *rating = (UBYTE)ivp_parental_values[loop_index];
                    break;
                }
            }
        }
    }
#endif /* ALIGN_WITH_OVP */

    return status;
}

static SYSTEMUTIL_JSON_Item GetDeploymentmodeSyncPayload(void)
{
    STATUS status = OK;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    USHORT  num_of_front_end = 0;
    USHORT  front_end_indx = 0;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();
    SYSTEMUTIL_JSON_Item item = NULL;
    SYSTEMUTIL_JSON_Item settings = NULL;

    EPGE_ENTRY_DBG(("GetDeploymentmodeSyncPayload"));

    settings = SYSTEMUTIL_JSON_Item_CreateObject(sysutil_ctx);
    if(!settings)
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Item_CreateObject failed."));
        return NULL;
    }

    status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);

    if(status == OK)
    {
        if(num_of_front_end > MAX_SUPPORTED_FRONT_ENDS)
        {
            EPGE_ERROR_DBG((" FAILED IN ENGAPIStorageGetFrontEndTypes; num_of_front_end > MAX_SUPPORTED_FRONT_ENDS"));
            SYSTEMUTIL_JSON_Item_Delete(settings);
            return NULL;
        }
        else
        {
            if(front_end_types[front_end_indx] == SATELLITE_FRONTEND)
            {
                item = SYSTEMUTIL_JSON_Item_CreateString(DEPLOYMENT_MODE_DTH_STR, sysutil_ctx);
            }

            if(front_end_types[front_end_indx] == IP_FRONTEND)
            {
                item = SYSTEMUTIL_JSON_Item_CreateString(DEPLOYMENT_MODE_IPMDU_STR, sysutil_ctx);
            }

            if(front_end_types[front_end_indx] == OTT_FRONTEND)
            {
                item = SYSTEMUTIL_JSON_Item_CreateString(DEPLOYMENT_MODE_IPTVUNICAST_STR, sysutil_ctx);
            }

        }

        if (SYSTEMUTIL_JSON_Object_AddItem(settings, JSON_REF_DEVICE_DEPLOYMENT_MODE, item) != SYSTEMUTIL_STATUS_OK)
        {
            EPGE_ERROR_DBG(("Failed to add the depmode object; possible memory allocation failure"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetFrontEndTypes failed. status %d",status));
        /*removing language bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK);
        status = OK;
    }


    EPGE_DBG(("deploymentmode - json item ref 0x[%p]",settings));
    EPGE_EXIT_DBG(("GetDeploymentmodeSyncPayload"));
    return settings;
}

/*Helper functions to form JSON payload*/
static SYSTEMUTIL_JSON_Item GetUserProfileSyncPayload(USHORT *progress)
{
    STATUS status = OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx = APPENGINE_GetSysUtilContext();
    SYSTEMUTIL_JSON_Item item = NULL;
    SYSTEMUTIL_JSON_Item settings = NULL;
    NVRAM_GENERAL_SETTINGS nvram_data = {0};
    STORAGE_ADULT_FILTER_SETTINGS adult_filter = {0};
    UBYTE language[LANG_CODE_STR_LEN+1] = {0};
    ISO639 iso_lang = {{0}};
    UBYTE ubyte_value = 0;
    UBYTE num_as_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    USHORT sync_flags = CS_PREFERENCES_SYNC_MASKS(f_sync_progress.pending_sync_items);

    EPGE_ENTRY_DBG(("GetUserProfileSyncPayload"));

    EPGE_DBG(("sync flags 0x%x",sync_flags));
    settings = SYSTEMUTIL_JSON_Item_CreateObject(sysutil_ctx);
    if(!settings)
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Item_CreateObject failed."));
        return NULL;
    }

    if ((E_NV_GSEX_CS_UI_LANG_BIT_MASK & sync_flags) &&
        OK  == (status = STORAGE_API_GetGeneralSettings(&nvram_data)))
    {
        strncpy_s((char *)language, LANG_CODE_STR_LEN+1, (const char *)nvram_data.box_language.lang, sizeof(nvram_data.box_language.lang));
        item = SYSTEMUTIL_JSON_Item_CreateString((const char *)language, sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"uiLanguage",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetGeneralSettings failed. status %d",status));
        /*removing language bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_UI_LANG_BIT_MASK);
        status = OK;
    }

    if((E_NV_GSEX_CS_AUDIO_LANG_BIT_MASK & sync_flags) &&
        OK == (status = ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_AUDIO,
             PREF1_LANG, &iso_lang)))
    {
        strncpy_s((char *)language, LANG_CODE_STR_LEN+1,
                    (const char *)iso_lang.lang, sizeof(iso_lang.lang));
        item = SYSTEMUTIL_JSON_Item_CreateString((const char *)language, sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"audioLanguage",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetPreferenceLanguage for audio lang failed. status %d",status));
        /*removing audio language bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_AUDIO_LANG_BIT_MASK);
        status = OK;
    }

    if((E_NV_GSEX_CS_SUBTITLE_LANG_BIT_MASK & sync_flags) &&
        OK == (status = ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_SUBTITLE,
             PREF1_LANG, &iso_lang)))
    {
        strncpy_s((char *)language, LANG_CODE_STR_LEN+1,
            (const char *)iso_lang.lang, sizeof(iso_lang.lang));
        item = SYSTEMUTIL_JSON_Item_CreateString((const char *)language, sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"subtitlesLanguage",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetPreferenceLanguage failed for subtitle lang. status %d",status));
        /*removing subtitle language bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_SUBTITLE_LANG_BIT_MASK);
        status = OK;
    }

    if((E_NV_GSEX_CS_SUBTITLE_PRESENT_BIT_MASK & sync_flags) &&
        OK == (status = ENGAPIStorageGetSubtitlePreference((SUBTITLE_USER_PREF *)&ubyte_value)))
    {
        item = SYSTEMUTIL_JSON_Item_CreateBool((bool)ubyte_value, sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"presentSubtitles",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetSubtitlePreference failed. status %d",status));
        /*removing subtitle preferences bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_SUBTITLE_PRESENT_BIT_MASK);
        status = OK;
    }

    if ((E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK & sync_flags) &&
        OK == (status = ENGAPIStorageGetAdultFilterSetting(&adult_filter)))
    {
        /*CTAP takes value as  string , so need to convert boolean to string*/
        item = SYSTEMUTIL_JSON_Item_CreateString((const char *)((adult_filter.is_adult_filter_enabled) ?
            ENABLE_ADULT_FILTER: DISABLE_ADULT_FILTER) , sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"adultFilteringEnabled",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStorageGetAdultFilterSetting failed. status %d",status));
        /*removing adult filter bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_ADULT_FILTER_BIT_MASK);
        status = OK;
    }

    if ((E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK & sync_flags) &&
        OK == (status = GetParentalRatingThreshold(&ubyte_value)))
    {
        SHORT_INT_TO_STRING(num_as_str,ubyte_value);
        item = SYSTEMUTIL_JSON_Item_CreateString((const char *)num_as_str, sysutil_ctx);
        SYSTEMUTIL_JSON_Object_AddItem(settings,"parentalRatingThreshold",item);
        item = NULL;
    }
    else if (OK != status)
    {
        EPGE_ERROR_DBG(("GetParentalRatingThreshold failed. status %d",status));
        /*removing parental rating bit from f_sync_progress*/
        UpdateSyncProgress(E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK);
        status = OK;
    }

    /*Some (or all) of the Engine API's may have failed resulting in the
     *re-setting of some (or all) of the pending sync bits. Reading them again to
     *get accurate value. The nvRam bits are unchanged.
     */
    sync_flags = CS_PREFERENCES_SYNC_MASKS(f_sync_progress.pending_sync_items);
    if(!sync_flags)
    {
        SYSTEMUTIL_JSON_Item_Delete(settings);
        settings = NULL;
        EPGE_ERROR_DBG(("Failed to form any general settings payload, returning NULL."));
    }
    *progress = sync_flags;

    EPGE_DBG(("general settings - sync bits 0x%x, json item ref 0x[%p]",*progress,settings));
    EPGE_EXIT_DBG(("GetUserProfileSyncPayload"));
    return settings;
}

static SYSTEMUTIL_JSON_Item PrepareFavoriteChannelsCloudPayload(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item item = NULL;
    SYSTEMUTIL_JSON_Item settings = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    const char *nvalue = NULL;

    EPGE_ENTRY_DBG(("PrepareFavoriteChannelsCloudPayload"));

    node = SYSTEMUTIL_DLIST_First(list);
    if(node)
    {
        settings = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(!settings)
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Item_CreateArray failed."));
            return NULL;
        }

        while(node)
        {
            nvalue = (const char *)SYSTEMUTIL_DLIST_NodeGet(node);
            EPGE_DBG(("list itme value : %s",nvalue));
            item = SYSTEMUTIL_JSON_Item_CreateString(nvalue, ctx);
            EPGE_DBG(("systemct string ref : %p",item));
            SYSTEMUTIL_JSON_Array_AddItem(settings,item);
            node = SYSTEMUTIL_DLIST_Next(list,node);
        }
    }
    EPGE_EXIT_DBG(("PrepareFavoriteChannelsCloudPayload"));
    return settings;
}

static SYSTEMUTIL_JSON_Item PrepareBlockedChannelsCloudPayload(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item ch_item = NULL;
    SYSTEMUTIL_JSON_Item time_item = NULL;
    SYSTEMUTIL_JSON_Item settings = NULL;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    const char *nvalue = NULL;

    EPGE_ENTRY_DBG(("PrepareBlockedChannelsCloudPayload"));

    node = SYSTEMUTIL_DLIST_First(list);
    if(node)
    {
        settings = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(!settings)
        {
            EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Item_CreateArray failed."));
            return NULL;
        }

        while(node)
        {
            nvalue = (const char *)SYSTEMUTIL_DLIST_NodeGet(node);
            EPGE_DBG(("list itme value : %s",nvalue));

            json_object = SYSTEMUTIL_JSON_Item_CreateObject(ctx);

            ch_item = SYSTEMUTIL_JSON_Item_CreateString(nvalue, ctx);
            SYSTEMUTIL_JSON_Object_AddItem(json_object, USER_PROFILE_CHANNELID, ch_item);

            time_item = SYSTEMUTIL_JSON_Item_CreateBool(false, ctx);
            SYSTEMUTIL_JSON_Object_AddItem(json_object, USER_PROFILE_TIMELOCKED, time_item);

            SYSTEMUTIL_JSON_Array_AddItem(settings,json_object);
            node = SYSTEMUTIL_DLIST_Next(list,node);
        }
    }
    EPGE_EXIT_DBG(("PrepareBlockedChannelsCloudPayload"));
    return settings;
}

static SYSTEM_STATUS AddFavChannelsFromNVRAMToCloudList(SYSTEMUTIL_DLIST_List_t list,
                            SYSTEMUTIL_CTX_Context ctx, BOOLEAN *is_item_added_to_list)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS api_status = DP_API_STATUS_NOT_OK;
    USHORT ser_index = 0;
    char service_key[MAX_TEMP_STRING_LENGTH] = {0U};
    char *list_item = NULL;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    EPGE_ENTRY_DBG(("AddFavChannelsFromNVRAMToCloudList"));

    if(OK != STORAGE_API_GetFavoriteList(fav_channels))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetFavoriteList failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        for(; ser_index < EPGE_NV_MAX_FAV_SERVICES; ser_index++)
        {
            if(fav_channels[ser_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            {
                EPGE_DBG(("Getting service key for LCN %d", fav_channels[ser_index].pseudo_ch));
                api_status = DPPService_API_GetServiceKeyByLCN(fav_channels[ser_index].pseudo_ch,
                                                            service_key);
                /* serviceKey may miss out for few services, hence instead of breaking
                   the loop, continuing to update other services which has serviceKey.
                DP_API_STATUS_NO_DATA         : returned if LCN is not present in Service Db
                DP_API_STATUS_NOT_INITIALIZED : returned if LCN is present but serviceKey is NULL in Service Db */
                if((DP_API_STATUS_NO_DATA == api_status) || (DP_API_STATUS_NOT_INITIALIZED == api_status))
                {
                    EPGE_DBG(("LCN %d was most likely removed by the broadcaster. Ignoring it.",
                                fav_channels[ser_index].pseudo_ch));
                    continue;
                }
                else if(DP_API_STATUS_OK != api_status)
                {
                    EPGE_ERROR_DBG(("failed to convert LCN to service key. status 0x%x LCN %d", api_status,fav_channels[ser_index].pseudo_ch));
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
                else if(!SYSTEMUTIL_DLIST_Find(list,(const void *)service_key,
                                            ChannelNodeDataMatchKeyFunc))
                {
                    list_item = ctx->allocFn(MAX_TEMP_STRING_LENGTH);
                    if(!list_item)
                    {
                        status = SYSTEM_STATUS_NOT_OK;
                        EPGE_ERROR_DBG(("failed to allocate memory for %s", service_key));
                        break;
                    }
                    else if(EOK != (memcpy_s((void *) list_item, MAX_TEMP_STRING_LENGTH,
                        (const void *) service_key, MAX_TEMP_STRING_LENGTH)))
                    {
                        EPGE_ERROR_DBG(("failed to copy service key to tmp buffer."));
                        status = SYSTEM_STATUS_NOT_OK;
                        ctx->freeFn(list_item);
                        list_item = NULL;
                        break;
                    }
                    else if(!IsSystemStatusOK(api_status = AddItemToCloudList(list, ctx, list_item)))
                    {
                        EPGE_ERROR_DBG(("AddItemToCloudList failed with status 0x%x for %s", api_status,list_item));
                        ctx->freeFn(list_item);
                        list_item = NULL;
                        status = SYSTEM_STATUS_NOT_OK;
                        break;
                    }
                    EPGE_DBG(("Added %s to fav channel list.", list_item));
                    *is_item_added_to_list = TRUE;
                    status = SYSTEM_STATUS_OK;
                }
                else
                {
                    EPGE_DBG(("%s already present in the fav channel list.", service_key));
                    status = SYSTEM_STATUS_OK;
                }
            }
        }
    }
    EPGE_DBG(("AddFavChannelsFromNVRAMToCloudList status 0x%x",status));
    EPGE_EXIT_DBG(("AddFavChannelsFromNVRAMToCloudList"));
    return status;
}

static SYSTEM_STATUS AddBlockChannelsFromNVRAMToCloudList(SYSTEMUTIL_DLIST_List_t list,
                SYSTEMUTIL_CTX_Context ctx, BOOLEAN *is_item_added_to_list)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS api_status = DP_API_STATUS_NOT_OK;
    USHORT ser_index = 0;
    char service_key[MAX_TEMP_STRING_LENGTH] = {0U};
    char *list_item = NULL;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    EPGE_ENTRY_DBG(("AddBlockChannelsFromNVRAMToCloudList"));

    if(OK != STORAGE_API_GetBlockedChannelList(blocked_channels))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetBlockedChannelList failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        for(; ser_index < EPGE_NV_MAX_BLOCKED_SERVICES; ser_index++)
        {
            if(blocked_channels[ser_index].pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
            {
                EPGE_DBG(("Getting service key for LCN %d", blocked_channels[ser_index].pseudo_channel));
                api_status = DPPService_API_GetServiceKeyByLCN(blocked_channels[ser_index].pseudo_channel,
                                                            service_key);
                /* serviceKey may miss out for few services, hence instead of breaking
                   the loop, continuing to update other services which has serviceKey.
                DP_API_STATUS_NO_DATA         : returned if LCN is not present in Service Db
                DP_API_STATUS_NOT_INITIALIZED : returned if LCN is present but serviceKey is NULL in Service Db */
                if((DP_API_STATUS_NO_DATA == api_status) || (DP_API_STATUS_NOT_INITIALIZED == api_status))
                {
                    EPGE_DBG(("LCN %d was most likely removed by the broadcaster. Ignoring it.",
                                blocked_channels[ser_index].pseudo_channel));
                    continue;
                }
                else if(DP_API_STATUS_OK != api_status)
                {
                    EPGE_ERROR_DBG(("failed to convert LCN to service key. status 0x%x LCN %d", api_status,blocked_channels[ser_index].pseudo_channel));
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
                else if(!SYSTEMUTIL_DLIST_Find(list,(const void *)service_key,
                                            ChannelNodeDataMatchKeyFunc))
                {
                    list_item = ctx->allocFn(MAX_TEMP_STRING_LENGTH);
                    if(!list_item)
                    {
                        status = SYSTEM_STATUS_NOT_OK;
                        EPGE_ERROR_DBG(("failed to allocate memory for %s", service_key));
                        break;
                    }
                    else if(EOK != (memcpy_s((void *) list_item, MAX_TEMP_STRING_LENGTH,
                        (const void *) service_key, MAX_TEMP_STRING_LENGTH)))
                    {
                        EPGE_ERROR_DBG(("failed to copy service key to tmp buffer."));
                        status = SYSTEM_STATUS_NOT_OK;
                        ctx->freeFn(list_item);
                        list_item = NULL;
                        break;
                    }
                    else if(!IsSystemStatusOK(api_status = AddItemToCloudList(list, ctx, list_item)))
                    {
                        EPGE_ERROR_DBG(("AddItemToCloudList failed with status 0x%x for %s", api_status,list_item));
                        ctx->freeFn(list_item);
                        list_item = NULL;
                        status = SYSTEM_STATUS_NOT_OK;
                        break;
                    }
                    EPGE_DBG(("Added %s to blocked channel list.", list_item));
                    *is_item_added_to_list = TRUE;
                    status = SYSTEM_STATUS_OK;
                }
                else
                {
                    EPGE_DBG(("%s already present in the blocked channel list.", service_key));
                    status = SYSTEM_STATUS_OK;
                }
            }
        }
    }
    EPGE_DBG(("AddBlockChannelsFromNVRAMToCloudList status 0x%x",status));
    EPGE_EXIT_DBG(("AddBlockChannelsFromNVRAMToCloudList"));
    return status;
}

/*return 0 if data matches key.*/
int32_t ChannelNodeDataMatchKeyFunc(const void *data, const void *key)
{
    int32_t match_status = 0;
    EPGE_ENTRY_DBG(("ChannelNodeDataMatchKeyFunc"));
    if(data && key)
    {
        match_status = 1;
        strcmp_s((const char *)key, VWS_MAX_STRING_LENGTH,
                    (const char *)data, &match_status);
    }
    EPGE_DBG(("comparing %s and %s, status %d",(char*)data,(char*)key,match_status));
    EPGE_EXIT_DBG(("ChannelNodeDataMatchKeyFunc"));
    return match_status;
}

static SYSTEM_STATUS AddItemToCloudList(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_CTX_Context ctx, char *item_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    EPGE_ENTRY_DBG(("AddItemToCloudList"));

    if(!IsSystemStatusOK(status = SYSTEMUTIL_DLIST_NodeCreate(&node, ctx, (void *)item_value)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_DLIST_NodeCreate failed 0x%x", status));
    }
    else if(!IsSystemStatusOK(status = SYSTEMUTIL_DLIST_Append(list, node)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_DLIST_Append failed 0x%x", status));
    }

    EPGE_DBG(("list add status 0x%x for item %s", status,item_value));
    EPGE_EXIT_DBG(("AddItemToCloudList"));
    return status;
}

static SYSTEM_STATUS ProcessFavoriteChannelsSyncRequest(SYSTEMUTIL_DLIST_List_t list,
                                                                SYSTEMUTIL_CTX_Context ctx,
                                                                char **cloud_channels_list,
                                                                uint32_t cloud_channels_count,
                                                                char **channels_payload,
                                                                BOOLEAN any_nvram_activity_occured)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     combined_channel_array = NULL;
    char                     *payload_str = NULL;
    BOOLEAN                  is_item_added_to_list = FALSE;

    EPGE_ENTRY_DBG(("ProcessFavoriteChannelsSyncRequest"));

    if(any_nvram_activity_occured && !IsSystemStatusOK(status = AddFavChannelsFromNVRAMToCloudList(list, ctx, &is_item_added_to_list)))
    {/* Now verify and add missing favourite servces in Cloud list */
        EPGE_ERROR_DBG(("AddFavChannelsFromNVRAMToCloudList failed with status 0x%x", status));
    }
    else if (!IsSystemStatusOK(status = CheckAndAddFavChannelsInNvram(cloud_channels_list, ctx, cloud_channels_count, any_nvram_activity_occured)))
    { /* Now verify and add missing favourite servces in NVRAM */
        EPGE_ERROR_DBG(("Nvram update has failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else if(!is_item_added_to_list)
    {/*The list is either empty or there are no new favorite channels. No need to update cloud*/
        EPGE_DBG((" Not updating headend as no change in cloud list"));
        status = SYSTEM_STATUS_OK;
    }
    else if(NULL == (combined_channel_array = PrepareFavoriteChannelsCloudPayload(list, ctx)))
    { /*create the json fav array from list */
        EPGE_ERROR_DBG(("PrepareFavoriteChannelsCloudPayload failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else if(!(payload_str = SYSTEMUTIL_JSON_PrintUnformatted(combined_channel_array, ctx)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_PrintUnformatted failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        *channels_payload = payload_str;
        EPGE_DBG(("favorite channels sync payload : \n%s\n",payload_str));
    }

    if (combined_channel_array)
    {
        SYSTEMUTIL_JSON_Item_Delete(combined_channel_array);
        combined_channel_array = NULL;
    }

    EPGE_DBG(("status 0x%x ", status));
    EPGE_EXIT_DBG(("ProcessFavoriteChannelsSyncRequest"));
    return status;
}

static SYSTEM_STATUS ProcessBlockedChannelsSyncRequest(SYSTEMUTIL_DLIST_List_t list,
                                                                SYSTEMUTIL_CTX_Context ctx,
                                                                char **cloud_channels_list,
                                                                uint32_t cloud_channels_count,
                                                                char **channels_payload,
                                                                BOOLEAN any_nvram_activity_occured)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     combined_channel_array = NULL;
    char                     *payload_str = NULL;
    BOOLEAN                  is_item_added_to_list = FALSE;

    EPGE_ENTRY_DBG(("ProcessBlockedChannelsSyncRequest"));

    if(any_nvram_activity_occured && !IsSystemStatusOK(status =
            AddBlockChannelsFromNVRAMToCloudList(list, ctx, &is_item_added_to_list)))
    {/* Now verify and add missing blocked servces in Cloud list */
        EPGE_ERROR_DBG(("AddBlockChannelsFromNVRAMToCloudList failed with status 0x%x", status));
    }
    else if (!IsSystemStatusOK(status = CheckAndAddBlockedChannelsInNvram(cloud_channels_list,
            ctx, cloud_channels_count, any_nvram_activity_occured)))
        { /* Now verify and add missing blocked servces in NVRAM */
        EPGE_ERROR_DBG(("Nvram update has failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else if(!is_item_added_to_list)
    {/*The list is either empty or there are no new blocked channels. No need to update cloud*/
        EPGE_DBG((" Not updating headend as no change in cloud list"));
        status = SYSTEM_STATUS_OK;
    }
    else if(NULL == (combined_channel_array = PrepareBlockedChannelsCloudPayload(list, ctx)))
    { /*create the json blocked array from list */
        EPGE_ERROR_DBG(("PrepareBlockedChannelsCloudPayload failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else if(!(payload_str = SYSTEMUTIL_JSON_PrintUnformatted(combined_channel_array, ctx)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_PrintUnformatted failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        *channels_payload = payload_str;
        EPGE_DBG(("blocked channels sync payload : \n%s\n",payload_str));
    }

    if (combined_channel_array)
    {
        SYSTEMUTIL_JSON_Item_Delete(combined_channel_array);
        combined_channel_array = NULL;
    }

    EPGE_DBG(("status 0x%x ", status));
    EPGE_EXIT_DBG(("ProcessBlockedChannelsSyncRequest"));
    return status;
}

static SYSTEM_STATUS ParseCloudPayloadAndProcessSyncRequest(char *buffer, size_t buffer_len,
                                        char **channels_payload, CLOUDSYNC_HTTP_REQ_TYPE req_type)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     json_item = NULL;
    SYSTEMUTIL_JSON_Item     cloud_channel_array = NULL;
    SYSTEMUTIL_CTX_Context   ctx = APPENGINE_GetSysUtilContext();
    uint32_t                 cloud_channels_count = 0U;
    char                     **channel_list = NULL;
    USHORT                   channel_index = 0U;
    SYSTEMUTIL_DLIST_List_t  list = NULL;
    char *identifier = NULL;
    BOOLEAN any_nvram_activity_occured = FALSE;

    EPGE_ENTRY_DBG(("ParseCloudPayloadAndProcessSyncRequest"));

    if (buffer_len == 0U || !buffer)
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("invalid buffer, ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (!(cloud_channel_array = SYSTEMUTIL_JSON_Parse((const char *)buffer, ctx)))
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse failed. ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if(cloud_channel_array && SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
            SYSTEMUTIL_JSON_Item_GetType((const SYSTEMUTIL_JSON_Item) cloud_channel_array))
    {/*check if its an array.*/
        EPGE_ERROR_DBG(("buffer is not expected fav/block channels response."));
    }
    else if ( !IsSystemStatusOK(status = SYSTEMUTIL_DLIST_Create( &list, ctx, -1)) )
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_DLIST_Create failed 0x%x", status));
    }
    else
    {
        cloud_channels_count = SYSTEMUTIL_JSON_Array_GetSize(cloud_channel_array);
        if (cloud_channels_count > 0U && !(channel_list = (char **)APIMalloc(cloud_channels_count * sizeof(char *))))
        {
            EPGE_ERROR_DBG(("Malloc failed %d",cloud_channels_count * sizeof(char *)));
            status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            status = SYSTEM_STATUS_OK;

            if(req_type == CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET)
            {
                identifier = USER_PROFILE_FAV_CHANNELID;
            }
            else if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_GET)
            {
                identifier = USER_PROFILE_CHANNELID;
            }

            for(channel_index = 0; channel_index < cloud_channels_count; channel_index++)
            {
                json_item = SYSTEMUTIL_JSON_Array_GetItem((const SYSTEMUTIL_JSON_Item)cloud_channel_array,channel_index);
                json_item = SYSTEMUTIL_JSON_Object_GetItem((const SYSTEMUTIL_JSON_Item)json_item, (const char *)identifier);
                if (NULL == (channel_list[channel_index] = (char*)SYSTEMUTIL_JSON_Item_GetString((const SYSTEMUTIL_JSON_Item)json_item)))
                {
                    EPGE_ERROR_DBG(("error getting the item value"));
                    status = SYSTEM_STATUS_NOT_OK;
                    break;
                }
                else if(!IsSystemStatusOK(status = AddItemToCloudList(list, ctx, channel_list[channel_index])))
                { /*made the local cache of cloud service key for favourite/blocked channels */
                    EPGE_ERROR_DBG(("AddItemToCloudList failed with status 0x%x for %s", status,channel_list[channel_index]));
                    break;
                }
            }
        }

        if(IsSystemStatusOK(status))
        {
            /* If any_nvram_activity_occured is TRUE then cloud and nvram data will be merged and updated,
            else cloud data will over-ride existing nvram blocked/favorite data */
            any_nvram_activity_occured = f_sync_progress.nvram_sync_bits &
                (E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK | E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);

            if(req_type == CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET)
            {
                status = ProcessFavoriteChannelsSyncRequest(list, ctx, channel_list,
                                            cloud_channels_count, channels_payload, any_nvram_activity_occured);
            }
            else if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_GET)
            {
                status = ProcessBlockedChannelsSyncRequest(list, ctx, channel_list,
                                            cloud_channels_count, channels_payload, any_nvram_activity_occured);
            }
            else
            {
                status = SYSTEM_STATUS_INVALID_PARAMETER;
                EPGE_ERROR_DBG(("Invalid input req_type[0x%x] status 0x%x ", req_type, status));
            }
        }
    }

    if (channel_list)
    {
        APIFree(channel_list);
        channel_list = NULL;
    }

    CleanUpJsonItem(cloud_channel_array, NULL, list);

    EPGE_DBG(("status 0x%x ", status));
    EPGE_EXIT_DBG(("ParseCloudPayloadAndProcessSyncRequest"));
    return status;
}

static void CheckAndUpdateDefaultProfile(PROFILE_INFO *profile_info)
{
    USHORT      user_index = 0;
    int         indicator = 0;
    NVRAM_USER  nv_user = {0};
    size_t      len_name = 0;
    size_t      len_profile_id = 0;
    size_t      len_avatar_id = 0;

    EPGE_DBG(("CheckAndUpdateDefaultProfile: <CLOUD> cloud_profile_id:%s display_name:%s avatar_id:%s",
        profile_info->cloud_profile_id, profile_info->display_name, profile_info->avatar_id));

    /* Get default user from NVRAM/local */
    if (OK == STORAGE_API_GetUser(&nv_user, user_index))
    {
        EPGE_DBG(("CheckAndUpdateDefaultProfile: <NVRAM> cloud_profile_id:%s user_name:%s avatar_id:%s",
            nv_user.cloud_profile_id, nv_user.user_name, nv_user.avatar_id));

        len_name = strnlen_s((const char *)profile_info->display_name,
                        (size_t)EPGE_NV_MAX_USER_NAME);
        len_profile_id = strnlen_s((const char *)profile_info->cloud_profile_id,
                        (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
        len_avatar_id = strnlen_s((const char *)profile_info->avatar_id,
                        (size_t)EPGE_NV_MAX_AVATAR_ID);

        /* Check and add Avatar image to download */
        AddAvatarImageToDownload(user_index,
            nv_user.avatar_file_name, nv_user.avatar_id, profile_info->avatar_id);

        /* Check whether any change in cloud_profile_id/user_name/avatar_id */
        if ((!IS_SAME_STR(nv_user.cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                profile_info->cloud_profile_id, len_profile_id, indicator)) ||
            (!IS_SAME_STR(nv_user.user_name, EPGE_NV_MAX_USER_NAME,
                profile_info->display_name, len_name, indicator)) ||
            (!IS_SAME_STR(nv_user.avatar_id, EPGE_NV_MAX_AVATAR_ID,
                profile_info->avatar_id, len_avatar_id, indicator)))
        {
            strcpy_s((char *)nv_user.user_name,
                (rsize_t)EPGE_NV_MAX_USER_NAME,
                (const char *) profile_info->display_name);
            if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
            {
                strcpy_s((char *)nv_user.cloud_profile_id,
                    (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                    (const char *) profile_info->cloud_profile_id);
            }
            if (EPGE_NV_MAX_AVATAR_ID > 0)
            {
                strcpy_s((char *)nv_user.avatar_id,
                    (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                    (const char *) profile_info->avatar_id);
            }
            /* Puts the user data to NVRAM */
            if (OK != STORAGE_API_PutUser(&nv_user, user_index))
            {
                EPGE_ERROR_DBG(("CheckAndUpdateDefaultProfile: Failed to update into NVRAM"));
            }
            else
            {
                EPGE_DBG(("CheckAndUpdateDefaultProfile: User updated"));
            }
        }
    }
}

static void CheckAndUpdateDeletedProfiles(PROFILE_INFO *profile_info, USHORT profile_count)
{
    USHORT      user_index = 0;
    USHORT      profile_index = 0;
    USHORT      max_user = EPGE_NV_MAX_NUM_USERS;
    int         indicator = 0;
    BOOLEAN     is_local_profile_exist = FALSE;
    STATUS      status = ERROR;
    NVRAM_USER  nv_user = {0};
    size_t      len = 0;

    for (; user_index < max_user; user_index ++)
    {
        /* Default profile can't be deleted and also non-added/empty profile can't be deleted */
        if ((OK == STORAGE_API_GetUser(&nv_user, user_index)) &&
            (!IS_DEFAULT_PROFILE(user_index) && (!IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0]))))
        {
            is_local_profile_exist = FALSE;
            for (profile_index = 0; profile_index < profile_count; profile_index ++)
            {
                len = strnlen_s((const char *)profile_info[profile_index].cloud_profile_id,
                        (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
                if (IS_SAME_STR(nv_user.cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                        profile_info[profile_index].cloud_profile_id, len, indicator))
                {
                    is_local_profile_exist = TRUE;
                    break;
                }
            }

            /* Remove the profile from NVRAM/local if not exist in cloud */
            if (!is_local_profile_exist)
            {
                status = ENGAPIStorageRemoveUser(user_index, user_index);
                EPGE_DBG(("CheckAndUpdateDeletedProfiles: user_index:%d removed, status:%d",
                    user_index, status));
                break;
            }
        }
    }
}

static void CheckAndAddNewProfiles(PROFILE_INFO *profile_info, USHORT profile_count)
{
    USHORT      user_index = 0;
    USHORT      profile_index = 0;
    USHORT      max_user = EPGE_NV_MAX_NUM_USERS;
    int         indicator = 0;
    BOOLEAN     is_cloud_profile_exist = FALSE;
    NVRAM_USER  nv_user = {0};
    size_t      len = 0;

    for (profile_index = 0; profile_index < profile_count; profile_index ++)
    {
        if (profile_info[profile_index].is_default)
        {
            /* cloud default profile can't be added */
            continue;
        }
        is_cloud_profile_exist = FALSE;
        for (user_index = 0; user_index < max_user; user_index ++)
        {
            /* Default profile can't be added and also valid profile can't be added again */
            if ((OK == STORAGE_API_GetUser(&nv_user, user_index)) &&
                (!IS_DEFAULT_PROFILE(user_index) && (!IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0]))))
            {
                len = strnlen_s((const char *)profile_info[profile_index].cloud_profile_id,
                                  (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
                if (IS_SAME_STR(nv_user.cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                        profile_info[profile_index].cloud_profile_id, len, indicator))
                {
                    is_cloud_profile_exist = TRUE;
                    break;
                }
            }
        }
        if (!is_cloud_profile_exist)
        {
            for (user_index = 0; user_index < max_user; user_index ++)
            {
                /* Get free slot in NVRAM/local and add */
                if ((OK == STORAGE_API_GetUser(&nv_user, user_index)) &&
                    (!IS_DEFAULT_PROFILE(user_index) && (IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0]))))
                {
                    strcpy_s((char *)nv_user.user_name,
                        (rsize_t)EPGE_NV_MAX_USER_NAME,
                        (const char *) profile_info[profile_index].display_name);
                    if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
                    {
                        strcpy_s((char *)nv_user.cloud_profile_id,
                            (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                            (const char *) profile_info[profile_index].cloud_profile_id);
                    }
                    if (EPGE_NV_MAX_AVATAR_ID > 0)
                    {
                        /* Add Avatar image to download list for the new profile */
                        AddAvatarImageToDownload(user_index,
                            nv_user.avatar_id,
                            nv_user.avatar_file_name,
                            profile_info[profile_index].avatar_id);

                        strcpy_s((char *)nv_user.avatar_id,
                            (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                            (const char *) profile_info[profile_index].avatar_id);
                    }
                    /* Puts the user data to NVRAM */
                    if (OK != STORAGE_API_PutUser(&nv_user, user_index))
                    {
                        EPGE_ERROR_DBG(("CheckAndAddNewProfiles: Failed to update into NVRAM"));
                    }
                    else
                    {
                        EPGE_DBG(("CheckAndAddNewProfiles: user_index:%d added", user_index));
                    }

                    /* Reset profile_info after added */
                    memzero_s(&(profile_info[profile_index]), sizeof(profile_info[profile_index]));
                    break;
                }
            }
        }
    }
}

static void CheckAndUpdateProfiles(PROFILE_INFO *profile_info, USHORT profile_count)
{
    USHORT      user_index = 0;
    USHORT      profile_index = 0;
    USHORT      max_user = EPGE_NV_MAX_NUM_USERS;
    int         indicator = 0;
    NVRAM_USER  nv_user = {0};
    size_t      len_name = 0;
    size_t      len_profile_id = 0;
    size_t      len_avatar_id = 0;

    for (profile_index = 0; profile_index < profile_count; profile_index ++)
    {
        if ((profile_info[profile_index].is_default) ||
            (profile_info[profile_index].cloud_profile_id == NULL))
        {
            EPGE_DBG(("Ignoring default and already added profiles for update"));
            /* New profile already added so ignoring for update */
            continue;
        }
        /* Update NVRAM/local from cloud for added profiles. So starting from index 1 by ignoring default */
        for (user_index = 1; user_index < max_user; user_index ++)
        {
            if ((OK == STORAGE_API_GetUser(&nv_user, user_index)) &&
                (!IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0])))
            {
                len_name = strnlen_s((const char *)profile_info->display_name,
                                (size_t)EPGE_NV_MAX_USER_NAME);
                len_profile_id = strnlen_s((const char *)profile_info->cloud_profile_id,
                                (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);
                len_avatar_id = strnlen_s((const char *)profile_info->avatar_id,
                                (size_t)EPGE_NV_MAX_AVATAR_ID);
                /* Update if name or avatart_id changed */
                if ((IS_SAME_STR(nv_user.cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                        profile_info[profile_index].cloud_profile_id, len_profile_id, indicator)) &&
                     ((!IS_SAME_STR(nv_user.user_name, EPGE_NV_MAX_USER_NAME,
                        profile_info[profile_index].display_name, len_name, indicator)) ||
                      (!IS_SAME_STR(nv_user.avatar_id, EPGE_NV_MAX_AVATAR_ID,
                        profile_info[profile_index].avatar_id, len_avatar_id, indicator))))
                {
                    strcpy_s((char *)nv_user.user_name,
                        (rsize_t)EPGE_NV_MAX_USER_NAME,
                        (const char *) profile_info[profile_index].display_name);
                    if (EPGE_NV_MAX_AVATAR_ID > 0)
                    {
                        /* Check and add Avatar image to download */
                        AddAvatarImageToDownload(user_index,
                            nv_user.avatar_file_name,
                            nv_user.avatar_id, profile_info[profile_index].avatar_id);
                        strcpy_s((char *)nv_user.avatar_id,
                            (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                            (const char *) profile_info[profile_index].avatar_id);
                    }
                    /* Puts the user data to NVRAM */
                    if (OK != STORAGE_API_PutUser(&nv_user, user_index))
                    {
                        EPGE_ERROR_DBG(("CheckAndUpdateProfiles: Failed to update into NVRAM"));
                    }
                    else
                    {
                        EPGE_DBG(("CheckAndUpdateProfiles: User updated"));
                    }
                    break;
                }
            }
        }
    }
}

static void CheckAndUpdateActiveProfile(void)
{
    USHORT              user_index = 0;
    USHORT              max_user = EPGE_NV_MAX_NUM_USERS;
    NVRAM_USER          nv_user = {0};
    NVRAM_ACTIVE_USER   active_user = {0};
    int                 indicator = 0;
    size_t              len = strnlen_s((const char *)f_active_cloud_profile_id,
                                    (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE);

    for (; user_index < max_user; user_index ++)
    {
        if ((OK == STORAGE_API_GetUser(&nv_user, user_index)) &&
            (!IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0])) &&
            (IS_SAME_STR(nv_user.cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                f_active_cloud_profile_id, len, indicator)))
        {
            if (OK == STORAGE_API_GetActiveUser(&active_user))
            {
                EPGE_DBG(("Current active user index:%d", user_index));
                if (active_user.user_id != user_index)
                {
                    active_user.user_id = user_index;
                    if (OK != STORAGE_API_PutActiveUser(&active_user))
                    {
                        EPGE_ERROR_DBG(("Failed to Update active index to user_index:%d", user_index));
                    }
                    else
                    {
                        EPGE_DBG(("Update new active index to user_index:%d", user_index));
                    }
                }
            }
            break;
        }
    }
}

static SYSTEM_STATUS ParseActiveProfileResponse(char *buffer, size_t buffer_len)
{
    SYSTEM_STATUS           status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item    json_profile_response = NULL;
    SYSTEMUTIL_JSON_Item    json_item_val = NULL;
    SYSTEMUTIL_CTX_Context  ctx = APPENGINE_GetSysUtilContext();
    char                    *cloud_profile_id = NULL;

    if (buffer_len == 0U || !buffer)
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("invalid buffer, ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (!(json_profile_response = SYSTEMUTIL_JSON_Parse((const char *)buffer, ctx)))
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse failed. ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (json_profile_response && SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT !=
                        SYSTEMUTIL_JSON_Item_GetType(json_profile_response))
    {/*check if its an array.*/
        EPGE_ERROR_DBG(("buffer is not expected Active Profile response."));
    }
    else
    {
        EPGE_DBG(("buffer, len: %u, body: \n%s\n", buffer_len, buffer));

        /* Get userProfileId */
        json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_profile_response,
                                        (const char *)USER_PROFILE_JSON_FIELD_ACTIVE_USERPROFILE);
        if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
        {
            status = SYSTEM_STATUS_NOT_OK;
            EPGE_ERROR_DBG(("invalid data type for userProfileId"));
        }
        else
        {
            cloud_profile_id = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);
            if (NULL != cloud_profile_id)
            {
                status = SYSTEM_STATUS_OK;
                strcpy_s((char *)f_active_cloud_profile_id,
                    (rsize_t )EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                    (const char *)cloud_profile_id);
            }
        }
    }
    CleanUpJsonItem(json_profile_response, NULL, NULL);
    EPGE_DBG(("ParseActiveProfileResponse: status:0x%x f_active_cloud_profile_id:%s",
        status, f_active_cloud_profile_id));
    return status;
}

static STATUS GetAvatarUserIndex(_in_ UBYTE *avatar_id, _out_ USHORT *user_id)
{
    STATUS      status = ERROR;
    USHORT      user_index = 0;
    USHORT      max_user = EPGE_NV_MAX_NUM_USERS;
    int         indicator = 0;
    size_t      len_avatar = 0;

    for (; user_index < max_user; user_index ++)
    {
        len_avatar = strnlen_s((const char *)f_avatar_id[user_index],
                        (size_t)EPGE_NV_MAX_AVATAR_ID);
        if ((f_avatar_id[user_index][0] != '\0') &&
            IS_SAME_STR(avatar_id, EPGE_NV_MAX_AVATAR_ID,
                f_avatar_id[user_index], len_avatar, indicator))
        {
            status = OK;
            *user_id = user_index;
            break;
        }
    }
    return status;
}

static USHORT ResetAvatarAndReturnNumPending(_in_ USHORT user_id)
{
    STATUS  status = ERROR;
    USHORT  user_index = 0;
    USHORT  max_user = EPGE_NV_MAX_NUM_USERS;
    USHORT  num_avatar_to_be_downloaded = 0;

    /* Reset once Avatar download request sent */
    memzero_s(f_avatar_id[user_id], EPGE_NV_MAX_AVATAR_ID);

    for (; user_index < max_user; user_index ++)
    {
        if (f_avatar_id[user_index][0] != '\0')
        {
            num_avatar_to_be_downloaded ++;
        }
    }
    return num_avatar_to_be_downloaded;
}

static BOOLEAN IsFileExist(_in_ UBYTE *file_name)
{
    int     src_fd = INVALID_FD;
    BOOLEAN is_exist = FALSE;

    src_fd = open((char *)file_name, O_RDONLY);
    if (src_fd != INVALID_FD)
    {
        is_exist = TRUE;
        (void)close(src_fd);
        src_fd = INVALID_FD;
    }
    return is_exist;
}

static void AddAvatarImageToDownload(_in_ USHORT user_id,
                    _in_ UBYTE *avatar_file_name, _in_ UBYTE *nv_avatar_id,
                    _in_ UBYTE *cloud_avatar_id)
{
    USHORT  max_user = EPGE_NV_MAX_NUM_USERS;
    int     indicator = 0;
    size_t  len_nv_avatar = strnlen_s((const char *)nv_avatar_id, (size_t)EPGE_NV_MAX_AVATAR_ID);
    size_t  len_cloud_avatar = strnlen_s((const char *)cloud_avatar_id, (size_t)EPGE_NV_MAX_AVATAR_ID);
    BOOLEAN is_default_avatar = IS_SAME_STR(cloud_avatar_id, EPGE_NV_MAX_AVATAR_ID,
                                    DEFAULT_AVATAR_ID, DEFAULT_AVATAR_ID_LEN, indicator);
    UBYTE   file_name[MAX_AVATAR_MEDIA_URI_LEN + 1] = {0};

    snprintf((char *)file_name, (size_t)MAX_AVATAR_MEDIA_URI_LEN,
            (const char *)"%s%s%s",
            AVATAR_MEDIA_URI_BASE_PATH, AVATAR_MEDIA_URI_FOLDER_PATH,
            avatar_file_name);
    EPGE_DBG(("AddAvatarImageToDownload: user_id[%d] nv_avatar_id[%s] "
        "cloud_avatar_id[%s] file_name[%s]",
        user_id, nv_avatar_id, cloud_avatar_id, file_name));

    if (user_id < max_user)
    {
        /* Add changed Avatar id and not DEFAULT Avatar id */
        if ((len_nv_avatar != len_cloud_avatar) ||
            (!is_default_avatar && !IS_SAME_STR(cloud_avatar_id,
                EPGE_NV_MAX_AVATAR_ID, nv_avatar_id, len_nv_avatar, indicator)) ||
            (!IsFileExist(file_name)))
        {
            strcpy_s((char *)f_avatar_id[user_id],
                        (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                        (const char *)cloud_avatar_id);

            EPGE_DBG(("Adding avatar_id[%s] for user[%d] to be downloaded since there is a change",
                f_avatar_id[user_id], user_id));
        }
    }
}

static BOOLEAN IsAvatarDownloadNeeded(void)
{
    USHORT      user_index = 0;
    USHORT      max_user = EPGE_NV_MAX_NUM_USERS;
    BOOLEAN     avatar_download_needed = FALSE;

    for (; user_index < max_user; user_index ++)
    {
        /* Check if atleast any one Avatar image to be downloaded */
        if (f_avatar_id[user_index][0] != '\0')
        {
            avatar_download_needed = TRUE;
            break;
        }
    }
    EPGE_DBG(("avatar_download_needed: %d", avatar_download_needed));
    return avatar_download_needed;
}

static SYSTEM_STATUS ParseProfileResponse(char *buffer, size_t buffer_len)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     json_item_profile_obj = NULL;
    SYSTEMUTIL_JSON_Item     json_item_settings_obj = NULL;
    SYSTEMUTIL_JSON_Item     json_item_val = NULL;
    SYSTEMUTIL_JSON_Item     cloud_profile_array = NULL;
    SYSTEMUTIL_CTX_Context   ctx = APPENGINE_GetSysUtilContext();
    uint32_t                 cloud_profile_count = 0U;
    USHORT                   profile_index = 0U;
    PROFILE_INFO             profile_info[EPGE_NV_MAX_NUM_USERS] = {0};

    if (buffer_len == 0U || !buffer)
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("invalid buffer, ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (!(cloud_profile_array = SYSTEMUTIL_JSON_Parse((const char *)buffer, ctx)))
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse failed. ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (cloud_profile_array && SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
                    SYSTEMUTIL_JSON_Item_GetType(cloud_profile_array))
    {/*check if its an array.*/
        EPGE_ERROR_DBG(("buffer is not expected Profile/Avatar response."));
    }
    else
    {
        EPGE_DBG(("buffer, len: %u, body: \n%s\n", buffer_len, buffer));

        cloud_profile_count = SYSTEMUTIL_JSON_Array_GetSize(cloud_profile_array);
        EPGE_DBG(("cloud_profile_count: %d", cloud_profile_count));

        for (profile_index = 0; profile_index < cloud_profile_count; profile_index++)
        {
            json_item_profile_obj = SYSTEMUTIL_JSON_Array_GetItem(cloud_profile_array, profile_index);

            /* Get userProfileId */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_profile_obj,
                                    (const char *)USER_PROFILE_JSON_FIELD_USER_PROFILE_ID);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for userProfileId"));
                break;
            }
            profile_info[profile_index].cloud_profile_id = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);

            /* Get userProfileSettings object */
            json_item_settings_obj = SYSTEMUTIL_JSON_Object_GetItem(json_item_profile_obj,
                                            (const char *)USER_PROFILE_JSON_FIELD_USER_PROFILE_SETTINGS);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT != SYSTEMUTIL_JSON_Item_GetType(json_item_settings_obj))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for userProfileSettings"));
                break;
            }

            /* Get isDefault */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_settings_obj,
                                        (const char *)USER_PROFILE_JSON_FIELD_IS_DEFAULT);
            if ((SYSTEMUTIL_JSON_ITEM_TYPE_TRUE != SYSTEMUTIL_JSON_Item_GetType(json_item_val)) &&
                (SYSTEMUTIL_JSON_ITEM_TYPE_FALSE != SYSTEMUTIL_JSON_Item_GetType(json_item_val)))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for isDefault"));
                break;
            }
            profile_info[profile_index].is_default = SYSTEMUTIL_JSON_Item_GetBool(json_item_val);

            /* Get displayName */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_settings_obj,
                                            (const char *)USER_PROFILE_DISPLAY_NAME);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for displayName"));
                break;
            }
            profile_info[profile_index].display_name = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);

            /* Get avatarId */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_settings_obj,
                                            (const char *)USER_PROFILE_AVATAR_ID);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for avatarId"));
                break;
            }
            profile_info[profile_index].avatar_id = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);

            /* Sync cloud default with NVRAM default entry (0th item) */
            if (profile_info[profile_index].is_default)
            {
                CheckAndUpdateDefaultProfile(&(profile_info[profile_index]));
            }
            status = SYSTEM_STATUS_OK;
        }

        if (IsSystemStatusOK(status))
        {
            /* Delete the profiles which are not present in cloud */
            CheckAndUpdateDeletedProfiles(profile_info, cloud_profile_count);

            /* Add the new profiles which are not present in NVRAM/local */
            CheckAndAddNewProfiles(profile_info, cloud_profile_count);

            /* Update the modified data in NVRAM/local from cloud */
            CheckAndUpdateProfiles(profile_info, cloud_profile_count);

            /* Update Active user if there is a change */
            CheckAndUpdateActiveProfile();

            if (IsAvatarDownloadNeeded())
            {
                SyncProfiles(PROFILE_SYNC_TYPE_AVATAR_IMAGES);
            }
            else
            {
                /* Continue next feature sync */
            }
        }
    }

    CleanUpJsonItem(cloud_profile_array, NULL, NULL);

    EPGE_DBG(("ParseProfileResponse: status 0x%x ", status));
    return status;
}

static SYSTEM_STATUS ParseAvatarResponse(char *buffer, size_t buffer_len)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item     json_item_avatar_obj = NULL;
    SYSTEMUTIL_JSON_Item     json_item_media_obj = NULL;
    SYSTEMUTIL_JSON_Item     json_item_media_array_obj = NULL;
    SYSTEMUTIL_JSON_Item     json_item_val = NULL;
    SYSTEMUTIL_JSON_Item     avatar_array = NULL;
    SYSTEMUTIL_CTX_Context   ctx = APPENGINE_GetSysUtilContext();
    uint32_t                 avatar_count = 0U;
    USHORT                   avatar_index = 0U;
    uint32_t                 media_count = 0U;
    char                     *avatar_id = NULL;
    char                     *media_url = NULL;
    USHORT                   user_id = 0;

    if (buffer_len == 0U || !buffer)
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("invalid buffer, ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (!(avatar_array = SYSTEMUTIL_JSON_Parse((const char *)buffer, ctx)))
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_Parse failed. ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
    }
    else if (avatar_array && SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
                SYSTEMUTIL_JSON_Item_GetType( avatar_array))
    {/*check if its an array.*/
        EPGE_ERROR_DBG(("buffer is not expected Profile/Avatar response."));
    }
    else
    {
        EPGE_DBG(("buffer, len: %u, body: \n%s\n", buffer_len, buffer));

        avatar_count = SYSTEMUTIL_JSON_Array_GetSize(avatar_array);
        EPGE_DBG(("avatar_count: %d", avatar_count));

        status = SYSTEM_STATUS_OK;

        for (avatar_index = 0; avatar_index < avatar_count; avatar_index ++)
        {
            json_item_avatar_obj = SYSTEMUTIL_JSON_Array_GetItem(avatar_array, avatar_index);

            /* Get avatarId */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_avatar_obj,
                                    (const char *)USER_PROFILE_AVATAR_ID);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for avatarId"));
                break;
            }
            avatar_id = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);

            if (OK != GetAvatarUserIndex((UBYTE *)avatar_id, &user_id))
            {
                EPGE_DBG(("avatar_id[%s] not needed for download", avatar_id));
                continue;
            }

            /* Get media item */
            json_item_media_array_obj = SYSTEMUTIL_JSON_Object_GetItem(json_item_avatar_obj,
                                            (const char *)USER_PROFILE_AVATAR_MEDIA);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY != SYSTEMUTIL_JSON_Item_GetType(json_item_media_array_obj))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for media"));
                break;
            }

            media_count = SYSTEMUTIL_JSON_Array_GetSize(json_item_media_array_obj);
            EPGE_DBG(("media_count: %d", media_count));

            /* Take first item */
            json_item_media_obj = SYSTEMUTIL_JSON_Array_GetItem(json_item_media_array_obj, 0);

            /* Get url */
            json_item_val = SYSTEMUTIL_JSON_Object_GetItem(json_item_media_obj, (const char *)USER_PROFILE_AVATAR_URL);
            if (SYSTEMUTIL_JSON_ITEM_TYPE_STRING != SYSTEMUTIL_JSON_Item_GetType(json_item_val))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("invalid data type for url"));
                break;
            }
            media_url = (char *)SYSTEMUTIL_JSON_Item_GetString(json_item_val);

            if (OK != ENGAPIProfileUpdateAvatarImage(user_id, media_url))
            {
                EPGE_ERROR_DBG(("Failed to download Avatar image: %s", media_url));
            }
            else
            {
                if (0 == ResetAvatarAndReturnNumPending(user_id))
                {
                    EPGE_DBG(("All pending image downloaded"));
                    break;
                }
            }
        }
    }

    CleanUpJsonItem(avatar_array, NULL, NULL);

    /* Do next cloud sync item */

    EPGE_DBG(("ParseAvatarResponse: status 0x%x ", status));
    return status;
}

static SYSTEM_STATUS HandleProfileSyncResponse(char *buffer, size_t buffer_len,
                                        char **channels_payload, CLOUDSYNC_HTTP_REQ_TYPE req_type)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_OK;
    SYSTEMUTIL_CTX_Context   ctx = APPENGINE_GetSysUtilContext();
    PROFILE_SYNC_TYPE        profile_type = PROFILE_SYNC_TYPE_INVALID;

    EPGE_ENTRY_DBG(("HandleProfileSyncResponse"));

    if (buffer_len == 0U || !buffer)
    {/*failed to parse a non-empty json array response*/
        EPGE_ERROR_DBG(("invalid buffer, ctx : %p, body len : %u, body : \n%s\n", ctx, buffer_len, buffer));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_ACTIVE_PROFILE_GET)
        {
            profile_type = PROFILE_SYNC_TYPE_GET_PROFILES;
            ParseActiveProfileResponse(buffer, buffer_len);
        }
        else if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_PROFILES_GET)
        {
            profile_type = PROFILE_SYNC_TYPE_AVATAR_IMAGES;
            ParseProfileResponse(buffer, buffer_len);
        }
        else if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_AVATAR_GET)
        {
            ParseAvatarResponse(buffer, buffer_len);
        }
        else
        {
            EPGE_ERROR_DBG(("req_type:%d not allowed", req_type));
            status = SYSTEM_STATUS_NOT_OK;
        }

        if (profile_type != PROFILE_SYNC_TYPE_INVALID)
        {
            SyncProfiles(profile_type);
        }
        else
        {
            /* Reset flag and resume next activity */
            AttemptNextStep(FALSE, TRUE, TRUE, E_NV_GSEX_CS_PROFILE_BIT_MASK);
        }
    }

    EPGE_DBG(("status 0x%x ", status));
    EPGE_EXIT_DBG(("HandleProfileSyncResponse"));
    return status;
}

/*Helper functions to make HTTP requests*/
static void SyncUserPreferences()
{
    HTTP_API_Slist_t          *header_list = NULL;
    SYSTEMUTIL_CTX_Context    sysutil_ctx = APPENGINE_GetSysUtilContext();
    SYSTEMUTIL_JSON_Item      payload_obj = NULL;
    char                      *payload_str = NULL;
    size_t                    payload_str_size = 0U;
    STATUS                    status = NOT_OK;
    HTTP_API_Handle_t         *session_handle = NULL;
    USHORT                    progress = 0U;  /*user preferences that will be attempted for sync*/
    CLOUDSYNC_USERDATA        *user_data = NULL;
    const char                *header_list_arr[] = {"Content-Type:application/json",
                                                    "Accept:application/json",
                                                    "ALIGN-WITH-OVP-ALLOW-REQUESTS-DURING-SYNC:true"
                                                   };

    EPGE_ENTRY_DBG(("SyncUserPreferences"));

    if(!(user_data = CreateUserDataBuffer()))
    {
        EPGE_ERROR_DBG(("CreateUserDataBuffer returned NULL."));
    }
    else if(!(payload_obj = GetUserProfileSyncPayload(&progress)))
    {
        EPGE_ERROR_DBG(("GetUserProfileSyncPayload returned a NULL payload."));
    }
    else if(!(payload_str = SYSTEMUTIL_JSON_PrintUnformatted(payload_obj, sysutil_ctx)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_PrintUnformatted returned NULL"));
    }
    else if((payload_str_size = strnlen_s((const char *)payload_str, CS_CLOUD_REQ_BUFFER_MAX_LEN))
       && payload_str_size >= CS_CLOUD_REQ_BUFFER_MAX_LEN)
    {
        sysutil_ctx->freeFn(payload_str);
        payload_str = NULL;
        EPGE_ERROR_DBG(("payload size too big %u.",payload_str_size));
    }
    else if(!(header_list = CreateSlist(header_list_arr, 3U)))
    {
        EPGE_ERROR_DBG(("CreateSlist returned NULL"));
    }
    else
    {
       HTTP_OPTION_VALUES header[] =
       {
          {HTTP_API_OPT_HTTPHEADER,(void*)header_list},
          {HTTP_API_OPT_POSTFIELDS,(void*)payload_str},
          {HTTP_API_OPT_POSTFIELDSIZE,(void*)payload_str_size}
       };
        /*This is the SYSTEMUTIL json item which has to be freed up here, not the http payload*/
        SYSTEMUTIL_JSON_Item_Delete(payload_obj);
        payload_obj = NULL;

        EPGE_DBG(("posting to %s",f_settings_url));
        EPGE_DBG(("body len %d, body : \n%s\n",payload_str_size,payload_str));
        user_data->header_list = header_list;
        user_data->request_payload = payload_str;
        user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_PREFERENCES_POST;
        user_data->progress = progress;

        if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                        f_settings_url,
                                        CloudSync_AsyncCB,
                                        CloudSync_HttpWriteCB,
                                        CloudSync_HttpHeaderCB,
                                        HTTP_REQUEST_METHOD_POST,
                                        (ULONG) user_data,
                                        header,
                                        (const USHORT) sizeof(header)/sizeof(HTTP_OPTION_VALUES),
                                        &session_handle)))
        {
            EPGE_ERROR_DBG(("Sending http request failed"));
        }
    }

    if(OK != status)
    {
        EPGE_ERROR_DBG(("user profile sync failed, updating sync progress."));
        /*Its ok to pass NULL to these clean up functions, they are handled gracefully.*/
        CleanUpUserData(&user_data);
        SYSTEMUTIL_JSON_Item_Delete(payload_obj);
        payload_obj = NULL;
        AttemptNextStep(FALSE, FALSE, TRUE, progress);
    }
    EPGE_EXIT_DBG(("SyncUserPreferences"));
}

static void SyncFavAndBlockedChannels(_in_ E_NVRAM_GSEX_CLOUD_SYNC_FIELD_BIT_MASK nvram_bit_mask)
{
/*
   1. get current favorite/blocked channels from cloud.
   2. get current favorite/blocked channels from NVRAM.
   4. if there are new channels got added in NVRAM, update the cloud by adding those new fav/block channels.
   5. if any channels got deleted in cloud , remove those channels in nvram also
   5. reset nvram bit for fav/block
*/
    HTTP_API_Handle_t         *session_handle = NULL;
    CLOUDSYNC_USERDATA        *user_data = NULL;
    int32_t                   lcn_count = 0U;
    STATUS                    status = NOT_OK;
    UBYTE                     *get_data_url = NULL;

    EPGE_ENTRY_DBG(("SyncFavAndBlockedChannels"));

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
    EPGE_DBG((" SyncFavAndBlockedChannels is_sek_updated[%s] ",
        f_sync_progress.is_sek_updated ? "TRUE" : "FALSE"));
    if(!f_sync_progress.is_sek_updated)
    {
        EPGE_ERROR_DBG(("ServiceKey is not populated in SERVICE table, so abort Cloud-Sync "));
    }
    else
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE */
    if(DP_API_STATUS_OK != DPPService_API_GetLCNCount(&lcn_count))
    {
        EPGE_ERROR_DBG(("Unable to check if BAT has been acquired and db_service.db is filled."));
    }
    else if(0 == lcn_count)
    {
        EPGE_ERROR_DBG(("SERVICE table is empty, cannot form payload."));
    }
    else if(!(user_data = CreateUserDataBuffer()))
    {
        EPGE_ERROR_DBG(("CreateUserDataBuffer returned NULL."));
    }
    else
    {
        user_data->progress = nvram_bit_mask;
        if(nvram_bit_mask == E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK)
        {
            user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_GET;
            get_data_url = f_settings_block_url;
            EPGE_DBG(("getting current blocked channels from cloud URL\n %s",get_data_url));
        }
        else if (nvram_bit_mask == E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK)
        {
            user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET;
            get_data_url = f_settings_fav_url;
            EPGE_DBG(("getting current favorite channels from cloud URL\n %s",get_data_url));
        }

        if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                    get_data_url,
                                    CloudSync_AsyncCB,
                                    CloudSync_HttpWriteCB,
                                    CloudSync_HttpHeaderCB,
                                    HTTP_REQUEST_METHOD_GET,
                                    (ULONG) user_data,
                                    NULL,
                                    (const USHORT) 0,
                                    &session_handle)))
        {
            EPGE_ERROR_DBG((" Failed to make favourites/Blocked sync GET request.[%s] ",get_data_url));
            CleanUpUserData(&user_data);
        }
    }

    if(OK != status)
    {
        EPGE_ERROR_DBG(("updating sync progress, proceding to next sync activity."));
        AttemptNextStep(FALSE, FALSE, TRUE, nvram_bit_mask);
    }
    EPGE_EXIT_DBG(("SyncFavAndBlockedChannels"));
}

static void SyncDeploymentmode(bool single_action)
{
    STATUS                    status = NOT_OK;
    SYSTEMUTIL_CTX_Context    sysutil_ctx = APPENGINE_GetSysUtilContext();
    HTTP_API_Slist_t          *header_list = NULL;
    char                      *payload_str = NULL;
    SYSTEMUTIL_JSON_Item      payload_obj = NULL;
    size_t                    payload_str_size = 0U;
    HTTP_API_Handle_t         *session_handle = NULL;
    CLOUDSYNC_USERDATA        *user_data = NULL;
    const char                *header_list_arr[] = {"Content-Type:application/json",
                                                    "Expect:",
                                                    "Connection:keep-alive"
                                                   };

    EPGE_ENTRY_DBG(("SyncDeploymentmode"));

    if(!(user_data = CreateUserDataBuffer()))
    {
        EPGE_ERROR_DBG(("CreateUserDataBuffer returned NULL."));
    }
    else if(!(payload_obj = GetDeploymentmodeSyncPayload()))
    {
        EPGE_ERROR_DBG(("GetDeploymentmodeSyncPayload returned a NULL payload."));
    }
    else if(!(payload_str = SYSTEMUTIL_JSON_PrintUnformatted(payload_obj, sysutil_ctx)))
    {
        EPGE_ERROR_DBG(("SYSTEMUTIL_JSON_PrintUnformatted returned NULL"));
    }
    else if((payload_str_size = strnlen_s((const char *)payload_str, CS_CLOUD_REQ_BUFFER_MAX_LEN))
       && payload_str_size >= CS_CLOUD_REQ_BUFFER_MAX_LEN)
    {
        sysutil_ctx->freeFn(payload_str);
        payload_str = NULL;
        EPGE_ERROR_DBG(("payload size too big %u.",payload_str_size));
    }
    else if(!(header_list = CreateSlist(header_list_arr, (sizeof(header_list_arr)/sizeof(header_list_arr[0])))))
    {
        EPGE_ERROR_DBG(("CreateSlist returned NULL"));
        sysutil_ctx->freeFn(payload_str);
        payload_str = NULL;
    }
    else
    {
        HTTP_OPTION_VALUES header[] =
        {
            {HTTP_API_OPT_HTTPHEADER,(void*)header_list},
            {HTTP_API_OPT_READDATA,(void*)user_data},
            {HTTP_API_OPT_INFILESIZE,(void*)payload_str_size},
            {HTTP_API_OPT_READFUNCTION,(void*)AsyncCBForReadPutPayload}
        };

        EPGE_DBG(("payload size : %u, payload : \n%s\n",payload_str_size,payload_str));

        user_data->header_list = header_list;
        user_data->request_payload = payload_str;
        user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_DEPLOYMENTMODE_PUT;
        user_data->progress = E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK;
        user_data->single_action = single_action;

        if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                        f_settings_deployment_url,
                                        CloudSync_AsyncCB,
                                        CloudSync_HttpWriteCB,
                                        CloudSync_HttpHeaderCB,
                                        HTTP_REQUEST_METHOD_PUT,
                                        (ULONG) user_data,
                                        header,
                                        (const USHORT) sizeof(header)/sizeof(HTTP_OPTION_VALUES),
                                        &session_handle)))
        {
            EPGE_ERROR_DBG(("Sending http request failed. %d",status));
        }
    }

    /*This is the SYSTEMUTIL json item which has to be freed up here, not the http payload*/
    SYSTEMUTIL_JSON_Item_Delete(payload_obj);
    payload_obj = NULL;

    if(OK != status)
    {
        EPGE_ERROR_DBG(("deployment sync failed, updating sync progress."));
        /*Its ok to pass NULL to these clean up functions, they are handled gracefully.*/
        CleanUpUserData(&user_data);
        if (single_action == FALSE)
        {
            AttemptNextStep(FALSE, FALSE, TRUE, E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK);
        }

        EPGE_ERROR_DBG(("Failed to do http call Initiate retry"));
        StartDeploymentModeSyncTimer();
    }

    EPGE_EXIT_DBG(("SyncDeploymentmode"));
}

static void SyncProfiles(_in_ PROFILE_SYNC_TYPE profile_type)
{
    STATUS              status = NOT_OK;
    HTTP_API_Handle_t   *session_handle = NULL;
    CLOUDSYNC_USERDATA  *user_data = NULL;
    UBYTE               *get_data_url = NULL;

    EPGE_ENTRY_DBG(("SyncProfiles"));

    if (!(user_data = CreateUserDataBuffer()))
    {
        EPGE_ERROR_DBG(("CreateUserDataBuffer returned NULL."));
    }
    else
    {
        user_data->progress = E_NV_GSEX_CS_PROFILE_BIT_MASK;
        if (profile_type == PROFILE_SYNC_TYPE_GET_ACTIVE_PROFILE)
        {
            user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_ACTIVE_PROFILE_GET;
            get_data_url = f_settings_get_device_info_url;
            EPGE_DBG(("getting active profile from device info cloud URL: %s", get_data_url));
        }
        else if (profile_type == PROFILE_SYNC_TYPE_GET_PROFILES)
        {
            user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_PROFILES_GET;
            get_data_url = f_settings_profile_url;
            EPGE_DBG(("getting all profile info from cloud URL: %s", get_data_url));
        }
        else if (profile_type == PROFILE_SYNC_TYPE_AVATAR_IMAGES)
        {
            user_data->req_type = CLOUDSYNC_HTTP_REQ_TYPE_AVATAR_GET;
            get_data_url = f_settings_avatar_url;
            EPGE_DBG(("getting Avatar response from cloud URL: %s", get_data_url));
        }
        else
        {
            EPGE_DBG(("Invalid profile_type: %d", profile_type));
        }

        if ((get_data_url != NULL) &&
            (OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                    get_data_url,
                                    CloudSync_AsyncCB,
                                    CloudSync_HttpWriteCB,
                                    CloudSync_HttpHeaderCB,
                                    HTTP_REQUEST_METHOD_GET,
                                    (ULONG) user_data,
                                    NULL,
                                    (const USHORT) 0,
                                    &session_handle))))
        {
            EPGE_ERROR_DBG(("Failed to make Profiles/Avatar sync GET request[%s]", get_data_url));
            CleanUpUserData(&user_data);
        }
    }

    if (OK != status)
    {
        EPGE_ERROR_DBG(("updating sync progress, proceding to next sync activity."));
        AttemptNextStep(FALSE, FALSE, TRUE, E_NV_GSEX_CS_PROFILE_BIT_MASK);
    }
    EPGE_EXIT_DBG(("SyncProfiles"));
}

static SYSTEM_STATUS UpdateFavOrBlockedChannelsInCloud(_in_ char *payload_str, _in_ CLOUDSYNC_HTTP_REQ_TYPE req_type)
{
    STATUS                    status = NOT_OK;
    HTTP_API_Slist_t          *header_list = NULL;
    size_t                    payload_str_size = 0U;
    HTTP_API_Handle_t         *session_handle = NULL;
    CLOUDSYNC_USERDATA        *user_data = NULL;
    UBYTE                     *set_data_url = NULL;
    const char                *header_list_arr[] = {"Content-Type:application/json",
                                                    "Expect:",
                                                    "Connection:keep-alive"
                                                   };
    HTTP_OPTION_VALUES header[10U] = {{0}};
    USHORT num_of_header_items = 0U;

    EPGE_ENTRY_DBG(("UpdateFavOrBlockedChannelsInCloud"));

    if((payload_str_size = strnlen_s((const char *)payload_str, CS_CLOUD_REQ_BUFFER_MAX_LEN))
       && payload_str_size >= CS_CLOUD_REQ_BUFFER_MAX_LEN)
    {
        EPGE_ERROR_DBG(("payload size too big %u.",payload_str_size));
        EPGE_ERROR_DBG((" Block sync was not processes succesfuly, updating sync progress. %d",status));
        AttemptNextStep(FALSE, FALSE, TRUE, (req_type == CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_PUT)?
            E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK:E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
    }
    else if(!(user_data = CreateUserDataBuffer()))
    {
        EPGE_ERROR_DBG(("CreateUserDataBuffer returned NULL."));
    }
    else if(!(header_list = CreateSlist(header_list_arr, 3U)))
    {
        EPGE_ERROR_DBG(("CreateSlist returned NULL"));
        CleanUpUserData(&user_data);
    }
    else
    {
        header[num_of_header_items++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER,(void*)header_list};
        header[num_of_header_items++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READDATA,(void*)user_data};
        header[num_of_header_items++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_INFILESIZE,(void*)payload_str_size};
        header[num_of_header_items++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READFUNCTION,(void*)AsyncCBForReadPutPayload};

        EPGE_DBG(("num_of_header_items: %d payload size: %u, payload : \n%s \n",num_of_header_items,payload_str_size,payload_str));

        user_data->header_list = header_list;
        user_data->request_payload = payload_str;
        user_data->req_type = req_type;
        if(req_type == CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_PUT)
        {
            user_data->progress = E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK;
            set_data_url = f_settings_fav_url;
        }
        else if (req_type == CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_PUT)
        {
            user_data->progress = E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK;
            set_data_url = f_settings_block_url;
        }
        EPGE_DBG(("send PUT request - %s",set_data_url));

        if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                        set_data_url,
                                        CloudSync_AsyncCB,
                                        CloudSync_HttpWriteCB,
                                        CloudSync_HttpHeaderCB,
                                        HTTP_REQUEST_METHOD_PUT,
                                        (ULONG) user_data,
                                        (HTTP_OPTION_VALUES *)header,
                                        (const USHORT) num_of_header_items,
                                        &session_handle)))
        {
            EPGE_ERROR_DBG((" favourite sync was not processes succesfuly, updating sync progress. %d",status));
            CleanUpUserData(&user_data);
        }
    }

    EPGE_EXIT_DBG(("UpdateFavOrBlockedChannelsInCloud"));
    return (OK == status ? SYSTEM_STATUS_OK:SYSTEM_STATUS_NOT_OK);
}

#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
static BOOLEAN DidBATVersionChange(void)
{
    TABLE_PARAMS table_params   = {0};
    STATUS status = ERROR;
    UBYTE version_number;
    BOOLEAN is_bat_change = FALSE;

    EPGE_ENTRY_DBG(("DidBATVersionChange"));

    /*	Get the current bouquet id */
    if (OK != (status = VIDEOGUARD_GetBouquetID(&(table_params.bouquet_id))))
    {
        EPGE_ERROR_DBG((" VIDEOGUARD_GetBouquetID failed."));
    }/* get the current bouquet version*/
    if(OK != (status = APIGetTableVersion(BAT, &table_params, &version_number, XCONNECTION_INVALID)))
    {
        EPGE_ERROR_DBG((" APIGetTableVersion failed."));
    }
    else
    {
        if (f_bouquet_id != table_params.bouquet_id || f_bouquet_version != version_number)
        {
            is_bat_change = TRUE;
            f_bouquet_id = table_params.bouquet_id;
            f_bouquet_version = version_number;
        }
    }
    EPGE_ERROR_DBG(("DidBATVersionChange is_bat_change [%s]", is_bat_change? "TRUE" : "FALSE"));
    return is_bat_change;
}

static void SekUpdateCallbackHandler( DBC_CLIENT_HANDLE client_handle,
                                  uint32_t event,
                                  void * payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    EPGE_ENTRY_DBG(("SekUpdateCallbackHandler"));

    EPGE_DBG((" received event[0x%x] EVENT_DBS_BAT_UPDATED[0x%x] EVENT_DBS_SERVICE_KEY_UPDATED[0x%x]",
        event, EVENT_DBS_BAT_UPDATED, EVENT_DBS_SERVICE_KEY_UPDATED));

    if ((event != EVENT_DBS_SERVICE_KEY_UPDATED) || !DidBATVersionChange())
    {
        EPGE_ERROR_DBG((" Invalid Event[0x%x] or No Change in BAT version !!!! ",event));
        return;
    }

    f_sync_progress.is_sek_updated = TRUE;
    if (TRUE == CLIENT_GetForceSyncConfig())
    {
        SetRandomCloudSyncNeed(TRUE);
        if(OK != PostSelfCloudSyncEvent(AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC))
        {
            EPGE_ERROR_DBG(("Error in posting event[AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC] to PostSelfCloudSyncEvent"));
        }
    }

    EPGE_DBG((" SEK-CB-Handler: is_sek_updated[%s] ",f_sync_progress.is_sek_updated ? "TRUE" : "FALSE"));
    EPGE_EXIT_DBG(("SekUpdateCallbackHandler"));
}

static SYSTEM_STATUS RegisterForSekUpdate(void)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    DBC_CLIENT_INFO client_info = {{0}};

    EPGE_ENTRY_DBG(("RegisterForSekUpdate"));

    client_info.callback = (DBC_CallbackFunction)SekUpdateCallbackHandler;
    client_info.db_mask = DBC_DB_SERVICE_MASK;

    strcpy_s((char*)client_info.name, DBC_MAX_CLIENT_NAME_LENGTH, (const char*) "App-Cl-Sync");

    if (!SYSTEM_STATUS_IS_OK(DBC_RegisterClient(&client_info, &f_cloud_sync_client_handle)))
    {
        EPGE_ERROR_DBG(("Failed to register with DBC_RegisterClient"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        EPGE_DBG((" register with DBP_RegisterClientHandle is succesfull"));
    }

    return status;
}
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE */

static SYSTEM_STATUS FormSyncURLs(void)
{
    SYSTEM_STATUS       status;
    SYSTEMCONFIG_HANDLE config_handle;
    const char*         httpserver_section = "vwsc_httpserver_configuration";
    uint32_t            port_number = 8081;/*default value*/

    EPGE_ENTRY_DBG(("FormSyncURLs"));

    if (!IsSystemStatusOK(status = SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_PATHNAME, &config_handle)))
    {/* failed to open vws.cfg file */
        EPGE_ERROR_DBG(("SYSTEMCONFIG_OpenFile failed 0x%x",status));
    }
    else if (!IsSystemStatusOK(status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                      httpserver_section,
                                      "vwsc_httpserver_portnum",
                                      &port_number)))
    {
        EPGE_ERROR_DBG(("ERROR in reading vwsc_httpserver_portnum from vws.cfg [0x%x], default to %u",
        status,port_number));
    }
    else if(!IsSystemStatusOK(status =  SYSTEMCONFIG_CloseFile(config_handle)))
    {
        EPGE_ERROR_DBG(("ERROR in closing vws.cfg 0x%x",status));
    }
    else
    {
        EPGE_DBG(("vws http port number from %s is %u",VWSC_DEFAULT_PATHNAME,port_number));
    }
    /*forming the settings url either with port number from vws.cfg or with default value.*/
    snprintf((char *)f_settings_url,VWS_MAX_URI_LEN-1,CLOUD_SETTINGS_URL,port_number);
    snprintf((char *)f_settings_fav_url,VWS_MAX_URI_LEN-1,CLOUD_SETTINGS_FAV_URL,port_number);
    snprintf((char *)f_settings_block_url,VWS_MAX_URI_LEN-1,CLOUD_SETTINGS_BLOCK_URL,port_number);
    snprintf((char *)f_settings_deployment_url, VWS_MAX_URI_LEN-1, CLOUD_SETTINGS_DEPMODE_URL, port_number);
    snprintf((char *)f_settings_get_device_info_url, VWS_MAX_URI_LEN-1, CLOUD_SETTINGS_DEVICE_INFO, port_number);
    snprintf((char *)f_settings_profile_url, VWS_MAX_URI_LEN-1, CLOUD_SETTINGS_PROFILE_URL, port_number);
    snprintf((char *)f_settings_avatar_url, VWS_MAX_URI_LEN-1, CLOUD_SETTINGS_AVATAR_URL, port_number);

    EPGE_DBG(("settings url :  %s",f_settings_url));
    EPGE_DBG(("fav settings url :  %s",f_settings_fav_url));
    EPGE_DBG(("Block settings url :  %s", f_settings_block_url));
    EPGE_DBG(("Depmode settings url :  %s", f_settings_deployment_url));
    EPGE_DBG(("Profile sync url :  %s", f_settings_profile_url));
    EPGE_DBG(("Get Device info url :  %s", f_settings_get_device_info_url));
    EPGE_DBG(("Avatar sync url :  %s", f_settings_avatar_url));
    EPGE_EXIT_DBG(("FormSyncURLs"));
    return status;
}

static void AttemptNextStep(BOOLEAN abort, BOOLEAN update_nvram, BOOLEAN attempt_next, USHORT sync_flag)
{
    ULONG item = INVALID_CLOUD_SYNC_EVENT;

    EPGE_ENTRY_DBG(("AttemptNextStep"));

    EPGE_DBG(("abort? [%d], update nvram? [%d], attempt next? [%d]",abort, update_nvram, attempt_next));
    EPGE_DBG(("nvram bits [0x%x], progress bits [0x%x] sync_flag [0x%x]",f_sync_progress.nvram_sync_bits,f_sync_progress.pending_sync_items, sync_flag));

    if (update_nvram
        && (f_sync_progress.nvram_sync_bits & sync_flag)
        && (OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag((USHORT)sync_flag, TRUE)))
    {
        EPGE_ERROR_DBG(("STORAGE_API_UpdateGeneralSettingsExSyncFlag failed to update status in nvram"));
    }

    if(abort)
    {
        EPGE_DBG(("Aborting Sync..."));
        NotifySyncCompletion(TRUE);
    }
    else if(!attempt_next)
    {
        EPGE_DBG(("waiting for current action to complete."));
    }
    else if(!VWS_NWM_IsConnected(!f_sync_progress.forced_sync))
    {/*forced sync should be allowed only in connected mode.*/
        EPGE_DBG(("Box is not in connected mode, aborting sync..."));
        NotifySyncCompletion(FALSE);
    }
    else if( OK != UpdateSyncProgress(sync_flag))
    {
        EPGE_DBG(("unable to update sync progress"));
        NotifySyncCompletion(TRUE);
    }
    else if(INVALID_CLOUD_SYNC_EVENT == (item = FindPendingItemToBeSyncedToCloud())
            && !f_sync_progress.process_pending_sync)
    {
        EPGE_DBG(("Sync Queue is empty, ending sync..."));
        NotifySyncCompletion(TRUE);
    }
    else if(INVALID_CLOUD_SYNC_EVENT == item && f_sync_progress.process_pending_sync)
    {
        EPGE_DBG(("attempting pending syn"));
        f_sync_progress.process_pending_sync = FALSE;
        PostSelfCloudSyncEvent(AP_EV_MISC_CLOUDSYNC_PERFORM_SYNC);
    }
    else
    {
        EPGE_DBG(("next activity : [%d]", item));
        PostSelfCloudSyncEvent(item);
    }

    EPGE_EXIT_DBG(("AttemptNextStep"));
}

static void NotifySyncCompletion(BOOLEAN start_timer)
{
    if(!f_sync_progress.forced_sync)
    {
        EPGE_DBG(("notifying NWM..."));
        VWS_NWM_SynchronizationConfirmed(f_syncronization_client_handle);
    }
    if(start_timer && TRUE == CLIENT_GetForceSyncConfig())
    {
        EPGE_DBG(("attempting to starting force sync timer..."));
        StopRandomForcedSyncTimer();
        StartRandomForcedSyncTimer();
    }
    f_sync_progress.nvram_sync_bits = 0U;
    f_sync_progress.pending_sync_items = 0U;
    f_sync_progress.forced_sync = FALSE;
    f_sync_progress.process_pending_sync = FALSE;
}

static STATUS UpdateSyncProgress(USHORT sync_flag)
{
    EPGE_ENTRY_DBG(("UpdateSyncProgress"));

    if(f_sync_progress.pending_sync_items & sync_flag)
    {
        EPGE_DBG(("re-setting 0x[%x] progress bit(s)",sync_flag));
        f_sync_progress.pending_sync_items = f_sync_progress.pending_sync_items ^ sync_flag;
    }

    if(f_sync_progress.nvram_sync_bits & sync_flag)
    {
        EPGE_DBG(("re-setting 0x[%x] cached nvRam bit(s)",sync_flag));
        f_sync_progress.nvram_sync_bits = f_sync_progress.nvram_sync_bits ^ sync_flag;
    }
    EPGE_EXIT_DBG(("UpdateSyncProgress"));
    return OK;
}

static void CheckAndPerformSync(USHORT mandatory_sync_bits)
{
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    EPGE_ENTRY_DBG(("CheckAndPerformSync"));

    EPGE_ERROR_DBG(("pending_sync_items = %d forced_sync = %d mandatory_sync_bits = %d", f_sync_progress.pending_sync_items, f_sync_progress.forced_sync, mandatory_sync_bits));

    if(f_sync_progress.pending_sync_items && f_sync_progress.forced_sync)
    {
        f_sync_progress.process_pending_sync = TRUE;
        EPGE_ERROR_DBG(("Forced sync in progress, not taking any action."));
    }
    else if(f_sync_progress.pending_sync_items)
    {
        EPGE_ERROR_DBG(("Syncing in progress, not taking any action."));
    }
    else if (OK  != STORAGE_API_GetGeneralSettingsEx(&general_settings_ex))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetGeneralSettingsEx failed."));
        VWS_NWM_SynchronizationConfirmed(f_syncronization_client_handle);
    }
    else if(!general_settings_ex.cloud_sync_flag && !mandatory_sync_bits)
    {
        EPGE_DBG(("In sync, nothing to update."));
        VWS_NWM_SynchronizationConfirmed(f_syncronization_client_handle);
    }
    else
    {
        f_sync_progress.nvram_sync_bits = general_settings_ex.cloud_sync_flag;
        f_sync_progress.pending_sync_items = f_sync_progress.nvram_sync_bits|mandatory_sync_bits;
        f_sync_progress.forced_sync = FALSE;

        EPGE_ERROR_DBG(("nvram_sync_bits = 0x%x pending_sync_items = %d forced_sync = %d",
            f_sync_progress.nvram_sync_bits, f_sync_progress.pending_sync_items, f_sync_progress.forced_sync));

        AttemptNextStep(FALSE, FALSE, TRUE, 0U);
    }

    EPGE_EXIT_DBG(("CheckAndPerformSync"));
}

static void PerformForcedSync(USHORT sync_bits)
{
    NVRAM_GENERAL_SETTINGS_EX general_settings_ex = {0};

    EPGE_ENTRY_DBG(("PerformForcedSync"));

    if(f_sync_progress.pending_sync_items)
    {
        EPGE_ERROR_DBG(("Syncing in progress, not attempting any (forced sync) action"));
    }
    else if (OK  != STORAGE_API_GetGeneralSettingsEx(&general_settings_ex))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetGeneralSettingsEx failed."));
        AttemptNextStep(TRUE, FALSE, TRUE, 0U);
    }
    else
    {
        f_sync_progress.nvram_sync_bits = general_settings_ex.cloud_sync_flag;
        f_sync_progress.forced_sync = TRUE;
        f_sync_progress.pending_sync_items = sync_bits;

        AttemptNextStep(FALSE, FALSE, TRUE, 0U);
    }

    EPGE_EXIT_DBG(("PerformForcedSync"));
}

static STATUS PostSelfCloudSyncEvent(ULONG event)
{
    UBYTE dumy_payload = 0U;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("PostSelfCloudSyncEvent"));

    status = APISendSelfEvent(event, (void*)&dumy_payload, 0U);
    if (status != OK )
    {
        EPGE_ERROR_DBG(("Error in posting event to AppTask task %d",event));
    }
    EPGE_DBG(("PostSelfCloudSyncEvent event %d and status %d",event, status));
    EPGE_EXIT_DBG(("PostSelfCloudSyncEvent"));
    return status;
}

static ULONG FindPendingItemToBeSyncedToCloud(void)
{
    ULONG item = INVALID_CLOUD_SYNC_EVENT;
    EPGE_ENTRY_DBG(("FindPendingItemToBeSyncedToCloud"));

    if (CS_PREFERENCES_SYNC_MASKS(f_sync_progress.pending_sync_items))
    {
        item = AP_EV_MISC_CLOUDSYNC_SYNC_PREFERENCES;
        EPGE_DBG(("FindPendingItemToBeSyncedToCloud AP_EV_MISC_CLOUDSYNC_SYNC_PREFERENCES"));
    }
    else if (f_sync_progress.pending_sync_items & E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK)
    {
        item = AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE;
        EPGE_DBG(("FindPendingItemToBeSyncedToCloud AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE"));
    }
    else if (f_sync_progress.pending_sync_items & E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK)
    {
        item = AP_EV_MISC_CLOUDSYNC_SYNC_FAV_CHANNELS;
        EPGE_DBG(("FindPendingItemToBeSyncedToCloud AP_EV_MISC_CLOUDSYNC_SYNC_FAV_CHANNELS"));
    }
    else if (f_sync_progress.pending_sync_items & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK)
    {
        item = AP_EV_MISC_CLOUDSYNC_SYNC_BLOCKED_CHANNELS;
        EPGE_DBG(("FindPendingItemToBeSyncedToCloud E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK"));
    }
    else if (f_sync_progress.pending_sync_items & E_NV_GSEX_CS_PROFILE_BIT_MASK)
    {
        item = AP_EV_MISC_CLOUDSYNC_SYNC_PROFILE;
        EPGE_DBG(("FindPendingItemToBeSyncedToCloud E_NV_GSEX_CS_PROFILE_BIT_MASK"));
    }
    else
    {
        EPGE_ERROR_DBG(("FindPendingItemToBeSyncedToCloud No Item found"));
    }

    EPGE_DBG(("FindPendingItemToBeSyncedToCloud event %d flag 0x%x",item ,f_sync_progress.pending_sync_items));
    EPGE_EXIT_DBG(("FindPendingItemToBeSyncedToCloud"));
    return item;
}

/*callback handlers*/

static size_t CloudSync_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t length = 0U;
    size_t realloc_size = 0U;
    CLOUDSYNC_USERDATA* cs_user_data = NULL;
    char *realloced_mem = NULL;
    BOOLEAN incomplete = FALSE;

    EPGE_ENTRY_DBG(("CloudSync_HttpWriteCB"));

    EPGE_DBG(("CloudSync_HttpWriteCB buffer %p, size %d, nitems %d, outstream %p",buffer,size,nitems,outstream));
    if(outstream)
    {
        cs_user_data = (CLOUDSYNC_USERDATA*)outstream;
        length = (size * nitems);
        EPGE_DBG(("CloudSync_HttpWriteCB length %d",length));

        if ((length > 0U) && (buffer != NULL))
        {
            if (cs_user_data->response_payload)
            {
                realloc_size = cs_user_data->response_payload_len + length;
                /* Reallocating the buffer if response data comes chunk by chunk */
                realloced_mem = (char*)APIRealloc(cs_user_data->response_payload, realloc_size);

                if(realloced_mem)
                {
                    cs_user_data->response_payload = realloced_mem;
                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((cs_user_data->response_payload + cs_user_data->response_payload_len),
                        length, buffer, length);
                    cs_user_data->response_payload_len += length;
                }
                else
                {
                    length = 0U;
                    incomplete = TRUE;
                    EPGE_ERROR_DBG(("HTTP Response buffer memory RE allocatoin failed,RE Alloc size:%u", realloc_size));
                }
            }
            else
            {
                /* Considers the first chunk of http response */
                cs_user_data->response_payload = (char*)APIMalloc(length);
                if (cs_user_data->response_payload != NULL)
                {
                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((cs_user_data->response_payload + cs_user_data->response_payload_len),
                        length, buffer, length);
                    cs_user_data->response_payload_len += length;
                }
                else
                {
                    length = 0U;
                    incomplete = TRUE;
                    EPGE_ERROR_DBG(("HTTP Response buffer memory allocation failed, Alloc size:%u",length));
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Userdata NULL or invalid session handle"));
    }

    if(incomplete && cs_user_data && cs_user_data->response_payload)
    {
        APIFree(cs_user_data->response_payload);
        cs_user_data->response_payload = NULL;
        cs_user_data->response_payload_len = 0;
    }
    EPGE_EXIT_DBG(("CloudSync_HttpWriteCB"));
    return length;
}

static size_t CloudSync_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    EPGE_ENTRY_DBG(("CloudSync_HttpHeaderCB"));

    EPGE_EXIT_DBG(("CloudSync_HttpHeaderCB"));
    return (size * nitems);
}

static void CloudSync_AsyncCB(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data)
{
    CLOUDSYNC_USERDATA* cs_user_data = (CLOUDSYNC_USERDATA*)user_data;
    ULONG http_code = 0U;
    SYSTEM_STATUS get_info_status = SYSTEM_STATUS_NOT_OK;
    STATUS post_status = NOT_OK;

    EPGE_ENTRY_DBG(("CloudSync_AsyncCB"));
    EPGE_DBG(("CloudSync_AsyncCB session_handle %p, status 0x%x, event %d, user_data %p",session_handle, status, event, user_data));
    if(HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        EPGE_ERROR_DBG(("request failed, event [%d]",event));
    }
    else if(!IsSystemStatusOK(get_info_status = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        EPGE_ERROR_DBG(("HTTP_API_GetInfo failed [0x%x], treating this as request failure.",get_info_status));
    }

    /*No more info is required from the session, destroying it.*/
    HTTP_API_SessionDestroy(session_handle);

    if(!cs_user_data)
    {
        EPGE_ERROR_DBG(("user data is NULL, cannot identify the request source. Aborting sync."));
    }
    else
    {
        EPGE_DBG(("http code %d", http_code));
        if((cs_user_data->progress == E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK) && (http_code == 200))
        {
#ifdef ENABLE_CLOUD_SYNC
            CLOUD_SYNC_DeploymentModeSynced();
#endif
        }
        else if ((200 != http_code) && (cs_user_data->progress == E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK))
        {
            StartDeploymentModeSyncTimer();
        }

        /* Need to notify only in case of sync request */
        if (cs_user_data->single_action == FALSE)
        {
            if(200 != http_code)
            {
                EPGE_ERROR_DBG(("request failed, http code %d",http_code));
            }
            else if (OK != (post_status = APISendSelfEvent(AP_EV_MISC_CLOUDSYNC_HTTP_ASYNC_RESP_CB,
                            (void *)&cs_user_data, sizeof(CLOUDSYNC_USERDATA **))))
            {
                EPGE_ERROR_DBG(("Error in posting event to App task."));
            }

            if(OK != post_status)
            {
                EPGE_ERROR_DBG(("user data [%p], http code [%d], self post status [%d],cleaning up..."
                    ,cs_user_data, http_code, post_status));
                AttemptNextStep(FALSE, FALSE, TRUE, cs_user_data->progress);
                CleanUpUserData(&cs_user_data);
            }
        }

    }

    EPGE_EXIT_DBG(("CloudSync_AsyncCB"));
}


static size_t AsyncCBForReadPutPayload(char *buffer, size_t size, size_t n_items, void *in_stream)
{
    CLOUDSYNC_USERDATA *user_data = (CLOUDSYNC_USERDATA *)in_stream;
    size_t len = size * n_items;

    EPGE_ENTRY_DBG(("AsyncCBForReadPutPayload"));

    EPGE_DBG(("size (%d) * n_items (%d) = (%d), offset %d", size, n_items, size*n_items, user_data->request_payload_offset));

    if(len > 0)
    {
        len = strnlen_s((const char *)user_data->request_payload, (size*n_items));
        memcpy_s((void *)buffer, len,(const void *)(user_data->request_payload + user_data->request_payload_offset), len);
        user_data->request_payload_offset += len;

        EPGE_DBG(("Bytes copied (%d), offset %d", len, user_data->request_payload_offset));
    }
    else
    {
        EPGE_DBG(("Data transfer ending. len (%d), offset (%d)", len, user_data->request_payload_offset));
    }

    EPGE_EXIT_DBG(("AsyncCBForReadPutPayload"));
    return (len);
}

static void NWMSynchronizationCallback(VWS_NWM_SYNC_EVENT event)
{
    EPGE_ENTRY_DBG(("NWMSynchronizationCallback"));

    EPGE_DBG(("Got NWM sync callback event %d ==>Start SYNC",event));
    /* if ethernet/wifi connected is restored then randomise the cloud sync*/
    SetRandomCloudSyncNeed(TRUE);
    PostSelfCloudSyncEvent(AP_EV_MISC_CLOUDSYNC_PERFORM_SYNC);
    EPGE_EXIT_DBG(("NWMSynchronizationCallback"));
}

/*Exposed API's*/

void CloudSync_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    CLOUD_SYNC_FEATURE_MASK feature_flag = CLOUD_SYNC_FEATURE_MASK_ALL;

    EPGE_ENTRY_DBG(("CloudSync_Init"));

    feature_flag = CLIENT_GetCloudSyncFeatureMask();

    /*
     * In case of Partial feature new client cfg has to be introduced which will
     * tell which are the features to be synced
     */
    EPGE_DBG(("CLIENT_GetCloudSyncFeatureMask feature_flag[%d]", feature_flag));

    if (feature_flag == CLOUD_SYNC_FEATURE_MASK_NONE)
    {
        EPGE_DBG(("CLIENT_GetCloudSyncFeatureMask is NONE in client_cfg"));
        return;
    }

    if (OK != HTTPCLIENT_API_Initialise())
    {
        EPGE_ERROR_DBG(("HTTPCLIENT_API_Initialise failed"));
    }
    else if (!IsSystemStatusOK(status = APPENGINE_CreateSysUtilContext()))
    {
        EPGE_ERROR_DBG(("AppEngine System context creation failed 0x%x",status));
    }
    else if(!IsSystemStatusOK(status = FormSyncURLs()))
    {
        EPGE_ERROR_DBG(("failed to form sync url's 0x%x",status));
    }
#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
    else if (!IsSystemStatusOK(status = RegisterForSekUpdate()))
    {
        EPGE_DBG((" RegisterForSekUpdate failed status[0x%x]", status));
    }
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE */
    else if(!IsSystemStatusOK(status = VWS_NWM_RegisterSynchronizationCallback(
                                            NWMSynchronizationCallback,
                                            &f_syncronization_client_handle)))
    {
        EPGE_ERROR_DBG(("failed to register NWM sync callback 0x%x",status));
    }
    else if(!VWS_NWM_IsConnected(FALSE))
    {
        EPGE_ERROR_DBG(("In cloud sync init, box not in connected mode, Wait for NWM notification to perform sync."));
    }
    else if(OK != PostSelfCloudSyncEvent(AP_EV_MISC_CLOUDSYNC_PERFORM_SYNC))
    {
        EPGE_ERROR_DBG(("Error in posting event to App task"));
    }
    else
    {
        EPGE_DBG((" CloudSync Init is successful"));
    }

    EPGE_EXIT_DBG(("CloudSync_Init"));
}

/*Event Handlers*/
STATUS CloudSync_EventHandler(ULONG event, void *payload)
{
    EPGE_ENTRY_DBG(("CloudSync_EventHandler"));
    EPGE_DBG(("event [0x%x], payload [%p]", event, payload));

    EPGE_DBG((" CloudSync_EventHandler is_sek_updated[%s] ",
        f_sync_progress.is_sek_updated ? "TRUE" : "FALSE"));

    switch(event)
    {
        case AP_EV_MISC_CLOUDSYNC_HTTP_ASYNC_RESP_CB:
            HandleHttpResponse(*((CLOUDSYNC_USERDATA **)payload));
            break;
        case AP_EV_MISC_CLOUDSYNC_PERFORM_SYNC:
            if(TRUE == CLIENT_GetForceSyncConfig())
            {
                if(f_favorite_cloudsync_timer_id == API_TIMER_ID_INVALID)
                {   /*if time is not run and random sync is needed then*/
                    if(GetRandomCloudSyncNeed())
                    {
                        /*start for timer fav and do blocked channel sync immediatly*/
                        StartRandomFavoriteCloudSyncTimer((TAG)FALSE);
                        CheckAndPerformSync(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
                    }
                    else
                    {
                        CheckAndPerformSync(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK
                                        | E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);

                    }
                }
                else
                {
                    /*if timer already on for fav sync then do only do sync for blocked */
                    CheckAndPerformSync(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
                }
            }
            else
            {
                CheckAndPerformSync(0U);
            }
            break;
        case AP_EV_MISC_CLOUDSYNC_SYNC_PREFERENCES:
            SyncUserPreferences();
            break;
        case AP_EV_MISC_CLOUDSYNC_SYNC_FAV_CHANNELS:
            SyncFavAndBlockedChannels(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);
            break;
        case AP_EV_MISC_CLOUDSYNC_SYNC_BLOCKED_CHANNELS:
            SyncFavAndBlockedChannels(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
            break;
        case AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE:
            SyncDeploymentmode((*((USHORT *)payload)) == PERFORM_STANDALONE_UPDATE);
            break;
        case AP_EV_MISC_CLOUDSYNC_SYNC_PROFILE:
            SyncProfiles(PROFILE_SYNC_TYPE_GET_ACTIVE_PROFILE);
            break;
        case AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC:
            /* if alresy fav is in sync the do only blocked */
            if(f_favorite_cloudsync_timer_id == API_TIMER_ID_INVALID)
            {
                if(GetRandomCloudSyncNeed())
                {
                    StartRandomFavoriteCloudSyncTimer((TAG)TRUE);
                    PerformForcedSync(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
                }
                else
                {
                    PerformForcedSync((E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK
                                   | E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK));
                }
            }
            else
            {
                PerformForcedSync(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK);
            }
            break;
        default:
            EPGE_DBG(("unknown event [0x%x]",event));
            break;
    }

    EPGE_EXIT_DBG(("CloudSync_EventHandler"));
    return OK;
}

STATUS CloudSync_Perform_ForcedSync(void)
{
    STATUS status = NOT_OK;
    USHORT payload = 0U;

    EPGE_ENTRY_DBG(("CloudSync_Perform_ForcedSync"));

    if(OK != (status = APISendSelfEvent(AP_EV_MISC_CLOUDSYNC_PERFORM_FORCED_SYNC,
                                            (void*)&payload,
                                            0U)))
    {
        EPGE_ERROR_DBG(("Failed to post event to App task (forced sync)"));
    }

    EPGE_EXIT_DBG(("CloudSync_Perform_ForcedSync"));
    return status;
}

STATUS CloudSync_Perform_Sync(ULONG event)
{
    STATUS status = NOT_OK;
    USHORT payload = PERFORM_STANDALONE_UPDATE;

    EPGE_ENTRY_DBG(("CloudSync_Perform_DepmodeSync"));

    if ((event != AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE) &&
        (event != AP_EV_MISC_CLOUDSYNC_SYNC_PROFILE))
    {
        EPGE_ERROR_DBG(("Event not supported!!!!"));
    }
    else
    {
        /* Handling shall be done in APPEngine context */
        if(OK != (status = APISendSelfEvent(event,
                                                (void*)&payload,
                                                sizeof(payload))))
        {
            EPGE_ERROR_DBG(("Failed to post event to App task (forced sync)"));
        }
    }

    EPGE_EXIT_DBG(("CloudSync_Perform_DepmodeSync"));
    return status;
}


static void HandleHttpResponse(CLOUDSYNC_USERDATA *user_data)
{
    USHORT progress = 0U;
    BOOLEAN next_activity = TRUE;
    char *channels_payload = NULL;
    BOOLEAN update_nvram = FALSE;
    char *realloced_mem = NULL;
    CLOUDSYNC_HTTP_REQ_TYPE next_req_type = 0;

    EPGE_ENTRY_DBG(("HandleHttpResponse"));
    EPGE_DBG(("user_data : %p",user_data));
    if(user_data)
    {
        progress = user_data->progress;
        EPGE_DBG(("(before processing resp) req type : %d, progress : 0x%x",
         user_data->req_type, progress));

        switch(user_data->req_type)
        {
            case CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET:
            case CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_GET:

                next_req_type = (user_data->req_type == CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_GET)?
                    CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_PUT:CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_PUT;

                if (user_data->response_payload && user_data->response_payload_len > 0)
                {/*Null terminate the response buffer. System util API to parse json
                  *expects a NULL terminated string*/
                    realloced_mem = (char*)APIRealloc(user_data->response_payload, ++user_data->response_payload_len);

                    if(!realloced_mem)
                    {
                        EPGE_ERROR_DBG(("HTTP Response buffer memory RE allocatoin failed,RE Alloc size:%u", user_data->response_payload_len));
                    }
                    else
                    {
                        user_data->response_payload = realloced_mem;
                        user_data->response_payload[user_data->response_payload_len-1] = 0;
                        EPGE_DBG(("[RESPONSE]->NULL terminated resp: response_payload_len : %d, response_payload %s",user_data->response_payload_len,user_data->response_payload));

                        if(!IsSystemStatusOK(ParseCloudPayloadAndProcessSyncRequest(user_data->response_payload, user_data->response_payload_len, &channels_payload, user_data->req_type)))
                        {
                            EPGE_ERROR_DBG(("failed to process favorite/blocked channels GET payload."));
                        }
                        else if(!channels_payload)
                        {
                            /*Nothing to update in cloud, proceed to the next activity.*/
                            update_nvram = TRUE;
                            EPGE_DBG(("cloud favorite/blocked channels already in sync."));
                        }
                        else if(!IsSystemStatusOK(UpdateFavOrBlockedChannelsInCloud(channels_payload, next_req_type)))
                        {
                            APPENGINE_GetSysUtilContext()->freeFn(channels_payload);
                            channels_payload = NULL;
                            EPGE_ERROR_DBG(("failed to send favorite channels put request."));
                        }
                        else
                        {
                            EPGE_DBG(("fav or blocked channels PUT request sent, waiting for response..."));
                            /*Wait for the PUT request made in 'UpdateFavOrBlockedChannelsInCloud'.*/
                            next_activity = FALSE;
                        }
                    }
                }
            break;

            case CLOUDSYNC_HTTP_REQ_TYPE_PREFERENCES_POST:
            case CLOUDSYNC_HTTP_REQ_TYPE_FAV_CHANNELS_PUT:
            case CLOUDSYNC_HTTP_REQ_TYPE_BLOCK_CHANNELS_PUT:
            case CLOUDSYNC_HTTP_REQ_TYPE_DEPLOYMENTMODE_PUT:
                update_nvram = TRUE;
                break;

            case CLOUDSYNC_HTTP_REQ_TYPE_ACTIVE_PROFILE_GET:
            case CLOUDSYNC_HTTP_REQ_TYPE_PROFILES_GET:
            case CLOUDSYNC_HTTP_REQ_TYPE_AVATAR_GET:
                if (user_data->response_payload && user_data->response_payload_len > 0)
                {/*Null terminate the response buffer. System util API to parse json
                  *expects a NULL terminated string*/
                    realloced_mem = (char *)APIRealloc(user_data->response_payload, ++user_data->response_payload_len);
                    if (!realloced_mem)
                    {
                        EPGE_ERROR_DBG(("HTTP Response buffer memory RE allocation failed,"
                                "RE Alloc size:%u", user_data->response_payload_len));
                    }
                    else
                    {
                        user_data->response_payload = realloced_mem;
                        user_data->response_payload[user_data->response_payload_len-1] = 0;
                        EPGE_DBG(("[RESPONSE]->NULL terminated resp: response_payload_len: %d,"
                            " response_payload %s",user_data->response_payload_len,user_data->response_payload));

                        if (!IsSystemStatusOK(HandleProfileSyncResponse(user_data->response_payload,
                                user_data->response_payload_len, &channels_payload, user_data->req_type)))
                        {
                            EPGE_ERROR_DBG(("failed to process Profile/Avatar GET payload."));
                        }
                        else
                        {
                            /* Waiting for all response to be processed */
                            next_activity = FALSE;
                            progress = 0;
                        }
                    }
                }
                break;

            default:
                EPGE_ERROR_DBG(("Ignoring unknown request. [%d]",user_data->req_type));
            break;
        }
        EPGE_DBG(("(after processing resp) req type : %d, progress : 0x%x",
         user_data->req_type, progress));

        EPGE_DBG(("cleaning up user data, req / resp buffers."));
        CleanUpUserData(&user_data);
    }
    /*Attempt next activity*/
    AttemptNextStep(FALSE, update_nvram, next_activity, progress);
    EPGE_EXIT_DBG(("HandleHttpResponse"));
}

static BOOLEAN AddLcnToNvramFavoriteList(NVRAM_FAVORITE_CHANNEL *nv_fav_channels,
    _in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram)
{
    USHORT fav_index = 0;
    BOOLEAN is_item_added = FALSE;

    EPGE_ENTRY_DBG(("AddLcnToNvramFavoriteList"));

    for (; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        if (nv_fav_channels[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
        {
            nv_fav_channels[fav_index].pseudo_ch = pseudo_ch;
            nv_fav_channels[fav_index].user_id = 0;
            added_to_nvram[fav_index] = TRUE;
            is_item_added = TRUE;
            break;
        }
    }
    EPGE_DBG(("AddLcnToNvramFavoriteList LCN added %d found %s",pseudo_ch,
        (is_item_added == TRUE) ? "TRUE" : "FALSE"));
    return is_item_added;
}

static BOOLEAN IsLcnInNvRamFavList(_in_ NVRAM_FAVORITE_CHANNEL *fav_channels,
                    _in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram)
{
    USHORT fav_index = 0;
    BOOLEAN is_item_found = FALSE;

    EPGE_ENTRY_DBG(("IsLcnInNvRamFavList"));

    for ( ; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        if (fav_channels[fav_index].pseudo_ch == pseudo_ch)
        {
            is_item_found = TRUE;
            added_to_nvram[fav_index] = TRUE;
            break;
        }
    }

    EPGE_DBG(("IsLcnInNvRamFavList LCN %d found %s", pseudo_ch, (is_item_found == TRUE) ? "TRUE" : "FALSE"));
    return is_item_found;
}

static BOOLEAN AddLcnToNvramBlockedList(_in_ NVRAM_BLOCKED_CHANNEL *nv_block_channels,
    _in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram)
{
    USHORT block_index = 0;
    BOOLEAN is_item_added = FALSE;

    EPGE_ENTRY_DBG(("AddLcnToNvramBlockedList"));

    for (; block_index < EPGE_NV_MAX_BLOCKED_SERVICES; block_index++)
    {
        if (nv_block_channels[block_index].pseudo_channel == ILLEGAL_CHANNEL_NUMBER)
        {
            nv_block_channels[block_index].pseudo_channel = pseudo_ch;
            added_to_nvram[block_index] = TRUE;
            is_item_added = TRUE;
            break;
        }
    }
    EPGE_DBG(("AddLcnToNvramBlockedList LCN added %d found %s",pseudo_ch,
        (is_item_added == TRUE) ? "TRUE" : "FALSE"));
    return is_item_added;
}

static BOOLEAN IsLcnInNvRamBlockedList(_in_ NVRAM_BLOCKED_CHANNEL *nv_block_channels,
    _in_ USHORT pseudo_ch, _out_ BOOLEAN *added_to_nvram)
{
    USHORT block_index = 0;
    BOOLEAN is_item_found = FALSE;

    EPGE_ENTRY_DBG(("IsLcnInNvRamBlockedList"));

    for ( ; block_index < EPGE_NV_MAX_BLOCKED_SERVICES; block_index++)
    {
        if (nv_block_channels[block_index].pseudo_channel == pseudo_ch)
        {
            is_item_found = TRUE;
            added_to_nvram[block_index] = TRUE;
            break;
        }
    }

    EPGE_DBG(("IsLcnInNvRamBlockedList LCN %d found %s", pseudo_ch, (is_item_found == TRUE) ? "TRUE" : "FALSE"));
    return is_item_found;
}

static void CleanUpJsonItem(_in_ SYSTEMUTIL_JSON_Item cloud_channel_array,
                            _in_ SYSTEMUTIL_JSON_Item combined_channel_array,
                            _in_ SYSTEMUTIL_DLIST_List_t list)
{
    if (cloud_channel_array)
    {
        SYSTEMUTIL_JSON_Item_Delete(cloud_channel_array);
        cloud_channel_array = NULL;
    }

   if (combined_channel_array)
    {
        SYSTEMUTIL_JSON_Item_Delete(combined_channel_array);
        combined_channel_array = NULL;
    }

    if(list)
    {
        SYSTEMUTIL_DLIST_DestroyNodes(list);
        SYSTEMUTIL_DLIST_Destroy(list);
        list = NULL;
    }
}

static SYSTEM_STATUS CheckAndAddFavChannelsInNvram(char **cloud_fav_list, SYSTEMUTIL_CTX_Context ctx,
    uint32_t cloud_channels_count, BOOLEAN any_nvram_activity_occured)
{
    BOOLEAN is_item_removed_from_nvram = FALSE;
    BOOLEAN is_item_added_to_nvram = FALSE;
    USHORT fav_index = 0;
    USHORT pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS api_status = DP_API_STATUS_NOT_OK;
    BOOLEAN added_to_nvram[EPGE_NV_MAX_FAV_SERVICES] = {0};
    NVRAM_FAVORITE_CHANNEL nv_fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    EPGE_ENTRY_DBG(("CheckAndAddFavChannelsInNvram"));

    if (OK != STORAGE_API_GetFavoriteList(nv_fav_channels))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetFavoriteList failed"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
        if(cloud_channels_count == 0)
        {
            /* if Cloud data is empty, STB data should also be empty
               if any_nvram_activity_occured(dirty bit) is not set */
            api_status = DP_API_STATUS_OK;
            EPGE_DBG((" Favorite Cloud Count is 0, api_status[0x%x] ",api_status));
        }

        for (fav_index = 0; fav_index < cloud_channels_count; fav_index++)
        {
            EPGE_DBG(("CheckAndAddFavChannelsInNvram  index %d Service key  %s ",
                fav_index, cloud_fav_list[fav_index]));
            api_status = DPPService_API_GetLCNByServiceKey((char *)cloud_fav_list[fav_index], &pseudo_ch);
            if(DP_API_STATUS_NO_DATA == api_status)
            {
                EPGE_DBG(("LCN for serviceKey[%s] was most likely removed by the broadcaster. Ignoring it.",
                            cloud_fav_list[fav_index]));
                 /* Even though the service key for few services are missing in DB, still other services should get
                 * synced . Hence updating the status */
                api_status = DP_API_STATUS_OK;
                continue;
            }
            else if(DP_API_STATUS_OK != api_status) {
                EPGE_ERROR_DBG(("failed to get to LCN from service key. api_status 0x%x service Key %s",
                    api_status, cloud_fav_list[fav_index]));
                    status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else if(TRUE == IsLcnInNvRamFavList(nv_fav_channels, pseudo_ch, added_to_nvram))
            {
                EPGE_DBG((" Fav Channel is present in Nvram %d",pseudo_ch));
            }
            else if (FALSE == AddLcnToNvramFavoriteList(nv_fav_channels, pseudo_ch, added_to_nvram))
            {
                /*To do item , incase of max limit of nvram */
                EPGE_DBG((" Failed to add Fav Channel is Nvram %d ",pseudo_ch));
            }
            else
            {
                is_item_added_to_nvram = TRUE;
            }
        }

        if (api_status == DP_API_STATUS_OK && status == SYSTEM_STATUS_OK)
        {
            /* This block is to handle usecase when there is no nvram activity occured
                and favorite service has been removed in cloud */
            if(!any_nvram_activity_occured)
            {
                for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
                {
                    if(nv_fav_channels[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER && added_to_nvram[fav_index] == FALSE)
                    {
                        nv_fav_channels[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        is_item_removed_from_nvram = TRUE;
                    }
                }
            }

            /*If any cloud fav is missing from nvram , same need to updated in nvram and data provider*/
            if ((is_item_added_to_nvram || is_item_removed_from_nvram) &&
                (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)nv_fav_channels, DBS_DB_FAVDB)))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("DBS_API_CommitList for favourite failed"));
            }
        }
    }

    EPGE_DBG(("CheckAndAddFavChannelsInNvram  return status %d Nvram Updated  [added]%s [removed]%s", status,
        (is_item_added_to_nvram == TRUE)? "TRUE" : "FALSE", (is_item_removed_from_nvram == TRUE)? "TRUE" : "FALSE"));
    return status;
}

static SYSTEM_STATUS CheckAndAddBlockedChannelsInNvram(char **cloud_block_list, SYSTEMUTIL_CTX_Context ctx,
    uint32_t cloud_channels_count, BOOLEAN any_nvram_activity_occured)
{
    BOOLEAN is_item_removed_from_nvram = FALSE;
    BOOLEAN is_item_added_to_nvram = FALSE;
    BOOLEAN is_current_channel_blocked= FALSE;
    USHORT block_index = 0;
    USHORT pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
    USHORT current_ch_lcn = ILLEGAL_CHANNEL_NUMBER;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS api_status = DP_API_STATUS_NOT_OK;
    BOOLEAN added_to_nvram[EPGE_NV_MAX_BLOCKED_SERVICES] = {0};
    NVRAM_BLOCKED_CHANNEL nv_block_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    EPGE_ENTRY_DBG(("CheckAndAddBlockedChannelsInNvram"));

    if (OK != STORAGE_API_GetBlockedChannelList(nv_block_channels))
    {
        EPGE_ERROR_DBG(("STORAGE_API_GetBlockedChannelList failed"));
    }
    else
    {
        /* Get current tuned channel */
        GetCurrentTunedLiveChannel(&current_ch_lcn);

        status = SYSTEM_STATUS_OK;
        if(cloud_channels_count == 0)
        {
            /* if Cloud data is empty, STB data should also be empty
               if any_nvram_activity_occured(dirty bit) is not set */
            api_status = DP_API_STATUS_OK;
            EPGE_DBG((" Blocked Cloud Count is 0, api_status[0x%x] ",api_status));
        }

        for (block_index = 0; block_index < cloud_channels_count; block_index++)
        {
            EPGE_DBG(("CheckAndAddBlockedChannelsInNvram  index %d Service key  %s ",
                block_index, cloud_block_list[block_index]));
            api_status = DPPService_API_GetLCNByServiceKey((char *)cloud_block_list[block_index], &pseudo_ch);
            if(DP_API_STATUS_NO_DATA == api_status)
            {
                EPGE_DBG(("LCN for serviceKey[%s] was most likely removed by the broadcaster. Ignoring it.",
                            cloud_block_list[block_index]));
                /* Even though the service key for few services are missing in DB, still other services should get
                 * synced . Hence updating the status */
                api_status = DP_API_STATUS_OK;
                continue;
            }
            else if(DP_API_STATUS_OK != api_status) {
                EPGE_ERROR_DBG(("failed to get to LCN from service key. api_status 0x%x service Key %s",
                    api_status, cloud_block_list[block_index]));
                    status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else if (TRUE == IsLcnInNvRamBlockedList(nv_block_channels, pseudo_ch, added_to_nvram))
            {
                EPGE_DBG((" Blocked Channel is present in Nvram %d",pseudo_ch));
            }
            else if (FALSE == AddLcnToNvramBlockedList(nv_block_channels, pseudo_ch, added_to_nvram))
            {
                /*To do item , incase of max limit of nvram */
                EPGE_DBG((" Failed to add Blocked Channel is Nvram %d ",pseudo_ch));
            }
            else
            {
                is_item_added_to_nvram = TRUE;
                /* Check if channel is blocked only if it gets added now to NVRAM */
                EPGE_DBG((" Block if current Blocked Channel pseudo_ch[%d] current_ch_lcn[%d] ", pseudo_ch, current_ch_lcn));
                if(current_ch_lcn != ILLEGAL_CHANNEL_NUMBER && current_ch_lcn == pseudo_ch)
                {
                    is_current_channel_blocked = TRUE;
                }
            }
        }

        if (api_status == DP_API_STATUS_OK && status == SYSTEM_STATUS_OK)
        {
            /* This block is to handle usecase when there is no nvram activity occured
                and blocked service has been removed in cloud */
            if(!any_nvram_activity_occured)
            {
                for (block_index = 0; block_index < EPGE_NV_MAX_BLOCKED_SERVICES; block_index++)
                {
                    if(nv_block_channels[block_index].pseudo_channel != ILLEGAL_CHANNEL_NUMBER && added_to_nvram[block_index] == FALSE)
                    {
                        nv_block_channels[block_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
                        is_item_removed_from_nvram = TRUE;
                    }
                }
            }

            /*If any cloud blocked is missing from nvram , same need to updated in nvram and data provider*/
            if ((is_item_added_to_nvram || is_item_removed_from_nvram) && (DP_API_STATUS_OK !=
                DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)nv_block_channels, DBS_DB_BLKDB)))
            {
                status = SYSTEM_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("DBS_API_CommitList for Blocked failed"));
            }
            /* Need to Block video for current channel as current channel got Blocked on cloud */
            else if(is_current_channel_blocked && (OK != ENGAPIBlockedHandleCurrentChannel(current_ch_lcn)))
            {
                EPGE_ERROR_DBG(("Failed to post Blocked Notification for current Channel LCN[%d] ",current_ch_lcn));
            }
        }
    }

    EPGE_DBG(("CheckAndAddBlockedChannelsInNvram  return status %d Nvram Updated  [added]%s [removed]%s", status,
        (is_item_added_to_nvram == TRUE)? "TRUE" : "FALSE", (is_item_removed_from_nvram == TRUE)? "TRUE" : "FALSE"));
    return status;
}

void GetCurrentTunedLiveChannel(_out_ USHORT *current_ch_lcn)
{
    STATUS                  status                      = ERROR;
    LOCATOR                 locator                     = {0};
    EPG_SERVICE_INFO        serv_info                   = {{0}};
    XCONNECTION             xconnection                 = XCONNECTION_INVALID;
    STREAM_TYPE             stream_type                 = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("GetCurrentTunedLiveChannel"));

    if ( OK == (status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator)))
    {
        EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel current locator Type:%d", locator.loc_type));
        if (locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
            EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel Stream Type:%d", stream_type));
            if ((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
            }
        }
    }

    if( OK == (status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator, &serv_info)))
    {
        *current_ch_lcn = serv_info.actual_channel_num ;
    }

    EPGE_DBG(("GetCurrentTunedLiveChannel current_ch_lcn: %d ",*current_ch_lcn));
    EPGE_EXIT_DBG(("GetCurrentTunedLiveChannel"));
}

/*timer functions*/
static STATUS RandomRetryTimerExpiryCallback(TAG param)
{
    OPERATING_MODES current_mode = NORMAL_MODE;
    STATUS          api_standby_status = NOT_OK;
    EPGE_ENTRY_DBG(("RandomRetryTimerExpiryCallback"));

    /*callback is one time only, need to start timer again*/
    f_cloudsync_timer_id = API_TIMER_ID_INVALID;
    if(!VWS_NWM_IsConnected(FALSE))
    {
        EPGE_ERROR_DBG(("Box in TLC mode, not taking any action."));
    }
    else if(OK != (api_standby_status = APIGetSTBOperatingMode(&current_mode))
            && NORMAL_MODE != current_mode)
    {
        EPGE_ERROR_DBG(("APIGetStandby status [%d], mode [%d]",api_standby_status, current_mode));
    }
    else
    {
        EPGE_DBG(("attempting to perform forced sync"));
        CloudSync_Perform_ForcedSync();
    }
    return OK;
}

static STATUS DepmodeRetryTimerExpiryCallback(TAG param)
{
    EPGE_ENTRY_DBG(("DepmodeRetryTimerExpiryCallback"));

    /*callback is one time only, need to start timer again*/
    f_depmodesync_timer_id = API_TIMER_ID_INVALID;
    if(!VWS_NWM_IsConnected(FALSE))
    {
        EPGE_ERROR_DBG(("Box in TLC mode, not taking any action."));

        /* update cloud sync dirty flag for deployment mode */
        if ( OK !=STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_DEPLOYMENTMODE_BIT_MASK, FALSE))
        {
            EPGE_ERROR_DBG(("in TLC mode, failed to set dirty bit for deployment mode."));
        }
    }
    else
    {
        EPGE_DBG(("attempting to perform depmode update"));
        if (CloudSync_Perform_Sync(AP_EV_MISC_CLOUDSYNC_SYNC_DEPLOYMENT_MODE) != 0)
        {
            EPGE_ERROR_DBG(("Failed to update the depmode!!!"));
        }
    }
    return OK;
}

static void SetSrandSeed(void)
{
    ULONG seed = 0;
    ULONG device_id = 0;

    EPGE_ENTRY_DBG(("SetSrandSeed"));
    ENGAPIAppBaseGetCurrentUTCTimeAsLong(&seed);
    EPGE_DBG((" current ansi_time [%lu]", seed));

    /*Read the smart Card id and add to seed to make it unique*/
    if (OK == VIDEOGUARD_GetSmartCardID(&device_id))
    {
        seed = device_id + seed;
    }

    srand(seed);
    EPGE_DBG(("seed [%ul] device_id [%d] ", seed, device_id));
}

static void StartDeploymentModeSyncTimer(void)
{
    ULONG delay=0;/*milliseconds*/

    EPGE_ENTRY_DBG(("StartDeploymentModeSyncTimer"));
    if (API_TIMER_ID_INVALID != f_depmodesync_timer_id)
    {
        EPGE_ERROR_DBG(("timer already running, id [0x%x]",f_depmodesync_timer_id));
    }
    else
    {
         SetSrandSeed();

        if (f_depmode_update_delay == DEPMODE_TIMERSTATUS_UNINITIALISED)
        {
            f_depmode_update_delay = DEPMODE_TIMERSTATUS_RANDOMIZED;

            /*adding a few random seconds [0 to (CLOUDSYNC_DEPMODE_SYNC_TIMER_INITIAL_DELAY_IN_MINS * 60)-1]*/
            delay = (ULONG)(1000 *(rand() % (CLOUDSYNC_DEPMODE_SYNC_TIMER_INITIAL_DELAY_IN_MINS * 60)));
        }
        else
        {
            f_depmode_update_delay = DEPMODE_TIMERSTATUS_REGULAR;
            delay = (CLOUDSYNC_DEPMODE_SYNC_TIMER_DELAY_IN_MINS * 60 * 1000);
        }

        TIMERUTIL_StartTimer(&f_depmodesync_timer_id, delay,DepmodeRetryTimerExpiryCallback,NULL);
        EPGE_DBG(("delay [%d]milliseconds, f_cloudsync_timer_id [0x%x]",delay,f_depmodesync_timer_id));
    }
}

static void StartRandomForcedSyncTimer(void)
{
    ULONG delay = (CLOUDSYNC_FORCED_SYNC_TIMER_DELAY_IN_MINS * 60 * 1000);/*milliseconds*/
    uint32_t rand_periodic_cloud_sync_delay = 0;

    EPGE_ENTRY_DBG(("StartRandomForcedSyncTimer"));
    if (API_TIMER_ID_INVALID != f_cloudsync_timer_id)
    {
        EPGE_ERROR_DBG(("timer already running, id [0x%x]",f_cloudsync_timer_id));
    }
    else if(0 > delay)
    {
        EPGE_ERROR_DBG(("Invalid delay [%d], not starting timer.",delay));
    }
    else
    {
        /*adding a few random seconds [0 to CLIENT_ID_DEFAULT_CLOUD_SYNC_DELAY_FAVORITE]*/
        ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_PERIODIC_CLOUD_SYNC_DELAY_FAVORITE, &rand_periodic_cloud_sync_delay);
        delay += rand_periodic_cloud_sync_delay;
        TIMERUTIL_StartTimer(&f_cloudsync_timer_id, delay,RandomRetryTimerExpiryCallback,NULL);
        EPGE_DBG(("delay [%d]milliseconds, f_cloudsync_timer_id [0x%x]",delay,f_cloudsync_timer_id));
    }
}

static void StopRandomForcedSyncTimer(void)
{
    EPGE_ENTRY_DBG(("StopRandomForcedSyncTimer"));
    if (API_TIMER_ID_INVALID != f_cloudsync_timer_id)
    {
        EPGE_ERROR_DBG(("stopping timer [0x%x]",f_cloudsync_timer_id));
        TIMERUTIL_StopTimer(f_cloudsync_timer_id);
        f_cloudsync_timer_id = API_TIMER_ID_INVALID;
    }
}

static void SetRandomCloudSyncNeed(BOOLEAN flag)
{
    f_is_random_delay_needed = flag;
}

static BOOLEAN GetRandomCloudSyncNeed(void)
{
    return f_is_random_delay_needed;
}

static STATUS RandomCloudSyncTimerElapsed(TAG param)
{
    OPERATING_MODES current_mode = NORMAL_MODE;
    STATUS          api_standby_status = NOT_OK;
    BOOLEAN         is_force_sync = (BOOLEAN)param;

    EPGE_ENTRY_DBG(("RandomCloudSyncTimerElapsed"));
    /*callback is one time only, need to start timer again when ever sync is needed*/
    f_favorite_cloudsync_timer_id = API_TIMER_ID_INVALID;
    if(!VWS_NWM_IsConnected(FALSE))
    {
        EPGE_ERROR_DBG(("RandomCloudSyncTimerElapsedBox :: in TLC mode, not taking any action."));
    }
    else if(OK != (api_standby_status = APIGetSTBOperatingMode(&current_mode))
            && NORMAL_MODE != current_mode)
    {
        EPGE_ERROR_DBG(("RandomCloudSyncTimerElapsed :: APIGetStandby status [%d], mode [%d]",api_standby_status, current_mode));
    }
    else
    {
        if(is_force_sync)
        {
            EPGE_DBG(("PerformForcedSync :: E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK"));
            PerformForcedSync(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);
        }
        else
        {
            EPGE_DBG(("CheckAndPerformSync :: E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK"));
            CheckAndPerformSync(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK);
        }
    }
    SetRandomCloudSyncNeed(FALSE);
    return OK;
}

static void StartRandomFavoriteCloudSyncTimer(TAG is_force_sync)
{
    uint32_t delay = 0;/*milliseconds*/

    EPGE_ENTRY_DBG(("StartRandomCloudSyncTimer"));
    ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_DEFAULT_CLOUD_SYNC_DELAY_FAVORITE,&delay);
    if (API_TIMER_ID_INVALID != f_favorite_cloudsync_timer_id)
    {
        EPGE_ERROR_DBG(("StartRandomCloudSyncTimer :: timer already running, id [0x%x]", f_favorite_cloudsync_timer_id));
    }
    else if(0 > delay)
    {
        EPGE_ERROR_DBG(("StartRandomCloudSyncTimer :: Invalid delay [%d], not starting timer.",delay));
    }
    else
    {
        /*adding a few random seconds [0 to CLIENT_ID_PERIODIC_CLOUD_SYNC_DELAY_FAVORITE]*/
        TIMERUTIL_StartTimer(&f_favorite_cloudsync_timer_id, delay, RandomCloudSyncTimerElapsed, (TAG)is_force_sync);
        EPGE_DBG(("TIMERUTIL_StartTimer will ellapse in :: delay [%d]milliseconds, f_cloudsync_timer_id [0x%x]",delay,f_favorite_cloudsync_timer_id));
    }
}
