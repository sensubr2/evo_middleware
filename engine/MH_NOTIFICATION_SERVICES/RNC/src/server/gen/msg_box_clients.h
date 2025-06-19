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

#ifndef MSG_BOX_CLIENTS_H_
#define MSG_BOX_CLIENTS_H_

#include "rnc_msg.h"
#include <stdbool.h>
#include "asn1_plugin.h"
/** @cond PRIVATE_API */

/** @brief The maximum number of clients supported.*/
#define RNC_MSGBOX_MAX_CLIENTS (128)

/*===========================================================================*/
/**  @brief Initialize the TMC MSGBOX module.
  *
  *  @retval    #RNC_STATUS_OK If successful
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Init(void);

/*===========================================================================*/
/**  @brief Terminate the TMC MSGBOX module.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Term(void);

/*===========================================================================*/
/**  @brief Register a callback function.
  *  This is in order to get an TMC event notifications for a given function id.
  *
  *  @param[in] function_id - the function id.
  *  @param[in] cb - callback function for receiving an RNC_MSG event notifications.
  *  @param[in] prv_data - client private information. will be send back with the notification i.e. @seRNC_MSG_EVENT_LISTENER_CB().
  *  @param[out] listener_h - return the handle for callback function.
  *                           This handle should be used when calling to @seRNC_MSG_UnregisterEventNfy()
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_LIST_FULL if list of registers is full.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Register (uint32_t function_id,
                      RNC_MSG_EVENT_LISTENER_CB cb,
                      uint32_t prv_data,
                      RNC_MSG_EVENT_LISTENER_H *listener_h);

/*===========================================================================*/
/**  @brief Unregister a callback function.
  *  After this call no further notification will be sent to this callback function.
  *
  *  @param[in] listener_h - The handle to the registered callback function.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGBOX_CLIENTS_Unregister (RNC_MSG_EVENT_LISTENER_H listener_h);

/*===========================================================================*/
/** @brief Notifies the listener registered with givne function ID about given
 *         event (new message, empty storage etc.)
 *  @param[in] function_id - the function id
 *  @param[in] event_type - the type of the event ::RNC_MSG_EVENT_TYPE.
 *  @param[in] event_payload - the event payload
 *  @param[in] msg_h - handle to the message
 *
 *  @retval    #RNC_MSG_STATUS_OK If successful.
 *  @retval    #RNC_MSG_STATUS_FAILURE in case of error, e.g. no client is registered for
 *                                     given functionID
*/
RNC_MSG_STAT RNC_MSGBOX_CLIENTS_DeliverEventByFunctionID (TMS_MSG_TARGET_ID function_id,
                                                          RNC_MSG_EVENT_TYPE event_type,
                                                          RNC_MSG_EVENT_PAYLOAD *event_payload,
                                                          RNC_MSG_H msg_h);

#endif /*MSG_BOX_CLIENTS_H_*/
