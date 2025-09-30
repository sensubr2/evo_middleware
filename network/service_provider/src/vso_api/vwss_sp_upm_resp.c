/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    : SP UPM
*  File Name           : vwss_sp_upm_resp.c
*  Author              : Vamsi Korada
*  Originated          : 16-NOV-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW

*
******************************************************************************/

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"

#include "client_cfg.h"

/*Intermodule includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "istorage.h"
#include "dvbsim.h"
#include "system.h"
#include "favourites.h"
#include "parental.h"
#include "videoguard.h"
#include "housekeeping.h"
#include "simonitoring.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "onsim.h"
#include "clientdef.h"
#include "streamstate.h"
#include "sqlite3.h"

#include "x37_setup.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig.h"

/* EMD Database Includes */
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_mem.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include"vwss_sp_upm.h"
#include"vwss_api_types.h"
#include "vws_context.h"
#include "vwss_sp_util.h"

/* DataProvider Includes*/
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dbsadapter.h"
#include "dpp_service_api.h"

/**************Local Defines*****************/
#define ISO639_BUFFER_LENGTH    3
#define MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE     (10)

#define VWS_DEFAULT_PATHNAME ("vws.cfg")
typedef enum _UPM_CARD_PIN_
{
    UPM_CARD_PIN_INVALID = 0,

    UPM_PURCHASE_PUCHASE_PIN,
    UPM_PURCHASE_PARENTAL_RATING_PIN,

    UPM_CARD_PIN_LAST
} UPM_CARD_PIN;

/***********************************************/

static SYSTEM_STATUS ProcessSubtitlePresentFlag(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *params, void *data);

static SYSTEM_STATUS ProcessJumpOffsetDur(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *params, void *data);

static SYSTEM_STATUS SetDefaultStartChannel (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetLastChannelTuned (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS GetLastViewedChannel (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDefaultStartChannel (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetAudioLanguage (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetUiLanguage (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetParentalRatingThreshold (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetEnabledServices (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetHouseholdStatus (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDeviceQuota (JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);

static SYSTEM_STATUS GetAdditionalProperties (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDeviceId (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetUserProfileId (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetHouseholdId (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetTenant(JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDeviceType (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetFavoriteChannelsUrl (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDeviceCategory (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDrmDeviceId (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetCreationDate (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetLastUpdateDate (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS SetParentalRatingThreshold (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetUiLanguage (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS ProcessSubtitleLang(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params, void *data);

static SYSTEM_STATUS ProcessNickname(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params, void *data);

static SYSTEM_STATUS ProcessHOHSubtitleFlag(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params, void *data);

static SYSTEM_STATUS SetAudioLanguage (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetHouseHoldOnePref (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetDevOnepref (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetLockedChannels (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetAutomaticStandbyMode (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetDiskSpaceManagementMode (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetStartGuardTime (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetEndGuardTime (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetFriendlyName (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS ProcessBannerDispTimeout(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *params, void *data);

static SYSTEM_STATUS ProcessReminderNotificationTime(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *params, void *data);

SYSTEM_STATUS SP_JSON_UPM_Get_UserProfile_Preferences(JSON_RESPONSE_CB *json_resp,
                                                      UPM_PARAMS *params);

static SYSTEM_STATUS GetDevicePrefOne (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDevicePrefAll (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetHouseHoldPrefOne (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetHouseHoldPrefAll (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetAutomaticStandbyMode (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetDiskSpaceManagementMode (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetStartGuardTime (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetEndGuardTime (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS GetFriendlyName (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);


/********* device preferences **********/
static SYSTEM_STATUS GetStbPin (JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *params);

static SYSTEM_STATUS SetStbPin (UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS GetFtiSetupDone (JSON_RESPONSE_CB *json_resp,
                                           UPM_PARAMS *params);

static SYSTEM_STATUS SetFtiSetupDone (UPM_PUT_PAYLOAD *json_put_payload,
                                      UPM_PARAMS *path_params);

static SYSTEM_STATUS SetAdultPin(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS GetAdultPin(JSON_RESPONSE_CB *json_resp,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetParentalRatingPin(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetPurchasePin(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

static SYSTEM_STATUS SetCardPin(UBYTE *password);

static SYSTEM_STATUS UpdateFavouritesIntoDB (NVRAM_FAVORITE_CHANNEL *fav_list);

static SYSTEM_STATUS UpdateBlockedIntoDB (NVRAM_BLOCKED_CHANNEL *block_list);

static  SYSTEM_STATUS SetBlockedServiceList (USHORT *channel_list,
                                             USHORT size);

static SYSTEM_STATUS SetFavouriteServiceList (const FAV_SERVICE *fav_service_array,
                                              USHORT array_size);

static SYSTEM_STATUS GetTime (struct tm *ansi_time,UBYTE *local_time);

static void RecollectScheduleInfo (ISO639 box_language);

static STATUS DisableAllBATEITScheduleInfo(void);

static SYSTEM_STATUS PrepareJSONNickName (JSON_RESPONSE_CB *json_resp,
                                          UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONSubtitleFlag (JSON_RESPONSE_CB *json_resp,
                                              UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONSubtitleLang (JSON_RESPONSE_CB *json_resp,
                                              UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONSubtitlePresentationFlag (JSON_RESPONSE_CB *json_resp,
                                                          UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONBannerTimeout (JSON_RESPONSE_CB *json_resp,
                                               UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONReminderNotificationTime (JSON_RESPONSE_CB *json_resp,
                                                          UPM_PARAMS *params, void *data);

static SYSTEM_STATUS PrepareJSONJumpOffsetDuration (JSON_RESPONSE_CB *json_resp,
                                                    UPM_PARAMS *params, void *data);
static SYSTEM_STATUS  PrepareJSONServerArray(JSON_RESPONSE_CB *json_resp, SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_SERVER_TYPE server);
static SYSTEM_STATUS  PrepareJSONServerArrayItem (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char *server_name);
static SYSTEM_STATUS GetCAParentalRatingFromIVPParentalRating(UBYTE ca_parental_rating, UBYTE *ivp_parental_rating);
static SYSTEM_STATUS GetIVPParentalRatingFromCAParentalRating(UBYTE ivp_parental_rating, UBYTE *ca_parental_rating);

/*****************************************************************************
* Function Name : SetHouseHoldOnePref
* Description   : gets the value from the JSON response and calls Specific Api's to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS SetHouseHoldOnePref(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    JSON_FIELDS  json_object[UPM_HOUSE_HOLD_SET_MAX_PREFERENCE] = {{JSON_FIELD_UI_LANGUAGE, SetUiLanguage},
                                                                   {JSON_FIELD_PARENTAL_RATING_THRESHOLD, SetParentalRatingThreshold},
                                                                   {JSON_FIELD_DEFAULT_START_CHANNEL, SetDefaultStartChannel},
                                                                   {JSON_FIELD_START_GUARD_TIME, SetStartGuardTime},
                                                                   {JSON_FIELD_END_GUARD_TIME, SetEndGuardTime},
                                                                   {JSON_FIELD_DISKSPACE_MANAGEMENT_MODE, SetDiskSpaceManagementMode},
                                                                   {UPM_LOCKEDCHANNELS, SetLockedChannels},
                                                                   {JSON_FIELD_AUTOMATIC_STANDBY_MODE, SetAutomaticStandbyMode},
                                                                   {UPM_ADULT_PIN, SetAdultPin},
                                                                   {UPM_PURCHASE_PIN, SetPurchasePin},
                                                                   {UPM_PARENTAL_RATING_PIN, SetParentalRatingPin}
                                                                };

    int json_index = 0;

    VWSS_LOG_FN_ENTRY();

    for(json_index = 0; json_index < UPM_HOUSE_HOLD_SET_MAX_PREFERENCE; json_index++)
    {
        if(!strcmp((const char *)path_params->preference_name, "lockedChannels"))
        {
            if(VWSS_API_STATUS_OK != (status = SetLockedChannels(json_put_payload, path_params)))
            {
                VWSS_LOG_ERROR(("SetLockedChannels  failed for lockedChannels"));
            }
            break;
        }
        else if(!strcmp((const char *)path_params->preference_name, (const char *)json_object[json_index].filed_name))
        {
            if(VWSS_API_STATUS_OK != (status = json_object[json_index].callbackfun(json_put_payload, path_params)))
            {
                VWSS_LOG_ERROR(("SetHouseHoldOnePref  failed"));
            }
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SP_JSON_PUT_UPM_PREFERENCES
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_Set_UPM_HousHoldPref(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(strlen((const char *)path_params->preference_name))
    {
        if(VWSS_API_STATUS_OK != (status = SetHouseHoldOnePref(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("SetHouseHoldOnePref  failed"));
        }
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Preference all not supported"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SP_JSON_PUT_UPM_UsrProfPref
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Set_UserProfile_Preferences(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USER user_item = {0};
    UPM_PROFILE_PREF prof_pref = {0};
    int json_index = 0;
    STATUS api_status = ERROR;
    JSON_FIELDS_EX  json_object[UPM_USER_PROFILE_SET_MAX_PREFERENCE] = {
                                            {JSON_FIELD_NICKNAME, ProcessNickname},
                                            {JSON_FIELD_HOH_SUBTITLE_FLAG, ProcessHOHSubtitleFlag},
                                            {JSON_FIELD_SUBTITLE_LANG, ProcessSubtitleLang},
                                            {JSON_FIELD_SUBTITLE_PRESENTATION_FLAG,ProcessSubtitlePresentFlag},
                                            {JSON_FIELD_BANNER_DISPLAY_TIMEOUT, ProcessBannerDispTimeout},
                                            {JSON_FIELD_REMINDER_NOTIFICATION_TIME, ProcessReminderNotificationTime},
                                            {JSON_FIELD_JUMP_OFFSET_DURATION, ProcessJumpOffsetDur}
                                        };


    VWSS_LOG_FN_ENTRY();

    if( (json_put_payload != NULL) && (path_params != NULL) )
    {
        user_item.prof_pref = &prof_pref;

        if(strlen((const char *)path_params->preference_name))
        {
            /*One preference at a time*/
            for(json_index = 0; json_index < UPM_USER_PROFILE_SET_MAX_PREFERENCE; json_index++)
            {
                if(!strcmp((const char *)path_params->preference_name, (const char *)json_object[json_index].field_name))
                {
                    if(VWSS_API_STATUS_OK != (status = json_object[json_index].process_josn_params_func(json_put_payload, path_params, (void *)&user_item)))
                    {
                        status = VWSS_API_STATUS_ERROR;
                        VWSS_LOG_ERROR(("process_josn_params_func    failed"));
                    }
                    break;
                }
            }
        }
        else
        {
            /*All preferences together is not supported*/
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("Preference all not supported"));
        }

        if(status == VWSS_API_STATUS_OK)
        {
            api_status = ENGAPIStorageSetUser((USHORT)atoi((const char *)path_params->user_profile_id), &user_item);
            if(api_status != OK)
            {
                VWSS_LOG_ERROR(("ENGAPIStorageSetUser failed"));
                status = VWSS_API_STATUS_ERROR;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SP_JSON_PUT_UPM_DevPref
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_Set_UPM_DevPref(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;


    VWSS_LOG_FN_ENTRY();

    if(strlen((const char *)path_params->preference_name))
    {
        if(VWSS_API_STATUS_OK != (status = SetDevOnepref(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("SP_JSON_PUT_UPM_DevOnepref  failed"));
        }

    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Preference all not supported"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



/*****************************************************************************
* Function Name : SetDevOnepref
* Description   : gets the value from the JSON response and calls specific Api's to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS SetDevOnepref(UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int json_index = 0;
    JSON_FIELDS  json_object[UPM_DEVICE_SET_MAX_PREFERENCE] = {
                                                            {"audioLanguage", SetAudioLanguage},
                                                            {"lastChannel", SetLastChannelTuned},
                                                            {"friendlyName",SetFriendlyName},
                                                            {"stbPin", SetStbPin},
                                                            {"ftiSetupDone", SetFtiSetupDone}
                                                        };

    VWSS_LOG_FN_ENTRY();

    for(json_index = 0; json_index < UPM_DEVICE_SET_MAX_PREFERENCE; json_index++)
    {
        if(!strcmp((const char *)path_params->preference_name, (const char *)json_object[json_index].filed_name))
        {
            if(VWSS_API_STATUS_OK != (status = json_object[json_index].callbackfun(json_put_payload, path_params)))
            {
                VWSS_LOG_ERROR(("SP_JSON_Set_UPM_HousHold_one_Pref  failed"));
            }
            break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetAudioLanguage
* Description   : gets the value from the JSON response and calls the regarding storage util functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS SetAudioLanguage(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    uint8_t lang_index=0;

    VWSS_LOG_FN_ENTRY();

    /*Payload length includes null termination*/
    if((!json_put_payload->payload) || (json_put_payload->payload_length > (LANG_CODE_STR_LEN+1)))
    {
        VWSS_LOG_ERROR(("Null or Error Payload for audioLanguage"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (OK != STORAGE_API_GetSystemSettings(&nvram_system_settings))
    {
        VWSS_LOG_ERROR(("STORAGE_API_GetSystemSettings Failed"));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        for(lang_index = 0; lang_index < LANG_CODE_STR_LEN; lang_index++)
        {
            nvram_system_settings.audio_language_1.lang[lang_index] = (json_put_payload->payload)[lang_index];

        }
        if (OK != APISetAudioPreferenceLanguage(PREF1_LANG, &nvram_system_settings.audio_language_1))
        {
            VWSS_LOG_ERROR(("APISetAudioPreferenceLanguage Failed "));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (OK != STORAGE_API_PutSystemSettings(&nvram_system_settings))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutSystemSettings Failed "));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SetLockedChannels
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS SetLockedChannels(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT array_index = 0;
    USHORT array_size = 0;
    UBYTE service_url[MAX_DVB_SERVICE_URL_STRING_LENGTH] = {0};
    UBYTE **service_url_list = NULL;
    USHORT *lcn_list = NULL;
    VWSS_LOG_FN_ENTRY();
    SYSTEMUTIL_JSON_Item json = NULL;
    SYSTEMUTIL_JSON_Item json_put_array_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx;

    if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return VWSS_API_STATUS_ERROR;
    }
    else if (!(json = SYSTEMUTIL_JSON_Parse((const char *)json_put_payload->payload, sysutil_ctx)))
    {
        VWS_ctxRelease();
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_put_payload, sysutil_ctx));
        return VWSS_API_STATUS_ERROR;
    }
    array_size = SYSTEMUTIL_JSON_Array_GetSize(json);
    if(array_size != 0)
    {
        service_url_list = (UBYTE **) VWS_alloc(array_size * sizeof(UBYTE *));
        if(service_url_list != NULL)
        {
            lcn_list = (USHORT *) VWS_alloc(array_size * sizeof(USHORT));
            if(lcn_list != NULL)
            {
                for(array_index = 0; array_index < array_size; array_index++)
                {
                    json_put_array_item = SYSTEMUTIL_JSON_Array_GetItem(json,array_index);
                    if (!json_put_array_item)
                    {
                        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem Failed for Locked Channel Payload"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_put_array_item, "channelId", service_url))
                    {
                        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed for channelId"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    service_url_list[array_index] = (UBYTE *) VWS_alloc(strlen((const char *)service_url) + 1);
                    if(service_url_list[array_index] != NULL)
                    {
                        strcpy((char *)service_url_list[array_index], (const char *)service_url);
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Memory allocation failed for service url!!! length requested [%d]", strlen((const char *)service_url) + 1));
                        status = VWSS_API_STATUS_ERROR;
                        break;
                    }
                    VWSS_LOG_INFO(("SetLockedChannels array_size = %d service_url_list[%d] = %s",array_size, array_index, service_url_list[array_index]));
                }
                if((status == VWSS_API_STATUS_OK) && (DP_API_STATUS_OK == DPPService_API_GetLCNListFromServiceTripletStringList(service_url_list, array_size, lcn_list)) )
                {
                    if (VWSS_API_STATUS_OK != SetBlockedServiceList(lcn_list, array_size))
                    {
                        VWSS_LOG_ERROR(("SetBlockedServiceList Failed "));
                        status = VWSS_API_STATUS_ERROR;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("DPPService_API_GetLCNListFromServiceTripletStringList Failed "));
                    status = VWSS_API_STATUS_ERROR;
                }
                for(array_index = 0; array_index < array_size; array_index++)
                {
                    VWS_free(service_url_list[array_index]);
                    service_url_list[array_index] = NULL;
                }
                VWS_free(lcn_list);
                lcn_list = NULL;
            }
            else
            {
                VWSS_LOG_ERROR(("VWS_alloc failed for lcn_list!! size[%d]", (array_size * sizeof(USHORT)) ));
                status = VWSS_API_STATUS_ERROR;
            }
            VWS_free(service_url_list);
            service_url_list = NULL;
        }
        else
        {
            VWSS_LOG_ERROR(("VWS_alloc failed for service_url_list!! size[%d]", (array_size * sizeof(UBYTE *)) ));
            status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        /*This is to handle array_size 0 so lcn_list can be null. This should clear locked channel list*/
        status = SetBlockedServiceList(lcn_list, array_size);
    }

    if (json != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json);
        json = NULL;
    }
    VWS_ctxRelease();

    VWSS_LOG_FN_EXIT(status);
    return status;
}
/*****************************************************************************
* Function Name : SP_JSON_UPM_Set_Favorites
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Set_Favorites(SYSTEMUTIL_JSON_Item json_put_payload, UPM_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint16_t sequence_Number = 0;
    uint16_t array_size = 0;
    uint16_t array_index = 0;
    FAV_SERVICE *fav_list;

    VWSS_LOG_FN_ENTRY();

    if((array_size = SYSTEMUTIL_JSON_Array_GetSize(json_put_payload)) > 0)
    {
        fav_list = (FAV_SERVICE *) VWS_alloc(array_size * sizeof(FAV_SERVICE));

        if(NULL != fav_list)
        {
            for(array_index = 0; array_index < array_size; array_index++)
            {
                SYSTEMUTIL_JSON_Item json_put_array_payload = SYSTEMUTIL_JSON_Array_GetItem(json_put_payload,array_index);
                if(json_put_array_payload)
                {
                    if(sscanf((const char *)path_params->user_profile_id, "%c", &(fav_list + array_index)->userID) != 1)
                    {
                        VWSS_LOG_FATAL(("userProfileId is NOTVALID"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_put_array_payload, "sequenceNumber", &sequence_Number))
                    {
                        VWSS_LOG_ERROR(("GetJSONValue Failed for sequenceNumber"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else if(sequence_Number > array_size)
                    {
                        VWSS_LOG_ERROR(("INVALID sequenceNumber"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    /*logicalChannelNumber will be stored according to the sequence number in JSON format */
                    else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_put_array_payload, "logicalChannelNumber", &(fav_list + sequence_Number)->chanNum))
                    {
                        VWSS_LOG_ERROR(("GetJSONValue Failed for logicalChannelNumber"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else if(status != VWSS_API_STATUS_OK)
                    {
                        break;
                    }
                }

            }
            if( (status == VWSS_API_STATUS_OK) && (SetFavouriteServiceList(fav_list, array_size) != VWSS_API_STATUS_OK))
            {
                status = VWSS_API_STATUS_ERROR;
            }
            VWS_free(fav_list);
        }
    }
    else
    {
        VWSS_LOG_ERROR(("JSON Array Size is Zero"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_INFO(("EXIT SP_JSON_UPM_Set_Favorites status =%d",status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SP_JSON_UPM_Set_WishLists
* Description   : Store whish lists into NVRAM
* Parameters    : payload, ctx
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Set_WishLists(uint8_t *payload, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    uint16_t array_size = 0;
    uint16_t array_index = 0;
    NVRAM_WISH_LIST_EX_ITEM *put_wish_lists = NULL;
    SYSTEMUTIL_JSON_Item json;
    SYSTEMUTIL_JSON_Item json_array_item;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("SP_JSON_UPM_Set_WishLists"));

    if (!payload)
    {
        VWSS_LOG_ERROR(("Invalid parameters"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (!(json = SYSTEMUTIL_JSON_Parse((const char *)payload, ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", payload, ctx));
        return VWSS_API_STATUS_ERROR;
    }

    array_size = SYSTEMUTIL_JSON_Array_GetSize(json);
    VWSS_LOG_INFO(("SP_JSON_UPM_Set_WishLists:array_size[%d]", array_size));

    if (EPGE_NV_MAX_WISH_LIST_EX_ITEMS < array_size)
    {
        if (json != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(json);
            json = NULL;
        }

        VWSS_LOG_ERROR(("SP_JSON_UPM_Set_WishLists: Lists Exceeds EPGE_NV_MAX_WISH_LIST_EX_ITEMS"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    put_wish_lists = (NVRAM_WISH_LIST_EX_ITEM *)VWS_alloc(EPGE_NV_MAX_WISH_LIST_EX_ITEMS
        * sizeof(NVRAM_WISH_LIST_EX_ITEM));
    if (!put_wish_lists)
    {
        if (json != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(json);
            json = NULL;
        }

        VWSS_LOG_ERROR(("SP_JSON_UPM_Set_WishLists: VWS_alloc Failed for size[%d]",
            EPGE_NV_MAX_WISH_LIST_EX_ITEMS*sizeof(NVRAM_WISH_LIST_EX_ITEM)));
        return VWSS_API_STATUS_ERROR;
    }

    for (array_index = 0; array_index < EPGE_NV_MAX_WISH_LIST_EX_ITEMS; array_index++)
    {
        if (array_index < array_size)
        {
            put_wish_lists[array_index].wishlist_type = UPM_WISHLIST_TYPE_FILTER_STR;
            json_array_item = SYSTEMUTIL_JSON_Array_GetItem(json,array_index);

            if (json_array_item)
            {
                strcpy((char *)put_wish_lists[array_index].wishlist_data,
                    (const char *)SYSTEMUTIL_JSON_PrintUnformatted(json_array_item, ctx));

                VWSS_LOG_INFO(("SP_JSON_UPM_Set_WishLists:[%d]wishlist_type[%d]data[%s]",
                    array_index, put_wish_lists[array_index].wishlist_type,
                    put_wish_lists[array_index].wishlist_data));
            }
        }
        else
        {
            put_wish_lists[array_index].wishlist_type = UPM_WISHLIST_TYPE_INVALID;
            VWSS_LOG_INFO(("SP_JSON_UPM_Set_WishLists:[%d] wishlist_type[%d]", array_index,
                put_wish_lists[array_index].wishlist_type));
        }
    }

    if (OK != STORAGE_API_PutWishListEx(put_wish_lists))
    {
        VWSS_LOG_ERROR(("SP_JSON_UPM_Set_WishLists: Failed to store into NVRAM status[%d]", status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (put_wish_lists)
    {
        VWSS_LOG_INFO(("Free put_wish_lists"));
        VWS_free(put_wish_lists);
        put_wish_lists = NULL;
    }

    if (json != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(json);
        json = NULL;
    }

    VWSS_LOG_INFO(("EXIT SP_JSON_UPM_Set_WishLists status=%d",status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_HOHSubtitle_Flag
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS ProcessHOHSubtitleFlag(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;
    uint32_t hoh_flag = 0;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for HOHSubtitleFlag"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (!(strncmp ((const char *)json_put_payload->payload, "true", (size_t)(json_put_payload->payload_length))))
        {
            hoh_flag = true;
        }
        else if (!(strncmp ((const char *)json_put_payload->payload, "false", (size_t)(json_put_payload->payload_length))))
        {
            hoh_flag = false;
        }
        else
        {
            VWSS_LOG_ERROR(("HOHSubtitleFlag paylod error:%s ", json_put_payload->payload));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        if (status == VWSS_API_STATUS_OK)
        {
            user_item->commit_mask |= COMMIT_HOH_SUBTITLE_FLAG_MASK;
            user_item->prof_pref->hoh_subtitle_flag = (UBYTE)hoh_flag;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : GetUiLanguage
 *****************************************************************************/
 /*!
 *  \brief          An interface to get UiLanguage from MW
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

static SYSTEM_STATUS GetUiLanguage(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    UBYTE ui_lang[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK  == STORAGE_API_GetGeneralSettings(&nvramData))
    {
        strncpy((char *)ui_lang, (const char *)nvramData.box_language.lang, sizeof(nvramData.box_language.lang));
        VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_UI_LANGUAGE, (const char *)ui_lang);
            json_resp->count++;
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetCustomOSDSettings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : DisableAllBATEITScheduleInfo
* Description   : Disable the EIT info for services and closes all the event dbs
* Parameters    : none
* Changes       :
* Returns       : status OK/ERROR
*****************************************************************************/
static STATUS DisableAllBATEITScheduleInfo(void)
{
    STATUS status = ERROR ;
    LOCATOR current_loc = {0};

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK( DBS_API_DisableAllEITScheduleInfo()))
    {
        VWSS_LOG_ERROR(("DBS_API_DisableAllEITScheduleInfo is failed "));
        status = ERROR;
    }
    else if (OK != (status = STREAMSTATE_GetCurrentLiveLocator(&current_loc)))
    {
        VWSS_LOG_ERROR(("STREAMSTATE_GetCurrentLiveLocator is failed "));
    }
    else if(OK != (status = APIDisableEitService(&(current_loc.loc.srv_ref), EIT_PF)))
    {
        VWSS_LOG_ERROR(("APIDisableEitService is failed "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : RecollectScheduleInfo
* Description   : Disable EIT schedule info Recollects the schedule information
* Parameters    : none
* Changes       :
* Returns       : void
*****************************************************************************/
static void RecollectScheduleInfo ( _in_ ISO639 box_language)
{
    STATUS status = ERROR;
    EIT_SOURCE source = CLIENT_GetEITSource();

    VWSS_LOG_FN_ENTRY();

    if (CLIENT_IsSingleSILanguageSupported() == FALSE)
    {
        if ((source & EIT_SOURCE_BAT) == EIT_SOURCE_BAT)
        {
            status = DisableAllBATEITScheduleInfo();
            VWSS_LOG_INFO((" RecollectScheduleInfo [DisableAllBATEITScheduleInfo status =%d]",status));

            status = APISetSiLang(box_language);
            VWSS_LOG_INFO(("RecollectScheduleInfo [APISetSiLang status =%d]",status));

            if (OK == (status = APICommenceScheduleOrder()))
            {
                DBS_API_EnableAllEITScheduleInfo();
                APIFinishScheduleOrder();
            }
        }
    }

    status = APISetOSDLanguage(&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APISetOSDLanguage status =%d]",status));

    status = APPMGRSetISO639Language(&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APPMGRSetISO639Language status =%d]",status));

    /* Below API has to be seperated out from here once the
        VSO API available for setting up the CA language*/
    status = APICaLanguageSetCurrent((CA_ISO639*)&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APICaLanguageSetCurrent status =%d]",status));
}

/*****************************************************************************
* Function Name : SetUiLanguage
* Description   : gets the value from the JSON response and calls the regarding storage util functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS SetUiLanguage(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
    UBYTE lang[LANG_CODE_STR_LEN+1] = {0};
    uint8_t lang_index=0;

    VWSS_LOG_FN_ENTRY();

    /*Payload length includes null termination*/
    if((!json_put_payload->payload) || (json_put_payload->payload_length > (LANG_CODE_STR_LEN+1)))
    {
        VWSS_LOG_ERROR(("NULL or error payload for uiLanguage"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        strncpy ((char *)lang,
                (const char *)(json_put_payload->payload),
                (size_t)LANG_CODE_STR_LEN);

        if (OK == STORAGE_API_GetGeneralSettings(&gen_settings))
        {
            for(lang_index = 0; lang_index < strlen((const char *)lang); lang_index++)
            {
                    gen_settings.box_language.lang[lang_index] = lang[lang_index];
            }

            RecollectScheduleInfo(gen_settings.box_language);

            if (OK != STORAGE_API_PutGeneralSettings(&gen_settings))
            {
                VWSS_LOG_ERROR(("STORAGE_API_PutGeneralSettings Failed for uiLanguage"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("STORAGE_API_GetGeneralSettings Failed for uiLanguage"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_NickName
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONNickName(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();


    user_item = (USER *)data;
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_NICKNAME, (const char *)user_item->userName);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_SubtitleFlag
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONSubtitleFlag(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    VWS_Format_Bool_Property_To_JSON(json_resp->json_response, JSON_FIELD_HOH_SUBTITLE_FLAG, (bool)user_item->prof_pref->hoh_subtitle_flag);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_SubtitleLang
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONSubtitleLang(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    UBYTE sub_lang[ISO639_BUFFER_LENGTH + 1] = {0};
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    sub_lang[0] = user_item->prof_pref->subtitle_lang.lang[0];
    sub_lang[1] = user_item->prof_pref->subtitle_lang.lang[1];
    sub_lang[2] = user_item->prof_pref->subtitle_lang.lang[2];
    sub_lang[3] = '\0';

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_SUBTITLE_LANG, (const char *)sub_lang);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_Subtitle_PresentationFlag
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONSubtitlePresentationFlag(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    VWS_Format_Bool_Property_To_JSON(json_resp->json_response, JSON_FIELD_SUBTITLE_PRESENTATION_FLAG, (bool)user_item->prof_pref->subtitle_display_flag);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_Banner_Timeout
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONBannerTimeout(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_BANNER_DISPLAY_TIMEOUT, (uint32_t)user_item->prof_pref->banner_display_Timeout);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_Reminder_NotificationTime
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONReminderNotificationTime(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_REMINDER_NOTIFICATION_TIME, (uint32_t)user_item->prof_pref->reminder_notification_time);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/*****************************************************************************
* Function Name : SP_UPM_Prepare_JSON_Jump_Offset_Duration
* Description   : gets the value from the USER structure and prepares JSON string.
* Parameters    : json_resp, params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS PrepareJSONJumpOffsetDuration(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data)
{
    USER *user_item = NULL;

    VWSS_LOG_FN_ENTRY();

    user_item = (USER *)data;
    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_JUMP_OFFSET_DURATION, (uint32_t)user_item->prof_pref->trick_mode_jump_time);
    json_resp->count++;

    return VWSS_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Get_UserProfile_Preferences
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list UserProfile_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Get_UserProfile_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USER user_item = {0};
    UPM_PROFILE_PREF prof_pref = {0};
    int upm_index = 0;
    STATUS api_status = ERROR;
    bool preferences_found = false;
    UPM_PROPERTY_EX  user_preferences[UPM_USER_PROFILE_MAX_PREFERENCE] = {
                                            {JSON_FIELD_NICKNAME, PrepareJSONNickName},
                                            {JSON_FIELD_HOH_SUBTITLE_FLAG, PrepareJSONSubtitleFlag},
                                            {JSON_FIELD_SUBTITLE_LANG, PrepareJSONSubtitleLang},
                                            {JSON_FIELD_SUBTITLE_PRESENTATION_FLAG, PrepareJSONSubtitlePresentationFlag},
                                            {JSON_FIELD_BANNER_DISPLAY_TIMEOUT, PrepareJSONBannerTimeout},
                                            {JSON_FIELD_REMINDER_NOTIFICATION_TIME, PrepareJSONReminderNotificationTime},
                                            {JSON_FIELD_JUMP_OFFSET_DURATION, PrepareJSONJumpOffsetDuration}
                                        };

    VWSS_LOG_FN_ENTRY();

    if(json_resp != NULL && params != NULL)
    {
        user_item.prof_pref = &prof_pref;
        api_status = ENGAPIStorageGetUser((USHORT)atoi((const char *)params->user_profile_id), &user_item);
        if(api_status == OK)
        {
            if(strlen((const char *)params->preference_name))
            {
                /* Only one prefrence */
                for(upm_index = 0; upm_index < UPM_USER_PROFILE_MAX_PREFERENCE; upm_index++)
                {
                    if(strcmp((const char *)params->preference_name, (const char *)user_preferences[upm_index].property_name) == 0)
                    {
                        status = user_preferences[upm_index].prepare_json_response_func(json_resp, params, (void *)&user_item);
                        if(status != VWSS_API_STATUS_OK)
                        {
                            VWSS_LOG_ERROR((" prepare_json_response_func failed for upm_index  - %d", upm_index));
                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                        break;
                    }
                }
            }
            else
            {
                /* All preferences together */
                for(upm_index = 0; upm_index < UPM_USER_PROFILE_MAX_PREFERENCE ; upm_index++)
                {
                    if(VWSS_API_STATUS_OK == user_preferences[upm_index].prepare_json_response_func(json_resp, params, (void *)&user_item))
                    {
                        preferences_found = true;
                    }
                }

                if (true == preferences_found)
                {
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR((" ENGAPIStorageGetUser Failed !!!! "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Get_Device_Preferences
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list Device_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Get_Device_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if(strlen((const char *)params->preference_name))
    {
        if(VWSS_API_STATUS_OK != (status = GetDevicePrefOne(json_resp, params)))
        {
            VWSS_LOG_ERROR(("GetDevicePrefOne  failed"));
        }
    }
    else
    {
        if(VWSS_API_STATUS_OK != (status = GetDevicePrefAll(json_resp, params)))
        {
            VWSS_LOG_ERROR(("GetDevicePrefAll  failed"));
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDevicePrefOne
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list of all Device_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

static SYSTEM_STATUS GetDevicePrefOne(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;
    UPM_PROPERTY  device_preferences[UPM_DEVICE_MAX_PREFERENCE] = {
                                                                    {"audioLanguage", GetAudioLanguage},
                                                                    {"lastChannel", GetLastViewedChannel},
                                                                    {"friendlyName", GetFriendlyName},
                                                                    {"stbPin", GetStbPin},
                                                                    {"ftiSetupDone", GetFtiSetupDone}
                                                                };

    if(strlen((const char *)params->device_id) == 0)
    {
        strcpy((char *)params->device_id,"XXX");
    }
    VWSS_LOG_FN_ENTRY();

    for(upm_index = 0; upm_index < UPM_DEVICE_MAX_PREFERENCE; upm_index++)
    {
        if(strcmp((const char *)params->preference_name, (const char *)device_preferences[upm_index].property_name) == 0)
        {
            if (VWSS_API_STATUS_OK != (status = device_preferences[upm_index].callbackfun(json_resp, params)))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDevicePrefAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list of all Device_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

static SYSTEM_STATUS GetDevicePrefAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;
    bool preferences_found = false;
    UPM_PROPERTY  device_preferences[UPM_DEVICE_MAX_PREFERENCE] = {
                                                                    {"audioLanguage", GetAudioLanguage},
                                                                    {"lastChannel", GetLastViewedChannel},
                                                                    {"friendlyName",GetFriendlyName},
                                                                    {"stbPin", GetStbPin},
                                                                    {"ftiSetupDone", GetFtiSetupDone}
                                                                };

    if(strlen((const char *)params->device_id) == 0)
    {
        strcpy((char *)params->device_id,"XXX");
    }
    VWSS_LOG_FN_ENTRY();

    for(upm_index = 0; upm_index < UPM_DEVICE_MAX_PREFERENCE; upm_index++)
    {
        if (VWSS_API_STATUS_OK  == device_preferences[upm_index].callbackfun(json_resp, params))
        {
            preferences_found = true;
        }
    }

    if (true == preferences_found)
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : SP_JSON_UPM_Get_HouseHold_Preferences
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list HouseHold_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Get_HouseHold_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(strlen((const char *)params->preference_name))
    {
        if(VWSS_API_STATUS_OK != (status = GetHouseHoldPrefOne(json_resp, params)))
        {
            VWSS_LOG_ERROR(("GetHouseHoldPrefOne  failed"));
        }
    }
    else
    {
        if(VWSS_API_STATUS_OK != (status = GetHouseHoldPrefAll(json_resp, params)))
        {
            VWSS_LOG_ERROR(("GetHouseHoldPrefAll  failed"));
        }

    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetHouseHoldPrefOne
 *****************************************************************************/
 /*!
 *  \brief          An interface to get one HouseHold_Preference
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

static SYSTEM_STATUS GetHouseHoldPrefOne(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    int upm_index = 0;
    UPM_PROPERTY  household_preferences[UPM_HOUSE_HOLD_MAX_PREFERENCE] = {
                                            {JSON_FIELD_UI_LANGUAGE, GetUiLanguage},
                                            {JSON_FIELD_PARENTAL_RATING_THRESHOLD, GetParentalRatingThreshold},
                                            {JSON_FIELD_DEFAULT_START_CHANNEL, GetDefaultStartChannel},
                                            {JSON_FIELD_START_GUARD_TIME, GetStartGuardTime},
                                            {JSON_FIELD_END_GUARD_TIME, GetEndGuardTime},
                                            {JSON_FIELD_DISKSPACE_MANAGEMENT_MODE, GetDiskSpaceManagementMode},
                                            {JSON_FIELD_AUTOMATIC_STANDBY_MODE, GetAutomaticStandbyMode},
                                            {UPM_ADULT_PIN, GetAdultPin}
                                        };

    VWSS_LOG_FN_ENTRY();
    for(upm_index = 0; upm_index < UPM_HOUSE_HOLD_MAX_PREFERENCE; upm_index++)
    {
        if(strcmp((const char *)params->preference_name, (const char *)household_preferences[upm_index].property_name) == 0)
        {
            if (VWSS_API_STATUS_OK != (status = household_preferences[upm_index].callbackfun(json_resp, params)))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
             break;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetHouseHoldPrefAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get list of all HouseHold_Preferences
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS GetHouseHoldPrefAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;
    bool preferences_found = false;

    UPM_PROPERTY  household_preferences[UPM_HOUSE_HOLD_MAX_PREFERENCE] = {
                                            {JSON_FIELD_UI_LANGUAGE, GetUiLanguage},
                                            {JSON_FIELD_PARENTAL_RATING_THRESHOLD, GetParentalRatingThreshold},
                                            {JSON_FIELD_DEFAULT_START_CHANNEL, GetDefaultStartChannel},
                                            {JSON_FIELD_START_GUARD_TIME, GetStartGuardTime},
                                            {JSON_FIELD_END_GUARD_TIME, GetEndGuardTime},
                                            {JSON_FIELD_DISKSPACE_MANAGEMENT_MODE, GetDiskSpaceManagementMode},
                                            {JSON_FIELD_AUTOMATIC_STANDBY_MODE, GetAutomaticStandbyMode},
                                            {UPM_ADULT_PIN, GetAdultPin}
                                        };
    VWSS_LOG_FN_ENTRY();

    for(upm_index = 0; upm_index < UPM_HOUSE_HOLD_MAX_PREFERENCE; upm_index++)
    {
        if(VWSS_API_STATUS_OK == household_preferences[upm_index].callbackfun(json_resp, params))
        {
            preferences_found = true;
        }
    }

    if (true == preferences_found)
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : GetAudioLanguage
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Audio language from MW
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

static SYSTEM_STATUS GetAudioLanguage(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_SYSTEM_SETTINGS nvram_system_settings = {0};
    UBYTE audio_lang[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetSystemSettings(&nvram_system_settings))
    {
        VWSS_LOG_INFO((" IN STORAGE_API_GetSystemSettings nvram_system_settings.audio_language_1.lang[%c%c%c]",
                                                nvram_system_settings.audio_language_1.lang[0],
                                                nvram_system_settings.audio_language_1.lang[1],
                                                nvram_system_settings.audio_language_1.lang[2]));
        strncpy((char *)audio_lang, (const char *)nvram_system_settings.audio_language_1.lang, sizeof(nvram_system_settings.audio_language_1.lang));
        VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_AUDIO_LANGUAGE, (const char *)audio_lang);
        json_resp->count++;
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetSystemSettings  for AudioLanguage"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_Banner_Disp_Timeout
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/


static SYSTEM_STATUS ProcessBannerDispTimeout(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for BannerDispTimeout"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        user_item->commit_mask |= COMMIT_BANNER_DISPLAY_TIMEOUT_MASK;
        user_item->prof_pref->banner_display_Timeout= (USHORT)atoi((const char *)json_put_payload->payload);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_Reminder_Notification_Time
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/


static SYSTEM_STATUS ProcessReminderNotificationTime(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for reminder_notification_time"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        user_item->commit_mask |= COMMIT_REMINDER_NOTIFICATION_TIME_MASK;
        user_item->prof_pref->reminder_notification_time = (USHORT)atoi((const char *)json_put_payload->payload);

    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_Jump_Offset_Dur
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/


static SYSTEM_STATUS ProcessJumpOffsetDur(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for JumpOffsetDur"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        user_item->commit_mask |= COMMIT_TRICKMODE_JUMP_DURATION_MASK;
        user_item->prof_pref->trick_mode_jump_time = (USHORT)atoi((const char *)json_put_payload->payload);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetParentalRatingThreshold
 *****************************************************************************/
 /*!
 *  \brief          An interface to get ParentalRatingThreshold from core
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
 static SYSTEM_STATUS GetParentalRatingThreshold(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    UBYTE           ca_parental_rating = 0;
    UBYTE           ivp_parental_rating = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK != STORAGE_GetParentalRating (CA_SUPER_USER_ID, (UBYTE*)&ca_parental_rating))
    {
        VWSS_LOG_ERROR(("STORAGE_GetParentalRating Failed "));
    }
    else if (VWS_STATUS_OK != GetCAParentalRatingFromIVPParentalRating(ca_parental_rating, &ivp_parental_rating))
    {
        VWSS_LOG_ERROR(("GetCAParentalRatingFromIVPParentalRating Failed "));
    }
    else if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON
        (json_resp->json_response, JSON_FIELD_PARENTAL_RATING_THRESHOLD, ivp_parental_rating))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON for PARENTAL RATING Failed "));
    }
    else
    {
        json_resp->count++;
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("GetParentalRatingThreshold: ca_parental_rating: %d ivp_parental_rating: %d",
            ca_parental_rating, ivp_parental_rating));

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SetParentalRatingThreshold
* Description   : gets the value from the JSON response and calls the regarding storage util functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS SetParentalRatingThreshold(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    UBYTE           ca_parental_rating = 0;

    VWSS_LOG_FN_ENTRY();

    /*Make sure the APICaUserVerfifyPassword() API called in the usecase for
      successful update of Parental rating threshold value update in card*/
    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for parentalRatingThreshold"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (VWS_STATUS_OK != GetIVPParentalRatingFromCAParentalRating((UBYTE)atoi((const char *)json_put_payload->payload), &ca_parental_rating))
    {
        VWSS_LOG_ERROR(("GetIVPParentalRatingFromCAParentalRating Failed "));
    }
    else if (OK != STORAGE_SetParentalRating(CA_SUPER_USER_ID, ca_parental_rating))
    {
        VWSS_LOG_ERROR(("STORAGE_SetParentalRating Failed "));
    }
    else if (OK != VIDEOGUARD_HandleParentalRatingChange(ca_parental_rating))
    {
        /*No error retrurned if the parental handling failed*/
        VWSS_LOG_ERROR(("VIDEOGUARD_HandleParentalRatingChange Failed "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("SetParentalRatingThreshold: ca_parental_rating: %d ivp_parental_rating: %d",
                ca_parental_rating, (UBYTE)atoi((const char *)json_put_payload->payload)));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_Nickname
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS ProcessNickname(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for nickname"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        strcpy_s((char *)(user_item->userName), (rsize_t)EPGE_NV_MAX_USER_NAME,
            (const char*)(json_put_payload->payload));
        user_item->userName[EPGE_NV_MAX_USER_NAME-1] = '\0';
        user_item->commit_mask |= COMMIT_USER_DATA_MASK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SP_JSON_UPM_Process_Subtitle_Lang
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS ProcessSubtitleLang(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;

    VWSS_LOG_FN_ENTRY();

    /*Payload length includes null termination*/
    if((!json_put_payload->payload) || (json_put_payload->payload_length > (LANG_CODE_STR_LEN+1)))
    {
        VWSS_LOG_ERROR(("Null or error Payload for SubtitleLang"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        user_item->commit_mask |= COMMIT_SUBTITLE_LANGUAGE_MASK;
        memcpy_s((void*)(user_item->prof_pref->subtitle_lang.lang), (rsize_t)LANG_CODE_STR_LEN,
            (const void *)(json_put_payload->payload), (rsize_t)LANG_CODE_STR_LEN);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*ALL JSON Response*/
/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_HouseHoldAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get HouseHold_JSON_Schema
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/


SYSTEM_STATUS SP_JSON_UPM_Execute_HouseHoldAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;
    bool hh_properties_set = false;
    UPM_PROPERTY House_Hold[MAX_HOUSE_HOLD_PROPERTIES] = {
                                        {"householdId", GetHouseholdId},
                                        {"tenant", GetTenant},
                                        {"creationDate", GetCreationDate},
                                        {"lastUpdateDate", GetLastUpdateDate},
                                        {"locale", SP_JSON_UPM_Execute_Locale},
                                        {"enabledServices",GetEnabledServices},
                                        {"householdStatus", GetHouseholdStatus},
                                        {"deviceQuota", GetDeviceQuota},
                                        {"preferences", SP_JSON_UPM_Get_HouseHold_Preferences}};

    VWSS_LOG_FN_ENTRY();

    for(upm_index = 0; upm_index < MAX_HOUSE_HOLD_PROPERTIES; upm_index++)
    {
        if(!strcmp((const char *)House_Hold[upm_index].property_name, "preferences") ||
            !strcmp((const char *)House_Hold[upm_index].property_name, "locale") ||
            !strcmp((const char *)House_Hold[upm_index].property_name, "deviceQuota"))
        {
            VWS_JSON_AddItem(json_resp->json_response, House_Hold[upm_index].property_name);
            VWS_JSON_StartObject(json_resp->json_response);
            status = House_Hold[upm_index].callbackfun(json_resp, params);

            VWS_JSON_EndObject(json_resp->json_response);
        }
        else if(!strcmp((const char *)House_Hold[upm_index].property_name, "enabledServices"))
        {
            VWS_JSON_AddItem(json_resp->json_response, House_Hold[upm_index].property_name);

            VWS_JSON_StartArray(json_resp->json_response);
            status = House_Hold[upm_index].callbackfun(json_resp, params);

            VWS_JSON_EndArray(json_resp->json_response);
        }
        else
        {
            status = House_Hold[upm_index].callbackfun(json_resp, params);
        }
        if(VWSS_API_STATUS_OK == status)
        {
            hh_properties_set = true;
        }

    }

    if (true == hh_properties_set)
    {
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_UserProfAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get User_Profile_JSON_Schema
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Execute_UserProfAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;

    UPM_PROPERTY User_Profile[MAX_USER_PROFILE_PROPERTIES] = {
                                        {"userProfileId", GetUserProfileId},
                                        {"creationDate", GetCreationDate},
                                        {"lastUpdateDate", GetLastUpdateDate},
                                        {"favoriteChannelsUrl", GetFavoriteChannelsUrl},
                                        {"preferences", SP_JSON_UPM_Get_UserProfile_Preferences}};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO((" SP_JSON_UPM_Execute_UserProfAll"));

    for(upm_index = 0; upm_index < MAX_USER_PROFILE_PROPERTIES; upm_index++)
    {
        if(!strcmp((const char *)User_Profile[upm_index].property_name, "preferences"))
        {
            VWS_JSON_AddItem(json_resp->json_response, User_Profile[upm_index].property_name);
            VWS_JSON_StartObject(json_resp->json_response);
            status = User_Profile[upm_index].callbackfun(json_resp, params);
            VWS_JSON_EndObject(json_resp->json_response);
        }
        else
        {
            status = User_Profile[upm_index].callbackfun(json_resp, params);
            json_resp->count++;
        }
        if(status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR((" FAILED IN Execute_User_Profile_JSON_Schema"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_DeviceAll
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Device_JSON_Schema
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Execute_DeviceAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int upm_index = 0;

    UPM_PROPERTY Device[MAX_DEVICE_PROPERTIES] = {
                                    {"deviceId", GetDeviceId},
                                    {"deviceType", GetDeviceType},
                                    {"deviceCategory", GetDeviceCategory},
                                    {"creationDate", GetCreationDate},
                                    {"lastUpdateDate", GetLastUpdateDate},
                                    {"drmDeviceId", GetDrmDeviceId},
                                    {"preferences", SP_JSON_UPM_Get_Device_Preferences}};

    VWSS_LOG_FN_ENTRY();

    for(upm_index = 0; upm_index < MAX_DEVICE_PROPERTIES; upm_index++)
    {
        if(!strcmp((const char *)Device[upm_index].property_name, "preferences"))
        {
            VWS_JSON_AddItem(json_resp->json_response, Device[upm_index].property_name);
            VWS_JSON_StartObject(json_resp->json_response);
            status = Device[upm_index].callbackfun(json_resp, params);

            VWS_JSON_EndObject(json_resp->json_response);
        }
        else
        {
            status = Device[upm_index].callbackfun(json_resp, params);
        }
        if(status != VWSS_API_STATUS_OK)
        {
            VWSS_LOG_ERROR((" FAILED IN Execute_Device_JSON_Schema"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_configuration
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Upm configuration_JSON_Schema
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/



SYSTEM_STATUS SP_JSON_UPM_Execute_ConfigurationAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        SYSTEMCONFIG_HANDLE  config_handle=SYSTEMCONFIG_HANDLE_INVALID;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    IP_VERSION version=0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

        VWSS_SERVER_TYPE server_type=VWSS_SERVER_UNDEF;

    VWSS_LOG_FN_ENTRY();
    status = SYSTEMCONFIG_OpenFile(VWS_DEFAULT_PATHNAME, &config_handle);
    if( SYSTEM_STATUS_IS_OK(status))
        {
         if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
         {
            sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
            for(server_type=VWSS_SERVER_UNDEF+1; server_type < VWSS_SERVER_LASTVALUE; ++server_type)
                 PrepareJSONServerArray(json_resp,config_handle,ip_address,server_type);

            json_resp->json_response->offset--;
                    status =  SYSTEMCONFIG_CloseFile(config_handle);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    VWSS_LOG_ERROR(("ERROR in closing vws.cfg"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            else
                status =VWSS_API_STATUS_OK;

         }

        }
        else
        {
            VWSS_LOG_ERROR(("ERROR in opening vws.cfg"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);

    return status;

}

static SYSTEM_STATUS  PrepareJSONServerArray (JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,VWSS_SERVER_TYPE server)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO((" ServerType %d  ip_address %s", server, ip_address));

    if(server == VWSS_SERVER_CMDC)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"cmdc");
    }
    else if(server == VWSS_SERVER_PPS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"pps");
    }
    else if(server == VWSS_SERVER_TMS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"tms");
    }
    else if(server == VWSS_SERVER_CCS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"ccs");
    }
    else if(server == VWSS_SERVER_ACS)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"acs");
    }
    else if(server == VWSS_SERVER_HEP)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"hep");
    }
    else if(server == VWSS_SERVER_DEVICES)
    {
        status = PrepareJSONServerArrayItem(json_resp,config_handle,ip_address,"devices");
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS  PrepareJSONServerArrayItem(JSON_RESPONSE_CB *json_resp,SYSTEMCONFIG_HANDLE  config_handle,char *ip_address,char *server_name)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
         char  section_name[80]={0};
         char  keyword[80]={0};
         uint32_t server_scheme_len=10;
         char   scheme[10]={0};
         char   uri_name[80]={0};
         uint32_t   port_num=0;
         uint32_t   connect_timeout;
         uint32_t  num_of_retries;



         VWSS_LOG_FN_ENTRY();
         snprintf (section_name, sizeof (section_name), "vwsc_%s_server_configuration", server_name);
         section_name [sizeof (section_name) -1] = '\0';
         snprintf (keyword, sizeof (keyword), "%s_server_portnum", server_name);
         keyword [sizeof (keyword) -1] = '\0';
        if ( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                section_name,
                                                                keyword,
                                                                &port_num) )
        {
                VWSS_LOG_WARN(("ERROR in reading %s from vws.cfg, default to %u",keyword,port_num));
        }
        else
        {
                 VWS_JSON_StartObject(json_resp->json_response);
         /*Add server name*/
                 VWS_Format_String_Property_To_JSON(json_resp->json_response,"server" ,(const char *)server_name );

        /*Add URI*/
                 snprintf (keyword, sizeof (keyword), "%s_server_scheme", server_name);
                 keyword [sizeof (keyword) -1] = '\0';
                 if((SYSTEMCONFIG_GetStringValue(config_handle,section_name,keyword,&server_scheme_len,scheme))==SYSTEMCONFIG_STATUS_OK)
         {
                    sprintf((char *)uri_name,"%s://%s:%d/%s",scheme,ip_address,port_num,server_name);
                    VWS_Format_String_Property_To_JSON(json_resp->json_response,"uri" ,(const char *)uri_name );
         }
         else
         {
                    VWSS_LOG_WARN(("ERROR in reading  scheme from vws.cfg, default to \n"));
         }


        /*Add Timeout*/
         snprintf (keyword, sizeof (keyword), "%s_server_connect_timeout", server_name);
             keyword [sizeof (keyword) -1] = '\0';
         if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_name,keyword,&connect_timeout))== SYSTEMCONFIG_STATUS_OK)
         {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "timeout", connect_timeout);
         }
         else
         {
            VWSS_LOG_WARN(("ERROR in reading  timeout from vws.cfg, default to \n"));
         }

        /*Add numRetries*/

         snprintf (keyword, sizeof (keyword), "%s_server_num_retries", server_name);
             keyword [sizeof (keyword) -1] = '\0';

         if((SYSTEMCONFIG_GetIntegerValue(config_handle,section_name,keyword,&num_of_retries))== SYSTEMCONFIG_STATUS_OK )
         {
            VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, "numRetries",num_of_retries);
         }
         else
         {
             VWSS_LOG_WARN(("ERROR in reading  no of retry from vws.cfg, default to \n"));
         }
         VWS_JSON_EndObject(json_resp->json_response);
         VWS_JSON_AddItem(json_resp->json_response,NULL);

         status = VWSS_API_STATUS_OK;
    }
     VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDeviceId
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_DeviceId
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetDeviceId(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (strlen((const char *)params->device_id) == 0)
    {
        strncpy((char *)params->device_id, DUMMY_DEVICE_ID, (size_t)MAX_LENGTH-1);
    }
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_DEVICE_ID, (const char *)params->device_id);
    json_resp->count++;
    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : GetUserProfileId
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_UserProfileId
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetUserProfileId(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_USER_PROFILE_ID, (const char *)params->user_profile_id);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetHouseholdId
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_HouseholdId
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetHouseholdId(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_HOUSEHOLD_ID, (const char *)params->house_hold_id);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetTenant
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Tenant
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS GetTenant(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_TENANT, DUMMY_TENANT);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDeviceType
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_DeviceType
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetDeviceType(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_DEVICE_TYPE, DUMMY_DEVICE_TYPE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetFavoriteChannelsUrl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_FavoriteChannelsUrl
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetFavoriteChannelsUrl(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    //VWS_Format_String_Property_To_JSON(json_resp->json_response, UPM_FAVORITECHANNELSURL, DUMMY_VALUE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDeviceCategory
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_DeviceCategory
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetDeviceCategory(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_DEVICE_CATEGORY, DUMMY_VALUE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDrmDeviceId
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_DrmDeviceId
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetDrmDeviceId(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_DRM_DEVICE_ID, 0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetCreationDate
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_CreationDate
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetCreationDate(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_CREATION_DATE, DUMMY_VALUE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetLastUpdateDate
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Get_LastUpdateDate
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetLastUpdateDate(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_LASTUPDATE_DATE, DUMMY_VALUE);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetEnabledServices
 *****************************************************************************/
 /*!
 *  \brief          An interface to Get_EnabledServices
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS GetEnabledServices(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWS_JSON_StartObject(json_resp->json_response);
    VWS_JSON_EndObject(json_resp->json_response);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetHouseholdStatus
 *****************************************************************************/
 /*!
 *  \brief          An interface to Get_HouseholdStatus
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetHouseholdStatus(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_HOUSEHOLD_STATUS, "ACTIVATED");

    VWSS_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : GetAdditionalProperties
 *****************************************************************************/
 /*!
 *  \brief          An interface to Get_HouseholdStatus
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetAdditionalProperties(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FILED_UPM_ADDITIONAL_PROPERTIES, "ACTIVATED");

    VWSS_LOG_FN_EXIT(status);
    return status;

}

/******************************************************************************
 *  Function Name : GetDeviceQuota
 *****************************************************************************/
 /*!
 *  \brief          An interface to Get_DeviceQuota
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS GetDeviceQuota(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_UPM_ALL,0);

    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_UPM_COMPANION,0);

    VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_UPM_STB,0);

    GetAdditionalProperties(json_resp, params);


    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS SP_JSON_UPM_Execute_Locale(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT bouquet_id=0;
    UBYTE  temp_str[MAX_STRING_LENG]={0};
    COUNTRY_CODE country_code={{0}};
    UBYTE region_id=0;
    UBYTE country[LANG_CODE_STR_LEN+1]={0};

    VWSS_LOG_FN_ENTRY();
    if(json_resp == NULL || params == NULL)
    {
        VWSS_LOG_ERROR(("SP_JSON_UPM_Execute_Locale \n"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /*countryIsoCode*/
        status=VWS_JSON_AddItem(json_resp->json_response,JSON_FIELD_UPM_COUNTRY_ISO_CODE);
        if (OK == ENGAPIVideoguardGetCountryAndRegion(&country_code,&region_id))
        {
            VWSS_LOG_INFO((" IN STORAGE_API_GetRegionInfo region_info.country_code.country[%c%c%c]i %d",country_code.country[0],
                                                country_code.country[1],country_code.country[2],region_id));
            strncpy((char *)country, (const char *)country_code.country, sizeof(country_code.country));
            status|=VWS_JSON_AddString(json_resp->json_response,(const char *)country);
        }
        else
        {
            /*Default coutry code XXX*/
            status|=VWS_JSON_AddString(json_resp->json_response,UPM_DEFAULT_COUNTRY_ISO_CODE);
        }
        if (OK == ENGAPIVideoguardGetBouquetID(&bouquet_id))
        {
            status |=VWS_JSON_AddItem(json_resp->json_response,JSON_FIELD_BOUQUET_ID);
            sprintf((char *)temp_str,"%d",bouquet_id);
            status|=VWS_JSON_AddString(json_resp->json_response,(const char *)temp_str);
        }
        /*Region*/
        memset(temp_str,0,MAX_STRING_LENG);
        status |=VWS_JSON_AddItem(json_resp->json_response,JSON_FIELD_REGION);
            sprintf((char *)temp_str,"%d",region_id);
        status|=VWS_JSON_AddString(json_resp->json_response,(const char *)temp_str);
    }

    if (status == VWS_STATUS_OK)
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
* Function Name : SP_JSON_UPM_Process_Subtitle_Present_Flag
* Description   : gets the value from the JSON response and updates USER structure.
* Parameters    : json_put_payload, path_params, data
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS ProcessSubtitlePresentFlag(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params, void *data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USER *user_item = (USER *)data;
    uint32_t sub_present_flag = 0;
    SUBTITLE_USER_PREF subt_pref = PREF_ENABLE_NONE;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for subtitlePresentFlag"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (!(strncmp ((const char *)json_put_payload->payload, "true", (size_t)(json_put_payload->payload_length))))
        {
            sub_present_flag = true;
        }
        else if (!(strncmp ((const char *)json_put_payload->payload, "false", (size_t)(json_put_payload->payload_length))))
        {
            sub_present_flag = false;
        }
        else
        {
            VWSS_LOG_ERROR(("Error payload for subtitlePresentFlag"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        if (status == VWSS_API_STATUS_OK)
        {
            user_item->commit_mask |= COMMIT_SUBTITLE_DISPLAY_FLAG_MASK;
            user_item->prof_pref->subtitle_display_flag = (UBYTE)sub_present_flag;
            if (sub_present_flag)
            {
                /*TODO
                  Retrieve closed caption flag and set the pref type accordingly
                 */
                subt_pref = PREF_ENABLE_SUBTITLE;
            }
            else
            {
                subt_pref = PREF_ENABLE_NONE;/*Subtitle need to disable, so use the pref as NONE*/
            }
            if (OK != ENGAPIStorageSetSubtitlePreference(subt_pref))
            {
                VWSS_LOG_ERROR((" FAILED IN ENGAPIStorageSetSubtitlePreference "));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Put_UserStartChannel
 *****************************************************************************/
 /*!
 *  \brief          An interface to Put UserStartChannel
 *
 *  \param[IN]      json_put_payload - Contains payload
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS SetDefaultStartChannel(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_STARTUP_SERVICE user_start_service = {0};

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for DefaultStartChannel"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)json_put_payload->payload, &(user_start_service.pseudo_channel_num)))
        {
            VWSS_LOG_ERROR(("Failed to fetch LCN fom service ID"));
        }
        else if (OK != STORAGE_API_PutStartUpService(&user_start_service))
        {
            VWSS_LOG_ERROR(("STORAGE_API_PutStartUpService Failed "));
        }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetDefaultStartChannel
 *****************************************************************************/
 /*!
 *  \brief          An interface to get DefaultStartChannel from MW
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS GetDefaultStartChannel(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_STARTUP_SERVICE startup_service = {0};
    UBYTE *service_id = NULL;

    VWSS_LOG_FN_ENTRY();

    service_id = (UBYTE*) VWS_alloc(MAX_SERVICE_IDS_LENGTH);
    memset_s((void *)service_id, MAX_SERVICE_IDS_LENGTH, 0, MAX_SERVICE_IDS_LENGTH);
    if ((NULL == service_id) || (OK != STORAGE_API_GetStartUpService(&startup_service)))
    {
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (DP_API_STATUS_OK != DPPService_API_GetServiceIDByLCN(startup_service.pseudo_channel_num, service_id))
    {
        VWSS_LOG_ERROR(("DPPService_API_GetServiceIDByLCN Failed"));
    }
    else if( VWS_STATUS_OK !=  VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_DEFAULT_START_CHANNEL, service_id ))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed for default start channel"));
    }
    else
    {
        json_resp->count++;
        status = VWSS_API_STATUS_OK;
    }
    if (service_id != NULL)
    {
        VWS_free(service_id);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetLastViewedChannel
 *****************************************************************************/
 /*!
 *  \brief          An interface to get LastViewedChannel from MW
 *
 *  \param[IN]      json_resp - Contains json context
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS GetLastViewedChannel(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SERVICE_CHANNEL_NUM last_tuned_channel = 0;
    char service_id[MAX_SERVICE_IDS_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK != ENGAPIStorageGetLastTunedChannel(&last_tuned_channel))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageGetLastTunedChannel Failed for lastChannel"));
    }
    else if (INVALID_ONS_PSUEDO_CHANNEL_NUMBER == last_tuned_channel)
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        VWSS_LOG_ERROR(("Can't return Invalid service as last tuned"));
    }
    else if (DP_API_STATUS_OK != DPPService_API_GetServiceIDByLCN(last_tuned_channel, service_id))
    {
        VWSS_LOG_ERROR(("DPPService_API_GetServiceIDByLCN Failed"));
    }
    else if( VWS_STATUS_OK !=
        VWS_Format_String_Property_To_JSON(json_resp->json_response,
            JSON_FIELD_LAST_VIEWED_CHANNEL, service_id))
    {
        VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON Failed for lastChannel"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : SetLastChannelTuned
 *****************************************************************************/
 /*!
 *  \brief          An interface to Put LastChannelTuned
 *
 *  \param[IN]      json_put_payload - Contains payload
 *
 *  \param[IN]     UPM_PARAMS - contains (user_profile_id/device_id/house_hold_id)
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
static SYSTEM_STATUS SetLastChannelTuned(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT pseudo_ch = 0;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Payload for lastChannel is NULL"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)json_put_payload->payload, &pseudo_ch))
    {
        VWSS_LOG_ERROR(("Failed to fetch LCN fom service ID"));
    }
    else if (INVALID_ONS_PSUEDO_CHANNEL_NUMBER == pseudo_ch)
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        VWSS_LOG_ERROR(("Can't update Invalid service"));
    }
    else if (OK != ENGAPIStorageSetLastTunedChannel((SERVICE_CHANNEL_NUM)pseudo_ch))
    {
        VWSS_LOG_ERROR(("ENGAPIStorageSetLastTunedChannel Failed"));
    }
    else
    {
        VWSS_LOG_INFO(("Last Tuned Ch[%d] \n", atoi((const char *)json_put_payload->payload)));
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetFriendlyName
* Description   : An interface to Get FriendlyName From core
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS GetFriendlyName(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#if 0
    NVRAM_UPNP_DEVICE_SETTINGS nvram_upnp_settings = {0};
#endif
    VWSS_LOG_FN_ENTRY();
    #if 0 /* commented for time being for testing plz remove is it supports*/
    if (OK == STORAGE_API_GetUpnpDeviceSetings(&nvram_upnp_settings))
    {
        VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_FRIENDLY_NAME, (const char *)nvram_upnp_settings.friendly_name);
        json_resp->count++;
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetUpnpDeviceSetings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    #endif
    /*Plz remover the dummy_value once we support Friendly name*/
    VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_FRIENDLY_NAME, DUMMY_VALUE);
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetFriendlyName
* Description   : An interface to Set FriendlyName into core
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetFriendlyName(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
#if 0
    NVRAM_UPNP_DEVICE_SETTINGS nvram_upnp_settings = {0};
    UBYTE friendlyName[EPGE_NV_MAX_FRIENDLY_NAME_SIZE];
#endif
    VWSS_LOG_FN_ENTRY();
#if 0 /* commented for time being for testing plz remove if it supports*/
    if (OK != STORAGE_API_GetUpnpDeviceSetings(&nvram_upnp_settings))
    {
        VWSS_LOG_ERROR((" Failed STORAGE_API_GetUpnpDeviceSetings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_put_payload, "friendlyName", friendlyName))
    {
        VWSS_LOG_ERROR(("GetJSONValue Failed for friendlyName"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    strncpy(nvram_upnp_settings.friendly_name, friendlyName, strlen(friendlyName));

    if(OK != STORAGE_API_PutUpnpDeviceSetings(&nvram_upnp_settings))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutUpnpDeviceSetings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    #endif
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetDiskSpaceManagementMode
* Description   : An interface to Get DiskSpaceManagementMode from core
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS GetDiskSpaceManagementMode(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XDEL_MODE disk_deletion_mode = E_XDEL_MODE_LAST;
    UBYTE param_value[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK == XTVCONTROL_GetDeletionMode(&disk_deletion_mode))
    {
        switch(disk_deletion_mode)
        {
            case E_XDEL_MODE_AUTO:
                sprintf((char *)param_value, "AUTOMATIC");
            break;
            case E_XDEL_MODE_MANUAL:
                sprintf((char *)param_value, "MANUAL");
            break;
            case E_XDEL_MODE_WARN:
                sprintf((char *)param_value, "WARNING");
            break;
            default:
                VWSS_LOG_ERROR((" Unsupported DeletionMode %d", disk_deletion_mode));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_DISKSPACE_MANAGEMENT_MODE, (const char *)param_value);
        json_resp->count++;
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_GetDeletionMode"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
* Function Name : GetStartGuardTime
* Description   : An interface to Get StartGuardTime from XTV
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS GetStartGuardTime(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XLONG duration = 0;
    VWSS_LOG_FN_ENTRY();

    if (OK == XTVCONTROL_GetRecordGuardTime(START_EXTENSION, &duration))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_START_GUARD_TIME, (uint32_t)duration);
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_GetRecordGuardTime"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
* Function Name : GetEndGuardTime
* Description   : An interface to Get EndGuardTime from XTV
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS GetEndGuardTime(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XLONG duration = 0;
    VWSS_LOG_FN_ENTRY();

    if (OK == XTVCONTROL_GetRecordGuardTime(END_EXTENSION, &duration))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp->json_response, JSON_FIELD_END_GUARD_TIME, (ULONG)duration);
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_GetRecordGuardTime"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}


/*****************************************************************************
* Function Name : SetDiskSpaceManagementMode
* Description   : An interface to Set DiskSpaceManagementMode in core
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetDiskSpaceManagementMode(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XDEL_MODE disk_deletion_mode = E_XDEL_MODE_LAST;
    UBYTE param_value[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for DiskSpaceManagementMode"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        strncpy ((char *)param_value,
                        (const char *)(json_put_payload->payload),
                        (size_t)json_put_payload->payload_length);

        if(!strcmp((const char *)param_value, "AUTOMATIC"))
        {
            disk_deletion_mode = E_XDEL_MODE_AUTO;
        }
        else if(!strcmp((const char *)param_value, "MANUAL"))
        {
            disk_deletion_mode = E_XDEL_MODE_MANUAL;
        }
        else if(!strcmp((const char *)param_value, "WARNING"))
        {
            disk_deletion_mode = E_XDEL_MODE_WARN;
        }
        else
        {
            VWSS_LOG_ERROR(("param_value is not matching with any of the deletion modes"));
            status= VWSS_API_STATUS_ERROR;
        }
    }


    if((status == VWSS_API_STATUS_OK) && (OK != XTVCONTROL_SetDeletionMode(disk_deletion_mode)))
    {
        VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_SetDeletionMode"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}
/*****************************************************************************
* Function Name : SetStartGuardTime
* Description   : An interface to Set StartGuardTime in XTV
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetStartGuardTime(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_XTV_GENERAL_SETTINGS      nvram_data   = {0};
    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetXtvGeneralSettings (&nvram_data))
    {
        if(!json_put_payload->payload)
        {
            VWSS_LOG_ERROR(("NULL payload for StartGuardTime"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            nvram_data.start_guard_time = (LONG) atoi ((const char *)json_put_payload->payload);
            if(OK == STORAGE_API_PutXtvGeneralSettings (&nvram_data))
            {
                if(OK == XTVCONTROL_SetRecordGuardTime(START_EXTENSION, nvram_data.start_guard_time))
                {
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_SetRecordGuardTime for START_EXTENSION"));
                }
            }
            else
            {
                VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutXtvGeneralSettings"));
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetXtvGeneralSettings"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetEndGuardTime
* Description   : An interface to Set EndGuardTime in XTV
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetEndGuardTime(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    NVRAM_XTV_GENERAL_SETTINGS      nvram_data   = {0};
    VWSS_LOG_FN_ENTRY();

    if(OK == STORAGE_API_GetXtvGeneralSettings (&nvram_data))
    {
        if(!json_put_payload->payload)
        {
            VWSS_LOG_ERROR(("NULL payload for EndGuardTime"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            nvram_data.end_guard_time = (LONG) atoi ((const char *)json_put_payload->payload);
            if(OK == STORAGE_API_PutXtvGeneralSettings (&nvram_data))
            {
                if(OK == XTVCONTROL_SetRecordGuardTime(END_EXTENSION, nvram_data.end_guard_time))
                {
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    VWSS_LOG_ERROR((" FAILED IN XTVCONTROL_SetRecordGuardTime for END_EXTENSION"));
                }
            }
            else
            {
                VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutXtvGeneralSettings"));
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetXtvGeneralSettings"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



/*****************************************************************************
* Function Name : GetAutomaticStandbyMode
* Description   : An interface to Get AutomaticStandbyMode from core
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS GetAutomaticStandbyMode(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_settings = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetAutoStandbySettings(&nvram_auto_standby_settings))
    {
        if( (VWS_STATUS_OK ==VWS_Format_Bool_Property_To_JSON(json_resp->json_response,
                                JSON_FIELD_AUTOMATIC_STANDBY_MODE, (bool)nvram_auto_standby_settings.auto_standby_mode)))
        {
             json_resp->count++;
             status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetAutoStandbySettings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetAutomaticStandbyMode
* Description   : An interface to Set AutomaticStandbyMode in core
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetAutomaticStandbyMode(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_settings = {0};
    bool standby_status = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetAutoStandbySettings(&nvram_auto_standby_settings))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_ERROR(("Failed in STORAGE_API_GetAutoStandbySettings"));
    }
    else if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("NULL payload for AutomaticStandbyMode"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (!(strncmp ((const char *)json_put_payload->payload, "true", (size_t)(json_put_payload->payload_length))))
        {
            standby_status = true;
        }
        else if (!(strncmp ((const char *)json_put_payload->payload, "false", (size_t)(json_put_payload->payload_length))))
        {
            standby_status = false;
        }
        else
        {
            VWSS_LOG_ERROR(("Error payload for AutomaticStandbyMode"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

    }
    if (status == VWSS_API_STATUS_OK)
    {
        if(standby_status == true)
        {
            nvram_auto_standby_settings.auto_standby_mode = AUTOMATIC_STANDBY_ENABLED;
        }
        else if(standby_status == false)
        {
            nvram_auto_standby_settings.auto_standby_mode = AUTOMATIC_STANDBY_DISABLED;
        }

        if((status == VWSS_API_STATUS_OK) && (OK != STORAGE_API_PutAutoStandbySettings(&nvram_auto_standby_settings)))
        {
            VWSS_LOG_ERROR((" FAILED IN STORAGE_API_PutAutoStandbySettings"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetFavouriteServiceList
* Description   : An interface to Set Favorites into DB
* Parameters    : fav_service_array, array_size
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetFavouriteServiceList(_in_ const FAV_SERVICE *fav_service_array, _in_ USHORT array_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT fav_index = 0;
    USHORT max_fav = 0;

    VWSS_LOG_FN_ENTRY();

    if (fav_service_array->userID < ENGAPIFavouritesMaxNumOfUsers() && ((max_fav = ENGAPIFavouritesMaxNumOfFavServices()) >0 ))
    {
        for (fav_index = 0; fav_index < max_fav; fav_index++)
        {
            if (fav_index < array_size)
            {
                fav_channels[fav_index].pseudo_ch = fav_service_array[fav_index].chanNum;
                fav_channels[fav_index].user_id = fav_service_array[fav_index].userID;
            }
            else
            {
                fav_channels[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                fav_channels[fav_index].user_id = (UBYTE)ILLEGAL_USER_ID;
            }
        }
        status = VWSS_API_STATUS_OK;
    }
    else
    {

       VWSS_LOG_ERROR((" FAILED : userID is greater than MaxNumOfUsers or max_fav is not greater than zero"));
    }
    if(status == VWSS_API_STATUS_OK)
    {
        status = UpdateFavouritesIntoDB(fav_channels);

        VWSS_LOG_INFO(("EXIT UpdateFavouritesIntoDB max_fav %d status %d", max_fav, status));
    }

    VWSS_LOG_FN_EXIT(status);
   return status;
}

/*****************************************************************************
* Function Name : SetBlockedServiceList
* Description   : An interface to Set Favorites into DB
* Parameters    : channel_list, size
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetBlockedServiceList(_in_ USHORT *channel_list, _in_ USHORT size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT nvram_index = 0;

    VWSS_LOG_FN_ENTRY();


    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
    {
        if (nvram_index < size)
        {
            blocked_channels[nvram_index].pseudo_channel = channel_list[nvram_index];

            VWSS_LOG_INFO(("size %d blocked_channels[%d].pseudo_channel %d", size, nvram_index, blocked_channels[nvram_index].pseudo_channel));
        }
        else
        {
            blocked_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
            VWSS_LOG_INFO(("size %d blocked_channels[%d].pseudo_channel %d", size, nvram_index, blocked_channels[nvram_index].pseudo_channel));
        }
    }
    VWSS_LOG_INFO(("Calling UpdateBlockedIntoDB: status[%d]", status));

    status = UpdateBlockedIntoDB(blocked_channels);

    VWSS_LOG_INFO(("EXIT SP_JSON_UPM_SetBlockedServiceList: status[%d]", status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*********************************8*MS3 Api's Implementation********************************/

/*****************************************************************************
* Function Name : GetStbPin
* Description   : An interface to Get StbPin from nvram
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS GetStbPin (JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    USHORT nv_index = 0;;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};
    UBYTE pin[NVRAM_MAX_PIN_LENGTH+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetSecondaryPinControlNvIndex(STB_PIN, &nv_index))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetSecondaryPinControlNvIndex"));
    }
    else if(OK != STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetSecondaryPinControl"));
    }
    else
    {
        VWSS_LOG_INFO(("ENGAPIStorageSetSecondaryPassword [Nv_Get] Pin[%d:%d:%d:%d] state[%d]",
                                                                    nv_pin_config.password[0],
                                                                    nv_pin_config.password[1],
                                                                    nv_pin_config.password[2],
                                                                    nv_pin_config.password[3],
                                                                    nv_pin_config.pin_control_state));
        strncpy((char *)pin, (const char *)nv_pin_config.password, sizeof(nv_pin_config.password));
        VWS_Format_String_Property_To_JSON(json_resp->json_response, JSON_FIELD_STBPIN, (const char *)pin);
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : SetStbPin
* Description   : An interface to Set StbPin
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS SetStbPin (UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for Set STB pin"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(OK != ENGAPIStorageSetSecondaryPassword(STB_PIN, (UBYTE *)json_put_payload->payload, NVRAM_MAX_PIN_LENGTH))
    {
        VWSS_LOG_ERROR(("Failed for ENGAPIStorageSetSecondaryPassword"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetFtiSetupDone
* Description   : An interface to get if FTI setup has been done from nvram
* Parameters    : json_resp, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS GetFtiSetupDone (JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    bool is_setup_done = false;

    VWSS_LOG_FN_ENTRY();

    if (TRUE == ENGAPIStorageIsSetupDone())
    {
        is_setup_done = true;
    }

    VWS_Format_Bool_Property_To_JSON(json_resp->json_response,
                                     JSON_FIELD_FTI_SETUP_DONE, is_setup_done);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetFtiSetupDone
* Description   : An interface to Set if FTI Setup has been done into NVRAM
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS SetFtiSetupDone (UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    bool          setup_done = false;

    VWSS_LOG_FN_ENTRY();

    if(!json_put_payload->payload)
    {
        VWSS_LOG_ERROR(("Null payload for FtiSetupDone"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (!(strncmp ((const char *)json_put_payload->payload, "true", (size_t)(json_put_payload->payload_length))))
        {
            setup_done = true;
        }
        else if (!(strncmp ((const char *)json_put_payload->payload, "false", (size_t)(json_put_payload->payload_length))))
        {
            setup_done = false;
        }
        else
        {
            VWSS_LOG_ERROR(("Null payload for FtiSetupDone"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }

        if (status == VWSS_API_STATUS_OK)
        {
            if(OK != ENGAPIStorageSetupDone(setup_done))
            {
                VWSS_LOG_ERROR(("Failed for ENGAPIStorageSetupDone"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetAdultPin
* Description   : An interface to Set AdultPin
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/

static SYSTEM_STATUS SetAdultPin(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT nv_index = 0;
    PINCODEOVERLAY pincode = {0};
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};

    VWSS_LOG_FN_ENTRY();

    if((!json_put_payload->payload) || (json_put_payload->payload_length > NVRAM_MAX_PIN_LENGTH))
    {
        VWSS_LOG_ERROR(("Null or Error payload for AdultPin"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (OK != STORAGE_API_GetSecondaryPinControlNvIndex(EXPLICIT_PIN, &nv_index))
    {
        VWSS_LOG_ERROR(("Failed in STORAGE_API_GetSecondaryPinControlNvIndex"));
    }
    else if (OK != STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index))
    {
        VWSS_LOG_ERROR(("Failed in STORAGE_API_GetSecondaryPinControl"));
    }
    else
    {
        pincode.pincode_as_ulong = (ULONG)atol((const char*)json_put_payload->payload);
        pincode.pincode_as_ulong =
            (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        memcpy((void*)nv_pin_config.password,
            (void*)pincode.pincode_as_byte_array, NVRAM_MAX_PIN_LENGTH);

        VWSS_LOG_INFO(("[SetAdultPin Nv_Put] Pin[%d:%d:%d:%d] state[%d] ",
                                            nv_pin_config.password[0],
                                            nv_pin_config.password[1],
                                            nv_pin_config.password[2],
                                            nv_pin_config.password[3],
                                            nv_pin_config.pin_control_state));

        if (OK == STORAGE_API_PutSecondaryPinControl(&nv_pin_config, nv_index))
        {
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            VWSS_LOG_ERROR(("Failed in STORAGE_API_PutSecondaryPinControl"));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

/*****************************************************************************
* Function Name : GetAdultPin
* Description   : An interface to Get AdultPin
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS GetAdultPin(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    USHORT nv_index = 0;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0, 0, {0},{0}};
    UBYTE pin[NVRAM_MAX_PIN_LENGTH+1] = {0};
    ULONG pin_as_num = 0;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetSecondaryPinControlNvIndex(EXPLICIT_PIN, &nv_index))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetSecondaryPinControlNvIndex"));
    }
    else if(OK != STORAGE_API_GetSecondaryPinControl(&nv_pin_config, nv_index))
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetSecondaryPinControl"));
    }
    else
    {
        VWSS_LOG_INFO((" [GetAdultPin Nv_Get] Pin[%d:%d:%d:%d] state[%d]",
                                            nv_pin_config.password[0],
                                            nv_pin_config.password[1],
                                            nv_pin_config.password[2],
                                            nv_pin_config.password[3],
                                            nv_pin_config.pin_control_state));

        pin_as_num = (ULONG)GET_32BIGEND((UBYTE *)nv_pin_config.password);
        VWSS_LOG_INFO(("[GetAdultPin Nv_Get] pin_as_num[%lu] \n",pin_as_num));

        sprintf((char *)pin,"%hu",(USHORT)pin_as_num);
        pin[NVRAM_MAX_PIN_LENGTH] = '\0';

        if(VWS_STATUS_OK ==
            VWS_Format_String_Property_To_JSON(json_resp->json_response, UPM_ADULT_PIN, (const char *)&pin))
        {
            status = VWSS_API_STATUS_OK;;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetPurchasePin(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if((!json_put_payload->payload) || (json_put_payload->payload_length > NVRAM_MAX_PIN_LENGTH))
    {
        VWSS_LOG_ERROR(("Null or Error payload for PurchasePin"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(VWSS_API_STATUS_OK != (status = SetCardPin((UBYTE *)json_put_payload->payload)))
    {
        VWSS_LOG_ERROR((" SetCardPin FAILED for UPM_PURCHASE_PUCHASE_PIN "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetParentalRatingPin(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if((!json_put_payload->payload) || (json_put_payload->payload_length > NVRAM_MAX_PIN_LENGTH))
    {
        VWSS_LOG_ERROR(("Null or error payload for ParentalRatingPin"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(VWSS_API_STATUS_OK != (status = SetCardPin((UBYTE *)json_put_payload->payload)))
    {
        VWSS_LOG_ERROR((" SetCardPin FAILED for UPM_PURCHASE_PARENTAL_RATING_PIN "));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetCardPin
* Description   : An interface to Set purchase pin
* Parameters    : json_put_payload, params
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_ERROR
*****************************************************************************/
static SYSTEM_STATUS SetCardPin(UBYTE *password)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    PINCODEOVERLAY pincode = {0};

    VWSS_LOG_FN_ENTRY();

    /*Make sure the APICaUserVerfifyPassword() API called in the usecase for
      successful update of Parental rating threshold value update in card*/

        pincode.pincode_as_ulong = (ULONG)atol((const char*)password);
        pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        if (GCA_OK == APICaUserSetPassword(CA_SUPER_USER_ID,
                                pincode.pincode_as_byte_array, (UBYTE)NVRAM_MAX_PIN_LENGTH))
        {
        VWSS_LOG_INFO((" APICaUserSetPassword SUCCESS ..."));
            status = VWSS_API_STATUS_OK;
        }
        else
        {
        VWSS_LOG_ERROR((" APICaUserSetPassword FAILED ..."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetTime
* Description   :Which converts NDS time to local time
* Parameters    : ansi_time, local_time
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INTERNAL_SERVER_ERROR
*****************************************************************************/
static SYSTEM_STATUS GetTime (struct tm *ansi_time,UBYTE *local_time)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NDS_TIME nds_time = {0};

    /* Converting Epoch Time to Required Local format */
    APIConvertAnsiTimeToNdsTime(ansi_time, &nds_time);
    APIConvertUtcTimeToLocalTime(&nds_time);
    APIConvertNdsTimeToAnsiTime(&nds_time, ansi_time);
    (void)strftime((char *)local_time, MAX_JSON_MSG_LEN, "%a %d-%b-%Y %T", (const struct tm *)ansi_time);

    return status;
}

/*******************MS3 Api's Implementation END**********************************************************************/


/*****************************************************************************
* Function Name : UpdateFavouritesIntoDB
* Description   : An interface to Set Favorites into DB
* Parameters    : fav_list
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS UpdateFavouritesIntoDB(_in_ NVRAM_FAVORITE_CHANNEL *fav_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("ENTRY UpdateFavouritesIntoDB"));

    /** TODO : change to EMD Adapter and DBS_Api in the next release */
    if(DP_API_STATUS_OK == (DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                (void *) fav_list, DBS_DB_FAVDB )))
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("EXIT UpdateFavouritesIntoDB status %d", status ));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : UpdateBlockedIntoDB
* Description   : An interface to Update Blocked list into DB
* Parameters    : block_list
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS UpdateBlockedIntoDB(_in_ NVRAM_BLOCKED_CHANNEL *block_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("ENTRY UpdateBlockedIntoDB"));

    /** TODO : change to EMD Adapter and DBS_Api in the next release */
    if(DP_API_STATUS_OK == (DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            (void *) block_list, DBS_DB_BLKDB )))
    {
        VWSS_LOG_ERROR((" UpdateBlockedIntoDB Done."));
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_INFO(("EXIT UpdateBlockedIntoDB"));
    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetCAParentalRatingFromIVPParentalRating(UBYTE ca_parental_rating, UBYTE *ivp_parental_rating)
{
#ifdef ALIGN_WITH_OVP
    USHORT ivp_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT card_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT size = MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE;
    USHORT loop_index = 0;
    STATUS client_ret_status = ERROR;

    VWSS_LOG_FN_ENTRY();

    *ivp_parental_rating = ca_parental_rating;

    client_ret_status = CLIENT_GetIvpParentalMappingTable((USHORT *)ivp_parental_values, (USHORT *)card_parental_values, &size);
    if ((client_ret_status == OK) && size)
    {
        for (loop_index = 0;loop_index < size; loop_index++)
        {
            if (card_parental_values[loop_index] == ca_parental_rating)
            {
                *ivp_parental_rating = (UBYTE) ivp_parental_values[loop_index];
                VWSS_LOG_INFO(("IVP parental rating threshold[%u]", *ivp_parental_rating));
                break;
            }
        }
    }
#endif /* ALIGN_WITH_OVP */
    return VWS_STATUS_OK;
}

static SYSTEM_STATUS GetIVPParentalRatingFromCAParentalRating(UBYTE ivp_parental_rating, UBYTE *ca_parental_rating)
{
#ifdef ALIGN_WITH_OVP
    USHORT ivp_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT card_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT size = MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE;
    USHORT loop_index = 0;
    STATUS client_ret_status = ERROR;

    VWSS_LOG_FN_ENTRY();

    *ca_parental_rating = ivp_parental_rating;

    client_ret_status = CLIENT_GetIvpParentalMappingTable((USHORT *)ivp_parental_values, (USHORT *)card_parental_values, &size);
    if ((client_ret_status == OK) && size)
    {
        for (loop_index = 0;loop_index < size; loop_index++)
        {
            if (ivp_parental_values[loop_index] == ivp_parental_rating)
            {
                *ca_parental_rating = (UBYTE)card_parental_values[loop_index];
                VWSS_LOG_INFO(("CA parental rating threshold[%u]", *ca_parental_rating));
                break;
            }
        }
    }
#endif /* ALIGN_WITH_OVP */
    return VWS_STATUS_OK;
}

