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
#ifndef RNC_MQTT_INTERFACE_H
#define RNC_MQTT_INTERFACE_H

#ifndef RNC_MQTT_COMP_ID
#define RNC_MQTT_COMP_ID 105  /*To be verified*/
#endif

/*Rnc status add new errors from last as it has 1:1 mapping with Mqtt error*/
typedef enum _system_status
{
    RNC_MQTT_SUCCESS = 0,
    RNC_MQTT_BADPARAMETER,
    RNC_MQTT_NOMEMORY,
    RNC_MQTT_SENDFAILED,
    RNC_MQTT_RECVFAILED,
    RNC_MQTT_BADRESPONSE,
    RNC_MQTT_SERVERREFUSED,
    RNC_MQTT_NODATAAVAILABLE,
    RNC_MQTT_ILLEGALSTATE,
    RNC_MQTT_STATECOLLISION,
    RNC_MQTT_KEEPALIVETIMEOUT,
    RNC_MQTT_NOT_INITIALIZED,
    RNC_MQTT_ERROR
}RNC_MQTT_STATUS;

/*Server information */
typedef struct _rnc_mqtt_server_info
{
    const char *url;      //Null terminated url
    uint16_t url_len;
    uint32_t port;

}RNC_MQTT_SERVER_INFO;

/*TLS credetial information*/
typedef struct _rnc_mqtt_tls_credential
{
    const  char * root_ca;
    size_t  root_ca_len;
    const char  *client_ca;
    size_t  client_ca_len;
    const char * private_key;
    size_t private_key_len;
    const char * user_name;
    size_t user_name_len;
    const char * password;
    size_t password_len;
}RNC_MQTT_TLS_CREDENTIAL;

/*Topic filter name without '#' character or topic name*/
typedef struct _rnc_mqtt_topic
{
    char * topic_name;
    uint16_t topic_name_len;
}RNC_MQTT_TOPIC;

/*Message received from MQTT server in mqtt proocol format
client need to retrived the message from payload*/
typedef struct _rnc_mqtt_msg
{
    const void * payload;
    size_t payload_len;
}RNC_MQTT_MSG;

/*Message to be published to mqtt server*/
typedef struct _rnc_mqtt_publish_info
{
    RNC_MQTT_TOPIC topic;
    RNC_MQTT_MSG   msg_payload;
}RNC_MQTT_PUBLISH_INFO;

typedef struct _rnc_mqtt_conn_param
{
   /*Server  url and port*/
   RNC_MQTT_SERVER_INFO server_info;
   /*TLS credential*/
   RNC_MQTT_TLS_CREDENTIAL  tls_info;
   /*Unique identifier for each STB it can CAstbID or UUID*/
   const char * client_identifier;
   size_t client_identifier_len;
}RNC_MQTT_CONN_PARAM;

/*Call back registered against topic*/
typedef struct _rnc_mqtt_subscription_info
{
    RNC_MQTT_TOPIC topic;
    /*Mqtt lib will free  payload memory ,it is static memory*/
    void ( * callback )( const char *topic_name, size_t topic_len, RNC_MQTT_MSG *msg );
}RNC_MQTT_SUBCRIPTION_INFO;

/*===========================================================================*/
/**  @brief MQTT Library Init
  *
  *  @retval    void
  */
/*===========================================================================*/
void RNC_MQTT_Init(void);

/*===========================================================================*/
/**  @brief MQTT Establish Connection with the broker
  *
  *  @param[in] mqtt_conn_info MQTT pointer containing connection details.
  *  @param[in] topic_filter_name Topic need to be subscribed.
  *  @param[in] topic_filter_num Deserialized iNumber of topics.
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/

RNC_MQTT_STATUS RNC_MQTT_EstablishMqttConnection(RNC_MQTT_CONN_PARAM *mqtt_conn_info,RNC_MQTT_TOPIC *topic_filter_name,uint8_t topic_filter_num);

/*===========================================================================*/
/**  @brief MQTT Topic subscription
  *
  *  @param[in] subs_info   Subscription topic details and the callback function pointer.
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/
RNC_MQTT_STATUS RNC_MQTT_RegisterTopicSubscription(RNC_MQTT_SUBCRIPTION_INFO *subs_info);

/*===========================================================================*/
/**  @brief MQTT Topic subscribe with broker
  *
  *  @param[in] subs_info   Subscription topic details.
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/
RNC_MQTT_STATUS RNC_MQTT_SubscribeTopic(RNC_MQTT_SUBCRIPTION_INFO *topic_info);

/*===========================================================================*/
/**  @brief MQTT publish to the given Topic
  *
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/
RNC_MQTT_STATUS RNC_MQTT_PublishMsg(RNC_MQTT_PUBLISH_INFO *publish_info);

/*===========================================================================*/
/**  @brief MQTT Loop to receive packets from the transport interface. Handles keep alive.
  *
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/
RNC_MQTT_STATUS RNC_MQTT_ProcessLoop(void);

/*===========================================================================*/
/**  @brief MQTT connection retry API which clears the old session and retry connecting again
  *
  *  @retval    RNC_MQTT_SUCCESS    Succesfull case
  *  @retval    RNC_MQTT_ERROR      Failure case
  */
/*===========================================================================*/
RNC_MQTT_STATUS RNC_MQTT_Retry_Connect(void);


/*===========================================================================*/
/**  @brief MQTT Library and allocation cleanup
  *
  *  @retval    void
  */
/*===========================================================================*/
void RNC_MQTT_Term(void);


#endif /* RNC_MQTT_INTERFACE_H */
