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

#include <stdio.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>
#include "diag_log.h"
#include "ipc_tl_common.h"
#include "ipc_tl_client.h"
#include "ipc_tl_server.h"
#include "ipc_server.h"
#include "ipc_client.h"
#include "ipc_wrapper.h"
#include "ipc_wrapper_private.h"
#include "memman.h"
#include "systemconfig_common.h"
#include "systemutil_tbx.h"
#include "systemutil_tbx_mempool.h"
#include "systemutil_thread.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

/***************************** MACROS *********************************/

#define IPC_WRAPPER_CLIENT_DISC_OK                                  0U /**< Identifier used for successful client discovery by server */
#define IPC_WRAPPER_CLIENT_DISC_FAIL                                1U /**< Identified used for client discovery failure by a server */

/** Message queue events */
#define IPC_TL_WRAPPER_CONNECTION_ESTABLISHED                       0xFFFFFFFDU /**<  Client event to be sent to server after successful connection establishment */

/** Config file properties */
#define IPC_WRAPPER_CONFIG_FILE_NAME                (char*)"ipc.cfg"                        /**< IPC Wrapper config file name */
#define IPC_WRAPPER_DIAG_SEGMENT_NAME               (char*)"IPC_WRAPPER"                    /**< IPC Wrapper diag segment name */
#define IPC_WRAPPER_MEMPOOL_PREFIX                  (char*)"IPC_WRAPPER_POOL"               /**< IPC Wrapper memory pool prefix */
#define IPC_WRAPPER_POOL_THREAD_NAME                (char*)"IPC_WRAPPER_POOL_THREAD"        /**< IPC Wrapper helper thread name */
#define IPC_WRAPPER_SVR_CTRL_THREAD_NAME            (char*)"IPC_WRAPPER_SVR_CTRL_THREAD"    /**< IPC Wrapper server control thread name */
#define IPC_WRAPPER_CLI_CTRL_THREAD_NAME            (char*)"IPC_WRAPPER_CLI_CTRL_THREAD"    /**< IPC Wrapper client control thread name */
#define IPC_WRAPPER_CONFIG_SECTION                  (char*)"IPC_WRAPPER_CONFIG"             /**< IPC Wrapper config section name */
#define IPC_WRAPPER_POOL_THREAD_COUNT               (char*)"POOL_THREAD_COUNT"              /**< IPC Wrapper pool thread count config file property */
#define IPC_WRAPPER_MAX_SERVER_COUNT                (char*)"MAX_SERVER_COUNT_PER_PROCESS"   /**< IPC Wrapper config max server count per process property */
#define IPC_WRAPPER_MAX_INTERFACE_COUNT             (char*)"MAX_INTERFACE_COUNT_PER_SERVER" /**< IPC Wrapper config maximum interface count per server property */
#define IPC_WRAPPER_SYSINIT_COMP_LOCATION           (char*)"SYSINIT_COMP_LOCATION"          /**< IPC Wrapper config sysinit component location property */
#define IPC_WRAPPER_SSM_COMP_LOCATION               (char*)"SSM_COMP_LOCATION"              /**< IPC Wrapper config SSM component location property */
#define IPC_WRAPPER_SYSINIT_IPC_ADDRESS             (char*)"ipcp://SYSINIT_0/"              /**< SYSINIT IPC address */
#define IPC_WRAPPER_SSM_IPC_ADDRESS                 (char*)"ipcp://SSM_0"                   /**< SSM IPC address */
#define IPC_WRAPPER_COMP_SHARED_MUTEX_TAG           (char*)"_COMP_MUTEX"                    /**< Shared component mutex suffix */

#define IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN       (11U)                                   /**< Length of #IPC_WRAPPER_COMP_SHARED_MUTEX_TAG */
#define IPC_WRAPPER_INVALID_SERVER_INDEX            (0xFFU)                                 /**< Invalid server index macro */
#define IPC_WRAPPER_INITIAL_COMP_ID                 (1U)                                    /**< Initial component id */
#define IPC_WRAPPER_MAX_CLIENT_TO_PROCESS_CONN      (0xFFU)                                 /**< Maximum client to process connections supported */
#define IPC_WRAPPER_MAX_CLIENT_COMP_REF_CONN        (0xFFU)                                 /**< Maximum client to component reference connections supported */
#define IPC_WRAPPER_MAX_CLIENT_COMP_REF_INTERFACES  (0xFFU)                                 /**< Maximum client to component interface connections supported  */
#define IPC_WRAPPER_MAX_SERVER_COMP_ID_COUNT        (0xFFU)                                 /**< Maximum server connection supported out of this process */
#define IPC_WRAPPER_INVALID_IPC_CONN_HANDLE         (0U)                                    /**< Invalid IPC connection handle */
#define IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX       (0xFFU)                                 /**< Maximum Valid IPC connection handle index supported out of this process */
#define IPC_WRAPPER_MAX_MSG_TIMEOUT                 (5000U)                                 /**< Maximum message timeout in pool threads - 5 Seconds */
#define CLIENT_CLOSE_RESPONSE_TIMEOUT               (5U)                                    /**< Maximum timeout for client close response from server */
#define SERVER_CLOSE_RESPONSE_TIMEOUT               (5U)                                    /**< Maximum timeout for server close response from client */

/** @brief Macros used to extract information from client / server handles */
#define EXTRACT_LOCAL_SERVER_IDX_CLIENT_HDL(hdl) (*((uint8_t *)hdl) - 1U)              /**<  Local server index from client handle */
#define EXTRACT_REMOTE_COMPONENT_HANDLE_CLIENT_HDL(hdl) *(((uint8_t *)hdl)+1)          /**<  Extract remote component handle from client handle */
#define EXTRACT_LOCAL_IF_IDX_CLIENT_HDL(hdl) *(((uint8_t *)hdl)+2)                     /**<  Extract local interface index from client handle  */
#define EXTRACT_LOCAL_COMPONENT_IDX_CLIENT_HDL(hdl) *(((uint8_t *)hdl)+3)              /**<  Extract local component index from client handle */

/*************************** TYPE DEFINITIONS  ***************************/

/** @brief First stage discovery message between client and server.
  */
typedef struct {
    uint8_t componentIndex;             /**< Component index for the stage 1 discovery message */
    uint8_t * interface;                /**< Interface entry */
} ifDiscStageOneReq_t;

/**
  * @brief First stage discovery response from server to client. In response to #ifDiscStageOneReq_t.
  */
typedef struct {
    IPC_ComponentVersion version;       /**< Component version */
    uint8_t result;                     /**< Discovery response result */
    uint8_t connIndex;                  /**< Connection index  */
    uint8_t * name;                     /**< Component name */
} ifDiscResp_t;

/** @brief Second stage discovery message from client to server */
typedef struct {
    IPC_ClientVersion version;          /**< Client version */
    uint8_t connIndex;                  /**< Connection index */
    uint8_t clientNum;                  /**< Local client number */
    uint8_t compIndex;                  /**< Local component index */
    uint8_t ifIndex;                    /**< Local interface index  */
    uint8_t *threadinfoName;            /* Connection thread config name */
} ifDiscStageTwoReq_t;

/** @brief Control message indicating an incoming message to a server */
typedef struct {
    uint8_t hdl;                        /**< Server connection handle */
} msgClientIncoming_t;

/** @brief Control message indicating an incoming message to a client */
typedef struct {
    uint8_t componentIndex;             /**< Local component index */
    uint8_t interfaceIndex;             /**< Local interface index */
} msgServerIncoming_t;

/** @brief Control message indicating a client close connection event to a server */
typedef struct {
    IPC_ComponentVersion version;       /**< Component version */
    uint8_t connIndex;                  /**< Server connection index */
    bool    from_client;                /**< client -> server close message if true or self close message from server if false */
} clientServerClose_t;

/** @brief Control message indicating a server close connection event to a client */
typedef struct {
    uint8_t componentIndex;                 /**< Local client-> component connection index */
    uint8_t interfaceIndex;                 /**< Local interface index in the client connection list */
} serverClientClose_t;

/** @brief Control message to be sent to client / server control threads indicating a
  *  client / server message
  */
typedef struct
{
    uint32_t event;                         /**< Control message type */
    union {
        ifDiscStageOneReq_t discOne;        /**< Interface discovery stage one */
        ifDiscResp_t discResp;              /**< Interface discovery response */
        ifDiscStageTwoReq_t discTwo;        /**< Interface discovery stage two */
        clientServerClose_t clClose;        /**< Client to server close message */
        msgClientIncoming_t clIncoming;     /**< Incoming client message to server */
        msgServerIncoming_t srvIncoming;    /**< Incoming server message to client */
        serverClientClose_t serverClose;    /**< Server to client close message */
    } msg;
} IPC_WRAPPER_CtrlMsg;

/*************************** GLOBAL VARIABLES  ***************************/

/** @brief IPC Wrapper memory pool */
MEMMAN_API_MemoryPoolHandle *g_IPC_WRAPPER_mempool;

/** @brief IPC Wrapper diag segment */
DIAG_LOG_uiSegmentId_t g_IPC_WRAPPER_segment;

/** @brief IPC Wrapper systemutil context */
SYSTEMUTIL_CTX_Context g_IPC_WRAPPER_context;

/** @brief  IPC Wrapper server handle */
static IPC_TL_Handle f_IPC_WRAPPER_server_handle = IPC_TL_NULL_HANDLE;

/** @brief Maximum components supported */
static uint32_t f_IPC_WRAPPER_maxComponents = 0U;

/** @brief Maximum interfaces per component supported  */
static uint32_t f_IPC_WRAPPER_maxInterfaces = 0U;

/** @brief  Number of pool threads */
static uint32_t f_IPC_WRAPPER_numPoolThreads = 0U;

/** @brief IPC Server initialisation count */
static uint32_t f_IPC_WRAPPER_server_init_count = 0U;

/** @brief  IPC Client initialisation count */
static uint32_t f_IPC_WRAPPER_client_init_count = 0U;

/** @brief Process name */
static char f_IPC_WRAPPER_pname[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];

/** @brief  Process name length */
static uint32_t f_IPC_WRAPPER_pnamelen = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN;

/** @brief  SYSINIT Process location (used to setup IPC connection) */
static char f_IPC_WRAPPER_SysinitLoc[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];

/** @brief  SSM Process location (used to setup IPC connection) */
static char f_IPC_WRAPPER_SsmLoc[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];

/** @brief  List of pool threads for this process */
static SYSTEMUTIL_THR_Thread_t * f_IPC_WRAPPER_PoolThread = NULL;

/** @brief  Server control thread for this process */
static SYSTEMUTIL_THR_Thread_t f_IPC_WRAPPER_CtrlThread = SYSTEMUTIL_THR_INITIALIZER;

/** @brief Mutex for server interface  */
static SYSTEMUTIL_THR_Mutex_t f_IPC_WRAPPER_server_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** @brief  Mutex for client interface */
static SYSTEMUTIL_THR_Mutex_t f_IPC_WRAPPER_client_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** @brief  Mutex used for client open message processing */
static SYSTEMUTIL_THR_Mutex_t f_IPC_WRAPPER_client_open_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** @brief Mutex used by pool threads and control threads for message processing */
static SYSTEMUTIL_THR_Mutex_t f_IPC_WRAPPER_pool_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** @brief  condition variable used by client open message processing */
static SYSTEMUTIL_THR_Cond_t f_IPC_WRAPPER_client_open_cond = SYSTEMUTIL_THR_COND_INITIALIZER;

/** @brief  Condition variables used by pool threads and control threads for message processing */
static SYSTEMUTIL_THR_Cond_t f_IPC_WRAPPER_pool_cond = SYSTEMUTIL_THR_COND_INITIALIZER;

/** @brief  Shutdown flag used by threads to terminate themselves upon shutdown */
static bool f_IPC_WRAPPER_pool_shutdown = false;

/** @brief  Keeps track of the server's response for the client open message */
static bool f_IPC_WRAPPER_client_open_flag = false;

/** @brief  Contains server reply for client open message */
static uint8_t * f_IPC_WRAPPER_client_open_message = NULL;

/** @brief Semaphore used for server -> client close connection acknowledgement */
static sem_t f_clientCloseRespSem;

/** @brief Semaphore used for server self close connection acknowledgement */
static sem_t f_serverCloseRespSem;

/** @brief Event list referred by #IPC_WrapperEventQueue_struct. Events to be posted by
  *  client /server control threads and subsequently processed by pool threads.
  */
static SYSTEMUTIL_DLIST_List_t f_IPC_WRAPPER_event_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/** @brief List of IPC servers in this process */
static SYSTEMUTIL_DLIST_List_t f_IPC_WRAPPER_components = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/** @brief Count of the IPC servers in this process represented by #f_IPC_WRAPPER_components list */
static uint32_t f_IPC_WRAPPER_server_component_ref_count = 0U;

/** @brief This is for the list of active server connections in a process.  Represented by node list of #IPC_WrapperServerCompId_struct */
static SYSTEMUTIL_DLIST_List_t f_IPC_WRAPPER_server_component_id = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/** @brief  Number of server connections in the process */
static uint32_t f_IPC_WRAPPER_server_component_id_count = 0U;

/** @brief  List of Valid IPC Connection Handles */
static IPC_ConnectionHandle f_IPC_WRAPPER_valid_conn_handle_list[IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX];

/** @brief List of client connections to each of the other processes. List of nodes of type #IPC_WrapperClientServerRef_struct */
static SYSTEMUTIL_DLIST_List_t f_IPC_WRAPPER_client_server_ref = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/** @brief  Number of client to process connections */
static uint32_t f_IPC_WRAPPER_client_server_ref_count = 0U;

/** @brief List of client connections out of the process. Node list of type #IPC_WrapperClientCompRef_struct */
static SYSTEMUTIL_DLIST_List_t f_IPC_WRAPPER_client_component_ref = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

/** @brief  Number of client component references in the process */
static uint32_t f_IPC_WRAPPER_client_component_ref_count = 0U;

/********************* LOCAL FUNCTION PROTOTYPES  ************************/

/**
 * Thread create routine
 * @param thread - SYSTEMUTIL thread handle
 * @param thread_name - Thread Name
 * @param start_routine - Function pointer to the start routine
 * @param arg - Arguments to the start routine
 * @param detach_state - Thread detach option
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                                              const char *             thread_name,
                                              void *(*start_routine)(void* routine_args),
                                              void                     *arg,
                                              uint32_t                 detatch_state);

/**
 * Add IPC WRAPPER event to queue which will be processed by pool threads.
 * @param is_server - server message if true / client message if false
 * @param event_data - Event data
 * @retval server_index if successful
 * @retval #IPC_WRAPPER_INVALID_SERVER_INDEX for failure
 */
static uint8_t IPC_WRAPPER_GetServerIndexFromConnectionHandle(IPC_ConnectionHandle conn_handle);

/**
 * Validate the IPC Connection Handle.
 * @param conn_handle - IPC Connection Handle
 * @param conn_handle_index - Index of the given IPC Connection Handle from the list, if found
 * @retval #true - if successful
 * @retval #false - otherwise
 */
static bool IPC_WRAPPER_IsValidConnectionHandle(IPC_ConnectionHandle conn_handle, uint8_t *conn_handle_index);

/**
 * Find Free IPC Connection Handle Slot.
 * @param conn_handle_index - index of the free IPC Connection Handle from the list
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_FindFreeConnectionHandleSlot(uint8_t *conn_handle_index);

/**
 * Add IPC WRAPPER event to queue which will be processed by pool threads.
 * @param is_server - server message if true / client message if false
 * @param event_data - Event data
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_AddToEventQueue(bool is_server, void *event_data);

/**
 * Remove the expired events from process queue.
 * @param is_server - server message if true / client message if false
 * @param event_data - Event data
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_RemoveFromEventQueue(bool is_server, void *event_data);


/**
 * IPC Wrapper Server Control thread. Receives various messages from all the processes.
 * @arg User argument
 * @retval pointer with return value
 */
static void *IPC_WRAPPER_ServerControlThread(void *arg);

/**
 * IPC Wrapper client control thread. Receives all client messages from different processes.
 * @param arg - User argument
 * @retval pointer with return value
 */
static void *IPC_WRAPPER_ClientControlThread(void *arg);

/**
 * IPC Wrapper Pool thread to process messages from server / client control threads
 * @param arg - User argument
 * @retval pointer with return value
 */
static void *IPC_WRAPPER_PoolThread(void *arg);

/**
 * Shutdown IPC WRAPPER interface
 * @param None
 * @retval #IPC_WRAPPER_STATUS_OK upon successful completion.
 * @retval #IPC_WRAPPER_STATUS_ERROR on any error.
 */
static SYSTEM_STATUS IPC_WRAPPER_Shutdown(void);

/**
 * Serialise IPC_WRAPPER Control message
 * @param ctrlMessage
 * @param message
 */
static void IPC_WRAPPER_serialiseControlMessage(IPC_WRAPPER_CtrlMsg * ctrlMessage, uint8_t ** message, uint16_t * msgLength);

/**
 * Deserialise IPC WRAPPER control queue messages
 * @param ctrlMessage - Message decode structure for control messages
 * @param message
 */
static void IPC_WRAPPER_deserialiseControlMessage(IPC_WRAPPER_CtrlMsg * ctrlMessage, uint8_t * message);

/**
 * @brief IPC wrapper Create various server lists
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_CreateServerLists(void);

/**
 * @brief IPC wrapper Create various client lists
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_CreateClientLists(void);

/**
 * @brief Lock a mutex object.
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_MutexLock(pthread_mutex_t *mutex);

/**
 * @brief Unlock a mutex object.
 * @retval #IPC_WRAPPER_STATUS_OK if successful
 * @retval #IPC_WRAPPER_STATUS_ERROR otherwise
 */
static SYSTEM_STATUS IPC_WRAPPER_MutexUnlock(pthread_mutex_t *mutex);


/************************* FUNCTION DEFINITIONS **************************/

/**
 * @brief IPC wrapper context alloc memory function
 * @param[in] size The size of the block to allocate
 * @retval Pointer to the memory buffer
 */
static void *IPC_WRAPPER_CtxMalloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, size);
}

/**
 * @brief IPC wrapper context free memory function
 * @param[in] ptr Memory pointer
 * @retval #IPC_WRAPPER_STATUS_OK upon successful completion.
 * @retval #IPC_WRAPPER_STATUS_ERROR on any error.
 */
static SYSTEM_STATUS IPC_WRAPPER_CtxFree(void *ptr)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_CtxFree");

    if(MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, ptr) != MEMMAN_API_STATUS_OK)
    {
        IPC_WRAPPER_DBG_ERROR(("MEMMAN_API_FreeStaticP returned error"));
    }
    else
    {
        status = IPC_WRAPPER_STATUS_OK;
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @brief IPC wrapper context print message
 * @param[in] msg Message to print
 * @retval 0 if successful.
 * @retval non-zero on any error.
 */
static int IPC_WRAPPER_CtxPrintMsg(char *msg)
{
    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_CtxPrintMsg");

    msg = msg;
    IPC_WRAPPER_DBG_INFO(("%s", msg));

    IPC_WRAPPER_DBG_FN_EXIT(0U);
    return 0;
}

/**
 * @brief IPC wrapper context print error message
 * @param[in] msg Error message
 * @retval 0 if successful
 * @retval non-zero on any error.
 */
static int IPC_WRAPPER_CtxPrintError(char *msg)
{
    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_CtxPrintError");

    msg = msg;
    IPC_WRAPPER_DBG_ERROR(("%s", msg));

    IPC_WRAPPER_DBG_FN_EXIT(0U);

    return 0;
}

/**
 * @link IPC_WRAPPER_CreateServerLists() IPC_WRAPPER_CreateServerLists() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_CreateServerLists(void)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_CreateServerLists");

    /* Check to see if all the lists are in an un-initialised state */
    if((f_IPC_WRAPPER_components != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (f_IPC_WRAPPER_server_component_id != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        IPC_WRAPPER_DBG_ERROR(("One of the lists not empty f_IPC_WRAPPER_components 0x%x, f_IPC_WRAPPER_server_component_id 0x%x",
                                f_IPC_WRAPPER_components, f_IPC_WRAPPER_server_component_id));
        status = IPC_WRAPPER_STATUS_ERROR;
    }

    IPC_WRAPPER_DBG_INFO(("Creating the Server list in %s", f_IPC_WRAPPER_pname));

    /* Create the list */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_IPC_WRAPPER_components,
                                                     g_IPC_WRAPPER_context,
                                                     SYSTEMUTIL_DLIST_COUNT_T_MAX)))
    {
        status = IPC_WRAPPER_STATUS_ERROR;
        IPC_WRAPPER_DBG_ERROR(("Failed to create server list"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_IPC_WRAPPER_server_component_id,
                                                         g_IPC_WRAPPER_context,
                                                         SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            status = IPC_WRAPPER_STATUS_ERROR;
            IPC_WRAPPER_DBG_ERROR(("Failed to create server connection list"));
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}

/**
 * @link IPC_WRAPPER_CreateClientLists() IPC_WRAPPER_CreateClientLists() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_CreateClientLists(void)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_CreateClientLists");

    /* Check to see if all the lists are in an un-initialised state */
    if((f_IPC_WRAPPER_client_server_ref != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (f_IPC_WRAPPER_client_component_ref != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        IPC_WRAPPER_DBG_ERROR(("One of the lists not empty f_IPC_WRAPPER_client_server_ref 0x%x, f_IPC_WRAPPER_client_component_ref 0x%x",
                                f_IPC_WRAPPER_client_server_ref, f_IPC_WRAPPER_client_component_ref));
        status = IPC_WRAPPER_STATUS_ERROR;
    }

    IPC_WRAPPER_DBG_INFO(("Creating the Client Server Reference list in %s", f_IPC_WRAPPER_pname));

    /* Create the list */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_IPC_WRAPPER_client_server_ref,
                                                     g_IPC_WRAPPER_context,
                                                     SYSTEMUTIL_DLIST_COUNT_T_MAX)))
    {
        status = IPC_WRAPPER_STATUS_ERROR;
        IPC_WRAPPER_DBG_ERROR(("Failed to create client server reference list"));
    }
    else
    {
        IPC_WRAPPER_DBG_INFO(("Creating Client component reference list in %s", f_IPC_WRAPPER_pname));
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_IPC_WRAPPER_client_component_ref,
                                                         g_IPC_WRAPPER_context,
                                                         SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            status = IPC_WRAPPER_STATUS_ERROR;
            IPC_WRAPPER_DBG_ERROR(("Failed to create client component reference list"));
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}

/**
 * @link IPC_WRAPPER_MutexLock() IPC_WRAPPER_MutexLock() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_MutexLock(pthread_mutex_t *mutex)
{
    SYSTEM_STATUS l_status = IPC_WRAPPER_STATUS_ERROR;

    IPC_WRAPPER_DBG_DECLARE("IPC_WRAPPER_MutexLock");

    if (NULL == mutex)
    {
        IPC_WRAPPER_DBG_ERROR(("NULL pointer passed for mutex"));
    }
    else if (pthread_mutex_lock(mutex) != 0)
    {
        IPC_WRAPPER_DBG_ERROR(("Unable to lock the mutex. errno %d", errno));
    }
    else
    {
        l_status = IPC_WRAPPER_STATUS_OK;
    }
    return l_status;
}

/**
 * @link IPC_WRAPPER_MutexUnlock() IPC_WRAPPER_MutexUnlock() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_MutexUnlock(pthread_mutex_t *mutex)
{
    SYSTEM_STATUS l_status = IPC_WRAPPER_STATUS_ERROR;

    IPC_WRAPPER_DBG_DECLARE("IPC_WRAPPER_MutexUnlock");

    if (NULL == mutex)
    {
        IPC_WRAPPER_DBG_ERROR(("NULL pointer passed for mutex"));
    }
    else if (pthread_mutex_unlock(mutex) != 0)
    {
        IPC_WRAPPER_DBG_ERROR(("Unable to unlock the mutex. errno %d", errno));
    }
    else
    {
        l_status = IPC_WRAPPER_STATUS_OK;
    }

    return l_status;
}

/**
 * @link IPC_WRAPPER_Init() IPC_WRAPPER_Init() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_Init(bool is_server)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    int fd = 0;
    uint32_t i = 0U;
    uint32_t sysinit_process_str_len = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN;
    uint32_t ssm_process_str_len = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN;
    SYSTEMCONFIG_HANDLE l_configHandle = SYSTEMCONFIG_HANDLE_INVALID;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_Init");

    g_IPC_WRAPPER_segment = g_IPC_WRAPPER_segment;

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        status = IPC_WRAPPER_STATUS_ERROR;
        /* DIAG not initialised yet. Can't print any message here */
    }
    else if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex);
        status = IPC_WRAPPER_STATUS_ERROR;
        /* DIAG not initialised yet. Can't print any message here */
    }
    else
    {
        if ((f_IPC_WRAPPER_server_init_count == 0U) && (f_IPC_WRAPPER_client_init_count == 0U))
        {
            /* Initialise array sizes */
            f_IPC_WRAPPER_server_component_ref_count = 1U;
            f_IPC_WRAPPER_server_component_id_count = 0U;
            f_IPC_WRAPPER_client_server_ref_count = 0U;
            f_IPC_WRAPPER_client_component_ref_count = 0U;
            memset(&f_IPC_WRAPPER_valid_conn_handle_list, IPC_WRAPPER_INVALID_IPC_CONN_HANDLE,
                   (IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX * sizeof(IPC_ConnectionHandle)));

            /* Configure DIAG */
            if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
            {
                status = IPC_WRAPPER_STATUS_ERROR;
            }
            else if (DIAG_LOG_RegisterTraceSegment(IPC_WRAPPER_DIAG_SEGMENT_NAME, (uint32_t)strlen(IPC_WRAPPER_DIAG_SEGMENT_NAME) + 1U, NULL, &g_IPC_WRAPPER_segment) != DIAG_LOG_STATUS_SUCCESS)
            {
                status = IPC_WRAPPER_STATUS_ERROR;
            }
            else
            {
                status = IPC_WRAPPER_STATUS_ERROR;

                (void)DIAG_LOG_FormatTraceSegment(g_IPC_WRAPPER_segment, "", "", "%p %t %f@%l");

                /* Initialise SYSTEM CONFIG */
                if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise SYSTEMCONFIG"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(IPC_WRAPPER_CONFIG_FILE_NAME, &l_configHandle)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to open config file"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                                                           IPC_WRAPPER_CONFIG_SECTION,
                                                                           IPC_WRAPPER_POOL_THREAD_COUNT,
                                                                           &f_IPC_WRAPPER_numPoolThreads)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get pool thread count from config"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                                                           IPC_WRAPPER_CONFIG_SECTION,
                                                                           IPC_WRAPPER_MAX_SERVER_COUNT,
                                                                           &f_IPC_WRAPPER_maxComponents)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get component count from config"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                                                           IPC_WRAPPER_CONFIG_SECTION,
                                                                           IPC_WRAPPER_MAX_INTERFACE_COUNT,
                                                                           &f_IPC_WRAPPER_maxInterfaces)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get interface count from config"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                                                           IPC_WRAPPER_CONFIG_SECTION,
                                                                           IPC_WRAPPER_MAX_INTERFACE_COUNT,
                                                                           &f_IPC_WRAPPER_maxInterfaces)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get interface count from config"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(l_configHandle,
                                                                          IPC_WRAPPER_CONFIG_SECTION,
                                                                          IPC_WRAPPER_SYSINIT_COMP_LOCATION,
                                                                          &sysinit_process_str_len,
                                                                          f_IPC_WRAPPER_SysinitLoc)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get SYSINIT process location"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(l_configHandle,
                                                                          IPC_WRAPPER_CONFIG_SECTION,
                                                                          IPC_WRAPPER_SSM_COMP_LOCATION,
                                                                          &ssm_process_str_len,
                                                                          f_IPC_WRAPPER_SsmLoc)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get SSM process location"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(l_configHandle)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to close config file"));
                }
                else if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise MEMMAN_API"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise SYSTEMUTIL_THR"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("Failed to initialise SYSTEMUTIL_TBX"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_MPOOL_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise SYSTEMUTIL_TBX_MPOOL"));
                }
                else if (!SYSTEM_STATUS_IS_OK(IPC_TL_SERVER_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise IPC_TL_SERVER"));
                }
                else if (!SYSTEM_STATUS_IS_OK(IPC_TL_CLIENT_Init()))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to initialise IPC_TL_CLIENT"));
                }
                else if (SYSTEMUTIL_DLIST_Init()!= SYSTEMUTIL_STATUS_OK)
                {
                    IPC_WRAPPER_DBG_ERROR(("SYSTEMUTIL DLIST library initialisation failed"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&g_IPC_WRAPPER_context,
                                                                           IPC_WRAPPER_CtxMalloc,
                                                                           IPC_WRAPPER_CtxFree,
                                                                           IPC_WRAPPER_CtxPrintMsg,
                                                                           IPC_WRAPPER_CtxPrintError)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to create context"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_MPOOL_Create(g_IPC_WRAPPER_context,
                                                                          &g_IPC_WRAPPER_mempool,
                                                                          IPC_WRAPPER_CONFIG_FILE_NAME,
                                                                          IPC_WRAPPER_MEMPOOL_PREFIX,
                                                                          true)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to create memory pool"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_GetProcessName(f_IPC_WRAPPER_pname,
                                                                            &f_IPC_WRAPPER_pnamelen)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to get process name"));
                }
                else if (!SYSTEM_STATUS_IS_OK(IPC_TL_SERVER_Create((uint8_t *)f_IPC_WRAPPER_pname,
                                                                   &f_IPC_WRAPPER_server_handle,
                                                                   g_IPC_WRAPPER_context,
                                                                   (uint8_t *)IPC_WRAPPER_CONFIG_FILE_NAME,
                                                                   &fd)))
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to create IPC TL server"));
                }
                /* Create the required resources */
                else if(sem_init(&f_clientCloseRespSem, 0, 0U) == -1)
                {
                    IPC_WRAPPER_DBG_ERROR(("Failed to initialise client close response semaphore"));
                }
                else if(sem_init(&f_serverCloseRespSem, 0, 0U) == -1)
                {
                    IPC_WRAPPER_DBG_ERROR(("Failed to initialise server close response semaphore"));
                }
                else
                {
                    status = IPC_WRAPPER_STATUS_OK;
                    /* Append NULL terminators to the process names */
                    if(sysinit_process_str_len < SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN)
                    {
                        f_IPC_WRAPPER_SysinitLoc[sysinit_process_str_len] = '\0';
                    }
                    if(ssm_process_str_len < SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN)
                    {
                        f_IPC_WRAPPER_SsmLoc[ssm_process_str_len] = '\0';
                    }
                    IPC_WRAPPER_DBG_INFO(("Created IPC TL server"));
                }
            }

            /* If we are successful in creating IPCTL server, initialise the list of components */
            if (status == IPC_WRAPPER_STATUS_OK)
            {
                f_IPC_WRAPPER_pool_shutdown = false;
                f_IPC_WRAPPER_PoolThread = (SYSTEMUTIL_THR_Thread_t *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                              sizeof(SYSTEMUTIL_THR_Thread_t) * f_IPC_WRAPPER_numPoolThreads);
                if (NULL != f_IPC_WRAPPER_PoolThread)
                {
                    for (i = 0U; i < f_IPC_WRAPPER_numPoolThreads; i++)
                    {
                        (void)SYSTEMUTIL_THR_InitThreadParam(&f_IPC_WRAPPER_PoolThread[i]);

                        if (IPC_WRAPPER_ThreadCreate(&f_IPC_WRAPPER_PoolThread[i],
                                                     IPC_WRAPPER_POOL_THREAD_NAME,
                                                     IPC_WRAPPER_PoolThread,
                                                     NULL,
                                                     SYSTEMUTIL_THR_STATE_JOINABLE) != IPC_WRAPPER_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("FAILED to initialise pool thread %d", i));
                            status = IPC_WRAPPER_STATUS_ERROR;

                            if(i != 0U)
                            {
                                void * l_ret = NULL;

                                if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                                {
                                    IPC_WRAPPER_DBG_ERROR(("Failed to lock pool mutex"));
                                }
                                else
                                {
                                    f_IPC_WRAPPER_pool_shutdown = true;
                                    (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_pool_cond);

                                    /* Unlock mutex */
                                    if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        IPC_WRAPPER_DBG_ERROR(("Failed to unlock pool mutex"));
                                    }
                                }

                                do
                                {
                                    i--;
                                    IPC_WRAPPER_DBG_INFO(("Waiting for pool threads to exit"));
                                    (void)SYSTEMUTIL_THR_Join(&f_IPC_WRAPPER_PoolThread[i], &l_ret);
                                } while (i > 0U);
                            }

                            IPC_WRAPPER_DBG_INFO(("Pool threads terminated"));
                            break;
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_INFO(("Created IPC_WRAPPER pool thread #%d", i));
                        }
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("FAILED to allocate memory for pool threads and / or components"));
                    status = IPC_WRAPPER_STATUS_ERROR;
                }

                if (status == IPC_WRAPPER_STATUS_OK)
                {
                    if (IPC_WRAPPER_ThreadCreate(&f_IPC_WRAPPER_CtrlThread,
                                                 IPC_WRAPPER_SVR_CTRL_THREAD_NAME,
                                                 IPC_WRAPPER_ServerControlThread,
                                                 NULL,
                                                 SYSTEMUTIL_THR_STATE_JOINABLE) != IPC_WRAPPER_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("FAILED to initialise server control thread"));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    else if(f_IPC_WRAPPER_event_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Event list not empty, f_IPC_WRAPPER_event_list 0x%x",
                                                f_IPC_WRAPPER_event_list));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    /* Create the event queue for this process */
                    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_IPC_WRAPPER_event_list,
                                                                          g_IPC_WRAPPER_context,
                                                                          SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                    {
                        status = IPC_WRAPPER_STATUS_ERROR;
                        IPC_WRAPPER_DBG_ERROR(("Failed to create event list"));
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_INFO(("Created IPC_WRAPPER server control thread"));

                        /* Create various lists that we will need */
                        if(IPC_WRAPPER_CreateServerLists() != IPC_WRAPPER_STATUS_OK)
                        {
                            status = IPC_WRAPPER_STATUS_ERROR;
                        }
                        else if (IPC_WRAPPER_CreateClientLists() != IPC_WRAPPER_STATUS_OK)
                        {
                            status = IPC_WRAPPER_STATUS_ERROR;
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_INFO(("All the lists created successfully"));
                        }
                    }
                }
            }
        }
        else
        {
            IPC_WRAPPER_DBG_INFO(("IPC wrapper already initialised"));
        }

        /* Check the status */
        if(status == IPC_WRAPPER_STATUS_OK)
        {
            /* Check if this request is from client / server and increment the count respectively */
            if (is_server == true)
            {
                IPC_WRAPPER_DBG_INFO(("IPC wrapper initialised from IPCTL server"));
                f_IPC_WRAPPER_server_init_count++;
            }
            else
            {
                IPC_WRAPPER_DBG_INFO(("IPC wrapper initialised from IPCTL client"));
                f_IPC_WRAPPER_client_init_count++;
            }
        }
        else
        {
            IPC_WRAPPER_DBG_ERROR(("IPC wrapper initialisation failed. Free all resources"));

            /* Free the memory pools in case of error */
            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, f_IPC_WRAPPER_components);
            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, f_IPC_WRAPPER_PoolThread);

            /* Terminate the server */
            if(f_IPC_WRAPPER_server_handle != IPC_TL_NULL_HANDLE)
            {
                (void)IPC_WRAPPER_ServerTerminate(f_IPC_WRAPPER_server_handle);
            }
            (void)sem_destroy(&f_serverCloseRespSem);
            (void)sem_destroy(&f_clientCloseRespSem);
            (void)SYSTEMUTIL_TBX_MPOOL_Destroy(g_IPC_WRAPPER_context, g_IPC_WRAPPER_mempool);
            (void)SYSTEMUTIL_CTX_ContextDestroy(g_IPC_WRAPPER_context);
            (void)SYSTEMUTIL_DLIST_Term();
            (void)IPC_TL_CLIENT_Term();
            (void)IPC_TL_SERVER_Term();
            (void)SYSTEMUTIL_TBX_MPOOL_Term();
            (void)SYSTEMUTIL_THR_Term();
            (void)MEMMAN_API_Term();
            (void)SYSTEMCONFIG_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(g_IPC_WRAPPER_segment);
            (void)DIAG_LOG_Term();

        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_ServerCreate() IPC_WRAPPER_ServerCreate() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCreate(uint8_t const *componentName,
                                       IPC_ComponentVersion version,
                                       IPC_SERVER_ControlListener callback,
                                       uint32_t server_comp_name_index,
                                       IPC_SERVER_Address *address,
                                       IPC_SERVER_Handle *serverHandle)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    int fd = 0;
    uint32_t name_len;
    uint8_t *addressStr = NULL;
    uint8_t comp_index;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperComponent_struct *server_instance = NULL;
    IPC_WrapperListSearchKey_struct search_key;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerCreate");
    IPC_WRAPPER_DBG_PARAM(("componentName =0x%x, version = 0x%x, callback 0x%x,server_comp_name_index=0x%x, address 0x%x, serverHandle 0x%x",
                           componentName, version, callback,server_comp_name_index, address, serverHandle));

    /* Check the params */
    if((componentName == NULL) || (callback == NULL) || (address == NULL) || (serverHandle == NULL))
    {
        IPC_WRAPPER_DBG_ERROR(("One of the params is a NULL pointer"));
    }
    else
    {
        /* Initialise the server handle */
        *serverHandle = IPC_HANDLE_INVALID;

        /* Lock mutex */
        if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            IPC_WRAPPER_DBG_ERROR(("Failed to lock server mutex"));
        }
        else
        {
            if (f_IPC_WRAPPER_server_init_count == 0U)
            {
                IPC_WRAPPER_DBG_ERROR(("IPC Server interface not initialised yet."));
            }
            else if ((f_IPC_WRAPPER_server_component_ref_count > f_IPC_WRAPPER_maxComponents) || (server_comp_name_index > f_IPC_WRAPPER_maxComponents))
            {
                IPC_WRAPPER_DBG_ERROR(("Reached maximum threshold %u for number of servers", f_IPC_WRAPPER_maxComponents));
            }
            else
            {
                status = IPC_WRAPPER_STATUS_OK;

                /* Find out if we already have this server */
                /* Prepare the search key */
                search_key.search_key_type = IPC_WrapperList_SearchKeyTypeName;
                search_key.key_data.name = (uint8_t *)componentName;

                /* Check to see if we already have this component registered */
                if(SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_components,
                                         (const void *)&search_key,
                                         IPC_DList_FindListNode) != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    IPC_WRAPPER_DBG_WARN(("Component already registered"));
                    status = IPC_WRAPPER_STATUS_ERROR;
                }
                else
                {
                    IPC_WRAPPER_DBG_INFO(("Instantiating the server for %s in %s", componentName, f_IPC_WRAPPER_pname));

                    node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                 sizeof(IPC_WrapperListNode_struct));

                    if (node == NULL)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node required by server %s", componentName));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    else
                    {
                        /* Allocate memory for the node data */
                        server_instance = (IPC_WrapperComponent_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                        sizeof(IPC_WrapperComponent_struct));
                        if(server_instance == NULL)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for server %s", componentName));
                            status = IPC_WRAPPER_STATUS_ERROR;
                        }
                        else
                        {
                            if (IPC_TL_SERVER_Create((uint8_t *)componentName,
                                                     &(server_instance->serverHandleTL),
                                                     g_IPC_WRAPPER_context,
                                                     (uint8_t *)IPC_CONFIG_FILENAME,
                                                     &fd) == IPC_TL_STATUS_OK)
                            {
                                name_len = strlen(f_IPC_WRAPPER_pname);
                                addressStr = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (name_len + 3U)); /* name+'_'+'X'+''\0' - where X is a uint8_t index */

                                if (NULL != addressStr)
                                {
                                    comp_index = (uint8_t)server_comp_name_index;
                                    (void)memcpy(addressStr, f_IPC_WRAPPER_pname, (size_t)name_len);
                                    *(addressStr + name_len) = (uint8_t)'_';
                                    *(addressStr + name_len + 1U) = comp_index;
                                    *(addressStr + name_len + 2U) = (uint8_t)'\0';
                                    address->localAddress = addressStr;
                                    address->remoteAddress = NULL;

                                    server_instance->ipc_addr = addressStr;

                                    name_len = (uint32_t)strlen((char *)componentName);
                                    server_instance->name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (name_len + 1U));

                                    if (NULL != server_instance->name)
                                    {
                                        char *l_name = NULL;
                                        int file_desc = 0;
                                        SYSTEMUTIL_THR_MutexAttr_t m_attr;
#ifndef ENABLE_ANDROID_SUPPORT
                                        mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                                                        (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                                                        (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);
#endif

                                        l_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN + 1U));

                                        if (NULL != l_name)
                                        {
#ifndef ENABLE_ANDROID_SUPPORT
                                            mode_t old_umask;
#endif

                                            (void)snprintf(l_name, (size_t)(name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN),
                                                           "%s%s", (char const *)componentName, IPC_WRAPPER_COMP_SHARED_MUTEX_TAG);

                                            l_name[name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN] = '\0';

#ifdef ENABLE_ANDROID_SUPPORT
                                            file_desc = android_shm_open((const char*)l_name, sizeof(SYSTEMUTIL_THR_Mutex_t), true);
#else
                                            old_umask = umask(0);

                                            /* Now create a new shared memory object */
                                            file_desc = shm_open(l_name, (int)((uint32_t)O_RDWR | (uint32_t)O_CREAT), l_mode);
                                            umask(old_umask);
#endif

                                            if(file_desc == -1)
                                            {
                                                status = IPC_WRAPPER_STATUS_ERROR;
#ifdef ENABLE_ANDROID_SUPPORT
                                                IPC_WRAPPER_DBG_ERROR(("Failed to open shared memory object %s", l_name));
#else
                                                IPC_WRAPPER_DBG_ERROR(("Failed to open shared memory object %s errno:- %d", l_name, errno));
#endif
                                            }
                                            else
                                            {
#ifndef ENABLE_ANDROID_SUPPORT
                                                if (0 != ftruncate(file_desc, (off_t)sizeof(SYSTEMUTIL_THR_Mutex_t)))
                                                {
                                                    status = IPC_WRAPPER_STATUS_ERROR;
                                                    IPC_WRAPPER_DBG_ERROR(("Failed to set shared memory size to %u", (sizeof(SYSTEMUTIL_THR_Mutex_t))));
                                                }
                                                else
#endif
                                                {
                                                    status = IPC_WRAPPER_STATUS_ERROR;
                                                    server_instance->comp_mutex = (SYSTEMUTIL_THR_Mutex_t *)mmap(0, sizeof(SYSTEMUTIL_THR_Mutex_t), (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, file_desc, 0);

                                                    if(server_instance->comp_mutex == MAP_FAILED)
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to mmap shared memory object fd: %i size %u", file_desc, (sizeof(SYSTEMUTIL_THR_Mutex_t))));
                                                    }
                                                    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrInit(&m_attr)))
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to initialise SYSTEMUTIL_THR_MutexAttr_t"));
                                                    }
                                                    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrSetPShared(&m_attr,
                                                                                                                     SYSTEMUTIL_THR_PROCESS_SHARED)))
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to set SYSTEMUTIL_THR_PROCESS_SHARED"));
                                                    }
                                                    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(server_instance->comp_mutex,
                                                                                                           &m_attr,
                                                                                                           g_IPC_WRAPPER_context)))
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to initialise queue shared mutex"));
                                                    }
                                                    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrDestroy(&m_attr)))
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to destroy SYSTEMUTIL_THR_MutexAttr_t"));
                                                    }
                                                    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&(server_instance->read_mutex),
                                                                                                          NULL,
                                                                                                          g_IPC_WRAPPER_context)))
                                                    {
                                                        IPC_WRAPPER_DBG_ERROR(("Failed to initialise server queue mutex"));
                                                    }
                                                    else
                                                    {
                                                        IPC_WRAPPER_DBG_INFO(("Component %s shared mutex %s created successfully", componentName, l_name));

                                                        /* Fill up the contents. Assign a search key (count) to the node and append to list */
                                                        server_instance->callback       = callback;
                                                        server_instance->interfaces = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                                                        server_instance->version        = version;
                                                        server_instance->interfaceCount = 0U;
                                                        (void)memcpy(server_instance->name, componentName, (size_t)(name_len + 1U));
                                                        server_instance->comp_idx = (uint8_t)server_comp_name_index;

                                                        IPC_WRAPPER_DBG_INFO(("Server instance created successfully f_IPC_WRAPPER_server_component_ref_count:%d",f_IPC_WRAPPER_server_component_ref_count));
                                                        f_IPC_WRAPPER_server_component_ref_count++;

                                                        node->node_type = IPC_WrapperListNodeTypeServer;
                                                        node->node_data = (void *)server_instance;

                                                        if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(f_IPC_WRAPPER_components,
                                                                                                      (void *) node)))
                                                        {
                                                            status = IPC_WRAPPER_STATUS_ERROR;
                                                            IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                                                            f_IPC_WRAPPER_server_component_ref_count--;
                                                        }
                                                        else
                                                        {
                                                            *serverHandle = (uint32_t)server_instance->comp_idx;
                                                            IPC_WRAPPER_DBG_INFO(("Server instance created successfully IPCAddress:%s",addressStr));
                                                            status = IPC_WRAPPER_STATUS_OK;
                                                        }
                                                    }
                                                }

#ifndef ENABLE_ANDROID_SUPPORT
                                                /* Close the file descriptor as it is no longer needed */
                                                close(file_desc);
#endif
                                            }

                                            if(status != IPC_WRAPPER_STATUS_OK)
                                            {
#ifdef ENABLE_ANDROID_SUPPORT
                                                android_shm_unlink((const char*)l_name, true);
#else
                                                (void)shm_unlink(l_name);
#endif
                                            }
                                            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_name);
                                        }
                                        else
                                        {
                                            IPC_WRAPPER_DBG_ERROR(("Couldn't allocate memory for comp shared mutex"));
                                            status = IPC_WRAPPER_STATUS_ERROR;
                                        }
                                    }
                                    else
                                    {
                                        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for storing server name"));
                                        status = IPC_WRAPPER_STATUS_ERROR;
                                    }
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_ERROR(("Failed to allocate memory. Terminate the server"));
                                    status = IPC_WRAPPER_STATUS_ERROR;
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("FAILED to create server"));
                                status = IPC_WRAPPER_STATUS_ERROR;
                            }
                        }
                    }
                }
            }

            /* Check status and clean up the resources if we have a problem */
            if(status != IPC_WRAPPER_STATUS_OK)
            {
                IPC_WRAPPER_DBG_WARN(("Cleaning up the resources as we weren't able to create the server instance"));

                if(server_instance != NULL)
                {
                    if (server_instance->name != NULL)
                    {
                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, server_instance->name);
                    }

                    if (addressStr != NULL)
                    {
                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, addressStr);
                    }

                    if (server_instance->serverHandleTL != IPC_TL_NULL_HANDLE)
                    {
                        (void)IPC_TL_SERVER_Terminate(server_instance->serverHandleTL);
                    }

                    if(server_instance->comp_mutex != NULL)
                    {
                        (void)SYSTEMUTIL_THR_MutexDestroy(server_instance->comp_mutex);
                        (void)munmap((void*)server_instance->comp_mutex, sizeof(SYSTEMUTIL_THR_Mutex_t));
                        (void)SYSTEMUTIL_THR_MutexDestroy(&(server_instance->read_mutex));
                    }

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, server_instance);
                }

                if (node != NULL)
                {
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, node);
                }
            }
            (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex);
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}


/**
 * @link IPC_WRAPPER_ServerAddInterface() IPC_WRAPPER_ServerAddInterface() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerAddInterface(IPC_SERVER_Handle serverHandle,
                                             const uint8_t *interfaceName,
                                             IPC_SERVER_InterfaceListener callback)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    uint32_t name_len;
    IPC_WrapperListSearchKey_struct search_key;
    bool mutex_locked = true;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperComponent_struct *server_node = NULL;
    IPC_WrapperInterface_struct *interface_instance = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerAddInterface");

    if((interfaceName == NULL) || (callback == NULL))
    {
        mutex_locked = false;
        IPC_WRAPPER_DBG_ERROR(("Invalid Param"));
    }
    /* Check for invalid handle */
    else if(serverHandle == IPC_HANDLE_INVALID)
    {
        mutex_locked = false;
        IPC_WRAPPER_DBG_ERROR(("Invalid IPC handle"));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        mutex_locked = false;
        IPC_WRAPPER_DBG_ERROR(("Failed to lock count mutex"));
    }
    else if (f_IPC_WRAPPER_server_init_count == 0U)
    {
        IPC_WRAPPER_DBG_ERROR(("IPC Server interface not initialised yet."));
    }
    else if (serverHandle > f_IPC_WRAPPER_server_component_ref_count)
    {
        IPC_WRAPPER_DBG_ERROR(("Server Handle out of range 0x%x", serverHandle));
    }
    else
    {
        /* Prepare the search key */
        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
        search_key.key_data.comp_idx = (uint8_t)serverHandle;

        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_components,
                                          (const void *)&search_key,
                                          IPC_DList_FindListNode);

        /* Check to see if we already have this interface registered. First find the component structure. */
        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /* Get node data */
            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            server_node = (IPC_WrapperComponent_struct *)(node->node_data);

            status = IPC_WRAPPER_STATUS_OK;

            /* Check to see if we already have a interface list for this server. If not, create it. */
            if (server_node->interfaces == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
                IPC_WRAPPER_DBG_INFO(("Creating the interface list for %s server", server_node->name));

                /* Create the list */
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&(server_node->interfaces),
                                                                 g_IPC_WRAPPER_context,
                                                                 SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                {
                    status = IPC_WRAPPER_STATUS_ERROR;
                    IPC_WRAPPER_DBG_ERROR(("Failed to create interface list"));
                }
                else
                {
                    /* Initialise the interface count for this server */
                    server_node->interfaceCount = 0U;
                }
            }
            /* Check the interface count */
            else if(server_node->interfaceCount == f_IPC_WRAPPER_maxInterfaces)
            {
                IPC_WRAPPER_DBG_ERROR(("Maximum interfaces reached for the server %s", server_node->name));
                node = NULL;
                server_node = NULL;
                status = IPC_WRAPPER_STATUS_ERROR;
            }
            else
            {
                IPC_WRAPPER_DBG_INFO(("The interface list already exists. Adding the interface"));
            }

            /* Now find out if we already have this interface in the list */
            if(SYSTEM_STATUS_IS_OK(status) && (server_node != NULL))
            {
                /* Prepare the search key */
                search_key.search_key_type = IPC_WrapperList_SearchKeyTypeName;
                search_key.key_data.name = (uint8_t *)interfaceName;

                /* Check to see if we already have this interface registered */
                if(SYSTEMUTIL_DLIST_Find(server_node->interfaces,
                                         (const void*)&search_key,
                                         IPC_DList_FindListNode) != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    IPC_WRAPPER_DBG_WARN(("Interface already registered"));
                    node = NULL;
                    server_node = NULL;
                    status = IPC_WRAPPER_STATUS_ERROR;
                }
                else
                {
                    IPC_WRAPPER_DBG_INFO(("Instantiating the interface %s for %s in %s",
                                          interfaceName, server_node->name, f_IPC_WRAPPER_pname));

                    node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                 sizeof(IPC_WrapperListNode_struct));

                    if (node == NULL)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node required by interface %s", interfaceName));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    else
                    {
                        /* Allocate memory for the interface */
                        interface_instance = (IPC_WrapperInterface_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                    sizeof(IPC_WrapperInterface_struct));
                        if(interface_instance == NULL)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for interface %s", interfaceName));
                            status = IPC_WRAPPER_STATUS_ERROR;
                        }
                        else
                        {
                            name_len = strlen((char *)interfaceName);
                            interface_instance->interfaceName        = (uint8_t *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                          (name_len + 1U));
                            if(interface_instance->interfaceName == NULL)
                            {
                                IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for interface name"));
                                status = IPC_WRAPPER_STATUS_ERROR;
                            }
                            else
                            {
                                interface_instance->interfaceIndex       = server_node->interfaceCount++;
                                (void)memcpy(interface_instance->interfaceName, interfaceName, (size_t)(name_len + 1U));
                                interface_instance->remoteInterfaceIndex = 0U;
                                interface_instance->callback             = callback;
                                node->node_type = IPC_WrapperListNodeTypeServerInterface;
                                node->node_data = (void *)interface_instance;
                                if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(server_node->interfaces,
                                                                             (void *) node)))
                                {
                                    status = IPC_WRAPPER_STATUS_ERROR;
                                    IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                                    server_node->interfaceCount--;
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_INFO(("Server interface %s -> %s added successfully!", server_node->name, interfaceName));
                                    status = IPC_WRAPPER_STATUS_OK;
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            IPC_WRAPPER_DBG_ERROR(("Unable to find the server with index 0x%x", serverHandle));
        }

        /* Check status and clean up the resources if we have a problem */
        if(status != IPC_WRAPPER_STATUS_OK)
        {
            IPC_WRAPPER_DBG_ERROR(("Failed to add server interface %s, clean up resources", interfaceName));

            if(node != NULL)
            {
                if(interface_instance != NULL)
                {
                    if (interface_instance->interfaceName != NULL)
                    {
                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, interface_instance->interfaceName);
                    }
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, interface_instance);
                }
                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, node);
            }
        }
    }

    if (mutex_locked == true)
    {
        /* Unlock the mutex */
        (void) SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex);
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}


/**
 * @link IPC_WRAPPER_ServerSend() IPC_WRAPPER_ServerSend() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerSend(IPC_ConnectionHandle conHandle,
                                     IPC_MessageId msgId,
                                     const uint8_t *message,
                                     uint16_t bytesLength)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    uint8_t server_index;
    uint8_t * l_message = NULL;
    uint16_t l_msgLen = 0U;
    IPC_WRAPPER_CtrlMsg ctrlMessage;
    IPC_WrapperListSearchKey_struct search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperServerCompId_struct *server_comp_id_ref = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerSend");

    if((message == NULL) && (bytesLength != 0U))
    {
        IPC_WRAPPER_DBG_ERROR(("Invalid Param"));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        IPC_WRAPPER_DBG_ERROR(("FAILED to lock mutex"));
    }
    else
    {
        server_index = IPC_WRAPPER_GetServerIndexFromConnectionHandle(conHandle);
        if (server_index != IPC_WRAPPER_INVALID_SERVER_INDEX)
        {
            /* Prepare the search key */
            search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
            search_key.key_data.comp_idx = server_index;

            list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_server_component_id,
                                              (const void *)&search_key,
                                              IPC_DList_FindListNode);
            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* Get node data */
                node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                server_comp_id_ref = (IPC_WrapperServerCompId_struct *)(node->node_data);
                ctrlMessage.event = IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING;
                ctrlMessage.msg.srvIncoming.componentIndex = server_comp_id_ref->remoteComponentIndex;
                ctrlMessage.msg.srvIncoming.interfaceIndex = server_comp_id_ref->remoteInterfaceIndex;
                IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

                if (NULL != l_message)
                {
                    /* First send message to client control thread indicating incoming message ... */
                    if (IPC_TL_SERVER_Send(f_IPC_WRAPPER_server_handle,
                                           server_comp_id_ref->remoteControlNumber,
                                           ctrlMessage.event,
                                           l_message,
                                           l_msgLen) != IPC_TL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("FAILED to send control message"));
                    }
                    else
                    {
                        /* ... and then send message to client. */
                        if (IPC_TL_SERVER_Send(server_comp_id_ref->component->serverHandleTL,
                                               server_comp_id_ref->remoteComponentNumber,
                                               msgId,
                                               (uint8_t *)message,
                                               bytesLength) != IPC_TL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("FAILED to send message to client"));
                        }
                        else
                        {
                            status = IPC_WRAPPER_STATUS_OK;
                            IPC_WRAPPER_DBG_INFO(("IPC_WRAPPER_ServerSend successful"));
                        }
                    }

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_message);
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Failed to serialise control message"));
                }
            }
            else
            {
                IPC_WRAPPER_DBG_ERROR(("Unable to find the server comp id ref with index %d", server_index));
            }
        }
        else
        {
            IPC_WRAPPER_DBG_ERROR(("Invalid server handle passed into function"));
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}


/**
 * @link IPC_WRAPPER_ClientOpen() IPC_WRAPPER_ClientOpen() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ClientOpen(uint8_t *ipcAddress,
                                     uint8_t *interfaceName,
                                     uint8_t *connthreadinfoname,
                                     IPC_ClientVersion clientVersion,
                                     IPC_CLIENT_Listener callback,
                                     IPC_ConnectionHandle *handle,
                                     IPC_ComponentVersion *componentVersion)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    bool found = false;
    int fd = -1;
    uint8_t *ctrl_queue_name = NULL;
    uint8_t remote_comp_index = 0U;
    uint8_t local_comp_index = 0U;
    uint8_t local_interface_index = 0U;
    uint8_t idx = 0U;
    IPC_WRAPPER_CtrlMsg ctrlMessage;
    IPC_WrapperListSearchKey_struct search_key;
    IPC_WrapperClientCompRefListSearchKey_struct client_comp_ref_search_key;
    IPC_WrapperListNode_struct *client_server_ref_node = NULL;
    IPC_WrapperListNode_struct *client_comp_ref_node = NULL;
    IPC_WrapperListNode_struct *client_comp_ref_if_node = NULL;
    IPC_WrapperClientServerRef_struct* client_server_ref = NULL;
    IPC_WrapperClientCompRef_struct* client_comp_ref = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    IPC_WrapperClientComponentInterfaceRef_struct* client_comp_if_ref = NULL;
    bool client_comp_if_ref_flag = false;
    bool client_comp_ref_flag = false;
    bool client_server_ref_flag = false;


    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ClientOpen");

    ipcAddress = ipcAddress;
    interfaceName = interfaceName;

    if((ipcAddress == NULL) ||(interfaceName == NULL )|| (callback == NULL) || (handle == NULL) || (componentVersion == NULL))
    {
        IPC_WRAPPER_DBG_ERROR(("One of the params is a NULL pointer"));
    }
    else if (f_IPC_WRAPPER_client_init_count == 0U)
    {
        IPC_WRAPPER_DBG_ERROR(("IPC Client interface not initialised yet."));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        IPC_WRAPPER_DBG_ERROR(("FAILED to lock mutex"));
    }
    else
    {
        /* Extract control queue name and component index from address. */
        if (strcmp((char *)ipcAddress, IPC_WRAPPER_SYSINIT_IPC_ADDRESS) == 0)
        {
            /* Sysinit uses a hard coded address because it starts before SSM. We get this information from config */
            ctrl_queue_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)(strlen(f_IPC_WRAPPER_SysinitLoc) + (size_t)1U));
            memcpy(ctrl_queue_name, f_IPC_WRAPPER_SysinitLoc, strlen(f_IPC_WRAPPER_SysinitLoc) + (size_t)1U);
            /* SYSINIT is the first component to register. So the remote component index willl be 1 */
            remote_comp_index = IPC_WRAPPER_INITIAL_COMP_ID;
        }
        else if (strcmp((char *)ipcAddress, IPC_WRAPPER_SSM_IPC_ADDRESS) == 0)
        {
            /* SSM gets its process location from the config which is used as the IPC address (because it can't ask itself its address) */
            ctrl_queue_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)(strlen(f_IPC_WRAPPER_SsmLoc) + (size_t)1U));
            memcpy(ctrl_queue_name, f_IPC_WRAPPER_SsmLoc, strlen(f_IPC_WRAPPER_SsmLoc) + (size_t)1U);
            /* SSM is the first component to register in the process where it resides. So, the remote component index is 1 */
            remote_comp_index = IPC_WRAPPER_INITIAL_COMP_ID;
        }
        else
        {
            uint32_t addrLen = (uint32_t)strlen((char *)ipcAddress);
            ctrl_queue_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (addrLen - 2U) + 1U);
            memcpy(ctrl_queue_name,(char *)ipcAddress, (size_t)(addrLen - 2U));
            *((ctrl_queue_name + addrLen) - 2U) = (uint8_t)'\0';
            remote_comp_index = *((ipcAddress + addrLen) - 1U);
        }

        /* Prepare the search key */
        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeName;
        search_key.key_data.name = (uint8_t *)ctrl_queue_name;

        /* Check to see if we already have this client -> process connection registered */
        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_server_ref,
                                     (const void*)&search_key,
                                     IPC_DList_FindListNode);

        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /* Get node data */
            client_server_ref_node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            client_server_ref = (IPC_WrapperClientServerRef_struct *)(client_server_ref_node->node_data);

            if (MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, ctrl_queue_name) != MEMMAN_API_STATUS_OK)
            {
                status = IPC_WRAPPER_STATUS_ERROR;
                IPC_WRAPPER_DBG_ERROR(("FAILED to free memory for ctrl_queue_name"));
            }
            else
            {
                status = IPC_WRAPPER_STATUS_OK;
                ctrl_queue_name = NULL;
            }

            client_server_ref_node = NULL;
        }
        else if (f_IPC_WRAPPER_client_server_ref_count == IPC_WRAPPER_MAX_CLIENT_TO_PROCESS_CONN)
        {
            IPC_WRAPPER_DBG_ERROR(("Reached maximum threshold %u for number of client->process connections",
                                    f_IPC_WRAPPER_server_component_ref_count));
        }
        else
        {
            IPC_WRAPPER_DBG_INFO(("Instantiating the client->process connection for %s in %s", f_IPC_WRAPPER_pname, ctrl_queue_name));

            client_server_ref_node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                         sizeof(IPC_WrapperListNode_struct));

            if (client_server_ref_node == NULL)
            {
                IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node"));
            }
            else
            {
                /* Allocate memory for the client server reference structure */
                client_server_ref = (IPC_WrapperClientServerRef_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                 sizeof(IPC_WrapperClientServerRef_struct));
                if(client_server_ref == NULL)
                {
                    IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for client server reference for interface %s", interfaceName));
                }
                else
                {
                    client_server_ref->serverName = ctrl_queue_name;

                    if (IPC_TL_CLIENT_Open(ctrl_queue_name,
                                           &client_server_ref->handle,
                                           g_IPC_WRAPPER_context,
                                           &fd) == IPC_TL_STATUS_OK)
                    {
                        client_server_ref->refCount = 0U;
                        client_server_ref->index = (uint8_t)f_IPC_WRAPPER_client_server_ref_count;
                        f_IPC_WRAPPER_client_server_ref_count++;
                        if(IPC_WRAPPER_ThreadCreate(&(client_server_ref->thread),
                                                 IPC_WRAPPER_CLI_CTRL_THREAD_NAME,
                                                 IPC_WRAPPER_ClientControlThread,
                                                 (void *)&client_server_ref->handle,
                                                 SYSTEMUTIL_THR_STATE_JOINABLE) != IPC_WRAPPER_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Client control thread create failed"));
                        }
                        else
                        {
                            client_server_ref_node->node_type = IPC_WrapperListNodeTypeClientServerRef;
                            client_server_ref_node->node_data = (void *)client_server_ref;
                            if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(f_IPC_WRAPPER_client_server_ref,
                                                                         (void *) client_server_ref_node)))
                            {
                                IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                                f_IPC_WRAPPER_client_server_ref_count--;
                            }
                            else
                            {
                                client_server_ref_flag = true;
                                IPC_WRAPPER_DBG_INFO(("Client Server reference for interface %s added successfully!", interfaceName));
                                status = IPC_WRAPPER_STATUS_OK;
                            }
                        }
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("FAILED to open IPC_TL client"));
                    }
                }
            }
        }

        if ((status == IPC_WRAPPER_STATUS_OK) && (client_server_ref != NULL))
        {
            /* Start with error status */
            status = IPC_WRAPPER_STATUS_ERROR;

            /* Now send handshake to server control thread, and wait for response
                       Message to send is:
                       component ID,
                       local component index,
                       local interface index,
                       client number for component queue,
                       interface name
                     */
            client_server_ref->refCount++;
            idx = client_server_ref->index;

            /* Prepare the search key */
            client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeRemote;
            client_comp_ref_search_key.comp_index = remote_comp_index;
            client_comp_ref_search_key.local_server_index = client_server_ref->index;

            /* Check to see if we already have this client -> component reference connection registered */
            list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                              (const void*)&client_comp_ref_search_key,
                                              IPC_DList_FindListNode);

            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* Get node data */
                client_comp_ref_node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                client_comp_ref = (IPC_WrapperClientCompRef_struct *)(client_comp_ref_node->node_data);
                found = true;
                client_comp_ref_node = NULL;

                if(client_comp_ref->interfaces == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                {
                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&(client_comp_ref->interfaces),
                                                                     g_IPC_WRAPPER_context,
                                                                     SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to create interface list for client component ref"));
                    }
                    else
                    {
                         /* Unmap the shared memory area and free the memory */
                        (void)munmap((void*)client_comp_ref->comp_mutex, sizeof(SYSTEMUTIL_THR_Mutex_t));
                        (void)SYSTEMUTIL_THR_MutexDestroy(&(client_comp_ref->read_mutex));
                        found = false;
                        status = IPC_WRAPPER_STATUS_OK;
                    }
                }
                else
                {
                    status = IPC_WRAPPER_STATUS_OK;
                }
            }
            else if (f_IPC_WRAPPER_client_component_ref_count == IPC_WRAPPER_MAX_CLIENT_COMP_REF_CONN)
            {
                IPC_WRAPPER_DBG_ERROR(("Reached maximum threshold %u for number of client->component reference connections",
                                        f_IPC_WRAPPER_client_component_ref_count));
            }
            else
            {
                IPC_WRAPPER_DBG_INFO(("Instantiating the client->component reference connection for process %s", f_IPC_WRAPPER_pname));

                client_comp_ref_node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                             sizeof(IPC_WrapperListNode_struct));

                if (client_comp_ref_node == NULL)
                {
                    IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node"));
                }
                else
                {
                    /* Allocate memory for the client server reference structure */
                    client_comp_ref = (IPC_WrapperClientCompRef_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                 sizeof(IPC_WrapperClientCompRef_struct));
                    if(client_comp_ref == NULL)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for client component reference for interface %s", interfaceName));
                    }
                    else
                    {
                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&(client_comp_ref->interfaces),
                                                                       g_IPC_WRAPPER_context,
                                                                       SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to create interface list for client component ref"));
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_INFO(("Created interface list for client component reference successfully"));
                            client_comp_ref->index                  = (uint8_t)f_IPC_WRAPPER_client_component_ref_count;
                            f_IPC_WRAPPER_client_component_ref_count++;
                            client_comp_ref->interface_count        = 0U;
                            client_comp_ref->remote_component_index = remote_comp_index;
                            client_comp_ref->local_server_index     = client_server_ref->index;
                            client_comp_ref->refCount               = 0U;

                            client_comp_ref_node->node_type = IPC_WrapperListNodeTypeClientCompRef;
                            client_comp_ref_node->node_data = (void *)client_comp_ref;

                            /* Append node to the list */
                            if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(f_IPC_WRAPPER_client_component_ref,
                                                                         (void *) client_comp_ref_node)))
                            {
                                IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                                f_IPC_WRAPPER_client_component_ref_count--;
                            }
                            else
                            {
                                client_comp_ref_flag = true;
                                IPC_WRAPPER_DBG_INFO(("Client component reference for interface %s added successfully!", interfaceName));
                                status = IPC_WRAPPER_STATUS_OK;
                            }
                        }
                    }
                }
            }

            if(SYSTEM_STATUS_IS_OK(status) && (client_comp_ref != NULL))
            {
                local_comp_index = client_comp_ref->index;

                /* Set error status and proceed */
                status = IPC_WRAPPER_STATUS_ERROR;

                /* Add interface to the client component reference list */
                IPC_WRAPPER_DBG_INFO(("Instantiating the client->component reference interface for %s %s", f_IPC_WRAPPER_pname, interfaceName));

                client_comp_ref_if_node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                             sizeof(IPC_WrapperListNode_struct));

                if (client_comp_ref_if_node == NULL)
                {
                    IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node"));
                }
                else
                {
                    client_comp_ref_if_node->node_type = IPC_WrapperListNodeTypeClientCompRefInterface;

                    /* Allocate memory for the client server reference structure */
                    client_comp_if_ref = (IPC_WrapperClientComponentInterfaceRef_struct*)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                                 sizeof(IPC_WrapperClientComponentInterfaceRef_struct));
                    if(client_comp_if_ref == NULL)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for client component reference for interface %s", interfaceName));
                    }
                    else
                    {
                        client_comp_ref_if_node->node_data = (void *)client_comp_if_ref;
                        if(client_comp_ref->interface_count == IPC_WRAPPER_MAX_CLIENT_COMP_REF_INTERFACES)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Maximum interface count reached for Client comp reference interfaces"));
                        }
                        else
                        {
                            /* Append node to the list */
                            if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(client_comp_ref->interfaces,
                                                                         (void *) client_comp_ref_if_node)))
                            {
                                IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_INFO(("Client component reference for interface %s added successfully!", interfaceName));
                                client_comp_if_ref_flag = true;
                                client_comp_if_ref->index = client_comp_ref->interface_count++;
                                local_interface_index = client_comp_if_ref->index;
                                status = IPC_WRAPPER_STATUS_OK;
                            }
                        }
                    }
                }
            }


            if ((status == IPC_WRAPPER_STATUS_OK) && (client_comp_ref != NULL) && (client_comp_if_ref != NULL))
            {
                uint8_t * message = NULL;
                uint16_t msgLen = 0U;

                status = IPC_WRAPPER_STATUS_ERROR;
                client_comp_ref->refCount++;
                ctrlMessage.event = IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1;
                ctrlMessage.msg.discOne.componentIndex = remote_comp_index;
                ctrlMessage.msg.discOne.interface = interfaceName;

                IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &message, &msgLen);

                if (NULL != message)
                {
                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock client open mutex"));
                    }
                    else
                    {
                        if (IPC_TL_CLIENT_Send(client_server_ref->handle,
                                               ctrlMessage.event,
                                               message,
                                               msgLen) == IPC_TL_STATUS_OK)
                        {
                            /* Message to receive is unique ID for interface to be used from now on and queue name */
                            while (f_IPC_WRAPPER_client_open_flag != true)
                            {
                                (void)SYSTEMUTIL_THR_CondWait(&f_IPC_WRAPPER_client_open_cond, &f_IPC_WRAPPER_client_open_mtx);
                            }

                            ctrlMessage.event = IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE;
                            IPC_WRAPPER_deserialiseControlMessage(&ctrlMessage, f_IPC_WRAPPER_client_open_message);

                            if (ctrlMessage.msg.discResp.result == IPC_WRAPPER_CLIENT_DISC_OK)
                            {
                                uint8_t connIndex;
                                *componentVersion = ctrlMessage.msg.discResp.version;
                                connIndex = ctrlMessage.msg.discResp.connIndex;

                                /* If this is the first client -> component interface connection, we need to open the component queue and setup component process shared mutex */
                                if (!found)
                                {
                                    int l_fd = -1;
                                    char *l_name = NULL;
                                    uint32_t name_len = 0U;
#ifndef ENABLE_ANDROID_SUPPORT
                                    mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                                                    (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                                                    (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);
#endif

                                    name_len = strlen((const char*)ctrlMessage.msg.discResp.name);
                                    l_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN + 1U));

                                    if (NULL != l_name)
                                    {
                                        (void)snprintf(l_name, (size_t)(name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN),
                                                       "%s%s", (char const *)ctrlMessage.msg.discResp.name, IPC_WRAPPER_COMP_SHARED_MUTEX_TAG);

                                        l_name[name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN] = '\0';

                                        /* Open the shared component mutex */
#ifdef ENABLE_ANDROID_SUPPORT
                                        l_fd = android_shm_open((const char*)l_name, 0, false);
#else
                                        l_fd = shm_open(l_name, O_RDWR, l_mode);
#endif
                                        if(l_fd == -1)
                                        {
#ifdef ENABLE_ANDROID_SUPPORT
                                            IPC_WRAPPER_DBG_ERROR(("Failed to open shared memory object: %s", l_name));
#else
                                            IPC_WRAPPER_DBG_ERROR(("Failed to open shared memory object: %s errno: %d", l_name, errno));
#endif
                                        }
                                        else
                                        {
                                            /* Read queue size from the queue and then mmap again - how else to get size that only server knows? */
                                            client_comp_ref->comp_mutex = (SYSTEMUTIL_THR_Mutex_t *)mmap(0, sizeof(SYSTEMUTIL_THR_Mutex_t), (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, l_fd, 0);
                                            if(client_comp_ref->comp_mutex == MAP_FAILED)
                                            {
                                                IPC_WRAPPER_DBG_ERROR(("Failed to mmap shared memory mutex: %s errno: %d", l_name, errno));
                                            }
                                            else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&(client_comp_ref->read_mutex),
                                                                                                  NULL,
                                                                                                  g_IPC_WRAPPER_context)))
                                            {
                                                IPC_WRAPPER_DBG_ERROR(("Failed to initialise client queue mutex"));
                                            }
                                            else
                                            {
                                                IPC_WRAPPER_DBG_INFO(("Mapped shared memory mutex %s", l_name));
                                                if (IPC_TL_CLIENT_Open(ctrlMessage.msg.discResp.name,
                                                                       &(client_comp_ref->handle),
                                                                       g_IPC_WRAPPER_context,
                                                                       &fd) != IPC_TL_STATUS_OK)

                                                {
                                                    IPC_WRAPPER_DBG_ERROR(("IPC_TL_CLIENT_Open failed"));
                                                }
                                            }

#ifndef ENABLE_ANDROID_SUPPORT
                                            /* Close the fd as we no longer need it */
                                            (void)close(l_fd);
#endif
                                        }
                                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_name);
                                    }
                                }

                                /* Stage 2 is to provide the clientNumber just created back to the client */
                                {
                                    uint8_t * controlMsg = NULL;
                                    uint16_t controlLen = 0U;
                                    uint8_t * connEstablished = NULL;
                                    uint16_t connEstablishedLen = 0U;

                                    ctrlMessage.event = IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING;
                                    ctrlMessage.msg.clIncoming.hdl = connIndex;
                                    IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &controlMsg, &controlLen);

                                    ctrlMessage.event = IPC_TL_WRAPPER_CONNECTION_ESTABLISHED;
                                    ctrlMessage.msg.discTwo.version = clientVersion;
                                    ctrlMessage.msg.discTwo.connIndex = connIndex;
                                    ctrlMessage.msg.discTwo.clientNum = client_comp_ref->client_number;
                                    ctrlMessage.msg.discTwo.compIndex = local_comp_index;
                                    ctrlMessage.msg.discTwo.ifIndex = local_interface_index;
                                    ctrlMessage.msg.discTwo.threadinfoName = connthreadinfoname;
                                    IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &connEstablished, &connEstablishedLen);

                                    if ((NULL != controlMsg) && (NULL != connEstablished))
                                    {
                                        pthread_mutex_t *mutex;
                                        *handle = (IPC_ConnectionHandle)0U;
                                        /* structure of handle:
                                                                    8 bits local server reference index.
                                                                    8 bits component index from server.
                                                                    8 bits local interface index.
                                                                    8 bits local component index.
                                                                  */
                                        client_comp_if_ref->callback = callback;
                                        client_comp_if_ref->componentIdx = local_comp_index;
                                        client_comp_if_ref->remoteConnIndex = connIndex;

                                        *((uint8_t *)handle) = idx + 1U;
                                        *(((uint8_t *)handle) + 1) = connIndex;
                                        *(((uint8_t *)handle) + 2) = local_interface_index;
                                        *(((uint8_t *)handle) + 3) = local_comp_index;

                                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexGetInternal(client_comp_ref->comp_mutex, &mutex)))
                                        {
                                            IPC_WRAPPER_DBG_ERROR(("Failed to obtain the mutex from SYSTEMUTIL"));
                                        }
                                        else if (SYSTEM_STATUS_IS_OK(IPC_WRAPPER_MutexLock(mutex)))
                                        {
                                            /* Send event to control queue then send message to the component queue */
                                            if (IPC_TL_CLIENT_Send(client_server_ref->handle,
                                                                   IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING,
                                                                   controlMsg,
                                                                   controlLen) != IPC_TL_STATUS_OK)
                                            {
                                                IPC_WRAPPER_DBG_ERROR(("Failed to send stage two message"));
                                            }
                                            else if (IPC_TL_CLIENT_Send(client_comp_ref->handle,
                                                                        IPC_TL_WRAPPER_CONNECTION_ESTABLISHED,
                                                                        connEstablished,
                                                                        connEstablishedLen) != IPC_TL_STATUS_OK)
                                            {
                                                IPC_WRAPPER_DBG_ERROR(("Failed to send stage two message"));
                                            }
                                            else
                                            {
                                                status = IPC_WRAPPER_STATUS_OK;
                                            }
                                            (void)IPC_WRAPPER_MutexUnlock(mutex);
                                        }
                                        else
                                        {
                                            IPC_WRAPPER_DBG_ERROR(("Failed to lock the shared mutex"));
                                        }
                                    }

                                    if (NULL != controlMsg)
                                    {
                                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, controlMsg);
                                    }

                                    if (NULL != connEstablished)
                                    {
                                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, connEstablished);
                                    }
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("Stage One Discovery failed"));
                                status = IPC_WRAPPER_STATUS_ERROR;
                            }

                            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, f_IPC_WRAPPER_client_open_message);
                            f_IPC_WRAPPER_client_open_message = NULL;
                            f_IPC_WRAPPER_client_open_flag = false;

                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("IPC_TL_CLIENT_Send failed"));
                        }
                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock client open mutex"));
                        }
                    }

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                }
            }
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            if(client_comp_ref != NULL)
            {
                /* Cleanup the resources starting with client server interface reference first */
                if(client_comp_if_ref_flag == true)
                {
                    if(client_comp_if_ref != NULL)
                    {
                        list_node = SYSTEMUTIL_DLIST_Find(client_comp_ref->interfaces,
                                                          (void *)&(client_comp_if_ref->index),
                                                          IPC_DList_FindListNode);
                        (void)IPC_DList_NodeDataDel(client_comp_ref->interfaces, list_node);
                    }
                }

                if(client_comp_ref_flag == true)
                {
                    /* Prepare the search key for client component ref list node */
                    client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeRemote;
                    client_comp_ref_search_key.comp_index = client_comp_ref->remote_component_index;
                    client_comp_ref_search_key.local_server_index = client_comp_ref->local_server_index;

                    /* Check to see if we already have this client -> component reference connection registered */
                    list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                                      (const void*)&client_comp_ref_search_key,
                                                      IPC_DList_FindListNode);
                    (void)IPC_DList_NodeDataDel(f_IPC_WRAPPER_client_component_ref, list_node);
                }
            }

            if((client_server_ref_flag == true) && (client_server_ref != NULL))
            {
                /* Prepare the search key for client server reference list node */
                search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
                search_key.key_data.comp_idx = client_server_ref->index;

                /* Check to see if we already have this client -> process connection registered */
                list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_server_ref,
                                             (const void*)&search_key,
                                             IPC_DList_FindListNode);
                (void)IPC_DList_NodeDataDel(f_IPC_WRAPPER_client_server_ref, list_node);
            }
        }
        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}


/**
 * @link IPC_WRAPPER_ClientSend() IPC_WRAPPER_ClientSend() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ClientSend(IPC_ConnectionHandle handle,
                                     IPC_MessageId msgId,
                                     uint8_t *message,
                                     uint16_t messageLen)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    uint8_t localServerIdx = EXTRACT_LOCAL_SERVER_IDX_CLIENT_HDL(&handle);
    uint8_t localComponentIdx = EXTRACT_LOCAL_COMPONENT_IDX_CLIENT_HDL(&handle);
    IPC_WrapperListSearchKey_struct search_key;
    IPC_WrapperClientCompRefListSearchKey_struct client_comp_ref_search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperClientServerRef_struct *client_server_ref = NULL;
    IPC_WrapperClientCompRef_struct *client_comp_ref = NULL;
    pthread_mutex_t *mutex;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ClientSend");

    if((message == NULL) && (messageLen != 0U))
    {
        IPC_WRAPPER_DBG_ERROR(("Invalid Param"));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        IPC_WRAPPER_DBG_ERROR(("FAILED to lock mutex"));
    }
    else
    {
        if ((localServerIdx < f_IPC_WRAPPER_client_server_ref_count) &&
            (localComponentIdx < f_IPC_WRAPPER_client_component_ref_count))
        {
            IPC_WRAPPER_CtrlMsg ctrlMessage;
            uint8_t * l_message = NULL;
            uint16_t l_msgLen = 0U;

            /* Prepare the search key */
            search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
            search_key.key_data.comp_idx = localServerIdx;

            list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_server_ref,
                                              (const void *)&search_key,
                                              IPC_DList_FindListNode);

            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* Get node data */
                node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                client_server_ref = (IPC_WrapperClientServerRef_struct *)(node->node_data);

                /* Prepare the search key for client component ref node */
                client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeLocal;
                client_comp_ref_search_key.comp_index = localComponentIdx;

                list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                                  (const void *)&client_comp_ref_search_key,
                                                  IPC_DList_FindListNode);

                if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    /* Get node data */
                    node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                    client_comp_ref = (IPC_WrapperClientCompRef_struct *)(node->node_data);

                    ctrlMessage.event = IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING;
                    ctrlMessage.msg.clIncoming.hdl = EXTRACT_REMOTE_COMPONENT_HANDLE_CLIENT_HDL(&handle);
                    IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

                    if (NULL != l_message)
                    {
                        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexGetInternal(client_comp_ref->comp_mutex, &mutex)))
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to obtain the mutex from SYSTEMUTIL"));
                        }
                        else if (SYSTEM_STATUS_IS_OK(IPC_WRAPPER_MutexLock(mutex)))
                        {
                            /* Two stage. Send message to server control thread indicating incoming message, and then send message to client. */
                            if (IPC_TL_CLIENT_Send(client_server_ref->handle,
                                                   ctrlMessage.event,
                                                   l_message,
                                                   l_msgLen) == IPC_TL_STATUS_OK)
                            {
                                if (IPC_TL_CLIENT_Send(client_comp_ref->handle,
                                                       msgId,
                                                       message,
                                                       messageLen) == IPC_TL_STATUS_OK)
                                {
                                    /* Check message/event ID sizes!! */
                                    status = IPC_WRAPPER_STATUS_OK;
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_ERROR(("IPC_TL_CLIENT_Send failed"));
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("FAILED to send control message to server control thread"));
                            }
                            (void)IPC_WRAPPER_MutexUnlock(mutex);
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to lock the shared mutex"));
                        }
                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_message);
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to serialise control message"));
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Couldn't find the client ref node with index %d", localComponentIdx));
                }
            }
            else
            {
                IPC_WRAPPER_DBG_ERROR(("Couldn't find the client server ref node with index %d", localServerIdx));
            }
        }
        else
        {
            IPC_WRAPPER_DBG_ERROR(("Invalid handle passed into function"));
        }

        /* Unlock mutex */
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex);
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}

/**
 * @link IPC_WRAPPER_ClientClose() IPC_WRAPPER_ClientClose() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ClientClose(IPC_ConnectionHandle handle)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    uint8_t server_idx = EXTRACT_LOCAL_SERVER_IDX_CLIENT_HDL(&handle);
    uint8_t comp_idx = EXTRACT_LOCAL_COMPONENT_IDX_CLIENT_HDL(&handle);
    uint8_t if_idx = EXTRACT_LOCAL_IF_IDX_CLIENT_HDL(&handle);
    IPC_WrapperClientCompRefListSearchKey_struct client_comp_ref_search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperClientCompRef_struct *client_comp_ref = NULL;
    IPC_WrapperClientComponentInterfaceRef_struct *client_comp_if_ref = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ClientClose");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        IPC_WRAPPER_DBG_ERROR(("FAILED to lock mutex"));
    }
    else
    {
        if ((server_idx < f_IPC_WRAPPER_client_server_ref_count) &&
            (comp_idx < f_IPC_WRAPPER_client_component_ref_count))
        {
            /* Prepare the search key for client component ref node */
            client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeLocal;
            client_comp_ref_search_key.comp_index = comp_idx;
            list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                              (const void *)&client_comp_ref_search_key,
                                              IPC_DList_FindListNode);

            /* Check to see if we already have this interface registered. First find the component structure. */
            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* Get node data */
                node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                client_comp_ref = (IPC_WrapperClientCompRef_struct *)(node->node_data);

                list_node = SYSTEMUTIL_DLIST_Find(client_comp_ref->interfaces,
                                                  (void *)&if_idx,
                                                  IPC_DList_FindListNode);
                /* Check to see if we already have this interface registered */
                if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    /* Get node data */
                    node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                    client_comp_if_ref = (IPC_WrapperClientComponentInterfaceRef_struct *)(node->node_data);

                    if(IPC_WRAPPER_ClientCloseConnection(client_comp_ref, client_comp_if_ref, true) != IPC_WRAPPER_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Unable to close the connection with comp idx %x and interface idx %x", comp_idx, if_idx ));
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_INFO(("Closed the connection with comp idx %x and interface idx %x", comp_idx, if_idx ));
                        status = IPC_WRAPPER_STATUS_OK;
                    }
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("Client Comp Ref Interface with 0x%x client index and 0x%x interface index not found",
                                            comp_idx, if_idx));
                }
            }
            else
            {
                IPC_WRAPPER_DBG_ERROR(("Couldn't find the client comp ref entry with index 0x%x", comp_idx));
            }
        }
        else
        {
            IPC_WRAPPER_DBG_ERROR(("Invalid handle passed to function: client server index 0x%x, client comp ref index 0x%x",
                                    server_idx, comp_idx));
        }

        /* Unlock mutex */
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex);
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;

}

/**
 * @link IPC_WRAPPER_Term() IPC_WRAPPER_Term() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_Term(bool is_server)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_Term");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            if ((f_IPC_WRAPPER_server_init_count != 0U) ||
                (f_IPC_WRAPPER_client_init_count != 0U))
            {
                if (is_server == true)
                {
                    f_IPC_WRAPPER_server_init_count--;
                }
                else
                {
                    f_IPC_WRAPPER_client_init_count--;
                }

                if ((f_IPC_WRAPPER_server_init_count == 0U) &&
                        (f_IPC_WRAPPER_client_init_count == 0U))
                {
                    IPC_WRAPPER_DBG_INFO(("About to shutdown the wrapper as client and server references are now zero"));
                    status = IPC_WRAPPER_Shutdown();
                }
            }
            else
            {
                /* Fail if attempt to terminate when wrapper is not running */
                IPC_WRAPPER_DBG_ERROR(("Wrapper init count already 0"));
                status = IPC_WRAPPER_STATUS_ERROR;
            }

            /* Unlock server mutex */
            if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = IPC_WRAPPER_STATUS_ERROR;
            }
        }
        else
        {
            status = IPC_WRAPPER_STATUS_ERROR;
            IPC_WRAPPER_DBG_ERROR(("Failed to lock server mutex"));
        }

        /* Unlock client mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }
    else
    {
        status = IPC_WRAPPER_STATUS_ERROR;
        IPC_WRAPPER_DBG_ERROR(("Failed to lock client mutex"));
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_ServerTerminate() IPC_WRAPPER_ServerTerminate() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerTerminate(IPC_SERVER_Handle serverHandle)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    IPC_WrapperListSearchKey_struct search_key;
    SYSTEMUTIL_DLIST_ListNode_t comp_list_node = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerTerminate");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        status = IPC_WRAPPER_STATUS_ERROR;
        IPC_WRAPPER_DBG_ERROR(("FAILED to lock mutex"));
    }
    else
    {
        if ((serverHandle == IPC_HANDLE_INVALID) ||
            (serverHandle > f_IPC_WRAPPER_maxComponents))
        {
            IPC_WRAPPER_DBG_ERROR(("Invalid handle %u", (uint32_t)serverHandle));
            status = IPC_WRAPPER_STATUS_ERROR;
        }
        else
        {
            /* Prepare the search key */
            search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
            search_key.key_data.comp_idx = (uint8_t)serverHandle;

            comp_list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_components,
                                              (const void *)&search_key,
                                              IPC_DList_FindListNode);

            /* Scan through the list and delete all the interfaces */
            if(comp_list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                /* Cleanup the server node */
                status = IPC_DList_NodeDataDel(f_IPC_WRAPPER_components, comp_list_node);
            }
            else
            {
                IPC_WRAPPER_DBG_WARN(("Server entry doesn't exist in the list"));
            }

        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_server_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}

/**
 * @link IPC_WRAPPER_ThreadCreate() IPC_WRAPPER_ThreadCreate() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                                              const char *             thread_name,
                                              void *(*start_routine)(void* routine_args),
                                              void                     *arg,
                                              uint32_t                 detatch_state)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ThreadCreate");

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread, IPC_CONFIG_FILENAME, thread_name))
    {
        IPC_WRAPPER_DBG_ERROR(("Failed to initialise thread"));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(thread, detatch_state))
    {
        IPC_WRAPPER_DBG_ERROR(("Failed to initialise thread to detatched/joinable state"));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg, g_IPC_WRAPPER_context))
    {
        IPC_WRAPPER_DBG_ERROR(("Failed to create thread"));
    }
    else
    {
        status = IPC_WRAPPER_STATUS_OK;
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_GetServerIndexFromConnectionHandle() IPC_WRAPPER_GetServerIndexFromConnectionHandle() @endlink
 */
static uint8_t IPC_WRAPPER_GetServerIndexFromConnectionHandle(IPC_ConnectionHandle conn_handle)
{
    uint8_t server_index;
    uint8_t conn_handle_index = 0;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_GetServerIndexFromConnectionHandle");

    IPC_WRAPPER_DBG_PARAM(("conn_handle[%u]", conn_handle));

    if (true == IPC_WRAPPER_IsValidConnectionHandle(conn_handle, &conn_handle_index))
    {
        server_index = (uint8_t)conn_handle - 1U;
    }
    else
    {
        server_index = IPC_WRAPPER_INVALID_SERVER_INDEX;
    }

    IPC_WRAPPER_DBG_FN_EXIT(server_index);

    return server_index;
}


/**
 * @link IPC_WRAPPER_IsValidConnectionHandle() IPC_WRAPPER_IsValidConnectionHandle() @endlink
 */
static bool IPC_WRAPPER_IsValidConnectionHandle(IPC_ConnectionHandle conn_handle, uint8_t *conn_handle_index)
{
    bool is_valid_handle = false;
    uint8_t ipc_conn_handle_index = 0;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_IsValidConnectionHandle");

    IPC_WRAPPER_DBG_PARAM(("conn_handle[%u] conn_handle_index[%p]", conn_handle, conn_handle_index));

    if (NULL != conn_handle_index)
    {
        for (ipc_conn_handle_index = 0; ipc_conn_handle_index <= (IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX - 1); ipc_conn_handle_index++)
        {
            if (f_IPC_WRAPPER_valid_conn_handle_list[ipc_conn_handle_index] == conn_handle)
            {
                *conn_handle_index = ipc_conn_handle_index;
                is_valid_handle = true;
                IPC_WRAPPER_DBG_INFO(("conn_handle[%u] is Valid having index[%u]", conn_handle, *conn_handle_index));
                break;
            }
        }

        if (false == is_valid_handle)
        {
            IPC_WRAPPER_DBG_ERROR(("Invalid conn_handle[%u]", conn_handle));
        }
    }
    else
    {
        IPC_WRAPPER_DBG_ERROR(("Invalid output paramter [conn_handle_index]"));
    }

    IPC_WRAPPER_DBG_FN_EXIT(is_valid_handle);
    return is_valid_handle;
}


/**
 * @link IPC_WRAPPER_FindFreeConnectionHandleSlot() IPC_WRAPPER_FindFreeConnectionHandleSlot() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_FindFreeConnectionHandleSlot(uint8_t *conn_handle_index)
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    uint8_t ipc_conn_handle_index = 0;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_FindFreeConnectionHandleSlot");

    if (NULL != conn_handle_index)
    {
        for (ipc_conn_handle_index = 0; ipc_conn_handle_index <= (IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX - 1); ipc_conn_handle_index++)
        {
            if (f_IPC_WRAPPER_valid_conn_handle_list[ipc_conn_handle_index] == IPC_WRAPPER_INVALID_IPC_CONN_HANDLE)
            {
                *conn_handle_index = ipc_conn_handle_index;
                status = IPC_WRAPPER_STATUS_OK;
                IPC_WRAPPER_DBG_INFO(("Found Free conn_handle slot @ index[%u]", *conn_handle_index));
                break;
            }
        }

        if (IPC_WRAPPER_STATUS_ERROR == status)
        {
            IPC_WRAPPER_DBG_ERROR(("No Free conn handle Slot Available"));
        }
    }
    else
    {
        IPC_WRAPPER_DBG_ERROR(("Invalid output parameter [conn_handle_index]"));
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);
    return status;
}


/**
 * @link IPC_WRAPPER_AddToEventQueue() IPC_WRAPPER_AddToEventQueue() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_AddToEventQueue(bool is_server, void *event_data)
{
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperEventQueue_struct *queue_event = NULL;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_AddToEventQueue");

    /* Add the event to the end of list */
    node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                 sizeof(IPC_WrapperListNode_struct));
    if (node == NULL)
    {
        IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for node"));
    }
    else
    {
        node->node_type = IPC_WrapperListNodeTypeQueueEvent;

        /* Allocate memory for the client server reference structure */
        queue_event = (IPC_WrapperEventQueue_struct*)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                             sizeof(IPC_WrapperEventQueue_struct));
        if(queue_event == NULL)
        {
            IPC_WRAPPER_DBG_ERROR(("Unable to allocate memory for queue_event"));
        }
        else
        {
            queue_event->is_server = is_server;

            if(queue_event->is_server == true)
            {
                queue_event->conn_data.serv_comp_id = (IPC_WrapperServerCompId_struct *)event_data;
            }
            else
            {
                queue_event->conn_data.client_conn.client_comp_ref = ((IPC_WrapperClientConnection_struct *)event_data)->client_comp_ref;
                queue_event->conn_data.client_conn.client_if = ((IPC_WrapperClientConnection_struct *)event_data)->client_if;
            }
            node->node_data = (void *)queue_event;

            /* Append node to the list */
            if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(f_IPC_WRAPPER_event_list,
                                                         (void *) node)))
            {
                IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
            }
            else
            {
                IPC_WRAPPER_DBG_INFO(("Added %s event successfully", is_server?"server":"client"));
                status = IPC_WRAPPER_STATUS_OK;
            }
        }
    }

    if(status != IPC_WRAPPER_STATUS_OK)
    {
        if(node != NULL)
        {
            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)node);
        }

        if(queue_event != NULL)
        {
            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)queue_event);
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_RemoveFromEventQueue() IPC_WRAPPER_RemoveFromEventQueue() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_RemoveFromEventQueue(bool is_server, void *event_data)
{
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperEventQueue_struct *queue_event = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t next_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    bool event_match = false;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_RemoveFromEventQueue");

    /* Go through the nodes of the list */
    if (f_IPC_WRAPPER_event_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        next_node = SYSTEMUTIL_DLIST_First(f_IPC_WRAPPER_event_list);

        while(next_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            list_node = next_node;
            next_node = SYSTEMUTIL_DLIST_Next(f_IPC_WRAPPER_event_list, list_node);

            /* Get node data */
            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            queue_event = (IPC_WrapperEventQueue_struct *)(node->node_data);

            if(queue_event->is_server == is_server)
            {
                /* Are we looking for a server entry */
                if(is_server == true)
                {
                    uint8_t input_index = ((IPC_WrapperServerCompId_struct *)event_data)->index;
                    uint8_t node_index = ((IPC_WrapperServerCompId_struct *)(queue_event->conn_data.serv_comp_id))->index;

                    if (input_index == node_index)
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a matching server event. Delete it."));
                        event_match = true;
                    }
                }
                else
                {
                    /* This is a client node */
                    IPC_WrapperClientComponentInterfaceRef_struct *input_ref = (IPC_WrapperClientComponentInterfaceRef_struct *)event_data;
                    IPC_WrapperClientComponentInterfaceRef_struct *list_ref = (IPC_WrapperClientComponentInterfaceRef_struct *)(queue_event->conn_data.client_conn.client_if);

                    if((input_ref->index == list_ref->index) && (input_ref->componentIdx == list_ref->componentIdx))
                    {
                        IPC_WRAPPER_DBG_INFO(("Found a matching client event. Delete it."));
                        event_match = true;
                    }
                }

                /* Found a match. Delete the event from the list */
                if(event_match == true)
                {
                    if (IPC_DList_NodeDataDel(f_IPC_WRAPPER_event_list, list_node) != IPC_WRAPPER_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to free the node"));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_INFO(("Deleted the entry successfully"));
                    }
                    break;
                }
            }
        }
    }
    else
    {
        status = IPC_WRAPPER_STATUS_OK;
        IPC_WRAPPER_DBG_INFO(("Event list empty"));
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_ServerControlThread() IPC_WRAPPER_ServerControlThread() @endlink
 */
static void *IPC_WRAPPER_ServerControlThread(void *arg)
{
    uint8_t *message = NULL;
    uint16_t msg_size = 0U;
    uint32_t event_id = 0U;
    uint8_t client_number = 0U;
    uint8_t component_index = 0U;
    uint8_t conn_hdl_index = 0U;
    bool shutdown_flag = false;
    IPC_WRAPPER_CtrlMsg ctrlMessage;
    IPC_WrapperListSearchKey_struct search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperComponent_struct *server_node = NULL;
    IPC_WrapperInterface_struct *interface_node = NULL;
    IPC_WrapperServerCompId_struct *server_comp_id_instance = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerControlThread");

    arg = arg;

    while (false == shutdown_flag)
    {
        if (IPC_TL_STATUS_OK == IPC_TL_SERVER_Receive(f_IPC_WRAPPER_server_handle,
                              IPC_TL_WAIT_FOREVER,
                              &client_number,
                              &message,
                              &msg_size,
                              &event_id))
        {

            ctrlMessage.event = event_id;

            IPC_WRAPPER_deserialiseControlMessage(&ctrlMessage, message);
            node = NULL;

            switch (event_id)
            {
                case IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1:
                {
                    int32_t tempIndex = -1;
                    bool success = false;
                    /* Need to reply with the interface index. */
                    component_index = ctrlMessage.msg.discOne.componentIndex;

                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1"));

                    /* Prepare the search key */
                    search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
                    search_key.key_data.comp_idx = component_index;

                    list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_components,
                                                      (const void *)&search_key,
                                                      IPC_DList_FindListNode);

                    /* Check to see if we already have this interface registered. First find the component structure. */
                    if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        /* Get node data */
                        node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        server_node = (IPC_WrapperComponent_struct *)(node->node_data);
                        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeName;
                        search_key.key_data.name = (uint8_t *)(ctrlMessage.msg.discOne.interface);

                        list_node = SYSTEMUTIL_DLIST_Find(server_node->interfaces,
                                                     (const void *)&search_key,
                                                     IPC_DList_FindListNode);
                        /* Check to see if we already have this interface registered */
                        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            interface_node = (IPC_WrapperInterface_struct *)(node->node_data);

                            IPC_WRAPPER_DBG_INFO(("Instantiating the server (server_component_id) connection for %s -> %s in %s",
                                                  server_node->name,
                                                  interface_node->interfaceName,
                                                  f_IPC_WRAPPER_pname));

                            node = (IPC_WrapperListNode_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                         sizeof(IPC_WrapperListNode_struct));
                            if ((node == NULL) || (interface_node == NULL))
                            {
                                IPC_WRAPPER_DBG_ERROR(("Unable to prepare resources for server_component_id node"));
                            }
                            else
                            {
                                success = true;
                            }
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("Interface with %s not found with server %s",
                                                    ctrlMessage.msg.discOne.interface,
                                                    server_node->name));
                        }
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("Couldn't find the server with index 0x%x", component_index));
                    }

                    /* Free the message */
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                    message = NULL;

                    /* Find a free index to use for the new node in server-component list */
                    tempIndex = IPC_Dlist_GetFreeIndex(f_IPC_WRAPPER_server_component_id,
                                                       IPC_WRAPPER_MAX_SERVER_COMP_ID_COUNT);

                    if ((true == success) && (f_IPC_WRAPPER_server_component_id_count < IPC_WRAPPER_MAX_SERVER_COMP_ID_COUNT) &&
                        (tempIndex >=0) && (tempIndex < IPC_WRAPPER_MAX_SERVER_COMP_ID_COUNT))
                    {
                        /* Allocate memory for the node data */
                        server_comp_id_instance = (IPC_WrapperServerCompId_struct *)MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool,
                                                                                                            sizeof(IPC_WrapperServerCompId_struct));
                        if((server_comp_id_instance != NULL) && (node != NULL) && (server_node != NULL))
                        {
                            server_comp_id_instance->component = server_node;
                            server_comp_id_instance->interface = interface_node;
                            server_comp_id_instance->remoteControlNumber = client_number;
                            server_comp_id_instance->index = (uint8_t)tempIndex;
                            f_IPC_WRAPPER_server_component_id_count++;

                            node->node_type = IPC_WrapperListNodeTypeServerCompId;
                            node->node_data = (void *)server_comp_id_instance;

                            /* Fill in message to serialise */
                            ctrlMessage.msg.discResp.version = server_node->version;
                            ctrlMessage.msg.discResp.result = IPC_WRAPPER_CLIENT_DISC_OK;
                            ctrlMessage.msg.discResp.connIndex = server_comp_id_instance->index;
                            ctrlMessage.msg.discResp.name = server_node->name;
                        }

                        if (!SYSTEM_STATUS_IS_OK(IPC_DlistNodeAppend(f_IPC_WRAPPER_server_component_id,
                                                                      (void *) node)))
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to append node to the list"));
                            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)server_comp_id_instance);
                            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)node);
                            f_IPC_WRAPPER_server_component_id_count--;
                        }
                        else
                        {
                            conn_hdl_index = 0;
                            if (IPC_WRAPPER_STATUS_OK == IPC_WRAPPER_FindFreeConnectionHandleSlot(&conn_hdl_index))
                            {
                                f_IPC_WRAPPER_valid_conn_handle_list[conn_hdl_index] = (IPC_ConnectionHandle)((uint32_t)server_comp_id_instance->index + 1U);
                                IPC_WRAPPER_DBG_INFO(("Server comp id instance created successfully! " \
                                                      "server_component_id count [%u] conn_handle_list[%u]:%u",
                                                      f_IPC_WRAPPER_server_component_id_count, conn_hdl_index,
                                                      f_IPC_WRAPPER_valid_conn_handle_list[conn_hdl_index]));
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("Failed to find free conn handle slot"));
                                /* Now cleanup references to this client as needed */
                                (void)IPC_DList_NodeDataDel(f_IPC_WRAPPER_server_component_id, (void *)node);
                                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)server_comp_id_instance);
                                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, (void *)node);
                                f_IPC_WRAPPER_server_component_id_count--;
                            }
                        }

                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("Discovery failed due to one more reasons. Interface-Found: %d, Current Open Interfaces: %d, Free Index: %d",
                                               success, f_IPC_WRAPPER_server_component_id_count, tempIndex));
                        ctrlMessage.msg.discResp.version = 0U;
                        ctrlMessage.msg.discResp.result = IPC_WRAPPER_CLIENT_DISC_FAIL;
                        ctrlMessage.msg.discResp.connIndex = 0U;
                        ctrlMessage.msg.discResp.name = (uint8_t *)"";
                    }

                    ctrlMessage.event = IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE;
                    IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &message, &msg_size);

                    if (NULL != message)
                    {
                        /* Respond to client with message consisting interface index and component name (for queue creation) */
                        if (IPC_TL_SERVER_Send(f_IPC_WRAPPER_server_handle,
                                               client_number,
                                               ctrlMessage.event,
                                               message,
                                               msg_size) != IPC_TL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Problem sending response to client"));
                        }

                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                        message = NULL;
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to allocate memory for message serialisation"));
                    }
                }
                break;

                case IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING:
                {
                    uint8_t hdl = ctrlMessage.msg.clIncoming.hdl;

                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING"));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                    message = NULL;

                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock pool mutex"));
                    }
                    else
                    {
                        /* Prepare the search key */
                        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
                        search_key.key_data.comp_idx = hdl;

                        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_server_component_id,
                                                          (const void *)&search_key,
                                                          IPC_DList_FindListNode);

                        /* Check to see if we already have this interface registered. First find the component structure. */
                        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            server_comp_id_instance = (IPC_WrapperServerCompId_struct *)(node->node_data);

                            /* Check for valid server name */
                            if(server_comp_id_instance->component->name != NULL)
                            {
                                if(SYSTEM_STATUS_IS_OK(IPC_WRAPPER_AddToEventQueue(true, (void *)server_comp_id_instance)))
                                {
                                    (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_pool_cond);
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_ERROR(("Unable to post server event to event queue"));
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("Invalid component name for the client message recepient"));
                            }
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("Unable to find server comp id node with index %x", hdl));
                        }

                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock pool mutex"));
                        }
                    }
                }
                break;

                case IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE:
                {
                    uint8_t hdl = ctrlMessage.msg.clClose.connIndex;
                    bool from_client = ctrlMessage.msg.clClose.from_client;

                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE hdl[%u]", hdl));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                    message = NULL;

                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock pool mutex"));
                    }
                    else
                    {
                        /* Prepare the search key */
                        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
                        search_key.key_data.comp_idx = hdl;

                        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_server_component_id,
                                                          (const void *)&search_key,
                                                          IPC_DList_FindListNode);

                        /* Check to see if we already have this interface registered. First find the component structure. */
                        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            server_comp_id_instance = (IPC_WrapperServerCompId_struct *)(node->node_data);

                            /* Check for valid server name */
                            if(server_comp_id_instance->component != NULL)
                            {
                                /* Do server callback */
                                (void)server_comp_id_instance->component->callback(IPC_SERVER_ControlEventConnectionDestroyed,
                                                                                   server_comp_id_instance->interface->interfaceName,
                                                                                   NULL,
                                                                                   ctrlMessage.msg.clClose.version,
                                                                                   (IPC_ConnectionHandle)((uint32_t)ctrlMessage.msg.clClose.connIndex + 1U));

                                /* Search through the queue and cleanup the events with this connection reference */
                                if(IPC_WRAPPER_RemoveFromEventQueue(true, (void *)server_comp_id_instance) != IPC_WRAPPER_STATUS_OK)
                                {
                                    IPC_WRAPPER_DBG_WARN(("Unable to clean up the event list for this connection"));
                                }

                                /* Now cleanup references to this client as needed */
                                (void)IPC_DList_NodeDataDel(f_IPC_WRAPPER_server_component_id, list_node);
                                f_IPC_WRAPPER_server_component_id_count--;

                                conn_hdl_index = 0;
                                if(true == IPC_WRAPPER_IsValidConnectionHandle((hdl + 1U), &conn_hdl_index))
                                {
                                    f_IPC_WRAPPER_valid_conn_handle_list[conn_hdl_index] = IPC_WRAPPER_INVALID_IPC_CONN_HANDLE;
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_WARN(("Unable to remove the connection handle[%u] from the list", (hdl + 1U)));
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_WARN(("Referenced component no longer open"));
                            }
                        }

                        if(from_client == false)
                        {
                            /* Chance to have some unprocessed message by client or server */
                            /* in message queue. So flush it while terminating in server side */
                            IPC_TL_SERVER_Flush(f_IPC_WRAPPER_server_handle,
                                                server_comp_id_instance->remoteControlNumber);

                            IPC_TL_SERVER_Flush(server_comp_id_instance->component->serverHandleTL,
                                                server_comp_id_instance->remoteComponentNumber);

                            /* Post the semaphore if this is a self close request from server */
                            (void)sem_post(&f_serverCloseRespSem);
                        }

                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock pool mutex"));
                        }
                    }
                }
                break;

                case IPC_WRAPPER_SHUTDOWN_THREAD:
                {
                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_SHUTDOWN_THREAD"));
                    shutdown_flag = true;
                }
                break;

                case IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE_RESPONSE:
                {
                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE_RESPONSE"));
                    (void)sem_post(&f_clientCloseRespSem);
                }
                break;

                default:
                {
                    if (message != NULL)
                    {
                        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                    }
                }
                break;
            }
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(IPC_WRAPPER_STATUS_OK);

    return NULL;
}

/**
 * @link IPC_WRAPPER_ClientControlThread() IPC_WRAPPER_ClientControlThread() @endlink
 */
static void *IPC_WRAPPER_ClientControlThread(void *arg)
{
    IPC_TL_Handle client_handle;
    uint8_t *message;
    uint16_t msg_size;
    uint32_t event_id;
    bool shutdown_flag = false;
    IPC_WRAPPER_CtrlMsg ctrlMessage;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperClientCompRef_struct *client_comp_ref = NULL;
    IPC_WrapperClientComponentInterfaceRef_struct *interface_node = NULL;
    IPC_WrapperClientCompRefListSearchKey_struct client_comp_ref_search_key;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ClientControlThread");

    arg = arg;
    client_handle = *(IPC_TL_Handle *)arg;

    while (false == shutdown_flag)
    {
        if (IPC_TL_STATUS_OK == IPC_TL_CLIENT_Receive(client_handle,
                                                      IPC_TL_WAIT_FOREVER,
                                                      &message,
                                                      &msg_size,
                                                      &event_id))
        {
            ctrlMessage.event = event_id;
            IPC_WRAPPER_deserialiseControlMessage(&ctrlMessage, message);

            switch (event_id)
            {
                case IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING:
                {
                    uint8_t componentIdx = ctrlMessage.msg.srvIncoming.componentIndex;
                    uint8_t interfaceIdx = ctrlMessage.msg.srvIncoming.interfaceIndex;

                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING"));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);

                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock pool mutex"));
                    }
                    else
                    {
                        /* Prepare the search key */
                        client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeLocal;
                        client_comp_ref_search_key.comp_index = componentIdx;

                        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                                          (const void *)&client_comp_ref_search_key,
                                                          IPC_DList_FindListNode);

                        /* Check to see if we already have this interface registered. First find the component structure. */
                        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            client_comp_ref = (IPC_WrapperClientCompRef_struct *)(node->node_data);

                            list_node = SYSTEMUTIL_DLIST_Find(client_comp_ref->interfaces,
                                                              (void *)&interfaceIdx,
                                                              IPC_DList_FindListNode);
                            /* Check to see if we already have this interface registered */
                            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                            {
                                IPC_WrapperClientConnection_struct client_conn;

                                /* Get node data */
                                node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                                client_conn.client_comp_ref = client_comp_ref;
                                client_conn.client_if = (IPC_WrapperClientComponentInterfaceRef_struct *)(node->node_data);

                                if(SYSTEM_STATUS_IS_OK(IPC_WRAPPER_AddToEventQueue(false, (void *)&client_conn)))
                                {
                                    (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_pool_cond);
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_ERROR(("Unable to post server->client incoming event to event queue"));
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("Client Comp Ref Interface with 0x%x client index and 0x%x interface index not found",
                                                        componentIdx, interfaceIdx));
                            }
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("Couldn't find the client comp ref entry with index 0x%x", componentIdx));
                        }

                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock pool mutex"));
                        }
                    }
                }
                break;

                case IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE:
                {
                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE"));

                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock client open mutex"));
                    }
                    else
                    {
                        f_IPC_WRAPPER_client_open_message = message;
                        f_IPC_WRAPPER_client_open_flag = true;

                        (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_client_open_cond);

                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock client open mutex"));
                        }
                    }
                }
                break;

                case IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE:
                {
                    uint8_t componentIdx = ctrlMessage.msg.srvIncoming.componentIndex;
                    uint8_t interfaceIdx = ctrlMessage.msg.srvIncoming.interfaceIndex;

                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE"));

                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);

                    if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_ERROR(("Failed to lock client open mutex"));
                    }
                    else
                    {
                        /* Prepare the search key for client component ref node */
                        client_comp_ref_search_key.search_key_type = IPC_WrapperList_CompRefSearchKeyTypeLocal;
                        client_comp_ref_search_key.comp_index = componentIdx;
                        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_component_ref,
                                                          (const void *)&client_comp_ref_search_key,
                                                          IPC_DList_FindListNode);

                        /* Check to see if we already have this interface registered. First find the component structure. */
                        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            client_comp_ref = (IPC_WrapperClientCompRef_struct *)(node->node_data);

                            list_node = SYSTEMUTIL_DLIST_Find(client_comp_ref->interfaces,
                                                              (void *)&interfaceIdx,
                                                              IPC_DList_FindListNode);
                            /* Check to see if we already have this interface registered */
                            if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                            {
                                /* Get node data */
                                node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                                interface_node = (IPC_WrapperClientComponentInterfaceRef_struct *)(node->node_data);

                                if(IPC_WRAPPER_ClientCloseConnection(client_comp_ref, interface_node, false) != IPC_WRAPPER_STATUS_OK)
                                {
                                    IPC_WRAPPER_DBG_ERROR(("Unable to close the connection with comp idx %x and interface idx %x", componentIdx, interfaceIdx));
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_INFO(("Closed the connection with comp idx %x and interface idx %x", componentIdx, interfaceIdx));
                                }
                            }
                            else
                            {
                                IPC_WRAPPER_DBG_ERROR(("Client Comp Ref Interface with 0x%x client index and 0x%x interface index not found",
                                                        componentIdx, interfaceIdx));
                            }
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_ERROR(("Couldn't find the client comp ref entry with index 0x%x", componentIdx));
                        }

                        /* Unlock mutex */
                        if (SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_client_open_mtx) != SYSTEMUTIL_STATUS_OK)
                        {
                            IPC_WRAPPER_DBG_ERROR(("Failed to unlock client open mutex"));
                        }
                    }
                }
                break;

                case IPC_WRAPPER_SHUTDOWN_THREAD:
                {
                    IPC_WRAPPER_DBG_INFO(("Received IPC_WRAPPER_SHUTDOWN_THREAD"));
                    shutdown_flag = true;
                }
                break;

                default:
                {
                    IPC_WRAPPER_DBG_WARN(("Discarding unrecognised control queue message %u", event_id));
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                }
                break;
            }
        }
    }

    /* We are breaking from the thread. Close the IPCTL connection */
    if (IPC_TL_CLIENT_Close(client_handle) != IPC_TL_STATUS_OK)
    {
        IPC_WRAPPER_DBG_WARN(("IPC_TL_CLIENT_Close failed."));
    }

    IPC_WRAPPER_DBG_FN_EXIT(IPC_WRAPPER_STATUS_OK);

    return NULL;
}

/**
 * @link IPC_WRAPPER_PoolThread() IPC_WRAPPER_PoolThread() @endlink
 */
static void *IPC_WRAPPER_PoolThread(void *arg)
{
    uint8_t *message = NULL;
    uint16_t msg_size;
    uint32_t event_id;
    bool result = true;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    IPC_WrapperListNode_struct *queue_node = NULL;
    IPC_WrapperEventQueue_struct *node_data = NULL;
    SYSTEMUTIL_THR_Mutex_t *queue_mutex = NULL;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    uint8_t key = 0U;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_PoolThread");

    arg = arg;
    status = status;

    IPC_WRAPPER_DBG_INFO(("Entering IPC_WRAPPER_PoolThread()"));

    while (false == f_IPC_WRAPPER_pool_shutdown)
    {
        message = NULL;
        if (SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx) != SYSTEMUTIL_STATUS_OK)
        {
            IPC_WRAPPER_DBG_ERROR(("Failed to lock pool mutex"));
        }
        else
        {
            IPC_WRAPPER_DBG_INFO(("Locked the mutex. Waiting on cond variable"));
            result = true;

            while((result == true) && (f_IPC_WRAPPER_pool_shutdown == false))
            {
                /*
                           * Browse through the events DLIST nodes and find the first client / server
                           * shared memory queue for which we successfully lock the queue mutex thus
                           * giving the pool thread exclusive access to that shared memory queue.
                           */
                lnode = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_event_list,
                                              (const void *)&key, /* this won't be used */
                                              IPC_DList_FindListNode);

                /* Check to see if we already have this interface registered. First find the component structure. */
                if(lnode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    /* We successfully locked a client / server. Get node data */
                    queue_node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(lnode);
                    node_data  = (IPC_WrapperEventQueue_struct*)(queue_node->node_data);
                    IPC_WRAPPER_DBG_INFO(("Got a %s event!", (node_data->is_server)?"server":"client"));

                    /* Free the memory allocated for DLIST node. The data itself (node_data) will be freed after processing the event */
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, queue_node);
                    (void)SYSTEMUTIL_DLIST_Remove(f_IPC_WRAPPER_event_list, lnode);
                    (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                    lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    result = false;
                }
                else if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondWait(&f_IPC_WRAPPER_pool_cond,
                                                                     &f_IPC_WRAPPER_pool_mtx)))
                {
                    IPC_WRAPPER_DBG_INFO(("Pool thread woke up on condition variable"));
                }
                else
                {
                    IPC_WRAPPER_DBG_ERROR(("SYSTEMUTIL_THR_CondWait failed"));
                    status = IPC_WRAPPER_STATUS_ERROR;
                }
            }

            (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx);

            /* Check to see if we need shutting down */
            if (f_IPC_WRAPPER_pool_shutdown == true)
            {
                IPC_WRAPPER_DBG_INFO(("About to shutdown...wrapper pool thread exiting."));
            }
            /* Go ahead and process the pool thread event */
            else if(node_data != NULL)
            {
                /* Check to see if this a server message */
                if (node_data->is_server)
                {
                    IPC_WrapperServerCompId_struct  *server_comp_id = (IPC_WrapperServerCompId_struct *)node_data->conn_data.serv_comp_id;
                    IPC_WrapperInterface_struct *iface = (IPC_WrapperInterface_struct *) server_comp_id->interface;
                    uint8_t clientNumber;

                    /* Wait for the incoming message with a reasonable timeout of 5 seconds */
                    if (IPC_TL_STATUS_OK == IPC_TL_SERVER_Receive(server_comp_id->component->serverHandleTL,
                                                                  IPC_TL_WAIT_FOREVER,
                                                                  &clientNumber,
                                                                  &message,
                                                                  &msg_size,
                                                                  &event_id))
                    {
                        /* Now check the event received */
                        /* Finish of retrieving all connect / disconnect events */
                        while((event_id == IPC_TL_CONNECTION_EVENT) ||
                               (event_id == IPC_TL_DISCONNECTION_EVENT))
                        {
                            IPC_WRAPPER_DBG_INFO(("Received %s event for client number %d", ((event_id == IPC_TL_CONNECTION_EVENT)? "Connect":"Disconnect"), clientNumber));

                            if (message != NULL)
                            {
                                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                                message = NULL;
                            }
                            if (IPC_TL_STATUS_OK != IPC_TL_SERVER_Receive(server_comp_id->component->serverHandleTL,
                                                                          IPC_TL_WAIT_FOREVER,
                                                                          &clientNumber,
                                                                          &message,
                                                                          &msg_size,
                                                                          &event_id))
                            {
                                IPC_WRAPPER_DBG_ERROR(("IPC_TL_SERVER_Receive failed...."));
                                break;
                            }
                        }

                        if (IPC_TL_WRAPPER_CONNECTION_ESTABLISHED == event_id)
                        {
                            IPC_WRAPPER_CtrlMsg ctrlMessage;

                            ctrlMessage.event = event_id;
                            IPC_WRAPPER_deserialiseControlMessage(&ctrlMessage, message);

                            IPC_WRAPPER_DBG_INFO(("Received IPC_TL_WRAPPER_CONNECTION_ESTABLISHED with handle %d client Number %d",
                                ctrlMessage.msg.discTwo.connIndex, clientNumber));
                            /* Get node data */
                            server_comp_id->remoteComponentNumber = clientNumber;
                            server_comp_id->remoteComponentIndex = ctrlMessage.msg.discTwo.compIndex;
                            server_comp_id->remoteInterfaceIndex = ctrlMessage.msg.discTwo.ifIndex;
                            (void)server_comp_id->component->callback(IPC_SERVER_ControlEventConnectionCreated,
                                                                      server_comp_id->interface->interfaceName,
                                                                      ctrlMessage.msg.discTwo.threadinfoName,
                                                                      ctrlMessage.msg.discTwo.version,
                                                                      (IPC_ConnectionHandle)((uint32_t)ctrlMessage.msg.discTwo.connIndex + 1U));
                        }
                        else
                        {
                            (void)iface->callback((IPC_ConnectionHandle)((uint32_t)server_comp_id->index + 1U),
                                                  (IPC_MessageId)event_id,
                                                  message,
                                                  msg_size,
                                                  g_IPC_WRAPPER_context);
                        }
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("IPC_TL_SERVER_Receive failed"));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }

                    /* Remember the component mutex and unlock later */
                    queue_mutex = (&(server_comp_id->component->read_mutex));
                }
                /* A client message. Process it. */
                else
                {
                    IPC_WrapperClientComponentInterfaceRef_struct *iface = (IPC_WrapperClientComponentInterfaceRef_struct *)node_data->conn_data.client_conn.client_if;
                    IPC_WrapperClientCompRef_struct *client_comp_ref_node = (IPC_WrapperClientCompRef_struct *)node_data->conn_data.client_conn.client_comp_ref;
                    /* Wait for the incoming message with a reasonable timeout of 5 seconds */
                    if (IPC_TL_STATUS_OK == IPC_TL_CLIENT_Receive(client_comp_ref_node->handle,
                                                                  IPC_TL_WAIT_FOREVER,
                                                                  &message,
                                                                  &msg_size,
                                                                  &event_id))
                    {
                        (void)iface->callback((IPC_MessageId)event_id, message, msg_size,g_IPC_WRAPPER_context);
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_ERROR(("Error in IPC_TL_CLIENT_Receive()"));
                        status = IPC_WRAPPER_STATUS_ERROR;
                    }

                    /* Remember the client mutex and unlock later */
                    queue_mutex = &(client_comp_ref_node->read_mutex);
                }

                /* Don't free the message buffer here, its a callback function responsibilty */
                /* to free the given msg buffer. This is added to avoid memcpy between */
                /* ipc and interface componenet */
#if 0
                if (message != NULL)
                {
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, message);
                    message = NULL;
                }
#endif /* 0 */

                /* Free memory */
                if(node_data != NULL)
                {
                    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, node_data);
                    node_data = NULL;
                }

                /* Broadcast the conditional variable to check if we have any more events */
                if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx)))
                {
                    /* Unlock the component / client mutex which we locked above via SYSTEMUTIL_DLIST_Find */
                    if(queue_mutex != NULL)
                    {
                        (void)SYSTEMUTIL_THR_MutexUnlock(queue_mutex);
                        queue_mutex = NULL;
                    }
                    (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_pool_cond);
                    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx);
                }
            }
            else
            {
                IPC_WRAPPER_DBG_WARN(("node_data NULL. Go back and wait for an event."));
            }
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return NULL;
}

/**
 * @link IPC_WRAPPER_Shutdown() IPC_WRAPPER_Shutdown() @endlink
 */
static SYSTEM_STATUS IPC_WRAPPER_Shutdown(void)
{
    uint32_t i = 0U;
    void * l_ret;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_Shutdown");

    /* Cleanup the client component reference list */
    IPC_WRAPPER_DBG_INFO(("Cleaning up client comp ref list"));
    (void)IPC_DList_Remove(f_IPC_WRAPPER_client_component_ref);
    f_IPC_WRAPPER_client_component_ref = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    f_IPC_WRAPPER_client_component_ref_count = 0U;

    /* Cleanup the server list */
    IPC_WRAPPER_DBG_INFO(("Cleaning up component server list"));
    (void)IPC_DList_Remove(f_IPC_WRAPPER_components);
    f_IPC_WRAPPER_components = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    f_IPC_WRAPPER_server_component_ref_count = 1U;

    /* Server comp id list entries should have been deleted by now. But clean it up anyway, just in case any node is left out. */
    IPC_WRAPPER_DBG_INFO(("Cleaning up server comp id list"));
    (void)IPC_DList_Remove(f_IPC_WRAPPER_server_component_id);
    f_IPC_WRAPPER_server_component_id = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    f_IPC_WRAPPER_server_component_id_count = 0U;

    /* Cleanup Connection Handle List */
     memset(&f_IPC_WRAPPER_valid_conn_handle_list, IPC_WRAPPER_INVALID_IPC_CONN_HANDLE,
            (IPC_WRAPPER_MAX_IPC_CONN_HANDLE_INDEX * sizeof(IPC_ConnectionHandle)));

    /* Clean up the client server reference list */
    IPC_WRAPPER_DBG_INFO(("Cleaning up client server ref list"));
    (void)IPC_DList_Remove(f_IPC_WRAPPER_client_server_ref);
    f_IPC_WRAPPER_client_server_ref = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    f_IPC_WRAPPER_client_server_ref_count = 0U;

    /* Clean up the event list */
    IPC_WRAPPER_DBG_INFO(("Cleaning up event list"));
    (void)IPC_DList_Remove(f_IPC_WRAPPER_event_list);
    f_IPC_WRAPPER_event_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    /*
          * Signal to server control thread that IPC_WRAPPER is shutting down - the server
          * thread then deals with waiting for other threads to exit.
          */
    if (IPC_TL_STATUS_OK != IPC_TL_SERVER_SendToSelf(f_IPC_WRAPPER_server_handle,
                                                     IPC_WRAPPER_SHUTDOWN_THREAD,
                                                     NULL,
                                                     0U))
    {
        IPC_WRAPPER_DBG_ERROR(("Failed to signal server thread to start shutdown"));
        status = IPC_WRAPPER_STATUS_ERROR;
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(&f_IPC_WRAPPER_CtrlThread, &l_ret)))
    {
        IPC_WRAPPER_DBG_ERROR(("SYSTEMUTIL_THR_Join failure waiting for server thread exit"));
        status = IPC_WRAPPER_STATUS_ERROR;
    }
    else
    {
        IPC_WRAPPER_DBG_INFO(("Server thread exit complete"));
    }

    /* Now shutdown pool threads */
    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_IPC_WRAPPER_pool_mtx)))
    {
        f_IPC_WRAPPER_pool_shutdown = true;
        (void)SYSTEMUTIL_THR_CondBroadcast(&f_IPC_WRAPPER_pool_cond);
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_WRAPPER_pool_mtx);

        /* Wait for threads to shut down */
        for (i = 0U; i < f_IPC_WRAPPER_numPoolThreads; i++)
        {
            IPC_WRAPPER_DBG_INFO(("Waiting for pool threads to exit"));
            (void)SYSTEMUTIL_THR_Join(&f_IPC_WRAPPER_PoolThread[i], &l_ret);
        }

        f_IPC_WRAPPER_pool_shutdown = false;
    }
    else
    {
        IPC_WRAPPER_DBG_ERROR(("Unable to lock pool mutex"));
        status = IPC_WRAPPER_STATUS_ERROR;
    }

    IPC_WRAPPER_DBG_INFO(("Pool threads terminated"));
    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, f_IPC_WRAPPER_PoolThread);

    /* Close IPC_TL server control queue */
    if (IPC_TL_STATUS_OK != IPC_TL_SERVER_Terminate(f_IPC_WRAPPER_server_handle))
    {
        IPC_WRAPPER_DBG_ERROR(("Failed to terminate server control queue"));
        status = IPC_WRAPPER_STATUS_ERROR;
    }
    f_IPC_WRAPPER_server_handle = IPC_TL_NULL_HANDLE;

    /* Check the memory pool size */
    IPC_WRAPPER_DBG_INFO(("Memory Pool Free %u\n",
                                           MEMMAN_API_GetMemorySizeP(g_IPC_WRAPPER_mempool,
                                                                     MEMMAN_API_MemInfoPoolFreeSize)));
    IPC_WRAPPER_DBG_INFO(("Memory Pool Total %u\n",
                                           MEMMAN_API_GetMemorySizeP(g_IPC_WRAPPER_mempool,
                                                                     MEMMAN_API_MemInfoPoolTotalSize)));
    /* Final destruction of IPC_WRAPPER resources */
    (void)SYSTEMUTIL_TBX_MPOOL_Destroy(g_IPC_WRAPPER_context, g_IPC_WRAPPER_mempool);
    (void)SYSTEMUTIL_CTX_ContextDestroy(g_IPC_WRAPPER_context);
    (void)SYSTEMUTIL_DLIST_Term();
    (void)IPC_TL_CLIENT_Term();
    (void)IPC_TL_SERVER_Term();
    (void)SYSTEMUTIL_TBX_MPOOL_Term();
    (void)SYSTEMUTIL_TBX_Term();
    (void)SYSTEMUTIL_THR_Term();
    (void)MEMMAN_API_Term();
    (void)SYSTEMCONFIG_Term();
    (void)DIAG_LOG_UnregisterTraceSegment(g_IPC_WRAPPER_segment);
    (void)DIAG_LOG_Term();

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_deserialiseControlMessage() IPC_WRAPPER_deserialiseControlMessage() @endlink
 */
static void IPC_WRAPPER_deserialiseControlMessage(IPC_WRAPPER_CtrlMsg * ctrlMessage, uint8_t * message)
{
    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_deserialiseControlMessage");

    IPC_WRAPPER_DBG_INFO(("control message event %u", ctrlMessage->event));

    switch(ctrlMessage->event)
    {
        case IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1:
            ctrlMessage->msg.discOne.componentIndex = message[0];
            ctrlMessage->msg.discOne.interface = &message[1];
            break;

        case IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE:
            ctrlMessage->msg.discResp.version = ((uint32_t)message[0] & 0xFFU);
            ctrlMessage->msg.discResp.version |= ((uint32_t)message[1] & 0xFFU) << 8U;
            ctrlMessage->msg.discResp.version |= ((uint32_t)message[2] & 0xFFU) << 16U;
            ctrlMessage->msg.discResp.version |= ((uint32_t)message[3] & 0xFFU) << 24U;
            ctrlMessage->msg.discResp.result = message[4];
            ctrlMessage->msg.discResp.connIndex = message[5];
            ctrlMessage->msg.discResp.name = &message[6];
            break;

        case IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_2:
        case IPC_TL_WRAPPER_CONNECTION_ESTABLISHED:
            ctrlMessage->msg.discTwo.version = ((uint32_t)message[0] & 0xFFU);
            ctrlMessage->msg.discTwo.version |= ((uint32_t)message[1] & 0xFFU) << 8U;
            ctrlMessage->msg.discTwo.version |= ((uint32_t)message[2] & 0xFFU) << 16U;
            ctrlMessage->msg.discTwo.version |= ((uint32_t)message[3] &0xFFU) << 24U;
            ctrlMessage->msg.discTwo.connIndex = message[4];
            ctrlMessage->msg.discTwo.clientNum = message[5];
            ctrlMessage->msg.discTwo.compIndex = message[6];
            ctrlMessage->msg.discTwo.ifIndex = message[7];
            ctrlMessage->msg.discTwo.threadinfoName = &message[8];
            break;

        case IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING:
            ctrlMessage->msg.clIncoming.hdl = message[0];
            break;

        case IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING:
            ctrlMessage->msg.srvIncoming.componentIndex = message[0];
            ctrlMessage->msg.srvIncoming.interfaceIndex = message[1];
            break;

        case IPC_WRAPPER_SHUTDOWN_THREAD:
            /* No actual message content for this */
            break;

        case IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE:
            ctrlMessage->msg.clClose.version = (((uint32_t)message[0]) & 0xFFU);
            ctrlMessage->msg.clClose.version |= (((uint32_t)message[1]) & 0xFFU) << 8U;
            ctrlMessage->msg.clClose.version |= (((uint32_t)message[2]) & 0xFFU) << 16U;
            ctrlMessage->msg.clClose.version |= (((uint32_t)message[3]) &0xFFU) << 24U;
            ctrlMessage->msg.clClose.connIndex = message[4];
            ctrlMessage->msg.clClose.from_client = (bool)message[5];
            break;
        case IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE:
            ctrlMessage->msg.srvIncoming.componentIndex = message[0];
            ctrlMessage->msg.srvIncoming.interfaceIndex = message[1];
            break;
        default:
            /* Nothing to do for unknown messages */
            break;
    }
    IPC_WRAPPER_DBG_FN_EXIT(IPC_WRAPPER_STATUS_OK);

}

/**
 * @link IPC_WRAPPER_serialiseControlMessage() IPC_WRAPPER_serialiseControlMessage() @endlink
 */
static void IPC_WRAPPER_serialiseControlMessage(IPC_WRAPPER_CtrlMsg * ctrlMessage, uint8_t ** message, uint16_t * msgLength)
{
    uint32_t i = 0U;
    uint32_t strLen = 0U;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_serialiseControlMessage");

    IPC_WRAPPER_DBG_INFO(("control message event %u", ctrlMessage->event));

    ctrlMessage = ctrlMessage;

    switch(ctrlMessage->event)
    {
        case IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_1:
            strLen = (uint32_t)strlen((char *)ctrlMessage->msg.discOne.interface);
            *msgLength = (uint16_t)(1U + strLen + 1U);
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = ctrlMessage->msg.discOne.componentIndex;

                /* Copy the string and then append a NULL terminator character */
                memcpy(&(*message)[i], ctrlMessage->msg.discOne.interface, (size_t)strLen);
                i += strLen;
                (*message)[i++] = (uint8_t)'\0';
            }
            break;

        case IPC_WRAPPER_SERVER_TO_CLIENT_INTERFACE_DISCOVERY_RESPONSE:
            strLen = (uint32_t)strlen((char *)ctrlMessage->msg.discResp.name);
            *msgLength = (uint16_t)(4U + 1U + 1U + 1U + strLen + 1U);
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = (uint8_t)(ctrlMessage->msg.discResp.version & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discResp.version >> 8U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discResp.version >> 16U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discResp.version >> 24U) & 0xFFU);
                (*message)[i++] = ctrlMessage->msg.discResp.result;
                (*message)[i++] = ctrlMessage->msg.discResp.connIndex;

                /* Copy the string and then append a NULL terminator character */
                memcpy(&(*message)[i], ctrlMessage->msg.discResp.name, (size_t)strLen);
                i += strLen;
                (*message)[i++] = (uint8_t)'\0';

            }
            break;

        case IPC_WRAPPER_CLIENT_TO_SERVER_INTERFACE_DISCOVERY_STAGE_2:/* TODO: Remove one of these */
        case IPC_TL_WRAPPER_CONNECTION_ESTABLISHED:
            strLen = (uint32_t)strlen((char *)ctrlMessage->msg.discTwo.threadinfoName);
            *msgLength = 4U + 1U + 1U + 1U + 1U + strLen + 1U;
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = (uint8_t)(ctrlMessage->msg.discTwo.version & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discTwo.version >> 8U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discTwo.version >> 16U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.discTwo.version >> 24U) & 0xFFU);
                (*message)[i++] = ctrlMessage->msg.discTwo.connIndex;
                (*message)[i++] = ctrlMessage->msg.discTwo.clientNum;
                (*message)[i++] = ctrlMessage->msg.discTwo.compIndex;
                (*message)[i++] = ctrlMessage->msg.discTwo.ifIndex;

                /* Copy the string and then append a NULL terminator character */
                memcpy(&(*message)[i], ctrlMessage->msg.discTwo.threadinfoName, (size_t)strLen);
                i += strLen;
                (*message)[i++] = (uint8_t)'\0';
            }
            break;

        case IPC_WRAPPER_MESSAGE_FROM_CLIENT_INCOMING:
            *msgLength = 1U;
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = ctrlMessage->msg.clIncoming.hdl;
            }
            break;

        case IPC_WRAPPER_MESSAGE_FROM_SERVER_INCOMING:
            *msgLength = 1U + 1U;
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = ctrlMessage->msg.srvIncoming.componentIndex;
                (*message)[i++] = ctrlMessage->msg.srvIncoming.interfaceIndex;
            }
            break;

        case IPC_WRAPPER_SHUTDOWN_THREAD:
            /* No actual message content for this */
            break;

        case IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE:
            *msgLength = 4U + 1U + 1U;
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = (uint8_t)(ctrlMessage->msg.clClose.version & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.clClose.version >> 8U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.clClose.version >> 16U) & 0xFFU);
                (*message)[i++] = (uint8_t)((ctrlMessage->msg.clClose.version >> 24U) & 0xFFU);
                (*message)[i++] = ctrlMessage->msg.clClose.connIndex;
                (*message)[i++] = (uint8_t)ctrlMessage->msg.clClose.from_client;
            }
            break;

        case IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE:
            *msgLength = 1U + 1U;
            *message = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (uint32_t)*msgLength);

            if (NULL != *message)
            {
                (*message)[i++] = ctrlMessage->msg.srvIncoming.componentIndex;
                (*message)[i++] = ctrlMessage->msg.srvIncoming.interfaceIndex;
            }
            break;
        default:
            /* Nothing to do for unknown messages */
            break;
    }

    IPC_WRAPPER_DBG_FN_EXIT(IPC_WRAPPER_STATUS_OK);
}

/**
 * @link IPC_WRAPPER_ClientCloseConnection() IPC_WRAPPER_ClientCloseConnection() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ClientCloseConnection( IPC_WrapperClientCompRef_struct *client_comp_ref,
                                                 IPC_WrapperClientComponentInterfaceRef_struct * client_comp_if_ref,
                                                 bool client_close_flag )
{
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_ERROR;
    IPC_WrapperClientServerRef_struct *client_server_ref = NULL;
    SYSTEMUTIL_DLIST_ListNode_t client_server_ref_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    IPC_WrapperListSearchKey_struct search_key;
    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    IPC_WrapperListNode_struct *node = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ClientCloseConnection");

    /* Find the client server reference instance */
    /* Prepare the search key */
    search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
    search_key.key_data.comp_idx = client_comp_ref->local_server_index;

    client_server_ref_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_client_server_ref,
                                                   (const void *)&search_key,
                                                   IPC_DList_FindListNode);

    if(client_server_ref_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* Get node data */
        node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(client_server_ref_node);
        client_server_ref = (IPC_WrapperClientServerRef_struct *)(node->node_data);
        IPC_WRAPPER_DBG_INFO(("Found client server ref node with id %x linked with client comp ref %x and i/f %x!",
                               client_server_ref->index, client_comp_ref->index, client_comp_if_ref->index));
        status = IPC_WRAPPER_STATUS_OK;
    }
    else
    {
        IPC_WRAPPER_DBG_ERROR(("Client server ref with index %x not found", client_comp_ref->local_server_index));
    }

    if(SYSTEM_STATUS_IS_OK(status) && (client_server_ref != NULL))
    {
        if(client_close_flag == true)
        {
            IPC_WRAPPER_CtrlMsg ctrlMessage;
            uint8_t * l_message = NULL;
            uint16_t l_msgLen = 0U;

            /* Send client close event to server */
            ctrlMessage.event = IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE;
            ctrlMessage.msg.clClose.version = 1U;
            ctrlMessage.msg.clClose.connIndex = client_comp_if_ref->remoteConnIndex;
            ctrlMessage.msg.clClose.from_client = true;

            IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

            if (NULL != l_message)
            {
                /* Send message to server indicating client disconnect */
                if (IPC_TL_CLIENT_Send(client_server_ref->handle,
                                       ctrlMessage.event,
                                       l_message,
                                       l_msgLen) != IPC_TL_STATUS_OK)
                {
                    status = IPC_WRAPPER_STATUS_ERROR;
                    IPC_WRAPPER_DBG_ERROR(("FAILED to send control message to server control thread"));
                }

                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_message);
            }
        }

        /* Continue the resource cleanup */
        /* Remove any pending events for this interface */
        if(IPC_WRAPPER_RemoveFromEventQueue(false, (void *)client_comp_if_ref) != IPC_WRAPPER_STATUS_OK)
        {
            IPC_WRAPPER_DBG_WARN(("Unable to clean up the event list for this connection"));
        }

        /* Find the client component reference instance */
        list_node = SYSTEMUTIL_DLIST_Find(client_comp_ref->interfaces,
                                          (void *)&client_comp_if_ref->index,
                                          IPC_DList_FindListNode);

        /* Check to see if we already have this interface registered */
        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /* Delete this client reference */
            (void)IPC_DList_NodeDataDel(client_comp_ref->interfaces, list_node);

            client_comp_ref->refCount--;
            client_comp_ref->interface_count--;
            if (client_comp_ref->refCount == 0U)
            {
                IPC_WRAPPER_DBG_INFO(("Cleaning up client-component as reference count is now 0"));

                /* Close the IPCTL client connection */
                if (IPC_TL_CLIENT_Close(client_comp_ref->handle) != IPC_TL_STATUS_OK)
                {
                    IPC_WRAPPER_DBG_ERROR(("IPC_TL_CLIENT_Close failed. But proceeding with closing connection anyway."));
                    status = IPC_WRAPPER_STATUS_ERROR;
                }

                /* Clean up the interface list and mark list as NULL */
                (void)IPC_DList_Remove(client_comp_ref->interfaces);
                client_comp_ref->interfaces = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }

        /* decrement the client -> server reference */
        if(client_server_ref->refCount > 0U)
        {
            client_server_ref->refCount--;
        }

        if(client_close_flag == false)
        {
            /* Send an acknowledgement to server */
            if (IPC_TL_CLIENT_Send(client_server_ref->handle,
                                   IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE_RESPONSE,
                                   NULL,
                                   0U) != IPC_TL_STATUS_OK)
            {
                IPC_WRAPPER_DBG_WARN(("FAILED to send client close responsee to server control thread"));
            }
        }

        /* Remove client server reference for this process if reference count is zero */
        if (client_server_ref->refCount == 0U)
        {
            IPC_WRAPPER_DBG_INFO(("Cleaning up client-server as reference count is now 0"));

            (void)IPC_DList_NodeDataDel(f_IPC_WRAPPER_client_server_ref, client_server_ref_node);
        }
    }

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_ServerCloseConnection() IPC_WRAPPER_ServerCloseConnection() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCloseConnection(IPC_WrapperComponent_struct *server_node)
{
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperServerCompId_struct *server_comp_id_ref = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t next_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;
    char *l_name = NULL;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerCloseConnection");

    /* Go through server component id list and send close event to all the connections */

    /* Go through the nodes of the list */
    if (f_IPC_WRAPPER_server_component_id != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        next_node = SYSTEMUTIL_DLIST_First(f_IPC_WRAPPER_server_component_id);
        while(next_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            list_node = next_node;
            next_node = SYSTEMUTIL_DLIST_Next(f_IPC_WRAPPER_server_component_id, list_node);

            /* Get node data */
            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            server_comp_id_ref = (IPC_WrapperServerCompId_struct *)(node->node_data);

            if(server_comp_id_ref->component->comp_idx == server_node->comp_idx)
            {
                IPC_WRAPPER_CtrlMsg ctrlMessage;
                uint8_t *l_message = NULL;
                uint16_t l_msgLen = 0U;
                IPC_WRAPPER_DBG_INFO(("Found a match"));

                /* Send a close connection message to client */
                ctrlMessage.event = IPC_WRAPPER_SERVER_TO_CLIENT_CLOSE;
                ctrlMessage.msg.serverClose.componentIndex = server_comp_id_ref->remoteComponentIndex;
                ctrlMessage.msg.serverClose.interfaceIndex = server_comp_id_ref->remoteInterfaceIndex;
                IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

                if (NULL != l_message)
                {
                    struct timespec timeout;

                    /* First send message to client control thread indicating incoming message ... */
                    if (IPC_TL_SERVER_Send(f_IPC_WRAPPER_server_handle,
                                           server_comp_id_ref->remoteControlNumber,
                                           ctrlMessage.event,
                                           l_message,
                                           l_msgLen) != IPC_TL_STATUS_OK)
                    {
                        IPC_WRAPPER_DBG_WARN(("FAILED to send control message"));
                    }
                    else
                    {
                        /* Now wait for the reply from client */
                        (void)clock_gettime(CLOCK_REALTIME, &timeout);
                        timeout.tv_sec+=(time_t)CLIENT_CLOSE_RESPONSE_TIMEOUT;

                        if(sem_timedwait(&f_clientCloseRespSem, &timeout) == -1)
                        {
                            IPC_WRAPPER_DBG_WARN(("Timed out getting acknowledgement from client"));
                        }
                        else
                        {
                            IPC_WRAPPER_DBG_INFO(("Removed the %d server comp id connection instance", server_comp_id_ref->index));
                        }

                        /*
                         * Send a self close message to server control thread. This will
                         * send a control callback to registered component and clean up
                         * the event queue and server comp id node.
                         */
                        ctrlMessage.event = IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE;
                        ctrlMessage.msg.clClose.version = 1U;
                        ctrlMessage.msg.clClose.connIndex = server_comp_id_ref->index;
                        ctrlMessage.msg.clClose.from_client = false;

                        IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

                        if (NULL != l_message)
                        {
                            /* Send message to server indicating client disconnect */
                            if (IPC_TL_SERVER_SendToSelf(f_IPC_WRAPPER_server_handle,
                                                         ctrlMessage.event,
                                                         l_message,
                                                         l_msgLen) != IPC_TL_STATUS_OK)
                            {
                                status = IPC_WRAPPER_STATUS_ERROR;
                                IPC_WRAPPER_DBG_ERROR(("FAILED to send control message to server control thread"));
                            }
                            else
                            {
                                /* Now wait for the reply from client */
                                (void)clock_gettime(CLOCK_REALTIME, &timeout);
                                timeout.tv_sec+=(time_t)SERVER_CLOSE_RESPONSE_TIMEOUT;

                                if(sem_timedwait(&f_serverCloseRespSem, &timeout) == -1)
                                {
                                    IPC_WRAPPER_DBG_WARN(("Timed out getting acknowledgement from server control thread"));
                                }
                                else
                                {
                                    IPC_WRAPPER_DBG_INFO(("Removed the %d server comp id connection", server_comp_id_ref->index));
                                }
                            }
                            (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_message);
                        }
                    }
                }
            }
        }
    }

    /* All the connections would have been closed by now. It is safe to terminate the server now. */
    if (server_node->serverHandleTL != IPC_TL_NULL_HANDLE)
    {
        (void)IPC_TL_SERVER_Terminate(server_node->serverHandleTL);
        server_node->serverHandleTL = IPC_TL_NULL_HANDLE;
    }
    else
    {
        IPC_WRAPPER_DBG_WARN(("Server not running %x", server_node->comp_idx));
    }

    /* We are done with terminating all client to interface connections. Clean up the interface list. */
    if(server_node->interfaceCount != 0U)
    {
        if(IPC_DList_Remove(server_node->interfaces) != IPC_WRAPPER_STATUS_OK)
        {
            status = IPC_WRAPPER_STATUS_ERROR;
        }
    }

    /* Free the memory allocated for internal members */
    if (NULL != server_node->name)
    {
        uint32_t name_len = strlen((const char*)server_node->name);
        l_name = MEMMAN_API_AllocStaticP(g_IPC_WRAPPER_mempool, (name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN + 1U));

        if (NULL != l_name)
        {
            (void)snprintf(l_name, (size_t)(strlen((const char*)server_node->name) + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN),
                           "%s%s", (char const *)server_node->name, IPC_WRAPPER_COMP_SHARED_MUTEX_TAG);

            l_name[name_len + IPC_WRAPPER_COMP_SHARED_MUTEX_TAG_LEN] = '\0';

            /* Unmap the shared memory area */
            (void)SYSTEMUTIL_THR_MutexDestroy(server_node->comp_mutex);
            (void)munmap((void*)server_node->comp_mutex, sizeof(SYSTEMUTIL_THR_Mutex_t));

#ifdef ENABLE_ANDROID_SUPPORT
            android_shm_unlink((const char*)l_name, false);
            android_shm_unlink((const char*)l_name, true);
#else
            (void)shm_unlink(l_name);
#endif
        }
        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool,
                                     server_node->name);
    }

    /* Free the ipc address string */
    if (server_node->ipc_addr != NULL)
    {
        (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, server_node->ipc_addr);
    }

    /* Free the memory allocated for the component data */
    (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, server_node);

    IPC_WRAPPER_DBG_FN_EXIT(status);

    return status;
}

/**
 * @link IPC_WRAPPER_ServerCloseConnection() IPC_WRAPPER_ServerCloseConnection() @endlink
 */
SYSTEM_STATUS IPC_WRAPPER_ServerCloseClientConnection(IPC_ConnectionHandle conHandle)
{
    uint8_t server_index;
    uint8_t *l_message = NULL;
    uint16_t l_msgLen = 0U;
    struct timespec timeout;

    IPC_WrapperListSearchKey_struct search_key;
    IPC_WrapperListNode_struct *node = NULL;
    IPC_WrapperServerCompId_struct *server_comp_id_ref = NULL;
    IPC_WRAPPER_CtrlMsg ctrlMessage;

    SYSTEMUTIL_DLIST_ListNode_t list_node = NULL;
    SYSTEM_STATUS status = IPC_WRAPPER_STATUS_OK;

    IPC_WRAPPER_DBG_FN_ENTRY("IPC_WRAPPER_ServerCloseClientConnection");

    /* Go through server component id list and send close event to all the connections */
    server_index = IPC_WRAPPER_GetServerIndexFromConnectionHandle(conHandle);

    if (server_index != IPC_WRAPPER_INVALID_SERVER_INDEX)
    {
        /* Prepare the search key */
        search_key.search_key_type = IPC_WrapperList_SearchKeyTypeIdx;
        search_key.key_data.comp_idx = server_index;

        list_node = SYSTEMUTIL_DLIST_Find(f_IPC_WRAPPER_server_component_id,
                                          (const void *)&search_key,
                                          IPC_DList_FindListNode);
        if(list_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /* Get node data */
            node = (IPC_WrapperListNode_struct *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            server_comp_id_ref = (IPC_WrapperServerCompId_struct *)(node->node_data);

            /*
             * Send a self close message to server control thread. This will
             * send a control callback to registered component and clean up
             * the event queue and server comp id node.
             */
            ctrlMessage.event = IPC_WRAPPER_CLIENT_TO_SERVER_CLOSE;
            ctrlMessage.msg.clClose.version = 1U;
            ctrlMessage.msg.clClose.connIndex = server_comp_id_ref->index;
            ctrlMessage.msg.clClose.from_client = false;

            IPC_WRAPPER_serialiseControlMessage(&ctrlMessage, &l_message, &l_msgLen);

            if (NULL != l_message)
            {
                /* Send message to server indicating client disconnect */
                if (IPC_TL_SERVER_SendToSelf(f_IPC_WRAPPER_server_handle,
                                             ctrlMessage.event,
                                             l_message,
                                             l_msgLen) != IPC_TL_STATUS_OK)
                {
                    status = IPC_WRAPPER_STATUS_ERROR;
                    IPC_WRAPPER_DBG_ERROR(("FAILED to send control message to server control thread"));
                }
                else
                {
                    /* Now wait for the reply from client */
                    (void)clock_gettime(CLOCK_REALTIME, &timeout);
                    timeout.tv_sec+=(time_t)SERVER_CLOSE_RESPONSE_TIMEOUT;

                    if(sem_timedwait(&f_serverCloseRespSem, &timeout) == -1)
                    {
                        IPC_WRAPPER_DBG_WARN(("Timed out getting acknowledgement from server control thread"));
                    }
                    else
                    {
                        IPC_WRAPPER_DBG_INFO(("Removed the %d server comp id connection", server_comp_id_ref->index));
                    }
                }

                (void)MEMMAN_API_FreeStaticP(g_IPC_WRAPPER_mempool, l_message);
            }
        }
    }
    else
    {
        IPC_WRAPPER_DBG_ERROR(("Unable to find the server comp id ref with index %d", server_index));
    }

    return status;
}

