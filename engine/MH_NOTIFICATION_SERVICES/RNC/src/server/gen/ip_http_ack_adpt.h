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
#ifndef MSG_SRC_HTTPACK_ADPT_H_
#define MSG_SRC_HTTPACK_ADPT_H_

#include <stdbool.h>
#include "src_adpt_common.h"
#include "rnc_msg.h"
#include "expat.h"
#include "http_api_async.h"
#include "rnc_mt.h"
#include "http_api.h"
#include "rnc_utils.h"


/** @cond PRIVATE_API */

/**  @brief Enumeration for the RNC_HTTPACK_ADPT state machine*/
typedef enum RNC_HTTPACK_ADPT_STATE_TAG
{
    E_RNC_HTTPACK_ADPT_STATE_UNDEF = 0,
    E_RNC_HTTPACK_ADPT_STATE_IDLE,
    E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST,
    E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME,/*for retries*/
    E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN,
    E_RNC_HTTPACK_ADPT_STATE_LAST
}RNC_HTTPACK_ADPT_STATE;

#define    NO_POST            0u
#define F_POST_ACK        1u
#define    F_POST_ERROR    2u
typedef struct RNC_ACK_ADPT_TAG
{
    bool                            is_module_up;
    RNC_MSG_SRC_RECIEVER_CB    cb;
    uint32_t                        user_data;
    RNC_HTTPACK_ADPT_STATE            state;
    HTTP_API_Slist_t                *slist_http_headers;
    char*                           stb_id_str;
    bool                            network_status;
    bool                            check_network_status;

    HTTP_API_ASYNC_Handle_t            *queue_handle;
    HTTP_API_Handle_t                *session_handle;
    RNC_SEM_t                        sem;
    bool                            is_need_cancel;

    RNC_ACK_ADPT_TOKEN_ITEM            *token_root_list; /*simple linked list*/
    RNC_ACK_ADPT_TOKEN_ITEM            *last_ack_item; /*point to the last acknowledged token*/
    /*These two below are for optimizations*/
    int                                token_list_count;/*number of items in the token list*/
    /*Post buffer information the two below are also for performance improvement*/

    RNC_ACK_ADPT_ERROR_ITEM            *error_root_list; /*simple linked list*/
    RNC_ACK_ADPT_ERROR_ITEM            *last_err_item; /*point to the last acknowledged token*/
    /*These two below are for optimizations*/
    int                                error_list_count;/*number of items in the error list*/
    int                                post_buffer_err_list_count;/*number of errors in the post_buffer*/
    uint32_t                        last_error_time_stamp;

    char                            *post_buffer; /*The last posted buffer*/
    int                                post_buffer_len;
    uint32_t                        post_type; /* or NO_POST or combination F_POST_ACK and F_POST_ERROR    */
    uint32_t                        post_type_all; /* or NO_POST or combination F_POST_ACK and F_POST_ERROR    */

    uint32_t                        retry_after;
    RNC_MT_DELAYED_CALL_H            timer_handle;

    uint32_t                        http_status_code;
    /* === The structure of the UR ===
        URI = URL + / + URN
        URL = scheme://authority
        URN = path and request...
    ================================== */
    uint32_t                        communication_timeout;

    char                            *urnPath;
    char                            *url;
    char                            *params;
    char                            URI[URI_MAX_LEN];
    HTTP_API_SECURITY_MODE_t        http_security_mode; /* refer HTTP_API_SECURITY_MODE_t */
}RNC_HTTPACK_ADPT;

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
RNC_MSG_STAT RNC_HTTPACK_ADPT_Init(RNC_HTTPACK_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data);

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
RNC_MSG_STAT RNC_HTTPACK_ADPT_Term(RNC_HTTPACK_ADPT *this);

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
void RNC_HTTPACK_ADPT_StatusUpdate(RNC_HTTPACK_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val);


#endif /*MSG_SRC_HTTPACK_ADPT_H_*/

