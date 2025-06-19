/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef RNC_MSG_H_
#define RNC_MSG_H_

#include <stdbool.h>
#include <time.h>
#include "system_common.h"
#include "tms_msg_target_ids.h"
#include "systemtime.h"

#ifdef __cplusplus
extern "C"
{
#endif

/** @cond PUBLIC_API */

/**
  * @addtogroup RNC_NSG
  * @{
  */
  
/******************************************************************************/
/** @brief RNC_MSG interface id.*/
#define RNC_MSG_IF_ID  (1u)

/** @brief RNC_MSG return type. */
typedef SYSTEM_STATUS RNC_MSG_STAT;

/** @brief RNC_MSG interface return status values. */
#define RNC_MSG_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_NONE,   0))/*!< @brief success*/
#define RNC_MSG_STATUS_FAILURE  (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_SEVERE, 1))/*!< @brief general failure*/
#define RNC_MSG_STATUS_INVALID_HANDLE  (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_SEVERE, 2))/*!< @brief invalid handle can happen also when message was deleted*/
#define RNC_MSG_STATUS_LIST_FULL (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_SEVERE, 3))/*!< @brief client list is full, can't register more clients*/
#define RNC_MSG_STATUS_BUFFER_TOO_SMALL (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_SEVERE, 4))/*!< @brief buffer allocated by the client is too small*/
#define RNC_MSG_STATUS_IPC_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_SEVERE, 5))/*!< @brief in case of IPC error*/
#define RNC_MSG_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_WARNING, 6))/*!< @brief in case of RNC disabled*/
#define RNC_MSG_STATUS_NO_NEED_ACTION (SYSTEM_MAKE_COMPONENT_STATUS(RNC_COMP_ID, RNC_MSG_IF_ID, SEVERITY_WARNING, 7))/*!< @brief no need perform action*/

/** @brief RNC_MSG handle. */
typedef uint32_t RNC_MSG_H; 
#define RNC_MSG_H_ILLEGAL ((RNC_MSG_H)0xffffffff)/*!< @brief illegal value for RNC_MSG_H*/

/** @brief RNC event listener handle. */
typedef uint32_t RNC_MSG_EVENT_LISTENER_H;
#define RNC_MSG_EVENT_LISTENER_H_ILLEGAL ((RNC_MSG_EVENT_LISTENER_H)0xffffffff)/*!< @brief illegal value for RNC_MSG_EVENT_LISTENER_H*/

/** @brief RNC event types. */
typedef enum RNC_MSG_EVENT_TYPE_TAG 
{ 
    E_RNC_MSG_EVENT_TYPE_UNDEF =  0, /*!< @brief undef notification type*/
    E_RNC_MSG_EVENT_TYPE_NEW_MSG, /*!< @brief a new notification arrived payload=NULL */
    E_RNC_MSG_EVENT_TYPE_EMPTY_STORAGE, /*!< @brief the message store for this funcID becomes empty. payload=NULL, msg_h=RNC_MSG_H_ILLEGAL */
    E_RNC_MSG_EVENT_TYPE_MESSAGE_EXPIRED, /*!< @brief A message[s] (one or more) has expired and has been removed from the store. payload=NULL, msg_h=RNC_MSG_H_ILLEGAL */
	E_RNC_MSG_EVENT_TYPE_LAST /*!< @brief last notification type*/
} RNC_MSG_EVENT_TYPE;

/** @brief event payloads specific information. this should be define a agin - for future use  */
typedef struct RNC_MSG_EVENT_PAYLOAD_XXX_TAG
{
	uint32_t not_supported_yet;/*!< @brief not for use - for future use*/
} RNC_MSG_EVENT_PAYLOAD_XXX;

/** @brief varied event payloads information - for future use  */
typedef union RNC_MSG_EVENT_PAYLOAD_TAG
{
	/*!< @brief  all members of this union must be pointers to diffrent type of structs */
	RNC_MSG_EVENT_PAYLOAD_XXX *xxx;
	/*!< @brief  the union can be continued like.<br>
	 RNC_MSG_EVENT_PAYLOAD_YYY *yyy;*/
} RNC_MSG_EVENT_PAYLOAD;

/*===========================================================================*/
/**  @brief A callback function to receive notifications.
  *  client supplied this callback function in order to be notified on varied events, see events types ::RNC_MSG_EVENT_TYPE. 
  *  The callback is registered with the RNC via the @seRNC_MSG_RegisterEventNfy() method.
  *  The data related this event will be saved within the lifecycle of the handle, this is the client responsibility to free the handle via the function @seRNC_MSG_FreeEventHandle().
  *
  *  @param[in] function_id - the function id
  *  @param[in] msg_h - handle to the message for further processing (if needed). 
  *                      e.g. @seRNC_MSG_GetBodySize(), @seRNC_MSG_CopyBodyToBuf(), @seRNC_MSG_GetMessageId().
  *  @param[in] event_payload - the event payload, should be NULL if no payload associated with this event type.
  *  @param[in] event_type - the type of the event ::RNC_MSG_EVENT_TYPE.
  *  @param[in] prv_data - the private data of the client. this is the value that is given by the client in @seRNC_MSG_RegisterEventNfy()
  * 
  *  @retval void
  */
/*===========================================================================*/
typedef void (* RNC_MSG_EVENT_LISTENER_CB) (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_H msg_h,
											RNC_MSG_EVENT_TYPE event_type,
											RNC_MSG_EVENT_PAYLOAD *event_payload,
											uint32_t prv_data);

#define RNC_MSG_EVENT_LISTENER_CB_NULL ((RNC_MSG_EVENT_LISTENER_CB)NULL)/*!< @brief NULL pointer to function for RNC_MSG_EVENT_LISTENER_CB*/

/*===========================================================================*/
typedef uint32_t RNC_MSG_FORWARDER_H;
#define RNC_MSG_FORWARDER_H_ILLEGAL ((RNC_MSG_FORWARDER_H)0xffffffff)/*!< @brief illegal value for RNC_MSG_FORWARDER_H*/

/*===========================================================================*/
/**  @brief A forwarder function.
  *  client supplied this forwarder function.
  *  The forwarder is registered with the RNC via the @seRNC_MSG_RegisterForwarder() method.
  *
  *  @param[in] msg - the null terminated string with message for forward. The string will be formatted by the caller.
  *
  *  @retval void
  */
/*===========================================================================*/
typedef void (* RNC_FORWARDER_CB) (char *msg);
#define RNC_FORWARDER_CB_NULL ((RNC_FORWARDER_CB)NULL)/*!< @brief NULL pointer to function for RNC_FORWARDER_CB*/

/*===========================================================================*/
/**  @brief Initializes the RNC_MSG interface. 
  *   All clients should call this before any further calls.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Init (void);
 
/*===========================================================================*/
/**  @brief Terminates the RNC_MSG interface. 
  *   No other call is allowed after this call.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Term (void);

/*===========================================================================*/
/**  @brief Register a callback function. 
  *  This is in order to get an RNC event notifications for a given function id. 
  *
  *  @param[in] function_id - the function id.
  *  @param[in] cb - callback function for receiving an RNC_MSG event notifications.
  *  @param[in] prv_data - client private information. will be send back with the notification i.e. @seRNC_MSG_EVENT_LISTENER_CB().
  *  @param[out] listener_h - return the handle for callback function. 
  *                           This handle should be used when calling to @seRNC_MSG_UnregisterEventNfy() 
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_LIST_FULL if list of registers is full.
  */
/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_EVENT_LISTENER_CB cb,
											uintptr_t prv_data,
											RNC_MSG_EVENT_LISTENER_H *listener_h);
#else
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
											RNC_MSG_EVENT_LISTENER_CB cb,
											uint32_t prv_data,
											RNC_MSG_EVENT_LISTENER_H *listener_h);
#endif /* ENABLE_LP64_SUPPORT */
/*===========================================================================*/
/**  @brief Unregister a callback function. 
  *  After this call no further notification will be sent to this callback function.
  *
  *  @param[in] listener_h - The handle to the registered callback function.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful. 
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h);

/*===========================================================================*/
/**  @brief Get the message body size for a given message handle. 
  *
  *  @param[in] msg_h - a handle to the message, returned by the listener #RNC_MSG_EVENT_LISTENER_CB. 
  *  @param[out] body_size - the message body length.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size);

/*===========================================================================*/
/**  @brief Copy the message body to the buffer allocated by the user for a given message handle. 
  *
  *  @param[in] msg_h - a handle to the message, returned by the listener #RNC_MSG_EVENT_LISTENER_CB. 
  *  @param[in,out] size - the user gives the number of bytes allocated, return the number of bytes copyied by RNC.
  *  @param[out] buffer - pointer to a buffer allocated by the client to be copied by RNC.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  *  @retval    #RNC_MSG_STATUS_BUFFER_TOO_SMALL if buffer allocated by the client is too small
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_CopyBodyToBuf (RNC_MSG_H msg_h, int *size ,uint8_t *buffer);

/*===========================================================================*/
/**  @brief Get the message id for a given message handle.
  *
  *  @param[in] msg_h - event handle, returned by the listener @seRNC_MSG_EVENT_LISTENER_CB().
  *  @param[out] msg_id - return the message id.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetMessageId(RNC_MSG_H msg_h, uint32_t *msg_id);

/*===========================================================================*/
/**  @brief Free all the data related the a given message handle.
  *
  *  @param[in] msg_h - event handle, returned by the listener @seRNC_MSG_EVENT_LISTENER_CB().
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h);

/*===========================================================================*/
/**  @brief Retrieve the oldest available message by a given target ID.
  *
  *  @param[in] function_id – a target ID .
  *  @param[out] msg_h - pointer handle to the oldest message. Will be returned RNC_MSG_H_ILLEGAL if no messages.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_RetrieveOldestMessage(TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_h);

/*===========================================================================*/
/**  @brief Retrieve a number of messages for a given target ID.
 *
 *  This function loop though the messages matching the function Id, all messages for the function ID are returned
 *
 *  @param[in] function_id – a target ID .
 *  @param[in][out] msg_list - pointer to an array of message handles that has been allocated by the caller.
 *  @param[in][out] num_msgs – Size of the allocated array, number of messages returned, will be set to zero in case of error.
 *  @param[in] from – Index to start retrieving from, shall be within 0 and NumMessages-1.
 *  @see RNC_MSG_GetNumMessagesBy
 *
 *  @retval    #RNC_MSG_STATUS_OK If successful
 *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
 */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_list, uint32_t *num_msgs, uint32_t from);

/*===========================================================================*/
/**  @brief Get Total number of messages for a given target ID.
  *
  *  @param[in] function_id – a target ID .
  *  @param[out] num_msgs – Number of messages.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs);

/*===========================================================================*/
/**  @brief Get the message read status for a given message handle.
  *
  *  @param[in] msg_h - message handle.
  *  @param[out] read_status - return the message read status.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status);

/*===========================================================================*/
/**  @brief Mark the given message as unread .
  *
  *  @param[in] msg_h - message handle.
  *  @param[in] read_status – read status to be set
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status);

/*===========================================================================*/
/**  @brief Get the message initiation date for a given message handle.
  *
  *  @param[in] msg_h - message handle.
  *  @param[out] date - return the message initiation date.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_INVALID_HANDLE if no message is related to this handle.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_GetMessageInitiationDate(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date);

/*===========================================================================*/
/**  @brief Register a forwarder function.
  *  Used only in GW (configurable).
  *
  *  @param[in] cb - callback function for receiving an RNC_MSG event notifications.
  *  @param[out] listener_h - return the handle for forwarder function.
  *                           This handle should be used when calling to @seRNC_MSG_UnregisterForwarder()
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of RNC disabled or this func. disable.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_LIST_FULL if list of registers is full.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_RegisterForwarder(RNC_FORWARDER_CB cb,
									RNC_MSG_FORWARDER_H *listener_h);

/*===========================================================================*/
/**  @brief Unregister a forwarder function.
  *  Used only in GW (configurable).
  *
  *  @param[in] listener_h - The handle to the registered forwarder function.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of RNC disabled or this func. disable.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h);

/*===========================================================================*/
/**  @brief Forwarded (from GW) message.
  *  Used only in IP client (configurable).
  *
  *  @param[in] msg - The message.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of RNC disabled or this func. disable.
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_AddForwardedMessage(char* msg);

/*===========================================================================*/
/**  @brief Create TMS formated message.
  *
  *  @param[in] destinationDeviceId - the destination device ID.
  *  @param[in] function_id - the target id.
  *  @param[in] size - size of payload.
  *  @param[in] payload - the payload (as is, before asn1 and base64).
  *  @param[out] message - return the TMS message in XMPP pubsub format (as per section 7.3 of [CHLIN-ICD-2888],
  *                        and section 3.3.3 of [FSION-DSN-3942]). For free use RNC_MSG_FreeTMSMessage.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_CreateTMSMessage(uint32_t destinationDeviceId, TMS_MSG_TARGET_ID function_id, int size, uint8_t *payload, char **message);

/*===========================================================================*/
/**  @brief Free TMS formated message.
  *
  *  @param[in] message - the TMS message in XMPP pubsub format for free. For create msg use RNC_MSG_CreateTMSMessage.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  *  @retval    #RNC_MSG_STATUS_NOT_SUPPORTED in case of successful and RNC disabled
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_FreeTMSMessage(char *message);

#ifdef __cplusplus
};
#endif

#endif /*RNC_MSG_H_*/

