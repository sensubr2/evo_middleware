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

/* Standard includes. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* POSIX includes. */
#include <unistd.h>
/* MQTT API headers. */
#include "core_mqtt.h"
#include "core_mqtt_state.h"
/* OpenSSL sockets transport implementation. */
#include "openssl_posix.h"
/*Include backoff algorithm header for retry logic.*/
#include "backoff_algorithm.h"
/* Clock for timer. */
#include "clock.h"
/* RNC Integration specific */
#include "rnc_utils.h"
#include "rnc_mqtt_interface.h"
#include "rnc_mqtt_internal.h"


/* Global variables */
uint8_t f_rnc_mqtt_logging_id;
RNC_MQTT_SESSION mqtt_session = {0};
static bool mqtt_initialized = false;
static bool mqtt_client_session_present = false;

/* The network buffer must remain valid for the lifetime of the MQTT context */
static uint8_t mqtt_network_buffer[ RNC_MQTT_NETWORK_BUFFER_SIZE ];
/* Packet Identifier generated when Subscribe request was sent to the broker;
   it is used to match received Subscribe ACK to the transmitted subscribe */
static uint16_t mqtt_subscribe_packet_identifier = 0U;
/* Packet Identifier generated when Unsubscribe request was sent to the broker;
   it is used to match received Unsubscribe ACK to the transmitted unsubscribe request */
static uint16_t mqtt_unsubscribe_packet_identifier = 0U;
/* Status of latest Subscribe ACK; it is updated every time the callback function
   processes a Subscribe ACK and accounts for subscription to a single topic */
static MQTTSubAckStatus_t mqtt_sub_ack_status = MQTTSubAckFailure;
/* Track the publish acknoledgement */
static bool mqtt_publish_ack_received = true;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void event_callback( MQTTContext_t *mqtt_context, MQTTPacketInfo_t *packet_info, MQTTDeserializedInfo_t *deserialized_info );
static void update_sub_ack_status( MQTTPacketInfo_t *packet_info );
static void handle_incoming_publish( MQTTPublishInfo_t * pPublishInfo, uint16_t packet_identifier );
static RNC_MQTT_STATUS allocate_mqtt_connection_param(RNC_MQTT_CONN_PARAM *mqtt_conn_info, RNC_MQTT_TOPIC *topic_filter_info,uint8_t num_topic_filter);
static RNC_MQTT_STATUS mqtt_connect(void);
static uint32_t generateRandomNumber(void);
static RNC_MQTT_STATUS subscribe_topic(void);
static RNC_MQTT_STATUS handle_resubscribe( void );
static RNC_MQTT_STATUS handle_topic_resubscribe(MQTTSubscribeInfo_t *subscription, size_t no_of_topics);
static RNC_MQTT_STATUS handle_reconnect( void );
static void free_connection_param(void);

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/

void* mqtt_malloc( const size_t size)
{
        return __CtxAlloc( (uint32_t)size );
}

void mqtt_free( void *p)
{
    (void)__CtxFree( p );
}

static uint32_t generateRandomNumber(void)
{
    return((uint32_t) rand() );
}


static void update_sub_ack_status( MQTTPacketInfo_t *packet_info )
{
    uint8_t *payload = NULL;
    size_t size = 0;

    DIAG_DECLARE_FUNCTION("update_sub_ack_status");

    MQTTStatus_t mqtt_status = MQTT_GetSubAckStatusCodes( packet_info, &payload, &size );

    /* MQTT_GetSubAckStatusCodes always returns success if called with packet info from the event callback and non-NULL parameters. */
    if( mqtt_status != MQTTSuccess )
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT: Failed to Get Subscribe acknoldgement status = %s.",
                    MQTT_Status_strerror( mqtt_status ) ) );
    }
    else
    {
        RNC_MQTT_DBG_ERROR( ( "Got Subscribe acknoldgement status" ) );
    }

    /* Suppress unused variable warning when asserts are disabled in build. */
    ( void ) mqtt_status;

    /* Mark the topic delivery acknoledgement status */
    mqtt_sub_ack_status = ( MQTTSubAckStatus_t ) payload[ 0 ];
}

static void handle_incoming_publish( MQTTPublishInfo_t *publish_info, uint16_t packet_identifier )
{
    int count = -1, client_count = -1;
    RNC_MQTT_MSG msg_payload={0};

    DIAG_DECLARE_FUNCTION("handle_incoming_publish");

    if(publish_info == NULL || publish_info->pTopicName == NULL)
    {
        RNC_MQTT_DBG_ERROR(("handle_incoming_publish publish info is NULL"));
        return;
    }

    ( void ) packet_identifier;

    /* Process incoming Publish. */
    RNC_MQTT_DBG_INFO( ( "Incoming QOS : %d.", publish_info->qos ) );
    RNC_MQTT_DBG_INFO( ( "Incoming Publish Topic Name: %.*s .\n"
                                 "Incoming Publish message Packet Id is %u.\n"
                                 "Incoming Publish Message : %.*s.\n\n",
                                 publish_info->topicNameLength,
                                 publish_info->pTopicName,
                                 packet_identifier,
                                 ( int ) publish_info->payloadLength,
                                 ( const char * ) publish_info->pPayload ) );

    /* Verify the received publish is for the topic we have subscribed to; Check all the topics available
      and find and notify the client registered for this topic */
    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
       if(mqtt_session.client_subscription[count].callback != NULL)
       {
           RNC_MQTT_DBG_INFO( ( "Check client_subscription Topic Name: %s", mqtt_session.client_subscription[count].topic.topic_name ) );
           if(memcmp(mqtt_session.client_subscription[count].topic.topic_name, publish_info->pTopicName, publish_info->topicNameLength)==0)
           {
               client_count = count;
               break;
           }
       }
    }
    /* temp log start to debug mqtt msg drop, will be removed in nere future */
    RNC_MQTT_DBG_MIL("Incoming Publish Topic Name: %.*s .\n"
                                 "client_registered ? %b\n"
                                 "Incoming Publish message Packet Id is %u.\n"
                                 "Incoming Publish Message : %.*s.\n\n",
                                 publish_info->topicNameLength,
                                 publish_info->pTopicName,
                                 (client_count != -1),
                                 packet_identifier,
                                 ( int ) publish_info->payloadLength,
                                 ( const char * ) publish_info->pPayload );
    /* temp log end */
    if(client_count!=-1 )
    {
       /*Notify VC or any other client*/
       msg_payload.payload = publish_info->pPayload;
       msg_payload.payload_len = publish_info->payloadLength;
       mqtt_session.client_subscription[client_count].callback(publish_info->pTopicName, publish_info->topicNameLength, &msg_payload);
    }
    else
    {
       RNC_MQTT_DBG_WARN(("Client has not subscribed for this topicname"));
    }
}

static void event_callback( MQTTContext_t *mqtt_context,
                           MQTTPacketInfo_t *packet_info,
                           MQTTDeserializedInfo_t *deserialized_info )
{
    uint16_t packet_identifier = 0U;

    DIAG_DECLARE_FUNCTION("event_callback");

    if(mqtt_context == NULL || packet_info == NULL || deserialized_info == NULL)
    {
        RNC_MQTT_DBG_ERROR(("event_callback packet info is NULL"));
        return;
    }
    /* Suppress unused parameter warning when asserts are disabled in build. */
    ( void ) mqtt_context;

    packet_identifier = deserialized_info->packetIdentifier;

    RNC_MQTT_DBG_INFO( ( "MQTT event_callback PacketIdentifier %d type 0x%x ", packet_identifier, packet_info->type) );

    /* Handle incoming publish. The lower 4 bits of the publish packet type is used for the dup, QoS,
       and retain flags. Hence masking out the lower bits to check if the packet is publish. */
    if( ( packet_info->type & 0xF0U ) == MQTT_PACKET_TYPE_PUBLISH )
    {
        if(deserialized_info->pPublishInfo == NULL)
        {
            RNC_MQTT_DBG_ERROR(("Deserialized Publish info is NULL"));
            return;
        }
        /* Handle incoming publish. */
        handle_incoming_publish( deserialized_info->pPublishInfo, packet_identifier );
    }
    else
    {
        /* Handle other packets. */
        switch( packet_info->type )
        {
            case MQTT_PACKET_TYPE_SUBACK:

                /* A SUBACK from the broker, containing the server response to our subscription request, has been received.
                 * It contains the status code indicating server approval/rejection for the subscription to the single topic
                 * requested. The SUBACK will be parsed to obtain the status code, and this status code will be stored in global
                 * variable mqtt_sub_ack_status. */
                update_sub_ack_status( packet_info );

                /* Check status of the subscription request. If mqtt_sub_ack_status does not indicate
                 * server refusal of the request (MQTTSubAckFailure), it contains the QoS level granted
                 * by the server, indicating a successful subscription attempt. */
                if( mqtt_sub_ack_status != MQTTSubAckFailure )
                {
                    RNC_MQTT_DBG_INFO( ( "Subscribed to the topic %.*s. with maximum QoS %u.",
                               mqtt_session.topic_filter[0].topic_name_len,
                               mqtt_session.topic_filter[0].topic_name,
                               mqtt_sub_ack_status ) );
                }

                /* Make sure ACK packet identifier matches with Request packet identifier. */
                if( mqtt_subscribe_packet_identifier != packet_identifier )
                {
                    RNC_MQTT_DBG_ERROR( ( "Mismatch Packet Identifier Stored %d, Rec %d.",mqtt_subscribe_packet_identifier, packet_identifier) );
                }
                break;

            case MQTT_PACKET_TYPE_UNSUBACK:
                RNC_MQTT_DBG_INFO( ( "Unsubscribed from the topic %.*s.",
                           mqtt_session.topic_filter[0].topic_name_len,
                           mqtt_session.topic_filter[0].topic_name ) );
                /* Make sure ACK packet identifier matches with Request packet identifier. */
                if( mqtt_unsubscribe_packet_identifier != packet_identifier )
                {
                    RNC_MQTT_DBG_ERROR( ( "Mistmatch Packet Identifier Stored %d, Rec %d.",mqtt_unsubscribe_packet_identifier, packet_identifier) );
                }
                break;

            case MQTT_PACKET_TYPE_PINGRESP:

                /* Nothing to be done from application as library handles PINGRESP. */
                RNC_MQTT_DBG_WARN( ( "PINGRESP should not be handled by the application "
                           "callback when using MQTT_ProcessLoop." ) );
                break;

            case MQTT_PACKET_TYPE_PUBREC:
                RNC_MQTT_DBG_INFO( ( "PUBREC received for packet id %u.", packet_identifier ) );
                /* TODO:: Mark that publish packet when a PUBREC is received. */
                break;

            case MQTT_PACKET_TYPE_PUBREL:
                /* Nothing to be done from application as library handles PUBREL. */
                RNC_MQTT_DBG_INFO( ( "PUBREL received for packet id %u.",packet_identifier ) );
                break;

            case MQTT_PACKET_TYPE_PUBCOMP:

                /* Nothing to be done from application as library handles
                 * PUBCOMP. */
                RNC_MQTT_DBG_INFO( ( "PUBCOMP received for packet id %u.", packet_identifier ) );
                break;

            case MQTT_PACKET_TYPE_PUBACK:
                RNC_MQTT_DBG_INFO( ( "PUBACK received for packet id %u Status %d.", packet_identifier, mqtt_publish_ack_received ) );
                mqtt_publish_ack_received = true;
                break;

            /* Any other packet type is invalid. */
            default:
                RNC_MQTT_DBG_ERROR( ( "Unknown packet type received:(%02x).", packet_info->type ) );
                break;
        }
    }
}

static RNC_MQTT_STATUS allocate_mqtt_connection_param(RNC_MQTT_CONN_PARAM *mqtt_conn_info,
                                        RNC_MQTT_TOPIC *topic_filter_info,uint8_t num_topic_filter)
{
   RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
   int count = 0;
   DIAG_DECLARE_FUNCTION("allocate_mqtt_connection_param");

   do
   {
       if(mqtt_conn_info == NULL || topic_filter_info == NULL ||mqtt_conn_info->server_info.url == NULL ||
             mqtt_conn_info->client_identifier == NULL ||topic_filter_info->topic_name == NULL
             || num_topic_filter > RNC_MQTT_MAX_TOPIC_FILTER)
       {
           RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param  NULL parameter"));
           break;
       }
       /*copy server information*/
       mqtt_session.mqtt_server_info.pHostName = (const char*)mqtt_malloc((size_t)mqtt_conn_info->server_info.url_len);
       if(mqtt_session.mqtt_server_info.pHostName == NULL)
       {
           RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed for hostname"));
           status = RNC_MQTT_NOMEMORY;
           break;
       }
       memcpy((void*)mqtt_session.mqtt_server_info.pHostName, (const void*)mqtt_conn_info->server_info.url, (size_t)mqtt_conn_info->server_info.url_len);
       mqtt_session.mqtt_server_info.port = mqtt_conn_info->server_info.port;
       mqtt_session.mqtt_server_info.hostNameLength = strlen(mqtt_session.mqtt_server_info.pHostName);
       RNC_MQTT_DBG_INFO(("Server Url [%s] port=%d",mqtt_session.mqtt_server_info.pHostName, mqtt_session.mqtt_server_info.port ));

       RNC_MQTT_DBG_INFO(("tls info len [%d] [%d] [%d] \n",mqtt_conn_info->tls_info.client_ca_len,
                    mqtt_conn_info->tls_info.private_key_len, mqtt_conn_info->tls_info.root_ca_len));

       if(mqtt_conn_info->tls_info.root_ca_len != 0 && mqtt_conn_info->tls_info.root_ca != NULL)
       {
           mqtt_session.mqtt_openssl_credentials.pRootCaPath =  mqtt_malloc(mqtt_conn_info->tls_info.root_ca_len);
           if(mqtt_session.mqtt_openssl_credentials.pRootCaPath == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.mqtt_openssl_credentials.pRootCaPath, mqtt_conn_info->tls_info.root_ca, mqtt_conn_info->tls_info.root_ca_len);
       }
       if(mqtt_conn_info->tls_info.private_key_len != 0 && mqtt_conn_info->tls_info.private_key != NULL)
       {
           mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath = mqtt_malloc(mqtt_conn_info->tls_info.private_key_len);
           if(mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath, mqtt_conn_info->tls_info.private_key, mqtt_conn_info->tls_info.private_key_len);
       }
       if(mqtt_conn_info->tls_info.client_ca_len != 0 && mqtt_conn_info->tls_info.client_ca != NULL)
       {
           mqtt_session.mqtt_openssl_credentials.pClientCertPath = mqtt_malloc(mqtt_conn_info->tls_info.client_ca_len);
           if(mqtt_session.mqtt_openssl_credentials.pClientCertPath == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.mqtt_openssl_credentials.pClientCertPath, mqtt_conn_info->tls_info.client_ca, mqtt_conn_info->tls_info.client_ca_len);
       }
       if(mqtt_conn_info->tls_info.user_name_len != 0 && mqtt_conn_info->tls_info.user_name != NULL)
       {
           mqtt_session.mqtt_connect_info.pUserName = mqtt_malloc(mqtt_conn_info->tls_info.user_name_len);
           if(mqtt_session.mqtt_connect_info.pUserName == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.mqtt_connect_info.pUserName, mqtt_conn_info->tls_info.user_name, mqtt_conn_info->tls_info.user_name_len);
       }
       if(mqtt_conn_info->tls_info.password_len != 0 && mqtt_conn_info->tls_info.password != NULL)
       {
           mqtt_session.mqtt_connect_info.pPassword = mqtt_malloc(mqtt_conn_info->tls_info.password_len);
           if(mqtt_session.mqtt_connect_info.pPassword == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.mqtt_connect_info.pPassword, mqtt_conn_info->tls_info.password, mqtt_conn_info->tls_info.password_len);
       }

       mqtt_session.mqtt_openssl_credentials.sniHostName = mqtt_session.mqtt_server_info.pHostName;
       mqtt_session.mqtt_openssl_credentials.pAlpnProtos = RNC_MQTT_TLS_AUTHENTICATION_INITIALIZER;
       mqtt_session.mqtt_openssl_credentials.alpnProtosLen = ( ( uint32_t ) ( sizeof( RNC_MQTT_TLS_AUTHENTICATION_INITIALIZER ) - 1 ) );
       mqtt_session.mqtt_openssl_credentials.maxFragmentLength = 0;

       mqtt_session.mqtt_connect_info.pClientIdentifier = (const char*) mqtt_malloc(mqtt_conn_info->client_identifier_len);
       if(mqtt_session.mqtt_connect_info.pClientIdentifier == NULL)
       {
           RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed"));
           status = RNC_MQTT_NOMEMORY;
           break;
       }
       memcpy((void*)mqtt_session.mqtt_connect_info.pClientIdentifier, (const void*)mqtt_conn_info->client_identifier, (size_t)mqtt_conn_info->client_identifier_len);
       mqtt_session.mqtt_connect_info.clientIdentifierLength = (uint16_t)mqtt_conn_info->client_identifier_len;

       /*Cache topic filter details*/
       for(count = 0;count < num_topic_filter;++count)
       {
           mqtt_session.topic_filter[count].topic_name = (char *)mqtt_malloc((size_t)topic_filter_info[count].topic_name_len);
           if(mqtt_session.topic_filter[count].topic_name == NULL)
           {
               RNC_MQTT_DBG_ERROR(("allocate_mqtt_connection_param malloc failed for topic"));
               status = RNC_MQTT_NOMEMORY;
               break;
           }
           memcpy((void*)mqtt_session.topic_filter[count].topic_name,  (const void*)topic_filter_info[count].topic_name, (size_t)topic_filter_info[count].topic_name_len);
           mqtt_session.topic_filter[count].topic_name_len = topic_filter_info[count].topic_name_len;
       }
       mqtt_session.topic_filter_num = num_topic_filter;
       status=RNC_MQTT_SUCCESS;
   }while(0);

   RNC_MQTT_DBG_INFO(("allocate_mqtt_connection_param status =%d\n",status));
   return status;
}

static void free_connection_param(void)
{
    int count = -1;

    DIAG_DECLARE_FUNCTION("free_connection_param");

    if(mqtt_session.mqtt_server_info.pHostName !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_server_info.pHostName);
        mqtt_session.mqtt_server_info.pHostName = NULL;
    }
    if(mqtt_session.mqtt_openssl_credentials.pRootCaPath !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_openssl_credentials.pRootCaPath);
        mqtt_session.mqtt_openssl_credentials.pRootCaPath = NULL;
    }
    if(mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath);
        mqtt_session.mqtt_openssl_credentials.pPrivateKeyPath = NULL;
    }
    if(mqtt_session.mqtt_openssl_credentials.pClientCertPath !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_openssl_credentials.pClientCertPath);
        mqtt_session.mqtt_openssl_credentials.pClientCertPath = NULL;
    }
    if(mqtt_session.mqtt_connect_info.pClientIdentifier !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_connect_info.pClientIdentifier);
        mqtt_session.mqtt_connect_info.pClientIdentifier = NULL;
    }
    if(mqtt_session.mqtt_connect_info.pUserName !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_connect_info.pUserName);
        mqtt_session.mqtt_connect_info.pUserName = NULL;
    }
    if(mqtt_session.mqtt_connect_info.pPassword !=NULL)
    {
        mqtt_free((void*)mqtt_session.mqtt_connect_info.pPassword);
        mqtt_session.mqtt_connect_info.pPassword = NULL;
    }

    for(count = 0;count < mqtt_session.topic_filter_num; ++count)
    {
        if(mqtt_session.topic_filter[count].topic_name != NULL)
        {
            mqtt_free((void*)mqtt_session.topic_filter[count].topic_name);
            mqtt_session.topic_filter[count].topic_name = NULL;
        }
    }
    /* TODO: WillInfo */
}

static void free_subscription_param(int count)
{
    DIAG_DECLARE_FUNCTION("free_subscription_param");

    RNC_MQTT_DBG_INFO(("SubscriptionParam free count=%d",count));
    if(mqtt_session.client_subscription[count].topic.topic_name != NULL)
    {
        mqtt_free(mqtt_session.client_subscription[count].topic.topic_name);
        mqtt_session.client_subscription[count].topic.topic_name = NULL;
    }
    mqtt_session.client_subscription[count].callback = NULL;
}

static RNC_MQTT_STATUS subscribe_topic(void)
{
   RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
   int count = -1;
   MQTTStatus_t mqtt_status;
   MQTTSubscribeInfo_t subscription_list[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM]={{0}};

   DIAG_DECLARE_FUNCTION("RNC_MQTT_SubscribeTopic");

   if(mqtt_session.topic_filter_num == 0)
   {
       RNC_MQTT_DBG_ERROR(("RNC_MQTT_SubscribeTopic number of topic filter is 0"));
       return RNC_MQTT_ERROR;
   }
   for(count = 0;count < mqtt_session.topic_filter_num;++count)
   {
       subscription_list[count].qos = RNC_MQTT_QOS_LEVEL;
       subscription_list[count].pTopicFilter = mqtt_session.topic_filter[count].topic_name;
       subscription_list[count].topicFilterLength = mqtt_session.topic_filter[count].topic_name_len;
       RNC_MQTT_DBG_ERROR(("SUBSCRIBE list for topic [%d] %.*s to broker.", count,
                                   mqtt_session.topic_filter[count].topic_name_len,
                                   mqtt_session.topic_filter[count].topic_name ) );
   }

   /* Generate packet identifier for the SUBSCRIBE packet. */
   mqtt_subscribe_packet_identifier = MQTT_GetPacketId( &mqtt_session.mqtt_context );

   /* Send SUBSCRIBE packet. */
    mqtt_status = MQTT_Subscribe( &mqtt_session.mqtt_context,
                                 &subscription_list[0],
                                 (size_t)mqtt_session.topic_filter_num,
                                 mqtt_subscribe_packet_identifier );

   if( mqtt_status != MQTTSuccess )
   {
       RNC_MQTT_DBG_ERROR(("Failed to send SUBSCRIBE packet to broker with error = %s.", MQTT_Status_strerror( mqtt_status )));
   }
   else
   {
       RNC_MQTT_DBG_INFO(("SUBSCRIBE sent for topic to broker.") );
       rnc_status = RNC_MQTT_SUCCESS;
   }
   /* Process incoming packet from the broker. Acknowledgment for subscription ( SUBACK ) will be received
      here. However after sending the subscribe, the client may receive a publish before it receives a
      subscribe ack. Since there is no usecase when we will be subscribing to the topic to which no one
      is publishing, probability of receiving publish message before subscribe ack is zero; but application
      must be ready to receive any packet. We use MQTT_ProcessLoop to receive packet from network. */
   mqtt_status = MQTT_ProcessLoop( &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );
   if( mqtt_status != MQTTSuccess )
   {
       RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.", MQTT_Status_strerror( mqtt_status ) ) );
       rnc_status = RNC_MQTT_ERROR;
   }

   /* Check if recent subscription request has been rejected. mqtt_sub_ack_status is updated
     * in event_callback to reflect the status of the SUBACK sent by the broker. */
   if( ( mqtt_status != MQTTSuccess ) && ( mqtt_sub_ack_status == MQTTSubAckFailure ) )
   {
       /* If server rejected the subscription request, attempt to resubscribe to topic. Attempts are made according
          to the exponential backoff retry strategy implemented in retryUtils. */
       RNC_MQTT_DBG_ERROR( ( "Server rejected initial subscription request. Attempting to re-subscribe to topic.") );
       mqtt_status = handle_resubscribe();
       if( mqtt_status != MQTTSuccess )
       {
           rnc_status = RNC_MQTT_ERROR;
       }
   }
   return rnc_status;
}

static RNC_MQTT_STATUS handle_resubscribe( void )
{
    MQTTStatus_t mqtt_status;
    BackoffAlgorithmStatus_t backoff_algo_status = BackoffAlgorithmSuccess;
    BackoffAlgorithmContext_t retry_params;
    uint16_t next_retry_back_off = 0U;
    int count = -1;
    MQTTSubscribeInfo_t subscription_list[RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM]={{0}};

    DIAG_DECLARE_FUNCTION("handle_resubscribe");

    for(count = 0;count < mqtt_session.topic_filter_num;++count)
    {
       subscription_list[count].qos = RNC_MQTT_QOS_LEVEL;
       subscription_list[count].pTopicFilter = mqtt_session.topic_filter[count].topic_name;
       subscription_list[count].topicFilterLength = mqtt_session.topic_filter[count].topic_name_len;
    }
    /* Initialize retry attempts and interval. */
    BackoffAlgorithm_InitializeParams( &retry_params,
                                       RNC_MQTT_CONNECTION_RETRY_BACKOFF_BASE_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS );

    do
    {
        /* Send SUBSCRIBE packet again. Reusing the value specified in mqtt_subscribe_packet_identifier is
           acceptable here because this function is entered only after the receipt of a SUBACK, at which point
           its associated packet id is free to use. */
        mqtt_status = MQTT_Subscribe( &mqtt_session.mqtt_context,
                                      &subscription_list[0],
                                      (size_t)mqtt_session.topic_filter_num,
                                      mqtt_subscribe_packet_identifier );
        if( mqtt_status != MQTTSuccess )
        {
            RNC_MQTT_DBG_ERROR( ( "Failed to send RE-SUBSCRIBE packet to broker with error = %s.",
                        MQTT_Status_strerror( mqtt_status ) ) );
            break;
        }

        RNC_MQTT_DBG_INFO( ( "RE-SUBSCRIBE sent for topic to broker." ) );

        /* Process incoming packet. */
        mqtt_status = MQTT_ProcessLoop(  &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );

        if( mqtt_status != MQTTSuccess )
        {
            RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.",
                        MQTT_Status_strerror( mqtt_status ) ) );
            break;
        }

        /* Check if recent subscription request has been rejected. mqtt_sub_ack_status is updated in eventCallback
           to reflect the status of the SUBACK sent by the broker. It represents either the QoS level granted by
           the server upon subscription, or acknowledgement of server rejection of the subscription request. */
        if( mqtt_sub_ack_status == MQTTSubAckFailure )
        {
            /* Generate a random number and get back-off value (in milliseconds) for the next re-subscribe attempt. */
            backoff_algo_status = BackoffAlgorithm_GetNextBackoff( &retry_params, generateRandomNumber(), &next_retry_back_off );

            if( backoff_algo_status == BackoffAlgorithmRetriesExhausted )
            {
                RNC_MQTT_DBG_ERROR( ( "Server rejected subscription request, all attempts exhausted." ) );
            }
            else if( backoff_algo_status == BackoffAlgorithmSuccess )
            {
                RNC_MQTT_DBG_WARN( ( "Server rejected subscription request. Retrying connection after %hu ms backoff.",
                                   ( unsigned short ) next_retry_back_off ) );
                Clock_SleepMs( next_retry_back_off );
            }
        }
    } while( ( mqtt_sub_ack_status == MQTTSubAckFailure ) && ( backoff_algo_status == BackoffAlgorithmSuccess ) );

    return mqtt_status;
}

static RNC_MQTT_STATUS handle_topic_resubscribe(MQTTSubscribeInfo_t *subscription, size_t no_of_topics)
{
    MQTTStatus_t mqtt_status;
    BackoffAlgorithmStatus_t backoff_algo_status = BackoffAlgorithmSuccess;
    BackoffAlgorithmContext_t retry_params;
    uint16_t next_retry_back_off = 0U;

    DIAG_DECLARE_FUNCTION("handle_topic_resubscribe");

    /* Initialize retry attempts and interval. */
    BackoffAlgorithm_InitializeParams( &retry_params,
                                       RNC_MQTT_CONNECTION_RETRY_BACKOFF_BASE_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS );

    do
    {
        /* Send SUBSCRIBE packet again. Reusing the value specified in mqtt_subscribe_packet_identifier is
           acceptable here because this function is entered only after the receipt of a SUBACK, at which point
           its associated packet id is free to use. */
        mqtt_status = MQTT_Subscribe( &mqtt_session.mqtt_context,
                                      subscription,
                                      no_of_topics,
                                      mqtt_subscribe_packet_identifier );
        if( mqtt_status != MQTTSuccess )
        {
            RNC_MQTT_DBG_ERROR( ( "Failed to send RE-SUBSCRIBE packet to broker with error = %s.",
                        MQTT_Status_strerror( mqtt_status ) ) );
            break;
        }

        RNC_MQTT_DBG_INFO( ( "RE-SUBSCRIBE sent for topic to broker." ) );

        /* Process incoming packet. */
        mqtt_status = MQTT_ProcessLoop(  &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );

        if( mqtt_status != MQTTSuccess )
        {
            RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.",
                        MQTT_Status_strerror( mqtt_status ) ) );
            break;
        }

        /* Check if recent subscription request has been rejected. mqtt_sub_ack_status is updated in eventCallback
           to reflect the status of the SUBACK sent by the broker. It represents either the QoS level granted by
           the server upon subscription, or acknowledgement of server rejection of the subscription request. */
        if( mqtt_sub_ack_status == MQTTSubAckFailure )
        {
            /* Generate a random number and get back-off value (in milliseconds) for the next re-subscribe attempt. */
            backoff_algo_status = BackoffAlgorithm_GetNextBackoff( &retry_params, generateRandomNumber(), &next_retry_back_off );

            if( backoff_algo_status == BackoffAlgorithmRetriesExhausted )
            {
                RNC_MQTT_DBG_ERROR( ( "Server rejected subscription request, all attempts exhausted." ) );
            }
            else if( backoff_algo_status == BackoffAlgorithmSuccess )
            {
                RNC_MQTT_DBG_WARN( ( "Server rejected subscription request. Retrying connection after %hu ms backoff.",
                                   ( unsigned short ) next_retry_back_off ) );
                Clock_SleepMs( next_retry_back_off );
            }
        }
    } while( ( mqtt_sub_ack_status == MQTTSubAckFailure ) && ( backoff_algo_status == BackoffAlgorithmSuccess ) );

    return mqtt_status;
}


static RNC_MQTT_STATUS mqtt_connect(void)
{
   RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
   MQTTStatus_t mqtt_status;
   OpensslStatus_t openssl_status = OPENSSL_SUCCESS;
   bool create_clean_session = false, broker_session = false;

   DIAG_DECLARE_FUNCTION("mqtt_connect");

   openssl_status = Openssl_Connect( &mqtt_session.mqtt_network_context,
                                 &mqtt_session.mqtt_server_info,
                                 &mqtt_session.mqtt_openssl_credentials,
                                 RNC_MQTT_TRANSPORT_SEND_RECV_TIMEOUT_MS,
                                 RNC_MQTT_TRANSPORT_SEND_RECV_TIMEOUT_MS );
   RNC_MQTT_DBG_INFO(("mqtt_connect openssl_status = %d\n",openssl_status));

   if( openssl_status == OPENSSL_SUCCESS )
   {
       /* A clean MQTT session needs to be created, if there is no session saved in this MQTT client. */
       create_clean_session = ( mqtt_client_session_present == true ) ? false : true;

       /* Sends an MQTT Connect packet using the established TLS session, then waits for connection acknowledgment (CONNACK) packet. */
       mqtt_session.mqtt_connect_info.cleanSession = create_clean_session;
       mqtt_session.mqtt_connect_info.keepAliveSeconds = RNC_MQTT_KEEP_ALIVE_TIME;

       /* Send MQTT CONNECT packet to broker. */
       mqtt_status = MQTT_Connect( &mqtt_session.mqtt_context, &mqtt_session.mqtt_connect_info, NULL, RNC_MQTT_CONNACK_RECV_TIMEOUT_MS, &broker_session);
       if( mqtt_status != MQTTSuccess )
       {
           RNC_MQTT_DBG_ERROR(("Connection with MQTT broker failed with status %s.", MQTT_Status_strerror( mqtt_status ) ));
           Openssl_Disconnect(&mqtt_session.mqtt_network_context);
           mqtt_session.mqtt_connection_status = RNC_MQTT_CONNECTION_ERROR;
       }
       else
       {
           RNC_MQTT_DBG_ERROR(("MQTT connection successfully established with broker."));
           mqtt_client_session_present = true;
           mqtt_session.mqtt_connection_status = RNC_MQTT_CONNECTION_ESTABLLISHED;
           rnc_status = RNC_MQTT_SUCCESS;
       }
   }

   return rnc_status;
}

static RNC_MQTT_STATUS handle_reconnect( void )
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    BackoffAlgorithmContext_t reconnect_params;
    BackoffAlgorithmStatus_t backoff_algo_status = BackoffAlgorithmSuccess;
    uint16_t next_retry_back_off = 0U;

    DIAG_DECLARE_FUNCTION("handle_reconnect");

    /* Initialize reconnect attempts and interval */
    BackoffAlgorithm_InitializeParams( &reconnect_params,
                                       RNC_MQTT_CONNECTION_RETRY_BACKOFF_BASE_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS,
                                       RNC_MQTT_CONNECTION_RETRY_MAX_ATTEMPTS );
    /* Attempt to connect to MQTT broker. If connection fails, retry after a timeout. Timeout value
       will exponentially increase till maximum attempts are reached. */
    do
    {
        rnc_status = mqtt_connect();
        if( rnc_status != RNC_MQTT_SUCCESS )
        {
            /* Generate a random number and get back-off value (in milliseconds) for the next connection retry. */
            backoff_algo_status = BackoffAlgorithm_GetNextBackoff( &reconnect_params, generateRandomNumber(), &next_retry_back_off );

            if( backoff_algo_status == BackoffAlgorithmRetriesExhausted )
            {
                LogError( ( "Connection to the broker failed, all attempts exhausted." ) );
                rnc_status = RNC_MQTT_ERROR;
            }
            else if( backoff_algo_status == BackoffAlgorithmSuccess )
            {
                LogWarn( ( "Connection to the broker failed. Retrying connection after %hu ms backoff.",
                           ( unsigned short ) next_retry_back_off ) );
                Clock_SleepMs( next_retry_back_off );
            }
        }
    }while( ( rnc_status != RNC_MQTT_SUCCESS ) && ( backoff_algo_status == BackoffAlgorithmSuccess ) );

    return rnc_status;
}

void RNC_MQTT_Init(void)
{
    uint32_t rnc_mqtt_logging_id = RNC_MQTT_COMP_ID;
    int count= -1;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Init");
    do
    {
        if(mqtt_initialized == true)
        {
            RNC_MQTT_DBG_ERROR(("RNC_MQTT_Init already initialized"));
            break;
        }
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            RNC_MQTT_DBG_ERROR(("DIAG_LOG_Init Failed"));
            break;
        }
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment((const char*)"MQTT client",0U, NULL, &rnc_mqtt_logging_id ))
        {
            RNC_MQTT_DBG_ERROR(("DIAG_LOG_RegisterTraceSegment Failed"));
        }

        f_rnc_mqtt_logging_id = (uint8_t)rnc_mqtt_logging_id;
        (void)DIAG_LOG_FormatTraceSegment(f_rnc_mqtt_logging_id, "", "","%p %t %f@%l");

        mqtt_session.topic_filter_num=0;
        for(count = 0; count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
        {
            mqtt_session.client_subscription[count].callback=NULL;
            mqtt_session.client_subscription[count].topic.topic_name=NULL;
            mqtt_session.topic_filter[count].topic_name=NULL;
        }

        mqtt_session.mqtt_connection_status = RNC_MQTT_CONNECTION_INIT;
        mqtt_initialized = true;
        RNC_MQTT_DBG_INFO(("RNC_MQTT_Init Initialized succesfully" ));
    }while(0);
}

RNC_MQTT_STATUS RNC_MQTT_EstablishMqttConnection(RNC_MQTT_CONN_PARAM *mqtt_conn_info,
                                    RNC_MQTT_TOPIC *topic_filter_name,uint8_t topic_filter_num)
{
   RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
   int count = -1;
   MQTTStatus_t mqtt_status;
   MQTTFixedBuffer_t networkBuffer = {0};
   TransportInterface_t transport = {0};

   DIAG_DECLARE_FUNCTION("RNC_MQTT_EstablishMqttConnection");

   do
   {
       if(mqtt_session.mqtt_connection_status == RNC_MQTT_CONNECTION_ESTABLLISHED)
       {
           RNC_MQTT_DBG_WARN(("RNC_MQTT_EstablishMqttConnection connection already initialized\n"));
           status = RNC_MQTT_SUCCESS;
           break;
       }
       /* if we've previously been connected, we may need to free connection parameters */
       if(mqtt_session.mqtt_connection_status == RNC_MQTT_CONNECTION_DISCONNECTED_ERROR)
       {
           RNC_MQTT_DBG_INFO(("TODO:: RNC_MQTT_EstablishMqttConnection destroying previous connection\n"));
           /* this will also set the connection status to RNC_MQTT_CONNECTION_DISCONNECTED */
       }
       if(mqtt_session.mqtt_connection_status == RNC_MQTT_CONNECTION_DISCONNECTED)
       {
           RNC_MQTT_DBG_INFO(("TODO:RNC_MQTT_EstablishMqttConnection freeing previous connection\n"));
       }

       /* Set the pParams member of the network context with desired transport. */
       mqtt_session.mqtt_network_context.pParams = &mqtt_session.mqtt_openssl_params;

       /* Fill in TransportInterface send and receive function pointers. TCP sockets are used to send and receive data
         from network. Network context is SSL context for OpenSSL.*/
       transport.pNetworkContext = &mqtt_session.mqtt_network_context;
       transport.send = Openssl_Send;
       transport.recv = Openssl_Recv;

       /* Fill the values for network buffer. */
       networkBuffer.pBuffer = mqtt_network_buffer;
       networkBuffer.size = RNC_MQTT_NETWORK_BUFFER_SIZE;

       /* Initialize MQTT library. */
       mqtt_status = MQTT_Init( &mqtt_session.mqtt_context,
                           &transport,
                           Clock_GetTimeMs,
                           event_callback,
                           &networkBuffer );
       if( mqtt_status != MQTTSuccess )
       {
           RNC_MQTT_DBG_ERROR( ( "MQTT init failed: Status = %s.", MQTT_Status_strerror( mqtt_status ) ) );
           mqtt_session.mqtt_connection_status = RNC_MQTT_CONNECTION_ERROR;
           break;
       }

       status = allocate_mqtt_connection_param(mqtt_conn_info, topic_filter_name, topic_filter_num);
       if(status != RNC_MQTT_SUCCESS)
       {
           for(count=0;count<RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM;++count)
           {
               free_subscription_param(count);
           }
           free_connection_param();
           RNC_MQTT_DBG_ERROR(("RNC_MQTT_EstablishMqttConnection Failed to allocate memory status = %d\n",status));
           break;
       }
       status = mqtt_connect();
       if(status != RNC_MQTT_SUCCESS)
       {
           RNC_MQTT_DBG_ERROR(("RNC_MQTT_EstablishMqttConnection Failed to connect status %d\n ",status));
           status = handle_reconnect();
           if(status != RNC_MQTT_SUCCESS)
           {
               RNC_MQTT_DBG_ERROR(("RNC_MQTT_EstablishMqttConnection Failed to reconnect status %d\n ",status));
               /* Don't do cleanup here as retry attempt require these infos */
               break;
           }
       }
       status = subscribe_topic();
       if(status != RNC_MQTT_SUCCESS)
       {
           RNC_MQTT_DBG_ERROR(("RNC_MQTT_EstablishMqttConnection Faied to subscribe to topic status %d\n ",status));
           /* Don't do cleanup here as retry attempt require these infos */
           break;
       }
       status = RNC_MQTT_SUCCESS;
   }while(0);

   RNC_MQTT_DBG_INFO(("RNC_MQTT_EstablishMqttConnection status=%d\n",status));

   return status;
}

RNC_MQTT_STATUS RNC_MQTT_RegisterTopicSubscription(RNC_MQTT_SUBCRIPTION_INFO *subs_info)
{
    RNC_MQTT_STATUS status = RNC_MQTT_ERROR;
    int free_slot = -1, count = -1;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_RegisterTopicSubscription");
    if(subs_info == NULL)
    {
       RNC_MQTT_DBG_ERROR(("RNC_MQTT_RegisterTopicSubscription subscriber information is NULL"));
       return status;
    }

    for(count = 0;count < RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM; ++count)
    {
       /*Assuming every client will subscribe to differnt topic*/
       if(mqtt_session.client_subscription[count].callback == NULL)
       {
           free_slot = count;
           break;
       }
    }
    if(free_slot==-1)
    {
       RNC_MQTT_DBG_WARN(("No Free Slot Avaiable "));
    }
    else
    {
       RNC_MQTT_DBG_INFO(("free slot count=%d\n",free_slot));
       mqtt_session.client_subscription[free_slot].topic.topic_name = mqtt_malloc(subs_info->topic.topic_name_len);
       if(mqtt_session.client_subscription[free_slot].topic.topic_name != NULL)
       {
           memcpy(mqtt_session.client_subscription[free_slot].topic.topic_name, subs_info->topic.topic_name, subs_info->topic.topic_name_len);
           mqtt_session.client_subscription[free_slot].callback = subs_info->callback;
           status = RNC_MQTT_SUCCESS;
       }
       else
       {
           RNC_MQTT_DBG_ERROR(("Memory allocation failed"));
           status = RNC_MQTT_NOMEMORY;
       }
    }
    RNC_MQTT_DBG_INFO(("RNC_MQTT_RegisterTopicSubscription status %d",status));
    return status;
}

RNC_MQTT_STATUS RNC_MQTT_SubscribeTopic(RNC_MQTT_SUBCRIPTION_INFO *topic_info)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    MQTTStatus_t mqtt_status;
    MQTTSubscribeInfo_t subscription = {0};

    DIAG_DECLARE_FUNCTION("RNC_MQTT_SubscribeTopic");

    if(mqtt_session.mqtt_connection_status != RNC_MQTT_CONNECTION_ESTABLLISHED)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_ProcessLoop connection is not established"));
        return RNC_MQTT_ERROR;
    }
    subscription.qos = RNC_MQTT_QOS_LEVEL;
    subscription.pTopicFilter = topic_info->topic.topic_name;
    subscription.topicFilterLength = topic_info->topic.topic_name_len;
    RNC_MQTT_DBG_INFO(("SUBSCRIBE list for topic  %.*s to broker.", subscription.topicFilterLength, subscription.pTopicFilter) );

   /* Generate packet identifier for the SUBSCRIBE packet. */
   mqtt_subscribe_packet_identifier = MQTT_GetPacketId( &mqtt_session.mqtt_context );

   /* Send SUBSCRIBE packet. */
    mqtt_status = MQTT_Subscribe( &mqtt_session.mqtt_context,
                                 &subscription,
                                 (size_t) 1,
                                 (uint16_t)mqtt_subscribe_packet_identifier );

   if( mqtt_status != MQTTSuccess )
   {
       RNC_MQTT_DBG_ERROR(("Failed to send SUBSCRIBE packet to broker with error = %s.", MQTT_Status_strerror( mqtt_status )));
   }
   else
   {
       RNC_MQTT_DBG_INFO(("SUBSCRIBE sent for topic to broker.") );
       rnc_status = RNC_MQTT_SUCCESS;
   }
   /* Process incoming packet from the broker. Acknowledgment for subscription ( SUBACK ) will be received
      here. However after sending the subscribe, the client may receive a publish before it receives a
      subscribe ack. Since there is no usecase when we will be subscribing to the topic to which no one
      is publishing, probability of receiving publish message before subscribe ack is zero; but application
      must be ready to receive any packet. We use MQTT_ProcessLoop to receive packet from network. */
   mqtt_status = MQTT_ProcessLoop( &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );
   if( mqtt_status != MQTTSuccess )
   {
       RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.", MQTT_Status_strerror( mqtt_status ) ) );
       rnc_status = RNC_MQTT_ERROR;
   }

   /* Check if recent subscription request has been rejected. mqtt_sub_ack_status is updated
     * in event_callback to reflect the status of the SUBACK sent by the broker. */
   if( ( mqtt_status != MQTTSuccess ) && ( mqtt_sub_ack_status == MQTTSubAckFailure ) )
   {
       /* If server rejected the subscription request, attempt to resubscribe to topic. Attempts are made according
          to the exponential backoff retry strategy implemented in retryUtils. */
       RNC_MQTT_DBG_ERROR( ( "Server rejected initial subscription request. Attempting to re-subscribe to topic.") );
       mqtt_status = handle_topic_resubscribe(&subscription, (size_t)1);
       if( mqtt_status != MQTTSuccess )
       {
           rnc_status = RNC_MQTT_ERROR;
       }
   }
   return rnc_status;
}

RNC_MQTT_STATUS RNC_MQTT_PublishMsg(RNC_MQTT_PUBLISH_INFO *publish_info)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    MQTTStatus_t mqtt_status = MQTTSuccess;
    PublishPackets_t mqtt_publish_info = { 0 };

    DIAG_DECLARE_FUNCTION("RNC_MQTT_PublishMsg");

    if(publish_info == NULL || publish_info->topic.topic_name == NULL || publish_info->msg_payload.payload == NULL)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_PublishMsg publish info is NULL"));
        return RNC_MQTT_ERROR;
    }
    if(mqtt_session.mqtt_connection_status != RNC_MQTT_CONNECTION_ESTABLLISHED)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_PublishMsg connection is not established"));
        return RNC_MQTT_ERROR;
    }
    /* Check last publish is procesed yet ot not */
    if(!mqtt_publish_ack_received)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_PublishMsg waiting for MQTT_PACKET_TYPE_PUBACK"));
        (void)MQTT_ProcessLoop( &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );
        return RNC_MQTT_ERROR;
    }

    RNC_MQTT_DBG_ERROR( ( "Sending Publish to the MQTT topic %.*s.",
                   publish_info->topic.topic_name_len,
                   publish_info->topic.topic_name ) );
    mqtt_publish_info.pubInfo.qos = RNC_MQTT_QOS_LEVEL;
    mqtt_publish_info.pubInfo.pTopicName = publish_info->topic.topic_name;
    mqtt_publish_info.pubInfo.pTopicName = mqtt_session.topic_filter[0].topic_name;
    mqtt_publish_info.pubInfo.topicNameLength = publish_info->topic.topic_name_len;
    mqtt_publish_info.pubInfo.topicNameLength = strlen(mqtt_session.topic_filter[0].topic_name);
    mqtt_publish_info.pubInfo.pPayload = publish_info->msg_payload.payload;
    mqtt_publish_info.pubInfo.payloadLength = publish_info->msg_payload.payload_len;

    /* Get a new packet id. */
    mqtt_publish_info.packetId = MQTT_GetPacketId( &mqtt_session.mqtt_context );

    /* Send PUBLISH packet. */
    mqtt_status = MQTT_Publish( &mqtt_session.mqtt_context,
                               &mqtt_publish_info.pubInfo,
                               mqtt_publish_info.packetId );

    if( mqtt_status != MQTTSuccess )
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT: Failed to send PUBLISH packet to broker with error = %s.",
                    MQTT_Status_strerror( mqtt_status ) ) );
    }
    else
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT: PUBLISH sent for topic %.*s to broker with packet ID %u.\n\n",
                   publish_info->topic.topic_name_len,
                   publish_info->topic.topic_name,
                   mqtt_publish_info.packetId ) );
        mqtt_publish_ack_received = false;
        rnc_status = RNC_MQTT_SUCCESS;
    }

    /* Calling MQTT_ProcessLoop to process incoming publish echo, since application subscribed to the
       same topic the broker will send publish message back to the application. This function also sends
       ping request to broker if RNC_MQTT_KEEP_ALIVE_TIME  has expired since the last MQTT packet sent
       and receive ping responses. */
     mqtt_status = MQTT_ProcessLoop( &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );

    if( mqtt_status != MQTTSuccess )
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.",
                    MQTT_Status_strerror( mqtt_status ) ) );
        rnc_status = RNC_MQTT_ERROR;
    }
    else
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with success" ) );
    }

    return rnc_status;
}

RNC_MQTT_STATUS RNC_MQTT_ProcessLoop(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;
    MQTTStatus_t mqtt_status = MQTTSuccess;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_ProcessLoop");

    if(mqtt_session.mqtt_connection_status != RNC_MQTT_CONNECTION_ESTABLLISHED)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_ProcessLoop connection is not established"));
        return RNC_MQTT_ERROR;
    }

    /* Calling MQTT_ProcessLoop to process incoming publish echo, since application subscribed to the
       same topic the broker will send publish message back to the application. This function also sends
       ping request to broker if RNC_MQTT_KEEP_ALIVE_TIME  has expired since the last MQTT packet sent
       and receive ping responses. */
     mqtt_status = MQTT_ProcessLoop( &mqtt_session.mqtt_context, RNC_MQTT_PROCESS_LOOP_TIMEOUT_MS );

    if( mqtt_status != MQTTSuccess )
    {
        RNC_MQTT_DBG_ERROR( ( "MQTT_ProcessLoop returned with status = %s.",
                    MQTT_Status_strerror( mqtt_status ) ) );
    }
    else
    {
        rnc_status = RNC_MQTT_SUCCESS;
    }

    return rnc_status;
}

RNC_MQTT_STATUS RNC_MQTT_Retry_Connect(void)
{
    RNC_MQTT_STATUS rnc_status = RNC_MQTT_ERROR;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Retry_Connect");

    MQTT_Disconnect(&mqtt_session.mqtt_context);
    Openssl_Disconnect(&mqtt_session.mqtt_network_context);

    rnc_status = handle_reconnect();

    if(rnc_status != RNC_MQTT_SUCCESS)
    {
        RNC_MQTT_DBG_ERROR(("RNC_MQTT_Retry_Connect Failed to reconnect status %d\n ",rnc_status));
    }
    else
    {
        rnc_status = subscribe_topic();
        if(rnc_status != RNC_MQTT_SUCCESS)
        {
            RNC_MQTT_DBG_ERROR(("RNC_MQTT_Retry_Connect Faied to subscribe to topic status %d\n ",rnc_status));
        }
    }

    return rnc_status;
}

void RNC_MQTT_Term(void)
{
    int count = -1;

    DIAG_DECLARE_FUNCTION("RNC_MQTT_Term");
    if(mqtt_initialized == false)
    {
        RNC_MQTT_DBG_INFO(("MQTT is not initialized"));
    }
    else
    {
        RNC_MQTT_DBG_INFO(("MQTT Terminate: mqtt_connection_status[%d]", mqtt_session.mqtt_connection_status));

        mqtt_client_session_present = false;
        if(mqtt_session.mqtt_connection_status == RNC_MQTT_CONNECTION_ESTABLLISHED)
        {
            MQTT_Disconnect(&mqtt_session.mqtt_context);
            Openssl_Disconnect(&mqtt_session.mqtt_network_context);
        }
        else if (mqtt_session.mqtt_connection_status == RNC_MQTT_CONNECTION_DISCONNECTED_ERROR)
        {
            RNC_MQTT_DBG_INFO(("TODO::OpenSSL connection status?"));
        }
        else
        {
            RNC_MQTT_DBG_INFO(("MQTT connection already destroyed"));
        }
        for(count=0;count<RNC_MQTT_MAX_TOPIC_SUBSCRIPTION_NUM;++count)
        {
            free_subscription_param(count);
        }
        free_connection_param();
        mqtt_session.mqtt_connection_status = RNC_MQTT_CONNECTION_DISCONNECTED;
    }
}

