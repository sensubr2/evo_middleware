/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * vccore.h
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declarations for vccore module
 */

#ifndef __VCCORE_H__
#define __VCCORE_H__

#include <iostream>
#include <string>
#include <map>
#include "vcapi.h"
#include "vcdbusclient.h"
#include "vcsdkdbusadaptor.h"
#include <unistd.h>
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "device.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdidemux.h"
#include "hdishim_common.h"

#ifdef __cplusplus
extern "C"
{
#endif

#include "apisvm.h"
#include "systemalarm.h"
#include "nwm.h"

#ifdef __cplusplus
}
#endif

using std::string;

#define CLIENTNAME      "clientname"

#define VC_HEX_BYTE_STRING_LEN 2
#define MAX_ISO_LANG_STRING_LEN 3

#define VC_DBUS_CLIENT_NOTIFYPAYLOAD_LENGTH 256
#define VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH VC_DBUS_CLIENT_PAYLOAD_LENGTH + 30
#define VC_ERRORCB_NOTIFY_STRING "ERROR"
#define VC_ALERTCB_NOTIFY_STRING "ALERT"
#define VC_CODEPAIR_NOTIFY_STRING "CODEPAIR"
#define VC_APLDISPLAY_NOTIFY_STRING "APL"
#define VC_APLHIDE_NOTIFY_STRING "APLHIDE"
#define VC_APLSHOW_NOTIFY_STRING "APLSHOW"
#define VC_AUTHORIZATION_STATE_NOTIFY_STRING "AUTHORIZATION"
#define VC_DIALOGSTATE_CMD_NOTIFY_STRING "DIALOG"
#define VC_NOTIFICATION_CMD_NOTIFY_STRING "NOTIFICATION"
#define VC_APLINIT_CMD_NOTIFY_STRING "APLINIT"
#define VC_AVS_AUDIO_RESOURCE_NOTIFY_STRING "AUDIO_RESOURCE"
#define VC_AVS_VOLUME_CHANGE_REQUEST "VOLUME_CHANGE_REQUEST_AVS"
#define VC_ALEXAFEATURE_CMD_NOTIFY_STRING "ALEXAFEATURE"
#define VC_STANDBYOFF_CMD_NOTIFY_STRING "LISTENING_STDBYOFF"
#define VC_MUTEOFF_CMD_NOTIFY_STRING "LISTENING_MUTEOFF"
#define VC_SET_DEFAULT_VOLUME_CMD_NOTIFY_STRING "LISTENING_SETDEFAULTVOL"

// Alert States
#define VC_ALERTCB_STATE_READY_STRING "READY"
#define VC_ALERTCB_STATE_STARTED_STRING "STARTED"
#define VC_ALERTCB_STATE_STOPPED_STRING "STOPPED"
#define VC_ALERTCB_STATE_DELETED_STRING "DELETED"
#define VC_ALERTCB_STATE_SNOOZED_STRING "SNOOZED"
#define VC_ALERTCB_STATE_COMPLETED_STRING "COMPLETED"
#define VC_ALERTCB_STATE_ERROR_STRING "ERROR"

//Resource types
#define VC_AVS_AUDIO_RESOURCE_TYPE_ACQUIRE "ACQUIRE"
#define VC_AVS_AUDIO_RESOURCE_TYPE_RELEASE "RELEASE"

// Notification types
#define VC_NOTIFICATION_TYPE_DND        "DND"
#define VC_NOTIFICATION_TYPE_INDICATOR  "INDICATOR"

// vcconfig object data keys
#define VC_CONFIG_OBJ_DATA_KEY_NOTIFICATION_DELAY    "notificationDelay"
#define VC_CONFIG_OBJ_DATA_KEY_DELAYED_ACTION        "delayedAction"
#define VC_CONFIG_OBJ_DATA_KEY_FOCUSED_APP           "focusedApp"

// DND values
#define VC_NOTIFICATION_VALUE_ON  "ON"
#define VC_NOTIFICATION_VALUE_OFF "OFF"

#define VC_COMMAND_DND_ON             "DND_ON"
#define VC_COMMAND_DND_OFF            "DND_OFF"

#define VC_COMMAND_NOTIFICATION_INDICATOR_ON             "INDICATOR_ON"
#define VC_COMMAND_NOTIFICATION_INDICATOR_OFF            "INDICATOR_OFF"

// ERROR types
#define VC_AVS_SDK_DIALOG_ERROR    "DIALOG_ERROR"
#define VC_AVS_SDK_ALERT_ERROR     "ALERT_ERROR"
#define VC_AVS_AUTHORIZATION_ERROR "AUTH_ERROR"
#define VC_AVS_ALEXA_DISABLED      "ALEXA_DISABLED"

#define VC_ERROR_CA                "Please insert your card to use Alexa"
#define VC_ERROR_AUTH              "AUTHORIZATION_ERROR"
#define VC_ERROR_CONNECTION        "CONNECTION_ERROR"
#define VC_ERROR_MQTT_CONNECTION   "MQTT_CONNECTION_ERROR"

#define VC_ERROR_ID_CA                "caError"
#define VC_ERROR_ID_AUTH              "authError"
#define VC_ERROR_ID_CONNECTION        "connectionError"
#define VC_ERROR_ID_MQTT_CONNECTION   "mqttConnectionError"
#define VC_ALERT_DISMISS_MESSAGE_KEY  "alertDismissMessage"

#define VC_AVS_JSON_PARAMS        "params"
#define VC_AVS_JSON_VOICE_ACTION  "voice_action"
#define VC_AVS_JSON_PAYLOAD       "payload"
#define VC_AVS_JSON_VOLUME        "volume"
#define VC_AVS_JSON_NAME          "name"
#define VC_AVS_JSON_MUTE          "mute"


#define VC_APL_ERROR_DISPLAY_TIMEOUT              (3000UL)
#define VC_APL_MESSAGE_DISPLAY_TIMER_EVENT_STR    "APL_DISPLAY_TIMER_EVENT"
#define VC_CLEAR_MESSAGE_STR                      "NO_MESSAGE"
#define VC_NO_ERROR_STR                           VC_CLEAR_MESSAGE_STR
#define VC_ALERT_DISMISS_POPUP_MESSAGE            "Press BeFlix key to dismiss the ALERT"

#define SDK_COMMAND_MESSAGE_DISPLAY         "{\"command\":\"MSGDISPLAYEVENT\",\"params\":{\"MESSAGEID\":\"%s\"}}"
#define SDK_COMMAND_DELETE_ALERT            "{\"command\":\"DELETEALERT\"}"
#define SDK_COMMAND_ACTION_EVENT_PRESS      "{\"command\":\"ACTIONEVENT\",\"params\":{\"STATE\":\"PRESS\"}}"
#define SDK_COMMAND_ACTION_EVENT_RELEASE    "{\"command\":\"ACTIONEVENT\",\"params\":{\"STATE\":\"RELEASE\"}}"

#define VC_SDK_STATE_IDLE                   "IDLE"
/* IDLE_INFO state is used only to inform that AVS is in idle state based on which
* visual indicatorLED can be turned off. Actions that will be taken based on IDLE state
*  will not be done in IDLE_INFO state */
#define VC_SDK_STATE_IDLE_INFO              "IDLE_INFO"
#define VC_SDK_STATE_LISTENING              "LISTENING"
#define VC_SDK_STATE_THINKING               "THINKING"
#define VC_SDK_STATE_SPEAKING               "SPEAKING"

#define VC_SDK_STATE_IDLE_TIMER_ACTIVE      "IDLE_TMR_ACTIVE"  /**** ALEXA state idle but timer is active  ****/

#define VC_SDK_ALERT_STATE_FOREGROUND       "FOCUS_ENTERED_FOREGROUND"
#define VC_SDK_ALERT_STATE_BACKGROUND       "FOCUS_ENTERED_BACKGROUND"
#define VC_SDK_ALERT_STATE_DELETED          "DELETED"

#define VC_COMMAND_ALERT_ACTIVE             "ALERT_ACTIVE"
#define VC_COMMAND_ALERT_INACTIVE           "ALERT_INACTIVE"
#define VC_COMMAND_ALERT_DELETED_BACKGROUND "ALERT_DELETED_BACKGROUND"

#define VC_SDK_COMMAND_STATE_STR            "state"
#define VC_SDK_COMMAND_TYPE_STR             "type"
#define VC_SDK_COMMAND_VALUE_STR            "value"
#define VC_SDK_COMMAND_DIRECTIVE_STR        "directive"
#define VC_SDK_COMMAND_WAKE_WORD_TONE_STR   "wakeWordTone"
#define VC_SDK_COMMAND_END_TONE_STR         "endTone"
#define VC_SDK_COMMAND_TOKEN_STR            "token"


#define VC_CMD_VSK                          "VSKCOMMAND"
#define VC_COMMAND_CONNECTION               "CONNECTION"
#define VC_COMMAND_CONNECTION_PENDING       "PENDING"
#define VC_COMMAND_CONNECTION_CONNECTED     "CONNECTED"
#define VC_COMMAND_CONNECTION_DISCONNECTED  "DISCONNECTED"

#define FAILURE                 (-1)
#define SUCCESS                 (0)
#define DBUS_API_RESP_SUCCESS   "SUCCESS"
#define DBUS_API_RESP_FAILURE   "FAILURE"

//LED colors
#define LED_RED     0x0000FF
#define LED_BLUE    0xFF0000
#define LED_CYAN    0xFFFF00
#define LED_YELLOW  0x00FFFF
#define LED_PURPLE  0xFF0099

#define YOUTUBE_APP "YouTube"

#define FREE_JSON_ITEM(item) \
\
if (item != NULL)\
{\
    SYSTEMUTIL_JSON_Item_Delete(item);\
}

typedef enum __VC_PCM_PLAY_TONE
{
    VC_PCM_PLAY_TONE_INVALID = 0,
    VC_PCM_PLAY_TONE_MIC_ON,
    VC_PCM_PLAY_TONE_MIC_OFF,
    VC_PCM_PLAY_TONE_WAKE_WORD_TONE,
    VC_PCM_PLAY_TONE_END_TONE,
    VC_PCM_PLAY_TONE_NOTIFICATION
} VC_PCM_PLAY_TONE;

typedef enum __VC_NOTIFY_CMD
{
    VC_NOTIFY_CMD_INVALID=0,
    VC_STATECB_CMD_STRING,
    VC_DIALOG_STATE_CMD_STRING,
    VC_AUTHORIZATION_STATE_CMD_STRING,
    VC_SETTINGSCB_CMD_STRING,
    VC_VOLUMECB_CMD_STRING,
    VC_ERRORCB_CMD_STRING,
    VC_ALERTCB_CMD_STRING,
    VC_CODEPAIR_CMD_STRING,
    VC_AUDIO_CMD_STRING,
    VC_SKILLSTATUS_CMD_STRING,
    VC_APLDISP_CMD_STRING
}VC_NOTIFY_CMD;

typedef struct {
  string deviceid;
  string vastatus;
  string videoskillstatus;
}vcconfigjson;

typedef struct {
  SYSTEMUTIL_JSON_Item Jsonobject;
  SYSTEMUTIL_JSON_Item Jsonobject_param;
  SYSTEMUTIL_JSON_Item Jsonobject_voice_action;
  string command;
  string sdata;
}jsonpmdata;

typedef struct {
  char *sdkdata;
  char *policydata;
}client_notification_data;

/*
**************************************************************************
Function Definitions
**************************************************************************
*/

class Vccore
{
private:

/**
* @brief  Vccore is the default constructor for Vccore.
* @param  connection - Object to DBus Connection.
* param   serverPath - DBus Server Path.
* @return Returns VcDBusServer object.
*/
Vccore();

public:
/**
* @brief ~Vccore is the default destructor for Vccore
*/
~Vccore();


/**
* @brief VC_Serverinit static internal function which initializes the VCcore clients .
* @param -NA.
* @return void.
*/
static void VC_Serverinit();


/**
 *@brief Vc_Postcmd - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
static VC_STATUS VC_Postcmd(const std::string &dbusString,string &response);

/**
* @brief VC_Jsonparse static internal function which parses json payload  .
* @param -jsonpayload,string
* @return structure jsonpmdata(jsonobjects,string)
*/
static jsonpmdata VC_Jsonparse(const std::string& dbusString, string getitem);

/**
 * * @brief VC_NotifyStandbyOffCommand static internal function which triggers the StandbyOff command
 * * @param -None
 * * @return -None
 * */
static void VC_NotifyStandbyOffCommand(void);

/**
* @brief VC_Getcommandfromnotifystring static internal function which gets command data from jsonpayload
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static string VC_Getcommandfromnotifystring(SYSTEMUTIL_JSON_Item sdkjson_paramobject, string notifycmd);

/**
* @brief VC_GetMessageInCurrentLanguage static internal function which gets message string in currnet language
* @param -errorStringKey,defaultReturnString
* @return string.
*/
static string VC_GetMessageInCurrentLanguage(string errorStringKey, string defaultReturnString);

static void VC_UpdateAVSState(string stateString, bool wakeWordTone, bool endTone);


/**
* @brief VC_Configread static internal function which reads deviceid,status from vcdata.json
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static vcconfigjson VC_Configread();

/**
* @brief VC_Configread static internal function which reads deviceid,status from vcdata.json
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static VC_STATUS VC_Get_Client_Id(void);

/**
 *@brief VC_Configupdate static internal function which updates deviceid,status to vcdata.json
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
static bool VC_Configupdate(string updateparam,jsonpmdata sdkdata);

/**
 *@brief VC_HandleVADisabled - Handle response for disable VA request sent upon fatory reset
 *@param -None
 *@return None
 */
static void VC_HandleVADisabled(void);

/**
 *@brief VC_DeleteMQTTDB - API to delete MQTT DB
 *@param -None
 *@return VC_STATUS
 */
static VC_STATUS VC_DeleteMQTTDB(void);


/**
 *@brief VC_AvsParamUpdate static  internal function which updates deviceid,status to vcdata.json
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
static void VC_AvsParamUpdate(string updateparam, jsonpmdata* sdkdata);


/**
* @brief VC_Configcreate static internal function which creates vcdata.json and read
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static void VC_Configcreate() ;


/**
* @brief VC_Signaltoclients static internal function which creates vcdata.json and read
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static VC_STATUS VC_Signaltoclients(const char *policydata, const jsonpmdata& sdkpayload);

/**
* @brief VC_Signaltoclients static internal function which creates vcdata.json and read
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static VC_STATUS VC_SignaltoclientsWithDelay(char * policydata, char * sdkpayload, uint32_t delay);

/**
* @brief VC_updatepayload static internal function which creates vcdata.json and read
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static char* VC_updatepayload(char *policydata,jsonpmdata sdkpayload);

/**
 *@brief VC_Syncommand - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
static VC_STATUS VC_Syncommand(const std::string &command);

/**
* @brief VC_Synccmdresponse static internal function which creates vcdata.json and read
* @param -structure jsonpmdata(jsonobjects,string)
* @return string.
*/
static VC_STATUS VC_Synccmdresponse(const std::string &cmdstring,std::string &response);
static void VC_Regconnectedmode();


#ifdef ENABLE_VIM_SUPPORT
static void VC_RegisterVIM();
#endif
/**
 *@brief Vc_videoskill_enable -
 *@param str : NULL
 *@return void
 */
static void VC_Videoskillenable();

/**
 *@brief VC_Videoskilldisable -
 *@param str : NULL
 *@return void
 */
static void VC_Videoskilldisable();

/**
 *@brief HandleErrorsToBeDisplayed - Handles the errors to be displayed in APL APP
 *@param - None
 *@return VC_STATUS_FAILED on failure,  VC_STATUS_SUCCESS otherwise
 */
static VC_STATUS HandleErrorsToBeDisplayed(void);

/**
 *@brief VC_MQTTconnect - Initiates the mqtt connection
 *@param str : None
 *@return void
 */
void VC_MQTTconnect();

/**
 *@brief VC_SignOut - Initiates the alexa sign out
 *@param str : None
 *@return void
 */
static VC_STATUS VC_SignOut(void);

/**
 *@brief VC_HandleCancelSignInProcess - Cancel the login process for these steps
        1. Alexa,
        2. VideoSkill enablement,
        3. MQTT cert download,
        4. MQTT Iotcore connection
 *@param str : None
 *@return void
 */
static VC_STATUS VC_HandleCancelSignInProcess(void);

/**
 *@brief VC_HandleAlexaFeatureRequest - Fulfils the caller request according to the parameter
 *@param str : JSON object - {"enable":"true"/"false"}
 *@return void
 */
static VC_STATUS VC_HandleAlexaFeatureRequest(jsonpmdata pmdata);


VcSDKDBUSAdaptor *m_vcsdkadaptor;

};


/* Temporary  FUNCTION FOR SETLANGUAGE */
void vc_tempsetlanguage(jsonpmdata pmdata);

/**
 *@brief VC_HandleAuthStateChange static internal function which handles the change in auth state
 *@param - authorization status
 *@return nothing.
 */
static void VC_HandleAuthStateChange(string authStatus);

/**
 *@brief VC_HandleAFMAPPStateChange - Handling the Notification of the change in the state of the current OTT APP
 *@param appState - Name of the active OTT APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
static void VC_HandleAFMAPPStateChange(char* appName, bool appState);

/**
 *@brief  Sends the command to SDK to configure the
          features based on the different error status in sthe system
 *@param  featureSet : SDK features list to be configured
 *@param  enabled : falg which says the feature to be enabled or disabled
 *@return VC_STATUS -VC_STATUS_SUCCESS on no error, corresponding errors on failure
 */
static VC_STATUS VC_EnableSDKFeatures(unsigned int featureSet, bool enabled);

/**
 *@brief  This API check the different component state and accordingly
          activate or deactive the alexa SDK features
 *@param  featureStatus : ACTIVATE of DEACTIVE
 *@return VC_STATUS -VC_STATUS_SUCCESS on no error, corresponding errors on failure
 */
static VC_STATUS VC_CheckAndEnableSDKFeatures(FEATURE_STATUS featureStatus);

/**
 *@brief  VC_TimerCB : Calback on the expiry of the timer trigerred for error display
 *@param  handle : SYSTEMALARM_ALARM_HANDLE for the timer
 *@param  user_data_handle : user data passsed while creating the timer
 *@return None
 */
static void VC_TimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle);

/**
 *@brief  VC_SetLEDErrorTimeout : Function to set timer for turning off the LED set for error
 *@param  None
 *@return None
 */
static void VC_SetLEDErrorTimeout();

/**
 *@brief  VC_LEDErrorTimeoutCB : Calback on the expiry of the timer trigerred for turning off the LED set for error
 *@param  handle : SYSTEMALARM_ALARM_HANDLE for the timer
 *@param  user_data_handle : user data passsed while creating the timer
 *@return None
 */
static void VC_LEDErrorTimeoutCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle);

/**
 *@brief  VC_HandleLEDIndicator : Function to display LED indicator for various commands received from Alexa
 *@param  command : command received from Alexa
 *@return None
 */
static void VC_HandleLEDIndicator(string command);

/**
 *@brief  Sends the command to SDK to update  the
          boot time parameters like volume, playbackstate etc.in the system
 *@return VC_STATUS -VC_STATUS_SUCCESS on no error, corresponding errors on failure
 */
static void VC_UpdateSTBstatestosdkonbootup(void);

/**
 *@brief  Sets the Alexa Notification Messages, raised by vccore &
          Rendered by AVS Smart screen sdk
          on respective scenarios
 *@return None
 */
static void VC_SetVoiceNotificationMessages(SYSTEMUTIL_JSON_Item json_item);

/**
 *@brief  VC_HandleErrorDisplayTimerExpiry : Handler for Error display timer expiry event
 *@param  payload : payload for the handler
 *@return None
 */
EXTERNC void VC_HandleMsgDisplayTimerExpiry(void* payload);

/**
 *@brief  VC_HandleRequestAudioSyncTimerExpiry : Handler for Audio sync timer expiry event
 *@param  payload : payload for the handler
 *@return None
 */
EXTERNC void VC_HandleRequestAudioSyncTimerExpiry(void *payload);

/**
 *@brief  VC_HandleDelayedNotificationTimerExpiry : Handler for delayed notification event
 *@param  payload : payload for the handler
 *@return None
 */
EXTERNC void VC_HandleDelayedNotificationTimerExpiry(void *payload);

/**
* @brief VC_HandleAVSNotification - signal from avs sdk  about avssdk states events & notifications and other settings.
* @param str : signal is of format ":ver:appStatus:param".
* @return void.
*/
EXTERNC VC_STATUS VC_HandleAVSNotification(char *str);

/**
 *@brief VC_HandleAppStateChange - Handling the Notification of the change in the state of the APP
 *@param clientName - Name of the client (AFM, QML or WEBAPP)
 *@param appName - Name of the active OTT APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
EXTERNC void VC_HandleAppStateChange(char *clientName, char* appName, bool appState);

/**
 *@brief VC_HandleAppStateTransition - Handling the Notification of the change in the state of the APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
EXTERNC void VC_HandleAppStateTransition(bool appState);

/**
 *@brief VC_HandleCAStatus - Handling the change CA module status in the STB
 *@param authStatus - CA_ERROR_STATUS shall be referred
 *@return nothing.
 */
EXTERNC void VC_HandleCAStatus(CA_ERROR_STATUS errStatus);

/**
*@brief VC_HandleConnectionStatus - Handling the change in STB-server connectivity status
*@param nwm connection status - VWS_NWM_CONN_STATUS
*@return nothing.
*/
EXTERNC void VC_HandleConnectionStatus(VWS_NWM_CONN_STATUS status);

/**
 *@brief VC_HandleKeyEvent - Handling the action button event
 *@param pl_key_hci - key info
 *@return nothing.
 */
EXTERNC void VC_HandleKeyEvent(PL_KEY_HCI* pl_key_hci );

/**
* @brief  VC_HandleClientRequest  For parsing the Dbus string parsed for various commands from AVSSDK Process
* @param  dbusString             strings passed by Vac process
* @return 0 on Success & -1 on failure.
*/
EXTERNC VC_STATUS VC_HandleClientRequest(char *dbusString,char *responseString);

/**
 *@brief Form the command to be sent to SDK and send the same
 *@param numOfFeaturesToNotify - no of features to be configured in SDK
 *@param featureStatus - param t otell the feature to be enabled or disabled
 *@param pFeatureStatusInfo - pointer to the cached feature info
 *@return VC_STATUS - VC_STATUS_SUCCESS if no error, specific error otherwise(like VC_STATUS_INVALID_PARAMS)
 */
EXTERNC VC_STATUS VC_SendCommandForSDKFeatureConfig(uint32_t numOfFeaturesToNotify,
                                                                  bool featureStatus,
                                                                  VC_SDK_FEATURE_STATUS_INFO *pFeatureStatusInfo);
/**
 *@brief VC_HandleFactoryReset - Handling the Factory reset request
 *@param None
 *@return nothing.
 */

EXTERNC void VC_HandleFactoryReset(void);

/**
 *@brief - Notify to UX client for the status update
 *@param - JSON payload in this format { command: "", param: ""}
 *@return - void
 */
EXTERNC void VC_NotifytoIUXclients(char *payload);

/**
 *@brief - MW callback when power state is changed. This notify to AVS via SDK for the device power state change.
 *@param - Current Power state
 *@return - void
 */
EXTERNC void Vc_NotifyStandbyModeChange(OPERATING_MODES mode);

EXTERNC char* VC_TokenizeRequest(char * payload);

EXTERNC void VC_ValidateToken(const string & token, bool & status);

/**
 *@brief - MW callback when volume/mute status is changed. This notify to AVS via SDK for the device volume/mute state change.
 *@param - left_level
 *@param - right_lvevel
 *@param - Boolean Mute status
 *@return - void
 */
EXTERNC void VC_NotifyVolumeChange(BYTE  left_level, BYTE  right_level,   bool mute);

/**
 *@brief - Set the state Video skill enabled/failed; MQTT certificate downloaded/revoked/Connection failure
 *@param - current State
 *@return - void
 */
EXTERNC void VC_SetState(char *state);

EXTERNC char* vc_getTime();

EXTERNC void VC_SHIM_send_cmd( HDISHIM_VC_COMMANDS devCommands);

/**
 *@brief  VC_HandleSHIMNotification : Handler for shim notification
 *@param  dev_commands : command to process
 *@return None
 */
EXTERNC void VC_HandleSHIMNotification(HDISHIM_VC_COMMANDS dev_commands);

EXTERNC bool VC_GetAudioResourcesReleaseStatus(void);

EXTERNC void VC_DismissAlertIfActive(void);

EXTERNC void VC_FillDiagnosticsInfo(DIAGNOSTIC_PARAMETER *diagnostic_parameter);

#endif /*__VCCORE_H__*/

