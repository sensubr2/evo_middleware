/*
    Copyright (c) Synamedia Limited 2021
    P R O P R I E T A R Y & C O N F I D E N T I A L
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <unistd.h>

#include "diag_log.h"
#include "rnc_cfg.h"
#include "rnc_err.h"
#include "rnc_mt.h"
#include "rnc_utils.h"

/* MQTT API headers. */
#include "core_mqtt.h"

/* OpenSSL sockets transport implementation. */
#include "openssl_posix.h"
#include <openssl/err.h>

#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

/* API Includes*/
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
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

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"

#include "apidlddg.h"
#include "diagnostics.h"
#include "vwsc_common.h"
#include "vws_context.h"

#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "rnc_mqtt_interface.h"
#include "rnc_mqtt_internal.h"
#include "rnc_mqtt_evo.h"

/*===========================================================================*/
/*                       Globals                                             */
/*===========================================================================*/
#define CLIENT_ID_READ_RETRY_DELAY_MS 1000
#define MAX_CLIENT_ID_READ_RETRY_COUNT 5
/*===========================================================================*/
/*                       Globals                                             */
/*===========================================================================*/
static VWS_NWM_CONN_STATUS      f_network_state = VWS_NWM_CONN_STATUS_NONE;
static bool                     f_process_network_state_updates = false;
static RNC_MT_DELAYED_CALL_H    f_mqtt_timer_handle = 0u;
static RNC_MT_DELAYED_CALL_H    f_mqtt_cert_download_timer_handle = 0u;
RNC_MQTT_EVO_SESSION            g_mqtt_evo_session;
static SYSTEMUTIL_THR_Mutex_t   f_mqtt_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static const uint32_t f_mqtt_cert_download_exponential_retry_array[] = {
    10000,   // Retry 1:  10s
    50000,   // Retry 2:  50s
    250000,  // Retry 3:  250s = 4min 10s
    600000,  // Retry 4:  600s = 10min
    1250000  // Retry 5:  1250s = 20min 50s
};
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static SYSTEM_STATUS mqtt_register_for_connection_status_callback(void);
static RNC_MQTT_STATUS mqtt_read_topics(void);
static void mqtt_evo_connect(void);
static void mqtt_set_timer(uint32_t delayMs);
static void mqtt_processloop(void *data, size_t len);
static void mqtt_heartbeat_cb(void* user_data, size_t data_len);
static void mqtt_vwsnwm_state_update_cb( VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_info);
static bool mqtt_check_certificates_presence(void);
static RNC_MQTT_STATUS mqtt_create_and_update_file(const char *buffer, size_t buffer_len, const char *file_name);
static RNC_MQTT_STATUS mqtt_delete_files_and_folder(char *folder_path, size_t folder_path_str_len);
static RNC_MQTT_STATUS  mqtt_parse_credentialsresponse(const char *credentils_json);
static HTTP_API_Slist_t *mqtt_create_http_header(MQTT_HTTP_REQUEST_TYPE type);
static char *mqtt_add_http_payload(MQTT_HTTP_REQUEST_TYPE type, size_t *payload_len);
static void mqtt_cleanup_requestInfo(MQTT_RequestInfo *requestInfo);
static RNC_MQTT_STATUS mqtt_download_credentials_and_topic_info(void);
static void mqtt_http_async_notification_cb( HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event,
                                                        SYSTEM_STATUS status, void *user_data );
static size_t mqtt_http_write_cb( char *buffer, size_t size, size_t nmemb, void *user_data);
static size_t mqtt_http_header_cb( void *ptr, size_t size, size_t nmemb, void *prv_data);
static RNC_MQTT_STATUS mqtt_load_topic_list(void);
static RNC_MQTT_STATUS mqtt_read_fill_topic_list_from_json(SYSTEMUTIL_JSON_Item topics_array_json_object);
static char *mqtt_get_topic_name_from_type(char *topic_type, size_t topic_type_len, size_t *topic_name_len);
static void mqtt_check_and_connect(void *data, size_t len);
static void mqtt_handle_http_response(void* user_data, size_t data_len);
static RNC_MQTT_STATUS mqtt_get_and_fill_client_id(void);
static RNC_MQTT_STATUS mqtt_notify_all_clients(const char *msg_str, size_t msg_len);
static RNC_MQTT_STATUS mqtt_notify_client(const char *msg_str, size_t msg_len, RNC_MQTT_Callback client_callback);
static RNC_MQTT_STATUS mqtt_process_subscribe_on_connect(void);
static RNC_MQTT_STATUS mqtt_allocate_and_store_topic_info(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info, size_t *slot,
                                                                    const char *topic_name, size_t topic_name_len);
static void mqtt_dump_subs_list(void);
static RNC_MQTT_STATUS mqtt_get_mqtt_configuration(void);
static void mqtt_initiate_download(void *data, size_t len);
static void mqtt_free_topic_list(void );
static void mqtt_reset_topic_list(void );
static void mqtt_handle_http_failure(void* user_data, size_t data_len);
static void mqtt_set_cert_download_timer(uint32_t delayMs);
static void mqtt_cert_download_heartbeat_cb(void* user_data, size_t data_len);
static void mqtt_handle_cert_download(void *data, size_t len);

static bool mqtt_process_topic_list_in_progress = false;
static uint8_t mqtt_process_topic_list_retry_count = 0;
static void mqtt_evo_process_topic_list_with_retry(void *data, size_t len);
static void mqtt_evo_process_topic_list( void );

static bool mqtt_connect_init_in_progress = false;
static uint8_t mqtt_connect_init_retry_count = 0;
static void mqtt_evo_connect_init_with_retry(void *data, size_t len);
static void mqtt_evo_connect_init( void );

static void mqtt_evo_suspend_connection( void );

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/

RNC_MSG_STAT RNC_MQTT_Evo_Init( void )
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    RNC_CFG_STAT stat = RNC_MSG_STATUS_OK;

     DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_Init");

    memset_s((void*)&g_mqtt_evo_session, sizeof(RNC_MQTT_EVO_SESSION), 0, sizeof(RNC_MQTT_EVO_SESSION));
    f_mqtt_timer_handle = 0u;
    f_mqtt_cert_download_timer_handle = 0u;
    RNC_MQTT_Init();
    g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_NONE;
    status = mqtt_get_mqtt_configuration();
    if(RNC_MQTT_SUCCESS != status )
    {
        RNC_MQTT_DBG_ERROR((" mqtt_get_mqtt_configuration failed 0x%x", status));
        stat = RNC_MSG_STATUS_FAILURE;
        g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_INIT_ERROR;
    }
    else
    {
        /* As configuration including path read has fail, no way we can read the topics as well */
        status = mqtt_read_topics();
        if(RNC_MQTT_SUCCESS != status )
        {
            RNC_MQTT_DBG_ERROR((" mqtt_read_topics failed 0x%x", status));
            stat = RNC_MSG_STATUS_FAILURE;
        }

        /* Always register for VWS NW state updates, however to process
           NW states or not is controlled by f_process_network_state_updates */
        status = mqtt_register_for_connection_status_callback();

        /* Process NW states only if configuration to enable over bootup is true
           else wait for the client to call connect */
        f_process_network_state_updates = g_mqtt_evo_session.enable_at_bootup;

        if(SYSTEM_STATUS_OK != status)
        {
            RNC_MQTT_DBG_ERROR((" mqtt_register_for_connection_status_callback failed 0x%x", status));
            stat = RNC_MSG_STATUS_FAILURE;
            g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_INIT_ERROR;
        }
    }
    return stat;
}

RNC_MSG_STAT RNC_MQTT_Evo_Connect(void)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_Connect");

    RNC_MQTT_DBG_INFO(("Connection status : Connected in state :%d", g_mqtt_evo_session.state));
    switch(g_mqtt_evo_session.state )
    {
        case RNC_MQTT_EVO_STATE_NONE:
        case RNC_MQTT_EVO_STATE_CRED_MISSING:
        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED:
        case RNC_MQTT_EVO_STATE_TOPIC_LOAD_ERROR:
            mqtt_evo_connect_init();
            break;
        case RNC_MQTT_EVO_STATE_TOPIC_LIST_READY:
            mqtt_evo_process_topic_list();
            break;
        case RNC_MQTT_EVO_STATE_INIT_ERROR:
            RNC_MQTT_DBG_ERROR(("MQTT Init is Failed - Plz check config file or RNC status"));
            break;
        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_SUCCESS:
            /* This API is called by the client. Check the state and is not connected then attempt  */
            if(g_mqtt_evo_session.broker_state == RNC_MQTT_EVO_CONNECT_STATE_CONNECTED)
            {
                status = mqtt_notify_all_clients(MQTT_ERROR_JSON_MQTT_CONNECT_SUCCESS, (size_t)(sizeof(MQTT_ERROR_JSON_MQTT_CONNECT_SUCCESS) - 1));
            }
            else if(g_mqtt_evo_session.broker_state == RNC_MQTT_EVO_CONNECT_STATE_FAILED
                    && f_network_state == VWS_NWM_CONN_STATUS_CONNECTED)
            {
                g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK;
                mqtt_evo_connect();
            }
            break;
        default:
            RNC_MQTT_DBG_ERROR(("Unhandled state (Ignore). Download State : %d", g_mqtt_evo_session.state));
            break;
    }

    /* Enable processing of NW states once RNC_MQTT_Evo_Connect request is made */
    if (!f_process_network_state_updates)
    {
        f_process_network_state_updates = true;
    }

    return status;
}


RNC_MQTT_STATUS RNC_MQTT_Evo_RegisterTopicSubscription(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info)
{
    RNC_MQTT_SUBCRIPTION_INFO mqtt_subscription = {0,};
    char *topic_name = NULL;
    RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
    size_t topic_slot = 0;
    size_t topic_name_len = 0;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_RegisterTopicSubscription");

    if(subs_info == NULL || subs_info->topic_type == NULL || subs_info->topic_type_len <= 0 || subs_info->callback == NULL)
    {
        RNC_MQTT_DBG_ERROR(("Param is NULL"));
        return status;
    }

    do
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_mqtt_mutex);

        if((g_mqtt_evo_session.state == RNC_MQTT_EVO_STATE_TOPIC_LIST_READY) ||
            (g_mqtt_evo_session.state == RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_SUCCESS))
        {
            topic_name = (char *)mqtt_get_topic_name_from_type(subs_info->topic_type, subs_info->topic_type_len, &topic_name_len);
            if(topic_name != NULL)
            {
                /* Topic is in allowed topic list for subscription */
                status = mqtt_allocate_and_store_topic_info(subs_info, &topic_slot, topic_name, topic_name_len);
                if(status != RNC_MQTT_SUCCESS)
                {
                    RNC_MQTT_DBG_ERROR(("mqtt_allocate_and_store_topic_info Failed : %d", status));
                    break;
                }
                g_mqtt_evo_session.no_of_clients++;
                mqtt_subscription.topic.topic_name = topic_name;
                mqtt_subscription.topic.topic_name_len = (uint16_t) strnlen_s(topic_name, topic_name_len);
                mqtt_subscription.callback = subs_info->callback;

                status = RNC_MQTT_RegisterTopicSubscription(&mqtt_subscription);
                RNC_MQTT_DBG_INFO(("RNC_MQTT_RegisterTopicSubscription Status[%d]", status));
                if(status != RNC_MQTT_SUCCESS)
                {
                    RNC_MQTT_DBG_ERROR(("RNC_MQTT_RegisterTopicSubscription Failed : %d", status));
                    break;
                }
                if(g_mqtt_evo_session.broker_state == RNC_MQTT_EVO_CONNECT_STATE_CONNECTED)
                {
                    /* Subscribe it with the broker */
                    status = RNC_MQTT_SubscribeTopic(&mqtt_subscription);
                    if(status != RNC_MQTT_SUCCESS)
                    {
                        RNC_MQTT_DBG_ERROR(("RNC_MQTT_SubscribeTopic Failed : %d", status));
                        break;
                    }
                    g_mqtt_evo_session.topic_info[topic_slot].is_subscribed = TRUE;
                }
                else
                {
                    g_mqtt_evo_session.topic_info[topic_slot].is_subscribed = FALSE;
                    mqtt_evo_connect();
                }
                status = RNC_MQTT_SUCCESS;
            }
            else /* This topic type is not present in the list. */
            {
                RNC_MQTT_DBG_INFO(("There are no topic type of %s", subs_info->topic_type));
            }
        }
        else
        {
            status = mqtt_allocate_and_store_topic_info(subs_info, &topic_slot, NULL, (size_t)0);
            if(status != RNC_MQTT_SUCCESS)
            {
                RNC_MQTT_DBG_ERROR(("mqtt_allocate_and_store_topic_info Failed : %d", status));
                break;
            }
            g_mqtt_evo_session.no_of_clients++;
            g_mqtt_evo_session.topic_info[topic_slot].is_subscribed = FALSE;
        }
    }while(0);

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_mqtt_mutex);

    RNC_MQTT_DBG_INFO(("RNC_MQTT_Evo_RegisterTopicSubscription Status[%d]", status));
    return status;
}

RNC_MQTT_STATUS RNC_MQTT_Evo_UnregisterTopicSubscription(char *topic_type,     size_t topic_type_len)
{
    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_UnregisterTopicSubscription");

    /* TODO: RNC Interface don't have such API as of now, we need to extend this and call it from here
        also if there are no clients then mqtt disconnect also should be called here */

    return RNC_MQTT_ERROR;
}

RNC_MSG_STAT RNC_MQTT_Evo_Term( void )
{
    size_t count = 0;
    RNC_CFG_STAT stat = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_Term");

    mqtt_evo_suspend_connection();

    RNC_MQTT_Term();

    mqtt_free_topic_list();

    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        if(g_mqtt_evo_session.topic_info[count].callback)
        {
            RNC_MQTT_DBG_INFO(("[%d] Freeing topic_type[%s] topic_name [%s]", count,
                    g_mqtt_evo_session.topic_info[count].topic_type,
                    g_mqtt_evo_session.topic_info[count].topic_name));
            mqtt_free(&g_mqtt_evo_session.topic_info[count].topic_type);
            g_mqtt_evo_session.topic_info[count].topic_type = NULL;
            mqtt_free(&g_mqtt_evo_session.topic_info[count].topic_name);
            g_mqtt_evo_session.topic_info[count].topic_name = NULL;
            g_mqtt_evo_session.topic_info[count].topic_type_len = g_mqtt_evo_session.topic_info[count].topic_name_len = 0;
         }
    }

    if(g_mqtt_evo_session.client_id != NULL)
    {
        RNC_MQTT_DBG_ERROR(("ClientID Buffer freed  "));
        mqtt_free(&g_mqtt_evo_session.client_id);
        g_mqtt_evo_session.client_id = NULL;
    }
    g_mqtt_evo_session.client_id_len = 0;

    if(g_mqtt_evo_session.broker_url != NULL)
    {
        RNC_MQTT_DBG_ERROR(("Broker URL Buffer freed  "));
        mqtt_free(&g_mqtt_evo_session.broker_url);
        g_mqtt_evo_session.broker_url = NULL;
    }
    if(g_mqtt_evo_session.mqtt_cert_path != NULL)
    {
        RNC_MQTT_DBG_ERROR(("Cert Path Buffer freed  "));
        mqtt_free(&g_mqtt_evo_session.mqtt_cert_path);
        g_mqtt_evo_session.mqtt_cert_path = NULL;
    }


    return stat;
}

RNC_MSG_STAT RNC_MQTT_Evo_Get_State(RNC_MQTT_EVO_STATE *cert_state, RNC_MQTT_EVO_CONNECT_STATE *broker_state)
{
    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_Get_State");

    if((cert_state == NULL) || (broker_state == NULL))
    {
        RNC_MQTT_DBG_ERROR(("Null params"));
        return RNC_MSG_STATUS_FAILURE;
    }

    *cert_state = g_mqtt_evo_session.state;
    *broker_state = g_mqtt_evo_session.broker_state;

    return RNC_MSG_STATUS_OK;
}

static void mqtt_reset_topic_list(void )
{
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_reset_topic_list");

    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        if(g_mqtt_evo_session.topic_info[count].callback)
        {
            RNC_MQTT_DBG_INFO(("[%d] Reseting Filled info for  topic_type[%s] topic_name [%s]", count,
                    g_mqtt_evo_session.topic_info[count].topic_type,
                    g_mqtt_evo_session.topic_info[count].topic_name));
            g_mqtt_evo_session.topic_info[count].topic_name_len = 0;
            g_mqtt_evo_session.topic_info[count].is_subscribed = FALSE;
         }
    }
}

static void mqtt_free_topic_list(void )
{
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_free_topic_list");

    for(count = 0;count < g_mqtt_evo_session.no_of_topic; ++count)
    {
        if(g_mqtt_evo_session.topic_list[count].topic_type)
        {
            RNC_MQTT_DBG_INFO(("[%d] Freeing topic_type[%s] topic_name [%s]", count,
                    g_mqtt_evo_session.topic_list[count].topic_type,
                    g_mqtt_evo_session.topic_list[count].topic_name));
            mqtt_free(&g_mqtt_evo_session.topic_list[count].topic_type);
            mqtt_free(&g_mqtt_evo_session.topic_list[count].topic_name);
            g_mqtt_evo_session.topic_list[count].topic_type_len = g_mqtt_evo_session.topic_list[count].topic_name_len = 0;
            g_mqtt_evo_session.topic_list[count].topic_type = NULL;
            g_mqtt_evo_session.topic_list[count].topic_name = NULL;
         }
    }
    g_mqtt_evo_session.no_of_topic = 0;

    return;
}


/* This function will attempt to connect to MQTT, if already connected then it will return success */
static void mqtt_check_and_connect(void *data, size_t len)
{
    RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
    RNC_MQTT_CONN_PARAM mqtt_conn_info = {0};
    RNC_MQTT_TOPIC      mqtt_topic[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM] = {0};
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_check_and_connect");
    RNC_MQTT_DBG_INFO(("Attempt to connect to IOTCore state [%d]", g_mqtt_evo_session.broker_state));

    mqtt_conn_info.server_info.url = g_mqtt_evo_session.broker_url;
    mqtt_conn_info.server_info.url_len = (uint16_t)g_mqtt_evo_session.broker_url_len;
    mqtt_conn_info.server_info.port = (uint32_t)g_mqtt_evo_session.broker_port;
    mqtt_conn_info.client_identifier = g_mqtt_evo_session.client_id;
    mqtt_conn_info.client_identifier_len = g_mqtt_evo_session.client_id_len;
    mqtt_conn_info.tls_info.root_ca = g_mqtt_evo_session.root_ca;
    mqtt_conn_info.tls_info.root_ca_len = strnlen_s(mqtt_conn_info.tls_info.root_ca, (size_t)(MQTT_MAX_STR - 1)) + 1;
    mqtt_conn_info.tls_info.client_ca = g_mqtt_evo_session.client_ca;
    mqtt_conn_info.tls_info.client_ca_len = strnlen_s(mqtt_conn_info.tls_info.client_ca, (size_t)(MQTT_MAX_STR - 1)) + 1;
    mqtt_conn_info.tls_info.private_key = g_mqtt_evo_session.private_key;
    mqtt_conn_info.tls_info.private_key_len = strnlen_s(mqtt_conn_info.tls_info.private_key, (size_t)(MQTT_MAX_STR - 1)) + 1;
    g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_IN_PROGRESS;

    /* Remove connect and subscribe separately, subscribe should be called only when client needs it  */
    for(count = 0;count < g_mqtt_evo_session.no_of_topic; ++count)
    {
        mqtt_topic[count].topic_name = g_mqtt_evo_session.topic_list[count].topic_name;
        mqtt_topic[count].topic_name_len = (uint16_t)g_mqtt_evo_session.topic_list[count].topic_name_len;
        RNC_MQTT_DBG_INFO(("[%d] topic_name[%s]", count, mqtt_topic[count].topic_name));
    }
    status = RNC_MQTT_EstablishMqttConnection(&mqtt_conn_info, &mqtt_topic[0], (uint8_t)(g_mqtt_evo_session.no_of_topic));
    if(status == RNC_MQTT_SUCCESS)
    {
        g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_CONNECTED;
        mqtt_notify_all_clients(MQTT_ERROR_JSON_MQTT_CONNECT_SUCCESS, (size_t)(sizeof(MQTT_ERROR_JSON_MQTT_CONNECT_SUCCESS) - 1));
        RNC_MQTT_DBG_INFO(("RNC_MQTT_EstablishMqttConnection with success, Set Timer again"));
        mqtt_process_subscribe_on_connect();
        RNC_MQTT_DBG_ERROR(("process_loop_timer %d\n",g_mqtt_evo_session.process_loop_timer));
        mqtt_set_timer((uint32_t)g_mqtt_evo_session.process_loop_timer);
    }
    else
    {
        g_mqtt_evo_session.no_of_attempts++;
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_EstablishMqttConnection Failed with status (Set timer) 0x%x", status));
        g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS;
        mqtt_set_timer((uint32_t)g_mqtt_evo_session.process_loop_timer);
    }

    return;
}

static void mqtt_evo_connect(void)
{
    DIAG_DECLARE_FUNCTION("RNC_MQTT_Evo_Connect");

    RNC_MQTT_DBG_INFO(("mqtt_evo_connect broker state [%d]", g_mqtt_evo_session.broker_state));
    switch(g_mqtt_evo_session.broker_state)
    {
        case RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK:
            RNC_MT_CallByVal(mqtt_check_and_connect, NULL, (size_t)0);
            break;
        case RNC_MQTT_EVO_CONNECT_STATE_IN_PROGRESS:
        case RNC_MQTT_EVO_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS:
        case RNC_MQTT_EVO_CONNECT_STATE_FAILED:
        case RNC_MQTT_EVO_CONNECT_STATE_CONNECTED:
        default:
            break;
    }
    return;
}

static void mqtt_processloop(void *data, size_t len)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    uint32_t timer_val = 0;
    size_t mqtt_ssl_error = 0;

    DIAG_DECLARE_FUNCTION("mqtt_processloop");

    rnc_status = RNC_MQTT_ProcessLoop();
    if(rnc_status == RNC_MQTT_SUCCESS)
    {
        mqtt_set_timer((uint32_t)g_mqtt_evo_session.process_loop_timer);
    }
    else
    {
        mqtt_ssl_error = Openssl_GetError();
        if((mqtt_ssl_error == ERR_R_EVP_LIB) ||
            (mqtt_ssl_error == ERR_R_X509_LIB) ||
            (mqtt_ssl_error == ERR_R_X509V3_LIB))
        {
            /* It means error has occured wrt certificates, Redownload the cerificates */
            RNC_MQTT_DBG_INFO(("RNC_MQTT_ProcessLoop - Initiating certificate download"));
            mqtt_notify_all_clients(MQTT_ERROR_JSON_CERTIFICATE_REVOKED, (size_t)(sizeof(MQTT_ERROR_JSON_CERTIFICATE_REVOKED) - 1));
            RNC_MQTT_Term(); /* Freeup the existing session */
            mqtt_free_topic_list(); /* Free the topics list recieved from CP */
            mqtt_reset_topic_list(); /* Reset the mapping result of topic from client and CP. This will lead to map and subscibe the topics again */
            mqtt_initiate_download(NULL, (size_t)0);
        }
        else
        {
            RNC_MQTT_DBG_ERROR(("RNC_MQTT_ProcessLoop Failed with status 0x%x, Network Connected [%d], Retry Attempt[%d]",
                        rnc_status, (f_network_state == VWS_NWM_CONN_STATUS_CONNECTED), g_mqtt_evo_session.no_of_attempts));

            if (VWS_NWM_CONN_STATUS_CONNECTED != f_network_state)
            {
                /* disconnected mode, recoverable error */
                mqtt_evo_suspend_connection();
            }
            else if(g_mqtt_evo_session.no_of_attempts >= (RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS))
            {
                RNC_MQTT_DBG_ERROR( ( "All connect attempts exhausted." ) );
                g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_FAILED;
                mqtt_notify_all_clients(MQTT_ERROR_JSON_MQTT_CONNECT_FAILURE, (size_t)(sizeof(MQTT_ERROR_JSON_MQTT_CONNECT_FAILURE) - 1));
                RNC_MQTT_Evo_Term();
            }
            else
            {
                rnc_status = RNC_MQTT_Retry_Connect();
                if(rnc_status == RNC_MQTT_SUCCESS)
                {
                    // connect success, reset attempts count
                    g_mqtt_evo_session.no_of_attempts = 0;
                    mqtt_set_timer((uint32_t)g_mqtt_evo_session.process_loop_timer);
                    RNC_MQTT_DBG_INFO(("RNC_MQTT_Retry_Connect with success, Set Timer again"));
                }
                else
                {
                    g_mqtt_evo_session.no_of_attempts++;
                    if(g_mqtt_evo_session.no_of_attempts == MQTT_NOTIFY_RETRY_IN_PROGRESS_ON_ATTEMPT)
                    {
                        mqtt_notify_all_clients(MQTT_ERROR_JSON_CONNECT_RETRY_IN_PROGRESS, (size_t)(sizeof(MQTT_ERROR_JSON_CONNECT_RETRY_IN_PROGRESS) - 1));
                    }
                    timer_val = (uint32_t)(RNC_MQTT_CONNECTION_RETRY_MS * g_mqtt_evo_session.no_of_attempts);
                    mqtt_set_timer(timer_val);
                    RNC_MQTT_DBG_INFO(("RNC_MQTT_Retry_Connect Failed!!, Set Timer[%d] again", timer_val));
                }
            }
        }
    }
}

static void mqtt_heartbeat_cb(void* user_data, size_t data_len)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("mqtt_heartbeat_cb");

    status = RNC_MT_CallByVal(mqtt_processloop, NULL, (size_t)0);
    (void) status; /* Warning */
}

static void mqtt_set_timer(uint32_t delayMs)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("mqtt_set_timer");

    /*First cancel the previous timer if exist*/
    RNC_MT_DelayedCallCancel( &f_mqtt_timer_handle, (bool)TRUE);

    status = RNC_MT_DelayedCallByRef(mqtt_heartbeat_cb, NULL, delayMs, &f_mqtt_timer_handle);
    (void) status; /* Warning */
}

static void mqtt_handle_cert_download(void *data, size_t len)
{
    switch(g_mqtt_evo_session.state )
    {
        case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED:
            /* Initiate retry only if we are in fail state */
            g_mqtt_evo_session.no_of_cert_download_attempts++;
            mqtt_initiate_download(NULL, (size_t)0);
            break;
        default:
            RNC_MQTT_DBG_ERROR(("mqtt_handle_cert_download: Unhandled state (Ignore). Download State : %d", g_mqtt_evo_session.state));
            break;
    }
}

static void mqtt_cert_download_heartbeat_cb(void* user_data, size_t data_len)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("mqtt_cert_heartbeat_cb");

    status = RNC_MT_CallByVal(mqtt_handle_cert_download, NULL, (size_t)0);
    (void) status; /* Warning */
}

static void mqtt_set_cert_download_timer(uint32_t delayMs)
{
    SYSTEM_STATUS status;
    DIAG_DECLARE_FUNCTION("mqtt_set_cert_download_timer");

    RNC_MQTT_DBG_INFO(("Download timer set for :%d", delayMs));

    /*First cancel the previous timer if exist*/
    RNC_MT_DelayedCallCancel( &f_mqtt_cert_download_timer_handle, (bool)TRUE);

    status = RNC_MT_DelayedCallByRef(mqtt_cert_download_heartbeat_cb, NULL, delayMs, &f_mqtt_cert_download_timer_handle);
    (void) status; /* Warning */
}


static char *mqtt_get_topic_name_from_type(char *topic_type, size_t topic_type_len, size_t *topic_name_len)
{
    size_t count = 0;
    int32_t result = 0;
    char *topic_name = NULL;

    DIAG_DECLARE_FUNCTION("mqtt_get_topic_name_from_type");

    for(count = 0;count < g_mqtt_evo_session.no_of_topic; ++count)
    {
        memcmp_s(topic_type, topic_type_len, g_mqtt_evo_session.topic_list[count].topic_type, g_mqtt_evo_session.topic_list[count].topic_type_len, &result);
        RNC_MQTT_DBG_INFO(("[%d] topic_type[%s] Ref [%s] Result[0x%x]", count, topic_type, g_mqtt_evo_session.topic_list[count].topic_type, result));
        if(result == 0)
        {
            RNC_MQTT_DBG_INFO(("[%d] Got the topic [%s]", count, g_mqtt_evo_session.topic_list[count].topic_name));
            topic_name = g_mqtt_evo_session.topic_list[count].topic_name;
            *topic_name_len = g_mqtt_evo_session.topic_list[count].topic_name_len;
            break;
        }
    }

    return topic_name;
}

static bool mqtt_check_certificates_presence(void)
{
    struct stat stat_info = {0};
    char file_name_with_path[MQTT_MAX_STR] = {0};
    bool return_val = TRUE;

    DIAG_DECLARE_FUNCTION("mqtt_check_certificates_presence");

    snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", g_mqtt_evo_session.mqtt_cert_path, MQTT_CLIENT_CERT_NAME);
    RNC_MQTT_DBG_INFO(("Check File 1: %s", file_name_with_path));
    strncpy_s(g_mqtt_evo_session.client_ca, (size_t)MQTT_MAX_STR, file_name_with_path, strnlen_s(file_name_with_path, (size_t)(MQTT_MAX_STR - 1)));
    if(stat(file_name_with_path, &stat_info) == -1)
    {
        return_val = FALSE;
        RNC_MQTT_DBG_INFO(("File 1 doesn't exists: %d", return_val));
    }

    snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", g_mqtt_evo_session.mqtt_cert_path, MQTT_CLIENT_CERT_PRV_KEY);
    RNC_MQTT_DBG_INFO(("Check File 2: %s", file_name_with_path));
    strncpy_s(g_mqtt_evo_session.private_key, (size_t)MQTT_MAX_STR, file_name_with_path, strnlen_s(file_name_with_path, (size_t)(MQTT_MAX_STR - 1)));
    if(stat(file_name_with_path, &stat_info) == -1)
    {
        return_val = FALSE;
        RNC_MQTT_DBG_INFO(("File 2 doesn't exists: %d", return_val));
    }

    snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", g_mqtt_evo_session.mqtt_cert_path, MQTT_CLIENT_TOPICS_JSON);
    RNC_MQTT_DBG_INFO(("Check File 3: %s", file_name_with_path));
    if(stat(file_name_with_path, &stat_info) == -1)
    {
        return_val = FALSE;
        RNC_MQTT_DBG_INFO(("File 3 doesn't exists: %d", return_val));
    }
    snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", MQTT_ROOT_CERT_FOLDER, MQTT_ROOT_CERT_NAME);
    RNC_MQTT_DBG_INFO(("Root CA File: %s", file_name_with_path));
    strncpy_s(g_mqtt_evo_session.root_ca, (size_t)MQTT_MAX_STR, file_name_with_path, strnlen_s(file_name_with_path, (size_t)(MQTT_MAX_STR - 1)));

    return return_val;
}

static RNC_MQTT_STATUS mqtt_delete_files_and_folder(char *folder_path, size_t folder_path_str_len)
{
    DIR *root_dir = NULL;
    struct dirent *dirent_root = NULL;
    struct stat mystat;
    int return_status = 0;
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;
    char file_path[MQTT_MAX_STR] = {0,};

    DIAG_DECLARE_FUNCTION("mqtt_delete_files_and_folder");

    /* Open the folder and delete all the files one by one */
    if ((root_dir = opendir(folder_path)) != NULL)
    {
       while ((dirent_root = readdir(root_dir)) != NULL)
       {
          /* Check for the folder name length. */
          if((strnlen_s(dirent_root->d_name, (size_t)NAME_MAX) + folder_path_str_len + 1U) > MQTT_MAX_STR)
                  /* (size of file_name) + (sizeof path name) + (null terminator) */
          {
            RNC_MQTT_DBG_ERROR(("Trying to delete a %s/%s, but filename too long, skipping", folder_path, dirent_root->d_name));
            rnc_status = RNC_MQTT_ERROR;
            break;
          }
          else
          {
            snprintf((char *)file_path, (size_t)(MQTT_MAX_STR - 1), "%s/%s", folder_path, dirent_root->d_name);
            if (stat(file_path, &mystat) == 0)
            {
               if (S_ISREG(mystat.st_mode))
               {
                  return_status = unlink(file_path);
                  RNC_MQTT_DBG_INFO(("Delete the File :%s", file_path));
                  if(return_status != 0)
                  {
                    RNC_MQTT_DBG_ERROR(("File Delete Error Details Return %d Errno %d", return_status, errno));
                    rnc_status = RNC_MQTT_ERROR;
                    break;
                  }
               }
            }
          }
       }
       if(rnc_status != RNC_MQTT_ERROR)
       {
          /* Delete the folder also as all the file contents are deleted in the above iteration */
          return_status = rmdir(folder_path);
          RNC_MQTT_DBG_INFO(("rmdir[%s] Return %d Errno %d", folder_path, return_status, errno));
        }
     closedir(root_dir);
   }

   return rnc_status;
}


static RNC_MQTT_STATUS mqtt_create_and_update_file(const char *buffer, size_t buffer_len, const char *file_name)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    struct stat stat_info = {0};
    /* Permissions are given to User as well as group for reading & writing */
    mode_t mode = ((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IRGRP  | (uint32_t)S_IWGRP);
    FILE *fd_file = NULL;
    size_t written_size = 0;
    char file_name_with_path[MQTT_MAX_STR] = {0};

    DIAG_DECLARE_FUNCTION("mqtt_create_and_update_file");

    if(buffer == NULL || file_name == NULL || buffer_len <= 0)
    {
        RNC_MQTT_DBG_ERROR(("NULL parameter"));
        return rnc_status;
    }
    snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", g_mqtt_evo_session.mqtt_cert_path, file_name);
    RNC_MQTT_DBG_INFO(("File :%s", file_name_with_path));

    do{
        if(stat(g_mqtt_evo_session.mqtt_cert_path, &stat_info) == -1)
        {
            if(mkdir(g_mqtt_evo_session.mqtt_cert_path, mode) != -1)
            {
                RNC_MQTT_DBG_INFO(("Folder [%s] created", g_mqtt_evo_session.mqtt_cert_path));
                chmod(g_mqtt_evo_session.mqtt_cert_path, 00770);
            }
            else
            {
                RNC_MQTT_DBG_ERROR(("Folder[%s] creation failed errno[%d]", g_mqtt_evo_session.mqtt_cert_path, errno));
                break;
            }
        }
        else
        {
           RNC_MQTT_DBG_INFO(("Folder Exists"));
        }

        if(NULL == (fd_file = fopen(file_name_with_path, "w+")))
        {
            RNC_MQTT_DBG_ERROR(("Filename[%s] open failed errno[%d]", file_name_with_path, errno));
            break;
        }
        else
        {
            written_size = fwrite(buffer, (size_t)1, (size_t)buffer_len, fd_file);
            RNC_MQTT_DBG_INFO(("File :%s, written_size :%d ",file_name_with_path, written_size));
            (void) written_size; /* Warning */
            fclose(fd_file);
            chmod(file_name_with_path, 00660);
            rnc_status = RNC_MQTT_SUCCESS;
        }
    }while(0);

    return rnc_status;
}

static RNC_MQTT_STATUS mqtt_read_fill_topic_list_from_json(SYSTEMUTIL_JSON_Item topics_array_json_object)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    SYSTEMUTIL_JSON_Item topics_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    size_t  no_of_topics = 0;
    size_t json_str_len = 0;
    const char *json_str = NULL;

    DIAG_DECLARE_FUNCTION("mqtt_read_fill_topic_list_from_json");

    do{
        if (NULL == (topics_json_object = SYSTEMUTIL_JSON_Array_GetItem(topics_array_json_object, (uint32_t)no_of_topics)))
        {
            RNC_MQTT_DBG_ERROR(("Got %d topics", no_of_topics));
            /* If there are no topics return error, as there is no point in connecting to IOTCore without subscribing
            to any topic */
            if(no_of_topics >= 1)
            {
                g_mqtt_evo_session.no_of_topic = no_of_topics;
                rnc_status = RNC_MQTT_SUCCESS;
            }
            break;
        }
        else
        {
            if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(topics_json_object, MQTT_JSON_TOPIC_NAME)))
            {
                RNC_MQTT_DBG_ERROR(("Topic name not found in json array [%d]", no_of_topics));
            }
            else
            {
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t)(MQTT_MAX_STR - 1));
                g_mqtt_evo_session.topic_list[no_of_topics].topic_name = mqtt_malloc(json_str_len + 1);
                if(g_mqtt_evo_session.topic_list[no_of_topics].topic_name != NULL)
                {
                    g_mqtt_evo_session.topic_list[no_of_topics].topic_name_len = json_str_len;
                    memset_s((void*) g_mqtt_evo_session.topic_list[no_of_topics].topic_name, (size_t)(json_str_len + 1), 0, (size_t)(json_str_len + 1));
                    strncpy_s(g_mqtt_evo_session.topic_list[no_of_topics].topic_name, g_mqtt_evo_session.topic_list[no_of_topics].topic_name_len + 1,
                            json_str, json_str_len);
                    RNC_MQTT_DBG_INFO(("MQTT_JSON_TOPIC_NAME Len[%d] %s", json_str_len, g_mqtt_evo_session.topic_list[no_of_topics].topic_name));
                }
                /* Get the Topic type */
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(topics_json_object, MQTT_JSON_TOPIC_TYPE)))
                {
                    RNC_MQTT_DBG_ERROR(("Topic type not found in json array [%d]", no_of_topics));
                }
                else
                {
                    json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                    json_str_len = strnlen_s(json_str, (size_t)(MQTT_MAX_STR - 1));
                    g_mqtt_evo_session.topic_list[no_of_topics].topic_type = mqtt_malloc(json_str_len + 1);
                    if(g_mqtt_evo_session.topic_list[no_of_topics].topic_type != NULL)
                    {
                        g_mqtt_evo_session.topic_list[no_of_topics].topic_type_len = json_str_len;
                        memset_s((void*) g_mqtt_evo_session.topic_list[no_of_topics].topic_type, (size_t)(json_str_len + 1), 0, (size_t)(json_str_len + 1));
                        strncpy_s(g_mqtt_evo_session.topic_list[no_of_topics].topic_type, g_mqtt_evo_session.topic_list[no_of_topics].topic_type_len + 1,
                                json_str, json_str_len);
                        RNC_MQTT_DBG_INFO(("MQTT_JSON_TOPIC_TYPE Len[%d] %s", json_str_len, g_mqtt_evo_session.topic_list[no_of_topics].topic_type));
                    }
                }
                no_of_topics++;
            }
        }
    }while(no_of_topics < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM);

    if(rnc_status == RNC_MQTT_SUCCESS)
    {
        g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_TOPIC_LIST_READY;
    }
    else
    {
        g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_TOPIC_LOAD_ERROR;
    }

    return rnc_status;
}

static RNC_MQTT_STATUS mqtt_notify_all_clients(const char *msg_str, size_t msg_len)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_notify_all_clients");

    /* Get the list of client and notify all  */
    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        if(g_mqtt_evo_session.topic_info[count].callback != NULL)
        {
            RNC_MQTT_DBG_INFO(("Notifying [%d] %s", count, msg_str));
            rnc_status = mqtt_notify_client(msg_str, msg_len, g_mqtt_evo_session.topic_info[count].callback);
        }
    }

    return rnc_status;
}

static RNC_MQTT_STATUS mqtt_notify_client(const char *msg_str, size_t msg_len, RNC_MQTT_Callback client_callback)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    RNC_MQTT_MSG mqtt_notification = {0};

    DIAG_DECLARE_FUNCTION("mqtt_notify_client");

    mqtt_notification.payload_len = msg_len;
    mqtt_notification.payload = mqtt_malloc(msg_len + 1);
    if(mqtt_notification.payload != NULL)
    {
        memset_s((void*) mqtt_notification.payload, (size_t)(msg_len + 1), 0, (size_t)(msg_len + 1));
        strncpy_s((char *)mqtt_notification.payload, (size_t)(msg_len + 1), msg_str, (size_t)msg_len);
        RNC_MQTT_DBG_INFO(("Payload [%d] %s", msg_len, mqtt_notification.payload));
        client_callback((const char *)NULL, (size_t)0, &mqtt_notification);
        mqtt_free(&mqtt_notification.payload);
        mqtt_notification.payload = NULL;
        rnc_status = RNC_MQTT_SUCCESS;
    }

    return rnc_status;
}


static RNC_MQTT_STATUS mqtt_load_topic_list(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    SYSTEMUTIL_CTX_Context mqtt_sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    char *json_buffer = NULL;
    size_t read_size = 0;
    FILE *fd_file = NULL;
    struct stat stat_info = {0};
    char file_name_with_path[MQTT_MAX_STR] = {0};

    DIAG_DECLARE_FUNCTION("mqtt_load_topic_list");

    do{
        snprintf(file_name_with_path, (size_t)MQTT_MAX_STR, "%s/%s", g_mqtt_evo_session.mqtt_cert_path, MQTT_CLIENT_TOPICS_JSON);
        if(stat(file_name_with_path, &stat_info) == -1)
        {
            RNC_MQTT_DBG_ERROR(("Filename[%s] doesn't exist errno[%d]", file_name_with_path, errno));
            break;
        }
        if(NULL == (fd_file = fopen(file_name_with_path, "r")))
        {
            RNC_MQTT_DBG_ERROR(("Filename[%s] open failed errno[%d]", file_name_with_path, errno));
            break;
        }
        else
        {
            json_buffer = mqtt_malloc((const size_t)MQTT_MAX_CRT_STR_LEN);
            if(json_buffer == NULL)
            {
                RNC_MQTT_DBG_ERROR(("Json Buffer allocation failed"));
                break;
            }
            memset_s((void*) json_buffer, (size_t)MQTT_MAX_CRT_STR_LEN, 0, (size_t)MQTT_MAX_CRT_STR_LEN);
            read_size = fread(json_buffer, (size_t)1, (size_t)MQTT_MAX_CRT_STR_LEN, fd_file);
            RNC_MQTT_DBG_INFO(("Read_size :%d  JSON : %s", read_size, json_buffer));
            (void) read_size; /* Warning */
            fclose(fd_file);
            if (VWS_STATUS_OK != VWS_ctxGet(&mqtt_sysutil_ctx))
            {
                RNC_MQTT_DBG_ERROR(("VWS_ctxGet failed  "));
                break;
            }
            if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)json_buffer, mqtt_sysutil_ctx)))
            {
                RNC_MQTT_DBG_ERROR(("SYSTEMUTIL_JSON_Parse failed. "));
                break;
            }
            rnc_status = mqtt_read_fill_topic_list_from_json(json_root_object);
            if(rnc_status != RNC_MQTT_SUCCESS)
            {
                RNC_MQTT_DBG_ERROR(("mqtt_read_fill_topic_list_from_json Failed"));
                break;
            }
        }

        rnc_status = RNC_MQTT_SUCCESS;
    }while(0);

    if(json_buffer != NULL)
    {
        RNC_MQTT_DBG_ERROR(("Json Buffer freed  "));
        mqtt_free(&json_buffer);
        json_buffer = NULL;
    }
    if(mqtt_sysutil_ctx != NULL)
    {
        VWS_ctxRelease();
    }

    return rnc_status;
}

static RNC_MQTT_STATUS  mqtt_parse_credentialsresponse(const char *credentils_json)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    SYSTEMUTIL_CTX_Context mqtt_sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item certs_json_object = NULL;
    SYSTEMUTIL_JSON_Item keypair_json_object = NULL;
    SYSTEMUTIL_JSON_Item topics_array_json_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    size_t json_str_len = 0;
    const char *json_str = NULL;

    DIAG_DECLARE_FUNCTION("mqtt_parse_credentialsresponse");

    if(credentils_json == NULL)
    {
        RNC_MQTT_DBG_ERROR(("NULL parameter"));
        return rnc_status;
    }

    do{
        RNC_MQTT_DBG_INFO(("Get VWS Context"));
        if (VWS_STATUS_OK != VWS_ctxGet(&mqtt_sysutil_ctx))
        {
            RNC_MQTT_DBG_ERROR(("VWS_ctxGet failed  "));
            break;
        }
        RNC_MQTT_DBG_INFO(("Parse JSON %s", credentils_json));
        if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)credentils_json, mqtt_sysutil_ctx)))
        {
            RNC_MQTT_DBG_ERROR(("SYSTEMUTIL_JSON_Parse failed. "));
            break;
        }
        RNC_MQTT_DBG_INFO(("Get Client crts"));

        if (NULL == (certs_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, MQTT_JSON_CLNT_CRT_DTLS)))
        {
            RNC_MQTT_DBG_ERROR(("Certificate details not found in json response"));
            break;
        }
        else
        {
            /* Store the certificate ID, in case delete or revocation required */
            if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(certs_json_object, MQTT_JSON_CLNT_CRT_ID)))
            {
                RNC_MQTT_DBG_ERROR(("CertificateID not found in json response"));
                break;
            }
            else
            {
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t) (MQTT_MAX_CRT_STR_LEN - 1));
                mqtt_create_and_update_file(json_str, json_str_len, MQTT_CLIENT_CERT_ID);
            }
            if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(certs_json_object, MQTT_JSON_CLNT_CRT)))
            {
                RNC_MQTT_DBG_ERROR(("CertificatePEM not found in json response"));
                break;
            }
            else
            {
                json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                json_str_len = strnlen_s(json_str, (size_t) (MQTT_MAX_CRT_STR_LEN - 1));
                mqtt_create_and_update_file(json_str, json_str_len, MQTT_CLIENT_CERT_NAME);
            }
            if (NULL == (keypair_json_object = SYSTEMUTIL_JSON_Object_GetItem(certs_json_object, MQTT_JSON_CLNT_KEYPAIR)))
            {
                RNC_MQTT_DBG_ERROR(("Keypair not found in json response"));
                break;
            }
            else
            {
                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(keypair_json_object, MQTT_JSON_CLNT_PRV_KEY)))
                {
                    RNC_MQTT_DBG_ERROR(("Private key not found in json response"));
                    break;
                }
                else
                {
                    json_str = SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                    json_str_len = strnlen_s(json_str, (size_t)(MQTT_MAX_CRT_STR_LEN - 1));
                    mqtt_create_and_update_file(json_str, json_str_len, MQTT_CLIENT_CERT_PRV_KEY);
                }
            }
        }

        if (NULL == (topics_array_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object, MQTT_JSON_TOPICS)))
        {
            RNC_MQTT_DBG_ERROR(("Topics not found in json response"));
            break;
        }
        else
        {
            json_str = SYSTEMUTIL_JSON_PrintUnformatted(topics_array_json_object, mqtt_sysutil_ctx);
            json_str_len = strnlen_s(json_str, (size_t)(MQTT_MAX_STR - 1));
            mqtt_create_and_update_file(json_str, json_str_len, MQTT_CLIENT_TOPICS_JSON);

            rnc_status = mqtt_read_fill_topic_list_from_json(topics_array_json_object);
            if(rnc_status != RNC_MQTT_SUCCESS)
            {
                RNC_MQTT_DBG_ERROR(("mqtt_read_fill_topic_list_from_json Failed"));
                break;
            }
        }

        rnc_status = RNC_MQTT_SUCCESS;
        g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_SUCCESS;
    }while(0);

    if (json_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root_object);
        json_root_object = NULL;
    }
    if(mqtt_sysutil_ctx != NULL)
    {
        VWS_ctxRelease();
    }
    if(rnc_status == RNC_MQTT_SUCCESS)
    {
        /* If any client has subscribed already, then attampt to connect as required things are downloaded now */
        RNC_MQTT_DBG_INFO(("No of Clients subscribed %d", g_mqtt_evo_session.no_of_clients));
        if(g_mqtt_evo_session.no_of_clients > 0)
        {
            mqtt_check_and_connect(NULL, (size_t)0);
        }
    }

    return rnc_status;
}

static HTTP_API_Slist_t *mqtt_create_http_header(MQTT_HTTP_REQUEST_TYPE type)
{
    size_t count = 0U, no_of_headers = 0U;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Slist_t *header_list_tmp = NULL;
    char* headers_array[MQTT_MAX_NO_OF_HEADER] = { 0, };

    DIAG_DECLARE_FUNCTION("mqtt_create_http_header");

    switch(type)
    {
        case MQTT_HTTP_REQUEST_TYPE_POST_MQTT:
            headers_array[0] = MQTT_HTTP_HDR_CONTENT_TYPE_1;
            headers_array[1] = MQTT_HTTP_HDR_ACCEPT_1;
            no_of_headers = 2;
            break;
        default:
            RNC_MQTT_DBG_ERROR(("Wrong Type %d", type));
            break;
    }
    if(no_of_headers > 0)
    {
        for(;count < no_of_headers;count++)
        {
            header_list_tmp = header_list;
            RNC_MQTT_DBG_INFO(("HTTP_API_SlistAppend CHECK for header : %s",headers_array[count]));
            if(!(header_list = HTTP_API_SlistAppend(header_list, headers_array[count])))
            {
                HTTP_API_SlistFreeAll(header_list_tmp);
                header_list_tmp = NULL;
                RNC_MQTT_DBG_ERROR(("HTTP_API_SlistAppend failed for header : %s",headers_array[count]));
                break;
            }
        }

    }

    return header_list;
}

static char *mqtt_add_http_payload(MQTT_HTTP_REQUEST_TYPE type, size_t *payload_len)
{
    char raw_payload[MQTT_MAX_STR] = { 0 };
    char *payload = NULL;
    size_t payload_str_len = 0;

    DIAG_DECLARE_FUNCTION("mqtt_add_http_payload");

    switch(type)
    {
        case MQTT_HTTP_REQUEST_TYPE_POST_MQTT:
            snprintf((char*)raw_payload, (size_t)MQTT_MAX_STR, "{\n\"%s\":\"%s\",\n\"%s\":\"%s\"\n}",
                        MQTT_PAYLOAD_CLIENTID,
                        g_mqtt_evo_session.client_id,
                        MQTT_PAYLOAD_TYPE,
                        MQTT_PAYLOAD_TYPE_CERT);

            payload_str_len = strnlen_s(raw_payload, (size_t)(MQTT_MAX_STR - 1));
            payload = (char *)mqtt_malloc(payload_str_len + 1);
            if(payload == NULL)
            {
                RNC_MQTT_DBG_ERROR(("mqtt_malloc Failed for payload"));
                break;
            }

            memset_s(payload, payload_str_len + 1, 0, payload_str_len + 1);
            memcpy_s((void*)payload, (size_t)(payload_str_len + 1), (const void*)raw_payload, (size_t)payload_str_len);
            RNC_MQTT_DBG_INFO(("HTTP payload %s", payload));
            break;
        case MQTT_HTTP_REQUEST_TYPE_NONE:
        default:
            RNC_MQTT_DBG_ERROR(("INVALID Type %d", type));
            break;
    }

    *payload_len = payload_str_len;
    return payload;
}

static void mqtt_cleanup_requestInfo(MQTT_RequestInfo *requestInfo)
{
    DIAG_DECLARE_FUNCTION("mqtt_cleanup_requestInfo");

    if(requestInfo->url != NULL)
    {
        RNC_MQTT_DBG_INFO(("URL Freed"));
        mqtt_free(&requestInfo->url);
        requestInfo->url = NULL;
    }
    if(requestInfo->header_list != NULL)
    {
        RNC_MQTT_DBG_INFO(("HeaderList Freed"));
        HTTP_API_SlistFreeAll(requestInfo->header_list);
        requestInfo->header_list = NULL;
    }
    if(requestInfo->payload != NULL)
    {
        RNC_MQTT_DBG_INFO(("Payload Freed"));
        mqtt_free(&requestInfo->payload);
        requestInfo->payload = NULL;
    }

    if(requestInfo != NULL)
    {
        RNC_MQTT_DBG_INFO(("requestInfo Freed"));
        mqtt_free(&requestInfo);
        requestInfo = NULL;
    }
}


static RNC_MQTT_STATUS mqtt_download_credentials_and_topic_info(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    size_t url_len = 0;
    size_t payload_str_len = 0U;
    char url[MQTT_MAX_STR] = { 0 };
    MQTT_RequestInfo *requestInfo = NULL;
    HTTP_API_Handle_t *http_session_handle;
    static HTTP_OPTION_VALUES http_header_array[] = {
                  {HTTP_API_OPT_HTTPHEADER, (void*)NULL},
                  {HTTP_API_OPT_POSTFIELDS, (void*)NULL},
                  {HTTP_API_OPT_POSTFIELDSIZE, (void*)0}
                  };

    DIAG_DECLARE_FUNCTION("mqtt_download_credentials_and_topic_info");

    do{
        rnc_status = mqtt_delete_files_and_folder(g_mqtt_evo_session.mqtt_cert_path, (size_t)(sizeof(g_mqtt_evo_session.mqtt_cert_path) - 1));
        RNC_MQTT_DBG_ERROR(("Deleting all the contents of %s Status 0x%x",  g_mqtt_evo_session.mqtt_cert_path, rnc_status));

        if (OK != HTTPCLIENT_API_Initialise())
        {
            RNC_MQTT_DBG_ERROR(("HTTP initialisation failed"));
            break;
        }

        snprintf((char*)url, (size_t)MQTT_MAX_STR, "%s:%u/%s"
                        , MQTT_CRED_LOCALHOST
                        , MQTT_CRED_LOCALHOST_PORT
                        , MQTT_CRED_ENDPOINT);

        requestInfo = (MQTT_RequestInfo *)mqtt_malloc(sizeof(MQTT_RequestInfo));
        if(requestInfo == NULL)
        {
            RNC_MQTT_DBG_ERROR(("Mem allocation Failed for requestInfo"));
            break;
        }
        url_len = strnlen_s(url, (size_t)MQTT_MAX_STR) + 1;
        requestInfo->url = (char *)mqtt_malloc(url_len);
        if(requestInfo->url == NULL)
        {
            RNC_MQTT_DBG_ERROR(("Mem allocation Failed for url"));
            mqtt_free(&requestInfo);
            requestInfo = NULL;
            break;
        }
        memset_s(requestInfo->url, url_len, 0, url_len);
        memcpy_s((void*)requestInfo->url, (size_t)url_len, (const void*)url, (size_t)url_len);
        requestInfo->type = MQTT_HTTP_REQUEST_TYPE_POST_MQTT;

        requestInfo->header_list = mqtt_create_http_header(requestInfo->type);
        if(requestInfo->header_list == NULL)
        {
            RNC_MQTT_DBG_ERROR(("Mem allocation Failed for header list"));
            mqtt_cleanup_requestInfo(requestInfo);
            break;
        }

        http_header_array[0].option_value = requestInfo->header_list;
        requestInfo->payload = mqtt_add_http_payload(requestInfo->type, &payload_str_len);
        if(requestInfo->payload == NULL)
        {
            RNC_MQTT_DBG_ERROR(("Mem allocation Failed for payload"));
            mqtt_cleanup_requestInfo(requestInfo);
            break;
        }
        RNC_MQTT_DBG_INFO(("URL: %s", url));
        RNC_MQTT_DBG_INFO(("payload Len:%d  Payload: %s", payload_str_len, requestInfo->payload));
        http_header_array[1].option_value = requestInfo->payload;
        http_header_array[2].option_value = (void *)payload_str_len;

        if (OK != HTTPCLIENT_API_SendAsyncRequest((UBYTE *)url,
                                                mqtt_http_async_notification_cb,
                                                mqtt_http_write_cb,
                                                mqtt_http_header_cb,
                                                HTTP_REQUEST_METHOD_POST,
                                                (ULONG)requestInfo,
                                                http_header_array,
                                                (const USHORT) (sizeof(http_header_array)/sizeof(HTTP_OPTION_VALUES)),
                                                &http_session_handle))
        {
            RNC_MQTT_DBG_ERROR(("Sending http request failed for MQTT Credential"));
            mqtt_cleanup_requestInfo(requestInfo);
            break;
        }
        rnc_status = RNC_MQTT_SUCCESS;
      }while(0);

    return rnc_status;
}

static void mqtt_http_async_notification_cb( HTTP_API_Handle_t *session_handle,
                                                        HTTP_API_ASYNC_Event_t event,
                                                        SYSTEM_STATUS status,
                                                        void *user_data )
{
    MQTT_RequestInfo *requestInfo = NULL;
    ULONG http_code = 0U;

    DIAG_DECLARE_FUNCTION("mqtt_http_async_notification_cb");

    RNC_MQTT_DBG_INFO(("mqtt_http_async_notification_cb is called event [%d] status[%x]", event, status));

    requestInfo = (MQTT_RequestInfo *)user_data;

    if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        RNC_MQTT_DBG_ERROR(("mqtt_http_async_notification_cb : request failed"));
        RNC_MT_CallByVal(mqtt_handle_http_failure, NULL, (size_t)0);
    }
    else if (!SYSTEM_STATUS_IS_OK(status = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        RNC_MQTT_DBG_ERROR(("mqtt_http_async_notification_cb : HTTP_API_GetInfo failed"));
        RNC_MT_CallByVal(mqtt_handle_http_failure, NULL, (size_t)0);
    }
    else if (http_code != HTTP_STATUS_CODE_200)
    {
        RNC_MQTT_DBG_ERROR(("mqtt_http_async_notification_cb : request failed"));
        RNC_MT_CallByVal(mqtt_handle_http_failure, NULL, (size_t)0);
    }
    else
    {
        /* Context switch and handling of the response */
        RNC_MQTT_DBG_INFO(("Context switch and handling of the response"));
        if(requestInfo)
        {
            RNC_MQTT_DBG_INFO(("mqtt_http_async_notification_cb  Type [%d] URL[%s]", requestInfo->type, requestInfo->url));
            RNC_MT_CallByRef(mqtt_handle_http_response, requestInfo);
        }
    }
    RNC_MQTT_DBG_INFO(("mqtt_http_async_notification_cb http_code [%d]", http_code));

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
    }
    return;
}

static size_t mqtt_http_write_cb( char *buffer, size_t size,
                                        size_t nmemb, void *user_data)
{
    MQTT_RequestInfo *requestInfo = NULL;
    size_t         length = size * nmemb;

    DIAG_DECLARE_FUNCTION("mqtt_http_write_cb");

    requestInfo = (MQTT_RequestInfo *)user_data;

    RNC_MQTT_DBG_INFO(("mqtt_http_write_cb Length = %d", length));
    if (NULL != requestInfo)
    {
        if ((length > 0U) && (buffer != NULL))
        {
            RNC_MQTT_DBG_INFO(("mqtt_http_write_cb JSON -> %s", buffer));
            if(requestInfo->http_response_buffer)
            {
                /* TODO: If the buffer is split into multiple payloads */
            }
            else
            {
                requestInfo->http_response_buffer = (char *)mqtt_malloc(length);
                if(requestInfo->http_response_buffer != NULL)
                {
                    memcpy_s(requestInfo->http_response_buffer, length, buffer, length);
                }
                else
                {
                    RNC_MQTT_DBG_ERROR(("Malloc failed for HTTP response"));
                }
            }
        }
    }

    return length;
}

static size_t mqtt_http_header_cb( void *ptr, size_t size,
                                          size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void mqtt_handle_http_response(void* user_data, size_t data_len)
{
    MQTT_RequestInfo *requestInfo = NULL;

    DIAG_DECLARE_FUNCTION("mqtt_handle_http_response");

    requestInfo = (MQTT_RequestInfo *)user_data;

    RNC_MQTT_DBG_INFO(("mqtt_handle_http_response data_len [%d]", data_len));

    if(requestInfo)
    {
        RNC_MQTT_DBG_INFO(("mqtt_handle_http_response Type [%d] URL[%s]", requestInfo->type, requestInfo->url));
        mqtt_parse_credentialsresponse(requestInfo->http_response_buffer);
        if(requestInfo->http_response_buffer)
        {
            RNC_MQTT_DBG_INFO(("Response Freed"));
            mqtt_free(&requestInfo->http_response_buffer);
            requestInfo->http_response_buffer = NULL;
        }
        mqtt_cleanup_requestInfo(requestInfo);
    }
}

static void mqtt_handle_http_failure(void* user_data, size_t data_len)
{
    uint32_t timer_val = 0;

    DIAG_DECLARE_FUNCTION("mqtt_handle_http_failure");

    g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED;

    /* Check whether we need retry and Start a timer */
    RNC_MQTT_DBG_INFO(("MQTT Cer download Failed, Retry Attempt[%d]", g_mqtt_evo_session.no_of_cert_download_attempts));
    if(g_mqtt_evo_session.no_of_cert_download_attempts < sizeof(f_mqtt_cert_download_exponential_retry_array)/sizeof(uint32_t))
    {
        if(g_mqtt_evo_session.no_of_cert_download_attempts == MQTT_NOTIFY_RETRY_IN_PROGRESS_ON_ATTEMPT)
        {
            mqtt_notify_all_clients(MQTT_ERROR_JSON_CONNECT_RETRY_IN_PROGRESS, (size_t)(sizeof(MQTT_ERROR_JSON_CONNECT_RETRY_IN_PROGRESS) - 1));
        }
        timer_val = (uint32_t)( rand() % 1000); /* Add few ms only */
        timer_val += f_mqtt_cert_download_exponential_retry_array[g_mqtt_evo_session.no_of_cert_download_attempts];
        mqtt_set_cert_download_timer(timer_val);
    }
    else
    {
        RNC_MQTT_DBG_ERROR( ( "All mqtt cert download attempts exhausted." ) );
        mqtt_notify_all_clients(MQTT_ERROR_JSON_CERTIFICATE_DOWNLOAD_FAILED, (size_t)(sizeof(MQTT_ERROR_JSON_CERTIFICATE_DOWNLOAD_FAILED) - 1));
        RNC_MQTT_Evo_Term();
    }
}


static RNC_MQTT_STATUS mqtt_get_and_fill_client_id(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;
    ULONG  number_of_valid_bytes = 0;
    size_t ca_std_id_len = 0;
    UBYTE stb_id[MQTT_HEX_BYTE_STRING_LEN + 1] = { 0 };
    USHORT idx = 0;
    UBYTE ca_stb_id[MQTT_MAX_STR] = {0};

    DIAG_DECLARE_FUNCTION("mqtt_get_and_fill_client_id");

    if (g_mqtt_evo_session.client_id == NULL)
    {
        /* Get the unique device ID  */
        if ((OK == ENGAPIDiagnosticsGetCaChipId(ca_stb_id, &number_of_valid_bytes)) &&
            (number_of_valid_bytes > 0))
        {
            number_of_valid_bytes = (number_of_valid_bytes < (MQTT_MAX_STR/MQTT_HEX_BYTE_STRING_LEN))?
                number_of_valid_bytes:MQTT_MAX_STR/MQTT_HEX_BYTE_STRING_LEN;
            ca_std_id_len = (number_of_valid_bytes * MQTT_HEX_BYTE_STRING_LEN ) + 1;
            RNC_MQTT_DBG_INFO(("No of Valid Bytes[%d] CA STB ID Len[%d]", number_of_valid_bytes, ca_std_id_len));
            g_mqtt_evo_session.client_id = mqtt_malloc(ca_std_id_len + 1);
            if(g_mqtt_evo_session.client_id != NULL)
            {
                g_mqtt_evo_session.client_id_len = ca_std_id_len - 1; /* It returns including NULL char, exclude NULL char */
                memset_s((void*) g_mqtt_evo_session.client_id, (size_t)(ca_std_id_len + 1), 0, (size_t)(ca_std_id_len + 1));
                for (idx = 0; idx < number_of_valid_bytes; idx++)
                {
                    snprintf((char *)stb_id, (size_t)(MQTT_HEX_BYTE_STRING_LEN + 1), "%02x", ca_stb_id[idx]);
                    strncat_s(g_mqtt_evo_session.client_id, ca_std_id_len, (char *)stb_id, (size_t)MQTT_HEX_BYTE_STRING_LEN);
                }
                RNC_MQTT_DBG_INFO(("client_id Len [%d] %s", g_mqtt_evo_session.client_id_len, g_mqtt_evo_session.client_id));
            }
        }
        else
        {
            RNC_MQTT_DBG_ERROR(("ENGAPIDiagnosticsGetCaChipId failed"));
            rnc_status = RNC_MQTT_ERROR;
        }
    }
    else
    {
        RNC_MQTT_DBG_INFO(("Stored Client ID %s", g_mqtt_evo_session.client_id));
    }
    return rnc_status;
}

/* suspend connection in case of recoverable errors */
static void mqtt_evo_suspend_connection( void )
{
    RNC_MQTT_DBG_INFO(("Suspending the connection"));

    /* Cancel all the running timers first */
    RNC_MT_DelayedCallCancel( &f_mqtt_timer_handle, (BOOLEAN)TRUE);
    RNC_MT_DelayedCallCancel( &f_mqtt_cert_download_timer_handle, (bool)TRUE);

    g_mqtt_evo_session.no_of_attempts = 0;
    g_mqtt_evo_session.no_of_cert_download_attempts = 0;
}

static void mqtt_evo_connect_init_with_retry(void *data, size_t len)
{
    RNC_MT_DELAYED_CALL_H retry_timer_handle = RNC_MT_DELAYED_CALL_NULL;
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("mqtt_evo_connect_init_with_retry");

    status = mqtt_get_and_fill_client_id();
    if(status != RNC_MQTT_SUCCESS)
    {
        mqtt_connect_init_retry_count++;
        RNC_MQTT_DBG_ERROR(("mqtt_evo_read_client_id Failed : %d, retry attempt[%d]", status, mqtt_connect_init_retry_count));

        if (mqtt_connect_init_retry_count > MAX_CLIENT_ID_READ_RETRY_COUNT)
        {
            RNC_MQTT_DBG_ERROR(("FATAL: all retry attempts exhausted"));
            mqtt_connect_init_in_progress = false;
            return;
        }

        /* If client id read failed retry after 1sec */
        /* Note: retry_timer_handle will be lost, but we don't need it anyway */
        if (!SYSTEM_STATUS_IS_OK(RNC_MT_DelayedCallByRef(mqtt_evo_connect_init_with_retry, NULL, CLIENT_ID_READ_RETRY_DELAY_MS, &retry_timer_handle)))
        {
            RNC_MQTT_DBG_ERROR(("FATAL: failed to schedule RNC_MT_DelayedCallByRef"));
        }
        return;
    }

    g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK;
    /* First cancel the previous timer if exist */
    RNC_MT_DelayedCallCancel( &f_mqtt_timer_handle, (BOOLEAN)TRUE);
    status = RNC_MT_CallByVal(mqtt_initiate_download, NULL, (size_t)0);
    RNC_MQTT_DBG_INFO(("Connection status callback. Context Switch RNC_MT_CallByVal status 0x%x",status));

    mqtt_connect_init_in_progress = false;
}

static void mqtt_evo_connect_init( void )
{
    DIAG_DECLARE_FUNCTION("mqtt_evo_connect_init");

    if (mqtt_connect_init_in_progress)
    {
        // Already in progress
        RNC_MQTT_DBG_ERROR(("mqtt_evo_connect_init is already in progress!"));
        return;
    }

    mqtt_connect_init_in_progress = true;
    mqtt_connect_init_retry_count = 0;
    mqtt_evo_connect_init_with_retry(NULL, 0);
}

static void mqtt_evo_process_topic_list_with_retry(void *data, size_t len)
{
    RNC_MT_DELAYED_CALL_H retry_timer_handle = RNC_MT_DELAYED_CALL_NULL;
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("mqtt_evo_process_topic_list_with_retry");

    RNC_MQTT_DBG_INFO(("No of Clients subscribed %d", g_mqtt_evo_session.no_of_clients));

    status = mqtt_get_and_fill_client_id();

    if(status != RNC_MQTT_SUCCESS)
    {
        mqtt_process_topic_list_retry_count++;
        RNC_MQTT_DBG_ERROR(("mqtt_evo_read_client_id Failed : %d, retry attempt[%d]", status, mqtt_process_topic_list_retry_count));

        if (mqtt_process_topic_list_retry_count > MAX_CLIENT_ID_READ_RETRY_COUNT)
        {
            RNC_MQTT_DBG_ERROR(("FATAL: all retry attempts exhausted"));
            mqtt_connect_init_in_progress = false;
            return;
        }

        /* If client id read failed retry after 1sec */
        /* Note: retry_timer_handle will be lost, but we don't need it anyway */
        if (!SYSTEM_STATUS_IS_OK(RNC_MT_DelayedCallByRef(mqtt_evo_process_topic_list_with_retry, NULL, CLIENT_ID_READ_RETRY_DELAY_MS, &retry_timer_handle)))
        {
            RNC_MQTT_DBG_ERROR(("FATAL: failed to schedule RNC_MT_DelayedCallByRef"));
        }
        return;
    }

    if(g_mqtt_evo_session.no_of_clients > 0)
    {
        g_mqtt_evo_session.broker_state = RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK;
        mqtt_evo_connect();
        RNC_MQTT_DBG_INFO(("Ignore credentials download, Attempt to Connect as there are registered clients !!"));
    }
    else
    {
        RNC_MQTT_DBG_INFO(("Connection status callback (Ignore). Download State : %d", g_mqtt_evo_session.state));
    }

    mqtt_process_topic_list_in_progress = false;
}

static void mqtt_evo_process_topic_list( void )
{
    DIAG_DECLARE_FUNCTION("mqtt_evo_process_topic_list");

    if (mqtt_process_topic_list_in_progress)
    {
        // Already in progress
        RNC_MQTT_DBG_ERROR(("mqtt_evo_process_topic_list is already in progress!"));
        return;
    }

    mqtt_process_topic_list_in_progress = true;
    mqtt_process_topic_list_retry_count = 0;
    mqtt_evo_process_topic_list_with_retry(NULL, 0);
}

static void mqtt_initiate_download(void *data, size_t len)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;

    DIAG_DECLARE_FUNCTION("mqtt_initiate_download");

    RNC_MQTT_DBG_INFO(("Initiating credentials download"));
    g_mqtt_evo_session.no_of_attempts = 0;
    g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_IN_PROGRESS;
    rnc_status = mqtt_download_credentials_and_topic_info();
    RNC_MQTT_DBG_INFO(("Download CRED with Status %d", rnc_status));
    (void) rnc_status; /* Warning */

    return;
}

static RNC_MQTT_STATUS mqtt_read_topics(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;

    DIAG_DECLARE_FUNCTION("mqtt_read_topics");

    if(mqtt_check_certificates_presence())
    {
        rnc_status = mqtt_load_topic_list();
        RNC_MQTT_DBG_INFO(("Topics loaded with Status %d", rnc_status));
    }
    else
    {
         g_mqtt_evo_session.state = RNC_MQTT_EVO_STATE_CRED_MISSING;
    }

    return rnc_status;
}

static SYSTEM_STATUS mqtt_register_for_connection_status_callback(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
#ifdef ALIGN_WITH_OVP
    NWM_CONNECTION_STATUS_CLIENT nwm_handler;
#endif /* ALIGN_WITH_OVP */

    DIAG_DECLARE_FUNCTION("mqtt_register_for_connection_status_callback");

#ifdef ALIGN_WITH_OVP
    nwm_handler.callback = mqtt_vwsnwm_state_update_cb;
    nwm_handler.notify_retry_status = TRUE; /* TODO: Check if this is required?? */

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t safec_status = EOK;

    safec_status = memset_s(nwm_handler.client_name, sizeof(nwm_handler.client_name), '\0', sizeof(nwm_handler.client_name));
    if (safec_status == EOK)
    {
        safec_status = strncpy_s(nwm_handler.client_name, sizeof(nwm_handler.client_name),
            MQTT_CONN_STATUS_CLIENT, strnlen_s(MQTT_CONN_STATUS_CLIENT, (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if (safec_status != EOK)
        {
            RNC_MQTT_DBG_ERROR(("mqtt_register_for_connection_status_callback failed with.status:0x%08X", safec_status));
        }
    }
    else
    {
        RNC_MQTT_DBG_ERROR(("mqtt_register_for_connection_status_callback failed with.status:0x%08X", safec_status));
    }
#else
    memset(nwm_handler.client_name, '\0', sizeof(nwm_handler.client_name));
    strncpy(nwm_handler.client_name, MQTT_CONN_STATUS_CLIENT, (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
#endif

    status = VWS_NWM_RegisterConnectionStatusHandler(nwm_handler);

    if (status != SYSTEM_STATUS_OK)
    {
        RNC_MQTT_DBG_ERROR(("Registering for Connection status callback failed"));
    }
    else
    {
        RNC_MQTT_DBG_INFO(("Registering for Connection status callback Succeed"));
    }
#endif /* ALIGN_WITH_OVP */

    return status;
}

#ifdef ALIGN_WITH_OVP
static void mqtt_vwsnwm_state_update_cb( VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_info)
{
    DIAG_DECLARE_FUNCTION("mqtt_vwsnwm_state_update_cb");

    RNC_MQTT_DBG_INFO(("Connection status callback update %d", status));

    f_network_state = status;

    if (!f_process_network_state_updates)
    {
        RNC_MQTT_DBG_INFO(("RNC_MQTT_Evo_Connect is not yet called, not processing NW state update"));
        return;
    }

    if(status == VWS_NWM_CONN_STATUS_CONNECTED)
    {
        RNC_MQTT_DBG_INFO(("Connection status : Connected in state :%d", g_mqtt_evo_session.state));
        switch(g_mqtt_evo_session.state )
        {
            case RNC_MQTT_EVO_STATE_NONE:
            case RNC_MQTT_EVO_STATE_CRED_MISSING:
            case RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED:
            case RNC_MQTT_EVO_STATE_TOPIC_LOAD_ERROR:
                mqtt_evo_connect_init();
                break;
            case RNC_MQTT_EVO_STATE_TOPIC_LIST_READY:
                mqtt_evo_process_topic_list();
                break;
            case RNC_MQTT_EVO_STATE_INIT_ERROR:
                RNC_MQTT_DBG_ERROR(("MQTT Init is Failed - Plz check config file or RNC status"));
                break;
            default:
                RNC_MQTT_DBG_ERROR(("Unhandled state (Ignore). Download State : %d", g_mqtt_evo_session.state));
                break;
        }
    }
}
#endif /* ALIGN_WITH_OVP */

static RNC_MQTT_STATUS mqtt_allocate_and_store_topic_info(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info, size_t *slot,
                                                                    const char *topic_name, size_t topic_name_len)
{
    RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_allocate_and_store_topic_info");

    for(count = 0; count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        if(g_mqtt_evo_session.topic_info[count].callback == NULL)
        {
            RNC_MQTT_DBG_INFO(("Subscribing into slot %d\n", count));
            g_mqtt_evo_session.topic_info[count].topic_type = mqtt_malloc(subs_info->topic_type_len + 1);
            if(g_mqtt_evo_session.topic_info[count].topic_type != NULL)
            {
                memset_s((void*) g_mqtt_evo_session.topic_info[count].topic_type, (size_t)(subs_info->topic_type_len + 1), 0, (size_t)(subs_info->topic_type_len + 1));
                strncpy_s(g_mqtt_evo_session.topic_info[count].topic_type, subs_info->topic_type_len + 1,
                                subs_info->topic_type, subs_info->topic_type_len);
                g_mqtt_evo_session.topic_info[count].topic_type_len = subs_info->topic_type_len;
                RNC_MQTT_DBG_INFO(("topic_type Len[%d] %s", g_mqtt_evo_session.topic_info[count].topic_type_len, g_mqtt_evo_session.topic_info[count].topic_type));
                g_mqtt_evo_session.topic_info[count].callback = subs_info->callback;
            }
            if(topic_name_len != 0)
            {
                g_mqtt_evo_session.topic_info[count].topic_name = mqtt_malloc(topic_name_len + 1);
                if(g_mqtt_evo_session.topic_info[count].topic_name != NULL)
                {
                    memset_s((void*) g_mqtt_evo_session.topic_info[count].topic_name, (size_t)(topic_name_len + 1), 0, (size_t)(topic_name_len + 1));
                    strncpy_s(g_mqtt_evo_session.topic_info[count].topic_name, topic_name_len + 1, topic_name, topic_name_len);
                    g_mqtt_evo_session.topic_info[count].topic_name_len = topic_name_len;
                    RNC_MQTT_DBG_INFO(("topic_name Len[%d] %s", topic_name_len, g_mqtt_evo_session.topic_info[count].topic_name));
                }
            }
            else
            {
                g_mqtt_evo_session.topic_info[count].topic_name_len = 0;
            }
            *slot = count;
            status = RNC_MQTT_SUCCESS;
            break;
        }
    }

    return status;
}

static void mqtt_dump_subs_list(void)
{
    size_t count = 0;

    DIAG_DECLARE_FUNCTION("mqtt_dump_subs_list");

    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        RNC_MQTT_DBG_ERROR(("[%d] Len Type %d Name %d, Subs %d Type %s Name %s",
                            count,
                            g_mqtt_evo_session.topic_info[count].topic_type_len,
                            g_mqtt_evo_session.topic_info[count].topic_name_len,
                            g_mqtt_evo_session.topic_info[count].is_subscribed,
                            ((g_mqtt_evo_session.topic_info[count].topic_type_len > 0)? g_mqtt_evo_session.topic_info[count].topic_type:"NULL"),
                            ((g_mqtt_evo_session.topic_info[count].topic_name_len > 0)? g_mqtt_evo_session.topic_info[count].topic_name:"NULL")));
    }
}

static RNC_MQTT_STATUS mqtt_process_subscribe_on_connect(void)
{
    RNC_MQTT_SUBCRIPTION_INFO mqtt_subscription = {0,};
    char *topic_name = NULL;
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_SUCCESS;
    size_t count = 0, topic_name_len = 0;

    DIAG_DECLARE_FUNCTION("mqtt_process_subscribe_on_connect");

    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
        if(g_mqtt_evo_session.topic_info[count].callback != NULL)
        {
            mqtt_dump_subs_list();
            if(!g_mqtt_evo_session.topic_info[count].is_subscribed)
            {
                if(g_mqtt_evo_session.topic_info[count].topic_name_len == 0)
                {
                    RNC_MQTT_DBG_INFO(("Attempt to Subscribe Topic type[%s] name[%s]", g_mqtt_evo_session.topic_info[count].topic_type, topic_name));
                    /* It means topic name is not yet filled */
                    topic_name = (char *)mqtt_get_topic_name_from_type(g_mqtt_evo_session.topic_info[count].topic_type , g_mqtt_evo_session.topic_info[count].topic_type_len, &topic_name_len);
                    if(topic_name != NULL)
                    {
                        g_mqtt_evo_session.topic_info[count].topic_name_len = topic_name_len;
                        mqtt_subscription.topic.topic_name = topic_name;
                        mqtt_subscription.topic.topic_name_len = (uint16_t) strnlen_s(topic_name, topic_name_len);
                        mqtt_subscription.callback = g_mqtt_evo_session.topic_info[count].callback;

                        /* As the last session is closed, Re-register the clients so that they recieve the notification (mqtt payload) */
                        rnc_status = RNC_MQTT_RegisterTopicSubscription(&mqtt_subscription);
                        RNC_MQTT_DBG_INFO(("RNC_MQTT_RegisterTopicSubscription Status[%d]", rnc_status));
                        if(rnc_status != RNC_MQTT_SUCCESS)
                        {
                            RNC_MQTT_DBG_ERROR(("RNC_MQTT_RegisterTopicSubscription Failed : %d", rnc_status));
                            break;
                        }

                        rnc_status = RNC_MQTT_SubscribeTopic(&mqtt_subscription);
                        if(rnc_status == RNC_MQTT_SUCCESS)
                        {
                            g_mqtt_evo_session.topic_info[count].is_subscribed = TRUE;
                            mqtt_notify_client(MQTT_ERROR_JSON_SUBSCRIBED_SUCCESS, (size_t)(sizeof(MQTT_ERROR_JSON_SUBSCRIBED_SUCCESS) - 1), g_mqtt_evo_session.topic_info[count].callback);
                        }
                        else
                        {
                            RNC_MQTT_DBG_ERROR(("RNC_MQTT_SubscribeTopic Failed : %d", rnc_status));
                            mqtt_notify_client(MQTT_ERROR_JSON_WRONG_TOPIC, (size_t)(sizeof(MQTT_ERROR_JSON_WRONG_TOPIC) - 1), g_mqtt_evo_session.topic_info[count].callback);
                        }
                    }
                    else
                    {
                        RNC_MQTT_DBG_INFO(("No topic type of this name[%s]", g_mqtt_evo_session.topic_info[count].topic_type));
                        mqtt_notify_client(MQTT_ERROR_JSON_WRONG_TOPIC, (size_t)(sizeof(MQTT_ERROR_JSON_WRONG_TOPIC) - 1), g_mqtt_evo_session.topic_info[count].callback);
                        /* TODO: Remove this entry as this is not needed */
                    }
                }
            }
        }
    }

    return rnc_status;
}

static RNC_MQTT_STATUS mqtt_get_mqtt_configuration(void)
{
    RNC_CFG_STAT rnc_cfg_status = RNC_CFG_STATUS_FAILURE;
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    RNC_CFG_MQTT_CONFIGURATION mqtt_config = {0};

    DIAG_DECLARE_FUNCTION("mqtt_get_mqtt_configuration");

    do
    {
        /* This condition should never happen */
        if(g_mqtt_evo_session.broker_url != NULL)
        {
            RNC_MQTT_DBG_ERROR(("All configurations are already read"));
            rnc_status = RNC_MQTT_SUCCESS;
            break;
        }
        rnc_cfg_status = RNC_CFG_GetMQTTConfiguration(&mqtt_config);
        if(rnc_cfg_status != RNC_CFG_STATUS_OK)
        {
            RNC_MQTT_DBG_ERROR(("RNC_CFG_GetMQTTConfiguration Failed %d", rnc_cfg_status));
            break;
        }
        RNC_MQTT_DBG_INFO(("RNC_CFG_GetMQTTConfiguration Server [%d - %s] \n Cert [%d - %s] Port %d Timer %d EnableAtBootup : %d",
                                mqtt_config.broker_url_len, mqtt_config.broker_url,
                                mqtt_config.cert_path_len, mqtt_config.cert_path,
                                mqtt_config.broker_port, mqtt_config.mqtt_timer,
                                mqtt_config.enable_at_bootup));
        g_mqtt_evo_session.broker_url = mqtt_malloc(mqtt_config.broker_url_len + 1);
        if(g_mqtt_evo_session.broker_url != NULL)
        {
            memset_s((void*) g_mqtt_evo_session.broker_url, (size_t)(mqtt_config.broker_url_len + 1), 0, (size_t)(mqtt_config.broker_url_len + 1));
            strncpy_s(g_mqtt_evo_session.broker_url, mqtt_config.broker_url_len + 1, mqtt_config.broker_url, mqtt_config.broker_url_len);
            RNC_MQTT_DBG_INFO(("g_mqtt_evo_session.broker_url %s ", g_mqtt_evo_session.broker_url));
            g_mqtt_evo_session.broker_url_len = mqtt_config.broker_url_len;
        }
        g_mqtt_evo_session.mqtt_cert_path = mqtt_malloc(mqtt_config.cert_path_len + 1);
        if(g_mqtt_evo_session.mqtt_cert_path != NULL)
        {
            memset_s((void*) g_mqtt_evo_session.mqtt_cert_path, (size_t)(mqtt_config.cert_path_len + 1), 0, (size_t)(mqtt_config.cert_path_len + 1));
            strncpy_s(g_mqtt_evo_session.mqtt_cert_path, mqtt_config.cert_path_len + 1, mqtt_config.cert_path, mqtt_config.cert_path_len);
            RNC_MQTT_DBG_INFO(("g_mqtt_evo_session.mqtt_cert_path %s ", g_mqtt_evo_session.mqtt_cert_path));
            g_mqtt_evo_session.mqtt_cert_path_len = mqtt_config.cert_path_len;
        }
        g_mqtt_evo_session.broker_port = mqtt_config.broker_port;
        g_mqtt_evo_session.process_loop_timer = mqtt_config.mqtt_timer;
        g_mqtt_evo_session.enable_at_bootup = mqtt_config.enable_at_bootup;
        rnc_status = RNC_MQTT_SUCCESS;
    }while(0);

    RNC_UTILS_CheckFreeSetNull((void **)&(mqtt_config.broker_url));
    RNC_UTILS_CheckFreeSetNull((void **)&(mqtt_config.cert_path));
    if(rnc_cfg_status != RNC_CFG_STATUS_OK)
    {
        /* Let the resources get freed up and then assign the default values only if this is failed because of configuratin missing */
        g_mqtt_evo_session.broker_url = MQTT_DEFAULT_MQTT_SERVER;
        g_mqtt_evo_session.broker_url_len = (size_t)(sizeof(MQTT_DEFAULT_MQTT_SERVER) - 1);
        g_mqtt_evo_session.mqtt_cert_path = MQTT_DEFAULT_MQTT_CERT_PATH;
        g_mqtt_evo_session.mqtt_cert_path_len = (size_t)(sizeof(MQTT_DEFAULT_MQTT_CERT_PATH) - 1);
        g_mqtt_evo_session.broker_port = MQTT_DEFAULT_MQTT_PORT;
        g_mqtt_evo_session.process_loop_timer = RNC_MQTT_PROCESS_LOOP_DELAY_MS;
        g_mqtt_evo_session.enable_at_bootup = TRUE; /* Default case is to enable it in bootup */
        rnc_status = RNC_MQTT_SUCCESS;
        RNC_MQTT_DBG_ERROR(("RNC_CFG_GetMQTTConfiguration Failed - Setting Default values"));
        RNC_MQTT_DBG_INFO(("RNC_CFG_GetMQTTConfiguration Server [%d - %s] \n Cert [%d - %s] Port %d Timer %d EnableAtBootup : %d",
                                mqtt_config.broker_url_len, mqtt_config.broker_url,
                                mqtt_config.cert_path_len, mqtt_config.cert_path,
                                mqtt_config.broker_port, mqtt_config.mqtt_timer,
                                mqtt_config.enable_at_bootup));
    }

    return rnc_status;
}

