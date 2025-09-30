/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  MPF
*  Task/Module Name    :  IPC Util
*  File Name           :  ipcutil.h
*  Author              :  Selvakumar V
*  Originated          :  04/02/2013
*
*  Description         :  Header file for the API functions related to
*                      :  IPC Server and IPC Client.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _IPC_UTIL_H_
#define _IPC_UTIL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "ipc_client.h"
#include "ipc_server.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "ipc_common.h"
#include "ipcutil_msg.h"

#define IPCUTIL_ID                                  (5)
#define IPCUTIL_INVALID_SERVER_HANDLE               (-1)
#define IPCUTIL_INVALID_CLIENT_HANDLE               (-1)
#define MAX_IPC_CLIENT_ENTITIES                     10

#define MAX_IPC_INTERFACE_SUPPORTED                 10
#define MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED      10

#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
#define VGV_VGC_SYNC_FIFO                           "/fifo/VGV_VGC_SYNC_fifo"
#define VGV_VGC_SYNC_FIFO_SAMPLE_PAYLOAD            "vgv"  /*Just a sample payload*/
#define MAX_FIFO_SAMPLE_PAYLOAD_LENGTH              4
#else
#define VGV_VGC_SYNC_SEMAPHORE                      "/vgvsem"
#endif

#define IPCUTIL_STATUS_OK \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPCUTIL_ID, SEVERITY_NONE,   0)) /*!< @brief Success status for IPC_SERVER. */

#define IPCUTIL_STATUS_ERROR \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPCUTIL_ID, SEVERITY_SEVERE, 1)) /*!< @brief Generic failure status for IPC_SERVER. */

#define IPCUTIL_STATUS_MESSAGE_TOO_LARGE \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPCUTIL_ID, SEVERITY_SEVERE, 2)) /*!< @brief The message to be sent was too large. */

#define IPCUTIL_STATUS_INVALID_PARAMETER \
    (SYSTEM_MAKE_COMPONENT_STATUS(IPC_COMP_ID, IPCUTIL_ID, SEVERITY_SEVERE, 3)) /*!< @brief The message to be sent was too large. */

#define MAX_IPC_NAME_LENGTH    32

#define IPC_UTIL_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define IPC_UTIL_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_IPCUTIL_segment,x);} while (0)   /**<  Macro for Param logging */
#define IPC_UTIL_DBG_INFO(x)      do {DIAG_LOG_INFO(g_IPCUTIL_segment,x);} while (0)     /**<  Macro for Info logging */
#define IPC_UTIL_DBG_WARN(x)      do {DIAG_LOG_WARN(g_IPCUTIL_segment,x);} while (0)     /**<  Macro for warning logging */
#define IPC_UTIL_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_IPCUTIL_segment,x);} while (0)    /**<  Macro for error logging */
#define IPC_UTIL_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_IPCUTIL_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define IPC_UTIL_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_IPCUTIL_segment) /**< Macro for function entry logging */
#define IPC_UTIL_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_IPCUTIL_segment,x);} while (0)   /**<  Macro for return value logging */
#define IPC_UTIL_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_IPCUTIL_segment,x);} while (0)  /**< Macro for function exit logging */
#define IPC_UTIL_DBG_MIL(x)       do {DIAG_LOG_MIL(g_IPCUTIL_segment,x);} while (0)      /**<  Macro for milestone logging */

/** Handle of IPC Server. */
typedef uintptr_t IPCUTIL_SERVER_HANDLE;

/** Handle of IPC Server. */
typedef uintptr_t IPCUTIL_CLIENT_HANDLE;

struct _IPC_CLIENT_INFO_;
struct _IPC_CONNECTED_CLIENT_;

/** @brief Listener function for IPC Server control events {ASYNC}.
  * Prototype for a function to be called upon receipt of an IPC control event.
  * IPC control event will be received whenever IPC client connects or disconnects with IPC Server.
  * @param[in] event An enum identifying the type of control event.
  * @param[in] client_info This is a handle of a IPC client which got connected or disconnected with the IPC Server.
  * @retval #IPCUTIL_STATUS_OK
  * @retval #IPCUTIL_STATUS_ERROR
  * @note The interfaceName data shall only be valid for the life of this listener function.The listener function
  * should not block.
  */
typedef SYSTEM_STATUS (*IPCUTIL_ServerListener)(IPC_SERVER_ControlEvent event, struct _IPC_CONNECTED_CLIENT_ *client_info);

/** @brief Listener function to handle IPC Request of IPC Client/Server {SYNC}.
  * Prototype for a function to be called upon receiving of IPC synchronous request from Client/Server.
  * @param[in] req_id An enum identifying the type of request.
  * @param[in] pl Playload (parameter) sent along with request.
  * @param[in] pl_sz Size of the payload (parameter) sent along with request.
  * @param[out] msg Outparameter to store out payload. Memory should be allocated by the function itself
  *             and will be freed internally.
  * @retval #IPCUTIL_STATUS_OK
  * @retval #IPCUTIL_STATUS_ERROR
  * @note A dedicated thread will invoke this callback with the priority passed by requester.
  * Requester is blocked till the time this function is served.
  */
typedef SYSTEM_STATUS (*IPCUTIL_RequestHandler)(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/** @brief Listener function to handle IPC Event/Notification of IPC Client/Server {ASYNC}.
  * Prototype for a function to be called upon receiving of IPC asynchronous request from Client/Server.
  * @param[in] event_id An enum identifying the type of event/notification.
  * @param[in] pl Playload (parameter) sent along with event/notification.
  * @param[in] pl_sz Size of the payload (parameter) sent along with event/notification.
  * @retval #IPCUTIL_STATUS_OK
  * @retval #IPCUTIL_STATUS_ERROR
  * @note A dedicated thread will invoke this callback with the priority passed by requester.
  * Requester is not be blocked, since it is only for async event/notification.
  */
typedef SYSTEM_STATUS (*IPCUTIL_EventListener) (uint32_t event_id, uint8_t *pl, uint32_t pl_sz);


/** @brief IPC_SERVER_INFO.
  * Structure defining the IPC Server Info needs to be passed for IPC Server creation.
  */
typedef struct _IPC_SERVER_INFO_
{
    uint8_t                 process_name[MAX_IPC_NAME_LENGTH];  /*!<@brief IPC Server Process Name. */
    uint8_t                 comp_name[MAX_IPC_NAME_LENGTH];     /*!<@brief IPC Server Component Name. */
    uint32_t                server_comp_name_index;             /*!<@brief IPC Server Index. */
    IPC_ComponentVersion    version;        /*!<@brief Version of IPC Server Component. */
    IPCUTIL_ServerListener  listener;       /*!<@brief Callback function to handle client connections. */
} IPC_SERVER_INFO;


/** @brief IPC_CLIENT_INFO.
  * Structure defining the IPC Client Info needs to be passed for IPC Client creation.
  */
typedef struct _IPC_CLIENT_INFO_
{
    uint8_t                 process_name[MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
    uint8_t                 server_process_name[MAX_IPC_NAME_LENGTH];    /*!<@brief IPC Server Process Name. */
    uint8_t                 interface_name[MAX_IPC_NAME_LENGTH];         /*!<@brief IPC Server Interface Name. */
    uint32_t                server_comp_name_index;                      /*!<@brief IPC Server Index. */
    IPC_ComponentVersion    version;                                      /*!<@brief Version of IPC Client. */
    IPCUTIL_RequestHandler  req_handler;                                   /*!<@brief Callback function to handle Server request [SYNC]. */
    IPCUTIL_EventListener   event_handle;                               /*!<@brief Callback function to handle Server event [ASYNC]. */
} IPC_CLIENT_INFO;


typedef struct CONNECTED_CLIENT_THREAD_
{
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
} CONNECTED_CLIENT_THREAD;

typedef struct CONNECTED_CLIENT_INFO_
{
    uint8_t                     server_idx;
    uint8_t                     interface_idx;
    uint8_t                     client_idx;
    uint8_t                     interface_name[MAX_IPC_NAME_LENGTH];
    IPC_ClientVersion           version;
    IPC_ConnectionHandle        conn_handle;
    uint8_t                     thread_count;
    CONNECTED_CLIENT_THREAD     threads[MAX_IPC_CLIENT_ENTITIES+1];
} CONNECTED_CLIENT_INFO;

/** @brief IPC_INTERFACE_INFO.
  * Structure defining the IPC Interface Info will be used for Adding Interface to Server.
  */
typedef struct IPC_INTERFACE_INFO_
{
    uint8_t                 *name;
    IPCUTIL_RequestHandler  req_handler;        /*!<@brief Callback function to handle client request [SYNC]. */
    IPCUTIL_EventListener   event_handle;       /*!<@brief Callback function to handle client event [ASYNC]. */
} IPC_INTERFACE_INFO;


/** @brief IPC_CONNECTED_CLIENT.
  * Structure defining the IPC Client which got connected to Server's perticular interface.
  */
typedef struct _IPC_CONNECTED_CLIENT_
{
    void                    *client_handle;     /*!<@brief Connected client handle. */
    uint8_t                 interface_name[64]; /*!<@brief Connected interface Name. */
    IPC_ComponentVersion    version;            /*!<@brief Connected client's version. */
} IPC_CONNECTED_CLIENT;


typedef struct SERVER_INTERFACE_INFO_
{
    uint8_t                 interface_name[MAX_IPC_NAME_LENGTH];
    CONNECTED_CLIENT_INFO   *client_info[MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED];
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_handler;
} SERVER_INTERFACE_INFO;


typedef struct INTERNAL_SERVER_INFO_
{
    IPC_SERVER_INFO         srv_info;
    IPC_SERVER_Address      ipc_address;
    IPC_SERVER_Handle       ipc_handle;
    SERVER_INTERFACE_INFO   srv_intf[MAX_IPC_INTERFACE_SUPPORTED];
    uint8_t                 intf_count;
} INTERNAL_SERVER_INFO;

/** @brief Initialise the IPC server interface.
  * Initialises the IPC component's server interface.
  * @retval #IPCUTIL_STATUS_OK
  * @retval #IPCUTIL_STATUS_ERROR
  */
SYSTEM_STATUS IPCUtil_Init(uint8_t *process_name);


/** @brief Initialise the IPC Server.
  * Initialises the IPC component's server interface.
  * @param[in] ipc_svr_info Information about IPC Server Info #IPC_SERVER_INFO.
  * @param[out] h Server Handle.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPCServer_Init(IPC_SERVER_INFO *ipc_svr_info, IPCUTIL_SERVER_HANDLE *h);


/** @brief Exposes an interface on this component / IPC Server.
  * Add an interface to this IPC Server. IPC connections are a logical link between a client library instance
  * and an interface on a component.
  * @param[in] h Unique identifier of this IPC server instance.
  * @param[in] intf_info Interface related info which includes name of the interface,
               Request handler and Event handler callback functions.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @note Request Handler callback function will be called to serve Sync Request of IPC Client.
  *       Event Handler callback function will be called to serve Async Event/Notification of IPC Client.
  */
SYSTEM_STATUS IPCServer_RegisterInterface(IPCUTIL_SERVER_HANDLE h, IPC_INTERFACE_INFO *intf_info);


/** @brief Send a message on a specific IPC connection (IPC Client) [SYNC].
  * @param[in] client A handle uniquely identify an IPC connection with IPC Client.
  * @param[in] msg The message data to be sent, This includes message id and message payload.
  * @retval Returns the same return value which is returned by request handler.
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time. It blocks the caller till the time message is not served by client.
  */
SYSTEM_STATUS IPCServer_SendSyncMsg(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg);


/** @brief Send a message on a specific IPC connection (IPC Client) [ASYNC].
  * @param[in] client A handle uniquely identify an IPC connection with IPC Client.
  * @param[in] msg The message data to be sent, This includes message id and message payload.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @retval #IPC_SERVER_STATUS_MESSAGE_TOO_LARGE
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time. however, it unblocks the caller as soon as message has been delivered to client.
  */
SYSTEM_STATUS IPCServer_SendMsg(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg);


/** @brief Terminate an IPC server.
  * This will destroy all interfaces connected with the server.
  * @param[in] h A unique identifier of this IPC server instance.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPCServer_Term(IPCUTIL_SERVER_HANDLE h);

/** @brief Self destroy the client connection resource in server side
  * This will destroy connected client resource in server side.
  * @param[in] client Client handle.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  */
SYSTEM_STATUS IPCServer_SelfClientConnectionClose(IPC_CONNECTED_CLIENT *client);

/** @brief Creates IPC Client and connect to IPC Server
  * This function initializes an IPC Client and creates a connection with an exposed interface by IPC Server.
  * @param[in] ipc_client_info IPC client into which trying to connect to IPC Server.
  *            Structure includes server and interface info also.
  * @retval #IPCUTIL_INVALID_CLIENT_HANDLE in case of Error
  * @retval #Proper Client Handle otherwise.
  */
IPCUTIL_CLIENT_HANDLE IPCClient_Create(IPC_CLIENT_INFO *ipc_client_info);


/** @brief Send a message on a specific IPC connection (IPC Server) [SYNC].
  * @param[in] h A handle uniquely identify an IPC connection with IPC Server.
  * @param[in] msg The message data to be sent, This includes message id and message payload.
  * @retval Returns the same return value which is returned by request handler.
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time. It blocks the caller till the time message is not served by client.
  */
SYSTEM_STATUS IPCClient_SendSyncMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *msg);


/** @brief Send a message on a specific IPC connection (IPC Server) [ASYNC].
  * @param[in] h A handle uniquely identify an IPC connection with IPC Server.
  * @param[in] msg The message data to be sent, This includes message id and message payload.
  * @retval #IPC_SERVER_STATUS_OK
  * @retval #IPC_SERVER_STATUS_ERROR
  * @retval #IPC_SERVER_STATUS_MESSAGE_TOO_LARGE
  * @note This function is potentially blocking, as only one message may be sent on any IPC connection
  * at any one time. however, it unblocks the caller as soon as message has been delivered to Server.
  */
SYSTEM_STATUS IPCClient_SendMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *msg);


/** @brief Terminate the IPC client interface.
  * Terminates the IPC component's client interface.
  * @param[in] h A handle uniquely identify an IPC connection with IPC Server.
  * @retval #IPC_CLIENT_STATUS_OK
  * @retval #IPC_CLIENT_STATUS_ERROR
  */
SYSTEM_STATUS IPCClient_Term(IPCUTIL_CLIENT_HANDLE h);

#ifdef __cplusplus
}
#endif

#endif /* _IPC_UTIL_H_ */

