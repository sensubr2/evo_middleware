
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
*  File Name           : vwss_sp_ref_user_profiles.h
*  Author              : Vamsi Korada
*  Originated          :
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW
*
******************************************************************************/
#ifndef __SP_REF_JSON_USER_PROFILES_H__
#define __SP_REF_JSON_USER_PROFILES_H__


/*! \file vwss_sp_ref_user_profiles.h
 *  \brief  This file provides the interfaces to interact
 *                        with the data base
 *
 */
/******************************************************************************
###############################################################################
#                             Defines                              #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_defines
 * @{
 */
#include "type.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"

#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"

#include "systemutil_json.h"


/* json constants */
#define REF_USER_PROFILES                           "userProfiles"
#define USER_PROFILE_FAVORITECHANNELS               "favoriteChannels"
#define USER_PROFILE_LOCKEDCHANNELS                 "lockedChannels"
#define USER_PROFILE_LOCKEDCOUNT                    "count"
#define USER_PROFILE_LOCKEDCHID                     "channelId"
#define USER_PROFILE_LOCKED_ISTIMELOCK              "isTimeLocked"
#define USER_PROFILE_LOCKED_LCN                     "logicalChannelNumber"
#define USER_PROFILE_SETTINGS                       "settings"
#define USER_PROFILE_DEFAULTUSERPROFILE             "defaultUserProfile"
#define USER_PROFILE_PARENTAL_THRESHOLD             "parentalRatingThreshold"
#define USER_PROFILE_DISPLAY_NAME                   "displayName"
#define USER_PROFILE_CLOUD_PROFILE_ID               "cloudProfileId"
#define USER_PROFILE_AVATAR_ID                      "avatarId"
#define USER_PROFILE_AVATAR_MEDIA_URL               "avatarMediaUrl"
#define USER_PROFILE_UI_LANG                        "uiLanguage"
#define USER_PROFILE_AUDIO_LANG                     "audioLanguage"
#define USER_PROFILE_SUBTITLE_LANG                  "subtitleLanguage"
#define USER_PROFILE_SUBTITLE_STATUS                "presentSubtitles"
#define USER_PROFILE_SUBTITLES                      "subtitles"
#define USER_PROFILE_USER_PREFERENCE_SUBTITLES      "subtitlePreference"

#define REF_PREF_ENABLE_NONE                "none"
#define REF_PREF_ENABLE_SUBTITLE            "subtitle"
#define REF_PREF_ENABLE_CLOSED_CAPTION      "closed_caption"
#define REF_PREF_ENABLE_SUB_CLOSED_CAPTION  "subtitle_or_closed_caption"

#define USER_PROFILE_JSON_FIELD_USER_PROFILE_ID         "userProfileId"
#define USER_PROFILE_JSON_FIELD_USER_PROFILE_SETTINGS   "userProfileSettings"
#define USER_PROFILE_JSON_FIELD_IS_DEFAULT              "isDefault"

#define DUMMY_VALUE         "DUMMY_VALUE"   /* later need to be removed*/
#define DEFAULT_USER_NAME   "USER"          /* default user id, if profiles are not enabled */
#define ALL_USER_ID                         (0xfd)
#define MAX_LENGTH                          64

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
*******************************************************************************/
/*!
 *  \brief  TODO : Future Use/.
 */

/*This enumerates the various request types.*/

typedef enum _SP_REF_USER_PROFILE_REQUEST_TYPE_
{
    SP_REF_USER_PROFILE_CONFIG_TYPE_INVALID     = 0, /*!< Undefined value. */
    SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES,
    SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED,
    SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG,
    SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG,
    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG,
    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS,
    SP_REF_USER_PROFILE_REQUEST_TYPE_PARENTALRATING_THRESHOLD,
    SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME,
    SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID,
    SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID,
    SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL,
    SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES,
    SP_REF_USER_PROFILE_REQUEST_TYPE_USER_PREFERENCE_SUBTITLES,
    SP_REF_USER_PROFILE_REQUEST_TYPE_ADD,
    SP_REF_USER_PROFILE_REQUEST_TYPE_DELETE,
    SP_REF_USER_PROFILE_REQUEST_TYPE_UPDATE,
    SP_REF_USER_PROFILE_REQUEST_TYPE_ALL,

    SP_REF_USER_PROFILE_REQUEST_TYPE_LAST_VALUE /*!< Last value, undefined value. */

} SP_REF_USER_PROFILE_REQUEST_TYPE;



/*! @} */

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
typedef struct _USER_PROFILE_PARAMS_
{
    UBYTE user_profile_id;
    BYTE   preference_name[MAX_LENGTH];
    UBYTE channel_id[VWS_TEMP_STRING_LENGTH_64B];
}USER_PROFILE_PARAMS;

/*!
 *  \brief UPM PUT API payload details
 */
typedef struct _REF_USER_PROFILE_PUT_PAYLOAD_
{
    uint8_t   *payload;        /*!< payload of HTTP rest request */
    UBYTE   *method;        /*!< method of HTTP rest request */
    uint16_t  payload_length;   /*!< length of the payload in the rest request */

} REF_USER_PROFILE_PUT_PAYLOAD;

typedef struct _REF_LCN_LIST_
{
    USHORT  chan_num;
    UBYTE   user_id;
} REF_LCN_LIST;

typedef struct _REF_SQL_LCN_LIST_
{
    USHORT count;
    BOOLEAN error;
    USHORT *lcn_list;
}REF_SQL_LCN_LIST;

/*!
 *  \brief User profile settings change callback like language etc...
 */
typedef void (*UserProfileSettingsChangeTMSCallback)(ULONG settings_type, void* payload);


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get/set list request from the SP.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \param[OUT]     response_params - VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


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
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_FormJSONResponse(VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_All_FormJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the JSON for all available user profiles information.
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
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_All_FormJSONResponse(VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Set_Favorites
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_Favorites(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload, USER_PROFILE_PARAMS *path_params);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Set_Lck_Channels
* Description   : gets the value from the JSON response and Stores in
*                 Blocked table of service DB
* Parameters    : json_put_payload
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_Lck_Channels(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Update_Settings
* Description   : gets the value from the JSON response and Stores in
*                 NVRAM & do required action based on the setting parameter
* Parameters    : json_put_payload
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Update_Settings(
    REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Add
* Description   : Add new user profile with the received information.
* Parameters    : json_put_payload
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Add(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Update
* Description   : Update the user profile information.
* Parameters    : user_profile_id, json_put_payload
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Update(UBYTE user_profile_id, REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

/*****************************************************************************
* Function Name : VWSS_SP_Ref_User_Profile_Delete
* Description   : Delete the user profile information.
* Parameters    : user_profile_id
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Delete(UBYTE user_profile_id);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the JSON for user profiles information.
 *
 *  \param[IN]  request_type - Request type for specific setting property
 *  \param[IN]  json_resp - the JSON response
 *  \param[IN]  params - User profile params
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse(
    SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
    VWS_JSON_Context_t *json_resp, USER_PROFILE_PARAMS *params);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profile_Set_PR_Threshold
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the PR threshold from JSON  and sets in NVRAM/CARD.
 *
 *  \param[IN]  json_put_paylod - the JSON payload
 *
 *  \return         STATUS_OK - Upon success.
 *                  STATUS_NOT_OK - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_User_Profile_Set_PR_Threshold(
    REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profile_RegisterSettingsChangedCB
 *****************************************************************************/
 /*!
 *  \brief          Registers the settings change callback with UserProfile
 *
 *  \param[IN]      notification callback
 *
 *  \return         None
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/

void VWSS_SP_Ref_User_Profile_RegisterTMSSettingsChangedCB(UserProfileSettingsChangeTMSCallback callback);


#endif /* __SP_REF_JSON_USER_PROFILES_H__ */

