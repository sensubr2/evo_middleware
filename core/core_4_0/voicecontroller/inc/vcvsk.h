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
 * vcdbusclient.cpp
 * ============================
 *
 * @Author - Abhay
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declaration of vc video skill command interfaces
 */

#ifndef __VCVSK_H__
#define __VCVSK_H__

#define HTTP_STATUS_CODE_200            (200)
#define VC_VSK_MAX_NO_OF_HEADER         (4)
#define VC_VSK_MAX_STR_LEN              (256)
/* [IPDTH-58114] Increased to accommodate JSON payloads with 2048-byte tokens plus overhead */
#define VC_VSK_MAX_VWS_SPECIFIC_STR_LEN (4096)
/* [IPDTH-58114] As per the spec access length max can be 2048 to fix Alexa login failure */
#define VSK_ACESSKEY_STR_MAX_LENGTH 2048


#define VC_VSK_HTTP_LOCALHOST           "http://127.0.0.1"
#define VC_VSK_HTTP_LOCALHOST_PORT      8081

#define VC_VSK_ENDPOINT_OAUTH_TOKEN                 "oauth2/token"
#define VC_VSK_ENDPOINT_OAUTH_ENABLESKILL           "voice-resolver/1.0.0/skill/enableSkill"
#define VC_VSK_ENDPOINT_OAUTH_DISABLESKILL          "voice-resolver/1.0.0/skill/deleteSkill?defaultEndpoints=True"

#define VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG        "vwsFlags=addOauthTokenInUri"
#define VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE      "grant_type=urn:ietf:params:oauth:grant-type:token-exchange"
#define VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN   "subject_token_type=urn:ietf:params:oauth:token-type:access_token"
#define VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE           "scope=urn:synamedia:vcs:ovp:alexa_authorization_code"
#define VC_VSK_HTTP_HDR_CONT_TYPE_JSON              "Content-Type:application/json"
#define VC_VSK_HTTP_HDR_CONT_TYPE_URLENCODED        "Content-Type:application/x-www-form-urlencoded"
#define VC_VSK_HTTP_HDR_ACCEPT_JSON                 "Accept:application/json"
#define VC_VSK_HTTP_HDR_CACHE_CONTROL               "cache-control: no-cache"

#define VC_VSK_HTTP_PAYLOAD_GRANT_TYPE_STR          "grant_type"
#define VC_VSK_HTTP_PAYLOAD_GRANT_VAL_SESSION_COOKIE  "session_cookie"
#define VC_VSK_HTTP_PAYLOAD_GRANT_VAL_REFRESH_TOKEN  "refresh_token"
#define VC_VSK_HTTP_PAYLOAD_GRANT_VAL_ACCESS_TOKEN   "access_token"
#define VC_VSK_HTTP_PAYLOAD_SCOPE_STR                "scope"
#define VC_VSK_HTTP_PAYLOAD_SCOPE_VAL_ALEXA          "instant_alexa"
#define VC_VSK_HTTP_PAYLOAD_AUTH_CODE                "auth_code"
#define VC_VSK_HTTP_PAYLOAD_REDIRECT_URI             "redirect_uri"
#define VC_VSK_HTTP_PAYLOAD_VERIFICATION_CODE        "verification_code"
#define VC_VSK_HTTP_HDR_EXPECT                       "Expect:  "

#define VC_VSK_JSON_TOKEN_TYPE                        "token_type"
#define VC_VSK_JSON_ACCESS_TOKEN                      "access_token"
#define VC_VSK_JSON_REDIRECT_URI                      "redirect_uri"
#define VC_VSK_JSON_SCOPE                             "scope"
#define VC_VSK_JSON_VERIFICATION_CODE                 "verification_code"

#define VC_VSK_STR_VIDEOSKILL_ENABLED                 "VIDEOSKILL_ENABLED"
#define VC_VSK_STR_VIDEOSKILL_ENABLE_FAILED           "VIDEOSKILL_ENABLE_FAILED"
#define VC_VSK_STR_MQTT_SUCCESS                       "MQTT_CONNECT_SUCCESS"
#define VC_VSK_STR_MQTT_FAILURE                       "MQTT_CONNECT_FAILURE"
#define VC_VSK_STR_MQTT_CERT_REVOKED                  "MQTT_CERT_REVOKED"
#define VC_VSK_STR_MQTT_RETRY_IN_PROGRESS             "RETRY_IN_PROGRESS"

typedef enum
{
    VC_VSK_HTTP_REQUEST_TYPE_NONE,
    VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN,
    VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL,
    VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL,
}VC_VSK_HTTP_REQUEST_TYPE;

typedef struct _VC_VSK_SESSION
{
    VC_VSK_SESSION_STATE vsk_state;
    VC_MQTT_CONNECT_ERROR vsk_mqtt_error;
    size_t no_of_attempts;
    char *refresh_token;
    char *access_token;
    char *redirect_uri;
/*    char *sdk_auth_token; // need to revist and check for the crash (dynamic allocation) */
    char sdk_auth_token[VSK_ACESSKEY_STR_MAX_LENGTH + 1];
    char *verification_code;
}VC_VSK_SESSION;


#ifdef ENABLE_MQTT_CLIENT_SUPPORT
#define VC_VSK_TOPIC_TYPE_TO_BE_SUBSCRIBED  "VOICE"
#define VC_VSK_JSON_VOICE_ACTION            "voice_action"
#define VC_VSK_JSON_PAYLOAD                 "payload"
#define VC_VSK_JSON_SOURCE                  "source"
#define VC_VSK_JSON_NAME                    "name"
#define VC_VSK_JSON_SENDKEYSTROKE           "SendKeystroke"
#define VC_VSK_JSON_SENDKEYSTROKE_LEN       13
#define VC_VSK_JSON_KEYSTROKE               "keystroke"
#define VC_VSK_JSON_CHANNEL                 "channel"
#define VC_VSK_JSON_CHANNEL_METADATA        "channelMetadata"
#define VC_VSK_JSON_ENTITIES                "entities"
#define VC_VSK_JSON_EXTERNAL_ID             "externalIds"
#define VC_VSK_JSON_STATUS                  "status"

#define VC_VSK_JSON_POWER_CONTROLLER        "Alexa.PowerController"
#define VC_VSK_JSON_SPEAKER                 "Alexa.Speaker"
#define VC_VSK_JSON_KEYPAD_CONTROLLER       "Alexa.KeypadController"
#define VC_VSK_JSON_PLAYBACK_CONTROLLER     "Alexa.PlaybackController"
#define VC_VSK_JSON_CHANNEL_CONTROLLER      "Alexa.ChannelController"
#define VC_VSK_JSON_LAUNCHER                "Alexa.Launcher"
#define VC_VSK_JSON_REMOTE_VIDEO_PLAYER     "Alexa.RemoteVideoPlayer"
#define VC_VSK_JSON_SEEK_CONTROLLER         "Alexa.SeekController"

#define VC_VSK_JSON_POWER_CONTROLLER_LEN    21
#define VC_VSK_JSON_SPEAKER_LEN             13
#define VC_VSK_JSON_KEYPAD_CONTROLLER_LEN   22
#define VC_VSK_JSON_PLAYBACK_CONTROLLER_LEN 24
#define VC_VSK_JSON_CHANNEL_CONTROLLER_LEN  23
#define VC_VSK_JSON_LAUNCHER_LEN            14
#define VC_VSK_JSON_REMOTE_VIDEO_PLAYER_LEN 23
#define VC_VSK_JSON_SEEK_CONTROLLER_LEN     20

#define VC_VSK_JSON_ACTION_FFWD             "FastForward"
#define VC_VSK_JSON_ACTION_FFWD_LEN         11
#define VC_VSK_JSON_ACTION_RWD              "Rewind"
#define VC_VSK_JSON_ACTION_RWD_LEN          6
#define VC_VSK_JSON_ACTION_PLAY             "Play"
#define VC_VSK_JSON_ACTION_PLAY_LEN         4
#define VC_VSK_JSON_ACTION_PAUSE            "Pause"
#define VC_VSK_JSON_ACTION_PAUSE_LEN        5
#define VC_VSK_JSON_ACTION_STOP             "Stop"
#define VC_VSK_JSON_ACTION_STOP_LEN         4
#define VC_VSK_JSON_ACTION_SETMUTE          "SetMute"
#define VC_VSK_JSON_ACTION_SETMUTE_LEN      7
#define VC_VSK_JSON_KEYSTROKE_SELECT        "SELECT"
#define VC_VSK_JSON_KEYSTROKE_SELECT_LEN    6
#define VC_VSK_JSON_KEYSTROKE_UP            "UP"
#define VC_VSK_JSON_KEYSTROKE_UP_LEN        2
#define VC_VSK_JSON_KEYSTROKE_DOWN          "DOWN"
#define VC_VSK_JSON_KEYSTROKE_DOWN_LEN      4
#define VC_VSK_JSON_KEYSTROKE_LEFT          "LEFT"
#define VC_VSK_JSON_KEYSTROKE_LEFT_LEN      4
#define VC_VSK_JSON_KEYSTROKE_RIGHT         "RIGHT"
#define VC_VSK_JSON_KEYSTROKE_RIGHT_LEN     5
#define VC_VSK_JSON_KEYSTROKE_BACK          "BACK"
#define VC_VSK_JSON_KEYSTROKE_BACK_LEN      4
#define VC_VSK_JSON_MUTE                    "mute"
#define VC_VSK_JSON_POWER_ON                "TurnOn"
#define VC_VSK_JSON_POWER_ON_LEN            6
#define VC_VSK_JSON_POWER_OFF               "TurnOff"
#define VC_VSK_JSON_POWER_OFF_LEN           7
#define VC_VSK_JSON_LAUNCH_TARGET           "LaunchTarget"
#define VC_VSK_JSON_LAUNCH_TARGET_LEN       12
#define VC_VSK_JSON_PAYLOAD_IDENTIFIER      "identifier"
#define VC_VSK_JSON_PAYLOAD_LAUNCH_YOUTUBE  "amzn1.alexa-ask-target.app.70045"

#define VC_VSK_JSON_COMMAND                 "{\"command\":\"VSKCOMMAND\"}"

typedef enum {
    VC_VSK_VOICE_ACTION_NONE,
    VC_VSK_VOICE_ACTION_POWER_CONTROLLER,
    VC_VSK_VOICE_ACTION_SPEAKER,
    VC_VSK_VOICE_ACTION_KEYPAD_CONTROLLER,
    VC_VSK_VOICE_ACTION_PLAYBACK_CONTROLLER,
    VC_VSK_VOICE_ACTION_CHANNEL_CONTROLLER,
    VC_VSK_VOICE_ACTION_LAUNCHER,
    VC_VSK_VOICE_ACTION_REMOTE_VIDEO_PLAYER,
    VC_VSK_VOICE_ACTION_SEEK_CONTROLLER
}VC_VSK_VOICE_ACTION;

typedef enum {
    VC_VSK_ACTION_RESULT_NONE,
    VC_VSK_ACTION_RESULT_KEY_PRESS,
    VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
}VC_VSK_ACTION_RESULT;

typedef struct _VC_VSK_ALEXA_PAYLOAD
{
    VC_VSK_ACTION_RESULT    result;
    VC_VSK_VOICE_ACTION     source;
    size_t                  hdi_key;
    char                    *name;
    size_t                  name_len;
}VC_VSK_ALEXA_PAYLOAD;

void VCVSKRegisterWithRNC(void);
void VCVSKHandleMQTTNotification(void *payload);
#endif /* ENABLE_MQTT_CLIENT_SUPPORT */

VC_STATUS VCVSKSetAccessToken(char *sdk_access_token, size_t sdk_access_token_len);
VC_STATUS VCVSKEnableSkill(void);
VC_STATUS VCVSKDisableSkill(void);
VC_VSK_SESSION_STATE VCVSK_GetState(void);
VC_MQTT_CONNECT_ERROR VCVSK_GetMqttConnectError(void);
void VCVSKHandleTimerCallback(void *payload);
void VCVSKHandleHTTPResponse(void *payload);
void VCVSKTerm(void);

#endif /* __VCVSK_H__ */

