/************************ *****************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : Pre-integrated OTT Application
 *  File Name             : preintottapp.h
 *  Author                : kandasamy muthusamy
 *  Originated            :
 *
 *  Description           : App Engine interface header file for
 *                          Pre-Integrated OTT App
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  kandasamy muthusamy  $Date: 26-May-2020 $
 *
 *****************************************************************************/
#ifndef _PREINTOTTAPP_H_
#define _PREINTOTTAPP_H_

#include "xapp_helper.h"

/* As of now the max num aux item is only 2, however defining to 5 */
#define ENG_MAX_SIZE_OTT_APP_AUX_INFO                    (5)

#define OTT_APP_NAME_MAX_LENGTH                          (64)
#define OTT_APP_SOFTWARE_VERSION_MAX_LENGTH              (32)
#define OTT_APP_SOFTWARE_SUB_VERSION_MAX_LENGTH          (8)

#define CSDS_MVS_URL_MAX_LENGTH                          (128)
#define CSDS_HOST_SCHEMA                                 "http"
#define CSDS_HOST_NAME                                   "localhost"
#define CSDS_HOST_PORT                                   (8081)
#define CSDS_MVS_SERVICE_NAME                            "mvs"
#define CSDS_MVS_SERVICE_PARAM                           "managedDeviceType"

#define STB_PROPERTY_MODEL_TYPE_ULTRAV1                  (0x40)
#define CSDS_MVS_SERVICE_DEVICE_TYPE_ULTRAV1             "UltraboxV1"

#define STB_PROPERTY_MODEL_TYPE_ULTRAV2                  (0x60)
#define CSDS_MVS_SERVICE_DEVICE_TYPE_ULTRAV2             "UltraboxV2"

#define STB_PROPERTY_MODEL_TYPE_ULTI                     (0x50)
#define CSDS_MVS_SERVICE_DEVICE_TYPE_ULTI                "Ultibox"

#define CSDS_MVS_SERVICE_RESPONSE_ERROR_KEY               "errors"

#define PREINTOTTAPPS_AUX_INFO_ITEM_KEY_ESN             "ESN ID"
#define PREINTOTTAPPS_AUX_INFO_ITEM_KEY_PROV_STATUS     "Provision Status"
/*PREINTOTTAPPS_NAME_LENGTH_MAX should be in sync with XAPP_NAME_SIZE in xapp_helper.h*/
#define PREINTOTTAPPS_NAME_LENGTH_MAX                   (XAPP_NAME_SIZE)

#define PREINTOTTAPPS_APP_LAUNCH_FAILURE_EVENT_LENGTH_MAX  (512)

/* num_aux_items, aux item elements name array */
#define VWS_OTT_APP_NETFLIX_AUX_INFO_ITEMS_MAP {2, {PREINTOTTAPPS_AUX_INFO_TYPE_NETFLIX_ESN, PREINTOTTAPPS_AUX_INFO_TYPE_PROV_STATUS}}

#define OTT_APP_CLIENT_NAME    "OTT_APP"

/* Added this macro to compare with the provision status string for success case*/
#define PROVISION_SUCCESS_ERROR_CODE                    "PP:0"
#define PROVISION_SUCCESS_ERROR_CODE_STRING_MAX         4
#define PROVISION_UPDATE_SUCCESS_ERROR_CODE             "PP:100"
#define PROVISION_UPDATE_SUCCESS_ERROR_CODE_STRING_MAX  6
#define PROVISION_ERROR_CODE_LEN_MAX                    15
#define PREINTOTTAPPS_PROVISION_STATUS_OK               "ok"
#define PREINTOTTAPPS_PROVISION_STATUS_NOT_OK           "notOk"


typedef enum setting_type
{
    SETTING_TYPE_INVALID = 0,
    SETTING_TYPE_VOLUME = 1,
    SETTING_TYPE_MUTE = 2,
    SETTING_TYPE_MAX
} SETTING_TYPE;

typedef struct setting_param
{
    SETTING_TYPE setting_type;
    union{
        UBYTE volume;
        BOOLEAN mute_status;
    } param;
} SETTING_PARAM;

typedef enum _ottapp_denial_reason
{
    OTTAPP_DENIAL_REASON_NONE           = 0,
    OTTAPP_DENIAL_REASON_UNKNOWN        = 1,
    OTTAPP_DENIAL_REASON_UNAUTHORIZED   = 2,
    OTTAPP_DENIAL_REASON_NON_COMPATIBLE = 3,
    OTTAPP_DENIAL_REASON_PROV_NOT_READY = 4,
    OTTAPP_DENIAL_REASON_CA_MSG_INSERT_CARD = 5,
    OTTAPP_DENIAL_REASON_CA_MSG_CARD_INVALID = 6,
    OTTAPP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED = 7,
    OTTAPP_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM = 8,
    OTTAPP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD = 9,
    OTTAPP_DENIAL_REASON_CA_MSG_USE_NEW_CARD = 10,
    OTTAPP_DENIAL_REASON_CA_MSG_SPECIAL = 11,
    OTTAPP_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE =12,
    OTTAPP_DENIAL_REASON_COMMERCIAL_STB = 13,
    OTTAPP_DENIAL_REASON_PARTIAL_DISCONNECT = 14,
    OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE = 15,
    OTTAPP_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED = 16,
    OTTAPP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED = 17,
    OTTAPP_DENIAL_REASON_SYSTEM_TIME_NOT_VALID = 18,
    OTTAPP_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT = 19,
    OTTAPP_DENIAL_REASON_PROV_UPDATE_NOT_READY      = 20,
    OTTAPP_DENIAL_REASON_PROV_IN_PROGRESS           = 21,
    OTTAPP_DENIAL_REASON_PROV_UPDATE_IN_PROGRESS    = 22,
    OTTAPP_DENIAL_REASON_PROV_ABOUT_TO_START        = 23,
    OTTAPP_DENIAL_REASON_PROV_UPDATE_ABOUT_TO_START = 24
} OTTAPP_DENIAL_REASON;

typedef enum _PREINTOTTAPPS_AUX_INFO_REQ_APP
{
    PREINTOTTAPPS_AUX_INFO_REQ_APP_INVALID,
    PREINTOTTAPPS_AUX_INFO_REQ_APP_YOUTUBE,
    PREINTOTTAPPS_AUX_INFO_REQ_APP_AMAZON,
    PREINTOTTAPPS_AUX_INFO_REQ_APP_NETFLIX,
    PREINTOTTAPPS_AUX_INFO_REQ_APP_WPEBROWSER,
    PREINTOTTAPPS_AUX_INFO_REQ_APP_MAX
} PREINTOTTAPPS_AUX_INFO_REQ_APP;

typedef enum _PREINTOTTAPPS_AUX_INFO_TYPE
{
    PREINTOTTAPPS_AUX_INFO_TYPE_INVALID,
    PREINTOTTAPPS_AUX_INFO_TYPE_NETFLIX_ESN,
    PREINTOTTAPPS_AUX_INFO_TYPE_PROV_STATUS,
    PREINTOTTAPPS_AUX_INFO_TYPE_MAX
} PREINTOTTAPPS_AUX_INFO_TYPE;

typedef struct _PREINTOTTAPPS_AUX_INFO
{
    UBYTE num_aux_items;           /* Number of Aux Info Array item for the given Pre-Integrated OTT App */
    PREINTOTTAPPS_AUX_INFO_TYPE aux_info_items[ENG_MAX_SIZE_OTT_APP_AUX_INFO];     /* pointer to hold the actual items defined */
} PREINTOTTAPPS_AUX_INFO;

typedef enum _PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_STATUS
{
    PREINTOTTAPPS_SW_CACHE_STATUS_NOT_AVAILABLE = 0x00,
    PREINTOTTAPPS_SW_CACHE_STATUS_SUCCESS,
    PREINTOTTAPPS_SW_CACHE_STATUS_FAILURE,
    PREINTOTTAPPS_SW_CACHE_STATUS_INPROGRESS,
    PREINTOTTAPPS_SW_CACHE_STATUS_CACHE_EXPIRED
} PREINTOTTAPPS_SOFTWARE_VERSION_CACHE_STATUS;


typedef enum _PREINTOTTAPPS_APP_STATE
{
    PREINTOTTAPPS_APP_STATE_KILLED = 0x00,
    PREINTOTTAPPS_APP_STATE_ACTIVE_IN_PROGRESS,
    PREINTOTTAPPS_APP_STATE_ACTIVE,
    PREINTOTTAPPS_APP_STATE_SUSPEND_IN_PROGESS,
    PREINTOTTAPPS_APP_STATE_SUSPENDED,
    PREINTOTTAPPS_APP_STATE_KILL_IN_PROGRESS
} PREINTOTTAPPS_APP_STATE;


/*********************External Functions ****************************************/
/**
@brief APP RESET Function pointer declaration for callback function
**/
typedef void (*APPRESET_CALLBACK_FUNC)(void);

typedef void (*PROVSTAT_TMS_CALLBACK_FUNC)(uint8_t* app_name, uint8_t* status, uint8_t* error_code);
/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterResetHandler
 *
 *  Description : Register Callback function for Pre-Integrated OTT App Reset
 *
 *  Parameters  : [IN] clbkFunc to initiate Pre-Integrated OTT App Reset
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPRegisterResetHandler(_in_ APPRESET_CALLBACK_FUNC clbkFunc);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPDeRegisterResetHandler
 *
 *  Description : De-Register Callback function for Pre-Integrated OTT App Reset.
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPDeRegisterResetHandler(void);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPNotifyReset
 *
 *  Description : Notify Pre-Integrated OTT App Reset to Client.
 *
 *  Parameters  : None.
 *
 *  Returns     : BOOLEAN - TRUE if successful, FALSE otherwise
 *****************************************************************************/
BOOLEAN ENGAPIPREINTOTTAPPNotifyReset(void);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPAcknowledgeResetStatus
 *
 *  Description : Client acknowledge the Pre-Integrated OTT App Reset status to AppEngine.
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
 STATUS ENGAPIPREINTOTTAPPAcknowledgeResetStatus(void);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPEnableSettingsNotification
 *
 *  Description : Inform middleware to inititate settings notification
 *
 *  Parameters  : None.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPEnableSettingsNotification(void);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPApplySettings
 *
 *  Description : Informs middleware to Settings value which is changed by OTT apps.This needs to be applied on restarting drivers when QML application is launched
 *
 *  Parameters  : Settings parameters
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPApplySettings(_in_ SETTING_PARAM *parameter);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPIsLaunchAllowed
 *
 *  Description : Method to check OTT App launch allowed status.
 *
 *  Parameters  : *is_allowed
 *                *reason
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPIsLaunchAllowed(BOOLEAN *is_allowed, OTTAPP_DENIAL_REASON *reason, const char* prov_name);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSendApplaunchFailureEvent
 *
 *  Description : Method to report OTT App launch failure event to cloud.
 *
 *  Parameters  : *msg event details
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPSendApplaunchFailureEvent(const char* msg);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed
 *
 *  Description : Method to check OTT App boot on suspend  allowed status.
 *
 *  Parameters  : *is_allowed - flag which indicates if boot on suspend allowed for given app
 *                *reason - reason for the denial of booton suspend
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise
 *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPIsBootOnSuspendAllowed(_out_ BOOLEAN *is_allowed, _out_ OTTAPP_DENIAL_REASON *reason, const char* app_name);


/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppActiveStatus
 *
 *  Description : Caches the status in middleware about the OTT app is active or not
 *
 *  Parameters  : is_ott_app_active = flag mentioning the OTT App is active or not
 *                TRUE if App is active
 *                FALSE if App is Killed or suspended
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppActiveStatus(_in_ UBYTE is_ott_app_active);


/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetOTTAppActiveStatus
 *
 *  Description : Fetches the status whether the OTT App is active or not
 *
 *  Parameters  : p_is_ott_app_active :pointer to the flag mentioning the
 *                OTT App is active or not.TRUE if App is active
 *                FALSE if App is Killed or suspended
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetOTTAppActiveStatus(_out_ UBYTE* p_is_ott_app_active);


/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPSetOTTAppState
 *
 *  Description : Updates the current state of the given OTT App. It is then notified
 *                to the Provisioning Module.
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                ott_app_state - Current State of the OTT App. State can be Killed,
 *                                Kill in Progress, Active, Active in Progress,
 *                                Suspended, Suspend in Progress, etc..,
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPSetOTTAppState(_in_ const char* ott_app_name, _in_ uint32_t ott_app_state);

/************************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPGetProvStatus
 *
 *  Description :.This API fetches the provision status from provision module
 *
 *  Parameters  : ott_app_name - Name of the OTT App.
 *                prov_status - provision status
 *                prov_err_code - prov error code e.g PP:0 for success
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  ***********************************************************************************/
STATUS ENGAPIPREINTOTTAPPGetProvStatus(_in_ const char* ott_app_name, _out_ UBYTE* prov_status, _out_ UBYTE* prov_err_code);

/******************************************************************************
 *  Function    : ENGAPIGetIdForAppFromAppName
 *
 *  Description : Converts app name to corresponding identifier.
 *
 *  Parameters  : app_name, app_name_max_size
 *
 *  Returns     : PREINTOTTAPPS_AUX_INFO_REQ_APP - Valid app id if successful,
                    PREINTOTTAPPS_AUX_INFO_REQ_APP_INVALID otherwise.
  *****************************************************************************/
PREINTOTTAPPS_AUX_INFO_REQ_APP ENGAPIGetIdForAppFromAppName(UBYTE *app_name, UBYTE app_name_max_size);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPStartProvision
 *
 *  Description : Triggers CORE provision module to start provisioning process immediately.
 *
 *  Parameters  : prov_app_name = name of the ott app for which provisiong to be started.
 *
 *  Returns     : STATUS - OK if successful, ERROR otherwise.
  *****************************************************************************/
STATUS ENGAPIPREINTOTTAPPStartProvision(_in_ UBYTE *prov_app_name);

/******************************************************************************
 *  Function    : ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler
 *
 *  Description : Regsiters the Handler for notification
 *
 *  Parameters  : handler(in) - Callback function(Appeng_tms.c)
 *
 *  Returns     : None
  *****************************************************************************/
void ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler(PROVSTAT_TMS_CALLBACK_FUNC handler);
/******************************************************************************
 *  Function    : PREINTOTTAPP_Init
 *
 *  Description : Initialization of PreIntOTTAPP
 *
 *  Parameters  : None
 *
 *  Returns     : None
  *****************************************************************************/
void PREINTOTTAPP_Init(void);
/******************************************************************************
 *  Function    : PREINTOTTAPPFetchTPAVersionInfo
 *
 *  Description : Fetch OTT APP version info
 *
 *  Parameters  : None
 *
 *  Returns     : None
  *****************************************************************************/
void PREINTOTTAPPFetchTPAVersionInfo(void);

#endif /* _PREINTOTTAPP_H_ */

