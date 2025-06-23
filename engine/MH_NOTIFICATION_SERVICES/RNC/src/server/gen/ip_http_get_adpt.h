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
#ifndef MSG_SRC_HTTPGET_ADPT_H_
#define MSG_SRC_HTTPGET_ADPT_H_

#include <stdbool.h>
#include "system_common.h"
#include "src_adpt_common.h"
#include "rnc_msg.h"
#include "expat.h"
#include "http_api_async.h"
#include "rnc_mt.h"
#include "rnc_utils.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef UPDATE_PANORAMA_SERVERS_PORT
#define MAX_PORT_LENGTH 20
bool EVO_PAN_IsReportingDisabled();
#endif
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
#define RNC_STR_PASSWORD         "password\":\""
#define RNC_STR_JID              "jid\":\""
#define RNC_STR_TYPE             "type\":\""
#define RNC_STR_TYPE_LEN         7
#define RNC_STR_GW               "STB-GW"
#define RNC_STR_GW_LEN           6
#define RNC_STR_DEVICE_ID        "id\":\""
#define RNC_STR_DEVICE_ID_LEN    5
#define RNC_STR_DELIM            "\""
#endif

#define RNC_HTTPGET_ADPT_MAX_MESSAGE_SIZE 2048

typedef struct RNC_HTTPGET_ADPT_TAG
{
    bool							is_module_up;
    bool							is_first_starting;
    bool                            is_bootstrap;
    bool                            is_registration;
	bool							is_use_global_messages;

    int                             inmessage;
    int                             inpassword;
    int                             injid;
    bool                            time_available;

    RNC_MSG_SRC_RECIEVER_CB			cb;
    uint32_t						user_data;
	char							*globalToken;
    char							*uniqueToken;

    HTTP_API_Handle_t				*session_handle;
	HTTP_API_ASYNC_Handle_t			*queue_handle;
	RNC_SEM_t						sem;
	bool							is_need_cancel;

	bool							msgsWaiting;
    char							*buffer;
    int								buffer_len;
    char*   						stb_id_str;
    bool							network_status;
	/* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
	uintptr_t						communication_timeout;
	#else
    uint32_t                        communication_timeout;
	#endif /* ENABLE_LP64_SUPPORT */
    bool                            check_network_status;

	uint32_t						retry_after;
    RNC_MT_DELAYED_CALL_H			timer_handle;
    /* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
	uintptr_t						http_status_code;
	#else
	uint32_t						http_status_code;
	#endif /* ENABLE_LP64_SUPPORT */
	/* === The structure of the UR ===
		URI = URL + / + URN
		URL = scheme://authority
		URN = path and request...
	================================== */
	char							*urnPath;
	char							*url;
	char							*params;
    char							URI[URI_MAX_LEN];
    HTTP_API_SECURITY_MODE_t        http_security_mode; /* refer HTTP_API_SECURITY_MODE_t */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    char                            *gw_device_number;
#endif
}RNC_HTTPGET_ADPT;

/** @cond PRIVATE_API */


/*===========================================================================*/
/**  @brief Initialize the RNC_SRC module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *  @param[in] cb - callback function for receiving an TMC message.
  *  @param[in] prv_data - caller client private data to be sent back via the callback function.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_HTTPGET_ADPT_Init(RNC_HTTPGET_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data);

/*===========================================================================*/
/**  @brief Terminate the RNC_SRC module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_HTTPGET_ADPT_Term(RNC_HTTPGET_ADPT *this);

/*===========================================================================*/
/**  @brief Terminate the RNC_SRC module.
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
void RNC_HTTPGET_ADPT_StatusUpdate(RNC_HTTPGET_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val);
#ifdef __cplusplus
};
#endif

#endif /*MSG_SRC_HTTPGET_ADPT_H_*/

