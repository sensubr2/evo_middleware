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

#ifndef RNC_MQTT_EVO_H
#define RNC_MQTT_EVO_H

#define MQTT_MAX_STR              256
#define MQTT_HEX_BYTE_STRING_LEN  2
#define MQTT_CONN_STATUS_CLIENT   "MQTT"

/* Default parameters in case these are missing in the config file */
#define MQTT_DEFAULT_MQTT_SERVER  "a37hd8k7ycukw4-ats.iot.ap-south-1.amazonaws.com"
#define MQTT_DEFAULT_MQTT_CERT_PATH "/mnt/flash/mqtt"
#define MQTT_DEFAULT_MQTT_PORT    443
#define MQTT_DEFAULT_MQTT_TIMER   30

#define MQTT_JSON_CLNT_CRT_DTLS   "certDetails"
#define MQTT_JSON_CLNT_CRT_ID     "CertificateId"
#define MQTT_JSON_CLNT_CRT        "CertificatePem"
#define MQTT_JSON_CLNT_KEYPAIR    "KeyPair"
#define MQTT_JSON_CLNT_PRV_KEY    "PrivateKey"
#define MQTT_JSON_TOPICS          "topics"
#define MQTT_JSON_TOPIC_NAME      "name"
#define MQTT_JSON_TOPIC_TYPE      "type"
#define MQTT_JSON_CLIENTID        "clientID"

#define MQTT_ROOT_CERT_FOLDER     "/NDS/config"

#define MQTT_ROOT_CERT_NAME       "alexa_cacert.pem"
#define MQTT_CLIENT_CERT_ID       "client_certificate_id"
#define MQTT_CLIENT_CERT_NAME     "client_certificate.crt"
#define MQTT_CLIENT_CERT_PRV_KEY  "client_private_key.key"
#define MQTT_CLIENT_TOPICS_JSON   "topics.json"


#define MQTT_MAX_CRT_STR_LEN      2048

#define MQTT_CRED_LOCALHOST       "http://127.0.0.1"
#define MQTT_CRED_LOCALHOST_PORT  8081
#define MQTT_CRED_ENDPOINT        "telegram/v0/mqtt/credentials?"
#define MQTT_MAX_NO_OF_HEADER     3

#define MQTT_PAYLOAD_CLIENTID     "ClientId"
#define MQTT_PAYLOAD_TYPE         "Type"
#define MQTT_PAYLOAD_TYPE_CERT    "AWS_X.509_CERT"

#define MQTT_HTTP_HDR_CONTENT_TYPE_1    "Content-Type:application/json"
#define MQTT_HTTP_HDR_ACCEPT_1          "Accept:application/json"

#define HTTP_STATUS_CODE_200    (200)

#define MQTT_ERROR_JSON_MQTT_CONNECT_SUCCESS    "{\"status\":\"MQTT_CONNECT_SUCCESS\"}"
#define MQTT_ERROR_STR_MQTT_CONNECT_SUCCESS     "MQTT_CONNECT_SUCCESS"

#define MQTT_ERROR_JSON_MQTT_CONNECT_FAILURE    "{\"status\":\"MQTT_CONNECT_FAILURE\"}"
#define MQTT_ERROR_STR_MQTT_CONNECT_FAILURE     "MQTT_CONNECT_FAILURE"

#define MQTT_ERROR_JSON_WRONG_TOPIC             "{\"status\":\"MQTT_TOPIC_MISSING\"}" /* Topic name missing in the subscribed list */
#define MQTT_ERROR_ST_WRONG_TOPIC               "MQTT_TOPIC_MISSING"

#define MQTT_ERROR_JSON_SUBSCRIBED_SUCCESS      "{\"status\":\"MQTT_SUBSCRIBE_SUCCESS\"}" /* Successfully subscribed with broker */
#define MQTT_ERROR_ST_SUBSCRIBED_SUCCESS        "MQTT_SUBSCRIBE_SUCCESS"

#define MQTT_ERROR_JSON_CERTIFICATE_DOWNLOAD_FAILED "{\"status\":\"MQTT_CERT_DOWNLOAD_FAILED\"}" /* Unable to download mqtt certificates from SG */
#define MQTT_ERROR_STR_CERTIFICATE_DOWNLOAD_FAILED  "MQTT_CERT_DOWNLOAD_FAILED"

#define MQTT_ERROR_JSON_CERTIFICATE_REVOKED     "{\"status\":\"MQTT_CERT_REVOKED\"}" /* iotCore certificate revoked. Client has to resubscribe for the callback */
#define MQTT_ERROR_STR_CERTIFICATE_REVOKED      "MQTT_CERT_REVOKED"

#define MQTT_ERROR_JSON_CONNECT_RETRY_IN_PROGRESS   "{\"status\":\"MQTT_RETRY_IN_PROGRESS\"}"
#define MQTT_ERROR_STR_CONNECT_RETRY_IN_PROGRESS    "MQTT_RETRY_IN_PROGRESS"

/* When to send notification to client for retry in progress. As of now only after 1st retry failure we should be notifying */
#define MQTT_NOTIFY_RETRY_IN_PROGRESS_ON_ATTEMPT    2

typedef void (*RNC_MQTT_Callback)( const char *topic_name, size_t topic_len, RNC_MQTT_MSG *msg );

typedef enum
{
    MQTT_HTTP_REQUEST_TYPE_NONE,
    MQTT_HTTP_REQUEST_TYPE_POST_MQTT
}MQTT_HTTP_REQUEST_TYPE;

typedef struct
{
    char *url;
    MQTT_HTTP_REQUEST_TYPE type;
    HTTP_API_Slist_t *header_list;
    char *payload;
    char *http_response_buffer;
    uint32_t attemptsLeft;
} MQTT_RequestInfo;

typedef struct _rnc_mqtt_evo_subscription_info
{
    char *topic_type;
    size_t topic_type_len;
    RNC_MQTT_Callback callback;
}RNC_MQTT_EVO_SUBSCRIPTION_INFO;

typedef struct _rnc_mqtt_evo_topic_info
{
    char    *topic_type;
    size_t  topic_type_len;
    char    *topic_name;
    size_t  topic_name_len;
    bool    is_subscribed;
    RNC_MQTT_Callback callback;
}RNC_MQTT_EVO_TOPIC_INFO;

typedef struct _rnc_mqtt_evo_topic_list
{
    char    *topic_type;
    size_t  topic_type_len;
    char    *topic_name;
    size_t  topic_name_len;
}RNC_MQTT_EVO_TOPIC_LIST;

typedef enum {
    RNC_MQTT_EVO_STATE_NONE,
    RNC_MQTT_EVO_STATE_INIT_ERROR,
    RNC_MQTT_EVO_STATE_CRED_MISSING,
    RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_IN_PROGRESS,
    RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_FAILED,
    RNC_MQTT_EVO_STATE_CRED_DOWNLOAD_SUCCESS,
    RNC_MQTT_EVO_STATE_TOPIC_LIST_READY,
    RNC_MQTT_EVO_STATE_TOPIC_LOAD_ERROR
}RNC_MQTT_EVO_STATE;

typedef enum {
    RNC_MQTT_EVO_CONNECT_STATE_NONE,
    RNC_MQTT_EVO_CONNECT_STATE_CONNECTED_TO_NETWORK,
    RNC_MQTT_EVO_CONNECT_STATE_IN_PROGRESS,
    RNC_MQTT_EVO_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS,
    RNC_MQTT_EVO_CONNECT_STATE_FAILED,
    RNC_MQTT_EVO_CONNECT_STATE_CONNECTED
}RNC_MQTT_EVO_CONNECT_STATE;


typedef struct _RNC_MQTT_EVO_SESSION
{
    RNC_MQTT_EVO_TOPIC_LIST topic_list[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM];
    RNC_MQTT_EVO_TOPIC_INFO topic_info[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM];
    RNC_MQTT_EVO_STATE state;
    RNC_MQTT_EVO_CONNECT_STATE broker_state;
    char *broker_url;
    char *mqtt_cert_path;
    char *client_id;
    size_t no_of_topic;
    size_t broker_url_len;
    size_t mqtt_cert_path_len;
    size_t client_id_len;
    size_t no_of_attempts;
    size_t no_of_cert_download_attempts;
    size_t no_of_clients;
    size_t broker_port;
    size_t process_loop_timer;
    bool enable_at_bootup;
    char root_ca[MQTT_MAX_STR];
    char client_ca[MQTT_MAX_STR];
    char private_key[MQTT_MAX_STR];
}RNC_MQTT_EVO_SESSION;

RNC_MSG_STAT RNC_MQTT_Evo_Init(void);
/* Check the Certificate and if its mising, then initiates download.
    Post this it will try to connect to broker. This API assumes that box is in connected mode */
RNC_MSG_STAT RNC_MQTT_Evo_Connect(void);
/* Assuming Each client with subscribe for a unique topic type */
RNC_MQTT_STATUS RNC_MQTT_Evo_RegisterTopicSubscription(RNC_MQTT_EVO_SUBSCRIPTION_INFO *subs_info);
RNC_MQTT_STATUS RNC_MQTT_Evo_UnregisterTopicSubscription(char *topic_type,     size_t topic_type_len);
RNC_MSG_STAT RNC_MQTT_Evo_Term(void);
/* API to return the mqtt certificate state as well as broker connection state */
RNC_MSG_STAT RNC_MQTT_Evo_Get_State(RNC_MQTT_EVO_STATE *cert_state, RNC_MQTT_EVO_CONNECT_STATE *broker_state);

#endif /* RNC_MQTT_EVO_H */
