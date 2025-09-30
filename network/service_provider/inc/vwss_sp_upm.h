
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
*  File Name           : vwss_sp_upm.h
*  Author              : Vamsi Korada
*  Originated          : 16-NOV-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW
*
******************************************************************************/
#ifndef __SP_JSON_UPM_H__
#define __SP_JSON_UPM_H__


/*! \file dpa_vwss_upm.h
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

#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"

#include "dpa_json_common.h"
#include "systemutil_json.h"
#include "memcfg.h"

#define DUMMY_VALUE "DUMMY_VALUE" /* later need to be removed*/
#define DUMMY_DEVICE_TYPE "STB"   /* later need to be removed*/
#define DUMMY_DEVICE_ID "1"       /* later need to be removed*/
#define DUMMY_TENANT "kEvo"       /* later need to be removed*/

#define MAX_DVB_SERVICE_URL_STRING_LENGTH 32

#define MIN_USER_ID                         (0)
#define MAX_USER_ID                         (5)
#define ALL_USER_ID                         (0xfd)
#define MAX_JSON_MSG_LEN                    256
#define UPM_USER_PROFILE_MAX_PREFERENCE     7
#define UPM_USER_PROFILE_SET_MAX_PREFERENCE 7
#define UPM_HOUSE_HOLD_MAX_PREFERENCE       8
#define UPM_HOUSE_HOLD_SET_MAX_PREFERENCE   11
#define UPM_DEVICE_MAX_PREFERENCE           5
#define UPM_DEVICE_SET_MAX_PREFERENCE       5
#define MAX_LENGTH                          64
#define STR_LEN                             4
#define MAX_HOUSE_HOLD_PROPERTIES           9
#define MAX_USER_PROFILE_PROPERTIES         5
#define MAX_DEVICE_PROPERTIES               7
#define MAX_DATA_LENGTH                     255


#define DEVICE_PROP_LEN                     25
#define SD_VIDEO_OUTPUT_GROUP_ID            1
#define HD_VIDEO_OUTPUT_GROUP_ID            2
#define TV_TYPE_HD                          1
#define TV_TYPE_SD                          0

#define UPM_WISHLIST_TYPE_INVALID           0
#define UPM_WISHLIST_TYPE_CONTENT_ID        1
#define UPM_WISHLIST_TYPE_FILTER_STR        2

/* JSON ERROR CODES AND MESSAGES FOR UPM */

#define JSON_ERRCODE_UPM_400_000             "UPM.400.000"
#define JSON_ERRCODE_UPM_400_001             "UPM.400.001"
#define JSON_ERRCODE_UPM_400_002             "UPM.400.002"
#define JSON_ERRCODE_UPM_404_001             "UPM.404.001"
#define JSON_ERRCODE_UPM_404_002             "UPM.404.002"
#define JSON_ERRCODE_UPM_404_003             "UPM.404.003"
#define JSON_ERRCODE_UPM_500                 "UPM.500"

#define JSON_ERRDESC_INVALID_INPUT           "Invalid Input!"
#define JSON_ERRDESC_INCORRECT_SYNTAX        "Incorrect Syntax!"
#define JSON_ERRDESC_PREFERENCE              "Error In Getting Preference!"
#define JSON_ERRDESC_INVALID_PARAM           "Invalid Parameter!"
#define JSON_ERRDESC_DATA_UNAVAILABLE        "Data Unavailable!"
#define JSON_ERRDESC_INTERNAL_SERVER_ERROR   "Internal Server Error!"
#define JSON_ERRDESC_HOUSEHOLD_NOT_EXISTS    "HouseHolds id is missing!"
#define JSON_ERRDESC_HOUSEHOLD_NOT_VALID     "HouseHolds with given ID : does not exist!"
#define JSON_ERRDESC_DEVICE_ID_NOT_EXISTS    "DeviceId is missing!"
#define JSON_ERRDESC_DEVICE_ID_NOT_VALID     "Device with given ID : does not exist!!"
#define JSON_ERRDESC_USERPROFILE_NOT_EXISTS  "User Profile id is missing!"
#define JSON_ERRDESC_USERPROFILE_NOT_VALID   "User Profile with given ID : does not exist!"
#define JSON_ERRDESC_MANDATORY_PARAM_MISSING "Mandatory Parameter Missing! or Invalid URL"

/*JSON FIELD NAMES */
#define JSON_FIELD_AUDIO_LANGUAGE                   "audioLanguage"
#define JSON_FIELD_PARENTAL_RATING_THRESHOLD        "parentalRatingThreshold"
#define JSON_FIELD_UI_LANGUAGE                      "uiLanguage"
#define JSON_FIELD_START_GUARD_TIME                 "startGuardTime"
#define JSON_FIELD_END_GUARD_TIME                   "endGuardTime"
#define JSON_FIELD_HOUSEHOLD_ID                     "householdId"
#define JSON_FIELD_USER_PROFILE_ID                  "userProfileId"
#define JSON_FIELD_DEVICE_TYPE                      "deviceType"
#define JSON_FIELD_DEVICE_ID                        "deviceId"
#define JSON_FIELD_DEVICE_CATEGORY                  "deviceCategory"
#define JSON_FIELD_DRM_DEVICE_ID                    "drmDeviceId"
#define JSON_FIELD_DEVICE_TYPE                      "deviceType"
#define JSON_FIELD_TENANT                           "tenant"
#define JSON_FIELD_CREATION_DATE                    "creationDate"
#define JSON_FIELD_LASTUPDATE_DATE                  "lastUpdateDate"
#define JSON_FIELD_HOUSEHOLD_STATUS                 "householdStatus"
#define JSON_FIELD_ENABLED_SERVICES                 "enabledServices"
#define JSON_FIELD_LOCALE                           "locale"
#define JSON_FIELD_UPM_DEVICE_QUOTA                 "deviceQuota"
#define JSON_FILED_UPM_ADDITIONAL_PROPERTIES        "additionalProperties"
#define JSON_FIELD_UPM_COUNTRY_ISO_CODE             "countryIsoCode"
#define JSON_FIELD_UPM_COMPANION                    "companion"
#define JSON_FIELD_UPM_STB                          "stb"
#define JSON_FIELD_UPM_DEFAULT_USERPROFILE          "defaultUserProfile"
#define JSON_FIELD_UPM_ADDITIONAL_PROPERTIES        "additionalProperties"
#define JSON_FIELD_UPM_ALL                          "all"
#define JSON_FIELD_START_CHANNEL                    "channelStartChoice"
#define JSON_FIELD_USER_START_CHANNEL               "personalDefaultChannel"
#define JSON_FIELD_DEFAULT_START_CHANNEL            "systemDefaultStartChannel"
#define JSON_FIELD_LAST_VIEWED_CHANNEL              "lastChannel"
#define JSON_FIELD_FRIENDLY_NAME                    "friendlyName"
#define JSON_FIELD_DISKSPACE_MANAGEMENT_MODE        "diskSpaceManagementMode"
#define JSON_FIELD_AUTOMATIC_STANDBY_MODE           "ugwAutomaticStandbyMode"
#define JSON_FIELD_STB_ID                            "stbId"
#define JSON_FIELD_STBPIN                           "stbPin"
#define JSON_FIELD_FTI_SETUP_DONE                   "ftiSetupDone"

#define JSON_FIELD_NICKNAME                         "nickName"
#define JSON_FIELD_HOH_SUBTITLE_FLAG                "hardOfHearingSubtitleFlag"
#define JSON_FIELD_SUBTITLE_LANG                    "subtitleLanguage"
#define JSON_FIELD_SUBTITLE_PRESENTATION_FLAG       "subtitlesPresentationFlag"
#define JSON_FIELD_BANNER_DISPLAY_TIMEOUT           "bannerDisplayTimeout"
#define JSON_FIELD_REMINDER_NOTIFICATION_TIME       "reminderNotificationTime"
#define JSON_FIELD_JUMP_OFFSET_DURATION             "jumpOffsetDuration"
#define JSON_FIELD_REGION                           "region"
#define UPM_ADULT_PIN                               "adultPin"
#define UPM_PURCHASE_PIN                            "purchasePin"
#define UPM_PARENTAL_RATING_PIN                     "parentalRatingPin"
#define JSON_FIELD_BOUQUET_ID				     "bouquet"


/* json constants */
#define UPM_HOUSEHOLDS              "households"
#define UPM_USERPROFILES            "userProfiles"
#define UPM_DEVICES                 "devices"
#define UPM_FAVORITECHANNELSURL     "favoriteChannelsUrl"
#define UPM_FAVORITECHANNELS        "favoriteChannels"
#define UPM_LOCKEDCHANNELS          "lockedChannels"
#define UPM_PREFERENCES             "preferences"
#define	UPM_WISHLISTS               "namedReplayList"
#define	UPM_CONFIGURATION           "configuration"
#define UPM_LOCALE_PATH		    "/locale"
#define UPM_DEFAULT_COUNTRY_ISO_CODE   "XXX"

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_enums
 * @{
 */
/*!
 *  \brief  TODO : Future Use/.
 */
    typedef enum _UPM_STATUS_
    {
        UPM_INVALID_ID = 10,
        UPM_INVALID_FIELD,
        UPM_HOUSE_HOLD_ID_MISSING,
        UPM_INVALID_HOUSE_HOLD_ID,
        UPM_DEVICE_ID_MISSING,
        UPM_INVALID_DEVICE_ID,
        UPM_USER_PROFILE_ID_MISSING,
        UPM_INVALID_USER_PROFILE_ID,
        UPM_MANDATORY_FIELD_MISSING,
        UPM_DATA_UNAVAILABLE,
        UPM_BAD_REQUEST,

        UPM_LAST_VALUE
    }UPM_STATUS;

/*This enumerates the various request types.*/

typedef enum _SP_UPM_REQUEST_TYPE_
{
    SP_UPM_CONFIG_TYPE_INVALID     = 0, /*!< Undefined value. */

    SP_UPM_REQUEST_TYPE_FAVORITES  = 1,
    SP_UPM_REQUEST_TYPE_LOCKED     = 2,
    SP_UPM_REQUEST_TYPE_PREFERENCES = 3,
    SP_UPM_REQUEST_TYPE_AUTHORIZATIONS = 4,
    SP_UPM_REQUEST_TYPE_ENABLED_SERVICES = 5,
    SP_UPM_REQUEST_TYPE_LOCALE = 6,
    SP_UPM_REQUEST_TYPE_DEVICE_QUOTA = 7,
    SP_UPM_REQUEST_TYPE_HOUSEHOLD_STATUS = 8,
    SP_UPM_REQUEST_TYPE_ALL_USER_PROFILES = 9,
    SP_UPM_REQUEST_TYPE_ALL_DEVICES = 10,
    SP_UPM_REQUEST_TYPE_ALL_HOUSEHOLDS = 11,
    SP_UPM_REQUEST_TYPE_ALL     = 12,
    SP_UPM_REQUEST_TYPE_WISH_LISTS  =13,
    SP_UPM_REQUEST_TYPE_CONFIGURATION  =14,

    DPA_UPM_REQUEST_TYPE_LAST_VALUE = 15  /*!< Last value, undefined value. */

} SP_UPM_REQUEST_TYPE;

typedef enum _AUTOMATIC_STANDBY_MODE
{
    AUTOMATIC_STANDBY_DISABLED,
    AUTOMATIC_STANDBY_ENABLED
}AUTOMATIC_STANDBY_MODE;

/*! @} */

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
typedef struct _UPM_PARAMS_
{

    UBYTE user_profile_id[MAX_LENGTH];
    UBYTE house_hold_id[MAX_LENGTH];
    UBYTE device_id[MAX_LENGTH];
    UBYTE   preference_name[MAX_LENGTH];
}UPM_PARAMS;

/*!
 *  \brief UPM PUT API payload details
 */
typedef struct _UPM_PUT_PAYLOAD_
{
    uint8_t   *payload;        /*!< payload of HTTP rest request */
    uint16_t  payload_length;   /*!< length of the payload in the rest request */

} UPM_PUT_PAYLOAD;

typedef struct _UPM_PROPERTY_
{
    char property_name[MAX_STRING_LENG];
    SYSTEM_STATUS (*callbackfun)(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);
}UPM_PROPERTY;

typedef struct _UPM_PROPERTY_EX_
{
    char property_name[MAX_STRING_LENG];
    SYSTEM_STATUS (*prepare_json_response_func)(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params, void *data);
}UPM_PROPERTY_EX;


typedef struct _JSON_FIELDS_
{
    char filed_name[MAX_STRING_LENG];
    SYSTEM_STATUS (*callbackfun)(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params);
}JSON_FIELDS;

typedef struct _JSON_FIELDS_EX_
{
    char field_name[MAX_STRING_LENG];
    SYSTEM_STATUS (*process_josn_params_func)(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params, void *data);
}JSON_FIELDS_EX;

/******************************************************************************
 *  Function Name : VWSS_SP_UPM_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to create a new get/set list request from the SP.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \param[OUT]     response_params - DPA_RESPONSE_PARAMS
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
SYSTEM_STATUS VWSS_SP_UPM_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);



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
 *  \pre            SP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Get_HouseHold_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);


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
SYSTEM_STATUS SP_JSON_UPM_Get_Device_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);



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

SYSTEM_STATUS SP_JSON_UPM_Get_UserProfile_Preferences(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);


/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_HouseHold_JSON_Schema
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

SYSTEM_STATUS SP_JSON_UPM_Execute_HouseHoldAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);

/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_UserProfAll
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

SYSTEM_STATUS SP_JSON_UPM_Execute_UserProfAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);


/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_DeviceAll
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

SYSTEM_STATUS SP_JSON_UPM_Execute_DeviceAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);


/******************************************************************************
 *  Function Name : SP_JSON_UPM_Execute_Locale
 *****************************************************************************/
 /*!
 *  \brief          An interface to get Locale Preferences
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
SYSTEM_STATUS SP_JSON_UPM_Execute_Locale(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);

/*****************************************************************************
* Function Name : SP_JSON_PUT_UPM_PREFERENCES
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_Set_UPM_HousHoldPref(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params);

/*****************************************************************************
* Function Name : SP_JSON_UPM_Set_UserProfile_Preferences
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Set_UserProfile_Preferences(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params);

/*****************************************************************************
* Function Name : SP_JSON_PUT_UPM_DevPref
* Description   : gets the value from the JSON response and calls the regarding functions to store the values
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_Set_UPM_DevPref(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params);

/*****************************************************************************
* Function Name : SP_JSON_UPM_Set_Favorites
* Description   : gets the value from the JSON response and Stores in DB
* Parameters    : json_put_payload, path_params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

SYSTEM_STATUS SP_JSON_UPM_Set_Favorites(SYSTEMUTIL_JSON_Item json_put_payload, UPM_PARAMS *path_params);

/*****************************************************************************
* Function Name : SP_JSON_UPM_Set_WishLists
* Description   : Store whish lists into NVRAM
* Parameters    : payload, ctx
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Set_WishLists(uint8_t *payload, SYSTEMUTIL_CTX_Context ctx);

/*****************************************************************************
* Function Name : SP_JSON_UPM_Execute_Configuration
* Description   : Create Avaiable server details
* Parameters    : json_resp,params
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/
SYSTEM_STATUS SP_JSON_UPM_Execute_ConfigurationAll(JSON_RESPONSE_CB *json_resp, UPM_PARAMS *params);
#endif /* __DPA_JSON_UPM_INCLUDED__ */

