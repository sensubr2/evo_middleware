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
 * @brief This file contains the vc video skill command interfaces
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "stdbool.h"

#include "type.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "apitype.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "vwsc_common.h"
#include "vws_context.h"

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
/* TODO: will be removed once we have a new definition in rnc_mqtt_interface.h. As of now its defined in
   rnc_mqtt_internal.h, which shouldn't be included here */
#ifndef RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM
#define RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM             (10)
#endif

#include "rnc_msg.h"
#include "rnc_mqtt_interface.h"
#include "rnc_mqtt_evo.h"

/* General includes */
#include "ucos.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"
/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apicontext.h"
#include "apievent.h"
#include "apirtc.h"

/*NVRAM Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

    /* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "networksearch.h"
#include "system.h"
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */
#include "vcapi.h"
#include "vclog.h"
#include "vctask.h"
#include "vcvsk.h"

/*===========================================================================*/
/*                       Definitions                                         */
/*===========================================================================*/
typedef struct
{
    char *url;
    VC_VSK_HTTP_REQUEST_TYPE type;
    HTTP_API_Slist_t *header_list;
    char *payload;
    char *http_response_buffer;
}VC_VSK_HTTP_RequestInfo;

/*===========================================================================*/
/*                       Globals                                             */
/*===========================================================================*/
static VC_VSK_SESSION   f_vc_vsk_session = { 0,};
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
static char *f_vc_vsk_empty_object_name_level1[] =
{
    VC_VSK_JSON_PAYLOAD,
    VC_VSK_JSON_CHANNEL
};
static char *f_vc_vsk_empty_object_name_level2[] =
{
    VC_VSK_JSON_CHANNEL,
    VC_VSK_JSON_CHANNEL_METADATA,
    VC_VSK_JSON_ENTITIES
};
static char *f_vc_vsk_empty_object_name_level3[] =
{
    VC_VSK_JSON_EXTERNAL_ID
};

#define VC_VSK_NO_OF_OFFSET     1000

static const uint32_t f_vc_vsk_exponential_retry_array[] = {
    10000,   // Retry 1:  10s
    50000,   // Retry 2:  50s
    250000,  // Retry 3:  250s = 4min 10s
    600000,  // Retry 4:  600s = 10min
    1250000  // Retry 5:  1250s = 20min 50s
};
static uintptr_t  f_vc_vsk_timer_id = API_TIMER_ID_INVALID;

#endif /*ENABLE_MQTT_CLIENT_SUPPORT */

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static VC_STATUS get_http_url(VC_VSK_HTTP_REQUEST_TYPE request_type, char *http_url, size_t url_len);
static HTTP_API_Slist_t *create_http_Header(VC_VSK_HTTP_REQUEST_TYPE type);
static char *add_http_payload(VC_VSK_HTTP_REQUEST_TYPE type, size_t *payload_len);
static void cleanup_request_info(VC_VSK_HTTP_RequestInfo *request_info);
static void cleanup_outh_tokens(void);
static size_t http_header_CB( void *ptr, size_t size, size_t nmemb, void *prv_data);
static size_t http_write_CB( char *buffer, size_t size, size_t nmemb, void *user_data);
static void http_async_notification_CB( HTTP_API_Handle_t *session_handle,
                                                        HTTP_API_ASYNC_Event_t event,
                                                        SYSTEM_STATUS status,
                                                        void *user_data );
static void post_http_response_to_VC_task(uintptr_t vc_event, VC_VSK_HTTP_RequestInfo *request_info);
static void handle_failure_http_response(VC_VSK_HTTP_RequestInfo *request_info);
static VC_STATUS parse_json_and_store_required_info(VC_VSK_HTTP_REQUEST_TYPE request_type, char *json_buffer);
static void vc_vsk_set_timer(ULONG delay);
static void vc_vsk_timer_expiry_callback(ULONG timer_id, TAG param);
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
static void HandleMqttNotificationCallback(const char *topic_name, size_t topic_len, RNC_MQTT_MSG *msg);
static VC_STATUS parse_json_and_extract_voice_action(char *json_buffer);
static VC_VSK_VOICE_ACTION parse_and_map_voice_action_source(const char *source_str);
static void map_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object);
static void map_volume_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object);
static void map_keystroke_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object);
static void post_key_to_core(ULONG hdi_key);
static void scan_empty_object(SYSTEMUTIL_JSON_Item json_root_object);
static void remove_empty_object(SYSTEMUTIL_JSON_Item json_root_object, SYSTEMUTIL_JSON_Item json_object, char *object_key);
static bool is_request_received_for_app_launch(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item json_object);
#endif /*ENABLE_MQTT_CLIENT_SUPPORT */

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
void VCVSKRegisterWithRNC(void)
{
    RNC_MQTT_EVO_SUBSCRIPTION_INFO mqtt_subscription = { 0 };

    VC_LOG_FN_ENTRY();

    /* Initialize the values to NULL */
    memset_s(&f_vc_vsk_session, sizeof(VC_VSK_SESSION), 0, sizeof(VC_VSK_SESSION));

    mqtt_subscription.topic_type = VC_VSK_TOPIC_TYPE_TO_BE_SUBSCRIBED;
    mqtt_subscription.topic_type_len = (uint16_t)(sizeof(VC_VSK_TOPIC_TYPE_TO_BE_SUBSCRIBED) - 1);
    mqtt_subscription.callback = HandleMqttNotificationCallback;

    RNC_MQTT_Evo_RegisterTopicSubscription(&mqtt_subscription);

    VC_LOG_FN_EXIT();
}

static void HandleMqttNotificationCallback(const char *topic_name, size_t topic_len, RNC_MQTT_MSG *msg)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    uintptr_t vc_event = VCTASK_EVENT_UNDEF;
    VCTASK_MESSAGE vc_message = { 0 };

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("HandleMqttNotification : Received MQTT message for Topic %s", topic_name));
    /*Adding printf for performance monitoring print in release build also, can be removed later*/
    VC_LOG_INFO1(("Performance::MQTTMessage %s", vc_getTime()));

    vc_event = VCTASK_EVENT_VSK_NOTIFICATION;
    do {
        vc_message.payload = VC_AllocStaticP((uint32_t)(msg->payload_len + 1));
        if (vc_message.payload == NULL)
        {
            VC_LOG_ERROR(("HandleMqttNotificationCallback Payload Allocation Failed"));
            break;
        }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memset_s(vc_message.payload, msg->payload_len + 1, 0, msg->payload_len + 1);
        memcpy_s((void*) vc_message.payload, (size_t) msg->payload_len, (const void *) msg->payload, (size_t) msg->payload_len);
#else
        memset(vc_message.payload, 0, msg->payload_len + 1);
        memcpy((void*) vc_message.payload, (const void *) msg->payload, (size_t) msg->payload_len);
#endif

        vc_status = VC_PostMsgToVCTask(vc_event, &vc_message);

        if (vc_status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
            VC_FreeStaticP(vc_message.payload);
        }
    } while (0);

    VC_LOG_FN_EXIT();

    return;
}

void VCVSKHandleMQTTNotification(void *payload)
{
    VC_STATUS       vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE  *vc_payload = NULL;

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("VC_Handle_MQTT_Notification : Received MQTT message"));
    vc_payload = (VCTASK_MESSAGE*) payload;
    vc_status = parse_json_and_extract_voice_action((char *)vc_payload->payload);
    vc_status = vc_status;
    VC_FreeStaticP(vc_payload->payload);

    VC_LOG_FN_EXIT();
}

static bool is_request_received_for_app_launch(VC_VSK_ALEXA_PAYLOAD *alexa_payload,
                                                              SYSTEMUTIL_JSON_Item json_object)
{
    SYSTEMUTIL_JSON_Item    payload_json_object = NULL;
    SYSTEMUTIL_JSON_Item    item_json_object = NULL;
    const char              *json_str = NULL;
    size_t                  json_str_len = 0;
    int                     str_ret_status = EOK;
    bool                    is_app_launch = false;

    if ((VC_VSK_VOICE_ACTION_LAUNCHER == alexa_payload->source) &&
        (ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_LAUNCH_TARGET_LEN,
        VC_VSK_JSON_LAUNCH_TARGET, &str_ret_status)) && (!str_ret_status)) &&
        (NULL != (payload_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, VC_VSK_JSON_PAYLOAD))) &&
        (NULL != (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(payload_json_object, VC_VSK_JSON_PAYLOAD_IDENTIFIER))))
    {
        json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
        json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
        VC_LOG_INFO1(("Got %s val[%d] : %s", VC_VSK_JSON_PAYLOAD_IDENTIFIER, json_str_len, json_str));

        /* Consider only for Youtube launch. Need to add client config later for supported Apps */
        if (ERR_IS_OK(strcmp_s(json_str, json_str_len, VC_VSK_JSON_PAYLOAD_LAUNCH_YOUTUBE,
                &str_ret_status)) && (!str_ret_status))
        {
            is_app_launch = true;
        }
    }
    return is_app_launch;
}

static VC_STATUS parse_json_and_extract_voice_action(char *json_buffer)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    size_t json_str_len = 0;
    const char *json_str = NULL;
    VC_VSK_ALEXA_PAYLOAD alexa_payload = { 0, 0, };
    int str_ret_status = EOK;

    VC_LOG_FN_ENTRY();
    do{
        VC_LOG_INFO1(("Get VWS Context"));
        if (VWS_STATUS_OK != VWS_ctxGet(&vc_sysutil_ctx))
        {
            VC_LOG_ERROR(("VWS_ctxGet failed  "));
            break;
        }
        VC_LOG_INFO1(("Payload from MQTT %s", json_buffer));
        VC_LOG_INFO1(("Perform2ndLevel::MQTTPayload %s - %s",vc_getTime(), json_buffer));

        if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)json_buffer, vc_sysutil_ctx)))
        {
            VC_LOG_ERROR(("SYSTEMUTIL_JSON_Parse failed. "));
            break;
        }
        if (NULL == (voice_action_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_VOICE_ACTION)))
        {
            VC_LOG_ERROR(("Voice action not found in json response"));
            break;
        }

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(voice_action_json_object, VC_VSK_JSON_SOURCE)))
        {
            VC_LOG_ERROR(("Source not found in json response"));
            break;
        }
        json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
        json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
        VC_LOG_INFO1(("Got %s val[%d] : %s", VC_VSK_JSON_SOURCE, json_str_len, json_str));
        alexa_payload.source = parse_and_map_voice_action_source(json_str);
        VC_LOG_INFO1(("parse_and_map_voice_action_source : %d", alexa_payload.source));

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(voice_action_json_object, VC_VSK_JSON_NAME)))
        {
            VC_LOG_ERROR(("Name not found in json response"));
            break;
        }
        alexa_payload.name = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
        alexa_payload.name_len = strnlen_s(alexa_payload.name, (size_t)(VC_VSK_MAX_STR_LEN - 1));
        VC_LOG_INFO1(("Got %s val[%d] : %s", VC_VSK_JSON_NAME, alexa_payload.name_len, alexa_payload.name));

        alexa_payload.result = VC_VSK_ACTION_RESULT_NONE;

        switch(alexa_payload.source)
        {
            case VC_VSK_VOICE_ACTION_POWER_CONTROLLER:
            case VC_VSK_VOICE_ACTION_PLAYBACK_CONTROLLER:
                map_action_to_hdi_key(&alexa_payload, voice_action_json_object);
                break;
            case VC_VSK_VOICE_ACTION_SPEAKER:
                map_volume_action_to_hdi_key(&alexa_payload, voice_action_json_object);
                break;
            case VC_VSK_VOICE_ACTION_KEYPAD_CONTROLLER:
                map_keystroke_action_to_hdi_key(&alexa_payload, voice_action_json_object);
                break;
            case VC_VSK_VOICE_ACTION_CHANNEL_CONTROLLER:
            case VC_VSK_VOICE_ACTION_LAUNCHER:
            case VC_VSK_VOICE_ACTION_REMOTE_VIDEO_PLAYER:
            case VC_VSK_VOICE_ACTION_SEEK_CONTROLLER:
                alexa_payload.result = VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT;
                break;
            default:
                break;
        }
    }while(0);

    VC_LOG_INFO1(("source [%d] result [%d] hdi_key [0x%x]", alexa_payload.source, alexa_payload.result, alexa_payload.hdi_key));
    switch(alexa_payload.result)
    {
        case VC_VSK_ACTION_RESULT_KEY_PRESS:
            post_key_to_core((ULONG)alexa_payload.hdi_key);
            break;
        case VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT:
            {
                scan_empty_object(voice_action_json_object);
                if (!(json_command_root_object = SYSTEMUTIL_JSON_Parse((const char *)VC_VSK_JSON_COMMAND, vc_sysutil_ctx)))
                {
                    VC_LOG_ERROR(("SYSTEMUTIL_JSON_Parse for COMMAND failed. "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_AddItem(json_command_root_object, VC_VSK_JSON_VOICE_ACTION, voice_action_json_object)))
                {
                    VC_LOG_ERROR(("Adding command in JSON failed"));
                    break;
                }
                if (NULL != (json_str = SYSTEMUTIL_JSON_PrintUnformatted(json_command_root_object, vc_sysutil_ctx)))
                {
                    VC_LOG_INFO1(("Final Json with command %s",json_str));
                }
                else
                {
                    VC_LOG_ERROR(("Creating command JSON failed"));
                    break;
                }
                VC_LOG_INFO1(("alexa_payload.name: %s", alexa_payload.name));
                /*****************************************************
                  Dismiss alert if active when standby/launchApp command is received
                ******************************************************/
                if (((VC_VSK_VOICE_ACTION_POWER_CONTROLLER == alexa_payload.source) &&
                    (ERR_IS_OK(strcmp_s(alexa_payload.name, (size_t)VC_VSK_JSON_POWER_OFF_LEN,
                    VC_VSK_JSON_POWER_OFF, &str_ret_status)) && (!str_ret_status))) ||
                    is_request_received_for_app_launch(&alexa_payload, voice_action_json_object))
                {
                    VC_LOG_INFO1(("Dismiss alert if active when standby/launchApp command is received"));
                    VC_DismissAlertIfActive();
                }
                VC_HandleAVSNotification(json_str);
                VC_FreeStaticP(&json_str);
                json_str = NULL;
            }
            break;
        case VC_VSK_ACTION_RESULT_NONE:
        default:
            {
                char notify_str[VC_VSK_MAX_STR_LEN + 1] = { 0 };

                do
                {
                    if (NULL == (voice_action_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_STATUS)))
                    {
                        VC_LOG_ERROR(("Status not found in json response"));
                        break;
                    }
                    json_str = SYSTEMUTIL_JSON_Item_GetString(voice_action_json_object);
                    json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
                    VC_LOG_INFO1(("Status val[%d] : %s", json_str_len, json_str));
                    if(ERR_IS_OK(strcmp_s(json_str, (size_t)(sizeof(MQTT_ERROR_STR_MQTT_CONNECT_SUCCESS) - 1), MQTT_ERROR_STR_MQTT_CONNECT_SUCCESS, &str_ret_status))
                        && (!str_ret_status))
                    {
                        snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"SUCCESS\"}}");
                        f_vc_vsk_session.vsk_mqtt_error = VC_MQTT_CONNECT_ERROR_NONE;
                        VC_SetState(VC_VSK_STR_MQTT_SUCCESS);
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)(sizeof(MQTT_ERROR_STR_MQTT_CONNECT_FAILURE) - 1), MQTT_ERROR_STR_MQTT_CONNECT_FAILURE, &str_ret_status))
                        && (!str_ret_status))
                    {
                        snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"FAILURE\"}}");
                        f_vc_vsk_session.vsk_mqtt_error = VC_MQTT_CONNECT_ERROR_FAILURE;
                        VC_SetState(VC_VSK_STR_MQTT_FAILURE);
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)(sizeof(MQTT_ERROR_STR_CERTIFICATE_DOWNLOAD_FAILED) - 1), MQTT_ERROR_STR_CERTIFICATE_DOWNLOAD_FAILED, &str_ret_status))
                        && (!str_ret_status))
                    {
                        snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"FAILURE\"}}");
                        f_vc_vsk_session.vsk_mqtt_error = VC_MQTT_CONNECT_ERROR_CERTIFICATE_DOWNLOAD;
                        VC_SetState(VC_VSK_STR_MQTT_FAILURE);
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)(sizeof(MQTT_ERROR_STR_CERTIFICATE_REVOKED) - 1), MQTT_ERROR_STR_CERTIFICATE_REVOKED, &str_ret_status))
                        && (!str_ret_status))
                    {
                        snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"CERT_REVOKED\"}}");
                        f_vc_vsk_session.vsk_mqtt_error = VC_MQTT_CONNECT_ERROR_CERTIFICATE_REVOKED;
                        VC_SetState(VC_VSK_STR_MQTT_CERT_REVOKED);
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)(sizeof(MQTT_ERROR_STR_CONNECT_RETRY_IN_PROGRESS) - 1), MQTT_ERROR_STR_CONNECT_RETRY_IN_PROGRESS, &str_ret_status))
                        && (!str_ret_status))
                    {
                        snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"RETRY_IN_PROGRESS\"}}");
                        f_vc_vsk_session.vsk_mqtt_error = VC_MQTT_CONNECT_ERROR_RETRY_IN_PROGRESS;
                        VC_SetState(VC_VSK_STR_MQTT_RETRY_IN_PROGRESS);
                    }
                    else
                    {
                        /* Unhandled notification, don't notify */
                        break;
                    }
                    VC_NotifytoIUXclients(notify_str);
                }while(0);
            }
            break;
    }

    if (json_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root_object);
        json_root_object = NULL;
    }
    if (json_command_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_command_root_object);
        json_command_root_object = NULL;
    }
    if(vc_sysutil_ctx != NULL)
    {
        VWS_ctxRelease();
    }

    VC_LOG_FN_EXIT();
    return vc_status;
}

static VC_VSK_VOICE_ACTION parse_and_map_voice_action_source(const char *source_str)
{
    VC_VSK_VOICE_ACTION voice_action_source = VC_VSK_VOICE_ACTION_NONE;
    int str_ret_status = EOK;

    VC_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_POWER_CONTROLLER_LEN, VC_VSK_JSON_POWER_CONTROLLER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_POWER_CONTROLLER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_SPEAKER_LEN, VC_VSK_JSON_SPEAKER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_SPEAKER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_KEYPAD_CONTROLLER_LEN, VC_VSK_JSON_KEYPAD_CONTROLLER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_KEYPAD_CONTROLLER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_PLAYBACK_CONTROLLER_LEN, VC_VSK_JSON_PLAYBACK_CONTROLLER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_PLAYBACK_CONTROLLER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_CHANNEL_CONTROLLER_LEN, VC_VSK_JSON_CHANNEL_CONTROLLER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_CHANNEL_CONTROLLER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_LAUNCHER_LEN, VC_VSK_JSON_LAUNCHER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_LAUNCHER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_REMOTE_VIDEO_PLAYER_LEN, VC_VSK_JSON_REMOTE_VIDEO_PLAYER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_REMOTE_VIDEO_PLAYER;
    }
    else if(ERR_IS_OK(strcmp_s(source_str, (size_t)VC_VSK_JSON_SEEK_CONTROLLER_LEN, VC_VSK_JSON_SEEK_CONTROLLER, &str_ret_status))
        && (!str_ret_status))
    {
        voice_action_source = VC_VSK_VOICE_ACTION_SEEK_CONTROLLER;
    }

    VC_LOG_FN_EXIT();
    return voice_action_source;
}

static void map_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object)
{
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    int str_ret_status = EOK;
    OPERATING_MODES stb_mode = 0;
#endif

    VC_LOG_FN_ENTRY();

    switch(alexa_payload->source)
    {
        case VC_VSK_VOICE_ACTION_POWER_CONTROLLER:
            /*
                TurnOn  STB Power mode
                True    Normal          Do Nothing
                True    Standby         Generate Key

                TurnOff  STB Power mode
                True    Normal          Generate Key
                True    Standby         Do Nothing

            */
            do
            {
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
                if (OK != ENGAPISystemGetSTBOpertingMode(&stb_mode))
                {
                    VC_LOG_ERROR(("ENGAPISystemGetSTBOpertingMode Failed "));
                    break;
                }
                VC_LOG_INFO1(("STB Operating Mode [%d]", stb_mode));
                if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_POWER_ON_LEN, VC_VSK_JSON_POWER_ON, &str_ret_status))
                    && (!str_ret_status))
                {
                    if(stb_mode == STANDBY_MODE)
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_STANDBY;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                }
                else if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_POWER_OFF_LEN, VC_VSK_JSON_POWER_OFF, &str_ret_status))
                    && (!str_ret_status))
                {
                    if(stb_mode == NORMAL_MODE)
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_STANDBY;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                }
#else
                /* Hand it over to active client */
                alexa_payload->result = VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT;
#endif
            }while(0);
            break;
        case VC_VSK_VOICE_ACTION_PLAYBACK_CONTROLLER:
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
            if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_FFWD_LEN, VC_VSK_JSON_ACTION_FFWD, &str_ret_status))
                && (!str_ret_status))
            {
                alexa_payload->hdi_key = HDI_EV_IR_KEY_FASTFORWARD;
                alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
            }
            else if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_RWD_LEN, VC_VSK_JSON_ACTION_RWD, &str_ret_status))
                && (!str_ret_status))
            {
                alexa_payload->hdi_key = HDI_EV_IR_KEY_REWIND;
                alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
            }
            else if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_PLAY_LEN, VC_VSK_JSON_ACTION_PLAY, &str_ret_status))
                && (!str_ret_status))
            {
                alexa_payload->hdi_key = HDI_EV_IR_KEY_PAUSE; /* HDI_EV_IR_KEY_PLAY BEIN has only one key to acheive this */
                alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
            }
            else if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_PAUSE_LEN, VC_VSK_JSON_ACTION_PAUSE, &str_ret_status))
                && (!str_ret_status))
            {
                alexa_payload->hdi_key = HDI_EV_IR_KEY_PAUSE; /* HDI_EV_IR_KEY_PLAY BEIN has only one key to acheive this */
                alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
            }

            /* This macro is not defined for beIN, incase mapping is required, this macro should be enabled.*/
            else if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_STOP_LEN, VC_VSK_JSON_ACTION_STOP, &str_ret_status))
                && (!str_ret_status))
            {
                alexa_payload->hdi_key = HDI_EV_IR_KEY_STOP; /* TODO: Is it there in the new remote? Old remote doesn't handle this */
                alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
            }
            else
#endif
            {
                /* Next/Previous/StartOver - Hand it over to active client*/
                alexa_payload->result = VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT;
            }
            break;
        default:
            break;
    }

    VC_LOG_FN_EXIT();
}

static void map_volume_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object)
{
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    int str_ret_status = EOK;
    SYSTEMUTIL_JSON_Item payload_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    bool payload_is_mute = NULL;
    BOOLEAN stb_is_mute = FALSE;
#endif

    VC_LOG_FN_ENTRY();

    switch(alexa_payload->source)
    {
        case VC_VSK_VOICE_ACTION_SPEAKER:
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
            if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_ACTION_SETMUTE_LEN, VC_VSK_JSON_ACTION_SETMUTE, &str_ret_status))
                && (!str_ret_status))
            {
                do
                {
                    /* Check the payload for what key is been pressed */
                    if (NULL == (payload_json_object = SYSTEMUTIL_JSON_Object_GetItem(directive_json_object, VC_VSK_JSON_PAYLOAD)))
                    {
                        VC_LOG_ERROR(("Payload not found in json response"));
                        break;
                    }
                    if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(payload_json_object, VC_VSK_JSON_MUTE)))
                    {
                        VC_LOG_ERROR(("Mute not found in json response"));
                        break;
                    }
                    payload_is_mute = SYSTEMUTIL_JSON_Item_GetBool(item_json_object);
                    VC_LOG_INFO1(("Got %s Payload [%d]", VC_VSK_JSON_MUTE, payload_is_mute));
                    if (OK == ENGAPISystemGetMuteState(&stb_is_mute))
                    {
                        /* Generate key only when
                            STB mute Alexa Payload  Result
                            True     True           Do Nothing
                            True     False          Generate Key
                            False    True           Generate Key
                            False    False          Do Nothing */
                        VC_LOG_INFO1(("Got %s STB[%d]", VC_VSK_JSON_MUTE, stb_is_mute));
                        if(stb_is_mute ^ payload_is_mute)
                        {
                            alexa_payload->hdi_key = HDI_EV_IR_KEY_MUTE;
                            alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                        }
                    }
                }while(0);
            }
            else
#endif
            {
                /* SetVolume/AdjustVolume - Hand it over to active client */
                alexa_payload->result = VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT;
            }
            break;
        default:
            break;
    }

    VC_LOG_FN_EXIT();
}

static void map_keystroke_action_to_hdi_key(VC_VSK_ALEXA_PAYLOAD *alexa_payload, SYSTEMUTIL_JSON_Item directive_json_object)
{
    int str_ret_status = EOK;
    SYSTEMUTIL_JSON_Item payload_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    size_t json_str_len = 0;
    const char *json_str = NULL;

    VC_LOG_FN_ENTRY();

    switch(alexa_payload->source)
    {
        case VC_VSK_VOICE_ACTION_KEYPAD_CONTROLLER:
            if(ERR_IS_OK(strcmp_s(alexa_payload->name, (size_t)VC_VSK_JSON_SENDKEYSTROKE_LEN, VC_VSK_JSON_SENDKEYSTROKE, &str_ret_status))
                && (!str_ret_status))
            {
                do
                {
                    /* Check the payload for what key is been pressed */
                    if (NULL == (payload_json_object = SYSTEMUTIL_JSON_Object_GetItem(directive_json_object, VC_VSK_JSON_PAYLOAD)))
                    {
                        VC_LOG_ERROR(("Payload not found in json response"));
                        break;
                    }
                    if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(payload_json_object, VC_VSK_JSON_KEYSTROKE)))
                    {
                        VC_LOG_ERROR(("Keystroke not found in json response"));
                        break;
                    }
                    json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                    json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
                    VC_LOG_INFO1(("Got %s val[%d] : %s", VC_VSK_JSON_KEYSTROKE, json_str_len, json_str));

#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
                    if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_SELECT_LEN, VC_VSK_JSON_KEYSTROKE_SELECT, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_SELECT;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_UP_LEN, VC_VSK_JSON_KEYSTROKE_UP, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_UP;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_DOWN_LEN, VC_VSK_JSON_KEYSTROKE_DOWN, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_DOWN;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_LEFT_LEN, VC_VSK_JSON_KEYSTROKE_LEFT, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_LEFT;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_RIGHT_LEN, VC_VSK_JSON_KEYSTROKE_RIGHT, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_RIGHT;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else if(ERR_IS_OK(strcmp_s(json_str, (size_t)VC_VSK_JSON_KEYSTROKE_BACK_LEN, VC_VSK_JSON_KEYSTROKE_BACK, &str_ret_status))
                    && (!str_ret_status))
                    {
                        alexa_payload->hdi_key = HDI_EV_IR_KEY_CANCEL;
                        alexa_payload->result = VC_VSK_ACTION_RESULT_KEY_PRESS;
                    }
                    else
#endif
                    {
                        /* "INFO", "MORE","PAGE_UP", "PAGE_DOWN", "PAGE_LEFT", "PAGE_RIGHT" */
                        alexa_payload->result = VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT;
                    }
                }while(0);
            }
            break;
        default:
            break;
    }

    VC_LOG_FN_EXIT();
}

static void post_key_to_core(ULONG hdi_key)
{
    OS_STATUS os_status;
    PL_KEY_HCI payload;

    VC_LOG_FN_ENTRY();

    payload.key_state = KEY_DOWN;
    payload.key_event = hdi_key;

    os_status = OSQPostToCore(HDI_EV_KEY_HCI, (void *)&payload, (USHORT)sizeof(PL_KEY_HCI));

    payload.key_state = KEY_UP;
    payload.key_event = hdi_key;

    os_status = OSQPostToCore(HDI_EV_KEY_HCI, (void *)&payload, (USHORT)sizeof(PL_KEY_HCI));
    VC_LOG_INFO1(("OSQPostToCore os_status 0x%x", os_status));

    VC_LOG_FN_EXIT();
}

static void remove_empty_object(SYSTEMUTIL_JSON_Item json_root_object, SYSTEMUTIL_JSON_Item json_object, char *object_key)
{
    uint32_t object_size = 0;

    VC_LOG_FN_ENTRY();

    object_size = SYSTEMUTIL_JSON_Array_GetSize(json_object);
    VC_LOG_INFO1(("Check Object size %d", object_size));
    if(object_size == 0)
    {
        VC_LOG_INFO1(("Removing Object Key %s", object_key));
        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Object_RemoveItem(json_root_object, object_key)))
        {
            VC_LOG_ERROR(("Remove command in JSON failed"));
        }
        else
        {
            VC_LOG_INFO1(("Object Key %s removed !!", object_key));
        }
    }
    VC_LOG_FN_EXIT();
}


static void scan_empty_object(SYSTEMUTIL_JSON_Item json_root_object)
{
    SYSTEMUTIL_JSON_Item payload_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    SYSTEMUTIL_JSON_Item level3_json_object = NULL;
    SYSTEMUTIL_JSON_Item entity_json_object = NULL;
    SYSTEMUTIL_JSON_Item_Type item_type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
    uint32_t object_size = 0;
    size_t level1_counter = 0;
    size_t level2_counter = 0;
    size_t level3_counter = 0;
    size_t array_loop = 0;

    VC_LOG_FN_ENTRY();

    do
    {
        if (NULL == (payload_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, f_vc_vsk_empty_object_name_level1[level1_counter])))
        {
            VC_LOG_ERROR(("%s not found in json response (Level1)", f_vc_vsk_empty_object_name_level1[level1_counter]));
            break;
        }

        item_type = SYSTEMUTIL_JSON_Item_GetType(payload_json_object);
        VC_LOG_INFO1(("SYSTEMUTIL_JSON_Item_GetType %d", item_type));
        object_size = SYSTEMUTIL_JSON_Array_GetSize(payload_json_object);
        VC_LOG_INFO1(("SYSTEMUTIL_JSON_Array_GetSize %d", object_size));

        switch(item_type)
        {
            case SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT:
                VC_LOG_INFO1(("This is Object type Check this"));
                if(object_size == 0)
                {
                    /* It means there are no elements in this payload object, remove it */
                    remove_empty_object(json_root_object, payload_json_object, f_vc_vsk_empty_object_name_level1[level1_counter]);
                }
                else
                {
                    for(level2_counter = 0; level2_counter < (sizeof(f_vc_vsk_empty_object_name_level2)/sizeof(char *)); level2_counter++)
                    {
                        if (NULL != (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(payload_json_object, f_vc_vsk_empty_object_name_level2[level2_counter])))
                        {
                            VC_LOG_ERROR(("%s found in json response (Level2)", f_vc_vsk_empty_object_name_level2[level2_counter]));
                            remove_empty_object(payload_json_object, item_json_object, f_vc_vsk_empty_object_name_level2[level2_counter]);
                            /* Scan if there is level3 empty objects too */
                            item_type = SYSTEMUTIL_JSON_Item_GetType(item_json_object);
                            VC_LOG_INFO1(("SYSTEMUTIL_JSON_Item_GetType(level3) %d", item_type));
                            switch(item_type)
                            {
                                case SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT:
                                    for(level3_counter = 0; level3_counter < (sizeof(f_vc_vsk_empty_object_name_level3)/sizeof(char *)); level3_counter++)
                                    {
                                        if (NULL != (level3_json_object = SYSTEMUTIL_JSON_Object_GetItem(item_json_object, f_vc_vsk_empty_object_name_level3[level3_counter])))
                                        {
                                            VC_LOG_ERROR(("%s found in json response (Level3)", f_vc_vsk_empty_object_name_level3[level3_counter]));
                                            remove_empty_object(item_json_object, level3_json_object, f_vc_vsk_empty_object_name_level3[level3_counter]);
                                        }
                                    }
                                    break;
                                case SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY:
                                    object_size = SYSTEMUTIL_JSON_Array_GetSize(item_json_object);
                                    VC_LOG_INFO1(("SYSTEMUTIL_JSON_Array_GetSize (Level3) %d", object_size));
                                    while(array_loop < object_size)
                                    {
                                        if (NULL != (level3_json_object = SYSTEMUTIL_JSON_Array_GetItem(item_json_object, (uint32_t)array_loop)))
                                        {
                                            for(level3_counter = 0; level3_counter < (sizeof(f_vc_vsk_empty_object_name_level3)/sizeof(char *)); level3_counter++)
                                            {
                                                if (NULL != (entity_json_object = SYSTEMUTIL_JSON_Object_GetItem(level3_json_object, f_vc_vsk_empty_object_name_level3[level3_counter])))
                                                {
                                                    VC_LOG_ERROR(("%s found in json response (Level3)", f_vc_vsk_empty_object_name_level3[level3_counter]));
                                                    remove_empty_object(level3_json_object, entity_json_object, f_vc_vsk_empty_object_name_level3[level3_counter]);
                                                }
                                            }
                                        }
                                        array_loop++;
                                    }
                                    break;
                                default:
                                    break;
                            }
                        }
                    }
                }
                break;
            default:
                VC_LOG_INFO1(("Ignore this SYSTEMUTIL_JSON_Item_GetType %d", item_type));
                break;
        }
        level1_counter++;
    }while(level1_counter < (sizeof(f_vc_vsk_empty_object_name_level1)/sizeof(char *)));

    VC_LOG_FN_EXIT();
}

#endif /*ENABLE_MQTT_CLIENT_SUPPORT */

static VC_STATUS get_http_url(VC_VSK_HTTP_REQUEST_TYPE request_type, char *http_url, size_t url_len)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();

    switch(request_type)
    {
        case VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN:
            snprintf((char*)http_url, (size_t)url_len, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);

            vc_status = VC_STATUS_SUCCESS;
            break;
        case VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL:
            snprintf((char*)http_url, (size_t)url_len, "%s:%u/%s"
                        , VC_VSK_HTTP_LOCALHOST
                        , VC_VSK_HTTP_LOCALHOST_PORT
                        , VC_VSK_ENDPOINT_OAUTH_ENABLESKILL);
            vc_status = VC_STATUS_SUCCESS;
            break;
        case VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL:
            snprintf((char*)http_url, (size_t)url_len, "%s:%u/%s"
                        , VC_VSK_HTTP_LOCALHOST
                        , VC_VSK_HTTP_LOCALHOST_PORT
                        , VC_VSK_ENDPOINT_OAUTH_DISABLESKILL);
            vc_status = VC_STATUS_SUCCESS;
            break;
        default:
            VC_LOG_ERROR(("Unhandled Request type %d", request_type));
            break;
    }
    if(http_url != NULL)
    {
        VC_LOG_INFO1(("URL with endpoint [%s]", http_url));
    }

    VC_LOG_FN_EXIT();

    return vc_status;
}

static HTTP_API_Slist_t *create_http_Header(VC_VSK_HTTP_REQUEST_TYPE type)
{
    size_t count = 0U;
    size_t no_of_headers = 0U;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Slist_t *header_list_tmp = NULL;
    char* headers_HTTP[VC_VSK_MAX_NO_OF_HEADER] = { 0, };

    VC_LOG_FN_ENTRY();

    switch(type)
    {
        case VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN:
            headers_HTTP[0] = VC_VSK_HTTP_HDR_CONT_TYPE_URLENCODED;
            headers_HTTP[1] = VC_VSK_HTTP_HDR_CACHE_CONTROL;
            headers_HTTP[2] = VC_VSK_HTTP_HDR_ACCEPT_JSON;
            no_of_headers = 3;
            break;
        case VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL:
        case VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL:
            headers_HTTP[0] = VC_VSK_HTTP_HDR_CONT_TYPE_JSON;
            headers_HTTP[1] = VC_VSK_HTTP_HDR_EXPECT;
            headers_HTTP[2] = VC_VSK_HTTP_HDR_ACCEPT_JSON;
            no_of_headers = 3;
            break;
        default:
            VC_LOG_ERROR(("Invalid Type %d", type));
            break;
    }
    if(no_of_headers > 0)
    {
        for(;count < no_of_headers;count++)
        {
            header_list_tmp = header_list;
            VC_LOG_INFO1(("HTTP_API_SlistAppend CHECK for header : %s",headers_HTTP[count]));
            if(!(header_list = HTTP_API_SlistAppend(header_list, headers_HTTP[count])))
            {
                HTTP_API_SlistFreeAll(header_list_tmp);
                header_list_tmp = NULL;
                VC_LOG_ERROR(("HTTP_API_SlistAppend failed for header : %s",headers_HTTP[count]));
                break;
            }
        }

    }
    VC_LOG_FN_EXIT();

    return header_list;
}

static char *add_http_payload(VC_VSK_HTTP_REQUEST_TYPE type, size_t *payload_len)
{
    char raw_payload[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    char *payload = NULL;
    size_t payload_str_len = 0;

    VC_LOG_FN_ENTRY();

    switch(type)
    {
        case VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN:
            payload_str_len = 0;
            payload = NULL;
            break;
        case VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL:
            snprintf((char*)raw_payload, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "{\n\"%s\":\"%s\",\n\"%s\":\"%s\",\n\"%s\":\"%s\",\n\"%s\":\"%s\"\n}",
                        VC_VSK_HTTP_PAYLOAD_AUTH_CODE,
                        f_vc_vsk_session.access_token,
                        VC_VSK_HTTP_PAYLOAD_REDIRECT_URI,
                        f_vc_vsk_session.redirect_uri,
                        VC_VSK_HTTP_PAYLOAD_GRANT_VAL_ACCESS_TOKEN,
                        f_vc_vsk_session.sdk_auth_token,
                        VC_VSK_HTTP_PAYLOAD_VERIFICATION_CODE,
                        f_vc_vsk_session.verification_code);

            payload_str_len = strnlen_s(raw_payload, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
            payload = (char *)VC_AllocStaticP((uint32_t)(payload_str_len + 1));
            if(payload == NULL)
            {
                VC_LOG_ERROR(("VC_AllocStaticP Failed for payload"));
                break;
            }

            memset_s(payload, payload_str_len + 1, 0, payload_str_len + 1);
            strncpy_s(payload, (payload_str_len + 1), raw_payload, payload_str_len);
            VC_LOG_INFO1(("HTTP payload %s", payload));
            break;
        case VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL:
            snprintf((char*)raw_payload, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "{\n\"%s\":\"%s\"\n}",
                        VC_VSK_HTTP_PAYLOAD_GRANT_VAL_ACCESS_TOKEN,
                        f_vc_vsk_session.sdk_auth_token);

            payload_str_len = strnlen_s(raw_payload, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
            payload = (char *)VC_AllocStaticP((uint32_t)(payload_str_len + 1));
            if(payload == NULL)
            {
                VC_LOG_ERROR(("VC_AllocStaticP Failed for payload"));
                break;
            }

            memset_s(payload, payload_str_len + 1, 0, payload_str_len + 1);
            strncpy_s(payload, (payload_str_len + 1), raw_payload, payload_str_len);
            VC_LOG_INFO1(("HTTP payload %s", payload));
            break;
        default:
            VC_LOG_ERROR(("INVALID Type %d", type));
            break;
    }

    *payload_len = payload_str_len;
    VC_LOG_FN_EXIT();

    return payload;
}

static void cleanup_request_info(VC_VSK_HTTP_RequestInfo *request_info)
{
    VC_LOG_FN_ENTRY();

    if(request_info->url != NULL)
    {
        VC_LOG_ERROR(("URL Freed"));
        VC_FreeStaticP(request_info->url);
        request_info->url = NULL;
    }
    if(request_info->header_list != NULL)
    {
        VC_LOG_ERROR(("HeaderList Freed"));
        HTTP_API_SlistFreeAll(request_info->header_list);
        request_info->header_list = NULL;
    }
    if(request_info->payload != NULL)
    {
        VC_LOG_ERROR(("Payload Freed"));
        VC_FreeStaticP(request_info->payload);
        request_info->payload = NULL;
    }

    if(request_info != NULL)
    {
        VC_LOG_ERROR(("request_info Freed "));
        VC_FreeStaticP(request_info);
        request_info = NULL;
    }
    VC_LOG_FN_EXIT();
}

static void cleanup_outh_tokens(void)
{
    VC_LOG_FN_ENTRY();

    if(f_vc_vsk_session.refresh_token != NULL)
    {
        VC_LOG_ERROR(("refresh_token Freed"));
        VC_FreeStaticP(f_vc_vsk_session.refresh_token);
        f_vc_vsk_session.refresh_token = NULL;
    }
    if(f_vc_vsk_session.access_token != NULL)
    {
        VC_LOG_ERROR(("access_token Freed"));
        VC_FreeStaticP(f_vc_vsk_session.access_token);
        f_vc_vsk_session.access_token = NULL;
    }
    if(f_vc_vsk_session.redirect_uri != NULL)
    {
        VC_LOG_ERROR(("redirect_uri Freed"));
        VC_FreeStaticP(f_vc_vsk_session.redirect_uri);
        f_vc_vsk_session.redirect_uri = NULL;
    }
    if(f_vc_vsk_session.sdk_auth_token != NULL)
    {
        VC_LOG_ERROR(("sdk_auth_token Freed"));
    }
    if(f_vc_vsk_session.verification_code != NULL)
    {
        VC_LOG_ERROR(("verification_code Freed"));
        VC_FreeStaticP(f_vc_vsk_session.verification_code);
        f_vc_vsk_session.verification_code = NULL;
    }

    VC_LOG_FN_EXIT();
}


static VC_STATUS VC_Do_HTTP_Request(         VC_VSK_HTTP_REQUEST_TYPE request_type)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    size_t url_len = 0;
    size_t payload_str_len = 0U;
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    VC_VSK_HTTP_RequestInfo *request_info = NULL;
    HTTP_API_Handle_t *http_session_handle;
    static HTTP_OPTION_VALUES http_header_val[] = {
                  {HTTP_API_OPT_HTTPHEADER, (void*)NULL},
                  {HTTP_API_OPT_POSTFIELDS, (void*)NULL},
                  {HTTP_API_OPT_POSTFIELDSIZE, (void*)0}
                  };

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("VC_Do_HTTP_Request"));

    do{
        if (OK != HTTPCLIENT_API_Initialise())
        {
            VC_LOG_ERROR(("HTTP initialisation failed"));
            break;
        }

        vc_status = get_http_url(request_type, url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
        if(vc_status != VC_STATUS_SUCCESS)
        {
            VC_LOG_ERROR(("get_http_url Failed"));
            break;
        }

        request_info = (VC_VSK_HTTP_RequestInfo *)VC_AllocStaticP((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
        if(request_info == NULL)
        {
            VC_LOG_ERROR(("Mem allocation Failed for request_info"));
            vc_status = VC_STATUS_FAILED;
            break;
        }
        memset_s(request_info, sizeof(VC_VSK_HTTP_RequestInfo), 0, sizeof(VC_VSK_HTTP_RequestInfo));

        url_len = strnlen_s(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
        request_info->url = (char *)VC_AllocStaticP((uint32_t)url_len + 1);
        if(request_info->url == NULL)
        {
            VC_LOG_ERROR(("Mem allocation Failed for url"));
            VC_FreeStaticP(request_info);
            request_info = NULL;
            vc_status = VC_STATUS_FAILED;
            break;
        }
        memset_s(request_info->url, (url_len + 1), 0, (url_len + 1));
        strncpy_s(request_info->url, (url_len + 1), url, url_len);
        request_info->type = request_type;

        request_info->header_list = create_http_Header(request_info->type);
        if(request_info->header_list == NULL)
        {
            VC_LOG_ERROR(("Mem allocation Failed for header list"));
            cleanup_request_info(request_info);
            break;
        }

        http_header_val[0].option_value = request_info->header_list;
        request_info->payload = add_http_payload(request_info->type, &payload_str_len);
        if(payload_str_len > 0)
        {
            if(request_info->payload == NULL)
            {
                VC_LOG_ERROR(("Mem allocation Failed for payload"));
                cleanup_request_info(request_info);
                vc_status = VC_STATUS_FAILED;
                break;
            }
            VC_LOG_INFO1(("payload Len:%d  Payload: %s", payload_str_len, request_info->payload));
        }
        else
        {
            VC_LOG_INFO1(("No Payload payload Len:%d", payload_str_len));
        }
        VC_LOG_INFO1(("URL: %s", url));
        http_header_val[1].option_value = request_info->payload;
        http_header_val[2].option_value = (void *)payload_str_len;

        if (OK != HTTPCLIENT_API_SendAsyncRequest((UBYTE *)url,
                                                http_async_notification_CB,
                                                http_write_CB,
                                                http_header_CB,
                                                HTTP_REQUEST_METHOD_POST,
                                                (ULONG)request_info,
                                                http_header_val,
                                                (const USHORT) (sizeof(http_header_val)/sizeof(HTTP_OPTION_VALUES)),
                                                &http_session_handle))
        {
            VC_LOG_ERROR(("Sending http request failed for %s ", url));
            cleanup_request_info(request_info);
            vc_status = VC_STATUS_FAILED;
            break;
        }
        vc_status = VC_STATUS_SUCCESS;
      }while(0);

    return vc_status;
}

static void http_async_notification_CB( HTTP_API_Handle_t *session_handle,
                                                        HTTP_API_ASYNC_Event_t event,
                                                        SYSTEM_STATUS status,
                                                        void *user_data )
{
    static VC_VSK_HTTP_RequestInfo *request_info = NULL;
    ULONG http_code = 0U;

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("http_async_notification_CB is called event [%d] status[%x]", event, status));

    request_info = (VC_VSK_HTTP_RequestInfo *)user_data;

    if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        VC_LOG_ERROR(("http_async_notification_CB : request failed"));
        handle_failure_http_response(request_info);
    }
    else if (!SYSTEM_STATUS_IS_OK(status = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        VC_LOG_ERROR(("http_async_notification_CB : HTTP_API_GetInfo failed"));
        handle_failure_http_response(request_info);
    }
    else if (http_code != HTTP_STATUS_CODE_200)
    {
        VC_LOG_INFO1(("http_async_notification_CB : request failed "));
        handle_failure_http_response(request_info);
    }
    else
    {
        /* Context switch and handling of the response */
        VC_LOG_INFO1(("Context switch and handling of the response"));
        if(request_info)
        {
            VC_LOG_INFO1(("http_async_notification_CB  Type [%d] URL[%s]", request_info->type, request_info->url));
            post_http_response_to_VC_task((uintptr_t)VCTASK_EVENT_VSK_ENABLE_HTTP_RESPONSE, request_info);
        }
    }
    VC_LOG_INFO1(("http_async_notification_CB http_code [%d]", http_code));

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
    }
    VC_LOG_FN_EXIT();
    return;
}


static size_t http_write_CB( char *buffer, size_t size, size_t nmemb, void *user_data)
{
    VC_VSK_HTTP_RequestInfo *request_info = NULL;
    size_t length = size * nmemb;

    VC_LOG_FN_ENTRY();

    request_info = (VC_VSK_HTTP_RequestInfo *)user_data;

    VC_LOG_INFO1(("http_write_CB Length = %d", length));
   {
    if (NULL != request_info)
    {
        VC_LOG_INFO1(("http_write_CB  Type [%d] URL[%s]", request_info->type, request_info->url));
        if ((length > 0U) && (buffer != NULL))
        {
            VC_LOG_INFO1(("http_write_CB JSON -> %s", buffer));
            if(request_info->http_response_buffer)
            {
                /* TODO: If the buffer is split into multiple payloads */
            }
            else
            {
                request_info->http_response_buffer = (char *)VC_AllocStaticP((uint32_t)length + 1);
                if(request_info->http_response_buffer != NULL)
                {
                    memset_s((void*) request_info->http_response_buffer, (size_t)(length + 1), 0, (size_t)(length + 1));
                    strncpy_s(request_info->http_response_buffer, (length + 1), buffer, length);
                }
                else
                {
                    VC_LOG_ERROR(("Malloc failed for HTTP response"));
                }
            }
        }
    }

    return length;
}

    VC_LOG_FN_EXIT();
    return length;
}

static size_t http_header_CB( void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void handle_failure_http_response(VC_VSK_HTTP_RequestInfo *request_info)
{
    ULONG delay = 0;
    char notify_str[VC_VSK_MAX_STR_LEN + 1] = { 0 };

    VC_LOG_FN_ENTRY();

    do
    {
        VC_LOG_INFO1(("In handle_failure_http_response "));

        if(request_info == NULL)
        {
            VC_LOG_ERROR(("request_info is NULL"));
            break;
        }

        VC_LOG_INFO1(("VC_Handle_HTTP_Response Type [%d] URL[%s]", request_info->type, request_info->url));
        VC_LOG_INFO1(("VC_Handle_HTTP_Response Response [%s]", request_info->http_response_buffer));

        if(request_info->http_response_buffer)
        {
            VC_LOG_INFO1(("Response Freed %s", request_info->http_response_buffer));
            VC_FreeStaticP(request_info->http_response_buffer);
            request_info->http_response_buffer = NULL;
        }
        cleanup_request_info(request_info);

        VC_LOG_INFO1(("f_vc_vsk_session.vsk_state %d", f_vc_vsk_session.vsk_state));
        switch(f_vc_vsk_session.vsk_state)
        {
            case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS:
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED;
                break;
            case VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS:
                /* TODO: Retry after few seconds or minutes?? */
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED;
                break;
            case VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS:
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED;
                break;
            default:
                VC_LOG_ERROR(("UNHANDLED STATE PLZ Check %d", f_vc_vsk_session.vsk_state));
                break;
        }

    }while(0);

    if(f_vc_vsk_session.vsk_state == VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED)
    {
        /* TODO: Do we need to retry to disabling skill?? If Yes we need to implement it here */
    }
    else
    {
        /* Start a timer */
        if(f_vc_vsk_session.no_of_attempts < sizeof(f_vc_vsk_exponential_retry_array)/sizeof(uint32_t))
        {
            if(f_vc_vsk_session.no_of_attempts == MQTT_NOTIFY_RETRY_IN_PROGRESS_ON_ATTEMPT)
            {
                snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"VIDEOSKILLSTATUS\",\"params\":{\"status\":\"RETRY_IN_PROGRESS\"}}");
                VC_SetState(VC_VSK_STR_MQTT_RETRY_IN_PROGRESS);
                VC_NotifytoIUXclients(notify_str);
            }
            delay = (ULONG) (rand() % VC_VSK_NO_OF_OFFSET);
            delay += (ULONG)f_vc_vsk_exponential_retry_array[f_vc_vsk_session.no_of_attempts];
            vc_vsk_set_timer(delay);
        }
        else
        {
            VC_LOG_ERROR(("All retry attempts exhausted."));
            snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"VIDEOSKILLSTATUS\",\"params\":{\"status\":\"FAILED\"}}");
            VC_SetState(VC_VSK_STR_VIDEOSKILL_ENABLE_FAILED);
            VC_NotifytoIUXclients(notify_str);
            VCVSKTerm();
        }
    }

    VC_LOG_FN_EXIT();
    return;
}

static void vc_vsk_set_timer(ULONG delay)
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("vc_vsk_set_timer for %d, Attempt %d",delay, f_vc_vsk_session.no_of_attempts));
    if (API_TIMER_ID_INVALID != f_vc_vsk_timer_id)
    {
        (void)APIClearTimerCallback((ULONG)f_vc_vsk_timer_id);
        f_vc_vsk_timer_id = API_TIMER_ID_INVALID;
    }

    (void)APISetTimerCallback((ULONG)delay, NULL, vc_vsk_timer_expiry_callback, (ULONG *)&f_vc_vsk_timer_id);

    VC_LOG_FN_EXIT();
    return;
}

static void vc_vsk_timer_expiry_callback(ULONG timer_id, TAG param)
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("vc_vsk_timer_expiry_callback"));

    post_http_response_to_VC_task((uintptr_t)VCTASK_EVENT_VSK_ENABLE_HANDLE_TIMER, NULL);

    VC_LOG_FN_EXIT();
    return;
}


static void post_http_response_to_VC_task(uintptr_t vc_event, VC_VSK_HTTP_RequestInfo *request_info)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE vc_message = { 0 };

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("post_http_response_to_VC_task"));
    vc_message.topic_name = NULL;
    vc_message.payload = (uint32_t *)request_info;

    vc_status = VC_PostMsgToVCTask(vc_event, &vc_message);
    if (vc_status != VC_STATUS_SUCCESS)
    {
        VC_LOG_ERROR(("VC_PostMsgToVCTask Failed : 0x%x", vc_status));
    }

    VC_LOG_FN_EXIT();
    return;
}

static VC_STATUS parse_json_and_store_required_info(VC_VSK_HTTP_REQUEST_TYPE request_type, char *json_buffer)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    size_t json_str_len = 0;
    const char *json_str = NULL;

    VC_LOG_FN_ENTRY();
    do{
        VC_LOG_INFO1(("Get VWS Context"));
        if (VWS_STATUS_OK != VWS_ctxGet(&vc_sysutil_ctx))
        {
            VC_LOG_ERROR(("VWS_ctxGet failed  "));
            break;
        }
        VC_LOG_INFO1(("Parse JSON %s", json_buffer));
        if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)json_buffer, vc_sysutil_ctx)))
        {
            VC_LOG_ERROR(("SYSTEMUTIL_JSON_Parse failed. "));
            break;
        }
        switch(request_type)
        {
            case VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN:
                /* Token type - Not a Mandatory field */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_TOKEN_TYPE)))
                {
                    VC_LOG_ERROR(("Token type not found in json response"));
                }
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                VC_LOG_INFO1(("Json %s - %s", VC_VSK_JSON_TOKEN_TYPE, json_str));

                /* Access Token -  Mandatory field */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_ACCESS_TOKEN)))
                {
                    VC_LOG_ERROR(("Access token not found in json response"));
                    break;
                }
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN - 1));
                f_vc_vsk_session.access_token = (char *)VC_AllocStaticP((uint32_t)json_str_len + 1);
                if(f_vc_vsk_session.access_token == NULL)
                {
                    VC_LOG_ERROR(("Mem allocation Failed for access_token"));
                    break;
                }
                memset_s((void*) f_vc_vsk_session.access_token, (size_t)(json_str_len + 1), 0, (size_t)(json_str_len + 1));
                strncpy_s(f_vc_vsk_session.access_token, (json_str_len + 1), json_str, json_str_len);
                VC_LOG_INFO1(("access_token Len[%d] %s", json_str_len, f_vc_vsk_session.access_token));

                /* Redirect URI - Mandatory field */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_REDIRECT_URI)))
                {
                    VC_LOG_ERROR(("Redirect URI not found in json response"));
                    break;
                }
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
                f_vc_vsk_session.redirect_uri = (char *)VC_AllocStaticP((uint32_t)json_str_len + 1);
                if(f_vc_vsk_session.redirect_uri == NULL)
                {
                    VC_LOG_ERROR(("Mem allocation Failed for redirect_uri"));
                    break;
                }
                memset_s((void*) f_vc_vsk_session.redirect_uri, (size_t)(json_str_len + 1), 0, (size_t)(json_str_len + 1));
                strncpy_s(f_vc_vsk_session.redirect_uri, json_str_len + 1, json_str, json_str_len);
                VC_LOG_INFO1(("redirect_uri Len[%d] %s", json_str_len, f_vc_vsk_session.redirect_uri));

                /* VC_VSK_JSON_SCOPE - Not a Mandatory field */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_SCOPE)))
                {
                    VC_LOG_ERROR(("Scope not found in json response"));
                }
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                VC_LOG_INFO1(("Json %s - %s", VC_VSK_JSON_SCOPE, json_str));

                /* Verification code - Mandatory field */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, VC_VSK_JSON_VERIFICATION_CODE)))
                {
                    VC_LOG_ERROR(("Verification code not found in json response"));
                    break;
                }
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t)(VC_VSK_MAX_STR_LEN - 1));
                f_vc_vsk_session.verification_code = (char *)VC_AllocStaticP((uint32_t)json_str_len + 1);
                if(f_vc_vsk_session.verification_code == NULL)
                {
                    VC_LOG_ERROR(("Mem allocation Failed for verification_code"));
                    break;
                }
                memset_s((void*) f_vc_vsk_session.verification_code, (size_t)(json_str_len + 1), 0, (size_t)(json_str_len + 1));
                strncpy_s(f_vc_vsk_session.verification_code, json_str_len + 1, json_str, json_str_len);
                VC_LOG_INFO1(("verification_code Len[%d] %s", json_str_len, f_vc_vsk_session.verification_code));
                vc_status = VC_STATUS_SUCCESS;
                break;
            default:
                VC_LOG_ERROR(("Unhandled Request type %d", request_type));
                break;
        }
    }while(0);

    if (json_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root_object);
        json_root_object = NULL;
    }
    if(vc_sysutil_ctx != NULL)
    {
        VWS_ctxRelease();
    }

    VC_LOG_FN_EXIT();
    return vc_status;

}

void VCVSKHandleTimerCallback(void *payload)
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("In VCVSKHandleTimerCallback attempt: %d", f_vc_vsk_session.no_of_attempts));

    if(f_vc_vsk_session.no_of_attempts < sizeof(f_vc_vsk_exponential_retry_array)/sizeof(uint32_t))
    {
        VCVSKEnableSkill();
        f_vc_vsk_session.no_of_attempts++;
    }

    VC_LOG_FN_EXIT();
    return;
}


void VCVSKHandleHTTPResponse(void *payload)
{
    VC_STATUS               vc_status = VC_STATUS_FAILED;
    VCTASK_MESSAGE          *vc_payload;
    VC_VSK_HTTP_RequestInfo *request_info;

    VC_LOG_FN_ENTRY();

    do
    {
        VC_LOG_INFO1(("In VCVSKHandleHTTPResponse "));

        vc_payload = (VCTASK_MESSAGE*) payload;
        if(vc_payload == NULL)
        {
            VC_LOG_ERROR(("vc_payload is NULL"));
            break;
        }

        request_info = (VC_VSK_HTTP_RequestInfo *)vc_payload->payload;
        if(request_info == NULL)
        {
            VC_LOG_ERROR(("request_info is NULL"));
            break;
        }

        VC_LOG_INFO1(("VCVSKHandleHTTPResponse Type [%d] URL[%s]", request_info->type, request_info->url));
        VC_LOG_INFO1(("VCVSKHandleHTTPResponse Response [%s]", request_info->http_response_buffer));

        VC_LOG_INFO1(("f_vc_vsk_session.vsk_state %d", f_vc_vsk_session.vsk_state));
        switch(f_vc_vsk_session.vsk_state)
        {
            case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS:
                vc_status = parse_json_and_store_required_info(request_info->type, request_info->http_response_buffer);
                if(vc_status != VC_STATUS_SUCCESS)
                {
                    VC_LOG_INFO1(("parse_json_and_store_required_info Failed"));
                    f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED;
                    cleanup_outh_tokens();
                    break;
                }
                /* Go to next state */
                vc_status = VC_Do_HTTP_Request(VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL);
                if(vc_status == VC_STATUS_SUCCESS)
                {
                    f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS;
                }
                else
                {
                    f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED;
                }
                break;
            case VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS:
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS;
                char notify_str[VC_VSK_MAX_STR_LEN + 1] = { 0 };
                snprintf(notify_str, (size_t)VC_VSK_MAX_STR_LEN, "%s", "{\"command\":\"VIDEOSKILLSTATUS\",\"params\":{\"status\":\"SUCCESS\"}}");
                VC_SetState(VC_VSK_STR_VIDEOSKILL_ENABLED);
                VC_NotifytoIUXclients(notify_str);
                f_vc_vsk_session.no_of_attempts = 0; /* Reset the attempt */
                cleanup_outh_tokens(); /* Clear the buffer as Job is done here */
                break;
            case VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS:
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_NONE;
                cleanup_outh_tokens(); /* Clear the buffer as Job is done here */
                break;
            default:
                VC_LOG_ERROR(("UNHANDLED STATE PLZ Check %d", f_vc_vsk_session.vsk_state));
                break;
        }

    }while(0);

    if(request_info->http_response_buffer)
    {
        VC_LOG_INFO1(("Response Freed"));
        VC_FreeStaticP(request_info->http_response_buffer);
        request_info->http_response_buffer = NULL;
    }
    cleanup_request_info(request_info);

    VC_LOG_FN_EXIT();
    return;
}

VC_STATUS VCVSKSetAccessToken(char *sdk_access_token, size_t sdk_access_token_len)
{
/* note: dynamic allocation is crashing so as of now using static allocation need to check this code again */
    VC_STATUS vc_status = VC_STATUS_FAILED;
    VC_LOG_FN_ENTRY();
    VC_LOG_INFO1(("VCVSKSetAccessToken with len %d", sdk_access_token_len));
    snprintf(f_vc_vsk_session.sdk_auth_token,sdk_access_token_len+1,sdk_access_token);
    VC_LOG_INFO1(("sdk_auth_token Len[%d] %s", sdk_access_token_len, f_vc_vsk_session.sdk_auth_token));
    vc_status = VC_STATUS_SUCCESS;
    VC_LOG_FN_EXIT();
    return vc_status;

}

VC_STATUS VCVSKEnableSkill(void)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;

    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("VC_VSK_Enable_Skill - vsk_state %d", f_vc_vsk_session.vsk_state));

    switch(f_vc_vsk_session.vsk_state)
    {
        case VC_VSK_SESSION_STATE_NONE:
        case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED:
            vc_status = VC_Do_HTTP_Request(VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN);
            if(vc_status == VC_STATUS_SUCCESS)
            {
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS;
            }
            else
            {
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED;
            }
            break;
        case VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS:
        case VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS:
            VC_LOG_INFO1(("VC_VSK_Enable_Skill - Is already in Progress"));
            break;
        case VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED:
            vc_status = VC_Do_HTTP_Request(VC_VSK_HTTP_REQUEST_TYPE_POST_ENABLESKILL);
            if(vc_status == VC_STATUS_SUCCESS)
            {
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS;
            }
            else
            {
                f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED;
            }
            break;
        default:
            /* We should retry or ?? */
            VC_LOG_ERROR(("UNHANDLED STATE PLZ Check %d", f_vc_vsk_session.vsk_state));
            break;
    }

    VC_LOG_FN_EXIT();
    return vc_status;
}

VC_STATUS VCVSKDisableSkill(void)
{
    VC_STATUS vc_status = VC_STATUS_FAILED;

    vc_status = VC_Do_HTTP_Request(VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL);
    if(vc_status == VC_STATUS_SUCCESS)
    {
        f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS;
    }
    else
    {
        f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED;
    }

}

VC_VSK_SESSION_STATE VCVSK_GetState(void)
{
    return f_vc_vsk_session.vsk_state;
}

VC_MQTT_CONNECT_ERROR VCVSK_GetMqttConnectError(void)
{
    return f_vc_vsk_session.vsk_mqtt_error;
}

void VCVSKTerm()
{
    VC_LOG_FN_ENTRY();

    VC_LOG_INFO1(("VCVSKTerm is called"));

    f_vc_vsk_session.vsk_state = VC_VSK_SESSION_STATE_NONE;
    cleanup_outh_tokens();

    if (API_TIMER_ID_INVALID != f_vc_vsk_timer_id)
    {
        (void)APIClearTimerCallback((ULONG)f_vc_vsk_timer_id);
        f_vc_vsk_timer_id = API_TIMER_ID_INVALID;
    }
    f_vc_vsk_session.no_of_attempts = 0; /* Reset the attempt */

    VC_LOG_FN_EXIT();
    return;
}

