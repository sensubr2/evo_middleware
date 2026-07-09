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
 * vccore.cpp
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the VCCORE module initialization related interfaces to datahandling
   of the vc component clients and AVS SDK
 */

#include <iostream>
#include <cstring>
#include <thread>
#include <errno.h>
#include <cstdlib>
#include <cstdio>
#include <dirent.h>
#include <errno.h>

#include <typeinfo>
#include "vcdbusserver.h"
#include "vcdbusclient.h"
#include "vcsdkdbusadaptor.h"
#include "vclog.h"
#include "vcapi.h"
#include "vccore.h"
#include "vccommon.h"
#include "policymanager.h"
#include <unordered_map>
#include <fstream>
#include <sstream>
#include "type.h"
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>


extern "C" {

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"

#include "apitype.h"
#include "apisvm.h"
#include "xt_t048.h"
#include "database.h"
#include "apisienq.h"
#include "xconn.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

#include "systemalarm.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "storage.h"

#include "apidlddg.h"
#include "diagnostics.h"
#include "nwm.h"
#include "ucos.h"
#include "vcvsk.h"
#include "vctask.h"
#include "middleware_headers.h"
#include "voiceinputmanager.h"
#include "apitype.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
    /* TODO: will be removed once we have a new definition in rnc_mqtt_interface.h. As of now its defined in
       rnc_mqtt_internal.h, which shouldn't be included here */
#ifndef RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM
#define RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM             (10)
#endif

#include "rnc_msg.h"
#include "rnc_mqtt_interface.h"
#include "rnc_mqtt_evo.h"
#endif
#include "joseapi.h"
}

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */


#include <poll.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

/* pcm files */
#include "med_state_privacy_mode_off_wav.h"
#include "med_state_privacy_mode_on_wav.h"
#include "med_ui_endpointing.wav.h"
#include "med_ui_wakesound.wav.h"
#include "med_ui_notification.wav.h"

using namespace std;

#define VC_DBUS_CLIENT_PAYLOAD_LENGTH 256
#define VC_DBUS_CLIENT_PAYLOAD_CMD_LENGTH VC_DBUS_CLIENT_PAYLOAD_LENGTH + 30

#define DEFAULT_CMDSIZE                 1
#define TEMP_DEVICEID                 "123456"
#define VOICECONTROLLER_STRING        "VOICE_CONTROLLER"
#define CFGDEVICEID                   "DEVICEID"
#define CFGVASTATUS                   "VASTATUS"
#define PARAMSTATE                    "state"
#define CFGDVASTATUS                  "DISABLED"
#define CFGEVASTATUS                  "AUTHORIZED"
#define CFGFVASTATUS                  "FAILED"
#define VC_VIDEO_SKILL_STATUS_STR     "VIDEOSKILL_STATUS"
#define VC_VIDEO_SKILL_STATUS_ENABLE  "ENABLE"
#define VC_VIDEO_SKILL_STATUS_DISABLE "DISABLE"
#define URL                           "url"
#define PARAMS                        "params"
#define PLAYER_STOPPED                "{\"command\":\"STATECHANGE\",\"params\":{\"playerstate\":\"STOPPED\"}}"
#define VCCORE_DEVICEID_PIPE_NAME_LENGTH 30
#define VCCORE_WRITE_BUFFER_SIZE         256
#define VCCORE_READ_BUFFER_SIZE          10
#define CLIENT_ACK_STRING                 "OK"
#define VCCORE_ALEXA_SPEAKER_MAX_LEN          30
#define TICKS_TO_MS                      (10)

#define PCM_AUDIO_SAMPLE_RATE         48
#define PCM_AUDIO_SAMPLE_SIZE         16
#define PCM_AUDIO_CHANNEL             2
#define WAV_FILE_HEADER_OFFSET        44

#define AUDIO_ACQUIRE_PAYLOAD         "{\"command\":\"AUDIO_RESOURCE\",\"params\":{\"type\":\"ACQUIRE\"}}"
#define AUDIO_RELEASE_PAYLOAD         "{\"command\":\"AUDIO_RESOURCE\",\"params\":{\"type\":\"RELEASE\"}}"
#define NOTIFICATION_ON_PAYLOAD       "{\"command\":\"NOTIFICATION\",\"params\":{\"type\":\"INDICATOR\",\"value\":\"ON\"}}"

std::map<std::string, std::string > VcSdkNotifyMap
{
    { "UNINITIALIZED", "DISABLED" },
    { "SKILLENABLED", "ENABLED" },
    { "UNRECOVERABLE_ERROR", "FAILED" },
    { "AUTHORIZING", "INPROCESS" },
    { "REFRESHED", "AUTHORIZED" }
};

#define VCDFILE "/mnt/flash/alexa/vcdata.json"
#define MAX_VC_CFG_READ_RETRY_COUNT 5

typedef enum _VC_Send_Commands_ /*Different type of VC COMMAND Requests */
{
    VC_CMD_INVALID = 0,
    VC_REGISTER_CMD,
    VC_DEREGISTER_CMD,
    VC_APPSTATE_CMD,
    VC_APPTRANSITION_CMD, /* OTT App launch triggered/App transition started */
    VC_GETPARAM_CMD,
    VC_RESPONSE_CMD,
    VC_ENABLEVA_CMD,
    VC_DISABLEVA_CMD,
    VC_RESET_CMD,
    VC_SETTINGS_CMD,
    VC_GETVASTATUS_CMD,
    VC_SKILLSTATUS_CMD,
    VC_CREATEVA_CMD,
    VC_STOPDIALOG_CMD,
    VC_GETACESSTOKEN_CMD,
    VC_SET_RESOURCE_AVAILABILTY,
    VC_SET_UI_READINESS,
    VC_STATECHANGE_CMD,
    VC_SIGNOUT_ALEXA_CMD,
    VC_ALEXA_FEATURE_CMD,
    VC_SET_VOICE_NOTIFICATION_MESSAGES
}VC_SEND_COMMANDS;

typedef enum _VC_Notification_Commands_ /*Different type of VC Notification commands to trigger LED indicator */
{
    VC_NOTIFICATION_CMD_INVALID = 0,
    VC_NOTIFICATION_DIALOG_ERROR_CMD,
    VC_NOTIFICATION_ALERT_ERROR_CMD,
    VC_NOTIFICATION_AUTHORIZATION_ERROR_CMD,
    VC_NOTIFICATION_AUTH_ERROR_CMD,
    VC_NOTIFICATION_CONNECTION_ERROR_CMD,
    VC_NOTIFICATION_MQTT_CONNECTION_ERROR_CMD,
    VC_NOTIFICATION_ERROR_CMD,
    VC_NOTIFICATION_LISTENING_CMD,
    VC_NOTIFICATION_THINKING_CMD,
    VC_NOTIFICATION_SPEAKING_CMD,
    VC_NOTIFICATION_IDLE_CMD,
    VC_NOTIFICATION_IDLE_INFO_CMD,
    VC_NOTIFICATION_ALERTCB_READY_CMD,
    VC_NOTIFICATION_ALERTCB_STARTED_CMD,
    VC_NOTIFICATION_ALERTCB_STOPPED_CMD,
    VC_NOTIFICATION_ALERTCB_COMPLETED_CMD,
    VC_NOTIFICATION_ALERTCB_SNOOZED_CMD,
    VC_NOTIFICATION_APLSHOW_NOTIFY_CMD,
    VC_NOTIFICATION_APLHIDE_NOTIFY_CMD,
    VC_NOTIFICATION_DND_ON_CMD,
    VC_NOTIFICATION_INDICATOR_ON_CMD,
    VC_NOTIFICATION_INDICATOR_OFF_CMD
}VC_NOTIFICATION_COMMANDS;

std::vector<std::string> synccmds{ "GETVASTATUS","SETTINGS","SKILLSTATUS", "APPTRANSITION"};

std::map<int, std::string > VcCommandsMap
{
    { VC_REGISTER_CMD, "REGISTER" },
    { VC_DEREGISTER_CMD, "DREGISTER" },
    { VC_APPSTATE_CMD, "APPSTATE" },
    { VC_APPTRANSITION_CMD, "APPTRANSITION" },
    { VC_CREATEVA_CMD, "CREATEVA" },
    { VC_ENABLEVA_CMD, "ENABLE" },
    { VC_DISABLEVA_CMD, "DISABLE" },
    { VC_RESET_CMD, "RESET" },
    { VC_GETPARAM_CMD, "GETPARAM" },
    { VC_RESPONSE_CMD, "RESPONSE" },
    { VC_SETTINGS_CMD, "SETTINGS" },
    { VC_SKILLSTATUS_CMD, "SKILLSTATUS" },
    { VC_GETVASTATUS_CMD, "GETVASTATUS" },
    { VC_STOPDIALOG_CMD, "STOPDIALOG" },
    { VC_GETACESSTOKEN_CMD, "GETACESSTOKEN" },
    { VC_SET_RESOURCE_AVAILABILTY, "SETRESOURCEAVAILABILITY" },
    { VC_STATECHANGE_CMD, "STATECHANGE" },
    { VC_SET_UI_READINESS, "SET_UI_READINESS" },
    { VC_SIGNOUT_ALEXA_CMD, "SIGNOUT_ALEXA" },
    { VC_ALEXA_FEATURE_CMD, "VC_FEATURE" },
    { VC_SET_VOICE_NOTIFICATION_MESSAGES, "SET_VOICE_NOTIFICATION_MESSAGES" }
};

std::map<int, std::string > VcNotificationCmdMap
{
    { VC_NOTIFICATION_DIALOG_ERROR_CMD, VC_AVS_SDK_DIALOG_ERROR },
    { VC_NOTIFICATION_ALERT_ERROR_CMD, VC_AVS_SDK_ALERT_ERROR },
    { VC_NOTIFICATION_AUTHORIZATION_ERROR_CMD, VC_AVS_AUTHORIZATION_ERROR },
    { VC_NOTIFICATION_AUTH_ERROR_CMD, VC_ERROR_AUTH },
    { VC_NOTIFICATION_CONNECTION_ERROR_CMD, VC_ERROR_CONNECTION },
    { VC_NOTIFICATION_MQTT_CONNECTION_ERROR_CMD, VC_ERROR_MQTT_CONNECTION },
    { VC_NOTIFICATION_ERROR_CMD, VC_ERRORCB_NOTIFY_STRING },
    { VC_NOTIFICATION_LISTENING_CMD, VC_SDK_STATE_LISTENING },
    { VC_NOTIFICATION_THINKING_CMD, VC_SDK_STATE_THINKING },
    { VC_NOTIFICATION_SPEAKING_CMD, VC_SDK_STATE_SPEAKING },
    { VC_NOTIFICATION_IDLE_CMD, VC_SDK_STATE_IDLE },
    { VC_NOTIFICATION_IDLE_INFO_CMD, VC_SDK_STATE_IDLE_INFO },
    { VC_NOTIFICATION_ALERTCB_READY_CMD, VC_ALERTCB_STATE_READY_STRING },
    { VC_NOTIFICATION_ALERTCB_STARTED_CMD, VC_ALERTCB_STATE_STARTED_STRING },
    { VC_NOTIFICATION_ALERTCB_STOPPED_CMD, VC_ALERTCB_STATE_STOPPED_STRING },
    { VC_NOTIFICATION_ALERTCB_COMPLETED_CMD, VC_ALERTCB_STATE_COMPLETED_STRING },
    { VC_NOTIFICATION_ALERTCB_SNOOZED_CMD, VC_ALERTCB_STATE_SNOOZED_STRING },
    { VC_NOTIFICATION_APLHIDE_NOTIFY_CMD, VC_APLHIDE_NOTIFY_STRING },
    { VC_NOTIFICATION_APLSHOW_NOTIFY_CMD, VC_APLSHOW_NOTIFY_STRING },
    { VC_NOTIFICATION_DND_ON_CMD, VC_COMMAND_DND_ON},
    { VC_NOTIFICATION_INDICATOR_ON_CMD, VC_COMMAND_NOTIFICATION_INDICATOR_ON},
    { VC_NOTIFICATION_INDICATOR_OFF_CMD, VC_COMMAND_NOTIFICATION_INDICATOR_OFF}
};

/*
 ******************************************************************************
 *List of Static Variables
 ******************************************************************************
 */

static SYSTEMUTIL_CTX_Context f_vc_dbusmsg_ctx = NULL;
static SYSTEMUTIL_CTX_Context f_vc_vcdatamsg_ctx = NULL; /*voice cotnroller data */
static bool f_enable_disable_commandcall=FALSE;
static OTT_APP_STATE f_isOTTAppState = OTT_APP_INACTIVE;
static bool f_caErrorPresent = true;
static bool f_isBoxConnected = false;
static VC_SDK_FEATURE_STATUS_INFO f_sdk_featureStatusInfo[MAX_NUM_FEATURES_CONFIGURABLE] = {{ VC_FEATURE_DIALOG, "DIALOG", false},
                                                                                            { VC_FEATURE_ALERT_PLAYBACK, "ALERTS", false} };
static bool f_isAuthorized = false;
static bool f_isAlarmActive = false;
static bool f_retainAlertUI = false;
static bool f_voiceAction = FALSE;

static VC_AVS_STATE f_avsState = IDLE;
static bool f_isLogoutInProgForFactReset = false;
static MEDIAPLAYER_CLIENT_HANDLE f_client_handle = INVALID_PLAYER_CLIENT_HANDLE;
static bool f_isStbInStandby = FALSE;
SYSTEMALARM_ALARM_HANDLE f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
SYSTEMALARM_ALARM_HANDLE f_led_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
SYSTEMALARM_ALARM_HANDLE client_notification_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
static bool f_isOnBootup = true;
static char f_volumenotify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= { 0 };
static char f_plystatenotify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= PLAYER_STOPPED;
static char f_powerstatenotify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= { 0 };
static SYSTEMUTIL_JSON_Item voiceNotificationMessages = NULL;
static client_notification_data delayed_notification_data = { 0 };

#ifdef ENABLE_VIM_SUPPORT
static USHORT f_vim_clientId = 0xFFFF;
STATUS VIM_handler(VIM_VoiceData_t* payload);
#endif
static bool f_isMQTTConnected = false; /* To keep the mqtt broker connection status */
static bool f_isAlexaEnabled = false; /* To keep the UI request for Alexa state change */
static bool f_isUIReady = false; /* To denote whether UI is ready */
static SYSTEMALARM_ALARM_HANDLE f_alarm_request_audio_sync_handle = SYSTEMALARM_HANDLE_ILLEGAL;
static char *f_req_sync_payload = NULL;
static bool f_is_audio_device_acquired = false; /* To keep the status of audio device is in use by AVS */
static bool f_is_dnd_enabled = false; /* To keep the status of do not disturb */
static bool f_is_alert_active = false; /* To keep status of alert in progress */
static bool f_is_pending_notification_available = false; /* To keep the status of pending notifications*/
static bool f_is_acl_connected = false; /* To keep status of AVS connected with ACL (Amazon S3 access control lists) */
static VIM_AUDIO_PIPE_STATE f_ffv_pipe_state = VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE;
static std::string f_active_alert_id = std::string();

static NDS_TIME f_last_vsk_received_time = {0};
static char *f_last_vsk_payload = NULL;

static void VC_HandleAuthStateChange(string authStatus);
static void VC_HandleAFMAPPStateChange(char* appName, bool appState);
static VC_STATUS VC_EnableSDKFeatures(unsigned int featureSet, bool enabled);
static bool VC_HoldVSKCommandsUntilAudioResourceAvailable(char *str);
static void VC_CancelPendingVSKRequest(void);
static void VC_RetriggerPendingVSKRequest(void);
static void VC_PlayPCMData(VC_PCM_PLAY_TONE tone);
static VC_STATUS VC_UnmuteSTB(const std::string& activeclient, const jsonpmdata& sdkdata);
static VC_STATUS VC_SendCommandToClient(const std::string& client, const std::string& cmd, const std::string& appName="");
static VC_STATUS VC_IUX_NotifyAlexaFeatureAvailable();
static void VC_StoreLastVSKInfo(const jsonpmdata& sdkdata);
static void VC_UpdateConnectionInfo(const jsonpmdata& sdkdata);

static STATUS GetOsdLanguage(ISO639 *lang);

/*
 ******************************************************************************
 *Function Definitions
 ******************************************************************************
 */

/**
 *@brief Vccore - constructor function of vccore
 *@param connection    dbus connection
 *@param clientpath    dbus path
 *@param clientName    dbus Name
 *@return None.
 */
Vccore::Vccore()
{
    VC_LOG_FN_ENTRY();
}

/**
 *@brief ~Vccore is the default destructor for Vccore
 */
Vccore::~Vccore()
{
    VC_LOG_INFO1(("VcDBusServer Destructor: "));
}

static STATUS GetOsdLanguage(ISO639 *box_language)
{
    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    status = STORAGE_API_GetGeneralSettings(&general_settings);

    if (status == OK)
    {
        *box_language = general_settings.box_language;
    }

    return status;
}

/**
 *@brief VC_Configcreate static internal function which creates vcdata.json and read
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
void Vccore::VC_Configcreate()
{
    FILE * pVCDfile;
    SYSTEMUTIL_JSON_Item jsonObject;
    char *pbuffer = NULL;
    char *deviceid;
    char *VCStatus;
    VC_LOG_INFO1((" VC_Configcreate"));

    pVCDfile = fopen(VCDFILE, "w+");
    if (pVCDfile != NULL)
    {
        jsonObject = SYSTEMUTIL_JSON_Item_CreateObject(f_vc_vcdatamsg_ctx);
        if (jsonObject == NULL)
        {
            VC_LOG_INFO1((" SYSTEMUTIL_JSON_Item_CreateObject -> Failed"));
        }

        deviceid = TEMP_DEVICEID;
        {
            SYSTEMUTIL_JSON_Object_AddItem(
                jsonObject,
                CFGDEVICEID,
                SYSTEMUTIL_JSON_Item_CreateString((const char *) deviceid, f_vc_vcdatamsg_ctx));
        }

        VCStatus = (char *)CFGDVASTATUS;
        {
            SYSTEMUTIL_JSON_Object_AddItem(
                jsonObject,
                CFGVASTATUS,
                SYSTEMUTIL_JSON_Item_CreateString((const char *) VCStatus, f_vc_vcdatamsg_ctx));
        }
        SYSTEMUTIL_JSON_Object_AddItem(
                jsonObject,
                VC_VIDEO_SKILL_STATUS_STR,
                SYSTEMUTIL_JSON_Item_CreateString((const char *) VC_VIDEO_SKILL_STATUS_DISABLE, f_vc_vcdatamsg_ctx));

        if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(jsonObject, f_vc_vcdatamsg_ctx)))
        {
            VC_LOG_INFO1(("%s %d pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
        }

        fwrite(pbuffer, sizeof(char), string(pbuffer).size(), pVCDfile);
        if(pbuffer!=NULL)
            VC_FreeStaticP(pbuffer);
        if(jsonObject!=NULL)
            SYSTEMUTIL_JSON_Item_Delete(jsonObject);

        fclose(pVCDfile);
    }
}

/**
 *@brief VC_Configread static internal function which reads deviceid,status from vcdata.json
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
vcconfigjson Vccore::VC_Configread()
{
    string avssdkstatus;

    FILE * pVCDfile;
    SYSTEMUTIL_JSON_Item jsonObject, l_json_object;
    int length;
    char *data = NULL;
    string VCStatus;
    vcconfigjson vccfgdata;
    VC_LOG_INFO1((" VC_Configread"));
    pVCDfile = fopen(VCDFILE, "rb");
    if (pVCDfile != NULL)
    {
        fseek(pVCDfile, 0L, SEEK_END);
        length = (int) ftell(pVCDfile);
        fseek(pVCDfile, 0L, SEEK_SET);
        data = (char*) malloc(length);
        fread(data, sizeof(char*), length, pVCDfile);
        fclose(pVCDfile);
    }

    if ((jsonObject = SYSTEMUTIL_JSON_Parse(data, f_vc_vcdatamsg_ctx)) == NULL)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
    }

    l_json_object = SYSTEMUTIL_JSON_Object_GetItem(jsonObject, CFGVASTATUS);
    if (l_json_object != NULL)
    {
        vccfgdata.vastatus = SYSTEMUTIL_JSON_Item_GetString(l_json_object);
        VC_LOG_INFO1((" avssdkstatus STATUS from vcconfig :%s", vccfgdata.vastatus.c_str()));
    }

    l_json_object = SYSTEMUTIL_JSON_Object_GetItem(jsonObject, CFGDEVICEID);
    if (l_json_object != NULL)
    {
        vccfgdata.deviceid = SYSTEMUTIL_JSON_Item_GetString(l_json_object);
        VC_LOG_INFO1(("  vcconfig deviceid :%s", vccfgdata.deviceid.c_str()));
    }

    l_json_object = SYSTEMUTIL_JSON_Object_GetItem(jsonObject, VC_VIDEO_SKILL_STATUS_STR);
    if (l_json_object != NULL)
    {
        vccfgdata.videoskillstatus = SYSTEMUTIL_JSON_Item_GetString(l_json_object);
        VC_LOG_INFO1(("  vcconfig VideoSkill status :%s", vccfgdata.videoskillstatus.c_str()));
    }

    if(jsonObject)
    {
        SYSTEMUTIL_JSON_Item_Delete(jsonObject);
    }

    return vccfgdata;

}

/**
 *@brief VC_Configupdate static internal function which updates deviceid,status to vcdata.json
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
void Vccore::VC_AvsParamUpdate(string updateparam, jsonpmdata* sdkdata)
{
    char *pbuffer = NULL;
    string authstatus;
    char *notifystr,*item;
    vcconfigjson vccfgdata;
    SYSTEM_STATUS return_status;
    string response = " ";
    Vccore * pVccore;
    SYSTEMUTIL_JSON_Item l_json_object = NULL;


    if(updateparam == CFGVASTATUS)
    {
        item = (char*)PARAMSTATE;
    }

    l_json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkdata->Jsonobject_param, item);
    if (l_json_object != NULL)
    {
        authstatus = (char*) SYSTEMUTIL_JSON_Item_GetString(l_json_object);
        VC_LOG_INFO1(("   NOTIFY AUTHORIZATION INPUTS  authstatus:%s", string(authstatus).c_str()));

        if (updateparam == "VASTATUS")
        {
            for (auto itr = VcSdkNotifyMap.begin(); itr != VcSdkNotifyMap.end(); ++itr)
            {
                if (itr->first== authstatus)
                {
                       notifystr=(char*)itr->second.c_str();
                       /**** Handle the case authorization already complete, just token refershed ****/
                       VC_HandleAuthStateChange(notifystr);

                       if((itr->second==CFGDVASTATUS) || (itr->second==CFGFVASTATUS))
                       {
                           VC_HandleVADisabled();
                       }
                       break;
                }
            }
            SYSTEMUTIL_JSON_Object_ReplaceItem(
                sdkdata->Jsonobject_param,
                item,
                SYSTEMUTIL_JSON_Item_CreateString((const char *) notifystr, f_vc_vcdatamsg_ctx));
        }
        if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(sdkdata->Jsonobject_param, f_vc_vcdatamsg_ctx)))
        {
            VC_LOG_INFO1(("%s %d SDKAVS PARAM UPDATED pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
        }
        if(authstatus=="UNRECOVERABLE_ERROR")
        {
            vccfgdata = pVccore->VC_Configread();
            VC_LOG_INFO1(("    VCCONFIG JSON  avssdkstatus:%s, videoskillstatus:%s", vccfgdata.vastatus.c_str(), vccfgdata.videoskillstatus.c_str()));
            /*once STB is deregistered from external device, VC expects event from alexasdk but as of now there is no notification to VC
              this code is added using UNRECOVERABLE_ERROR to over come above problem */
            if (vccfgdata.vastatus == "ENABLED") // vcconfig status is ENABLE and received UNRECOVERABLE_ERROR  call DISABLE VA
            {
                f_enable_disable_commandcall=TRUE;
                return_status = pVccore->VC_SignOut();
            }
            /* As Authorization has failed with UNRECOVERABLE_ERROR and we are signing out Alexa. Disable the Video Skill as well.
                Video skill will be enabled again as part of Alexa sign-in process.
                deleteSkill to the CP is skipped here, as it requires access token which can be fethced only if Alexa is enabled.
            */
            if (vccfgdata.videoskillstatus == VC_VIDEO_SKILL_STATUS_ENABLE)
            {
                /* VideoSkill is enable, disable it */
                jsonpmdata vskStatus = {0};
                VC_LOG_INFO1(("UNRECOVERABLE_ERROR; Disabling VideoSkill"));
                vskStatus.sdata = string(VC_VIDEO_SKILL_STATUS_DISABLE).c_str();
                Vccore::VC_Configupdate(VC_VIDEO_SKILL_STATUS_STR, vskStatus);
            }
        }
    }
    else
    {
         VC_LOG_INFO1(("SYSTEMUTIL_JSON_Object_GetItem FAILED  "));
    }
    if(pbuffer)
        VC_FreeStaticP(pbuffer);
}

/**
 * @brief VC_deleteDB - Delete the DB Files
 * @param dbPath - Delete the files in the given oath and directory itself
 * @return status -1 on failure 0 on success
 */
static int VC_deleteDB(char * dbPath)
{
    struct dirent *entry;
    int status = FAILURE;

    VC_LOG_INFO1(("Entry dbPath %s", dbPath));

    DIR *dir = opendir((char*)dbPath);

    if (dir == NULL) {
        return status;
    }
    while ((entry = readdir(dir)) != NULL) {
        string pathStr =  string(dbPath);
        string fileName = string(entry->d_name);
        pathStr.append(entry->d_name);

        VC_LOG_INFO1(("File...%s", entry->d_name));
        VC_LOG_INFO1(("File absolute path  ...%s", pathStr.c_str()));

        if ((fileName == ".") || (fileName == "..")) {
            status = SUCCESS;
            continue;
        }

        VC_LOG_INFO1(("Removing file ...%s", pathStr.c_str()));
        status = remove(pathStr.c_str());
        if (SUCCESS != status)
        {
            VC_LOG_INFO1(("Failed to remove file error ...%s",  strerror(errno)));
            break;
        }
    }

    if (status == SUCCESS) {
        VC_LOG_INFO1(("Directory is empty ...Removing it"));
        closedir(dir);

        status = rmdir((char*)dbPath);
        if (status != SUCCESS){
            VC_LOG_INFO1(("Failed to delete the folder : error : %s", strerror(errno)));
        }
    }
    else {
        VC_LOG_INFO1(("Failed to delete some of the DB Files error : %s",strerror(errno)));
    }

    VC_LOG_INFO1(("Exit"));
    return status;
}

/**
 *@brief VC_DeleteMQTTDB - Invokes the detele db for MQTT path
 *@param -None
 *@return None
 */
VC_STATUS Vccore::VC_DeleteMQTTDB(void)
{
    char dbPath[MAX_AVS_DB_PATH_LEN] = {0};
    char *dbconfig = NULL;
    VC_STATUS retStatus = VC_STATUS_FAILED;

    VC_LOG_INFO1((" VC_DeleteMQTTDB Entry"));

    VCGetMqttDBPath(&dbconfig);
    snprintf(dbPath, MAX_AVS_DB_PATH_LEN-1, "%s%s",dbconfig, "/");

    if (VC_deleteDB(dbPath) == SUCCESS)
    {
        VC_LOG_INFO1(("Successfully deleted DB "));
        retStatus = VC_STATUS_SUCCESS;
    }
    else
    {
        VC_LOG_INFO1(("Failed to delete DB "));
    }

    VC_LOG_INFO1((" VC_DeleteMQTTDB Exit"));
    return retStatus;
}

/**
 *@brief VC_HandleVADisabled - Handle response for disable VA request sent upon fatory reset
 *@param -None
 *@return None
 */
void Vccore::VC_HandleVADisabled(void)
{
    uint8_t* dbPath = NULL;
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH];
    string response = " ";
    uint32_t ledIndicator = 0;
    VC_STATUS status = VC_STATUS_FAILED;

    VC_LOG_INFO1(("VC_HandleVADisabled.. Entry"));

    /* Disable DND flag on signout */
    f_is_dnd_enabled = false;

    /* Turn OFF any LED during signout */
    status = VC_GetVoiceLedIndicatorVal(&ledIndicator);
    VC_LOG_INFO1(("status :0x%x ledIndicator :0x%x", status, ledIndicator));
    APISetFrontPanelIndicatorEx(ledIndicator, (BOOLEAN)FALSE, LED_YELLOW);

    if (true == f_isLogoutInProgForFactReset)
    {
        f_isLogoutInProgForFactReset = false;

        VC_LOG_INFO1(("Logout initiated for factory reset is complete"));

        VCGetAVSDBPath(&dbPath);

        snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,
                             "%s%s%s",
                             "{\"command\":\"DELETEDB\", \"params\":{\"dbPath\":\"", dbPath, "\"}}");

        VC_LOG_INFO1(("Send command to delete the DB files %s", notify_str));

        Vccore::VC_Postcmd(string(notify_str).c_str(), response);

        if ("SUCCESS" == response)
        {
            VC_LOG_INFO1(("AVS DB deleted "));

            /**** Delete the MQTT DB files ****/
            if (VC_STATUS_SUCCESS == VC_DeleteMQTTDB())
            {
                /**** Notify that all DB files are deleted ****/
                VC_DBDeletedCb();
            }
            else
            {
                VC_LOG_INFO1(("Failed to delete MQTT DB files"));
            }
        }
        else
        {
            VC_LOG_INFO1(("Failed to delete AVS DB files"));
        }
    }

    VC_LOG_INFO1(("VC_HandleVADisabled.. Exit"));
}


/**
 *@brief VC_Configupdate static internal function which updates deviceid,status to vcdata.json
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return bool : TRUE-updated configfile and need to notify  clients ,  FALSE - no notify to clients.
 */
bool Vccore::VC_Configupdate(string updateparam, jsonpmdata sdkdata)
{
    char *data = NULL;
    int length = 0;
    char *pbuffer = NULL;
    FILE * filePtr;
    string authstatus;
    const char *notifystr, *item;
    SYSTEMUTIL_JSON_Item l_json_object = NULL, l_pmjson_response = NULL;
    bool notify2client=0;

    filePtr = fopen(VCDFILE, "rb");
    if (filePtr != NULL)
    {
        fseek(filePtr, 0L, SEEK_END);
        length = (int) ftell(filePtr);
        fseek(filePtr, 0L, SEEK_SET);
        data = (char*) malloc(length);
        fread(data, sizeof(char*), length, filePtr);
        fclose(filePtr);
    }

    if ((l_pmjson_response = SYSTEMUTIL_JSON_Parse(data, f_vc_vcdatamsg_ctx)) == NULL)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
    }

    if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(l_pmjson_response, f_vc_vcdatamsg_ctx)))
    {
        VC_LOG_INFO1(("%s %d VCDATA pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
    }

    if(updateparam==CFGVASTATUS)
    {
        item=(char*)PARAMSTATE;
        l_json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkdata.Jsonobject_param, item);
        if (l_json_object != NULL)
        {
            authstatus = (char*) SYSTEMUTIL_JSON_Item_GetString(l_json_object);
            VC_LOG_INFO1(("   NOTIFY AUTHORIZATION INPUTS authstatus:%s,f_enable_disable_commandcall=%d", string(authstatus).c_str(),f_enable_disable_commandcall));
            if((authstatus==CFGDVASTATUS) || (authstatus==CFGEVASTATUS))
            {
                /**** Update sdk features according to authorization status ****/
                VC_HandleAuthStateChange(authstatus);

                if((authstatus==CFGDVASTATUS) || (authstatus==CFGFVASTATUS))
                {
                    VC_HandleVADisabled();
                }

                if(f_enable_disable_commandcall==TRUE)
                {
                     VC_LOG_INFO1(("   NOTIFY AUTHORIZATION INPUTS authstatus:%s", string(authstatus).c_str()));

                     if (updateparam == "VASTATUS")
                     {
                         notifystr=(char *)authstatus.c_str();
                         /* temp code till video skill enabled*/
                         if(authstatus==CFGEVASTATUS)
                            {
                               VC_LOG_INFO1(("%s %d VCDATA pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
                               notifystr = "ENABLED";
                            }
                            f_enable_disable_commandcall=FALSE;
                         /* temp code till video skill enabled*/
                         SYSTEMUTIL_JSON_Object_ReplaceItem(
                             l_pmjson_response,
                             "VASTATUS",
                             SYSTEMUTIL_JSON_Item_CreateString((const char *) notifystr, f_vc_vcdatamsg_ctx));


                     }

                     // free old memory
                     if (pbuffer)
                     {
                         VC_FreeStaticP(pbuffer);
                         pbuffer = NULL;
                     }

                     if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(l_pmjson_response, f_vc_vcdatamsg_ctx)))
                     {
                         VC_LOG_INFO1(("%s %d VCDATA UPDATED pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
                     }

                     filePtr = fopen(VCDFILE, "wb");
                     if (filePtr != NULL)
                     {
                         fwrite(pbuffer, sizeof(char), string(pbuffer).size(), filePtr);
                         notify2client=TRUE;
                         fclose(filePtr);
                     }
                }
            }
        }
        else
        {
             VC_LOG_INFO1(("SYSTEMUTIL_JSON_Object_GetItem FAILED  "));
        }
        if(l_pmjson_response)
            SYSTEMUTIL_JSON_Item_Delete(l_pmjson_response);
        if(pbuffer)
            VC_FreeStaticP(pbuffer);
    }
    else if(updateparam==CFGDEVICEID)
    {
        if(!sdkdata.sdata.empty())
        {
            SYSTEMUTIL_JSON_Object_ReplaceItem(
            l_pmjson_response,
            CFGDEVICEID,
            SYSTEMUTIL_JSON_Item_CreateString((const char*)sdkdata.sdata.c_str(), f_vc_vcdatamsg_ctx));
            if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(l_pmjson_response, f_vc_vcdatamsg_ctx)))
            {
                VC_LOG_INFO1(("%s %d VCDATA UPDATED pbuffer json data  msg %s", __FUNCTION__, __LINE__, pbuffer));
            }
            filePtr = fopen(VCDFILE, "wb");
            if (filePtr != NULL)
            {
                fwrite(pbuffer, sizeof(char), string(pbuffer).size(), filePtr);
                fclose(filePtr);
            }
            if(pbuffer)
            {
                VC_FreeStaticP(pbuffer);
            }
        }
    }
    else if(updateparam == VC_VIDEO_SKILL_STATUS_STR)
    {
        SYSTEMUTIL_JSON_Object_ReplaceItem(
            l_pmjson_response,
            VC_VIDEO_SKILL_STATUS_STR,
            SYSTEMUTIL_JSON_Item_CreateString((const char*)sdkdata.sdata.c_str(), f_vc_vcdatamsg_ctx));
            if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(l_pmjson_response, f_vc_vcdatamsg_ctx)))
            {
                VC_LOG_INFO1(("%s %d VCDATA UPDATED pbuffer json data %s:%s", __FUNCTION__, __LINE__, VC_VIDEO_SKILL_STATUS_STR, pbuffer));
            }
            filePtr = fopen(VCDFILE, "wb");
            if (filePtr != NULL)
            {
                fwrite(pbuffer, sizeof(char), string(pbuffer).size(), filePtr);
                fclose(filePtr);
            }
            if(pbuffer)
            {
                VC_FreeStaticP(pbuffer);
            }
    }

    return notify2client;
}

VC_STATUS Vccore::VC_Get_Client_Id(void)
{
    VC_STATUS status = VC_STATUS_SUCCESS;
    char *deviceid = NULL;
    ULONG  number_of_valid_bytes = 0;
    size_t ca_std_id_len = 0;
    UBYTE stb_id[VC_HEX_BYTE_STRING_LEN + 1] = { 0 };
    USHORT idx = 0;
    jsonpmdata devicedata;
    UBYTE ca_stb_id[VC_DBUS_CLIENT_NOTIFYPAYLOAD_LENGTH] = {0};

    /* This is workaround to avoid writing to flash every time this method gets called (on NW state switching)*/
    /* Refactor in future sprints */
    static bool deviceIdPersisted = false;

    VC_LOG_INFO1(("vc_get_client_id"));
    /* Get the unique device ID  */
    if(!deviceIdPersisted
            && (OK == ENGAPIDiagnosticsGetCaChipId(ca_stb_id, &number_of_valid_bytes))
            && (number_of_valid_bytes > 0))
    {
        number_of_valid_bytes = (number_of_valid_bytes < (VC_DBUS_CLIENT_NOTIFYPAYLOAD_LENGTH/VC_HEX_BYTE_STRING_LEN))?
        number_of_valid_bytes:VC_DBUS_CLIENT_NOTIFYPAYLOAD_LENGTH/VC_HEX_BYTE_STRING_LEN;
        ca_std_id_len = (number_of_valid_bytes * VC_HEX_BYTE_STRING_LEN ) + 1;
        VC_LOG_INFO1(("No of Valid Bytes[%d] CA STB ID Len[%d]", number_of_valid_bytes, ca_std_id_len));
        deviceid = (char*)VC_AllocStaticP((uint32_t)(ca_std_id_len + 1));
        if(deviceid != NULL)
        {
            memset_s( (void*)deviceid, (size_t)(ca_std_id_len + 1), 0, (size_t)(ca_std_id_len + 1));
            for (idx = 0; idx < number_of_valid_bytes; idx++)
            {
                snprintf((char *)stb_id, (size_t)(VC_HEX_BYTE_STRING_LEN + 1), "%02x", ca_stb_id[idx]);
                strncat_s(deviceid, ca_std_id_len,(char*) stb_id, (size_t)VC_HEX_BYTE_STRING_LEN);
                VC_LOG_INFO1(("client_id Len [%d] %s",idx, stb_id));
            }
            devicedata.sdata = string(deviceid).c_str();
            VC_LOG_INFO1(("client_id Len [%d] %s", ca_std_id_len - 2, devicedata.sdata.c_str()));
            Vccore::VC_Configupdate(CFGDEVICEID, devicedata);
            deviceIdPersisted = true;
        }
    }
    else
    {
        VC_LOG_INFO1(("ENGAPIDiagnosticsGetCaChipId failed"));
        status = VC_STATUS_FAILED;
    }

    if (deviceid) {
        VC_FreeStaticP(deviceid);
        deviceid = NULL;
    }

    return status;
}

#ifdef ENABLE_VIM_SUPPORT
STATUS VIM_handler(VIM_VoiceData_t* payload)
{
    char fifo_path[VIM_AUDIO_PIPE_NAME_LENGTH] = {0};
    uint32_t dbus_response = 0;
    STATUS ret = OK;
    string response = " ";
    VIM_VoiceData_t *voice_event_pld = (VIM_VoiceData_t *)payload;

    VC_LOG_FN_ENTRY();
    if((VIM_AUDIO_PIPE_STATE_AVAILABLE == voice_event_pld->pipe_state)&&
        ((VIM_SRC_TYPE_MIC == voice_event_pld->src_type)||
        (VIM_SRC_TYPE_BT== voice_event_pld->src_type)))
    {
        VC_LOG_INFO1((" VIM_handler: Audio Pipe [%s] Available ",voice_event_pld->audio_pipe_name));
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        strcpy_s(fifo_path,VIM_AUDIO_PIPE_NAME_LENGTH,voice_event_pld->audio_pipe_name);
#else
        strcpy(fifo_path,voice_event_pld->audio_pipe_name);
#endif
        /*
        * As for example, below dbus command is sent to AVS
        * {"command":"MIC_START_MONITOR","params":{"fifo":"/fifo/AUH_0"}}
        * TODO : We may need to append src type in case voice data recived
        * from BT and seperate FIFO is used for BT
        */
        char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH];
        snprintf(notify_str,VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH, "%s%s%s", "{\"command\":\"MIC_START_MONITOR\",\"params\":{\"fifo\":\"",fifo_path,"\"}}");
        dbus_response = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
        /* TODO :dbus return status need to be fixed in VcDbusClient::vcsendcmd*/
        if(VC_STATUS_SUCCESS == dbus_response)
        {
            ret = VIM_StartAudio(f_vim_clientId, voice_event_pld->src_type, VIM_AUDIO_FORMAT_TYPE_PCM_16KHz);
            VC_LOG_INFO1((" VIM_handler : Requested to start the MIC and response=%d",ret));
        }
    }
    /* Update ffv pipe state */
    f_ffv_pipe_state = voice_event_pld->pipe_state;
    VC_LOG_INFO1((" VIM_handler : f_ffv_pipe_state[%d]", f_ffv_pipe_state));
    VC_LOG_FN_EXIT(ret);
    return ret;
}
#endif /*ENABLE_VIM_SUPPORT*/

/* Unused now */
void VC_HandleMicOnOffControl(bool isMicOn)
{
    uint32_t dbus_response = 0;
    string response = " ";
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH + 1];

    /*
     * As for example, below dbus command is sent to AVS
     * {"command":"MIC_STATUS_NOTIFICATION","params":{"micOn":"TRUE/FALSE"}}
     */
    snprintf(notify_str,
        VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,
        "%s%s%s",
        "{\"command\":\"MIC_STATUS_NOTIFICATION\",\"params\":{\"micOn\":\"", isMicOn ? "TRUE" : "FALSE", "\"}}");
    VC_LOG_INFO1(("VC_HandleMicOnOffControl: notify_str[%s]", notify_str));
    dbus_response = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
    VC_LOG_INFO1(("VC_HandleMicOnOffControl: Requested to stop MIC and response=%d", dbus_response));
}

void VC_Vwsnwm_state_update_cb( VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_info)
{
    vcconfigjson vccfgdata;
    SYSTEM_STATUS return_status;
    string response = " ";
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("Connection status callback update %d", status));

    if(status==VWS_NWM_CONN_STATUS_CONNECTED)
    {
        Vccore::VC_Get_Client_Id();
        vccfgdata = Vccore::VC_Configread();
        VC_LOG_INFO1(("    VCCONFIG JSON  avssdkstatus:%s", vccfgdata.vastatus.c_str()));
        VC_LOG_INFO1(("    VCCONFIG JSON  deviceid:%d", vccfgdata.deviceid));
        if (!vccfgdata.deviceid.empty())
        {
           char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH];
           snprintf(notify_str,VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH, "%s%s%s", "{\"command\":\"CREATEVA\",\"params\":{\"deviceid\":\"",vccfgdata.deviceid.c_str(),"\"}}");
           return_status = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
        }
        if(f_isOnBootup)
        {
             /* Do VC session signout if VA status is enabled and Skill status still not enabled. */
             if (vccfgdata.vastatus=="ENABLED" && vccfgdata.videoskillstatus == VC_VIDEO_SKILL_STATUS_DISABLE)
             {
                /* Recreate config */
                 Vccore *pVccore;
                 pVccore->VC_Configcreate();
                 pVccore->VC_Get_Client_Id();

                 vccfgdata = Vccore::VC_Configread();
                 VC_LOG_INFO1(("    VCCONFIG JSON  avssdkstatus:%s", vccfgdata.vastatus.c_str()));

                 // Signout from Alexa
                 pVccore->VC_SignOut();
             }

             if (vccfgdata.vastatus=="ENABLED")// && return_status==TRUE) this comment code should add once sdk supports
             {
                char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH];
                snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"ENABLE\",\"params\":{\"logLevel\":\"DEBUG9\"}}");
                VC_LOG_INFO1((" VC_Postcmd  ENABLE  as STATUS AUTHORIZED "));
                return_status = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
             }

             f_isOnBootup = false;
        }
    }

    VC_HandleConnectionStatus(status);
    if (VWS_NWM_CONN_STATUS_CONNECTED == status)
    {
        char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH];
        snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"NWMSTATECHANGE\",\"params\":{\"connectedstate\":\"TRUE\"}}");
        return_status = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
    }

    VC_LOG_FN_EXIT();
}

/* VCTASK_EVENT_SHIM_NOTIFICATION */
void VC_HandleSHIMNotification(HDISHIM_VC_COMMANDS dev_commands)
{
    SYSTEM_STATUS       return_status = OK;
    string              response = " ";
    char                notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH + 1] = {0};

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VC_HandleSHIMNotification: dev_commands[%d]", dev_commands));
    switch (dev_commands)
    {
        case HDISHIM_VC_COMMAND_AUDIO_OPEN:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"OPEN\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER OPEN "));
        }
        break;
        case HDISHIM_VC_COMMAND_AUDIO_CLOSE:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"CLOSE\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER CLOSE "));
        }
        break;
        case HDISHIM_VC_COMMAND_AUDIO_STOP:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"STOP\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER STOP "));
        }
        break;
        case HDISHIM_VC_COMMAND_AUDIO_START:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"START\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER START "));
        }
        break;

        case HDISHIM_VC_COMMAND_AUDIO_DECODER_0_RELEASED:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"AVAILABLE\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER AVAILABLE"));
        }
        break;

        case HDISHIM_VC_COMMAND_AUDIO_DECODER_0_ACQUIRED:
        {
            snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"SETRESOURCEAVAILABILITY\",\"params\":{\"RESOURCETYPE\":\"AUDIO\",\"STATUS\":\"NOTAVAILABLE\"}}");
            VC_LOG_INFO1((" VC_Postcmd  AUDIODECODER NOTAVAILABLE"));
        }
        break;

        default:
        {
            VC_LOG_INFO1((" VC_SHIM_send_cmd called with invalid command "));
            return_status = NOT_OK;
        }
    }

    if (return_status == OK)
    {
        return_status = Vccore::VC_Postcmd(string(notify_str).c_str(),response);
    }
    VC_LOG_FN_EXIT();
}

void VC_SHIM_send_cmd(HDISHIM_VC_COMMANDS devCommands)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE vc_message = {0};

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VC_SHIM_send_cmd: devCommands:%d", devCommands));

    vc_message.payload = (uint32_t *)devCommands;
    vc_status = VC_PostMsgToVCTask(VCTASK_EVENT_SHIM_NOTIFICATION, &vc_message);
    if (vc_status != VC_STATUS_SUCCESS)
    {
        VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
    }
    VC_LOG_FN_EXIT();
}


#ifdef ENABLE_VIM_SUPPORT
void Vccore:: VC_RegisterVIM()
{
    VC_LOG_FN_ENTRY();
    /*
    * VIM_RegisterClient is invoked to get the the voice data from
    * different src like FFV MIC or NFV BT etc.
    * VIM_handler callback which is registered to VIM through VIM_RegisterClient
    * may be invoked multiple times based on avaialability of different
    * source type
    */
    if(OK == VIM_RegisterClient(&f_vim_clientId, VIM_handler))
    {
        VC_LOG_INFO1((" VIM_RegisterClient Successful VIM ClientId=%d",f_vim_clientId));
    }
}
#endif /*ENABLE_VIM_SUPPORT*/

void Vccore:: VC_Regconnectedmode()
{
    NWM_CONNECTION_STATUS_CLIENT handler;

     VC_LOG_INFO1(("VC_register_for_connection_status_callback"));

     handler.callback = VC_Vwsnwm_state_update_cb;
//     handler.notify_retry_status = GFALSE; /* TODO: Check if this is required?? */

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t safec_status = EOK;

    safec_status = memset_s(handler.client_name, sizeof(handler.client_name),
        '\0', sizeof(handler.client_name));

    if (safec_status == EOK)
    {
        safec_status = strncpy_s(handler.client_name, sizeof(handler.client_name),
            VOICECONTROLLER_STRING, strnlen_s(VOICECONTROLLER_STRING,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if(safec_status != EOK)
        {
            VC_LOG_ERROR(("VC_Regconnectedmode strncpy_s has failed status: 0x%08X", safec_status));
        }
    }
    else
    {
        VC_LOG_ERROR(("VC_Regconnectedmode memset_s has failed status: 0x%08X", safec_status));
    }
#else
    memset(handler.client_name, '\0', sizeof(handler.client_name));
    strncpy(handler.client_name, VOICECONTROLLER_STRING, (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
#endif


    if (SYSTEM_STATUS_OK != VWS_NWM_RegisterConnectionStatusHandler(handler))
    {
        VC_LOG_ERROR(("NWM connection status handler registeration failed...!!"));
    }

}
static void Vc_UpdateStateChange(MEDIAPLAYER_NOTIFY_PAYLOAD payload)
{
    string resp;
    MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA state =
                                        payload.event_payload.state_change_data;

    VC_LOG_INFO1(("play_state[%d]", state.play_state));
    switch (state.play_state)
    {
        case MEDIAPLAYER_STATE_PLAY_STARTING:
            VC_LOG_INFO1(("STATE::MEDIAPLAYER_STATE_PLAY_STARTING"));
            break;

        case MEDIAPLAYER_STATE_PLAY_STARTED:
            VC_LOG_INFO1(("STATE::MEDIAPLAYER_STATE_PLAY_STARTED"));
            snprintf(f_plystatenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"STATECHANGE\",\"params\":{\"playerstate\":\"PLAYING\"}}");
            Vccore::VC_Postcmd(string(f_plystatenotify_str).c_str(),resp);
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPED:
            VC_LOG_INFO1(("STATE:: MEDIAPLAYER_STATE_PLAY_STOPPED"));
            snprintf(f_plystatenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"STATECHANGE\",\"params\":{\"playerstate\":\"STOPPED\"}}");
            Vccore::VC_Postcmd(string(f_plystatenotify_str).c_str(),resp);
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPING:
            VC_LOG_INFO1(("STATE::MEDIAPLAYER_STATE_PLAY_STOPPING"));
            break;

        case MEDIAPLAYER_STATE_BUFFERING:
            break;

        case MEDIAPLAYER_STATE_PAUSE:
            VC_LOG_INFO1(("STATE::MEDIAPLAYER_STATE_PAUSE"));
            snprintf(f_plystatenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"STATECHANGE\",\"params\":{\"playerstate\":\"PAUSED\"}}");
            Vccore::VC_Postcmd(string(f_plystatenotify_str).c_str(),resp);
            break;

        case MEDIAPLAYER_STATE_ERROR:
            VC_LOG_INFO1(("STATE:: MEDIAPLAYER_STATE_ERROR Reason for failure [%d]",
                                 state.failure_reason_data.failure_reason));
            break;

        case MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED:
        case MEDIAPLAYER_STATE_HAS_ENOUGH_DATA:
            break;

        case MEDIAPLAYER_STATE_VIDEO_COMPONENT_PRESENTED:
            break;
        default:
            VC_LOG_INFO1(("Unknown STATE"));
            break;
    }
}


static void Vc_HandleMediaEvents(MEDIAPLAYER_NOTIFY_PAYLOAD payload)
{
    VC_LOG_INFO1(("  HandleMediaEvents:%d",payload.event_type));
    switch (payload.event_type)
    {
        case MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE:
             Vc_UpdateStateChange(payload);
             break;

        case MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE:
            break;

        case MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE:
            break;

        case MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
            break;

        default:
            VC_LOG_ERROR(("Unknown State"));
            break;
    }
}

/******* Volume mode (Volume level, Mute status) BEGIN *******/
void VC_NotifyVolumeChange( BYTE left_level, BYTE right_level, bool mute)
{
    std::string resp;
    USHORT audio_percentage_level = 0;

    VC_LOG_INFO2(("VC_NotifyVolumeChange :left=%d, right=%d, mute=%d", left_level, right_level, mute));

    if (OK != ENGAPIStorageGetAudioVolume(&audio_percentage_level))
    {
        VC_LOG_ERROR(("ENGAPIStorageGetAudioVolume Failed "));
        audio_percentage_level = left_level; /* This API should never fail, if at all fallback to left level volume */
    }
    VC_LOG_INFO2(("VC_NotifyVolumeChange :ENGAPIStorageGetAudioVolume=%d", audio_percentage_level));

    snprintf(f_volumenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s%d%s%d%s",
        "{\"command\":\"STATECHANGE\",\"params\":{\"mute\":\"",
        mute,
        "\",\"volumechange\":\"",
        audio_percentage_level,
        "\"}}");
    if (f_isAuthorized == false)
    {
        VC_LOG_ERROR(("SDK is not yet authorized, Skip this update "));
        return;
    }
    else
    {
        Vccore::VC_Postcmd(string(f_volumenotify_str).c_str(),resp);
    }
}

/******* Power mode (STANDBY, POWER) related logging  BEGIN *******/
void Vc_NotifyStandbyModeChange(OPERATING_MODES mode)
{
    std::string resp,null_str;
    char *jsonpayload;
    VC_LOG_INFO1(("Vc_NotifyStandbyModeChange mode:%d",mode));
    switch (mode)
    {
        case NORMAL_MODE:
            VC_LOG_INFO1(("NotifyStandbyModeChange: NORMAL mode - " \
                                             "box is not in STANDBY"));
            snprintf(f_powerstatenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"STATECHANGE\",\"params\":{\"powerstate\":\"TRUE\"}}");
            if(TRUE == f_isStbInStandby)
            {
                /* Device exited standby. */
                f_isStbInStandby = FALSE;

                Vccore::VC_Postcmd(string(f_powerstatenotify_str),resp);
                VC_IUX_NotifyAlexaFeatureAvailable();
            }
            break;
        case STANDBY_MODE:
        case SHUTDOWN_MODE:
        case PASSIVE_STANDBY_MODE:
            /* Device entered standby. */
            VC_LOG_INFO1(("NotifyStandbyModeChange: STANDBY/SHUTDOWN_MODE/PASSIVE_STANDBY_MODE  - " \
                                                  "box is in STANDBY"));
            snprintf(f_powerstatenotify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH,"%s", "{\"command\":\"STATECHANGE\",\"params\":{\"powerstate\":\"FALSE\"}}");
            f_isStbInStandby = TRUE;
            Vccore::VC_Postcmd(string(f_powerstatenotify_str).c_str(),resp);
            break;
        default:
            VC_LOG_ERROR(("NotifyStandbyModeChange: Wrong mode - " \
                            "incorrect status"));
            break;
    }
}
/*Callback function to get Media notification*/
void VC_MediaplayerCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
                                    MEDIAPLAYER_NOTIFY_PAYLOAD* payload)
{
    VC_LOG_INFO1(("  VC_MediaplayerCallback"));
    if (NULL == payload)
    {
            VC_LOG_ERROR(("Mediaplayer payload is NULL"));
    }
    else
    {
            Vc_HandleMediaEvents(*payload);
    }
}

/**
 *@brief VC_Serverinit static internal function which initializes the VCcore clients .
 *@param -NA.
 *@return void.
 */
void Vccore::VC_Serverinit()
{
    string str;
    SYSTEM_STATUS return_status;
    string avssdkstatus;
    vcconfigjson vccfgdata;
    Vccore * pVccore;
    STATUS status = 0;

    string default_device_id = TEMP_DEVICEID;
    int write_fd = -1, read_fd = -1;
    ssize_t bytes_written = 0;
    int32_t bytes_write = 0,bytes_read=0,bytes_to_read=0;
    char write_datapipe[VCCORE_DEVICEID_PIPE_NAME_LENGTH] = "/fifo/deviceId_get";
    char read_datapipe[VCCORE_DEVICEID_PIPE_NAME_LENGTH] = "/fifo/deviceId_ack";
    char write_buffer[VCCORE_WRITE_BUFFER_SIZE]={0};
    char read_buffer[VCCORE_READ_BUFFER_SIZE]={0};
    /* On bootup, AVS is sending NOTIFICATION_INDICATOR ON as soon as it comes up before middleware comes up.
     * In order to sync, setting waitForFIFO to TRUE so that AVS will wait for middleware signal in FIFO before initialising.
     */
    bool waitForFIFO = TRUE;
    int indicator;//for safec return param checking
    int vc_config_read_count = 0;

    VC_LOG_INFO1(("  VC_Serverinit"));
    pVccore->VC_Regconnectedmode();
    status = ENGAPIMEDIAPLAYERRegisterClient("voicecontroller", VC_MediaplayerCallback,
                                              &f_client_handle);

    VC_LOG_INFO1(("ENGAPIMEDIAPLAYERRegisterClient status[%d] " ,status));

    if (status == OK)
    {
        VC_LOG_INFO1(("ENGAPIMEDIAPLAYERRegisterClient SUCCESS client_handle_[%d]"
                                                            ,f_client_handle));
    }
    else
    {
        VC_LOG_INFO1(("ENGAPIMEDIAPLAYERRegisterClient failed status[0x%x]",
                                                                       status));
    }

    policymanager_init();
    return_status = SYSTEMUTIL_CTX_ContextCreate(&f_vc_vcdatamsg_ctx,
        VC_AllocStaticP,
        VC_FreeStaticP,
        NULL,
        NULL);
    if (return_status != SYSTEMUTIL_STATUS_OK)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_CTX_ContextCreate for policymanager json  -> Failed"));
    }


    return_status = SYSTEMUTIL_CTX_ContextCreate(&f_vc_dbusmsg_ctx,
        VC_AllocStaticP,
        VC_FreeStaticP,
        NULL,
        NULL);
    if (return_status != SYSTEMUTIL_STATUS_OK)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_CTX_ContextCreate Failed"));

    }

    if (access(VCDFILE, F_OK) == -1)
    {
        VC_LOG_INFO1(("  VCDFILE  NOT EXIST  "));
        waitForFIFO = TRUE;
        pVccore->VC_Configcreate();
        pVccore->VC_Get_Client_Id();
    }
    else
    {
        //waitForFIFO = FALSE;
        VC_LOG_INFO1((" VCDFILE  EXISTS   -> "));
    }
    vccfgdata = pVccore->VC_Configread();
    VC_LOG_INFO1((" Read vastatus:%s", vccfgdata.vastatus.c_str()));
    VC_LOG_INFO1((" Read deviceid: %s", vccfgdata.deviceid.c_str()));

    strcmp_s(vccfgdata.deviceid.c_str(),VCCORE_WRITE_BUFFER_SIZE,default_device_id.c_str(),&indicator);
    while (indicator == 0)
    {
        VC_LOG_INFO1(("Default and incoming dev ids are same, fetch again after 100ms, count = ", vc_config_read_count));
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        //seems the file is not updated with device id, update again
        //and read the value again
        pVccore->VC_Get_Client_Id();
        vccfgdata = pVccore->VC_Configread();
        waitForFIFO = TRUE;
        strcmp_s(vccfgdata.deviceid.c_str(),VCCORE_WRITE_BUFFER_SIZE,default_device_id.c_str(),&indicator);

        // REPEAT MAX 5 times
        vc_config_read_count++;
        if (vc_config_read_count == MAX_VC_CFG_READ_RETRY_COUNT)
        {
            VC_LOG_ERROR(("Unable to get device id in %d attempts, exit", vc_config_read_count));
            break;
        }
    }

    if(waitForFIFO ==TRUE){
        //Client(e.g. AVS) will be waiting for device id, write it to the pipe
        VC_LOG_INFO1(("VC CORE opening write fifo name %s",write_datapipe));
        do {
            write_fd = open(write_datapipe, O_WRONLY);
            VC_LOG_INFO1(("VC CORE opening write fifo fd %d",write_fd));
        }while (write_fd < 0 && errno == EINTR);
        perror("open /fifo/deviceId_write write fd::");
        VC_LOG_INFO1((" VC CORE Sending  deviceid:%s", vccfgdata.deviceid.c_str()));
        bytes_write = strnlen_s(vccfgdata.deviceid.c_str(),VCCORE_WRITE_BUFFER_SIZE);
        VC_LOG_INFO1((" VC CORE bytes to write to write buffer %d",bytes_write));
        strncpy_s(write_buffer,VCCORE_WRITE_BUFFER_SIZE,vccfgdata.deviceid.c_str(),bytes_write);
        bytes_written = write(write_fd, &write_buffer, (size_t)bytes_write);
        VC_LOG_INFO1(("  VC CORE bytes written %d",bytes_written));

        //Read from client we should get ACK as "OK"
        VC_LOG_INFO1(("VC CORE opening read fifo name %s",read_datapipe));
        do {
            read_fd = open(read_datapipe, O_RDONLY);
            VC_LOG_INFO1(("VC CORE opening read fifo fd %d",read_fd));
        }while (read_fd < 0 && errno == EINTR);
        perror("open /fifo/deviceId_write read fd");
        bytes_to_read = VCCORE_READ_BUFFER_SIZE;
        bytes_read = read(read_fd, &read_buffer, (size_t)bytes_to_read);
        string read_string = "";
        for(int i=0;i<bytes_read;i++)
            read_string = read_string + read_buffer[i];

        VC_LOG_INFO1(("  VCCORE bytes read %d",bytes_read));
        VC_LOG_INFO1(("  VCCORE read_buffer[0] read %d",read_buffer[0]));
        VC_LOG_INFO1(("  VCCORE read_buffer[1] read %d",read_buffer[1]));
        VC_LOG_INFO1(("  VCCORE read_string read %s",read_string.c_str()));

        strcmp_s(read_string.c_str(),VCCORE_READ_BUFFER_SIZE,CLIENT_ACK_STRING,&indicator);
        if(indicator == 0)
        {
           VC_LOG_INFO1(("CORE SAFEC Client has read fifo and responded %s",read_string.c_str()));
        }
        else
        {
           VC_LOG_ERROR(("CORE read_string is NOT OK %s",read_string.c_str()));
        }

    }

#ifdef ENABLE_VIM_SUPPORT
        /*VIM registration shlould happen to get the voice data from
        FFV MIC, NFV BT etc*/
        pVccore->VC_RegisterVIM();
#endif
}

/**
 *@brief VC_Jsonparse static internal function which parses json payload  .
 *@param -,string dbusString -jsonpaylod ,string getitem
 *@return structure jsonpmdata(jsonobjects,string)
 */
jsonpmdata Vccore::VC_Jsonparse(const std::string &dbusString, string getitem)
{
    jsonpmdata jobject = { NULL,};
    SYSTEMUTIL_JSON_Item l_json_object = NULL, json_dataobject = NULL;
    string jsonstring, l_command, l_paramValue, l_clientname, policyjsonstring;
    char *jsonpayload;
    jsonstring = dbusString;
    jsonpayload = &jsonstring[0];
    SYSTEMUTIL_JSON_Item voice_source;
    string speaker_data;
    int indicator;
    VC_LOG_INFO1(("VC_Jsonparse :%s ", jsonpayload));

    if ((jobject.Jsonobject = SYSTEMUTIL_JSON_Parse((const char *) jsonpayload, f_vc_dbusmsg_ctx)) == NULL)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
    }

    l_json_object = SYSTEMUTIL_JSON_Object_GetItem(jobject.Jsonobject, "command");
    if (l_json_object != NULL)
    {
        jobject.command = (char*) SYSTEMUTIL_JSON_Item_GetString(l_json_object);
    }

    VC_LOG_INFO1(("  VC COMMAND :%s", jobject.command.c_str()));
    jobject.Jsonobject_param = SYSTEMUTIL_JSON_Object_GetItem(jobject.Jsonobject, "params");
    if (jobject.Jsonobject_param != NULL)
    {
        if (getitem.size() != 0)
        {
            json_dataobject = SYSTEMUTIL_JSON_Object_GetItem(jobject.Jsonobject_param, "clientname");
            if (json_dataobject != NULL)
            {
                jobject.sdata = (char*) SYSTEMUTIL_JSON_Item_GetString(json_dataobject);
                VC_LOG_INFO1(("JSON STRING VALUE VERSION from testapp:  url:%s", jobject.sdata.c_str()));
            }
        }
    }
    else
    {
        /* If SDK doesn't have params in JSON payload */
        jobject.Jsonobject_voice_action = SYSTEMUTIL_JSON_Object_GetItem(jobject.Jsonobject, VC_AVS_JSON_VOICE_ACTION);
        if(jobject.Jsonobject_voice_action != NULL)
        {
            VC_LOG_INFO1(("VC Got Voice Action"));
            voice_source = SYSTEMUTIL_JSON_Object_GetItem(jobject.Jsonobject_voice_action,"source");
            speaker_data = (char*) SYSTEMUTIL_JSON_Item_GetString(voice_source);
            if(speaker_data.c_str()!=NULL)
            {
               strcmp_s(speaker_data.c_str(),VCCORE_ALEXA_SPEAKER_MAX_LEN,"Alexa.Speaker",&indicator);
               if(indicator ==0)
               {
                  //we found the alexa voice control commands like up/down
                  //this doesnt include launch guide and channels
                  f_voiceAction = TRUE;
                  VC_LOG_INFO1(("VC Got Alexa.Speaker"));
               }
               else
               {
                  VC_LOG_INFO1(("VC NOT Voice Action"));
               }
           }
        }
    }
    return jobject;
}

/**
 *@brief VC_Synccmdresponse - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
VC_STATUS  Vccore::VC_Synccmdresponse(const std::string &cmdstring,std::string &response)
{
    VC_STATUS retStatus = VC_STATUS_FAILED;
    jsonpmdata cjdata;
    vcconfigjson vccfgdata;
    char cmd[VC_MAX_CMD_RESPONSE_STRING],respString[VC_MAX_CMD_RESPONSE_STRING];
    int sendcmd = VC_CMD_INVALID;
    VC_LOG_INFO1(("SYNC COMMAND  cmdstring:%s",cmdstring.c_str()));

    cjdata = Vccore::VC_Jsonparse(cmdstring, CLIENTNAME);


    VC_LOG_FN_ENTRY();
    /*TEMP CODE FOR GET LANGUAGE amd SKILLSTATUS. till the  AVS SDK SUPPORTfor GETLANGUAGE,SKILLSTATUS  */
    for (auto itr = VcCommandsMap.begin(); itr != VcCommandsMap.end(); ++itr)
    {
        if (itr->second == cjdata.command)
        {
            VC_LOG_INFO1(("SYNC COMMAND  matched:%s",cjdata.command.c_str()));
            sendcmd = itr->first;
            switch (sendcmd)
            {
                case VC_SETTINGS_CMD:
                    {
                        strcpy(cmd,cmdstring.c_str());
                        VC_LOG_INFO1(("    VC_SETTINGS_CMD :%s",cmdstring.c_str()));
                        retStatus = VC_HandleClientRequest(cmd,respString);
                        response = string(respString);
                        VC_LOG_INFO1(("    VC_SETTINGS_CMD response:%s",response.c_str()));
                    }
                    break;
                case VC_APPSTATE_CMD:
                    {
                        response = "VIDEOSKILL SUCCESSS";
                        retStatus = VC_STATUS_SUCCESS;
                        break;
                    }

                case VC_APPTRANSITION_CMD:
                    {
                        VC_LOG_INFO1(("    VC_APPTRANSITION_CMD sync :%s",cmdstring.c_str()));
                        VcDBusServer::VC_Clientsetapptransitionstate(cjdata);
                        response = "APP TRANSITION SUCCESSS";
                        retStatus = VC_STATUS_SUCCESS;
                        break;
                    }

                case VC_GETVASTATUS_CMD:
                    {
                        string avssdkstatus;
                        vccfgdata = Vccore::VC_Configread();
                        VC_LOG_INFO1(("    GETVASTATUS RESPONSE TO CLIENT avssdkstatus:%s", vccfgdata.vastatus.c_str()));
                        response = vccfgdata.vastatus.c_str();
                        retStatus = VC_STATUS_SUCCESS;
                        break;
                    }

                case VC_SKILLSTATUS_CMD:
                    {
                        vccfgdata = Vccore::VC_Configread();
                        VC_LOG_INFO1(("    SKILLSTATUS RESPONSE TO CLIENT skillstatus:%s", vccfgdata.videoskillstatus.c_str()));
                        response = vccfgdata.videoskillstatus.c_str();
                        retStatus = VC_STATUS_SUCCESS;
                        break;
                    }

                default:
                    {
                        VC_LOG_INFO1(("    SYNC COMMAND MISSING TO RESPONSE TO CLIENT   "));
                        break;
                    }
            }
        }
    }

    if(cjdata.Jsonobject)
    {
        SYSTEMUTIL_JSON_Item_Delete(cjdata.Jsonobject);
    }

    VC_LOG_FN_EXIT();
    return retStatus;
}


/**
 *@brief Vc_Postcmd - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
VC_STATUS Vccore::VC_Syncommand(const std::string &command)
{
    bool status = FALSE;
    VC_LOG_FN_ENTRY();
    for (int i = 0; i < (int) synccmds.size(); i++)
    {
        VC_LOG_INFO1(("SYNC COMMAND  matching command:%s synccmds:%s",command.c_str(),synccmds[i].c_str()));

        if (command.c_str() == synccmds[i])
        {
            status = TRUE;
            break;
        }
    }
    VC_LOG_FN_EXIT();
    return status;
}

static SYSTEMUTIL_JSON_Item VC_getNonArrayConfigObject(char *jsonpayload)
{
    VC_LOG_FN_ENTRY();
    SYSTEMUTIL_JSON_Item l_pmjson_object1 = NULL;

    if ((l_pmjson_object1 = SYSTEMUTIL_JSON_Parse((const char *) jsonpayload, f_vc_vcdatamsg_ctx)) == NULL)
    {
        VC_LOG_INFO1(("VC_getConfigObject :: SYSTEMUTIL_JSON_Parse Failed"));
    }else
    {
        if (SYSTEMUTIL_JSON_Item_GetType(l_pmjson_object1) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
           return l_pmjson_object1;
        }
        // array type
        SYSTEMUTIL_JSON_Item_Delete(l_pmjson_object1);
    }
    VC_LOG_FN_EXIT();
    return NULL;
}

static uint32_t VC_getNumericValueFromObject(SYSTEMUTIL_JSON_Item config_object,char *configKey)
{
    VC_LOG_FN_ENTRY();
    uint32_t configValue = 0U;

    if (config_object != NULL)
    {
        SYSTEMUTIL_JSON_Item config_element = SYSTEMUTIL_JSON_Object_GetItem(config_object, configKey);
        configValue = (uint32_t) SYSTEMUTIL_JSON_Item_GetUInt32(config_element);
        VC_LOG_INFO1(("VC_getNumericValueFromObject %s=%d",configKey,configValue));
    }
    VC_LOG_FN_EXIT();
    return configValue;
}

static uint32_t VC_getNumericConfigValueFromNonArray(char *jsonpayload, char *configKey)
{
    VC_LOG_FN_ENTRY();
    uint32_t configValue = 0U;

    SYSTEMUTIL_JSON_Item config_object = VC_getNonArrayConfigObject(jsonpayload);
    configValue = VC_getNumericValueFromObject(config_object,configKey);
    SYSTEMUTIL_JSON_Item_Delete(config_object);

    VC_LOG_FN_EXIT();
    return configValue;
}

static char * VC_getStringValueFromObject(SYSTEMUTIL_JSON_Item config_object, const char *configKey)
{
    VC_LOG_FN_ENTRY();
    char* configValue = NULL;

    if (config_object != NULL)
    {
        SYSTEMUTIL_JSON_Item config_element = SYSTEMUTIL_JSON_Object_GetItem(config_object, configKey);
        configValue = (char*) SYSTEMUTIL_JSON_Item_GetString(config_element);
        VC_LOG_INFO1(("%s=%s",configKey,configValue));
    }else{
        VC_LOG_INFO1(("config_object is NULL"));
    }
    VC_LOG_FN_EXIT();
    return configValue;
}

string Vccore::VC_GetMessageInCurrentLanguage(string errorStringKey, string defaultReturnString)
{
    string errorString = defaultReturnString;
    SYSTEMUTIL_JSON_Item jsonErrorObject = NULL;
    ISO639 box_language = {{0}};
    string currentLang = "";
    char currntLangIsoStr[MAX_ISO_LANG_STRING_LEN + 1];
    int languageCount;
    int langIndex = 0;
    SYSTEMUTIL_JSON_Item jsonErrorObjectElement = NULL;
    SYSTEMUTIL_JSON_Item currentLangErrorString = NULL;

    VC_LOG_INFO1(("VC_GetMessageInCurrentLanguage:: errorStringKey = %s", errorStringKey.c_str()));

    if (NULL != voiceNotificationMessages)
    {
        jsonErrorObject = SYSTEMUTIL_JSON_Object_GetItem(voiceNotificationMessages, errorStringKey.c_str());

        // if error object is present for given error then retrive current stb lang.
        if (NULL != jsonErrorObject)
        {
            if (GetOsdLanguage(&box_language) == OK)
            {
                currntLangIsoStr[0] = box_language.lang[0];
                currntLangIsoStr[1] = box_language.lang[1];
                currntLangIsoStr[2] = box_language.lang[2];
                currntLangIsoStr[3] = '\0';
                string currentLang(currntLangIsoStr);
                VC_LOG_INFO1((" VC_GetMessageInCurrentLanguage:currentLang= %s  ",currentLang.c_str()));

                languageCount = SYSTEMUTIL_JSON_Array_GetSize(jsonErrorObject);
                for (langIndex = 0; langIndex < languageCount; langIndex++)
                {
                    jsonErrorObjectElement = SYSTEMUTIL_JSON_Array_GetItem(jsonErrorObject, langIndex);
                    if (jsonErrorObjectElement != NULL)
                    {
                        currentLangErrorString = SYSTEMUTIL_JSON_Object_GetItem(jsonErrorObjectElement, currentLang.c_str());
                        if (currentLangErrorString != NULL)
                        {
                            errorString = (char*) SYSTEMUTIL_JSON_Item_GetString(currentLangErrorString);
                            VC_LOG_INFO1(("VC_GetMessageInCurrentLanguage  errorString:%s", string(errorString).c_str()));
                            break;
                        }
                    }
                }
            }
        }
    }
    return errorString;
 }

/**
 *@brief  VC_HandleMsgDisplayTimerExpiry : Handler for Message display timer expiry event
 *@param  payload : payload for the handler
 *@return None
 */
void VC_HandleMsgDisplayTimerExpiry(void* payload)
{
    char *jsonpayload = NULL;
    string  command = VC_APL_MESSAGE_DISPLAY_TIMER_EVENT_STR;
    string activeclient = "";
    string activeappname = "";
    jsonpmdata sdkdata =  { NULL, };
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH] = { 0 };
    VC_STATUS status = VC_STATUS_FAILED;
    string response = " ";
    string message = VC_CLEAR_MESSAGE_STR;

    VC_LOG_FN_ENTRY();

    VcDBusServer::Vc_Getactiveclient(activeclient,activeappname);
    VC_LOG_INFO1(( "Active client when timer expired %s", activeclient));

    if (activeclient.empty() == false)
    {
        if (f_isAlarmActive == true)
        {
            string displayMessage = Vccore::VC_GetMessageInCurrentLanguage(VC_ALERT_DISMISS_MESSAGE_KEY,VC_ALERT_DISMISS_POPUP_MESSAGE);
            snprintf(notify_str,
                     VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1,
                     SDK_COMMAND_MESSAGE_DISPLAY,
                     displayMessage.c_str());

            status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
        }
        else
        {
            /**************************************************
                Form HIDE messsage and send to WEBAPP to clear
                the message after timeout
            ***************************************************/
            jsonpayload = vcpolicy(string(activeclient).c_str(),string(activeappname).c_str(),command.c_str());

            if (jsonpayload != NULL)
            {
                /*** Form the command to clear the message display and send to SDK ***/
                snprintf(notify_str,
                         VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,
                         SDK_COMMAND_MESSAGE_DISPLAY,
                         message.c_str());
                /* Sample command : {"command":"MSGDISPLAYEVENT",
                                    "params":{"MESSAGEID":"Press any key to dismiss the ALERT"}} */
                status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);

                uint32_t notification_delay = VC_getNumericConfigValueFromNonArray(jsonpayload,VC_CONFIG_OBJ_DATA_KEY_NOTIFICATION_DELAY);

                VC_LOG_INFO1((" notification_delay= %d",notification_delay));
                if(notification_delay > 0){
                    Vccore::VC_SignaltoclientsWithDelay((char *) jsonpayload, NULL, notification_delay);
                }else{
                    Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);
                }
            }
            else
            {
                VC_LOG_ERROR(("Failed to fetch the appropriate command for the given error nd active app "));
            }
        }

        if(jsonpayload)
        {
            VC_FreeStaticP(jsonpayload);
        }
    }
    else
    {
        VC_LOG_ERROR(("Failed to fetch the active app "));
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief  VC_SetLEDErrorTimeout : Function to set timer for turning off the LED set for error
 *@param  None
 *@return None
 */
static void VC_SetLEDErrorTimeout()

{
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    VC_LOG_FN_ENTRY();

    /**** Set the timer for hiding the APL APP after error display ***/
    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.user_data = (uintptr_t)0;
    alarm_info.alarm_data.rel_info.callback = VC_LEDErrorTimeoutCB;
    alarm_info.alarm_data.rel_info.timeout = VCGetErrorDisplayTimeout();

    if (f_led_timeout_handle == SYSTEMALARM_HANDLE_ILLEGAL)
    {
        sys_status = SYSTEMALARM_Set(&alarm_info, &f_led_timeout_handle);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            VC_LOG_INFO1(( "APL APP Error  Display timer set"));
        }
        else
        {
            VC_LOG_ERROR(( "Failed to set ERROR Display timer"));
        }
    }
    else
    {
        VC_LOG_INFO1(( "Cancelling the current timer and restarting again "));
        (void)SYSTEMALARM_Cancel(f_led_timeout_handle);
        f_led_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        sys_status = SYSTEMALARM_Set(&alarm_info, &f_led_timeout_handle);
    }

    VC_LOG_INFO1(( "sys_status 0x%x", sys_status));
    VC_LOG_FN_EXIT();
}


 /**
  *@brief  VC_LEDErrorTimeoutCB : Calback on the expiry of the timer trigerred for turning off the LED set for error
  *@param  handle : SYSTEMALARM_ALARM_HANDLE for the timer
  *@param  user_data_handle : user data passsed while creating the timer
  *@return None
  */
 static void VC_LEDErrorTimeoutCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle)
 {
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE vc_message = { 0 };
    uint32_t ledIndicator = 0;

    VC_LOG_FN_ENTRY();

    vc_status = VC_GetVoiceLedIndicatorVal(&ledIndicator);
    VC_LOG_INFO1(("resetting the LED.. status :0x%x ledIndicator :0x%x", vc_status, ledIndicator));
    APISetFrontPanelIndicatorEx(ledIndicator, (BOOLEAN)f_is_alert_active, LED_CYAN);

    f_led_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;

    VC_LOG_FN_EXIT();
 }

 /**
  *@brief  VC_TimerCB : Calback on the expiry of the timer trigerred for removal of error display
  *@param  handle : SYSTEMALARM_ALARM_HANDLE for the timer
  *@param  user_data_handle : user data passsed while creating the timer
  *@return None
  */
 static void VC_TimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle)
 {
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE vc_message = { 0 };

    VC_LOG_FN_ENTRY();

    vc_message.topic_name = NULL;
    vc_message.payload = (uint32_t *)user_data_handle;

    vc_status = VC_PostMsgToVCTask(VCTASK_EVENT_MESSAGE_DISPLAY_TIMER, &vc_message);
    if (vc_status != VC_STATUS_SUCCESS)
    {
        VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
    }

    f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

    VC_LOG_FN_EXIT();
 }

 /**
  *@brief HandleErrorsToBeDisplayed - Handles the errors to be displayed in APL APP
  *@param - None
  *@return VC_STATUS_FAILED on failure,  VC_STATUS_SUCCESS otherwise
  */
 VC_STATUS Vccore::HandleErrorsToBeDisplayed(void)
 {
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH] = { 0 };
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    VC_STATUS status = VC_STATUS_FAILED;
    string errorString = VC_NO_ERROR_STR;
    string errorStringKey = "";
    string response = " ";

    VC_LOG_FN_ENTRY();

     /******************************************
     Currently three type of errors handled.
     Need to enhance if more to be handled.
     ******************************************/
    if (f_isAuthorized == true)
    {
        if (f_caErrorPresent == true)
        {
            errorString = VC_ERROR_CA;
            errorStringKey = VC_ERROR_ID_CA;
        }
        else if(f_isMQTTConnected == false)
        {
            errorString = VC_ERROR_MQTT_CONNECTION;
            errorStringKey = VC_ERROR_ID_MQTT_CONNECTION;
        }
        else
        {
            errorString = VC_ERROR_CONNECTION;
            errorStringKey = VC_ERROR_ID_CONNECTION;
        }
    }
    else
    {
        errorString = VC_ERROR_AUTH;
        errorStringKey = VC_ERROR_ID_AUTH;
    }

    errorString = VC_GetMessageInCurrentLanguage(errorStringKey,errorString);

    /**** Set the timer for hiding the APL APP after error display ***/
    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.user_data = (uintptr_t)0;
    alarm_info.alarm_data.rel_info.callback = VC_TimerCB;
    alarm_info.alarm_data.rel_info.timeout = VCGetErrorDisplayTimeout();

    if (f_alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL)
    {
        sys_status = SYSTEMALARM_Set(&alarm_info, &f_alarm_handle);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            VC_LOG_INFO1(( "APL APP Error  Display timer set"));
        }
        else
        {
            VC_LOG_ERROR(( "Failed to set ERROR Display timer"));
        }
    }
    else
    {
        VC_LOG_INFO1(( "Cancelling the current timer and restarting again "));
        (void)SYSTEMALARM_Cancel(f_alarm_handle);
        f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        sys_status = SYSTEMALARM_Set(&alarm_info, &f_alarm_handle);
    }
    /*** Form the command to be sent to SDK ***/
    snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1, SDK_COMMAND_MESSAGE_DISPLAY, errorString.c_str());
    status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
    VC_LOG_INFO1(( "status %d",status));

    VC_LOG_FN_EXIT();
    return status;
 }

/**
 *@brief VC_UpdateAVSState static internal function which caches the AVS state in VC
 *@param -AVS state string
 *@return None.
 */
void Vccore::VC_UpdateAVSState(string stateString, bool wakeWordTone, bool endTone)
{
    BOOLEAN mute_status = (BOOLEAN)FALSE;
    BYTE audio_left_level = 0;
    BYTE audio_right_level = 0;
    bool should_play_start_tone = true;

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("stateString %s, wakeWordTone %d endTone %d", stateString.c_str(), wakeWordTone, endTone));

    if (stateString == VC_SDK_STATE_LISTENING)
    {
        if (wakeWordTone == true)
        {
            APIGetMuteStatus(&mute_status);
            VC_LOG_INFO1(("APIGetMuteStatus mute_status %d", mute_status));

            APIGetVolume(&audio_left_level, &audio_right_level);
            VC_LOG_INFO1(("APIGetVolume audio_left_level %d, audio_right_level %d", audio_left_level, audio_right_level));

            /* Wake word tone should not be played when box is at mute state or when the volume level is 0 */
            if ((mute_status == TRUE) || (audio_left_level == 0 && audio_right_level == 0))
            {
                should_play_start_tone = false;
            }

            if (should_play_start_tone == true)
            {
                VC_PlayPCMData(VC_PCM_PLAY_TONE_WAKE_WORD_TONE);
            }
        }
        f_avsState = LISTENING;
    }
    else if (stateString == VC_SDK_STATE_THINKING)
    {
        if (endTone == true)
        {
            VC_PlayPCMData(VC_PCM_PLAY_TONE_END_TONE);
        }
        f_avsState = THINKING;
    }
    else if (stateString == VC_SDK_STATE_SPEAKING)
    {
        f_avsState = SPEAKING;
    }
    else if (stateString == VC_SDK_STATE_IDLE)
    {
        if (endTone == true && f_avsState == LISTENING)
        {
            VC_PlayPCMData(VC_PCM_PLAY_TONE_END_TONE);
        }
        f_avsState = IDLE;
    }
    else if (stateString == VC_SDK_STATE_IDLE_INFO)
    {
        if (endTone == true && f_avsState == LISTENING)
        {
            VC_PlayPCMData(VC_PCM_PLAY_TONE_END_TONE);
        }
        f_avsState = IDLE_INFO;
    }

    VC_LOG_FN_EXIT();
}


/**
 *  *@brief VC_NotifyStandbyOffCommand static internal function which notifies the StandbyOff command
 *   *@param -None
 *    *@return -None
 *     */
void Vccore::VC_NotifyStandbyOffCommand(void)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("WAKEUP FROM STANDBY"));
    std::string null_str;
    char *jsonpayload = vcpolicy(IUXCLIENT,null_str,VC_STANDBYOFF_CMD_NOTIFY_STRING);
    VcDBusServer * pVcDBusServer = VcDBusServer::getInstance();

    pVcDBusServer->iux_notify(jsonpayload);
    if (jsonpayload)
    {
        VC_FreeStaticP(jsonpayload);
        jsonpayload = NULL;
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_Getcommandfromnotifystring static internal function which gets command data from jsonpayload
 *@param -structure jsonpmdata(jsonobjects,string)
 *@return string.
 */
string Vccore::VC_Getcommandfromnotifystring(SYSTEMUTIL_JSON_Item sdkjson_paramobject, string notifycmd)
{
    SYSTEMUTIL_JSON_Item json_object = NULL;
    SYSTEMUTIL_JSON_Item token_json_object = NULL;
    string l_command = notifycmd,appendString;
    VC_STATUS status = VC_STATUS_FAILED;
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH] = { 0 };
    string response = " ";
    std::string null_str;
    bool wake_word_tone = false;
    bool end_tone = false;

    VC_LOG_INFO1(("notifycmd:%s", l_command.c_str()));

    if (l_command == VC_DIALOGSTATE_CMD_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_STATE_STR);
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);

            json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_WAKE_WORD_TONE_STR);
            if (json_object != NULL)
            {
                wake_word_tone = SYSTEMUTIL_JSON_Item_GetBool(json_object);
            }

            json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_END_TONE_STR);
            if (json_object != NULL)
            {
                end_tone = SYSTEMUTIL_JSON_Item_GetBool(json_object);
            }

            VC_UpdateAVSState(l_command, wake_word_tone, end_tone);

            if ((l_command == VC_SDK_STATE_IDLE) && (f_isAlarmActive == true))
            {
                l_command = VC_SDK_STATE_IDLE_TIMER_ACTIVE;
            }
        }
    }
    else if (l_command == VC_APLDISPLAY_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, "mode");
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
            VC_LOG_INFO1(("f_isAlarmActive %d, l_command %s",f_isAlarmActive, l_command.c_str()));

            if (l_command == "SHOW")
            {
                l_command = "APLSHOW";
                f_retainAlertUI = false;
            }

            if ((l_command == "HIDE") )
            {
                if (f_isAlarmActive != true)
                {
                    l_command = "APLHIDE";
                }
                else
                {
                    /******************************************************************
                        IPDTH-50166 : Any APL card HIDE while ALERT popup is active
                        causing ALERT POPUP also to be dismissed. After doing APLHIDE,
                        do a overlay show so that the timer popup is visible
                    ******************************************************************/
                    f_retainAlertUI = true;
                    l_command = "APLHIDE_RETAIN_ALERT";
                }
            }
        }
    }
    else if (l_command == VC_ALERTCB_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_STATE_STR);
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
            VC_LOG_INFO1(("l_command %s",l_command.c_str()));

            if (l_command == VC_SDK_ALERT_STATE_FOREGROUND)
               {
                    f_isAlarmActive = true;
                    // Token is unique identifier for an alert, hence storing token & comparing it later when alert gets deleted to decide to hide right alert
                    token_json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_TOKEN_STR);
                    if (token_json_object != NULL)
                    {
                        f_active_alert_id = (char *) SYSTEMUTIL_JSON_Item_GetString(token_json_object);
                    }
                    VC_LOG_INFO1(("f_active_alert_id: %s", f_active_alert_id.c_str()));
                    l_command = VC_COMMAND_ALERT_ACTIVE;
                    if(f_isStbInStandby) // when box is in stanby and alexa timer expired detected, wakeup from standby*/
                    {
                        VC_NotifyStandbyOffCommand();
                    }

                    string displayMessage = VC_GetMessageInCurrentLanguage(VC_ALERT_DISMISS_MESSAGE_KEY,VC_ALERT_DISMISS_POPUP_MESSAGE);

                    /*****************************************************
                        Form the command to display the ALERT DISMISS
                        message and send to SDK
                    ******************************************************/
                    snprintf(notify_str,
                             VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,
                             SDK_COMMAND_MESSAGE_DISPLAY,
                             displayMessage.c_str());

                    status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
                }
            else if (l_command == VC_SDK_ALERT_STATE_BACKGROUND)
            {
                f_isAlarmActive = false;
                // resetting active alert id since it went to background
                f_active_alert_id = std::string();
                /*****************************************************
                    Form the command to clear the ALERT DISMISS
                    message and send to SDK
                ******************************************************/
                snprintf(notify_str,
                         VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,
                         SDK_COMMAND_MESSAGE_DISPLAY,
                         VC_CLEAR_MESSAGE_STR);
                status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
            }
            else if (l_command == VC_SDK_ALERT_STATE_DELETED)
            {
                std::string deleted_alert_id = std::string();

                token_json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_TOKEN_STR);
                if (token_json_object != NULL)
                {
                    deleted_alert_id = (char*) SYSTEMUTIL_JSON_Item_GetString(token_json_object);
                }
                VC_LOG_INFO1(("f_active_alert_id: %s deleted_alert_id: %s", f_active_alert_id.c_str(), deleted_alert_id.c_str()));
                if (f_active_alert_id == deleted_alert_id)
                {
                    f_isAlarmActive = false;
                    // resetting active alert id since it deleted
                    f_active_alert_id = std::string();
                    l_command = VC_COMMAND_ALERT_INACTIVE;
                    VC_LOG_INFO1(("l_command %s",l_command.c_str()));

                    /*****************************************************
                        Form the command to clear the ALERT DISMISS
                        message and send to SDK
                    ******************************************************/
                    snprintf(notify_str,
                             VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,
                             SDK_COMMAND_MESSAGE_DISPLAY,
                             VC_CLEAR_MESSAGE_STR);
                    status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
                }
                else
                {
                    // Alert deleted in background either through voice command or mobile app
                    l_command = VC_COMMAND_ALERT_DELETED_BACKGROUND;
                    VC_LOG_INFO1(("l_command %s",l_command.c_str()));
                }
            }
        }
    }

    else if (l_command == VC_AVS_AUDIO_RESOURCE_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_TYPE_STR);
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
            if (l_command == VC_AVS_AUDIO_RESOURCE_TYPE_ACQUIRE)
            {
                f_is_audio_device_acquired = true;
                l_command = "AUDIO_RELEASE";
            }

            if (l_command == VC_AVS_AUDIO_RESOURCE_TYPE_RELEASE)
            {
                f_is_audio_device_acquired = false;
                l_command = "AUDIO_ACQUIRE";
            }
        }
    }
    else if (l_command == VC_ERRORCB_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, "type");

        if (f_isOTTAppState != OTT_APP_INACTIVE)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
        }
        else
        {
            string activeclient = "", activeappname = "";

            VcDBusServer::Vc_Getactiveclient(activeclient,activeappname);

            if ((f_isAuthorized != true) &&
                ((activeclient.empty() == false)&&(activeclient == "IUX")))
            {
                /******************************************
                  In this case, errors need to be provided
                  to QML, so that the ENABLE Alexa popup
                  shall be displayed to the user
                ******************************************/
                l_command = VC_AVS_AUTHORIZATION_ERROR;
            }
            else if(f_isAlexaEnabled == false)
            {
                /* Populate error to QML as nothing to be done here or in SDK */
                l_command = VC_AVS_ALEXA_DISABLED;
            }
            else
            {
                /*****************************************
                 In specific cases the error
                 need to be displayed using APL APP.
                 Those are handled here
                *****************************************/
                if(f_isStbInStandby) /* when box is in stanby, wakeup from standby and display error message */
                {
                    VC_NotifyStandbyOffCommand();
                }
                HandleErrorsToBeDisplayed();
            }
       }
    }
    else if (l_command == VC_NOTIFICATION_CMD_NOTIFY_STRING)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_TYPE_STR);
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
            if (l_command == VC_NOTIFICATION_TYPE_DND)
            {
                json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_VALUE_STR);
                if (json_object != NULL)
                {
                    l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
                    if (l_command == VC_NOTIFICATION_VALUE_ON)
                    {
                        if (f_is_dnd_enabled == false)
                        {
                            f_is_dnd_enabled = true;
                            l_command = VC_COMMAND_DND_ON;
                        }
                    }
                    else if (l_command == VC_NOTIFICATION_VALUE_OFF)
                    {
                        f_is_dnd_enabled = false;
                        l_command = VC_COMMAND_DND_OFF;
                    }
                }
            }
            else if (l_command == VC_NOTIFICATION_TYPE_INDICATOR)
            {
                json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_VALUE_STR);
                if (json_object != NULL)
                {
                    l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
                    if (l_command == VC_NOTIFICATION_VALUE_ON)
                    {
                        l_command = VC_COMMAND_NOTIFICATION_INDICATOR_ON;
                    }
                    else if (l_command == VC_NOTIFICATION_VALUE_OFF)
                    {
                        l_command = VC_COMMAND_NOTIFICATION_INDICATOR_OFF;
                    }
                }
            }
        }
    }
    else if (l_command == VC_AVS_VOLUME_CHANGE_REQUEST)
    {
        json_object = SYSTEMUTIL_JSON_Object_GetItem(sdkjson_paramobject, VC_SDK_COMMAND_TYPE_STR);
        if (json_object != NULL)
        {
            l_command = (char*) SYSTEMUTIL_JSON_Item_GetString(json_object);
            VC_LOG_INFO1(("param value command:%s", l_command.c_str()));
        }
    }

    VC_LOG_INFO1(("return command:%s", l_command.c_str()));
    return l_command;
}


/**
 *@brief  VC_HandleClientRequest  For parsing the Dbus string parsed for various commands from VC Process
 *@param  dbusString             strings passed by VC process
 *@return 0 on Success &-1 on failure.
 */
VC_STATUS VC_HandleClientRequest(char *dbusString,char *responseString)
{
    VC_STATUS retStatus = VC_STATUS_FAILED;
    int sendcmd = VC_CMD_INVALID;
    VC_LOG_FN_ENTRY();
    std::map<int, std::string > VcPcyNtifyMap;
    jsonpmdata pmdata;
    char *jsonpayload;
    string jsonstring, l_command, l_paramValue, l_clientname, policyjsonstring,response;
    string getitem = CLIENTNAME;
    jsonstring = string(dbusString).c_str();

    VC_LOG_FN_ENTRY();
    jsonstring = string(dbusString).c_str();
    /*   Syntax: ":ver:notificationtype:param"*/
    /*Example:    ":1.0:APPSTATE:CLIENTNAME=IUX,ACTIVE=1"*/
    jsonpayload = &jsonstring[0];
    VC_LOG_INFO1(("parsing :%s ", jsonpayload));
    VC_LOG_INFO1(("parsing :%s ", string(dbusString).c_str()));

    pmdata =Vccore::VC_Jsonparse(jsonstring, getitem);
    VC_LOG_INFO1((" commdand:%s pmdata:%s  ", pmdata.command.c_str(), pmdata.sdata.c_str()));
    for (auto itr = VcCommandsMap.begin(); itr != VcCommandsMap.end(); ++itr)
    {
        if (itr->second == pmdata.command)
        {
            VC_LOG_INFO1(("COMMAND  matched"));
            sendcmd = itr->first;
            retStatus = VC_STATUS_SUCCESS;
            if (sendcmd >= VC_ENABLEVA_CMD)
            {
                switch (sendcmd)
                {
                    case VC_DISABLEVA_CMD:
                        /* Before disabling Alexa, disable the VideoSkill as it requires Access token */
                        Vccore::VC_Videoskilldisable();
                        /* No break is done intentionally */
                    case VC_ENABLEVA_CMD:
                    {
                        if(sendcmd == VC_ENABLEVA_CMD)
                        {
                            f_isOnBootup = false;
                        }
                        f_enable_disable_commandcall=TRUE;
                    }
                    break;

                    case VC_SETTINGS_CMD:
                    {
                        VC_LOG_INFO1((" VC_SETTINGS_CMD Vc_Postcmd"));
//                      retStatus = Vccore::VC_Postcmd(string(dbusString).c_str(),response);
                    }
                    break;
                    case VC_SET_UI_READINESS:
                        {
                            VC_UpdateSTBstatestosdkonbootup();
                            break;
                        }
                    case VC_SET_VOICE_NOTIFICATION_MESSAGES:
                        {
                            VC_SetVoiceNotificationMessages(pmdata.Jsonobject_param);
                            break;
                        }
                    case VC_STOPDIALOG_CMD:
                    {
                        /************************************************************
                             Send command to dismiss the timer if it is ringing when
                             we received STOPDialog from client
                        ************************************************************/
                        if ((f_isAlarmActive == true))
                        {

                            VC_LOG_INFO1(("\n STOPDialog case\n"));
                            /******************************************************************
                                IPDTH-50166 : Avoid stop dialog handling if it is notified for
                                Full mode HIDE trigerred while an ALERT was active.
                            ******************************************************************/
                            if (f_retainAlertUI == false)
                            {
                                VC_DismissAlertIfActive();
                            }
                            else
                            {
                                VC_LOG_INFO1(("\n Timer Delete avoided\n"));

                                if(pmdata.Jsonobject!= NULL)
                                    SYSTEMUTIL_JSON_Item_Delete(pmdata.Jsonobject);

                                f_retainAlertUI = false;
                                return VC_STATUS_SUCCESS;
                            }
                        }
                    }
                    break;
                    case VC_SIGNOUT_ALEXA_CMD:
                    {
                        Vccore::VC_HandleCancelSignInProcess();
                        break;
                    }
                    case VC_ALEXA_FEATURE_CMD:
                    {
                        VC_LOG_INFO1(("Performance::VC_ALEXA_FEATURE_CMD %s", vc_getTime()));
                        Vccore::VC_HandleAlexaFeatureRequest(pmdata);
                        break;
                    }
                }
                retStatus = Vccore::VC_Postcmd(string(dbusString).c_str(),response);
                VC_LOG_INFO2(("Vc_Postcmd: response:%s",response.c_str()));
                strcpy(responseString,response.c_str());
            }
            else
            {
                switch (sendcmd)
                {
                    case VC_REGISTER_CMD:
                        {
                            VC_LOG_INFO1((" VC_REGISTER_CMD"));
                            VcDBusServer::VC_RegisterClient(pmdata.sdata);
                            break;
                        }
                    case VC_DEREGISTER_CMD:
                        {
                            VcDBusServer::VC_DeRegisterClient(pmdata.sdata);
                            break;
                        }
                    case VC_APPSTATE_CMD:
                        {
                            VcDBusServer::VC_Clientsetappstate(pmdata);
                            break;
                        }
                    default:
                        {
                            retStatus = VC_STATUS_FAILED;
                            break;
                        }
                }
            }
        }
    }

    if (retStatus != VC_STATUS_SUCCESS)
    {
        VC_LOG_ERROR(("VC_HandleClientRequest Failed "));
    }
    if(pmdata.Jsonobject!= NULL)
        SYSTEMUTIL_JSON_Item_Delete(pmdata.Jsonobject);
    return retStatus;
}


/**
 *@brief Vc_Postcmd - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
VC_STATUS Vccore::VC_Postcmd(const std::string &dbusString,string &response)
{
    VC_STATUS status = VC_STATUS_FAILED;
    VcDbusClient * pVcDbusClient;
    VC_LOG_FN_ENTRY();
    pVcDbusClient = VcDbusClient::GetInstance();
    VC_LOG_INFO1(("VC_TASK: Vc_Postcmd %s", dbusString.c_str()));
    if (pVcDbusClient != NULL)
    {
        try {
            status = pVcDbusClient->vcsendcmd(dbusString.c_str(), response);
        } catch ( const DBus::Error& err) {
            VC_LOG_ERROR(("DBus error : %s\n\t%s", err.what(), err.message()));
        } catch(...) {
            VC_LOG_ERROR(("Unknown exception occured"));
        }
    }

    return status;
    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_Videoskillenable -
 *@param str : NULL
 *@return void
 */
void Vccore::VC_Videoskillenable()
{
    VC_STATUS retStatus = VC_STATUS_SUCCESS;
    string    accesskey;
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= { 0 };
    snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH+1,"%s", "{\"command\":\"GETACESSTOKEN\",\"params\":{\"status\":\"NULL\"}}");

    VC_LOG_FN_ENTRY();
    retStatus = Vccore::VC_Postcmd(string(notify_str).c_str(),accesskey);
    VC_LOG_INFO1(("ACCESS KEY     :%s",accesskey.c_str()));
    VCVSKTerm();//disable video skill before enable.
    retStatus=VCVSKSetAccessToken((char*)accesskey.c_str(),strnlen_s(accesskey.c_str(),VSK_ACESSKEY_STR_MAX_LENGTH));
    if(retStatus==VC_STATUS_SUCCESS)
    {
       VCVSKEnableSkill();
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_Videoskilldisable -
 *@param str : NULL
 *@return void
 */
void Vccore::VC_Videoskilldisable()
{
    VC_STATUS retStatus = VC_STATUS_SUCCESS;
    string    accesskey = " ";
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= { 0 };
    jsonpmdata vskStatus = {0};

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO2(("VC_Videoskilldisable:: Get access token from SDK and disable the skill"));
    snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH+1, "%s", "{\"command\":\"GETACESSTOKEN\",\"params\":{\"status\":\"NULL\"}}");
    retStatus = Vccore::VC_Postcmd(string(notify_str).c_str(), accesskey);
    retStatus=VCVSKSetAccessToken((char*)accesskey.c_str(), strnlen_s(accesskey.c_str(), VSK_ACESSKEY_STR_MAX_LENGTH));
    if(retStatus == VC_STATUS_SUCCESS)
    {
       VCVSKDisableSkill();
    }
    vskStatus.sdata = string(VC_VIDEO_SKILL_STATUS_DISABLE).c_str();
    Vccore::VC_Configupdate(VC_VIDEO_SKILL_STATUS_STR, vskStatus);

    VC_LOG_FN_EXIT();
}


/**
 *@brief VC_MQTTconnect -
 *@param str : NULL
 *@return void
 */
void Vccore::VC_MQTTconnect()
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO2(("VC_MQTTconnect:: Call RNC_MQTT_Evo_Connect"));
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
    RNC_MQTT_Evo_Connect();
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */

    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_updatepayload - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
char *Vccore::VC_updatepayload(char *policydata, jsonpmdata sdkpayload)
{
    char *updatedpolicypayload = policydata;
    char *sdkparam = NULL;
    const char  *key = NULL;
    string paramValue, typeValue, directiveValue;
    SYSTEMUTIL_JSON_Item policy_json_response = NULL;
    SYSTEMUTIL_JSON_Item policy_json_paramobject = NULL;
    SYSTEMUTIL_JSON_Item policy_voice_action_object = NULL;
    SYSTEMUTIL_JSON_Item policy_payload_object = NULL;
    SYSTEMUTIL_JSON_Item json_object = NULL;
    SYSTEMUTIL_JSON_Item type_json_object = NULL;
    SYSTEMUTIL_JSON_Item value_json_object = NULL;
    SYSTEMUTIL_JSON_Item directive_json_object = NULL;

    SYSTEMUTIL_JSON_Item sdkparam_json_response = NULL;

    if ((policy_json_response = SYSTEMUTIL_JSON_Parse((const char *) policydata, f_vc_dbusmsg_ctx)) == NULL)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
    }
    policy_json_paramobject = SYSTEMUTIL_JSON_Object_GetItem(policy_json_response, VC_AVS_JSON_PARAMS);
    if (policy_json_paramobject == NULL)
    {
        if(sdkpayload.Jsonobject_param != NULL)
        {
            key = VC_AVS_JSON_PARAMS;
            json_object = sdkpayload.Jsonobject_param;
        }
        else if(sdkpayload.Jsonobject_voice_action != NULL)
        {
            key = VC_AVS_JSON_VOICE_ACTION;
            json_object = sdkpayload.Jsonobject_voice_action;
        }
        if(key != NULL)
        {
            if (NULL != (sdkparam = SYSTEMUTIL_JSON_PrintUnformatted(json_object, f_vc_dbusmsg_ctx)))
            {
                VC_LOG_INFO1(("sdkpayload param json data msg %s", sdkparam));
                type_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, VC_SDK_COMMAND_TYPE_STR);
                directive_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, VC_SDK_COMMAND_DIRECTIVE_STR);
                // Eg : type_json_object = {"type":"VOLUME_CHANGE_REQUEST_AVS","value":"60"}
                if (type_json_object != NULL && directive_json_object != NULL)
                {
                    typeValue = (char*) SYSTEMUTIL_JSON_Item_GetString(type_json_object);
                    VC_LOG_INFO1(("typeValue got %s", typeValue.c_str()));
                    directiveValue = (char*) SYSTEMUTIL_JSON_Item_GetString(directive_json_object);
                    VC_LOG_INFO1(("directiveValue got %s", directiveValue.c_str()));

                    if (typeValue== VC_AVS_VOLUME_CHANGE_REQUEST)
                    {
                        VC_LOG_INFO1(("typeValue is VC_AVS_VOLUME_CHANGE_REQUEST"));
                        value_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, VC_SDK_COMMAND_VALUE_STR);

                        if (value_json_object != NULL)
                        {
                            paramValue = (char*) SYSTEMUTIL_JSON_Item_GetString(value_json_object);

                            VC_LOG_INFO1(("param value got %s length %d", paramValue.c_str(),paramValue.length()));

                            if(paramValue.length() > 0)
                            {
                                policy_voice_action_object = SYSTEMUTIL_JSON_Object_GetItem(policy_json_response, VC_AVS_JSON_VOICE_ACTION);

                                VC_LOG_INFO1(("param voice action got %d ", policy_voice_action_object));

                                if(policy_voice_action_object != NULL)
                                {

                                    SYSTEMUTIL_JSON_Object_ReplaceItem(
                                                policy_voice_action_object ,
                                                VC_AVS_JSON_NAME,
                                                SYSTEMUTIL_JSON_Item_CreateString((const char*) directiveValue.c_str(), f_vc_vcdatamsg_ctx));
                                    
                                    policy_payload_object = SYSTEMUTIL_JSON_Object_GetItem(policy_voice_action_object, VC_AVS_JSON_PAYLOAD);

                                    VC_LOG_INFO1(("param policy_payload_object got %d ", policy_payload_object));

                                    if (directiveValue == "SetMute") {
                                        bool muteValue = paramValue == "1" ? true : false;
                                        SYSTEMUTIL_JSON_Object_ReplaceItem(
                                                policy_payload_object ,
                                                VC_AVS_JSON_MUTE,
                                                SYSTEMUTIL_JSON_Item_CreateBool(muteValue, f_vc_vcdatamsg_ctx));

                                    } else {
                                        SYSTEMUTIL_JSON_Object_ReplaceItem(
                                                policy_payload_object ,
                                                VC_AVS_JSON_VOLUME,
                                                SYSTEMUTIL_JSON_Item_CreateString((const char *) paramValue.c_str(), f_vc_vcdatamsg_ctx));
                                    }

                                }
                            }
                        }
                    }
                }
            }
            else
            {
                VC_LOG_ERROR(("sdkpayload parma json data key %s FAILED", key));
            }
            if ((sdkparam_json_response = SYSTEMUTIL_JSON_Parse((const char *) sdkparam, f_vc_dbusmsg_ctx)) == NULL)
            {
                VC_LOG_INFO1(("SYSTEMUTIL_JSON_Parse Failed"));
            }
            if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(policy_json_response, key, sdkparam_json_response)))
            {
                VC_LOG_ERROR(("policyjsonpayload ADD ITEM FAILED"));
            }
            if (NULL != (updatedpolicypayload = SYSTEMUTIL_JSON_PrintUnformatted(policy_json_response, f_vc_dbusmsg_ctx)))
            {
                VC_LOG_INFO1(("policyjsonpayload json data  msg %s", updatedpolicypayload));
            }
            else
            {
                VC_LOG_ERROR(("policyjsonpayload json data  msg %s FAILED", key));
            }
        }
        else
        {
            VC_LOG_ERROR(("policyjsonpayload json data  FAILED"));
        }
    }
    if(sdkparam)
    {
        VC_FreeStaticP(sdkparam);
    }
    if(policy_json_response)
    {
        SYSTEMUTIL_JSON_Item_Delete(policy_json_response);
    }

    return updatedpolicypayload;
}

/**
 *@brief VC_Signaltoclients - calls dbus clients method
 *@param str : json payload
 *@return void on
 */
VC_STATUS Vccore::VC_Signaltoclients(const char *policydata, const jsonpmdata& sdkpayload)
{
    VC_STATUS status = VC_STATUS_SUCCESS;
    SYSTEMUTIL_JSON_Item l_pmjson_object1 = NULL, item_obj = NULL, client_obj = NULL;;
    SYSTEMUTIL_JSON_Item_Type get_type;
    string l_action, l_client;
    char *pbuffer, *updatedpbuffer;
    int ncommands = DEFAULT_CMDSIZE;
    VcDBusServer * pVcDBusServer;
    VC_LOG_FN_ENTRY();

    pVcDBusServer = VcDBusServer::getInstance();
    if ((l_pmjson_object1 = SYSTEMUTIL_JSON_Parse((const char *) policydata, f_vc_vcdatamsg_ctx)) == NULL)
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed"));
    }

    get_type = SYSTEMUTIL_JSON_Item_GetType(l_pmjson_object1);
    if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
    {
        ncommands = SYSTEMUTIL_JSON_Array_GetSize(l_pmjson_object1);
    }

    for (int cmdindex = 0; cmdindex < ncommands; cmdindex++)
    {
        if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            item_obj = SYSTEMUTIL_JSON_Array_GetItem(l_pmjson_object1, cmdindex);
        }
        else
        {
            item_obj = l_pmjson_object1;
        }

        if (NULL != (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(item_obj, f_vc_vcdatamsg_ctx)))
        {
            VC_LOG_INFO1(("pbuffer  json data  msg %s", pbuffer));

            client_obj = SYSTEMUTIL_JSON_Object_GetItem(item_obj, "targetapp");
            if (client_obj != NULL)
            {
                l_client = (char*) SYSTEMUTIL_JSON_Item_GetString(client_obj);
                updatedpbuffer = Vccore::VC_updatepayload(pbuffer, sdkpayload);
                if(updatedpbuffer != NULL)
                {
                    if (l_client.compare(string("QML")) == 0)
                    {
                        VC_LOG_INFO1(("QML pbuffer  json data  msg %s", updatedpbuffer));
                        pVcDBusServer->iux_notify(updatedpbuffer);
                    }
                    else if (l_client.compare(string("WEBAPP")) == 0)
                    {
                        VC_LOG_INFO1(("WEBAPP pbuffer   json data  msg %s", updatedpbuffer));
                        pVcDBusServer->WEB_notify(updatedpbuffer);
                    }
                    else if (l_client.compare(string("AFM")) == 0)
                    {
                        VC_LOG_INFO1(("AFM pbuffer  json data  msg %s", updatedpbuffer));
                        pVcDBusServer->AFM_notify(updatedpbuffer);
                    }
                    else
                    {
                        VC_LOG_INFO1(("SYSTEMUTIL_JSON_Parse Failed to notify client"));
                        status=VC_STATUS_FAILED;
                    }
                    VC_FreeStaticP(updatedpbuffer);
                }
                else
                {
                    VC_LOG_INFO1(("JSON update buffer FAILED"));
                }
            }
        }
        if(pbuffer)
            VC_FreeStaticP(pbuffer);
    }
    if(l_pmjson_object1)
    SYSTEMUTIL_JSON_Item_Delete(l_pmjson_object1);

    VC_LOG_FN_EXIT();
    return status;
}

static jsonpmdata VC_createJsonpmData(char *str)
{
    VC_LOG_FN_ENTRY();
    jsonpmdata sdkdata =  { NULL, };
    string  jsonstring;
    std::string getitem;

    VC_LOG_INFO1(("input str = :%s ", string(str).c_str()));
    jsonstring = string(str).c_str();
    sdkdata = Vccore::VC_Jsonparse(jsonstring, getitem);

    VC_LOG_FN_EXIT();
    return sdkdata;
}

static void VC_clearDelayedNotificationData()
{
    VC_LOG_FN_ENTRY();
    if(delayed_notification_data.policydata != NULL){
        VC_FreeStaticP(delayed_notification_data.policydata);
        delayed_notification_data.policydata = NULL;
    }
    if(delayed_notification_data.sdkdata != NULL){
        VC_FreeStaticP(delayed_notification_data.sdkdata);
        delayed_notification_data.sdkdata = NULL;
    }
    VC_LOG_FN_EXIT();
}

/* VCTASK_EVENT_DELAYED_NOTIFICATION_TIMER */
void VC_HandleDelayedNotificationTimerExpiry(void *payload)
{
    VC_LOG_FN_ENTRY();

    if (NULL == delayed_notification_data.policydata)
    {
        VC_LOG_INFO1(("policy data not found"));
        VC_LOG_FN_EXIT();
        return;
    }

    VC_LOG_INFO1(("policy data = %s", delayed_notification_data.policydata));
    VC_LOG_INFO1(("sdk data = %s", delayed_notification_data.sdkdata));

    jsonpmdata sdkdata =  { NULL, };
    string  command,activeclient,activeappname;
    if(delayed_notification_data.sdkdata != NULL){
        sdkdata = VC_createJsonpmData(delayed_notification_data.sdkdata);
    }

    VcDBusServer::Vc_Getactiveclient(activeclient,activeappname);

    // READ THE DELAYED ACTION & TARGET APP FROM VCCONFIG
    SYSTEMUTIL_JSON_Item config_object = VC_getNonArrayConfigObject(delayed_notification_data.policydata);
    command = VC_getStringValueFromObject(config_object,VC_CONFIG_OBJ_DATA_KEY_DELAYED_ACTION);
    char* target_app = VC_getStringValueFromObject(config_object,VC_CONFIG_OBJ_DATA_KEY_FOCUSED_APP);
    VC_LOG_INFO1(("target_app = %s,delayed_action = %s", target_app,command.c_str()));

    // REFER VC POLICY & SIGNAL TO CLIENTS
    char* jsonpayload = vcpolicy(string(target_app).c_str(),string(activeappname).c_str(),command.c_str());
    Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);

    // FREE ALLOCATIONS
    if(sdkdata.Jsonobject)
    {
        SYSTEMUTIL_JSON_Item_Delete(sdkdata.Jsonobject);
    }
    if(jsonpayload)
    {
        VC_FreeStaticP(jsonpayload);
    }
    VC_clearDelayedNotificationData();
    SYSTEMUTIL_JSON_Item_Delete(config_object);
    client_notification_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    VC_LOG_FN_EXIT();
}

static void VC_DelayedNotificationTimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle)
{
   VC_STATUS vc_status = VC_STATUS_FAILED;
   VCTASK_MESSAGE vc_message = { 0 };

   VC_LOG_FN_ENTRY();

   vc_message.topic_name = NULL;
   vc_message.payload = (uint32_t *)user_data_handle;

   VC_LOG_INFO1(("VC_DelayedNotificationTimerCB: user_data_handle: %p", user_data_handle));

   vc_status = VC_PostMsgToVCTask(VCTASK_EVENT_DELAYED_NOTIFICATION_TIMER, &vc_message);
   if (vc_status != VC_STATUS_SUCCESS)
   {
       VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
       VC_clearDelayedNotificationData();
   }

   client_notification_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
   VC_LOG_FN_EXIT();
}

VC_STATUS Vccore::VC_SignaltoclientsWithDelay(char * policydata, char * sdkpayload, uint32_t delay)
{
    VC_LOG_FN_ENTRY();
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    char *tmpData = (char *)VC_AllocStaticP(strlen(policydata) + 1);
    if (tmpData != NULL)
    {
    #ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(tmpData, (size_t) strlen(policydata) + 1, 0, (size_t) strlen(policydata) + 1);
            memcpy_s((void *)tmpData, (size_t) strlen(policydata), (const void *) policydata, (size_t) strlen(policydata));
    #else
            memset(tmpData, 0, (size_t) strlen(policydata) + 1);
            memcpy((void *)tmpData, (const void *)policydata, (size_t) strlen(policydata));
    #endif
    }

    char *tmpsdkPaylod = NULL;
    if(sdkpayload != NULL){
        tmpsdkPaylod = (char *)VC_AllocStaticP(strlen(sdkpayload) + 1);
        if (tmpsdkPaylod != NULL)
        {
    #ifdef ENABLE_SAFEC_LIB_SUPPORT
            memset_s(tmpsdkPaylod, (size_t) strlen(sdkpayload) + 1, 0, (size_t) strlen(sdkpayload) + 1);
            memcpy_s((void *)tmpsdkPaylod, (size_t) strlen(sdkpayload), (const void *) sdkpayload, (size_t) strlen(sdkpayload));
    #else
            memset(tmpsdkPaylod, 0, (size_t) strlen(sdkpayload) + 1);
            memcpy((void *)tmpsdkPaylod, (const void *)sdkpayload, (size_t) strlen(sdkpayload));
    #endif
        }

    }

    if (client_notification_timeout_handle != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        VC_LOG_INFO1(( "Cancelling the current timer and restarting again for Client Notification Delay"));
        (void)SYSTEMALARM_Cancel(client_notification_timeout_handle);
        VC_clearDelayedNotificationData();
        client_notification_timeout_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    VC_LOG_INFO1(( "storing policydata = %s",tmpData));
    VC_LOG_INFO1(( "storing sdkdata = %s",tmpsdkPaylod));
    delayed_notification_data.policydata = tmpData;
    delayed_notification_data.sdkdata = tmpsdkPaylod;

    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.is_repeating = false;
    alarm_info.alarm_data.rel_info.user_data = (uintptr_t)&delayed_notification_data;
    alarm_info.alarm_data.rel_info.callback = VC_DelayedNotificationTimerCB;
    alarm_info.alarm_data.rel_info.timeout = delay;

    sys_status = SYSTEMALARM_Set(&alarm_info, &client_notification_timeout_handle);
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        VC_LOG_INFO1(( "Client Notification Delay timer set"));
    }
    else
    {
        VC_LOG_ERROR(( "Failed to set Client Notification Delay, sys_status: 0x%X", sys_status));
    }
    VC_LOG_INFO1(( "sys_status 0x%x", sys_status));
    VC_LOG_FN_EXIT();
    return VC_STATUS();
}

/**
 *@brief  VC_HandleLEDIndicator : Function to display LED indicator for various commands received from Alexa
 *@param  command : command received from Alexa
 *@return None
 */
static void VC_HandleLEDIndicator(string command)
{
    bool ledStatus = FALSE;
    uint32_t color = 0;
    uint32_t ledIndicator = 0;
    VC_STATUS status = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("command :%s ", command.c_str()));

    status = VC_GetVoiceLedIndicatorVal(&ledIndicator);
    VC_LOG_INFO1(("status :0x%x ledIndicator :0x%x", status, ledIndicator));

    for (auto itr = VcNotificationCmdMap.begin(); itr != VcNotificationCmdMap.end(); ++itr)
    {
        if (itr->second == command)
        {
            switch(itr->first)
            {
                case VC_NOTIFICATION_DIALOG_ERROR_CMD:
                case VC_NOTIFICATION_ALERT_ERROR_CMD:
                case VC_NOTIFICATION_AUTHORIZATION_ERROR_CMD:
                case VC_NOTIFICATION_AUTH_ERROR_CMD:
                case VC_NOTIFICATION_CONNECTION_ERROR_CMD:
                case VC_NOTIFICATION_MQTT_CONNECTION_ERROR_CMD:
                case VC_NOTIFICATION_ERROR_CMD:
                    ledStatus = TRUE;
                    color = LED_RED;
                    VC_SetLEDErrorTimeout();
                    break;
                case VC_NOTIFICATION_LISTENING_CMD:
                case VC_NOTIFICATION_THINKING_CMD:
                case VC_NOTIFICATION_SPEAKING_CMD:
                    ledStatus = TRUE;
                    color = LED_BLUE;
                    break;
                case VC_NOTIFICATION_ALERTCB_READY_CMD:
                case VC_NOTIFICATION_ALERTCB_STARTED_CMD:
                    ledStatus = TRUE;
                    color = LED_CYAN;
                    f_is_alert_active = true;
                    break;
                case VC_NOTIFICATION_IDLE_CMD:
                case VC_NOTIFICATION_IDLE_INFO_CMD:
                case VC_NOTIFICATION_APLSHOW_NOTIFY_CMD:
                    if (f_is_dnd_enabled == true)
                    {
                        ledStatus = TRUE;
                        color = LED_PURPLE;
                        VC_SetLEDErrorTimeout();
                    }
                    else
                    {
                        color = LED_CYAN;
                        if (f_is_alert_active) {
                            ledStatus = TRUE;
                        } else {
                            ledStatus = FALSE;
                        }
                    }
                    break;
                case VC_NOTIFICATION_APLHIDE_NOTIFY_CMD:
                case VC_NOTIFICATION_ALERTCB_STOPPED_CMD:
                case VC_NOTIFICATION_ALERTCB_COMPLETED_CMD:
                case VC_NOTIFICATION_ALERTCB_SNOOZED_CMD:
                case VC_NOTIFICATION_INDICATOR_OFF_CMD:
                    ledStatus = FALSE;
                    color = LED_CYAN;
                    f_is_alert_active = false;
                    break;
                case VC_NOTIFICATION_DND_ON_CMD:
                    ledStatus = TRUE;
                    color = LED_PURPLE;
                    VC_SetLEDErrorTimeout();
                    break;
                case VC_NOTIFICATION_INDICATOR_ON_CMD:
                    /* Turn on notification LED indicator only if DND is not enabled */
                    if (f_is_dnd_enabled == false)
                    {
                        ledStatus = TRUE;
                        color = LED_YELLOW;
                    }
                    break;
                default:
                    break;
            }

            if (ledStatus == FALSE && f_is_pending_notification_available == true && f_is_dnd_enabled == false)
            {
                ledStatus = TRUE;
                color = LED_YELLOW;
            }

            VC_LOG_INFO1(("ledStatus :%d color: 0x%x ledIndicator:0x%x", ledStatus, color, ledIndicator));
            APISetFrontPanelIndicatorEx(ledIndicator, (BOOLEAN)ledStatus, color);
        }
    }

    VC_LOG_FN_EXIT();
}

static VC_STATUS VC_UnmuteSTB(const std::string& activeclient, const jsonpmdata& sdkdata)
{
    VC_STATUS retStatus = VC_STATUS_SUCCESS;
    char *jsonpayload = NULL;
    BYTE audio_left_level = 0, audio_right_level = 0;
    std::string null_str;
    BOOLEAN vcstb_is_mute = (BOOLEAN) FALSE ; // reading value from APIGetMuteStatus

    VC_LOG_FN_ENTRY();

    if (OK == APIGetMuteStatus(&vcstb_is_mute))
    {
        VC_LOG_INFO1(("VC MUTE STATE %s STB[%d]", VC_VSK_JSON_MUTE, vcstb_is_mute));
        /*unmute the audio if audio is  in mute state  */
        if(vcstb_is_mute)
        {
            VC_LOG_INFO1(("VC MUTE is TRUE STATE %s STB[%d]", VC_MUTEOFF_CMD_NOTIFY_STRING, vcstb_is_mute));
            jsonpayload = vcpolicy(string(activeclient).c_str(), null_str, VC_MUTEOFF_CMD_NOTIFY_STRING);
            retStatus = Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);
        }
        if (jsonpayload)
        {
            VC_FreeStaticP(jsonpayload);
        }
    }
    /*set default volume to 52 if volume level is 0 */
    if (OK == APIGetVolume(&audio_left_level,&audio_right_level))
    {
        VC_LOG_INFO1(("AUDIO :APIGetVolume left=%d,right=%d", audio_left_level, audio_right_level));
        if(audio_left_level == 0 && audio_right_level == 0)
        {
            jsonpayload = vcpolicy(string(activeclient).c_str(), null_str, VC_SET_DEFAULT_VOLUME_CMD_NOTIFY_STRING);
            retStatus = Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);
        }
        if (jsonpayload)
        {
            VC_FreeStaticP(jsonpayload);
        }
    }

    VC_LOG_FN_EXIT();
    return retStatus;
}

/**
 *@brief VC_HandleAVSNotification - signal from avs sdk  about avssdk states events &notifications and other settings.
 *@param str : signal is of format ":ver:appStatus:param".
 *@return void.
 */

VC_STATUS VC_HandleAVSNotification(char *str)
{
    VC_STATUS retStatus = VC_STATUS_SUCCESS;
    jsonpmdata sdkdata =  { NULL, };
    char *jsonpayload = NULL;
    string  command,activeclient,activeappname,dummy;
    std::string null_str;
    vcconfigjson vccfgdata;
    Vccore * pVccore;
    bool notifyclient = FALSE;
    char *tokenizedpayload = nullptr;
    VcDBusServer * pVcDBusServer = VcDBusServer::getInstance();

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("Payload from AVSSDK  :%s ", string(str).c_str()));
    sdkdata = VC_createJsonpmData(str);
    VcDBusServer::Vc_Getactiveclient(activeclient,activeappname);
    VC_LOG_INFO1(("ActiveClient:%s,Activeappname:%s",string(activeclient).c_str(),string(activeappname).c_str()));

    if(sdkdata.command != "AUTHORIZATION")
    {
        command = Vccore::VC_Getcommandfromnotifystring(sdkdata.Jsonobject_param, sdkdata.command.c_str());
        VC_LOG_INFO1(("command[%s] f_avsState[%d] f_is_audio_device_acquired[%d] f_isAlexaEnabled[%d] f_isUIReady[%d] f_isAuthorized[%d] f_is_dnd_enabled[%d] f_is_alert_active[%d]",
                    string(command).c_str(), f_avsState, f_is_audio_device_acquired, f_isAlexaEnabled, f_isUIReady, f_isAuthorized, f_is_dnd_enabled, f_is_alert_active));

        if (command == VC_COMMAND_ALERT_ACTIVE)
        {
            // if STB is in mute state during incoming alert, unmute STB
            VC_UnmuteSTB(activeclient, sdkdata);
        }

        /* Allowing to call VC_HandleLEDIndicator() even though activeappname is YOUTUBE and
           command is VC_SDK_STATE_IDLE/VC_SDK_STATE_IDLE_INFO to turn off the LED on state change to IDLE */
        if ((activeappname != YOUTUBE_APP || command == VC_SDK_STATE_IDLE || command == VC_SDK_STATE_IDLE_INFO) && f_isUIReady && f_isAuthorized)
        {
            VC_HandleLEDIndicator(command);
        }

        if (command == VC_COMMAND_NOTIFICATION_INDICATOR_ON)
        {
            f_is_pending_notification_available = true;
            if (f_isUIReady == true && f_isAuthorized == true && f_is_dnd_enabled == false && activeappname != YOUTUBE_APP)
            {
                VC_PlayPCMData(VC_PCM_PLAY_TONE_NOTIFICATION);
            }
        }

        if (command == VC_COMMAND_NOTIFICATION_INDICATOR_OFF)
        {
            f_is_pending_notification_available = false;
        }

        /* Store last received VSK for diagnostics */
        if (VC_CMD_VSK == command)
        {
            VC_StoreLastVSKInfo(sdkdata);
        }

        /* Update connection status */
        if (VC_COMMAND_CONNECTION == command)
        {
            VC_UpdateConnectionInfo(sdkdata);
        }

        notifyclient = TRUE;

        /* For all voice actions dont set the timer*/
        if(f_voiceAction != TRUE){
            /* Delay/wait the VSK command until the AVS state changes to IDLE to ensure the audio is completely played out.
             * Added the LISTENING state because sometimes MQTT/VSK is received first before the audio response played completely.
             * This handles cases where the state transitions from LISTENING to SPEAKING. */
            if ((VCGetAudioSyncTimeout() != 0) &&
               (command == VC_CMD_VSK) && ((f_avsState == LISTENING) || (f_avsState == SPEAKING) &&
               (f_is_audio_device_acquired == true)))
            {
                notifyclient = VC_HoldVSKCommandsUntilAudioResourceAvailable(str);
            }
        }
        else
        {
           VC_LOG_INFO1(("VC voiceaction has come avoiding the timer"));
           f_voiceAction=FALSE;
        }

        if((f_isStbInStandby) && (command==VC_SDK_STATE_LISTENING)) // when box is in stanby and alexa keyword detected, wakeup from standby*/
        {
            jsonpayload = vcpolicy(IUXCLIENT,null_str,VC_STANDBYOFF_CMD_NOTIFY_STRING);
            pVcDBusServer->iux_notify(jsonpayload);
            if (jsonpayload)
            {
                VC_FreeStaticP(jsonpayload);
                jsonpayload = NULL;
            }
        }

        /* Cancel the timer when next request started */
        if (f_avsState == LISTENING)
        {
            VC_UnmuteSTB(activeclient, sdkdata);
            VC_CancelPendingVSKRequest();
        }

        if ((notifyclient == TRUE) && (activeclient.length() != 0) && f_isUIReady) /* if any active client only we are notifying */
        {
            jsonpayload = vcpolicy(string(activeclient).c_str(),string(activeappname).c_str(),command.c_str());

            // RETRIEVE notificationDelay & CHECK IF DELAY IS NEEDED TO SIGNAL TO CLIENTS FROM vcconfig
            uint32_t notification_delay = VC_getNumericConfigValueFromNonArray(jsonpayload,VC_CONFIG_OBJ_DATA_KEY_NOTIFICATION_DELAY);
            VC_LOG_INFO1(("notification_delay= %d",notification_delay));
            if(notification_delay > 0){
                Vccore::VC_SignaltoclientsWithDelay((char *) jsonpayload, str, notification_delay);
            }else{
                Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);
            }
        }

        /**
         * Resuming the VSK command once Audio device is released.
         * Note: We supposed to resume based on f_avsState IDLE but currently AVS is suppressing
         *       the notification of IDLE state when APL card is active.
         */
        if ((f_is_audio_device_acquired == false) && (f_alarm_request_audio_sync_handle != SYSTEMALARM_HANDLE_ILLEGAL))
        {
            (void)SYSTEMALARM_Cancel(f_alarm_request_audio_sync_handle);
            f_alarm_request_audio_sync_handle = SYSTEMALARM_HANDLE_ILLEGAL;

            if (NULL != f_req_sync_payload)
            {
                VC_LOG_INFO1(("Resuming VSK command after Audio completely played, payload[%s]", f_req_sync_payload));
                VC_RetriggerPendingVSKRequest();
            }
        }
    }
    else
    {
        // command is `AUTHORIZATION`
        string auth_state = VC_getStringValueFromObject(sdkdata.Jsonobject_param, PARAMSTATE);
        VC_LOG_INFO1(("VC_Configupdate    f_enable_disable_commandcall :%d, auth_state %s", f_enable_disable_commandcall, auth_state.c_str()));
        Vccore::VC_AvsParamUpdate(CFGVASTATUS, &sdkdata);
        if(f_enable_disable_commandcall==TRUE) /*avoiding authorization notification on subsequent bootups*/
        {
            notifyclient=Vccore::VC_Configupdate(CFGVASTATUS,sdkdata); /*updating /mnt/flash/vcdata.json for auth states*/
            command = Vccore::VC_Getcommandfromnotifystring(sdkdata.Jsonobject_param, sdkdata.command.c_str());
            if((activeclient.length()!=0) && (notifyclient==TRUE) && f_isUIReady)/* if any active client only we are notifying */
              {
                  jsonpayload = vcpolicy(string(activeclient).c_str(),string(activeappname).c_str(),command.c_str());
                  Vccore::VC_Signaltoclients((const char *) jsonpayload, sdkdata);
                  if (jsonpayload)
                  {
                      VC_FreeStaticP(jsonpayload);
                      jsonpayload = NULL;
                  }
                  vccfgdata = pVccore->VC_Configread();
                  if (vccfgdata.vastatus=="ENABLED") //  Enable videoskill
                  {
                      VC_LOG_INFO1(("VC VIDEOSKILL ENABLE START"));
                      pVccore->VC_Videoskillenable();
                      jsonpayload = vcpolicy(IUXCLIENT,null_str,VC_APLINIT_CMD_NOTIFY_STRING);
                      if (jsonpayload != NULL)
                      {
                          VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA for APLINIT/LAUNCH :%s", string(jsonpayload).c_str()));
                          tokenizedpayload = VC_TokenizeRequest(jsonpayload);
                          if (tokenizedpayload != NULL)
                          {
                              pVcDBusServer->WEB_notify(tokenizedpayload);
                          }
                          else
                          {
                              VC_LOG_INFO1((" Failed to Generate TOKEN "));
                          }
                      }
                      else
                      {
                          VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA FAILED for APLINIT"));
                      }
                  }
                  else if (vccfgdata.vastatus=="DISABLED") //  close the browser
                  {
                      VC_LOG_INFO1(("VC VIDEOSKILL DISABLE START"));
                      jsonpayload = vcpolicy(WEBCLIENT,null_str,VC_APLINIT_CMD_NOTIFY_STRING);
                      if (jsonpayload != NULL)
                      {
                          VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA for APLINIT :%s", string(jsonpayload).c_str()));
                          pVcDBusServer->WEB_notify(jsonpayload);
                      }
                      else
                      {
                          VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA FAILED for APLINIT/EXIT"));
                      }
                  }
              }
        }
        else
        {
            vccfgdata = pVccore->VC_Configread();
            /* Enable video skill only after vastatus is Enabled. */
            if (vccfgdata.vastatus == "ENABLED")
            {
                if (vccfgdata.videoskillstatus == VC_VIDEO_SKILL_STATUS_DISABLE)
                {
                    /* It means videoskill is not yet enabled */
                    pVccore->VC_Videoskillenable();
                }
                else
                {
                    // Skip authorization uninitialized, this state is received over every AVS boot up,
                    // causing MQTT to be prematurely initialized
                    // {"command":"AUTHORIZATION","params":{"state":"UNINITIALIZED"}}
                    if (auth_state != "UNINITIALIZED")
                    {
                        /* VideoSkill is already enabled, so attempt to connect to MQTT */
                        VC_LOG_INFO1(("VC MQTT Connect START    "));
                        pVccore->VC_MQTTconnect();
                    }
                }
            }
        }
    }

    if(sdkdata.Jsonobject)
    {
        SYSTEMUTIL_JSON_Item_Delete(sdkdata.Jsonobject);
    }
    if(jsonpayload)
    {
        VC_FreeStaticP(jsonpayload);
    }
    VC_LOG_FN_EXIT();
    return retStatus;
}

static VC_STATUS VC_SendCommandToClient(const std::string& client, const std::string& cmd, const std::string& appName)
{
    VC_STATUS retStatus = VC_STATUS_SUCCESS;
    char *jsonpayload = NULL;
    VcDBusServer * pVcDBusServer = VcDBusServer::getInstance();

    if (pVcDBusServer == NULL)
    {
        VC_LOG_ERROR(("DBus connection instance is invalid"));
        return VC_STATUS_FAILED;
    }

    jsonpayload = vcpolicy(client, appName, cmd);

    if (jsonpayload != NULL)
    {
        VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA for %s :%s", cmd.c_str(), jsonpayload));
        pVcDBusServer->iux_notify(jsonpayload);
        VC_FreeStaticP(jsonpayload);
        jsonpayload = NULL;
    }
    else
    {
        VC_LOG_INFO1(("VCPOLICY RETURN JSON DATA FAILED for Command %s", cmd.c_str()));
        retStatus = VC_STATUS_FAILED;
    }

    return retStatus;
}

static VC_STATUS VC_IUX_NotifyAlexaFeatureAvailable()
{
    vcconfigjson vccfgdata = Vccore::VC_Configread();
    if (vccfgdata.vastatus =="DISABLED")
    {
        VC_LOG_INFO1(("ALEXA SDK STATUS IS DISABLED"));
        return VC_SendCommandToClient(IUXCLIENT, VC_ALEXAFEATURE_CMD_NOTIFY_STRING);
    }

    // Alexa is already enabled, need not notify FeatureAvailable
    return VC_STATUS_SUCCESS;
}

/**
 *@brief  Sends the command to SDK to update  the
          boot time parameters like volume, playbackstate etc.in the system
 *@return VC_STATUS -VC_STATUS_SUCCESS on no error, corresponding errors on failure
 */
static void VC_UpdateSTBstatestosdkonbootup(void)
{
    std::string resp;
    uint32_t ledIndicator = 0;
    VC_STATUS status = VC_STATUS_FAILED;

    VC_LOG_INFO1(("VC_UpdateSTBstatestosdkonbootup  f_isUIReady: %d", f_isUIReady));
    /**
     * Since f_isUIReady is already set to true during bootup, avoid sending the boot up parameters to SDK during
     * sign out followed by sign in scenario where UI will be calling SET_UI_REDINESS again.
     */
    if (f_isUIReady == true)
    {
        return;
    }

    VC_LOG_INFO1(("VC_UpdateBootparamstates  powerstate:%s,playstate:%s,volumestate:%s",f_powerstatenotify_str,f_plystatenotify_str,f_volumenotify_str));
    if(strnlen_s(f_powerstatenotify_str, (size_t)(VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1))!=0)
    {
        Vccore::VC_Postcmd(string(f_powerstatenotify_str).c_str(),resp);
    }
    if(strnlen_s(f_plystatenotify_str, (size_t)(VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1))!=0)
    {
        Vccore::VC_Postcmd(string(f_plystatenotify_str).c_str(),resp);
    }
    if(    strnlen_s(f_volumenotify_str, (size_t)(VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1))!=0)
    {
        Vccore::VC_Postcmd(string(f_volumenotify_str).c_str(),resp);
    }

    f_isUIReady = true;

    VC_IUX_NotifyAlexaFeatureAvailable();

    if (f_is_pending_notification_available == true && f_is_dnd_enabled == false)
    {
        /* Notify QML that there are pending notifications available */
        VC_HandleAVSNotification(NOTIFICATION_ON_PAYLOAD);
    }

    VC_LOG_INFO2(("VC_UpdateSTBstatestosdkonbootup  f_isUIReady: %d",f_isUIReady));
}

/**
 *@brief  Sets the Alexa Notification Messages, raised by vccore &
          Rendered by AVS Smart screen sdk
          on respective scenarios
 *@return None
 */
static void VC_SetVoiceNotificationMessages(SYSTEMUTIL_JSON_Item json_item)
{
    char *pbuffer = NULL;
    // Convert json to string & recreate json for since provided json is getting deleted.
    // Below is SAMPLE json set from application through SET_VOICE_NOTIFICATION_MESSAGES where error tags should match..
        //     VC_ERROR_ID_CA,VC_ERROR_ID_AUTH... defined in vccore.h
        //     {
        //     "authError": [{
        //             "eng": "AUTHORIZATION_ERROR"
        //         }, {
        //             "ara": "text in arabic....."
        //         },...
        //     ],
        //     "caError": [{
        //             "eng": "Please insert your card to use Alexa"
        //         }, {
        //             "ara": "text in arabic....."
        //         }, ...
        //     ],...
        //      }
    if (NULL == (pbuffer = SYSTEMUTIL_JSON_PrintUnformatted(json_item, f_vc_vcdatamsg_ctx)))
    {
        VC_LOG_INFO1(("VC_SetVoiceNotificationMessages:: JSON to String failed !!!"));
    }
    else
    {
        // free old memory before updating
        if (voiceNotificationMessages)
        {
            SYSTEMUTIL_JSON_Item_Delete(voiceNotificationMessages);
        }
        if ((voiceNotificationMessages = SYSTEMUTIL_JSON_Parse((const char *) pbuffer, f_vc_dbusmsg_ctx)) == NULL)
        {
            VC_LOG_INFO1(("VC_SetVoiceNotificationMessages:: SYSTEMUTIL_JSON_Parse Failed"));
        }
    }

    if (pbuffer)
    {
        VC_FreeStaticP(pbuffer);
    }
}

/**
 *@brief  Sends the command to SDK to configure the
          features based on the different error status in sthe system
 *@param  featureSet : SDK features list to be configured
 *@param  enabled : falg which says the feature to be enabled or disabled
 *@return VC_STATUS -VC_STATUS_SUCCESS on no error, corresponding errors on failure
 */
static VC_STATUS VC_EnableSDKFeatures(unsigned int featureSet, bool enabled)
{
    static VC_SDK_FEATURE_STATUS_INFO featureStatusListToNotify[MAX_NUM_FEATURES_CONFIGURABLE] = {0};
    VC_STATUS status = VC_STATUS_FAILED;
    uint32_t numOfFeaturesToNotify = 0;
    uint32_t featureInd = 0;
    int featureId = -1;

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("featureSet:%X ", featureSet));
    VC_LOG_INFO1(("enabled:%d ", enabled));
    do
    {
        if (featureId = (featureSet & (SDK_FEATURE_MASK << featureInd)))
        {
            VC_LOG_INFO1(("featureId[%d] :%d ", featureInd, featureId));

            for(int ind=0; ind<MAX_NUM_FEATURES_CONFIGURABLE; ind++)
            {
                VC_LOG_INFO1(("f_sdk_featureStatusInfo[%d].featureInd :%d ", ind, f_sdk_featureStatusInfo[ind].featureId));
                VC_LOG_INFO1(("f_sdk_featureStatusInfo[%d].enabled :%d ", ind, f_sdk_featureStatusInfo[ind].enabled));

                if (f_sdk_featureStatusInfo[ind].featureId == featureId)
                {
                    /**** Notify SDK only if there is a change in features status ****/
                    if (enabled != (f_sdk_featureStatusInfo[ind].enabled))
                    {
                        f_sdk_featureStatusInfo[ind].enabled = enabled;
                        strncpy(featureStatusListToNotify[numOfFeaturesToNotify++].featureString,
                                f_sdk_featureStatusInfo[ind].featureString,
                                strlen(f_sdk_featureStatusInfo[ind].featureString));
                        break;
                    }
                }
            }
        }
    }while(++featureInd < MAX_NUM_FEATURES_CONFIGURABLE);
    VC_LOG_INFO1(("numOfFeaturesToNotify :%d ", numOfFeaturesToNotify));

    if (numOfFeaturesToNotify > 0)
    {
        /**** Form the feature config command in required format and send to SDK ****/
        status = VC_SendCommandForSDKFeatureConfig(numOfFeaturesToNotify,
                                                   enabled,
                                                   &featureStatusListToNotify[0]);
    }
    VC_LOG_INFO1(("status :%d", status));
    VC_LOG_FN_EXIT();
    return status;
}

/**
 *@brief Handling the Notification of the change in the state of the current OTT APP
 *@param appName - Name of the active OTT APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
static void VC_HandleAFMAPPStateChange(char* appName, bool appState)
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("appName:%s", appName));
    VC_LOG_INFO1(("appState:%d", appState));

    if (appState == OTT_APP_INACTIVE)
    {
        f_isOTTAppState = OTT_APP_INACTIVE;
        VC_CheckAndEnableSDKFeatures(ACTIVATE);
    }
    else if (appState == OTT_APP_ACTIVE)
    {
        f_isOTTAppState = OTT_APP_ACTIVE;
        VC_CheckAndEnableSDKFeatures(DEACTIVATE);
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief Handling the Notification of the change in the state of the APP
 *@param clientName - Name of the client (AFM, QML or WEBAPP)
 *@param appName - Name of the active OTT APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
void VC_HandleAppStateChange(char *clientName, char* appName, bool appState)
{
    errno_t err_status = EINVAL;
    int diff = -1;

    VC_LOG_FN_ENTRY();
    if (EOK == (err_status = strcmp_s(clientName, MAX_APP_NAME_LEN, CLIENTNAME_AFM, &diff)))
    {
        if (0 == diff)
        {
            VC_HandleAFMAPPStateChange(appName, appState);
        }
        else
        {
            VC_LOG_ERROR(("State change of this APP [%s] not handled ",appName));
        }
    }
    else
    {
        VC_LOG_ERROR(("SAFEC Error :%d", err_status));
        /**** Other APP cases to be handled here ****/
    }
    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_HandleAppStateTransition - Handling the Notification of the change in the state of the APP
 *@param appState - current state of the OTT APP 0 - LOST_FOCUS 1 IN_FOCUS
 *@return nothing.
 */
void VC_HandleAppStateTransition(bool appState)
{
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("f_isOTTAppState:%d,appState:%d",f_isOTTAppState,appState));

    if ((f_isOTTAppState != OTT_APP_LAUNCH_STARTED) && (appState == true))
    {
        f_isOTTAppState = OTT_APP_LAUNCH_STARTED;
        VC_LOG_INFO1(("AppState Transitioning f_isOTTAppState:%d", f_isOTTAppState));
        VC_CheckAndEnableSDKFeatures(DEACTIVATE);
    }
    VC_LOG_FN_EXIT();
}


/**
 *@brief  VC_HandleAuthStateChange - Handling the change in authorization state of ALEXA module
 *@param  authStatus - can be DISABLED or AUTHORIZED
 *@return nothing.
 */
static void VC_HandleAuthStateChange(string authStatus)
{
    VC_LOG_FN_ENTRY();

    if ((authStatus == CFGDVASTATUS) || (authStatus == CFGFVASTATUS))
    {
        /**** cache the auth status ****/
        f_isAuthorized = FALSE;
        VC_CheckAndEnableSDKFeatures(DEACTIVATE);
    }
    else if (authStatus == CFGEVASTATUS)
    {
        f_isAuthorized = true;
        VC_CheckAndEnableSDKFeatures(ACTIVATE);
    }

    VC_LOG_FN_EXIT();
}

/**
 *@brief VC_HandleKeyEvent - Handling the action button event
 *@param pl_key_hci - key info
 *@return nothing.
 */
void VC_HandleKeyEvent(PL_KEY_HCI* pl_key_hci)
{
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH]= { 0 };
    VC_STATUS status = VC_STATUS_FAILED;
    uint32_t actionKey = 0;
    uint32_t mic_key = 0;
    string resp;
    string activeclient = "",activeappname = "";

    VC_LOG_FN_ENTRY();

    if ((VC_STATUS_SUCCESS == VC_GetActionKeyVal(&actionKey)) && (actionKey == pl_key_hci->key_event))
    {
        /**** ACTION BUTTON pressed or released ****/
        if (KEY_DOWN == pl_key_hci->key_state)
        {
            VC_LOG_INFO1(("Key :%d DOWN Event occured, f_isAlarmActive %d", pl_key_hci->key_event, f_isAlarmActive));
            if (f_isAlarmActive == true)
            {
                VC_DismissAlertIfActive();
                // Status is set to success as the alert is dismissed
                status = VC_STATUS_SUCCESS;
            }
            else
            {
                snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1, "%s", SDK_COMMAND_ACTION_EVENT_PRESS);
                status = Vccore::VC_Postcmd(string(notify_str).c_str(), resp);
            }
        }
        else if (KEY_UP == pl_key_hci->key_state)
        {
            if (f_isAlarmActive != true)
            {
                VC_LOG_INFO1(("Key :%d UP Event occured", pl_key_hci->key_event));
                snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH-1,"%s", SDK_COMMAND_ACTION_EVENT_RELEASE);
                status = Vccore::VC_Postcmd(string(notify_str).c_str(),resp);
            }
        }
        if (status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("Failed to send action event to SDK %d",status));
        }
    }
    else if ((VC_STATUS_SUCCESS == VC_GetMicKeyVal(&mic_key)) && (mic_key == pl_key_hci->key_event))
    {
        VcDBusServer::Vc_Getactiveclient(activeclient, activeappname);
        VC_LOG_INFO1(("ActiveClient:%s,Activeappname:%s", string(activeclient).c_str(), string(activeappname).c_str()));

        if (activeappname != YOUTUBE_APP)
        {
            if (KEY_DOWN == pl_key_hci->key_state)
            {
                VC_LOG_INFO1(("VC_HandleKeyEvent: MIC OFF received"));
                VC_PlayPCMData(VC_PCM_PLAY_TONE_MIC_OFF);
            }
            else
            {
                VC_LOG_INFO1(("VC_HandleKeyEvent: MIC ON received"));
                VC_PlayPCMData(VC_PCM_PLAY_TONE_MIC_ON);
            }

        }
    }
    else
    {
        VC_LOG_INFO1(("Notified key not handled. Ignore, Since its not Action Button Key"));
    }
    VC_LOG_FN_EXIT();
}

/**
*@brief VC_HandleConnectionStatus - Handling the change in STB-server connectivity status
*@param nwm connection status - VWS_NWM_CONN_STATUS
*@return nothing.
*/
void VC_HandleConnectionStatus(VWS_NWM_CONN_STATUS conn_status)
{
    VC_LOG_FN_ENTRY();

    if (VWS_NWM_CONN_STATUS_CONNECTED == conn_status)
    {
        f_isBoxConnected = TRUE;
        VC_CheckAndEnableSDKFeatures(ACTIVATE);
    }
    else if (VWS_NWM_CONN_STATUS_DISCONNECTED == conn_status)
    {
        f_isBoxConnected = FALSE;
        VC_CheckAndEnableSDKFeatures(DEACTIVATE);
    }

    VC_LOG_FN_EXIT();
 }

 /**
  *@brief VC_HandleFactoryReset - Handling the Factory reset request
  *@param None
  *@return nothing.
  */
void VC_HandleFactoryReset(void)
{
    Vccore *pVccore;

    pVccore->VC_SignOut();
    f_isLogoutInProgForFactReset = true;
}

 /**
  *@brief VC_HandleCAStatus - Handling the change CA module status in the STB
  *@param authStatus - CA_ERROR_STATUS shall be referred
  *@return nothing.
  */
 void VC_HandleCAStatus(CA_ERROR_STATUS errStatus)
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("errStatus :%s", (errStatus==CA_ERROR_OCCURED)?"CA_ERROR_OCCURED":"CA_ERROR_CLEARED"));

    if (CA_ERROR_CLEARED == errStatus)
    {
        /**** cache the CA error status ****/
        f_caErrorPresent = FALSE;
        VC_CheckAndEnableSDKFeatures(ACTIVATE);
    }
    else if (CA_ERROR_OCCURED == errStatus)
    {
        f_caErrorPresent = TRUE;
        VC_CheckAndEnableSDKFeatures(DEACTIVATE);
    }

    VC_LOG_FN_EXIT();
}

/**
 *@brief Form the command to be sent to SDK and send the same
 *@param numOfFeaturesToNotify - no of features to be configured in SDK
 *@param featureStatus - param t otell the feature to be enabled or disabled
 *@param pFeatureStatusInfo - pointer to the cached feature info
 *@return VC_STATUS - VC_STATUS_SUCCESS if no error, specific error otherwise(like VC_STATUS_INVALID_PARAMS)
 */
VC_STATUS VC_SendCommandForSDKFeatureConfig(uint32_t numOfFeaturesToNotify, bool featureStatus,
                                                            VC_SDK_FEATURE_STATUS_INFO *pFeatureStatusInfo)
{
    SYSTEMUTIL_JSON_Item sdkFeatureConfigCmd = NULL;
    SYSTEMUTIL_JSON_Item paramsFeatureList = NULL;
    SYSTEMUTIL_JSON_Item sdkParams = NULL;
    SYSTEMUTIL_JSON_Item item = NULL;
    char *feature = NULL, *jsonBuffer=NULL;
    VC_STATUS retStatus = VC_STATUS_FAILED;
    VC_STATUS intStatus = VC_STATUS_SUCCESS;
    uint32_t index = 0;
    string response = " ";

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("featureStatus %d", featureStatus));
    do
    {
        if (f_vc_vcdatamsg_ctx == NULL)
        {
            VC_LOG_ERROR(("context is not created"));
            break;
        }

        sdkFeatureConfigCmd = SYSTEMUTIL_JSON_Item_CreateObject(f_vc_vcdatamsg_ctx);

        if (ACTIVATE == featureStatus)
        {
            item = SYSTEMUTIL_JSON_Item_CreateString(ACTIVATEVA_CMD_STR, f_vc_vcdatamsg_ctx);
        }
        else
        {
            item = SYSTEMUTIL_JSON_Item_CreateString(DEACTIVATEVA_CMD_STR, f_vc_vcdatamsg_ctx);
        }

        if (NULL == item)
        {
            VC_LOG_ERROR(("Failed to create the Command item"));
            break;
        }
        if (SYSTEMUTIL_JSON_Object_AddItem(sdkFeatureConfigCmd, COMMAND_STR, item) != SYSTEMUTIL_STATUS_OK)
        {
            VC_LOG_ERROR(("Failed to add command item; possible memory allocation failure"));
            break;
        }

        if ((sdkParams = SYSTEMUTIL_JSON_Item_CreateObject(f_vc_vcdatamsg_ctx)) == NULL)
        {
            VC_LOG_ERROR(("Failed to create params item; possible memory allocation failure"));
            break;
        }

        if ((paramsFeatureList = SYSTEMUTIL_JSON_Item_CreateArray(f_vc_vcdatamsg_ctx)) == NULL)
        {
            VC_LOG_ERROR(("Failed to create feature List array; possible memory allocation failure"));
            break;
        }

        for (index=0; index<numOfFeaturesToNotify; index++)
        {
            VC_LOG_INFO1(("pFeatureStatusInfo[%d] %s", index,pFeatureStatusInfo[index].featureString));

            feature = pFeatureStatusInfo[index].featureString;

            if ((item = SYSTEMUTIL_JSON_Item_CreateString(feature, f_vc_vcdatamsg_ctx)) == NULL)
            {
                intStatus = VC_STATUS_FAILED;
                VC_LOG_ERROR(("Failed to create one of the feature string; possible memory allocation failure"));

                break;
            }
            if (SYSTEMUTIL_JSON_Array_AddItem(paramsFeatureList, item) != SYSTEMUTIL_STATUS_OK)
            {
                intStatus = VC_STATUS_FAILED;
                VC_LOG_ERROR(("Failed to add one of the feature config; possible memory allocation failure"));
                break;
            }
        }

        if (intStatus == VC_STATUS_FAILED)
        {
            VC_LOG_ERROR(("Failed to form feature list to be configured in SDK; possible memory allocation failure"));
            break;
        }

        if (SYSTEMUTIL_JSON_Object_AddItem(sdkParams, FEATURES_STR, paramsFeatureList) != SYSTEMUTIL_STATUS_OK)
        {
            VC_LOG_ERROR(("Failed to add feature to params object; possible memory allocation failure"));
            break;
        }

        if (SYSTEMUTIL_JSON_Object_AddItem(sdkFeatureConfigCmd, PARAMS_STR, sdkParams) != SYSTEMUTIL_STATUS_OK)
        {
            VC_LOG_ERROR(("Failed to add params object to the sdkFeatureConfigcmd; possible memory allocation failure"));
            break;
        }

        if ((jsonBuffer = SYSTEMUTIL_JSON_PrintUnformatted(sdkFeatureConfigCmd, f_vc_vcdatamsg_ctx)) == NULL)
        {
            VC_LOG_INFO1(("Failed to print the SDK command, json buffer NULL"));
            break;
        }

        VC_LOG_INFO1(("jsonBuffer   json data  msg %s", jsonBuffer));

        retStatus = Vccore::VC_Postcmd(string(jsonBuffer).c_str(),response);

        if(jsonBuffer)
            VC_FreeStaticP(jsonBuffer);

        FREE_JSON_ITEM(sdkFeatureConfigCmd);
        FREE_JSON_ITEM(paramsFeatureList);
        FREE_JSON_ITEM(sdkParams);
        FREE_JSON_ITEM(item);
    }while(0);

    VC_LOG_FN_EXIT();
    return retStatus;
}

void VC_NotifytoIUXclients(char *payload)
{
    VcDBusServer * pVcDBusServer;
    VC_LOG_FN_ENTRY();
    pVcDBusServer = VcDBusServer::getInstance();
    pVcDBusServer->iux_notify(payload);
}

static VC_STATUS VC_CheckAndEnableSDKFeatures(FEATURE_STATUS featureStatus)
{
    uint32_t featureSet = VC_FEATURE_DIALOG;
    VC_STATUS status = VC_STATUS_SUCCESS;

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("f_isBoxConnected :%d, f_isAuthorized :%d, f_caErrorPresent :%d", f_isBoxConnected, f_isAuthorized, f_caErrorPresent));
    VC_LOG_INFO1(("f_isOTTAppState :%d, f_isMQTTConnected :%d, f_isAlexaEnabled :%d, f_isUIReady :%d", f_isOTTAppState, f_isMQTTConnected, f_isAlexaEnabled, f_isUIReady));

    switch(featureStatus)
    {
        case ACTIVATE:
            featureSet = VC_FEATURE_ALERT_PLAYBACK;
            if( (f_isAuthorized == TRUE) &&
                (f_isBoxConnected == TRUE) &&
                (f_caErrorPresent == FALSE) &&
                (f_isAlexaEnabled == TRUE) &&
                (f_isMQTTConnected == TRUE))
            {
                featureSet = featureSet | ((f_isOTTAppState != OTT_APP_INACTIVE) ? 0 : VC_FEATURE_DIALOG);
            }

            VC_LOG_INFO2(("ACTIVATE::featureSet : 0x%x, featureStatus : %d", featureSet, featureStatus));
            status = VC_EnableSDKFeatures(featureSet, featureStatus);

            break;
        case DEACTIVATE:
            VC_LOG_INFO2(("DEACTIVATE::featureSet : 0x%x, featureStatus : %d", featureSet, featureStatus));
            status = VC_EnableSDKFeatures(featureSet, featureStatus);
            break;
        default:
            VC_LOG_ERROR(("Error It should Never Hit"));
            break;
    }

    VC_LOG_FN_EXIT();

    return status;
}


void VC_SetState(char *state)
{
    Vccore * pVccore;
    std::string stateStr = string(state);
    jsonpmdata vskStatus = {0};

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO2(("State %s", stateStr.c_str()));

    do
    {
        if(stateStr.length() == 0)
        {
            VC_LOG_ERROR(("Wrong State %s", stateStr.c_str()));
            break;
        }
        if(stateStr == VC_VSK_STR_VIDEOSKILL_ENABLED)
        {
            VC_LOG_INFO1(("State %s ; Initiating MQTT connect", stateStr.c_str()));
            vskStatus.sdata = string(VC_VIDEO_SKILL_STATUS_ENABLE).c_str();
            Vccore::VC_Configupdate(VC_VIDEO_SKILL_STATUS_STR, vskStatus);
            pVccore->VC_MQTTconnect();
            break;
        }
        if(stateStr == VC_VSK_STR_MQTT_SUCCESS)
        {
            f_isMQTTConnected = TRUE;
            VC_CheckAndEnableSDKFeatures(ACTIVATE);
        }
        else if(stateStr == VC_VSK_STR_MQTT_RETRY_IN_PROGRESS)
        {
            /* Retry is in progress. Monitor the state */
        }
        else
        {
            VC_LOG_ERROR(("Failed State %s ;Deactivating SDK", stateStr.c_str()));
            VC_CheckAndEnableSDKFeatures(DEACTIVATE);
        }
    }while(0);

    VC_LOG_FN_EXIT();
}


char* vc_getTime() {
    using namespace std::chrono;
    using clock = system_clock;
    std::ostringstream stream;
    static char gsvcTime[1024];

    const auto current_time_point {clock::now()};
    const auto current_time {clock::to_time_t (current_time_point)};
    const auto current_localtime {*std::localtime (&current_time)};
    const auto current_time_since_epoch {current_time_point.time_since_epoch()};
    const auto current_milliseconds {duration_cast<milliseconds> (current_time_since_epoch).count() % 1000};

    stream << std::put_time (&current_localtime, "%T") << "." << std::setw (3) << std::setfill ('0') << current_milliseconds;

    strcpy(gsvcTime,stream.str().c_str());
    return gsvcTime;
}

char* VC_TokenizeRequest(char * payload)
{
    SYSTEMUTIL_JSON_Item json_object = nullptr;
    SYSTEMUTIL_JSON_Item json_url_object = nullptr;
    SYSTEMUTIL_JSON_Item json_params_object = nullptr;

    int tokenID = 0;
    char * token = nullptr;
    int err = 0;
    char * result = nullptr;

    VC_LOG_FN_ENTRY();

    // Convert to JSON
    if (!(json_object = SYSTEMUTIL_JSON_Parse(payload, f_vc_vcdatamsg_ctx)))
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Parse Failed: Payload=[%s]", payload));
    }

    if (json_object && !(json_params_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, PARAMS)))
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Object_GetItem failed for getting %s object", PARAMS));
    }

    if (json_params_object && !(json_url_object = SYSTEMUTIL_JSON_Object_GetItem(json_params_object, URL)))
    {
        VC_LOG_INFO1((" SYSTEMUTIL_JSON_Object_GetItem Failed to get %s object", URL));
    }

    // Get Token
    if (json_url_object && JOSE_GenerateDefSymmitricToken(&tokenID, &token, &err))
    {
        VC_LOG_INFO1((" Token is Generated - %s", token));
        char * url = SYSTEMUTIL_JSON_PrintUnformatted(json_url_object, f_vc_vcdatamsg_ctx);
        string urlstr(url);

        // URL comes with double quotes. Hence Remove fist and last " (double quotes)
        if ( urlstr[0] == '"')
        {
            urlstr.erase(0,1);
        }
        if ( urlstr[urlstr.size()-1] == '"')
        {
            urlstr.erase(urlstr.size()-1,1);
        }
        urlstr += "?ConnectToken=";
        urlstr += token;

        SYSTEMUTIL_JSON_Object_ReplaceItem(json_params_object, URL,
                SYSTEMUTIL_JSON_Item_CreateString((const char *) urlstr.c_str(), f_vc_vcdatamsg_ctx));

        result = SYSTEMUTIL_JSON_PrintUnformatted(json_object, f_vc_vcdatamsg_ctx);
        if (url)
        {
            VC_FreeStaticP(url);
        }
    }
    else
    {
        VC_LOG_INFO1((" JOSE_GenerateDefSymmitricToken Failed"));
    }

    if(json_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_object);
    }

    if (token) {
       free(token);
    }

    return result;
}


void VC_ValidateToken(const string & token, bool & status)
{
    int err;
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1((" Token Received for Validation- %s", token.c_str()));
    status = JOSE_ValidateToken(0, (char *)token.c_str(), false, &err);
    if (!status)
    {
        VC_LOG_INFO1((" JOSE_ValidateToken Failed - ErrorCode %d", err));
    }
    return;
}

VC_STATUS Vccore::VC_SignOut(void)
{
   VC_STATUS status = VC_STATUS_SUCCESS;
   char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH] = {0};
   string response = " ";

   VC_LOG_FN_ENTRY();

   snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1,
            "%s",
            "{\"command\":\"DISABLE\",\"params\":{\"logLevel\":\"DEBUG9\"}}");

   VC_LOG_INFO1(("VC_SignOut: Sign out Alexa"));
   status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);

   VC_LOG_FN_EXIT();
   return status;
}

VC_STATUS Vccore::VC_HandleCancelSignInProcess(void)
{
    Vccore * pVccore;
    vcconfigjson vccfgdata;
    jsonpmdata vskStatus = {0};
    VC_STATUS status = VC_STATUS_SUCCESS;

    VC_LOG_FN_ENTRY();

    /* User has pressed cancel button while sign-in process. Do the following
        0. Disable Skill before signout; as it requires access Token
        1. Sign out the autorization if signed-in
        2. Disable videoskill if, enabled Or cancel the retry timers
        3. MQTT, lgnore the certs, terminate and cancel all the retry timers */

    VC_LOG_INFO2(("Cancel Action0. Disable VideoSkill"));
    VC_Videoskilldisable();
    VC_LOG_INFO2(("Cancel Action1. Alexa Sign Out"));
    VC_SignOut();
    VC_LOG_INFO2(("Cancel Action2a. Terminating VideoSkill"));
    VCVSKTerm();
    vccfgdata = pVccore->VC_Configread();
    if (vccfgdata.videoskillstatus == VC_VIDEO_SKILL_STATUS_ENABLE)
    {
        /* VideoSkill is enabled, disable it */
        VC_LOG_INFO2(("Cancel Action2b. Disabling VideoSkill"));
        vskStatus.sdata = string(VC_VIDEO_SKILL_STATUS_DISABLE).c_str();
        Vccore::VC_Configupdate(VC_VIDEO_SKILL_STATUS_STR, vskStatus);
    }

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
    VC_LOG_INFO2(("Cancel Action3. MQTT Terminate"));
    RNC_MQTT_Evo_Term();
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */
    VC_LOG_INFO2(("Cancel Action4. Cancel Operation completed"));

    VC_LOG_FN_EXIT();
    return status;
}

VC_STATUS Vccore::VC_HandleAlexaFeatureRequest(jsonpmdata pmdata)
{
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    string feature_enable;
    FEATURE_STATUS feature_status;
    VC_STATUS status = VC_STATUS_SUCCESS;

    VC_LOG_FN_ENTRY();

    item_json_object = SYSTEMUTIL_JSON_Object_GetItem(pmdata.Jsonobject_param, VC_JSON_ENABLE);
    if (item_json_object != NULL)
    {
        feature_enable = (char*) SYSTEMUTIL_JSON_Item_GetString(item_json_object);
        feature_status = (feature_enable == "true")? ACTIVATE : DEACTIVATE;
        f_isAlexaEnabled = (feature_enable == "true")? TRUE : FALSE;
        VC_LOG_INFO2(("VC_HandleAlexaFeatureRequest feature_enable:%s feature_status :%d f_isAlexaEnabled :%d, f_isUIReady :%d", feature_enable.c_str(), feature_status, f_isAlexaEnabled, f_isUIReady));
        VC_CheckAndEnableSDKFeatures(feature_status);
    }
    else
    {
        VC_LOG_INFO2(("Wrong parameter from UI"));
        status = VC_STATUS_FAILED;
    }

    VC_LOG_FN_EXIT();
    return status;
}

static void VC_RetriggerPendingVSKRequest(void)
{
    char *payload_str = NULL;
    size_t payload_len = strlen(f_req_sync_payload); /* Payload will be coming from amazon. Don't know the max length. So not using strnlen or strnlen_s */

    VC_LOG_INFO1(("f_req_sync_payload: %p", f_req_sync_payload));

    if (NULL != f_req_sync_payload)
    {
        payload_str = (char *)VC_AllocStaticP(payload_len + 1);
        if (NULL != payload_str)
        {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memzero_s(payload_str, payload_len + 1);
            memcpy_s((void *)payload_str, payload_len, (const void *) f_req_sync_payload, payload_len);
#else
            memset(payload_str, 0, payload_len + 1);
            memcpy((void *)payload_str, (const void *)f_req_sync_payload, payload_len);
#endif
            /* Free the memory allocated */
            VC_FreeStaticP(f_req_sync_payload);
            f_req_sync_payload = NULL;

            VC_HandleAVSNotification(payload_str);
            /* Free the memory allocated */
            VC_FreeStaticP(payload_str);
        }
    }
}

void VC_HandleRequestAudioSyncTimerExpiry(void *payload)
{
    VC_LOG_INFO1(("f_req_sync_payload: %p", f_req_sync_payload));

    if (NULL != f_req_sync_payload)
    {
        VC_LOG_INFO1(("Resuming VSK command after timer expiry"));
        VC_RetriggerPendingVSKRequest();
    }
}

/**
 *@brief  VC_RequestSyncTimerCB : Calback on the expiry of the timer trigerred for removal of error display
 *@param  handle : SYSTEMALARM_ALARM_HANDLE for the timer
 *@param  user_data_handle : user data passsed while creating the timer
 *@return None
 */
static void VC_RequestSyncTimerCB(SYSTEMALARM_ALARM_HANDLE handle, uintptr_t user_data_handle)
{
   VC_STATUS vc_status = VC_STATUS_FAILED;
   VCTASK_MESSAGE vc_message = { 0 };

   VC_LOG_FN_ENTRY();

   vc_message.topic_name = NULL;
   vc_message.payload = (uint32_t *)user_data_handle;

   VC_LOG_INFO1(("VC_RequestSyncTimerCB: user_data_handle: %p", user_data_handle));

   vc_status = VC_PostMsgToVCTask(VCTASK_EVENT_REQUEST_AUDIO_SYNC_TIMER, &vc_message);
   if (vc_status != VC_STATUS_SUCCESS)
   {
       VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
       /* Free the memory allocated */
       if (NULL != f_req_sync_payload)
       {
           VC_FreeStaticP(f_req_sync_payload);
           f_req_sync_payload = NULL;
       }
   }

   f_alarm_request_audio_sync_handle = SYSTEMALARM_HANDLE_ILLEGAL;
   VC_LOG_FN_EXIT();
}

/**
 * 1. Stop/Disable the current running audio.
 * 2. Wait for 500msecs.
 * 3. Set the default volume if user volume is zero or Unmute it user is muted.
 * 4. Play the audio tone.
 * 5. Wait for 500msecs.
 * 6. Resume the current running audio.
 */
static void VC_PlayMicOnOffTone(VC_PCM_PLAY_TONE tone)
{
    PCM_AUDIO_DATA  pcm_data = {0};
    BOOLEAN         mute_status = (BOOLEAN)FALSE;
    BYTE            audio_left_level = 0;
    BYTE            audio_right_level = 0;
    BYTE            default_audio_level = CLIENT_DefaultPercentageVolLevel();

    VC_LOG_INFO1(("VC_PlayMicOnOffTone: tone: %d delay_ticks:%d",
                        tone, (VCGetMicOnOffToneSyncTimeout() / TICKS_TO_MS)));

    APIGetMuteStatus(&mute_status);
    VC_LOG_INFO1(("VC_PlayMicOnOffTone: APIGetMuteStatus: mute_status: %d", mute_status));
    APIGetVolume(&audio_left_level, &audio_right_level);
    VC_LOG_INFO1(("VC_PlayMicOnOffTone: APIGetVolume: audio_left_level %d, audio_right_level %d",
            audio_left_level, audio_right_level));

    /* Pause the current playing audio (linear/vod) */
    APIEnableComponent(CT_AUDIO, (BOOLEAN)FALSE, XCGetDecXconnection());

    /* Wait for Audio decoding stopped */
    OSTimeDly(VCGetMicOnOffToneSyncTimeout() / TICKS_TO_MS);

    /* Mic on/off tone should be played when box is at mute state or when the volume level is 0 */
    if (audio_left_level == 0 && audio_right_level == 0)
    {
        // Set to default system value level
        APISetVolume(default_audio_level, default_audio_level);
        VC_LOG_INFO1(("VC_PlayMicOnOffTone: APISetVolume: default_vol: 52"));
    }
    if (mute_status == TRUE)
    {
        APISetMuteStatus((BOOLEAN)FALSE);
        VC_LOG_INFO1(("VC_PlayMicOnOffTone: APISetMuteStatus: UNMUTE"));
    }

    /* Play mic off/on (privacy mode on/off) pcm file */
    pcm_data.pcm_buffer = (tone == VC_PCM_PLAY_TONE_MIC_OFF) ? (char *)med_state_privacy_mode_on_wav + WAV_FILE_HEADER_OFFSET : (char *)med_state_privacy_mode_off_wav + WAV_FILE_HEADER_OFFSET;
    pcm_data.length = (tone == VC_PCM_PLAY_TONE_MIC_OFF) ? med_state_privacy_mode_on_wav_len - WAV_FILE_HEADER_OFFSET : med_state_privacy_mode_off_wav_len - WAV_FILE_HEADER_OFFSET;
    pcm_data.sample_rate = PCM_AUDIO_SAMPLE_RATE;
    pcm_data.sample_size = PCM_AUDIO_SAMPLE_SIZE;
    pcm_data.channels = PCM_AUDIO_CHANNEL;
    APIPcmPlayerInjectData(pcm_data);

    /* Wait for Tone playback completely playing */
    OSTimeDly(VCGetMicOnOffToneSyncTimeout() / TICKS_TO_MS);

    /* Restore original mute/volume status */
    if ((mute_status == TRUE) || (audio_left_level == 0 && audio_right_level == 0))
    {
        if (audio_left_level == 0 && audio_right_level == 0)
        {
            // Set to default system value level
            APISetVolume(audio_left_level, audio_right_level);
            VC_LOG_INFO1(("VC_PlayMicOnOffTone: APISetVolume: reset current volume: 52"));
        }
        if (mute_status == TRUE)
        {
            APISetMuteStatus((BOOLEAN)TRUE);
            VC_LOG_INFO1(("VC_PlayMicOnOffTone: APISetMuteStatus: MUTE"));
        }
    }
    /* Release the current playing audio (linear/vod) */
    APIEnableComponent(CT_AUDIO, (BOOLEAN)TRUE, XCGetDecXconnection());
}

static void VC_PlayPCMData(VC_PCM_PLAY_TONE tone)
{
    PCM_AUDIO_DATA  pcm_data = {0};

    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VC_PlayPCMData: tone: %d", tone));

    switch (tone)
    {
        case VC_PCM_PLAY_TONE_MIC_OFF:
        case VC_PCM_PLAY_TONE_MIC_ON:
        {
            VC_PlayMicOnOffTone(tone);
        }
            break;

        case VC_PCM_PLAY_TONE_WAKE_WORD_TONE:
        {
            /* Play wake word tone pcm file */
            pcm_data.pcm_buffer = (char *)med_ui_wakesound_wav + WAV_FILE_HEADER_OFFSET;
            pcm_data.length = med_ui_wakesound_wav_len - WAV_FILE_HEADER_OFFSET;
            pcm_data.sample_rate = PCM_AUDIO_SAMPLE_RATE;
            pcm_data.sample_size = PCM_AUDIO_SAMPLE_SIZE;
            pcm_data.channels = PCM_AUDIO_CHANNEL;
            APIPcmPlayerInjectData(pcm_data);
        }
            break;

        case VC_PCM_PLAY_TONE_END_TONE:
        {
            /* Play end tone pcm file */
            pcm_data.pcm_buffer = (char *)med_ui_endpointing_wav + WAV_FILE_HEADER_OFFSET;
            pcm_data.length = med_ui_endpointing_wav_len - WAV_FILE_HEADER_OFFSET;
            pcm_data.sample_rate = PCM_AUDIO_SAMPLE_RATE;
            pcm_data.sample_size = PCM_AUDIO_SAMPLE_SIZE;
            pcm_data.channels = PCM_AUDIO_CHANNEL;
            APIPcmPlayerInjectData(pcm_data);
        }
            break;

        case VC_PCM_PLAY_TONE_NOTIFICATION:
        {
            /* Play end tone pcm file */
            pcm_data.pcm_buffer = (char *)med_ui_notification_wav + WAV_FILE_HEADER_OFFSET;
            pcm_data.length = med_ui_notification_wav_len - WAV_FILE_HEADER_OFFSET;
            pcm_data.sample_rate = PCM_AUDIO_SAMPLE_RATE;
            pcm_data.sample_size = PCM_AUDIO_SAMPLE_SIZE;
            pcm_data.channels = PCM_AUDIO_CHANNEL;
            APIPcmPlayerInjectData(pcm_data);
        }
            break;

        default:
            break;
    }
    VC_LOG_FN_EXIT();
}

/* VCTASK_EVENT_REQUEST_AUDIO_SYNC_TIMER */
static bool VC_HoldVSKCommandsUntilAudioResourceAvailable(char *str)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    char *payload_str = NULL;
    bool notifyclient = TRUE;

    VC_LOG_INFO1(("Delaying VSK command until Audio completely played"));

    payload_str = (char *)VC_AllocStaticP(strlen(str) + 1);
    if (NULL != payload_str)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(payload_str, (size_t) strlen(str) + 1, 0, (size_t) strlen(str) + 1);
        memcpy_s((void *)payload_str, (size_t) strlen(str), (const void *) str, (size_t) strlen(str));
#else
        memset(payload_str, 0, (size_t) strlen(str) + 1);
        memcpy((void *)payload_str, (const void *)str, (size_t) strlen(str));
#endif

        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uintptr_t)payload_str;
        alarm_info.alarm_data.rel_info.callback = VC_RequestSyncTimerCB;
        alarm_info.alarm_data.rel_info.timeout = VCGetAudioSyncTimeout();

        /* Reset the previous timer if any active */
        VC_CancelPendingVSKRequest();
        if (f_alarm_request_audio_sync_handle == SYSTEMALARM_HANDLE_ILLEGAL)
        {
            sys_status = SYSTEMALARM_Set(&alarm_info, &f_alarm_request_audio_sync_handle);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                /* No need to notify to client */
                notifyclient = FALSE;
                f_req_sync_payload = payload_str;
                VC_LOG_INFO1(("VSK command delay timer set, f_alarm_request_audio_sync_handle: %x timeout: %d",
                    f_alarm_request_audio_sync_handle, alarm_info.alarm_data.rel_info.timeout));
            }
            else
            {
                VC_LOG_ERROR(("Failed to set VSK command delay timer"));
                VC_FreeStaticP(f_req_sync_payload);
                f_req_sync_payload = NULL;
            }
        }
        else
        {
            VC_LOG_ERROR(("Failed to clear existing alarm"));
            VC_FreeStaticP(f_req_sync_payload);
            f_req_sync_payload = NULL;
        }
    }
    return notifyclient;
}

static void VC_CancelPendingVSKRequest(void)
{
    /* Reset the previous timer if any active */
    if (f_alarm_request_audio_sync_handle != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        VC_LOG_INFO1(("Cancelling the existing timer"));
        (void)SYSTEMALARM_Cancel(f_alarm_request_audio_sync_handle);
        f_alarm_request_audio_sync_handle = SYSTEMALARM_HANDLE_ILLEGAL;

        /* Free the memory allocated */
        if (NULL != f_req_sync_payload)
        {
            VC_FreeStaticP(f_req_sync_payload);
            f_req_sync_payload = NULL;
        }
    }
}

bool VC_GetAudioResourcesReleaseStatus(void)
{
    BOOLEAN is_released = (BOOLEAN)FALSE;
    bool    is_resource_released = false;

    if ((OK == APIGetAudioResourcesReleaseStatus(&is_released)) && (TRUE == is_released))
    {
        is_resource_released = true;
    }
    return is_resource_released;
}

void VC_DismissAlertIfActive(void)
{
    VC_STATUS status = VC_STATUS_SUCCESS;
    string response = " ";
    char notify_str[VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH] = {0};

    VC_LOG_INFO1(("f_isAlarmActive[%d] f_is_alert_active[%d]", f_isAlarmActive, f_is_alert_active));

    if ((f_isAlarmActive == true) || (f_is_alert_active == true))
    {
        /*****************************************************
            Form the command to DELETE the ALERT
            message and send to SDK
        ******************************************************/
        snprintf(notify_str, VC_DBUS_CLIENT_NOTIFYPAYLOAD_CMD_LENGTH - 1, "%s", SDK_COMMAND_DELETE_ALERT);
        status = Vccore::VC_Postcmd(string(notify_str).c_str(), response);
        VC_LOG_INFO1(("Vc_Postcmd: response for DELETEALERT: %s status: %d", response.c_str(), status));
    }
}

static VC_MQTT_STATE MapRncMqttState(RNC_MQTT_EVO_STATE cert_state)
{
    VC_MQTT_STATE state = VC_MQTT_STATE_NONE;
    switch (cert_state)
    {
        case RNC_MQTT_EVO_STATE_INIT_ERROR:
            state = VC_MQTT_STATE_INIT_ERROR;
            break;

        case RNC_MQTT_EVO_STATE_CRED_MISSING:
            state = VC_MQTT_STATE_CRED_MISSING;
            break;

        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_IN_PROGRESS:
            state = VC_MQTT_STATE_CRED_DOWNLOAD_IN_PROGRESS;
            break;

        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED:
            state = VC_MQTT_STATE_CRED_DOWNLOAD_FAILED;
            break;

        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_SUCCESS:
            state = VC_MQTT_STATE_CRED_DOWNLOAD_SUCCESS;
            break;

        case RNC_MQTT_EVO_STATE_TOPIC_LIST_READY:
            state = VC_MQTT_STATE_TOPIC_LIST_READY;
            break;

        case RNC_MQTT_EVO_STATE_TOPIC_LOAD_ERROR:
            state = VC_MQTT_STATE_TOPIC_LOAD_ERROR;
            break;

        default:
            state = VC_MQTT_STATE_NONE;
            break;
    }
    return state;
}

static VC_MQTT_CONNECT_STATE MapRncMqttConnectState(RNC_MQTT_EVO_CONNECT_STATE broker_state)
{
    VC_MQTT_CONNECT_STATE state = VC_MQTT_CONNECT_STATE_NONE;
    switch (broker_state)
    {
        case RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK:
            state = VC_MQTT_CONNECT_STATE_CONNECTED_TO_NETWORK;
            break;

        case RNC_MQTT_EVO_CONNECT_STATE_IN_PROGRESS:
            state = VC_MQTT_CONNECT_STATE_IN_PROGRESS;
            break;

        case RNC_MQTT_EVO_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS:
            state = VC_MQTT_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS;
            break;

        case RNC_MQTT_EVO_CONNECT_STATE_FAILED:
            state = VC_MQTT_CONNECT_STATE_FAILED;
            break;

        case RNC_MQTT_EVO_CONNECT_STATE_CONNECTED:
            state = VC_MQTT_CONNECT_STATE_CONNECTED;
            break;

        default:
            state = VC_MQTT_CONNECT_STATE_NONE;
            break;
    }
    return state;
}

static void VC_StoreLastVSKInfo(const jsonpmdata& sdkdata)
{
    /* Update last VSK time in f_last_vsk_received_time */
    APIGetUtcNdsCurrentTime(&f_last_vsk_received_time);
    VC_LOG_INFO1(("VSK received time: %d %d",
        f_last_vsk_received_time.mjd, f_last_vsk_received_time.mutc));

    if (f_last_vsk_payload != NULL)
    {
        VC_FreeStaticP(f_last_vsk_payload);
        f_last_vsk_payload = NULL;
    }
    /* Update last VSK payload in f_last_vsk_payload */
    if (sdkdata.Jsonobject_voice_action != NULL)
    {
        f_last_vsk_payload = SYSTEMUTIL_JSON_PrintUnformatted(sdkdata.Jsonobject_voice_action, f_vc_dbusmsg_ctx);
        VC_LOG_INFO1(("VSK payload: %s", f_last_vsk_payload));
    }
}

static void VC_UpdateConnectionInfo(const jsonpmdata& sdkdata)
{
    string connection_state = VC_getStringValueFromObject(sdkdata.Jsonobject_param, PARAMSTATE);
    VC_LOG_INFO1(("ALEXA connection connection_state[%s]", connection_state));

    if (VC_COMMAND_CONNECTION_CONNECTED == connection_state)
    {
        f_is_acl_connected = true;
        VC_LOG_INFO1(("ALEXA connection estabilished"));
    }
    else if (VC_COMMAND_CONNECTION_DISCONNECTED == connection_state)
    {
        f_is_acl_connected = false;
        VC_LOG_ERROR(("!!! ALEXA connection disconnected !!!"));
    }
    else if (VC_COMMAND_CONNECTION_PENDING == connection_state)
    {
        VC_LOG_INFO1(("ALEXA connection initiated/pending"));
    }
}

void VC_FillDiagnosticsInfo(DIAGNOSTIC_PARAMETER *diagnostic_parameter)
{
    RNC_MQTT_EVO_STATE          cert_state = RNC_MQTT_EVO_STATE_NONE;
    RNC_MQTT_EVO_CONNECT_STATE  broker_state = RNC_MQTT_EVO_CONNECT_STATE_NONE;
    vcconfigjson                vccfgdata;
    Vccore                      *pVccore;
    VcDBusServer                *pVcDBusServer = VcDBusServer::getInstance();

    VC_LOG_FN_ENTRY();

    diagnostic_parameter->vc_info.is_authorized = (BOOLEAN)f_isAuthorized;
    diagnostic_parameter->vc_info.is_enabled = (BOOLEAN)f_isAlexaEnabled;
    diagnostic_parameter->vc_info.is_mqtt_connected = (BOOLEAN)f_isMQTTConnected;
    diagnostic_parameter->vc_info.is_appmode_connected = (BOOLEAN)f_isBoxConnected;
    diagnostic_parameter->vc_info.is_ottapp_active = (BOOLEAN)(f_isOTTAppState == OTT_APP_ACTIVE);
    diagnostic_parameter->vc_info.is_ca_error_present = (BOOLEAN)f_caErrorPresent;
    diagnostic_parameter->vc_info.is_ui_ready = (BOOLEAN)f_isUIReady;
    diagnostic_parameter->vc_info.is_resource_released = (BOOLEAN)VC_GetAudioResourcesReleaseStatus();
    diagnostic_parameter->vc_info.is_ffv_audio_pipe_started = (f_ffv_pipe_state == VIM_AUDIO_PIPE_STATE_PUMPING) ? (BOOLEAN)TRUE : (BOOLEAN)FALSE;
    diagnostic_parameter->vc_info.is_avs_active = (BOOLEAN)pVcDBusServer->VC_IsServerActive();
    diagnostic_parameter->vc_info.is_acl_connected = (BOOLEAN)f_is_acl_connected;
    diagnostic_parameter->vc_info.last_vsk_received_time = f_last_vsk_received_time;
    diagnostic_parameter->vc_info.last_vsk_payload = (UBYTE *)f_last_vsk_payload;

    vccfgdata = pVccore->VC_Configread();

    strncpy_s((char *)diagnostic_parameter->vc_info.device_id,
            MAX_DEVICE_ID_LENGTH + 1,
            (char *)vccfgdata.deviceid.c_str(),
            strnlen_s(vccfgdata.deviceid.c_str(), MAX_DEVICE_ID_LENGTH));

    diagnostic_parameter->vc_info.vsk_status = VCVSK_GetState();

    /* VSK not initiated so check stored value. */
    if ((VC_VSK_SESSION_STATE_NONE == diagnostic_parameter->vc_info.vsk_status) &&
        (vccfgdata.videoskillstatus == VC_VIDEO_SKILL_STATUS_ENABLE))
    {
        diagnostic_parameter->vc_info.vsk_status = VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS;
    }

    diagnostic_parameter->vc_info.mqtt_connect_error = VCVSK_GetMqttConnectError();
    if (RNC_MSG_STATUS_OK == RNC_MQTT_Evo_Get_State(&cert_state, &broker_state))
    {
        diagnostic_parameter->vc_info.mqtt_state = MapRncMqttState(cert_state);
        diagnostic_parameter->vc_info.mqtt_connect_state = MapRncMqttConnectState(broker_state);
    }
    VC_LOG_FN_EXIT();
}

