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
*  Task/Module Name    : SP user_profiles
*  File Name           : vwss_sp_user_profiles_req.c
*  Author              : Vamsi Korada
*  Originated          :
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW

*
*******************************************************************************/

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
#include "pkr_db.h"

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
#include "vwss_sp_ref_user_profiles.h"
#include "vwss_api_types.h"
#include "vws_context.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"

/* DataProvider Includes*/
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_ref_common.h"
#include "dbsadapter.h"
#include "dpp_service_api.h"

#ifdef ALIGN_WITH_OVP
/*VWS core includes*/
#include "nwm.h"
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
#include "apimhsi.h"
#include "ibsi.h"
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "mgwclient.h"
#endif

#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dynamiclite.h"
#endif

#define SET_BIT(num, pos)          num |= 1 << pos
#define CLEAR_BIT(num, pos)     num &= ~(1 << pos)
#define IS_BIT_SET(num, pos)    (num >> pos) & 1

#define MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE     (10)
#define IS_DEFAULT_PROFILE(X)                   (X == 0)
#define IS_EMPTY_CLOUD_PROFILE(X)               (X == '\0')

typedef struct _REF_USER_PROFILE_SETTINGS_
{
    UBYTE ui_language[LANG_CODE_STR_LEN+1];
    UBYTE audio_lang[LANG_CODE_STR_LEN+1];
    UBYTE sub_lang[LANG_CODE_STR_LEN+1];
    UBYTE subtitle_status;
    uint32_t user_pref_subtitle;
    UBYTE subtitle_type;
    uint32_t reset_flag;
}REF_USER_PROFILE_SETTINGS;

typedef struct _REF_USER_PROFILE_PARAMS_
{
    UBYTE           user_name[SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_NAME)] ;
    UBYTE           cloud_profile_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)];
    UBYTE           avatar_id[SAFE_ARRAY_SIZE(EPGE_NV_MAX_AVATAR_ID)];
    UBYTE           avatar_url[VWS_MAX_MEDIA_URI_LENGTH];
} REF_USER_PROFILE_PARAMS;

/***********************************************/
static SYSTEM_STATUS SetFavouriteServiceList (_in_ REF_LCN_LIST *lcn_list,
                                              _in_ USHORT array_size);

static SYSTEM_STATUS SetLockChannelList(_in_ USHORT *lcn_list,
                                             _in_ USHORT array_size);

static SYSTEM_STATUS Ref_UpdateFavouritesIntoDB (NVRAM_FAVORITE_CHANNEL *fav_list);

static SYSTEM_STATUS UpdateLockedListIntoDB(_in_ NVRAM_BLOCKED_CHANNEL *lck_list);

static SYSTEM_STATUS GetLCNListFromServicetriplet(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload,
                                                 USER_PROFILE_PARAMS *path_params);

static SYSTEM_STATUS ParseLockPayoadAndGetLCNList(SYSTEMUTIL_JSON_Item root, ULONG count, USHORT *lcn_list);

static SYSTEM_STATUS GetLockLCNListFromServiceList(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

static SYSTEM_STATUS GetParentalRatingThreshold(UBYTE *rating);

static SYSTEM_STATUS GetParentalRatingThresholdAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetUserDisplayNameAndFrameJson(_in_ USHORT user_id,
                        _in_ SP_REF_USER_PROFILE_REQUEST_TYPE request_type, VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS ParsePayloadAndUpdateSettings(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

static STATUS DisableAllBATEITScheduleInfo(void);

static void RecollectScheduleInfo ( _in_ ISO639 box_language);

static SYSTEM_STATUS GetUiLangAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetAudioLangAndFrameJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSubtitleLanguage(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSubtitleStatus(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetSubtitles(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS ParseAndVerifyUiLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *ui_lang);

static SYSTEM_STATUS SetUiLang(UBYTE *ui_lang,
                        REF_USER_PROFILE_SETTINGS *current_settings);

static SYSTEM_STATUS ParseAndVerifySubtLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *subt_lang);

static SYSTEM_STATUS ParseAndVerifyAudioLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *audio_lang);

static SYSTEM_STATUS SetAudioLang(ISO639 *new_audio_lang,
                    REF_USER_PROFILE_SETTINGS* current_settings);

static SYSTEM_STATUS SetSubtitleLang(ISO639 *subtitle_lang,
                                REF_USER_PROFILE_SETTINGS* current_settings);

static SYSTEM_STATUS ParseAndVerifySubtStatusPayload(
                    SYSTEMUTIL_JSON_Item json_item, UBYTE *subtitle_status);

static SYSTEM_STATUS SetSubtitleStatus(UBYTE *subtitle_status,
                        REF_USER_PROFILE_SETTINGS *current_settings);

static SYSTEM_STATUS ParseAndVerifySubtTypePayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *subtitle_type);

static SYSTEM_STATUS SetSubtitleType(UBYTE *subtitle_type,
                        REF_USER_PROFILE_SETTINGS *current_settings);

static SYSTEM_STATUS ResetCurrentSettings(REF_USER_PROFILE_SETTINGS *current_settings);

static SYSTEM_STATUS ParseParentalRatingThresholdPayload(
                    SYSTEMUTIL_JSON_Item json_item,
                    ULONG *parentalRating_threshold);

static SYSTEM_STATUS SetParentalRatingThreshold(UBYTE rating);

static SYSTEM_STATUS UpdateUserProfileSettings(VWS_JSON_Context_t *json_resp, UBYTE user_profile_id);

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
static void NotifyDBStatusUpdate(_in_ char* box_language);
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

static SYSTEM_STATUS GetUserPreferenceSubtitleAndFrameJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS ParseAndVerifyUserPrefSubtPayload(SYSTEMUTIL_JSON_Item json_item, SUBTITLE_USER_PREF *subt_pref);
static SYSTEM_STATUS SetUserPreferenceSubtitle(SUBTITLE_USER_PREF *user_preference_subtitle, REF_USER_PROFILE_SETTINGS *current_settings);
static BOOLEAN IsUserProfileItemAlreadyExist(UBYTE *cloud_profile_id);
static SYSTEM_STATUS ParseUserProfileAddPayload(uint8_t  *payload, REF_USER_PROFILE_PARAMS *params);
static SYSTEM_STATUS ParseUserProfileUpdatePayload(uint8_t  *payload, REF_USER_PROFILE_PARAMS *params);

static UserProfileSettingsChangeTMSCallback f_notifyTMSUPSettingsChange = NULL;

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Set_Favorites
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_Favorites(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload, USER_PROFILE_PARAMS *path_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK != GetLCNListFromServicetriplet(json_put_payload, path_params))
    {
       VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Set_Favorites  failed "));
       status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    VWSS_LOG_INFO(("EXIT VWSS_SP_Ref_User_Profile_Set_Favorites status =%d",status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Set_Lck_Channels
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_Lck_Channels(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK != GetLockLCNListFromServiceList(json_put_payload))
    {
       VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Set_Lck_Channels  failed "));
       status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    VWSS_LOG_INFO(("EXIT VWSS_SP_Ref_User_Profile_Set_Lck_Channels status =%d",status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_FormJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the JSON for user profiles information.
 *
 *  \param[IN]      json_resp - the JSON response
 *                  params - User profile params
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_FormJSONResponse(VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (json_resp == NULL || params == NULL)
    {
        VWSS_LOG_ERROR(("json_resp / request param is NULL"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWS_JSON_StartObject(json_resp);

    if (params->user_profile_id < EPGE_NV_MAX_NUM_USERS || params->user_profile_id == ALL_USER_ID)
    {
        /* Get and Form JSON field "uiLanguage" */
        if (VWSS_API_STATUS_OK != (status = GetUiLangAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse Get uiLanguage failed"));
        }
        /* Form JSON field "audioLanguage" */
        else if (VWSS_API_STATUS_OK != (status = GetAudioLangAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetAudioLangAndFrameJson failed"));
            return status;
        }
        /* Form JSON field "subtitleLanguage" */
        else if (VWSS_API_STATUS_OK != (status = GetSubtitleLanguage(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetSubtitleLanguage failed"));
            return status;
        }
        /* Form JSON field "subtitleStatus" */
        else if (VWSS_API_STATUS_OK != (status = GetSubtitleStatus(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetSubtitleStatus failed"));
            return status;
        }
        /* Form JSON field "parentalRatingThreshold" */
        else if (VWSS_API_STATUS_OK != (status = GetParentalRatingThresholdAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetParentalRatingThresholdAndFrameJson failed"));
        }
        /* Form JSON field "displayName" */
        else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(params->user_profile_id,
                                                    SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME, json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetUserDisplayNameAndFrameJson, displayName failed"));
        }
        /* Form JSON field "cloudProfileId" */
        else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(params->user_profile_id,
                                                    SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID, json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetUserDisplayNameAndFrameJson, cloudProfileId failed"));
        }
        /* Form JSON field "avatarId" */
        else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(params->user_profile_id,
                                                    SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID, json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetUserDisplayNameAndFrameJson, avatarId failed"));
        }
        /* Form JSON field "avatarMediaUrl" */
        else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(params->user_profile_id,
                                                    SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL, json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetUserDisplayNameAndFrameJson, avatarMediaUrl failed"));
        }
        /* Form JSON field "subtitles" */
        else if (VWSS_API_STATUS_OK != (status = GetSubtitles(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetSubtitles failed"));
            return status;
        }
        /*Form JSON feild "user preference subtitle" */
        else if (VWSS_API_STATUS_OK != (status = GetUserPreferenceSubtitleAndFrameJson(json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse GetSubtitleStatus failed"));
            return status;
        }
    }
    else
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_FormJSONResponse invalid user profile id %d", params->user_profile_id));
    }

    VWS_JSON_EndObject(json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the JSON for user profiles information.
 *
 *  \param[IN]      json_resp - the JSON response
 *                  params - User profile params
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
    VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (json_resp == NULL || params == NULL)
    {
        VWSS_LOG_ERROR(("json_resp / request param is NULL"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWS_JSON_StartObject(json_resp);

    if (params->user_profile_id < EPGE_NV_MAX_NUM_USERS || params->user_profile_id == ALL_USER_ID)
    {
        switch (request_type)
        {
            case SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG:
                status = GetUiLangAndFrameJson(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG:
                status = GetAudioLangAndFrameJson(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG:
                status = GetSubtitleLanguage(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS:
                status = GetSubtitleStatus(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES:
                status = GetSubtitles(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_PARENTALRATING_THRESHOLD:
                status = GetParentalRatingThresholdAndFrameJson(json_resp);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME:
            case SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID:
            case SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID:
            case SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL:
                status = GetUserDisplayNameAndFrameJson(params->user_profile_id, request_type, json_resp);
                break;
            case SP_REF_USER_PROFILE_REQUEST_TYPE_USER_PREFERENCE_SUBTITLES:
                status = GetUserPreferenceSubtitleAndFrameJson(json_resp);
                break;
            default:
                VWSS_LOG_INFO(("Invalid Request Type: Not Allowed"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
        }
    }
    else
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse invalid user profile id %d", params->user_profile_id));
    }

    VWS_JSON_EndObject(json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Set_PR_Threshold
* Description   : gets the value from the JSON response and Stores in CARD/NVRAM
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_PR_Threshold(
    REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG parental_rating_threshold = 0;

    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context ctx;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!(json_item = VWSS_UTIL_InitSystemUtilJson(&ctx,
                                   (const char *)json_put_payload->payload)))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p",
                            json_put_payload->payload, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = ParseParentalRatingThresholdPayload(
                                    json_item, &parental_rating_threshold)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseParentalRatingThresholdPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetParentalRatingThreshold((UBYTE)parental_rating_threshold)))
        {
            VWSS_LOG_ERROR(("Set parental rating threshold failed"));
            break;
        }
    }while(FALSE);

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_item);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Update_Settings
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Update_Settings(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = ParsePayloadAndUpdateSettings(json_put_payload)))
    {
        VWSS_LOG_ERROR(("Update Settings is failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
void VWSS_SP_Ref_User_Profile_RegisterTMSSettingsChangedCB(UserProfileSettingsChangeTMSCallback callback)
{
    VWSS_LOG_FN_ENTRY();

    f_notifyTMSUPSettingsChange = callback;

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
}

static SYSTEM_STATUS ParseUserProfileAddPayload(uint8_t  *payload, REF_USER_PROFILE_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context ctx = NULL;

    VWSS_LOG_FN_ENTRY();

    if (!(json_item = VWSS_UTIL_InitSystemUtilJson(&ctx, (const char *)payload)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", payload, ctx));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    (const char *)USER_PROFILE_CLOUD_PROFILE_ID, (char *)params->cloud_profile_id, EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE)))
    {
        VWSS_LOG_ERROR(("Failed to read cloudProfileId"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    (const char *)USER_PROFILE_DISPLAY_NAME, (char *)params->user_name, EPGE_NV_MAX_USER_NAME)))
    {
        VWSS_LOG_ERROR(("Failed to read displayName"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    (const char *)USER_PROFILE_AVATAR_ID, (char *)params->avatar_id, EPGE_NV_MAX_AVATAR_ID)))
    {
        VWSS_LOG_ERROR(("Failed to read avatarId"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    (const char *)USER_PROFILE_AVATAR_MEDIA_URL, (char *)params->avatar_url, VWS_MAX_MEDIA_URI_LENGTH)))
    {
        VWSS_LOG_ERROR(("Failed to read avatarMediaUrl"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }
    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_item);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseUserProfileUpdatePayload(uint8_t  *payload, REF_USER_PROFILE_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context ctx;

    if (!(json_item = VWSS_UTIL_InitSystemUtilJson(&ctx, (const char *)payload)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", payload, ctx));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    USER_PROFILE_DISPLAY_NAME, (char *)params->user_name, EPGE_NV_MAX_USER_NAME)))
    {
        VWSS_LOG_ERROR(("Failed to read displayName"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    USER_PROFILE_AVATAR_ID, (char *)params->avatar_id, EPGE_NV_MAX_AVATAR_ID)))
    {
        VWSS_LOG_ERROR(("Failed to read avatarMediaUrl"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    USER_PROFILE_AVATAR_MEDIA_URL, (char *)params->avatar_url, VWS_MAX_MEDIA_URI_LENGTH)))
    {
        VWSS_LOG_ERROR(("Failed to read avatarMediaUrl"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }
    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_item);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

    return status;
}

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Add
* Description   : Add new user profile with the received information.
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Add(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    REF_USER_PROFILE_PARAMS user_payload = {0};
    NVRAM_USER              nv_user = {0};
    USHORT                  max_user = EPGE_NV_MAX_NUM_USERS;
    USHORT                  user_index = 1; /* Adding after default profile */
    BOOLEAN                 is_free_slot_found = FALSE;

    VWSS_LOG_FN_ENTRY();

    /**
     * 1. Parse the payload params (Mandatory: cloudProfileId, displayName, avatarMediaUrl)
     * 2. Return 403 when profile with cloudProfileId already present.
     * 3. Add after default profile so that default profile not disturbed.
     * 4. Add profile if cloudProfileId is empty in NVRAM, IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0])
     */
    if (!SYSTEM_STATUS_IS_OK(status = ParseUserProfileAddPayload(json_put_payload->payload, &user_payload)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Add: ParseUserProfileAddPayload failed, status:%d", status));
    }
    else if (TRUE == IsUserProfileItemAlreadyExist(user_payload.cloud_profile_id))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Add: Profile already exists, status:%d", status));
        status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
    }
    else
    {
        for (; user_index < max_user; user_index ++)
        {
            /* Check whether user profile entry is free by checking cloud_profile_id */
            if ((OK == STORAGE_API_GetUser((NVRAM_USER *)&nv_user, user_index)) &&
                (IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0])))
            {
                is_free_slot_found = TRUE;
                strcpy_s((char *)nv_user.user_name,
                    (rsize_t)EPGE_NV_MAX_USER_NAME,
                    (const char *)user_payload.user_name);
                if (EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE > 0)
                {
                    strcpy_s((char *)nv_user.cloud_profile_id,
                        (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                        (const char *)user_payload.cloud_profile_id);
                }
                if (EPGE_NV_MAX_AVATAR_ID > 0)
                {
                    strcpy_s((char *)nv_user.avatar_id,
                        (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                        (const char *)user_payload.avatar_id);
                }
                /* Puts the user data to NVRAM */
                if (OK != STORAGE_API_PutUser(&nv_user, user_index))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Add: Failed to update into NVRAM"));
                    status = VWSS_API_STATUS_ERROR;
                }
                else
                {
                    VWSS_LOG_INFO(("VWSS_SP_Ref_User_Profile_Add: Successfully updated into NVRAM"));
                    status = VWSS_API_STATUS_OK;

                    if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
                    {
                        if (OK == ENGAPIProfileUpdateAvatarImage(user_index, user_payload.avatar_url))
                        {
                            VWSS_LOG_INFO(("Request for Avatar image download success"));
                        }
                        else
                        {
                            VWSS_LOG_ERROR(("Failed to download Avatar image"));
                        }
                    }
                }
                break;
            }
        }

        if (is_free_slot_found == FALSE)
        {
            status = VWSS_API_STATUS_EXCEEDS_MAXIMUM_PROFILE_SUPPORT;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Update
* Description   : Update the user profile information.
* Parameters    : user_profile_id, json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Update(UBYTE user_profile_id, REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS           status = VWSS_API_STATUS_OK;
    REF_USER_PROFILE_PARAMS user_payload = {0};
    NVRAM_USER              nv_user = {0};

    VWSS_LOG_FN_ENTRY();

    /**
     * 1. Return 404 error when invalid/ALL_USER_ID user profile id passed (user_profile_id >= EPGE_NV_MAX_NUM_USERS)
     * 2. Parse the payload params (Mandatory: displayName, avatarMediaUrl).
     * 3. Return 404 if cloudProfileId is empty in NVRAM for non-default profile (since cloudProfileId won't be there for default profile).
     */
    if ((user_profile_id >= EPGE_NV_MAX_NUM_USERS) || (user_profile_id == ALL_USER_ID))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update: Invalid user_profile_id:%d", user_profile_id));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = ParseUserProfileUpdatePayload(json_put_payload->payload, &user_payload)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update: ParseUserProfileUpdatePayload failed, status:%X", status));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    /* Don't update for non-added profile by checking cloud_profile_id. Allowing default profile for update */
    else if ((OK != STORAGE_API_GetUser(&nv_user, user_profile_id)) ||
                (!IS_DEFAULT_PROFILE(user_profile_id) && (IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0]))))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update: Profile not valid"));
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }
    else
    {
        if (OK == STORAGE_API_GetUser((NVRAM_USER* )&nv_user, user_profile_id))
        {
            strcpy_s((char *)nv_user.user_name,
                (rsize_t)EPGE_NV_MAX_USER_NAME,
                (const char *)user_payload.user_name);

            if (EPGE_NV_MAX_AVATAR_ID > 0)
            {
                strcpy_s((char *)nv_user.avatar_id,
                    (rsize_t)EPGE_NV_MAX_AVATAR_ID,
                    (const char *)user_payload.avatar_id);
            }
            /* Puts the user data to NVRAM */
            if (OK != STORAGE_API_PutUser(&nv_user, user_profile_id))
            {
                VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update: Failed to update into NVRAM"));
                status = VWSS_API_STATUS_ERROR;
            }
            else
            {
                if (EPGE_NV_MAX_AVATAR_FILE_NAME > 0)
                {
                    if (OK == ENGAPIProfileUpdateAvatarImage(user_profile_id, user_payload.avatar_url))
                    {
                        VWSS_LOG_INFO(("Request for Avatar image download success"));
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("Failed to download Avatar image"));
                    }
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update: Failed to read from NVRAM"));
            status = VWSS_API_STATUS_ERROR;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Delete
* Description   : Delete the user profile.
* Parameters    : user_profile_id
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Delete(UBYTE user_profile_id)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    NVRAM_USER      nv_user = {0};

    VWSS_LOG_FN_ENTRY();

    /**
     * 1. Return 404 error when default/INVALID/ALL_USER_ID user profile id passed (user_profile_id >= EPGE_NV_MAX_NUM_USERS)
     * 2. Return 404 if cloudProfileId is empty in NVRAM for non-added profile.
     */

    /* Default user profile shouldn't be deleted */
    if (IS_DEFAULT_PROFILE(user_profile_id) || (user_profile_id >= EPGE_NV_MAX_NUM_USERS) || (user_profile_id == ALL_USER_ID))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Delete: Invalid user_profile_id:%d", user_profile_id));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    /* Don't delete non-added profile by checking cloud_profile_id */
    else if ((OK != STORAGE_API_GetUser(&nv_user, user_profile_id)) || (IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0])))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Delete: user_profile_id:%d Not found", user_profile_id));
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }
    /* nvram_index and userID are same here. Hence passing value of user_profile_id to both the params. */
    else if (OK != ENGAPIStorageRemoveUser(user_profile_id, user_profile_id))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Delete: Failed to Remove user_profile_id:%d", user_profile_id));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_FormJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the JSON for all available user user profiles information.
 *
 *  \param[IN]      json_resp - the JSON response
 *                  params - User profile params
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_All_FormJSONResponse(VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char user_id_str[VWS_TEMP_STRING_LENGTH_32B] = {0};
    NVRAM_USER nv_user = {0};
    USHORT user_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (json_resp == NULL || params == NULL)
    {
        VWSS_LOG_ERROR(("json_resp / request param is NULL"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        for (; user_index < EPGE_NV_MAX_NUM_USERS; user_index ++)
        {
            /* Send response for default profile and added profiles only */
            if ((OK == STORAGE_API_GetUser (&nv_user, user_index)) &&
                (IS_DEFAULT_PROFILE(user_index) || (!IS_EMPTY_CLOUD_PROFILE(nv_user.cloud_profile_id[0]))))
            {
                snprintf((char *)user_id_str, VWS_TEMP_STRING_LENGTH_32B, "%d", user_index);
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                            (json_resp, (const char *)USER_PROFILE_JSON_FIELD_USER_PROFILE_ID, (const char*)user_id_str)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = UpdateUserProfileSettings(json_resp, user_index)))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse: UpdateUserProfileSettings failed."));
                }
                else
                {
                    status = VWS_JSON_EndObject(json_resp);
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndArray(json_resp);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS UpdateUserProfileSettings(VWS_JSON_Context_t *json_resp, UBYTE user_profile_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    bool is_default_profile = IS_DEFAULT_PROFILE(user_profile_id);

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, USER_PROFILE_JSON_FIELD_USER_PROFILE_SETTINGS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    /* Form JSON field "displayName" */
    else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(user_profile_id,
                                                SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME, json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse GetUserDisplayNameAndFrameJson, displayName failed"));
    }
    /* Form JSON field "cloudProfileId" */
    else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(user_profile_id,
                                                SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID, json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse GetUserDisplayNameAndFrameJson, cloudProfileId failed"));
    }
    /* Form JSON field "avatarId" */
    else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(user_profile_id,
                                                SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID, json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse GetUserDisplayNameAndFrameJson, avatarId failed"));
    }
    /* Form JSON field "avatarMediaUrl" */
    else if (VWSS_API_STATUS_OK != (status = GetUserDisplayNameAndFrameJson(user_profile_id,
                                                SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL, json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse GetUserDisplayNameAndFrameJson, avatarMediaUrl failed"));
    }
    /* Form JSON field "isDefault" */
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(json_resp,
                        USER_PROFILE_JSON_FIELD_IS_DEFAULT, is_default_profile)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_All_FormJSONResponse Failed to append isDefault"));
    }
    else
    {
        status = VWS_JSON_EndObject(json_resp);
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
static SYSTEM_STATUS SetFavouriteServiceList(_in_ REF_LCN_LIST *lcn_list, _in_ USHORT array_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT fav_index = 0;
    USHORT max_fav = 0;

    VWSS_LOG_FN_ENTRY();

    if (((lcn_list + fav_index)->user_id < ENGAPIFavouritesMaxNumOfUsers()) &&
        (max_fav = ENGAPIFavouritesMaxNumOfFavServices()) > 0)
    {
        for (fav_index = 0; fav_index < max_fav; fav_index++)
        {
            if (fav_index < array_size)
            {
                fav_channels[fav_index].pseudo_ch = (lcn_list + fav_index)->chan_num;
                fav_channels[fav_index].user_id = (lcn_list + fav_index)->user_id;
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
       VWSS_LOG_ERROR((" FAILED : userID is greater than MaxNumOfUsers or max_fav is less than zero"));
    }
    if (status == VWSS_API_STATUS_OK)
    {
        status = Ref_UpdateFavouritesIntoDB(fav_channels);
        VWSS_LOG_INFO(("EXIT UpdateFavouritesIntoDB max_fav %d status %d", max_fav, status));
    }
    VWSS_LOG_FN_EXIT(status);
   return status;
}

/*****************************************************************************
* Function Name : SetLockChannelList
* Description   : An interface to add the Locked LCN's into DB
* Parameters    : lck_list, array_size
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS SetLockChannelList(_in_ USHORT *lcn_list, _in_ USHORT array_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_BLOCKED_CHANNEL lck_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {[0 ... (EPGE_NV_MAX_BLOCKED_SERVICES-1)] = {.pseudo_channel = ILLEGAL_CHANNEL_NUMBER}};
    USHORT idx = 0;
    USHORT max_lck = EPGE_NV_MAX_BLOCKED_SERVICES;

    VWSS_LOG_FN_ENTRY();

    if (max_lck < 0)
    {
        VWSS_LOG_ERROR((" FAILED : max_lck is less than zero"));
        status = VWSS_API_STATUS_ERROR;
        return status;
    }

    for (idx = 0; idx < max_lck; idx++)
    {
        if (idx < array_size)
        {
            lck_channels[idx].pseudo_channel = lcn_list[idx];
        }
        else
        {
            break;
        }
    }

    if (status == VWSS_API_STATUS_OK)
        status = UpdateLockedListIntoDB(lck_channels);
    VWSS_LOG_INFO(("EXIT UpdateFavouritesIntoDB max_blk %d status %d", max_lck, status));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : Ref_UpdateFavouritesIntoDB
* Description   : An interface to Set Favorites into DB
* Parameters    : fav_list
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS Ref_UpdateFavouritesIntoDB(_in_ NVRAM_FAVORITE_CHANNEL *fav_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("ENTRY Ref_UpdateFavouritesIntoDB"));

    /** TODO : change to EMD Adapter and DBS_Api in the next release */
    if (DP_API_STATUS_OK == (DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                (void *) fav_list, DBS_DB_FAVDB )))
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("EXIT Ref_UpdateFavouritesIntoDB status %d", status ));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : UpdateLockedListIntoDB
* Description   : An interface to update the Locked LCN's into DB
* Parameters    : lck_list
* Changes       :
* Returns       : VWSS_API_STATUS_OK / VWSS_API_STATUS_INVALID_PARAMETER
*****************************************************************************/
static SYSTEM_STATUS UpdateLockedListIntoDB(_in_ NVRAM_BLOCKED_CHANNEL *lck_list)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("ENTRY UpdateLockedListIntoDB"));

    if (DP_API_STATUS_OK == (DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                (void *) lck_list, DBS_DB_BLKDB )))
    {
        status = VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("EXIT UpdateLockedListIntoDB status %d", status ));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetLCNListFromServicetriplet
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS GetLCNListFromServicetriplet(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload, USER_PROFILE_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT array_index = 0;
    USHORT array_size = 0;
    SYSTEMUTIL_JSON_Item json = NULL;
    SYSTEMUTIL_JSON_Item json_put_array_item = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx;
    REF_LCN_LIST list[EPGE_NV_MAX_FAV_SERVICES] = {[0 ... (EPGE_NV_MAX_FAV_SERVICES-1)] = {ILLEGAL_CHANNEL_NUMBER, ILLEGAL_USER_ID}};
    USHORT  chan_num[EPGE_NV_MAX_FAV_SERVICES] = {ILLEGAL_CHANNEL_NUMBER};
    UBYTE **service_url_list = NULL;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT nvram_index = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return VWSS_API_STATUS_ERROR;
    }
    else if (!(json = SYSTEMUTIL_JSON_Parse((const char *)json_put_payload->payload, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_put_payload->payload, sysutil_ctx));
        return VWSS_API_STATUS_ERROR;
    }

    /*Expecting the payload as a list []*/
    if (SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY != SYSTEMUTIL_JSON_Item_GetType(json))
    {
        if (json != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(json);
            json = NULL;
        }

        VWS_ctxRelease();
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (OK == STORAGE_API_GetFavoriteList(fav_channels))
    {
        for (; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
        {
            if (fav_channels[nvram_index].user_id == path_params->user_profile_id )
            {
                fav_channels[nvram_index].user_id = ILLEGAL_USER_ID;
                fav_channels[nvram_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            }
         }

        array_size = SYSTEMUTIL_JSON_Array_GetSize(json);

        if (array_size != 0)
        {
            service_url_list = (UBYTE **) VWS_alloc(array_size * sizeof(UBYTE *));
            if (service_url_list != NULL)
            {
                for (array_index = 0; array_index < array_size; array_index++)
                {
                    json_put_array_item = SYSTEMUTIL_JSON_Array_GetItem(json,array_index);
                    if (!json_put_array_item)
                    {
                        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Array_GetItem Failed for favorite Channel Payload"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    else if (NULL == (service_url_list[array_index] = (unsigned char*)SYSTEMUTIL_JSON_Item_GetString(json_put_array_item)))
                    {
                        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed for channelId"));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }

                if (status == VWSS_API_STATUS_OK)
                {
                    if (DP_API_STATUS_OK == DPPService_API_GetLCNListFromServiceTripletStringList(service_url_list,array_size, chan_num))
                    {
                        for (nvram_index = 0,array_index = 0; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
                        {
                            if(array_index < array_size)
                            {
                                if( ( fav_channels[nvram_index].user_id == (UBYTE)ILLEGAL_USER_ID  )
                                                && fav_channels[nvram_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER  )
                                {
                                    if ((chan_num[array_index] != 0) && (chan_num[array_index] != ILLEGAL_CHANNEL_NUMBER))
                                    {
                                       /* Assign the valid channel numbers  retrieved from the db */
                                       fav_channels[nvram_index].user_id = path_params->user_profile_id;
                                       fav_channels[nvram_index].pseudo_ch = chan_num[array_index];
                                       ++array_index;
                                    }
                                    else
                                    {
                                        /* We got an illegal channel number or the channel number is not present in db */
                                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                                        VWSS_LOG_ERROR(("Invalid Payload or Invalid channel Number"));
                                        break;
                                    }
                                }
                            }
                            else
                            {   /*all are done*/
                                status == VWSS_API_STATUS_OK;
                                break;
                            }
                        }
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("DPPService_API_GetLCNListFromServiceTripletStringList Failed "));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                VWS_free(service_url_list);
                service_url_list = NULL;
            }
            else
            {
                VWSS_LOG_ERROR(("VWS_alloc failed for service_triplet_sql_stmt!! size[%d]", (array_size * sizeof(UBYTE *)) ));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }

        if ( status == VWSS_API_STATUS_OK )
        {
            if (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)fav_channels, DBS_DB_FAVDB))
            {
                VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to commit the favourite_list DB"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed get the Favourite Lits from Storage API"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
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
* Function Name : ParseLockPayoadAndGetLCNList
* Description   : parse payload and get the Locked LCN list
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS ParseLockPayoadAndGetLCNList(SYSTEMUTIL_JSON_Item root, ULONG count, USHORT *lcn_list)
{
    UBYTE **service_list = NULL;
    USHORT  chan_num[EPGE_NV_MAX_FAV_SERVICES] = {ILLEGAL_CHANNEL_NUMBER};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT idx = 0;
    SYSTEMUTIL_JSON_Item lockchannel_root = NULL;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    uint8_t time_Lckd = false;

    VWSS_LOG_FN_ENTRY();

    service_list = (UBYTE **) VWS_alloc(count * sizeof(UBYTE *));

    if (service_list == NULL)
    {
        VWSS_LOG_ERROR(("VWS_alloc failed for service_list"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!(lockchannel_root = VWS_alloc(sizeof(SYSTEMUTIL_JSON_Item))))
    {
        VWSS_LOG_ERROR(("VWS_calloc failed for media_root Item"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetItemValueFromJSON(root,
            USER_PROFILE_LOCKEDCHANNELS, (void *)lockchannel_root)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed to get the LockedChannels list"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (count != SYSTEMUTIL_JSON_Array_GetSize(*(SYSTEMUTIL_JSON_Item *)lockchannel_root))
    {
        VWSS_LOG_ERROR(("Count and array size MisMatched"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    for (idx = 0; idx < count; idx++)
    {
        service_list[idx] = (UBYTE *) VWS_alloc(VWS_TEMP_STRING_LENGTH_32B);
        if (!service_list[idx])
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        if (!(json_item = SYSTEMUTIL_JSON_Array_GetItem(*(SYSTEMUTIL_JSON_Item *)lockchannel_root, idx)))
        {
            VWSS_LOG_ERROR(("JSON ITEM INDEX[%hu] NOT FOUND.. ", idx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                USER_PROFILE_LOCKEDCHID, service_list[idx])))
        {
            VWSS_LOG_ERROR(("PARAM \"channel\" is not passed"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetBooleanValueFromJSON(json_item,
                                USER_PROFILE_LOCKED_ISTIMELOCK, &time_Lckd)))
        {
            VWSS_LOG_ERROR(("FormPPMApiString Failed for media uri"));
            status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            break;
        }
        else if (time_Lckd == true)
        {
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            break;
        }
        else
        {
            //Do Nothing.
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
        if (DP_API_STATUS_OK == DPPService_API_GetLCNListFromServiceTripletStringList(service_list, count, chan_num))
        {
            for (idx = 0; idx < count; idx++)
            {
                if ((chan_num[idx] != 0) &&
                        (chan_num[idx] != ILLEGAL_CHANNEL_NUMBER))
                {
                    /* Assign the valid channel numbers  retrieved from the db */
                    lcn_list[idx] = chan_num[idx];
                }
                else
                {
                    /* We got an illegal channel number or the channel number is not present in db */
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    VWSS_LOG_ERROR(("Invalid Payload or Invalid channel Number"));
                    break;
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR(("DPPService_API_GetLCNListFromServiceTripletStringList Failed "));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

Exit:
    /*Deallocation*/
    if (service_list)
    {
        for (idx = 0; idx < count; idx++)
        {
            if (service_list[idx])
            {
                VWS_free(service_list[idx]);
                service_list[idx] = NULL;
            }
        }

        VWS_free(service_list);
        service_list = NULL;
    }

    if (lockchannel_root)
    {
        VWS_free(lockchannel_root);
        lockchannel_root = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetLockLCNListFromServiceList
* Description   : parse the JSON payload, fetch service list, convert to LCN
*                 and Stores in DB
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS GetLockLCNListFromServiceList(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    USHORT  lcn_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {[0 ... (EPGE_NV_MAX_BLOCKED_SERVICES-1)] = ILLEGAL_CHANNEL_NUMBER};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG count = 0;
    SYSTEMUTIL_JSON_Item root = NULL;
    SYSTEMUTIL_CTX_Context ctx;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_ctxGet(&ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", VWSS_API_STATUS_ERROR));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!(root = SYSTEMUTIL_JSON_Parse((const char *)json_put_payload->payload, ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_put_payload->payload, ctx));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (VWSS_API_STATUS_OK !=  VWSS_UTIL_GetItemValueFromJSON(root, USER_PROFILE_LOCKEDCOUNT, (void *)&count))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed to get the count"));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        goto Exit;
    }

    if (count &&
        (VWSS_API_STATUS_OK != (status = ParseLockPayoadAndGetLCNList(root, count, lcn_list))))
    {
        goto Exit;
    }

    if ((status == VWSS_API_STATUS_OK) &&
        (VWSS_API_STATUS_OK != (status = SetLockChannelList(lcn_list, count))))
    {
        VWSS_LOG_ERROR(("UpdateLockedListIntoDB Failed "));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    if (root)
    {
        SYSTEMUTIL_JSON_Item_Delete(root);
        root = NULL;
    }
    VWSS_UTIL_TermSystemUtilJson(&ctx);
    VWSS_LOG_FN_EXIT(status);
    return status;

}

static SYSTEM_STATUS GetParentalRatingThreshold(UBYTE *rating)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR; /* 500 INT_SERVER_ERROR */
    UBYTE       max_rating  = CLIENT_GetMaxParentalRatingValue();
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STORAGE_PARENTAL_SETTINGS parental_settings = {0};
#ifdef ALIGN_WITH_OVP
    USHORT ivp_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT card_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT size = MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE;
    USHORT loop_index = 0;
    STATUS client_ret_status = ERROR;
#endif /* ALIGN_WITH_OVP */

    VWSS_LOG_FN_ENTRY();

    if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
    {
        if (OK == (status =  STORAGE_API_GetParentalSettings(&parental_settings)))
        {
            *rating = parental_settings.parental_rating;
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        gca_status = APICaUserGetParentalRating(CA_SUPER_USER_ID, rating);
        if (gca_status == GCA_OK)
        {
            status = VWSS_API_STATUS_OK;
        }
        else if (gca_status == GCA_CARD_NOT_INSERTED || gca_status == GCA_CARD_ERROR
            || gca_status == GCA_CARD_NOT_VALID || gca_status == GCA_CARD_NOT_READY_YET)
        {
            /* If Card related error, then send 403 CA_ERROR */
            status = VWSS_API_STATUS_CA_ERROR;
            VWSS_LOG_ERROR(("Getting Parental rating threshold from CA got Failed "));
        }
    }

    if (*rating > max_rating)
    {
        *rating = max_rating;
    }

#ifdef ALIGN_WITH_OVP
    if(status == VWSS_API_STATUS_OK)
    {
        client_ret_status = CLIENT_GetIvpParentalMappingTable((USHORT *)ivp_parental_values, (USHORT *)card_parental_values, &size);
        if((client_ret_status == OK) && size)
        {
            for(loop_index = 0;loop_index < size; loop_index++)
            {
                if(card_parental_values[loop_index] == *rating)
                {
                    *rating = (UBYTE) ivp_parental_values[loop_index];
                    VWSS_LOG_INFO(("parental rating threshold set [%u] ",*rating));
                    break;
                }
            }
        }
    }
#endif /* ALIGN_WITH_OVP */


    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetParentalRatingThresholdAndFrameJson
 *****************************************************************************/
 /*!
 *  \brief          An interface to get ParentalRatingThreshold from storage api
 *
 *  \param[IN]     json_resp - JSON response
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The data is available
 *
 *****************************************************************************/
static SYSTEM_STATUS GetParentalRatingThresholdAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR; /* 500 INT_SERVER_ERROR */
    UBYTE       rating = 0;

    VWSS_LOG_FN_ENTRY();
    if (VWSS_API_STATUS_OK == (status = GetParentalRatingThreshold(&rating)))
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp, USER_PROFILE_PARENTAL_THRESHOLD, (uint32_t) rating);
    }
    else if (VWSS_API_STATUS_CA_ERROR == status)
    {
        /*Discarding JSON field addition in case of card errors*/
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        /*Lint warning*/
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetUserDisplayNameAndFrameJson
 *****************************************************************************/
 /*!
 *  \brief          An interface to get UserDisplayName from storage api
 *
 *  \param[IN]      user id
 *  \param[IN]     JSON response
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The data is available
 *
 *****************************************************************************/
static SYSTEM_STATUS GetUserDisplayNameAndFrameJson(_in_ USHORT user_id,
                        _in_ SP_REF_USER_PROFILE_REQUEST_TYPE request_type, VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    UBYTE           display_name[EPGE_NV_MAX_USER_NAME] = {0};
    USER            user = {0};

    VWSS_LOG_FN_ENTRY();

    if (CLIENT_IsUserProfileEnabled() && user_id != ALL_USER_ID)
    {
        if (OK != ENGAPIStorageGetUser(user_id, &user))
        {
            VWSS_LOG_ERROR(("ENGAPIStorageGetUser Failed "));
        }
        else
        {
            strcpy_s((char *)display_name, EPGE_NV_MAX_USER_NAME, (const char*)user.userName);
            status = VWSS_API_STATUS_OK;
        }
    }
    else /* default user id, if profiles are not enabled */
    {
        if (OK != CLIENT_GetDefaultFavUserName(user_id, display_name))
        {
            /* Invalid user index or ALL_USER_ID */
            strcpy_s((char *)display_name, EPGE_NV_MAX_USER_NAME, (const char*)DEFAULT_USER_NAME);
        }
        status = VWSS_API_STATUS_OK;
    }

    if (status == VWSS_API_STATUS_OK)
    {
        switch (request_type)
        {
            case SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID:
                VWS_Format_String_Property_To_JSON(json_resp, (const char *)USER_PROFILE_CLOUD_PROFILE_ID, (const char*) user.cloud_profile_id);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID:
                VWS_Format_String_Property_To_JSON(json_resp, (const char *)USER_PROFILE_AVATAR_ID, (const char*) user.avatar_id);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL:
                VWS_Format_String_Property_To_JSON(json_resp, (const char *)USER_PROFILE_AVATAR_MEDIA_URL, (const char*) user.avatar_url);
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME:
                VWS_Format_String_Property_To_JSON(json_resp, (const char *)USER_PROFILE_DISPLAY_NAME, (const char*) display_name);
                break;

            default:
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Unknown request_type[%d] IN GetUserDisplayNameAndFrameJson", request_type));
                break;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetUiLangAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    UBYTE ui_lang[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if (OK  == STORAGE_API_GetGeneralSettings(&nvramData))
    {
        strncpy((char *)ui_lang, (const char *)nvramData.box_language.lang, sizeof(nvramData.box_language.lang));
        VWS_Format_String_Property_To_JSON(json_resp, USER_PROFILE_UI_LANG, (const char *)ui_lang);
    }
    else
    {
        VWSS_LOG_ERROR((" FAILED IN STORAGE_API_GetCustomOSDSettings"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioLangAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    ISO639 audio_lang = {{0}};
    UBYTE audio_language[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_AUDIO,
             PREF1_LANG, &audio_lang))
    {
        status = VWSS_API_STATUS_OK;

        strncpy_s((char *)audio_language, LANG_CODE_STR_LEN+1,
                    (const char *)audio_lang.lang, sizeof(audio_lang.lang));

        VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_AUDIO_LANG, (const char *)audio_language);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSubtitleLanguage(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    ISO639 subtitle_lang = {{0}};
    UBYTE subtitle_language[LANG_CODE_STR_LEN+1] = {0};

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_SUBTITLE,
             PREF1_LANG, &subtitle_lang))
    {
        status = VWSS_API_STATUS_OK;

        strncpy_s((char *)subtitle_language, LANG_CODE_STR_LEN+1,
            (const char *)subtitle_lang.lang, sizeof(subtitle_lang.lang));

        VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_SUBTITLE_LANG, (const char *)subtitle_language);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSubtitleStatus(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE subtitle_status = 0;

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIStorageGetSubtitlePreference((SUBTITLE_USER_PREF *)&subtitle_status))
    {
        status = VWSS_API_STATUS_OK;

        VWS_Format_Bool_Property_To_JSON(json_resp,
                        USER_PROFILE_SUBTITLE_STATUS, subtitle_status);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSubtitles(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE subtitle_type = 0;
    BOOLEAN hoh_status = false;

    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIStorageGetSubtitleTypePreference((SUBTITLE_TYPE_PREF *)&subtitle_type))
    {
        status = VWSS_API_STATUS_OK;

        if ((SUB_TYPE_HARD_OF_HEARING_PREFERRED == subtitle_type)||
            (SUB_TYPE_HARD_OF_HEARING_ONLY == subtitle_type))
        {
            hoh_status = true;
        }

        VWS_Format_Bool_Property_To_JSON(json_resp,
                                USER_PROFILE_SUBTITLES, hoh_status);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
* Function Name : ParsePayloadAndUpdateSettings
* Description   : parse the JSON payload, fetch setting parameters and
                            update
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS GetUserPreferenceSubtitleAndFrameJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    int32_t subtitle_user_preference = 0;
    VWSS_LOG_FN_ENTRY();

    if(OK == ENGAPIStorageGetSubtitlePreference((SUBTITLE_USER_PREF *)&subtitle_user_preference))
    {
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO((" subtitle_user_preference=%d ",subtitle_user_preference));

        if(subtitle_user_preference==PREF_ENABLE_NONE)
        {
                VWS_Format_String_Property_To_JSON(json_resp,
                                USER_PROFILE_USER_PREFERENCE_SUBTITLES, "none");
        }
        else if(subtitle_user_preference==PREF_ENABLE_SUBTITLE)
        {
                VWS_Format_String_Property_To_JSON(json_resp,
                                USER_PROFILE_USER_PREFERENCE_SUBTITLES, "subtitle");
        }
        else if(subtitle_user_preference==PREF_ENABLE_CLOSED_CAPTION)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                            USER_PROFILE_USER_PREFERENCE_SUBTITLES, "closed_caption");
        }
        else if(subtitle_user_preference==PREF_ENABLE_SUB_CLOSED_CAPTION)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                            USER_PROFILE_USER_PREFERENCE_SUBTITLES, "subtitle_or_closed_caption");
        }
        else
        {
            VWSS_LOG_INFO(("user subtitle preference is none of the above"));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;

}

/*****************************************************************************
* Function Name : ParsePayloadAndUpdateSettings
* Description   : parse the JSON payload, fetch setting parameters and
                            update
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
static SYSTEM_STATUS ParsePayloadAndUpdateSettings(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE ui_lang[LANG_CODE_STR_LEN+1] = {0};
    ISO639 audio_lang = {{0}};
    ISO639 subt_lang = {{0}};
    UBYTE subtitle_status = 0;
    SUBTITLE_USER_PREF user_preference_subtitle = 0;
    UBYTE subtitle_type = 0;
    REF_USER_PROFILE_SETTINGS current_settings = {{0}};
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_CTX_Context ctx;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!(json_item = VWSS_UTIL_InitSystemUtilJson(&ctx,
                                   (const char *)json_put_payload->payload)))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p",
                            json_put_payload->payload, ctx));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Parse and Set uiLanguage */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifyUiLangPayload(
                                    json_item, ui_lang)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifyUiLangPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetUiLang(ui_lang,
                                            &current_settings)))
        {
            VWSS_LOG_ERROR(("Set Ui Language failed"));
            break;
        }

        /* Parse and Set audioLanguage */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifyAudioLangPayload(
                                    json_item, audio_lang.lang)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifyAudioLangPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetAudioLang(&audio_lang,
                                                &current_settings)))
        {
            VWSS_LOG_ERROR(("Set audioLanguage failed"));
            break;
        }

        /* Parse and Set subtitleLanguage */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifySubtLangPayload(
                                    json_item, subt_lang.lang)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifySubtLangPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetSubtitleLang(&subt_lang,
                                                &current_settings)))
        {
            VWSS_LOG_ERROR(("Set subtitleLanguage failed"));
            break;
        }

        /* Parse and Set presentSubtitle */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifySubtStatusPayload(
                                    json_item, &subtitle_status)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifySubtStatusPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetSubtitleStatus(&subtitle_status,
                                                &current_settings)))
        {
            VWSS_LOG_ERROR(("Set presentSubtitle failed"));
            break;
        }

        /* Parse and Set subtitle type */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifySubtTypePayload(
                                    json_item, &subtitle_type)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifySubtTypePayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetSubtitleType(&subtitle_type,
                                                &current_settings)))
        {
            VWSS_LOG_ERROR(("Set subtitles failed"));
            break;
        }

        /* Parse and Set present UserPreferenceSubtitle */
        if (!SYSTEM_STATUS_IS_OK(status = ParseAndVerifyUserPrefSubtPayload(
                                    json_item, &user_preference_subtitle)))
        {
            if (status != VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
            {
                VWSS_LOG_ERROR(("ParseAndVerifyUserPrefSubtPayload failed"));
                break;
            }
        }
        else if (!SYSTEM_STATUS_IS_OK(status = SetUserPreferenceSubtitle(&user_preference_subtitle,
                                                &current_settings)))
        {
            VWSS_LOG_ERROR(("Set UserPreferenceSubtitle failed"));
            break;
        }
    } while (FALSE);

    if (status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
    {
        status = VWSS_API_STATUS_OK;
    }

    if (!(SYSTEM_STATUS_IS_OK(status)) &&
        (!(SYSTEM_STATUS_IS_OK(ResetCurrentSettings(&current_settings)))))
    {
        VWSS_LOG_ERROR(("Reverting back Old User Profile Settings failed"));
    }

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_item);
    VWSS_UTIL_TermSystemUtilJson(&ctx);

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

#ifndef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if (!SYSTEM_STATUS_IS_OK( DBS_API_DisableAllEITScheduleInfo()))
    {
        VWSS_LOG_ERROR(("DBS_API_DisableAllEITScheduleInfo is failed "));
        status = ERROR;
    }
    else if (OK != (status = STREAMSTATE_GetCurrentLiveLocator(&current_loc)))
#else
    if (OK != (status = STREAMSTATE_GetCurrentLiveLocator(&current_loc)))
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/
    {
        VWSS_LOG_ERROR(("STREAMSTATE_GetCurrentLiveLocator is failed "));
    }
    else if (OK != (status = APIDisableEitService(&(current_loc.loc.srv_ref), EIT_PF)))
    {
        VWSS_LOG_ERROR(("APIDisableEitService is failed "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : RecollectScheduleInfo
* Description   : Disable EIT schedule info Recollects the schedule information
* Parameters    : language ISO code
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

#ifndef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
            if (OK == (status = APICommenceScheduleOrder()))
            {
                DBS_API_EnableAllEITScheduleInfo();
                APIFinishScheduleOrder();
            }
#else
            DBS_API_NotifyLangUpdateToClient();
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/
        }
    }

    status = APISetOSDLanguage(&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APISetOSDLanguage status =%d]",status));

    status = APPMGRSetISO639Language(&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APPMGRSetISO639Language status =%d]",status));

    status = APICaLanguageSetCurrent((CA_ISO639*)&box_language);
    VWSS_LOG_INFO(("RecollectScheduleInfo [APICaLanguageSetCurrent status =%d]",status));
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    NotifyDBStatusUpdate((char *)box_language.lang);
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

    VWSS_LOG_FN_EXIT(OK);
}

/*****************************************************************************
* Function Name : ParseAndVerifyUiLangPayload
* Description       : Gets the value from the JSON payload and calls the
                                regarding storage util functions to store the values
* Parameters     : json payload
* Returns           : VWSS_API_STATUS_OK / Error
*****************************************************************************/
static SYSTEM_STATUS ParseAndVerifyUiLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *ui_lang)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_available = false;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                USER_PROFILE_UI_LANG,
                                (void *)ui_lang)))
    {

        if ((!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_IsLangCodeAvailable(ui_lang, &is_available)))
                || false == is_available)
        {
            VWSS_LOG_ERROR(("Not supported UI lang"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("ui lang info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : SetUiLang
* Description       : Gets the value from the JSON payload and calls the
                                regarding storage util functions to store the values
* Parameters     : json payload
* Returns           : VWSS_API_STATUS_OK / Error
*****************************************************************************/
static SYSTEM_STATUS SetUiLang(UBYTE *ui_lang,
                            REF_USER_PROFILE_SETTINGS *current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NVRAM_GENERAL_SETTINGS gen_settings = {0};
    uint8_t lang_index=0;
    int str_diff = EOK;
#ifdef ALIGN_WITH_OVP
    BOOLEAN sync_flag_reset = FALSE;
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif
    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG))
        {
            VWSS_LOG_INFO(("RESET Flag is SET"));
            memcpy_s((void *)gen_settings.box_language.lang,
                    (rsize_t)LANG_CODE_STR_LEN,
                    (const void *)current_settings->ui_language, (rsize_t)LANG_CODE_STR_LEN);

        }
        else
        {
            VWSS_LOG_INFO(("RESET Flag is NOT SET"));

            if (OK == STORAGE_API_GetGeneralSettings(&gen_settings))
            {
                if (ERR_IS_OK(strcmp_s((const char *)ui_lang,
                            LANG_CODE_STR_LEN,
                            (const char *)gen_settings.box_language.lang,
                            (int *)&str_diff)) && (!str_diff))
                {
                    VWSS_LOG_INFO(("Already ui lang set to %s", ui_lang));
                    break;
                }

                strcpy_s((char *)current_settings->ui_language,
                            LANG_CODE_STR_LEN,
                            (const char *)gen_settings.box_language.lang);

                for (lang_index = 0; lang_index < LANG_CODE_STR_LEN; lang_index++)
                {
                    gen_settings.box_language.lang[lang_index] = ui_lang[lang_index];
                }

                /* Notify the language change to TMS */
                if(f_notifyTMSUPSettingsChange != NULL)
                {
                    f_notifyTMSUPSettingsChange(BOX_LANGUAGE, &gen_settings.box_language);
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get current ui lang"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (OK != STORAGE_API_PutGeneralSettings(&gen_settings))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("UI lang failed to set to %s",
                            gen_settings.box_language.lang));
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG);
#ifdef FEATURE_ANALYTICS_LOGGER
            NotifyUILanguageChange(gen_settings.box_language.lang);
#endif
        }
#ifdef ALIGN_WITH_OVP
        else
        {
            /*UI language was re-set, we need to clear the sync flag also.*/
            sync_flag_reset = TRUE;
        }
        if(VWSS_API_STATUS_OK == status && !VWS_NWM_IsConnected(FALSE) &&
            ((cloud_sync_flag & E_NV_GSEX_CS_UI_LANG_BIT_MASK) > 0))
        {/*update cloud sync flag*/
            if( OK !=STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_UI_LANG_BIT_MASK,sync_flag_reset))
            {
                VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for UI language."));
            }
        }
#endif
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        if(status == VWSS_API_STATUS_OK)
        {
            ENGAPIMGWClientNotifyLangChange();
        }
#endif
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        /*  Set Preferred SI lang only after FTI is done and on box language change */
        if(TRUE == ENGAPIStorageIsSetupDone())
        {
            MHSI_API_SetPreferredSILang((const char *)gen_settings.box_language.lang);
        }
#endif
#ifdef FEATURE_EPG_ADS
        /* Set Preferred lang only after FTI is done and on box language change to dynamiclite */
        if(TRUE == ENGAPIStorageIsSetupDone())
        {
            DLAPISetEPGLangauge(&gen_settings.box_language);
        }
#endif /* FEATURE_EPG_ADS */
        /* The below function moved from above to here  to make sure the laungauge is updated in NVRAM
                   before any client is getting language from NVRAM */
        RecollectScheduleInfo(gen_settings.box_language);

    }while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAndVerifyAudioLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *audio_lang)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_available = false;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                USER_PROFILE_AUDIO_LANG,
                                (void *)audio_lang)))
    {

        if ((!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_IsLangCodeAvailable(audio_lang, &is_available)))
                || false == is_available)
        {
            VWSS_LOG_ERROR(("Not supported audio lang"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("audio lang info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetAudioLang(ISO639 *new_audio_lang,
                    REF_USER_PROFILE_SETTINGS* current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ISO639 cur_audio_lang = {{0}};
    int str_diff = EOK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG))
        {
            VWSS_LOG_INFO(("RESET Flag is SET"));
            memcpy_s((void*)new_audio_lang->lang, (rsize_t)LANG_CODE_STR_LEN,
                (const void *)current_settings->audio_lang, (rsize_t)LANG_CODE_STR_LEN);

        }
        else
        {
            if (OK == ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_AUDIO,
                                PREF1_LANG, &cur_audio_lang))
            {
                if (ERR_IS_OK(strcmp_s((const char *)new_audio_lang->lang,
                            LANG_CODE_STR_LEN, (const char *)cur_audio_lang.lang,
                            (int *)&str_diff)) && (!str_diff))
                {
                    VWSS_LOG_INFO(("Already Audio lang set to %s", cur_audio_lang.lang));
                    break;
                }

                strcpy_s((char *)current_settings->audio_lang, LANG_CODE_STR_LEN+1,
                            (const char *)cur_audio_lang.lang);
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get current Audio lang"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (OK != ENGAPIStorageSetPreferenceLanguage(LANG_TYPE_AUDIO,
                    PREF1_LANG, new_audio_lang))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Subt lang failed to set %s", new_audio_lang->lang));
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG);
        }
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAndVerifySubtLangPayload(
                                        SYSTEMUTIL_JSON_Item json_item,
                                        _out_ UBYTE *subt_lang)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    BOOLEAN is_available = false;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                USER_PROFILE_SUBTITLE_LANG,
                                (void *)subt_lang)))
    {
        if ((!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_IsLangCodeAvailable(subt_lang, &is_available)))
                || false == is_available)
        {
            VWSS_LOG_ERROR(("Not supported subt lang"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("subt lang info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetSubtitleLang(ISO639 *new_subt_lang,
                    REF_USER_PROFILE_SETTINGS* current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ISO639 cur_subt_lang = {{0}};
    int str_diff = EOK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG))
        {
            VWSS_LOG_INFO(("RESET Flag is SET"));
            memcpy_s((void*)new_subt_lang->lang, (rsize_t)LANG_CODE_STR_LEN,
                (const void *)current_settings->sub_lang, (rsize_t)LANG_CODE_STR_LEN);
        }
        else
        {
            if (OK == ENGAPIStorageGetPreferenceLanguage(LANG_TYPE_SUBTITLE,
                                PREF1_LANG, &cur_subt_lang))
            {
                if (ERR_IS_OK(strcmp_s((const char *)new_subt_lang->lang,
                            LANG_CODE_STR_LEN, (const char *)cur_subt_lang.lang,
                            (int *)&str_diff)) && (!str_diff))
                {
                    VWSS_LOG_INFO(("Already Subt lang set to %s", cur_subt_lang.lang));
                    break;
                }

                strcpy_s((char *)current_settings->sub_lang, LANG_CODE_STR_LEN+1,
                            (const char *)cur_subt_lang.lang);
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get current Subt lang"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (OK != ENGAPIStorageSetPreferenceLanguage(LANG_TYPE_SUBTITLE,
                    PREF1_LANG, new_subt_lang))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Subt lang failed to set %s", new_subt_lang->lang));
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG);
        }
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAndVerifySubtStatusPayload(
                    SYSTEMUTIL_JSON_Item json_item, UBYTE *subtitle_status)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(json_item,
                                    USER_PROFILE_SUBTITLE_STATUS,
                                    (void *)subtitle_status)))
    {
        VWSS_LOG_INFO(("present subt info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetSubtitleStatus(UBYTE *subtitle_status,
                        REF_USER_PROFILE_SETTINGS *current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS))
        {
            VWSS_LOG_INFO(("RESET Flag is SET for Subtitle Status"));
            *subtitle_status = current_settings->subtitle_status;
        }
        else
        {
            if (OK == ENGAPIStorageGetSubtitlePreference(
                        (SUBTITLE_USER_PREF *)&current_settings->subtitle_status))
            {
                if (*subtitle_status == current_settings->subtitle_status)
                {
                    VWSS_LOG_INFO(("Already Subt Status set to %d", *subtitle_status));
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get present subtitles"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (OK != ENGAPIStorageSetSubtitlePreference(*subtitle_status))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Subt Status failed to set %d", *subtitle_status));
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS);
        }
    }while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseAndVerifySubtTypePayload(
            SYSTEMUTIL_JSON_Item json_item, UBYTE *subtitle_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetBooleanValueFromJSON(json_item,
                                USER_PROFILE_SUBTITLES, (void *)subtitle_type)))
    {
        VWSS_LOG_INFO(("subtitles info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetSubtitleType(UBYTE *subtitle_type,
                        REF_USER_PROFILE_SETTINGS *current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES))
        {
            VWSS_LOG_INFO(("RESET Flag is SET"));
            *subtitle_type = current_settings->subtitle_type;
        }
        else
        {
            if (OK == ENGAPIStorageGetSubtitleTypePreference(
                        (SUBTITLE_TYPE_PREF *)&current_settings->subtitle_type))
            {
                (current_settings->subtitle_type == SUB_TYPE_HARD_OF_HEARING_PREFERRED)?\
                    (current_settings->subtitle_type = true):\
                    (current_settings->subtitle_type = false);

                if (*subtitle_type == current_settings->subtitle_type)
                {
                    VWSS_LOG_INFO(("Already Subt Type set to %d", *subtitle_type));
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get subtitles type"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        (true == *subtitle_type)?(*subtitle_type = SUB_TYPE_HARD_OF_HEARING_PREFERRED):\
                                (*subtitle_type = SUB_TYPE_NORMAL_PREFERRED);

        if (OK != ENGAPIStorageSetSubtitleTypePreference(*subtitle_type))
        {
            VWSS_LOG_ERROR(("Subt Type failed to set %d", *subtitle_type));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES);
        }
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ParseParentalRatingThresholdPayload(
                    SYSTEMUTIL_JSON_Item json_item, ULONG *parentalRating_threshold)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    /* payload expected Ex: { "parentalRatingThreshold": 10 }
     */
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetItemValueFromJSON(json_item,
                                    USER_PROFILE_PARENTAL_THRESHOLD,
                                    (void *)parentalRating_threshold)))
    {
        VWSS_LOG_INFO(("parental rating threshold info not available in payload"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetParentalRatingThreshold(UBYTE rating)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR; /* 500 INT_SERVER_ERROR */
    GCA_STATUS  gca_status  = GCA_NOT_SUPPORTED;
    STORAGE_PARENTAL_SETTINGS parental_settings = {0};
#ifdef ALIGN_WITH_OVP
    USHORT ivp_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT card_parental_values[MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE] = {0};
    USHORT size = MAX_VWS_PARENTAL_MAPPING_TABLE_SIZE;
    USHORT loop_index = 0;
    STATUS client_ret_status = ERROR;
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif /* ALIGN_WITH_OVP */

    VWSS_LOG_FN_ENTRY();

#ifdef ALIGN_WITH_OVP
    client_ret_status = CLIENT_GetIvpParentalMappingTable((USHORT *)ivp_parental_values, (USHORT *)card_parental_values, &size);
    if((client_ret_status == OK) && size)
    {
        for(loop_index = 0;loop_index < size; loop_index++)
        {
            if(ivp_parental_values[loop_index] == rating)
            {
                rating = (UBYTE)card_parental_values[loop_index];
                VWSS_LOG_INFO(("parental rating threshold set [%u] ",rating));
                break;
            }
        }
    }
#endif /* ALIGN_WITH_OVP */

    if (CLIENT_AreUserRestrictionsManagedByMW() == TRUE)
    {
        parental_settings.parental_rating = rating;
        if (OK == (status =  STORAGE_API_PutParentalSettings(&parental_settings)))
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("parental rating threshold set is success with NVRAM "));
        }
    }
    else
    {
        gca_status = APICaUserSetParentalRating(CA_SUPER_USER_ID, rating);
        if (gca_status == GCA_OK)
        {
            status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("parental rating threshold set is success with Verifier "));
        }
        else if (gca_status == GCA_CARD_NOT_INSERTED || gca_status == GCA_CARD_ERROR
            || gca_status == GCA_CARD_NOT_VALID || gca_status == GCA_CARD_NOT_READY_YET)
        {
            /* If Card related error, then send 403 CA_ERROR */
            status = VWSS_API_STATUS_CA_ERROR;
            VWSS_LOG_ERROR(("ERROR!!! CARD is not accessible "));
        }
        else if (gca_status == GCA_INVALID_PARAMETERS)
        {
            VWSS_LOG_ERROR(("Trying to set Invalid PR threshold"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
#ifdef ALIGN_WITH_OVP
        if(!VWS_NWM_IsConnected(FALSE) &&
            ((cloud_sync_flag & E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK) > 0) &&
            OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_PARENTAL_RATING_BIT_MASK,FALSE))
        {
            VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for parental rating"));
        }
#endif
        if( OK != VIDEOGUARD_HandleParentalRatingChange(rating))
        {
            /*No error retrurned if the parental handling failed*/
            VWSS_LOG_ERROR(("VIDEOGUARD_HandleParentalRatingChange Failed"));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ResetCurrentSettings(REF_USER_PROFILE_SETTINGS *current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE ui_lang[LANG_CODE_STR_LEN+1] = {0};
    ISO639 subt_lang = {{0}};
    ISO639 audio_lang = {{0}};
    UBYTE subtitle_status = 0;
    UBYTE subtitle_type = 0;
    SUBTITLE_USER_PREF user_preference_subtitle=0;

    VWSS_LOG_FN_ENTRY();

    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG))
    {
        VWSS_LOG_INFO(("Revert UI Language to the old setting value"));
        SetUiLang(ui_lang, current_settings);
    }

    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG))
    {
        VWSS_LOG_INFO(("Revert Audio Language to the old setting value"));
        SetAudioLang(&audio_lang, current_settings);
    }

    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG))
    {
        VWSS_LOG_INFO(("Revert Subtitle Language to the old setting value"));
        SetSubtitleLang(&subt_lang, current_settings);
    }

    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS))
    {
        VWSS_LOG_INFO(("Revert Subtitle status to the old setting value"));
        SetSubtitleStatus(&subtitle_status, current_settings);
    }

    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES))
    {
        VWSS_LOG_INFO(("Revert Subtitle Type to the old setting value"));
        SetSubtitleType(&subtitle_type, current_settings);
    }
    if (IS_BIT_SET(current_settings->reset_flag,
        SP_REF_USER_PROFILE_REQUEST_TYPE_USER_PREFERENCE_SUBTITLES))
    {
        VWSS_LOG_INFO(("Revert Subtitle Prference to the old setting value"));
        SetUserPreferenceSubtitle(&user_preference_subtitle, current_settings);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
static void NotifyDBStatusUpdate(_in_ char* box_language)
{
    /* Notify method for basic db files */
    MHSI_API_NotifyDBStatusUpdate(box_language);

    /* Notify method for RMD db files */
    RMD_NotifyDBStatusUpdate(box_language);
}
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

static SYSTEM_STATUS ParseAndVerifyUserPrefSubtPayload(
                    SYSTEMUTIL_JSON_Item json_item, SUBTITLE_USER_PREF *userpref_subtitle)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE dest_userpref_subtitle[VWS_TEMP_STRING_LENGTH_32B] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if (SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetStringValueFromJSON(json_item,
                    USER_PROFILE_USER_PREFERENCE_SUBTITLES,(char *)dest_userpref_subtitle, VWS_TEMP_STRING_LENGTH_32B)))
    {
        VWSS_LOG_INFO(("present subt info not available in payload=%s ",dest_userpref_subtitle));

        if(ERR_IS_OK(strcmp_s((char *)dest_userpref_subtitle,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,
            (const char *)REF_PREF_ENABLE_NONE, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            *userpref_subtitle=PREF_ENABLE_NONE;
        }
        else if(ERR_IS_OK(strcmp_s((char *)dest_userpref_subtitle,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,
            (const char *)REF_PREF_ENABLE_SUBTITLE, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            *userpref_subtitle=PREF_ENABLE_SUBTITLE;
        }
        else if(ERR_IS_OK(strcmp_s((char *)dest_userpref_subtitle,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,
            (const char *)REF_PREF_ENABLE_CLOSED_CAPTION, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            *userpref_subtitle=PREF_ENABLE_CLOSED_CAPTION;
        }
        else if(ERR_IS_OK(strcmp_s((char *)dest_userpref_subtitle,(rsize_t) VWS_TEMP_STRING_LENGTH_32B,
            (const char *)REF_PREF_ENABLE_SUB_CLOSED_CAPTION, &str_operation_ret_status)) && (!str_operation_ret_status))
        {
           *userpref_subtitle=PREF_ENABLE_SUB_CLOSED_CAPTION;
        }
        else
        {
            VWSS_LOG_INFO(("None of the above subtitle =%d dest_userpref_subtitle=%s  ",*userpref_subtitle,dest_userpref_subtitle));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        VWSS_LOG_INFO(("user preference subtitle info not available in payload"));
    }

    VWSS_LOG_INFO(("present subt subtitle_status=%d ",*userpref_subtitle));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SetUserPreferenceSubtitle(SUBTITLE_USER_PREF *user_preference_subtitle,
                        REF_USER_PROFILE_SETTINGS *current_settings)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (IS_BIT_SET(current_settings->reset_flag,
            SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS))
        {
            VWSS_LOG_INFO(("RESET Flag is SET for Subtitle Status"));
            *user_preference_subtitle = current_settings->subtitle_status;
        }
        else
        {
            if (OK == ENGAPIStorageGetSubtitlePreference(
                        (SUBTITLE_USER_PREF *)&current_settings->subtitle_status))
            {
                if (*user_preference_subtitle == current_settings->subtitle_status)
                {
                    VWSS_LOG_INFO(("Already Subt Status set to %d", *user_preference_subtitle));
                    break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to get present subtitles"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        if (OK != ENGAPIStorageSetSubtitlePreference(*user_preference_subtitle))
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("Subt Status failed to set %d", *user_preference_subtitle));
        }
        else if (!IS_BIT_SET(current_settings->reset_flag,
                SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS))
        {
            SET_BIT(current_settings->reset_flag,
                    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS);
            VWSS_LOG_INFO(("RESET Flag is SET for Subtitle Status"));
        }
    }while(FALSE);

    VWSS_LOG_INFO(("Subtitle to be set  %d ",*user_preference_subtitle));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN IsUserProfileItemAlreadyExist(UBYTE *cloud_profile_id)
{
    NVRAM_USER      nv_user = {0};
    USHORT          max_user = EPGE_NV_MAX_NUM_USERS;
    USHORT          user_index = 0;
    int             indicator = 0;
    BOOLEAN         is_profile_present = FALSE;

    for (; user_index < max_user; user_index ++)
    {
        if ((OK == STORAGE_API_GetUser((NVRAM_USER *)&nv_user, user_index)) &&
            (ERR_IS_OK(strncmp_s((const char *)nv_user.cloud_profile_id, (rsize_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE,
                cloud_profile_id, (rsize_t)strnlen_s((const char *)cloud_profile_id, (size_t)EPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE), &indicator)) && !indicator))
        {
            is_profile_present = TRUE;
            break;
        }
    }
    return is_profile_present;
}

