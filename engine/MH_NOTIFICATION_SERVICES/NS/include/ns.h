/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef NS_H_
#define NS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define NS_IF_ID     (1)

#define MW_PROCESS_NS_INTF_KEY_ID "MW_SERVER_NS_INTERFACE"
#define MW_PROCESS_NS_INTF_VER_KEY_ID "MW_SERVER_NS_INTF_VERSION"

/** @brief NS_MSG interface return status values. */
#define NS_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_NONE,   0))
#define NS_STATUS_FAILURE  (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 1))
#define NS_STATUS_INVALID_INPUT  (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 2))
#define NS_STATUS_INVALID_HANDLE  (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 3))
#define NS_STATUS_LIST_FULL (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 4))
#define NS_STATUS_BUFFER_TOO_SMALL (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 5))
#define NS_STATUS_IPC_FAILURE (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_SEVERE, 6))
#define NS_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_WARNING, 7))
#define NS_STATUS_NO_NEED_ACTION (SYSTEM_MAKE_COMPONENT_STATUS(NS_COMP_ID, NS_IF_ID, SEVERITY_WARNING, 8))

#define NS_IPC_MSG_IF_ID ((IPC_MessageId)NS_IF_ID)

/**  @brief Get the procedure id send in the "IPC_MessageId" in order to retrieve the right data*/
#define NS_IPC_GET_PROCEDURE_IN_ID(func) NS_IPC_PROCEDURE_DATA_IN_##func
#define NS_IPC_GET_PROCEDURE_OUT_ID(func) NS_IPC_PROCEDURE_DATA_OUT_##func

/**  @brief The procedures ids:*/
/*Sent from client to server*/
#define NS_IPC_PROCEDURE_DATA_IN_APINSRegsiterEventListener     (1U)
#define NS_IPC_PROCEDURE_DATA_IN_APINSUnRegsiterEventListener   (2U)

/*Sent back from server to client*/
#define NS_IPC_PROCEDURE_DATA_OUT_APINSRegsiterEventListener    (101U)
#define NS_IPC_PROCEDURE_DATA_OUT_NS_MSG_EVENT_LISTENER_CB      (102U)
#define NS_IPC_PROCEDURE_DATA_OUT_APINSUnRegsiterEventListener  (103U)

#define NS_MAX_PAYLOAD_SIZE                                     ( SYSTEMITC_API_MAX_PAYLOAD_SIZE - 16 )

typedef SYSTEM_STATUS   NS_STATUS;
#ifdef  ENABLE_LP64_SUPPORT
typedef void*        NS_MSG_EVENT_LISTENER_H;
#else
typedef uint32_t        NS_MSG_EVENT_LISTENER_H;
#endif /* ENABLE_LP64_SUPPORT */

#define NS_MSG_EVENT_LISTENER_H_ILLEGAL ((NS_MSG_EVENT_LISTENER_H)0xffffffff)/*!< @brief illegal value for RNC_MSG_EVENT_LISTENER_H*/

typedef struct _NS_EVENT_NOTIFY_PAYLOAD
{
    TMS_MSG_TARGET_ID    function_id;
    uint16_t             buffer_size;
    UBYTE                buffer[NS_MAX_PAYLOAD_SIZE];
} NS_EVENT_NOTIFY_PAYLOAD;

/*===========================================================================*/
NS_STATUS NS_Init(void);

SYSTEM_STATUS NS_IPCInit(void);

NS_STATUS NS_IPCCLIENTInit(void);

NS_STATUS NS_IPCCLIENTTerm(void);

/*===========================================================================*/
/**  @brief A callback function to receive notifications.
  *  client supplied this callback function to be notified on varied registered function IDs
  *  The callback is registered with the NS via the APINSRegsiterEventListener() method.
  *
  *  @param[in] event_msg - the event payload buffer.
  *  @param[in] msg_size  - the event payload buffer size.

  *  @param[in] prv_data      - the private data of the client.
  *                             this is the value that is given by the client in @APINSRegsiterEventListener()
  *  @retval void
  */
/*===========================================================================*/
typedef void (* NS_MSG_EVENT_LISTENER_CB)( void *event_msg, uint32_t  msg_size,
                                            uint32_t  prv_data );

#define NS_MSG_EVENT_LISTENER_CB_NULL ((NS_MSG_EVENT_LISTENER_CB)NULL)/*!< @brief NULL pointer to function for RNC_MSG_EVENT_LISTENER_CB*/

/*===========================================================================*/
/**  @brief A function to register with NS module to get given TMS ID events from Local or Remote.
  *
  *  @param[in] function_id     - the function id (TMS target ID)
  *  @param[in] cb              - client callback function (NS_MSG_EVENT_LISTENER_CB)
  *  @param[in] prv_data        - the private data of the client. Resend it to client while event notification
  *  @param[out] *listener_h    - Store the client slot
  *
  *  @retval NS_STATUS          - NS_STATUS_OK - For successful registeration
  */
/*===========================================================================*/
NS_STATUS APINSRegsiterEventListener( TMS_MSG_TARGET_ID function_id,
                                    NS_MSG_EVENT_LISTENER_CB cb,
                                    uint32_t prv_data,
                                    NS_MSG_EVENT_LISTENER_H *listener_h);

/*===========================================================================*/
/**  @brief A function to unregister the listener activity. Function will free the
  *         registered resource by using listener handle
  *
  *  @param[in] listener_h      - Handle which was return during register
  *
  *  @retval NS_STATUS          - NS_STATUS_OK - For successful registeration
  */
/*===========================================================================*/
NS_STATUS APINSUnRegsiterEventListener( NS_MSG_EVENT_LISTENER_H listener_h);

#ifdef __cplusplus
};
#endif

#endif /* NS_H_ */


