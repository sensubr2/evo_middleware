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

#ifndef RNC_MQTT_INTERNAL_H
#define RNC_MQTT_INTERNAL_H

/* Max number of topics subscription supported */
#ifndef RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM
#define RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM             (10)
#endif

/* Max number of topic filters */
#ifndef RNC_MQTT_MAX_TOPIC_FILTER
#define RNC_MQTT_MAX_TOPIC_FILTER                       (3)
#endif

/* The maximum time interval in seconds which is allowed to elapse between two Control Packets.
   It is the responsibility of the Client to ensure that the interval between Control Packets
   being sent does not exceed the this Keep Alive value. In the absence of sending any other
   Control Packets, the Client MUST send PINGREQ Packet */
#ifndef RNC_MQTT_KEEP_ALIVE_TIME
#define RNC_MQTT_KEEP_ALIVE_TIME                        (60)
#endif

/* Transport timeout in milliseconds for transport send and receive */
#ifndef RNC_MQTT_TRANSPORT_SEND_RECV_TIMEOUT_MS
#define RNC_MQTT_TRANSPORT_SEND_RECV_TIMEOUT_MS         ( 2000 )
#endif

/* Timeout for receiving CONNACK packet in milli seconds */
#ifndef RNC_MQTT_CONNACK_RECV_TIMEOUT_MS
#define RNC_MQTT_CONNACK_RECV_TIMEOUT_MS                ( 2000U )
#endif

/* Timeout for MQTT_ProcessLoop function in milliseconds
    As RNC_MQTT_PROCESS_LOOP_DELAY_MS is reduced, no need to wait here.
    Check the transport interface and exit the API */
#ifndef RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS
#define RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS                ( 0U )
#endif

/* Increase Network buffer size to accommodate big payloads  */
#ifndef RNC_MQTT_NETWORK_BUFFER_SIZE
#define RNC_MQTT_NETWORK_BUFFER_SIZE                    ( 4096U )
#endif

/* MQTT Quality of Service values, we don't support QoS2 as of now */
#ifndef RNC_MQTT_QOS_LEVEL
#define RNC_MQTT_QOS_LEVEL                              MQTTQoS1
#endif

/* ALPN protocol name */
#ifndef RNC_MQTT_TLS_AUTHENTICATION_INITIALIZER
#define RNC_MQTT_TLS_AUTHENTICATION_INITIALIZER         "\x0ex-amzn-mqtt-ca"
#endif

/* Base back-off delay (in milliseconds) to use for connection retry attempts */
#ifndef RNC_MQTT_CONNECTION_RETRY_BACKOFF_BASE_MS
#define RNC_MQTT_CONNECTION_RETRY_BACKOFF_BASE_MS         ( 500 )
#endif

/* Maximum back-off delay (in milliseconds) for retrying connection to server */
#ifndef RNC_MQTT_CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS
#define RNC_MQTT_CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS    ( 5000 )
#endif

/* Maximum number of retries for connecting to server */
#ifndef RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS
#define RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS            ( 5U )
#endif

/* MQTT Process loop timer, process loop will be called in this interval again and again
   Reducing the iteration gap, so that checking/fetching payload will be faster.
   This API takes less than 1ms if there are no payload pending to process and
   takes ~50-60ms in case these are payloads. */
#ifndef RNC_MQTT_PROCESS_LOOP_DELAY_MS
#define RNC_MQTT_PROCESS_LOOP_DELAY_MS                    ( 1000U )
#endif

/* MQTT Process loop timer, process loop will be called in this interval again and again */
#ifndef RNC_MQTT_CONNECTION_RETRY_MS
#define RNC_MQTT_CONNECTION_RETRY_MS                      ( 30000U )
#endif



/* Different mqtt connection status */
typedef enum _RNC_MQTT_CONNECTION_STATUS
{
    RNC_MQTT_CONNECTION_INIT=0,
    RNC_MQTT_CONNECTION_ESTABLLISHED,
    RNC_MQTT_CONNECTION_DISCONNECTED,
    RNC_MQTT_CONNECTION_ERROR,
    RNC_MQTT_CONNECTION_DISCONNECTED_ERROR
}RNC_MQTT_CONNECTION_STATUS;

/* Each compilation unit must define the NetworkContext struct. */
struct NetworkContext
{
    OpensslParams_t * pParams;
};

/* Structure to keep the MQTT publish packets until an ack is received for QoS2 publishes. */
typedef struct PublishPackets
{
    uint16_t packetId;
    MQTTPublishInfo_t pubInfo;
} PublishPackets_t;

typedef struct _RNC_MQTT_SESSION
{
    RNC_MQTT_CONNECTION_STATUS mqtt_connection_status;
    MQTTContext_t mqtt_context;
    NetworkContext_t mqtt_network_context;
    OpensslParams_t mqtt_openssl_params;
    MQTTConnectInfo_t mqtt_connect_info;
    ServerInfo_t mqtt_server_info;
    OpensslCredentials_t mqtt_openssl_credentials;
    RNC_MQTT_TOPIC topic_filter[RNC_MQTT_MAX_TOPIC_FILTER];
    RNC_MQTT_SUBCRIPTION_INFO client_subscription[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM];
    uint8_t topic_filter_num;
}RNC_MQTT_SESSION;

void* mqtt_malloc( const size_t size);
void mqtt_free( void *p);

#ifdef ENABLE_RNC_LOGS_WITHOUT_DIAG
#define RNC_MQTT_DBG_INFO(x)      printf("[INFO]F:%s::%s L:%ld- ", __FILE__,__FUNCTION__, __LINE__); printf x; printf("\n"); fflush(stdout); /**<  Macro for Info logging */
#define RNC_MQTT_DBG_WARN(x)      printf("[WARN]F:%s::%s L:%ld- ", __FILE__,__FUNCTION__, __LINE__); printf x; printf("\n"); fflush(stdout); /**<  Macro for warning logging */
#define RNC_MQTT_DBG_ERROR(x)     printf("[ERR]F:%s::%s L:%ld- ", __FILE__,__FUNCTION__, __LINE__); printf x; printf("\n"); fflush(stdout); /**<  Macro for error logging */
#else
#define RNC_MQTT_DBG_INFO(x)      do {DIAG_LOG_INFO(f_rnc_mqtt_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define RNC_MQTT_DBG_WARN(x)      do {DIAG_LOG_WARN(f_rnc_mqtt_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define RNC_MQTT_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_rnc_mqtt_logging_id,x);} while (0)    /**<  Macro for error logging */
#endif

/* temp milstone debugs */
#ifdef ENABLE_MQTT_MIL_DEBUG
#define RNC_MQTT_DBG_MIL( message, ...)   printf("mqtt mil: " message, ##__VA_ARGS__); fflush(stdout)
#else
#define RNC_MQTT_DBG_MIL( message, ...)
#endif

#endif /* RNC_MQTT_INTERNAL_H */
