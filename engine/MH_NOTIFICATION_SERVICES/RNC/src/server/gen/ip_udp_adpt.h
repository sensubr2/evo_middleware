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

#ifndef MSG_SRC_UDPLSTNR_ADPT_H_
#define MSG_SRC_UDPLSTNR_ADPT_H_

#include "src_adpt_common.h"
#include "rnc_msg.h"
#include <stdbool.h>

/** @brief TMC source adapter notification status type. */
typedef enum RNC_UDPLSTNR_ADPT_STATE_TAG
{
    E_RNC_UDPLSTNR_ADPT_STATE_UNDEF,
    E_RNC_UDPLSTNR_ADPT_STATE_IDLE,
    E_RNC_UDPLSTNR_ADPT_STATE_WAIT
}RNC_UDPLSTNR_ADPT_STATE;

/** @brief TMC source adapter main struct. */
typedef struct RNC_UDPLSTNR_ADPT_TAG
{
    bool is_network_connected;
    RNC_UDPLSTNR_ADPT_STATE state;
    RNC_MSG_SRC_RECIEVER_CB cb;
    uint32_t user_data;
    int socket_fd;
    uint8_t* message_buffer;
    uint16_t external_port;
    uint16_t internal_port;
}RNC_UDPLSTNR_ADPT;

/** @cond PRIVATE_API */

  
/*===========================================================================*/
/**  @brief Initialize the RNC_SRC module.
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
RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Init(RNC_UDPLSTNR_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data);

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
RNC_MSG_STAT RNC_UDPLSTNR_ADPT_Term(RNC_UDPLSTNR_ADPT *this);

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
void RNC_UDPLSTNR_ADPT_StatusUpdate(RNC_UDPLSTNR_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val);


#endif /*MSG_SRC_UDPLSTNR_ADPT_H_*/

