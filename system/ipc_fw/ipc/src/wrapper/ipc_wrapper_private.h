/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef IPC_WRAPPER_COMMON_H
#define IPC_WRAPPER_COMMON_H

#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_thread.h"
#include "ipc_tl_common.h"
#include "ipc_client.h"
#include "ipc_server.h"

/** @brief IPC Wrapper diagnostics segment id */
#define IPC_WRAPPER_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                                   /**<  Macro for diagnostics declaration */
#define IPC_WRAPPER_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_IPC_WRAPPER_segment,x);} while (0)   /**<  Macro for Param logging */
#define IPC_WRAPPER_DBG_INFO(x)      do {DIAG_LOG_INFO(g_IPC_WRAPPER_segment,x);} while (0)     /**<  Macro for Info logging */
#define IPC_WRAPPER_DBG_WARN(x)      do {DIAG_LOG_WARN(g_IPC_WRAPPER_segment,x);} while (0)     /**<  Macro for warning logging */
#define IPC_WRAPPER_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_IPC_WRAPPER_segment,x);} while (0)    /**<  Macro for error logging */
#define IPC_WRAPPER_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_IPC_WRAPPER_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define IPC_WRAPPER_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_IPC_WRAPPER_segment) /**< Macro for function entry logging */
#define IPC_WRAPPER_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_IPC_WRAPPER_segment,x);} while (0)   /**<  Macro for return value logging */
#define IPC_WRAPPER_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_IPC_WRAPPER_segment,x);} while (0)  /**< Macro for function exit logging */
#define IPC_WRAPPER_DBG_MIL(x)       do {DIAG_LOG_MIL(g_IPC_WRAPPER_segment,x);} while (0)      /**<  Macro for milestone logging */

/* Control queue events */
#define IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1    0U      /**<  client to server discovery message */
#define IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE   1U      /**<  server to client discovery response */
#define IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_2    2U      /**<  Stage 2 discovery message from client to server */
#define IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING                    3U      /**<  Client to Server incoming message */
#define IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING                    4U      /**<  Server to client incoming message */
#define IPC_WRAPPER_SHUTDOWN_THREAD                                 5U      /**<  Shutdown thread name identifier */
#define IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE                          6U      /**<  Client to server close message */
#define IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE                          7U      /**<  Server to client connection close message */
#define IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE_RESPONSE                 8U      /**<  Server to client close response */

/** @brief This enum describes the various node types used in lists
  */
typedef enum IPC_WrapperListNodeType_Tag
{
    IPC_WrapperListNodeTypeUndefined = 0,
    IPC_WrapperListNodeTypeServer,                  /**< Refers to #IPC_Wrappercomponent_struct */
    IPC_WrapperListNodeTypeServerInterface,         /**< Refers to #IPC_WrapperComponent_struct -> #IPC_WrapperInterface_struct */
    IPC_WrapperListNodeTypeClientCompRef,           /**< Refers to #IPC_WrapperClientCompRef_struct */
    IPC_WrapperListNodeTypeClientCompRefInterface,  /**< Refers to #IPC_WrapperClientCompRef_struct -> #IPC_WrapperClientComponentInterfaceRef_struct */
    IPC_WrapperListNodeTypeClientServerRef,         /**< Refers to #IPC_WrapperClientServerRef_struct */
    IPC_WrapperListNodeTypeServerCompId,            /**< Refers to #IPC_WrapperServerCompId_struct*/
    IPC_WrapperListNodeTypeQueueEvent,              /**< Refers to #IPC_WrapperEventQueue_struct */
    IPC_WrapperListNodeType_LastValue
} IPC_WrapperListNodeType;

/** @brief SSM UPNP Dlist node
  */
typedef struct IPC_WrapperListNode_struct_Tag
{
    IPC_WrapperListNodeType node_type;      /**< Node type as in #IPC_WrapperListNodeType */
    void * node_data;                       /**< Shall point to various structures listed below */
} IPC_WrapperListNode_struct;

/** @brief This enum defines the various search keys for list search */
typedef enum IPC_WrapperListSearchKeyType_Tag
{
    IPC_WrapperList_SearchKeyTypeUndefined = 0,
    IPC_WrapperList_SearchKeyTypeIdx,           /**< Index type search key */
    IPC_WrapperList_SearchKeyTypeName,          /**< String search key */
    IPC_WrapperList_SearchKeyTypeLastValue
} IPC_WrapperListSearchKeyType;

/** @brief This enum defines the search key types for comonent reference list */
typedef enum IPC_WrapperListCompRefSearchKeyType_Tag
{
    IPC_WrapperList_CompRefSearchKeyTypeUndefined = 0,
    IPC_WrapperList_CompRefSearchKeyTypeLocal,      /**< Local index search key type */
    IPC_WrapperList_CompRefSearchKeyTypeRemote,     /**< Remote index search key type */
    IPC_WrapperList_CompRefSearchKeyTypeLastValue
}IPC_WrapperListCompRefSearchKeyType;

/** @brief Component's IPC server interface. There can be a list of interfaces for a server.
  *  Used in #IPC_WrapperComponent_struct
  */
typedef struct IPC_WrapperInterface_struct_Tag
{
    uint8_t interfaceIndex;                 /**< Component server interface index */
    uint8_t *interfaceName;                 /**< Interface name */
    uint8_t remoteInterfaceIndex;           /**< Remote component interface index */
    IPC_SERVER_InterfaceListener callback;  /**< Interface listener callback */
} IPC_WrapperInterface_struct;

/** @brief Component's IPC server. There will be a list of servers per process. */
typedef struct IPC_WrapperComponent_struct_Tag
{
    IPC_TL_Handle serverHandleTL;           /**< Server IPCTL handle */
    SYSTEMUTIL_THR_Mutex_t *comp_mutex;     /**< component shared mutex */
    SYSTEMUTIL_THR_Mutex_t read_mutex;      /**< Mutex used for exclusive access of read from the queue */
    IPC_SERVER_ControlListener callback;    /**< Component control listener callback */
    SYSTEMUTIL_DLIST_List_t interfaces;     /**< Points to list of #IPC_WrapperInterface_struct */
    IPC_ComponentVersion version;           /**< Component version */
    uint8_t interfaceCount;                 /**< Interface count */
    uint8_t *name;                          /**< Component name */
    uint8_t *ipc_addr;                      /**< IPC address */
    uint8_t comp_idx;                       /**< Component index */
} IPC_WrapperComponent_struct;

/** @brief Search key structure used to search various lists */
typedef struct IPC_WrapperListSearchKey_struct_Tag
{
    IPC_WrapperListSearchKeyType search_key_type;   /**< Search key type */
    union
    {
        uint8_t *name;                              /**< Name of the search object */
        uint8_t comp_idx;                           /**< Index to be used as a search key in the list */
    } key_data;
} IPC_WrapperListSearchKey_struct;

/** @brief This contains the information about the interface that a client is connected to. */
typedef struct IPC_WrapperClientInterfaceRef_struct_Tag
{
    uint8_t index;                      /**< Index for this entry */
    uint8_t remoteConnIndex;            /**< Remote connection index */
    uint8_t componentIdx;               /**< Component index */
    IPC_CLIENT_Listener callback;       /**< Client listener callback */
} IPC_WrapperClientComponentInterfaceRef_struct;

/** @brief This enum defines the various search keys for Client Component Reference list search */
typedef enum IPC_WrapperClientCompRefListSearchKeyType_Tag
{
    IPC_WrapperClientCompRefListSearchKeyTypeUndefined = 0,
    IPC_WrapperClientCompRefListSearchKeyTypeRemoteCompIdx,  /**< Client component reference remote component index search key */
    IPC_WrapperClientCompRefListSearchKeyTypeLocalServerIdx, /**< Client component reference local server index search key */
    IPC_WrapperClientCompRefListSearchKeyTypeLastValue
} IPC_WrapperClientCompRefListSearchKeyType;

/** @brief Search key structure used to search client component reference  list */
typedef struct IPC_WrapperClientCompRefListSearchKey_struct_Tag
{
    IPC_WrapperListCompRefSearchKeyType search_key_type;    /**< Component reference list search key type as in #IPC_WrapperClientCompRefListSearchKeyType */
    uint8_t comp_index;                                     /**< This could be a local index or remote index depending on search key type */
    uint8_t local_server_index;                             /**< This will be defined for remote index search */
} IPC_WrapperClientCompRefListSearchKey_struct;

/** @brief This is for each client connection out of the process. Contains the IPCTL handle to
   * connect to remote component.
   */
typedef struct IPC_WrapperClientCompRef_struct_Tag
{
    IPC_TL_Handle handle;               /**< IPCTL handle for the remote component */
    SYSTEMUTIL_THR_Mutex_t *comp_mutex; /**< Process shared component mutex */
    SYSTEMUTIL_THR_Mutex_t read_mutex;  /**< Mutex used for exclusive access of read from the queue */
    SYSTEMUTIL_DLIST_List_t interfaces; /**< Refers to a list of #IPC_WrapperClientComponentInterfaceRef_struct */
    uint8_t index;                      /**< Entry index */
    uint8_t interface_count;            /**< Interface count */
    uint8_t remote_component_index;     /**< Remote component index */
    uint8_t local_server_index;         /**< Local server index */
    uint8_t client_number;              /**< Client number */
    uint32_t refCount;                  /**< Reference count for this client, component combination */
} IPC_WrapperClientCompRef_struct;

/** @brief This is for the list of client connections to each of the processes (contains client 
  * control thread id)
  */
typedef struct IPC_WrapperClientServerRef_struct_Tag
{
    uint8_t *serverName;                /**< Remote process name */
    uint8_t index;                      /**< Index for this entry */
    IPC_TL_Handle handle;               /**< IPCTL handle for this client->process connection */
    SYSTEMUTIL_THR_Thread_t thread;     /**< Client control thread handle for processing messages for this process connection */
    uint32_t refCount;                  /**< Reference count for this client->process connection */
} IPC_WrapperClientServerRef_struct;

/** @brief This is for the list of active server connections in a process. */
typedef struct IPC_WrapperServerCompId_struct_Tag
{
    IPC_WrapperComponent_struct *component; /**< Component entry for this connection */
    IPC_WrapperInterface_struct *interface; /**< Component interface entry */
    uint8_t index;                          /**< Index for this entry */
    uint8_t remoteControlNumber;            /**< Remote control number */
    uint8_t remoteComponentNumber;          /**< Remote component number */
    uint8_t remoteComponentIndex;           /**< Remote component index in the client connection list */
    uint8_t remoteInterfaceIndex;           /**< Remote interface index in the client connection list */
} IPC_WrapperServerCompId_struct;


/** @brief This strucutre is used for client connection information */
typedef struct IPC_WrapperClientConnection_struct_Tag
{
    IPC_WrapperClientComponentInterfaceRef_struct  *client_if;          /**< Client component interface reference */
    IPC_WrapperClientCompRef_struct                *client_comp_ref;    /**< Client component reference */
} IPC_WrapperClientConnection_struct;

/** @brief This strucutre is used to form a list of client/server requests to be process by pool threads */
typedef struct IPC_WrapperEventQueue_struct_Tag
{
    bool is_server;  /**< flag to identify if this is a server / client */
    union
    {
        IPC_WrapperServerCompId_struct   *serv_comp_id;     /**< Server component id reference */
        IPC_WrapperClientConnection_struct client_conn;     /**< Client connection information */
    } conn_data;
} IPC_WrapperEventQueue_struct;

/*************************** FUNCTION PROTOTYPES ***********************/

/**
 * @brief Append new node to the list
 * @param[in] list List to be added on
 * @param[in] data Node data
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_DlistNodeAppend(SYSTEMUTIL_DLIST_List_t list, void *data);

/**
 * @brief Remove an specific node from the list
 * @param[in] list List to be removed from
 * @param[in] data_node Node to be deleted
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_DList_NodeDataDel(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t data_node);

/**
 * @brief Remove the Dlist
 * @param[in] dlist List to be removed
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_DList_Remove(SYSTEMUTIL_DLIST_List_t dlist);

/**
 * @brief Search action name in the list.
 * @param[in]  data   list node to be compared.
 * @param[in]  key    user defined key to be used in comparison function :
 *                           action name.
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
int32_t IPC_DList_FindListNode(const void *data, const void *key);

/**
 * @brief Search for a free index in the DList.
 * @param[in]  dList   list to be searched in
 * @param[in]  max_index    maximum value of index permitted
 * @retval free index - value between 0 and max_index (both inclusive).
 * @retval -1 on error or if no free index was found.
 */
int32_t IPC_Dlist_GetFreeIndex (SYSTEMUTIL_DLIST_List_t dList, uint32_t max_index);

/**
 * IPC Client close connection
 * @param client_comp_ref - client component reference node
 * @param client_comp_if_ref - client component reference instance node
 * @param client_close_flag - true if this is a client close request, false if it is a server -> client close request
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_WRAPPER_ClientCloseConnection( IPC_WrapperClientCompRef_struct *client_comp_ref,
                                                 IPC_WrapperClientComponentInterfaceRef_struct * client_comp_if_ref,
                                                 bool client_close_flag );
/**
 * IPC Server close connection
 * @param serverHandle - Server node
 * @retval #IPC_WRAPPER_STATUS_OK on success.
 * @retval #IPC_WRAPPER_STATUS_ERROR on failure.
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCloseConnection(IPC_WrapperComponent_struct *server_node);

#endif

