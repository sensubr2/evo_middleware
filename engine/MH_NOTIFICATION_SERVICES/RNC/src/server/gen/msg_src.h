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

#ifndef MSG_SRC_H_
#define MSG_SRC_H_

#include "systemstring.h"
#include "src_adpt_common.h"
#include "rnc_msg.h"
#include "rnc_cfg.h"

/** @cond PRIVATE_API */

/*A hardcoded STB id as per David Malki request*/
#define RNC_HARDCODED_STBID (1)

#define    UNKNOWN_F_ID         0xffffffff
#define    TO_ALL_STBs          0u
/*===========================================================================*/
/**  @brief Initialize the RNC_SRC module.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_Init(void);

/*===========================================================================*/
/**  @brief Terminate the RNC_SRC module.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_Term(void);

/*===========================================================================*/
/**  @brief Set the STB id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSGSRC_SetCpeId(uintptr_t cpe_id);
#else
RNC_MSG_STAT RNC_MSGSRC_SetCpeId(uint32_t cpe_id);
#endif /* ENABLE_LP64_SUPPORT */
RNC_MSG_STAT RNC_MSGSRC_SetCpeIdStr(char* cpe_id_str);

/*===========================================================================*/
/** @brief Set the id used to identify the unique messages.
 *
 *  @param[in] id - Unique message id, could be Stb_id/viewing card id/SCMS id
 *
 */
/*===========================================================================*/
void RNC_MSGSRC_SetUniqueMessageId(uint32_t id);

/*===========================================================================*/
/**  @brief Set the On Demand server URL. 
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetOnDemandServerURL(SYSTEMSTRING_Handle url);

/*===========================================================================*/
/**  @brief Update Delivery Channels status.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_UpdateDeliveryChannels(void);

/*===========================================================================*/
/**  @brief Set communication time out
  *
  *  @param[in] to - The time out, in seconds.
  *
  *  @retval    #RNC_CFG_STATUS_OK If successful
  *  @retval    #RNC_CFG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_CFG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSGSRC_SetCommunicationTimeOut(uintptr_t to);
#else
RNC_MSG_STAT RNC_MSGSRC_SetCommunicationTimeOut(uint32_t to);
#endif /* ENABLE_LP64_SUPPORT */


/*===========================================================================*/
/**  @brief Set the XMPP configuration 
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetXMPPConfiguration( RNC_CFG_XMPP_CONFIGURATION *xmpp_configuration );

RNC_MSG_STAT RNC_MSGSRC_NotifyAll(RNC_ADPTR_NFY nfy);

bool RNC_MSGSRC_IsTimeAvaileble(void);

/*===========================================================================*/
/**  @brief Signal information.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_Signal(RNC_CFG_SIGNAL cfgSignal);

/*===========================================================================*/
/**  @brief Add forwarded xml (like xmpp) message.
  *
  *  @param[in] msg - The message.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_AddForwardedMsg(char* msg);

/*===========================================================================*/
/**  @brief Set/unset IP client for forwarding.
  *
  *  @param[in] add - add/remove.
  *  @param[in] CPEID - The CPE ID.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetIPclientForForwarding(bool add, uint32_t CPEID);

/*===========================================================================*/
/**  @brief Register forwarder.
  *
  *  @param[in] cb - address of callback function.
  *  @param[out] p_listener_h - The handle.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_RegisterForwarder(RNC_FORWARDER_CB cb, RNC_MSG_FORWARDER_H *p_listener_h);

/*===========================================================================*/
/**  @brief Unregister forwarder.
  *
  *  @param[in] listener_h - The handle.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h);

/*===========================================================================*/
/**  @brief Create TMS xml (like xmpp) message.
  *
  *  @param[in] destinationDeviceId - The destination device ID.
  *  @param[in] function_id - The function ID.
  *  @param[in] size - The payload size.
  *  @param[in] payload - The payload.
  *  @param[out] message - The TMS xml (like xmpp) message.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_CreateTMSMessage(uint32_t destinationDeviceId, TMS_MSG_TARGET_ID function_id,
                                        int size, uint8_t *payload, char **message);

#endif /*MSG_SRC_H_*/
