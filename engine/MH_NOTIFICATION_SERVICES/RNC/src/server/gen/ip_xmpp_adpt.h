/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef XMPP_ADPT_H_
#define XMPP_ADPT_H_

#include <stdbool.h>
#include "src_adpt_common.h"
#include "rnc_msg.h"
#include "rnc_utils.h"

#include "xcl.h"

#ifdef UPDATE_PANORAMA_SERVERS_PORT
bool IsPanoramaReportingDisabled();
void xmpp_adptr_logout(void);
#endif

/** @brief TMC source adapter main struct. */
typedef struct RNC_XMPP_ADPT_TAG
{
    RNC_MSG_SRC_RECIEVER_CB     cb;
    uint32_t                    user_data;

    RNC_XMPP_CONFIG*            conf;

    char                        *pBroadcaster;
    uint32_t                    connectionManagerRetries;
    uint32_t                    currNumOfRetries;
    RNC_MT_DELAYED_CALL_H       timer_handle;

    bool                        in_message_body_parsing;
    char                        *message_body_parsing_buffer;
    size_t                      message_body_parsing_buffer_len;
    RNC_XMPP_STATE              state;

    bool                        synchronous_term;

    XCL_CONN_HANDLE             conn_handle;
}RNC_XMPP_ADPT;


/** @cond PRIVATE_API */

/*===========================================================================*/
/**  @brief Initialize the XMPP_ADPT module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *  @param[in] cb - callback function for receiving an TMC message .
  *  @param[in] prv_data - caller client private data to be sent back via the callback function.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_XMPP_ADPT_Init(RNC_XMPP_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data);

/*===========================================================================*/
/**  @brief Terminate the XMPP_ADPT module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_XMPP_ADPT_Term(RNC_XMPP_ADPT *this, bool synchronous_term_needs);

/*===========================================================================*/
/**  @brief Handles all the status update of XMPP_ADPT module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *  @param[in] type - The type of update.
  *  @param[in] val - The value according to the type .
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
void RNC_XMPP_ADPT_StatusUpdate(RNC_XMPP_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val);

/*===========================================================================*/
/**  @brief Creates the pubsub node
  *@note need to be called withing the TMC context.
  *
  *  @param[in] nodeName - pubsub node name.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_Createnode(const char *nodeName);

/*===========================================================================*/
/**  @brief Subscribe to the pubsub node
  *@note need to be called withing the TMC context.
  *
  *  @param[in] nodeName - pubsub node name.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_Subscribenode(const char *nodeName);

/*===========================================================================*/
/**  @brief Broadcast/Publish the message to all the subscribed nodes
  *@note need to be called withing the TMC context.
  *
  *  @param[in] nodeName          - pubsub node name.
  *  @param[in] nsName            - namespace name.
  *  @param[in] nsURL             - namespace URL.
  *  @param[in] payloadTitle      - pubsub message title in which message will be sent.
  *  @param[in] messagePayload    - pubsub message payload which need to be sent.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_Publishnode(const char *nodeName, const char *nsName, const char *nsURL, const char *payloadTitle, const char *messagePayload);

/*===========================================================================*/
/**  @brief . Encode the message with ASN and then Based64 and then
..*               Broadcast/Publish the message to all the subscribed nodes
  *@note need to be called withing the TMC context.
  *
  *  @param[in] nodeName          - pubsub node name.
  *  @param[in] nsName            - namespace name.
  *  @param[in] nsURL             - namespace URL.
  *  @param[in] payloadTitle      - pubsub message title in which message will be sent.
  *  @param[in] messagePayload    - pubsub message payload which need to be sent.
    *  @param[in] messageID    -   TMS message target ID, which is part of header when we do ASN encoding.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_PublishnodeWithASNEncoding(const char *nodeName, const char *nsName,
              const char *nsURL, const char *payloadTitle, const char *messagePayload, unsigned long messageID);

/*===========================================================================*/
/**  @brief Handle IP Address update on ip xmpp adaptor.
  *@note need to be called withing the TMC context.
  *
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/

RNC_MSG_STAT RNC_XMPP_ADPT_HandleIPUpdate(void);

/*===========================================================================*/
/**  @brief Method to request Online user list from XMPP Server.
  *@note need to be called withing the TMC context.
  *
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful send request to XMPP Server
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_XMPP_ADPT_RequestOnlineUserList(void);

/*===========================================================================*/
/**  @brief Method to request Online user list from XMPP Server.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] XCL_ONLINE_USER_LIST_RESPONSE_CB   - callback.
  *  @retval    #RNC_MSG_STATUS_OK If successful send request to XMPP Server
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_XMPP_ADPT_RegisterOnlineUserListResponseListener(XCL_ONLINE_USER_LIST_RESPONSE_CB callback);

/*===========================================================================*/
/**  @brief Method to Get XCL Connction Handle.
  *@note need to be called withing the TMC context.
  *
  *
  *  @retval    #XCL_CONN_HANDLE Handle
  */
/*===========================================================================*/
XCL_CONN_HANDLE RNC_XMPP_ADPT_GetXCLConnectionHandle(void);

/*===========================================================================*/
/**  @brief Return the XMPP state according to the RNC_XMPP_STATE.
  *
  *  @param[in]   None
  *
  *  @retval    current xmpp state/RNC_XMPP_STATE_None in case of error.
  */
/*===========================================================================*/
RNC_XMPP_STATE RNC_XMPP_ADPT_GetState(void);

/*===========================================================================*/
/**  @brief Method to Get Gateway server IP address
  *
  *
  *  @retval    System status
  */
/*===========================================================================*/

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
SYSTEM_STATUS RNC_Update_ServerIPAddress(char *server_ip_address);
#endif

#endif /*XMPP_ADPT_H_*/

