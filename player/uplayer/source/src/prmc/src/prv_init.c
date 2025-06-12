/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV(Private)
*  File Name         : prv_int.c
*  Author             : Amit Katyal
*  Originated        :
*
*  Description       : This file contains the implementation of the PRV initialization
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdint.h>
#include <string.h>
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "memman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig.h"
#include "http_api_async.h"
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#else
#include "mdrm_api.h"
#endif
#include "prv_task.h"
#include "prv_init.h"


#define PRV_CFG_FILE_SECTION_THREAD       ("SYSTEMUTIL_THREAD")

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_COMP_NAME                     ("PRMC")
#define PRV_CFG_FILE_SECTION_MEM          ("PRMC_MEM_POOL")
#define PRV_CFG_FILE_MEM_POOL_SIZE        ("PRMC_MEM_POOL_SIZE")
#define PRV_CFG_FILE_THREAD_NAME          ("PRMC_TASK_NAME")
#define PRV_MEM_POOL_NAME                 ("PRMC_MEM")
#else
#define PRV_COMP_NAME                     ("PRV")
#define PRV_CFG_FILE_SECTION_MEM          ("PRV_MEM_POOL")
#define PRV_CFG_FILE_MEM_POOL_SIZE        ("PRV_MEM_POOL_SIZE")
#define PRV_CFG_FILE_THREAD_NAME          ("PRV_TASK_NAME")
#define PRV_MEM_POOL_NAME                 ("PRV_MEM")
#endif
#define PRV_MAX_THREAD_NAME_LEN           (11)
#define PRV_REQUEST_MAX_NODES             (10)

#define CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(status, init_state, new_state)       \
if(SYSTEM_STATUS_IS_OK(status))                                                   \
{                                                                                 \
    (init_state = new_state);                                                     \
}                                                                                 \
else                                                                              \
{                                                                                 \
    PRV_DBG_INFO(("Error during initialization::init_state[%d]", init_state));   \
    break;                                                                        \
}

/* extern variables */
extern SYSTEMUTIL_THR_Mutex_t g_prv_global_var_mutex;
extern SYSTEMITC_API_QUEUE g_prv_ev_queue;

bool is_terminate_task  = false;
SYSTEMUTIL_THR_Cond_t   g_prv_condition_wait;
SYSTEMUTIL_CTX_Context  g_prv_sysutil_context;
SYSTEMUTIL_DLIST_List_t g_prv_request_list;

DIAG_LOG_uiSegmentId_t       g_prv_diag_segId;
MEMMAN_API_MemoryPoolHandle *g_prv_memory_pool = NULL;

/* static variables */
static SYSTEMUTIL_THR_Mutex_t g_prv_cond_wait_mutex              = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t g_prv_store_mutex                  = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static PRV_INIT_STATE        g_prv_init_state                   = PRV_INIT_STATE_UNINITIALIZED;
static PRV_SERVER_CONFIG     g_prv_server_config                = {0};
static char g_prv_root_request_uri[MAX_ROOT_REQUEST_URI_LENGTH]  = {0};

/* static methods */
static void          PRV_SetInitState(PRV_INIT_STATE init_state);
static SYSTEM_STATUS PRV_DiagInit(void);
static SYSTEM_STATUS PRV_MEM_Init(void);
static SYSTEM_STATUS PRV_CreateQueue(void);
static SYSTEM_STATUS PRV_CreateTask(void);
static int           PRV_CtxPrintLog(char *msg);
static int           PRV_CtxPrintError(char *msg);

#ifdef PRV_MEMORY_LEAK_ANALYSIS
#define MAX_NUM_OF_SLOT (100)
typedef struct _memory_leak_analysis
{
  void* ptr;
  uint32_t size;
} MEMORY_LEAK_ANALYSIS;
static MEMORY_LEAK_ANALYSIS memory_leak[MAX_NUM_OF_SLOT] = {{0}};
#endif

#ifdef PRV_MEMORY_LEAK_ANALYSIS
/******************************************************************************
 *  Function Name : PRV_AnalyzeMemoryLeak
 *
 *  \brief        : detect memory leak
 *
 *  \param[in]    : NONE
 *
 *  \return       : NONE
 *
 *****************************************************************************/
void PRV_AnalyzeMemoryLeak(void)
{
    uint32_t loop_idx = 0;
    for(; loop_idx < MAX_NUM_OF_SLOT; loop_idx++)
    {
        if(memory_leak[loop_idx].ptr != NULL)
        {
            PRV_DBG_INFO(("Memory Leak Pointer = [0x%x] size [%d]\n", memory_leak[loop_idx].ptr, memory_leak[loop_idx].size));
        }
    }
}
#endif

/******************************************************************************
 *  Function Name : PRV_MEM_POOL_AllocateMemory
 *
 *  \brief        : Allocate memory
 *
 *  \param[in]    : size_to_allocate
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
void *PRV_MEM_POOL_AllocateMemory(uint32_t size_to_allocate)
{
    void *ppsc_alloc_ptr = NULL;
#ifdef PRV_MEMORY_LEAK_ANALYSIS
    uint8_t  *ptr = NULL;
    uint32_t loop_idx = 0;
#endif
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("size_to_allocate [%d]", size_to_allocate));
    if(g_prv_memory_pool != NULL)
    {
        ppsc_alloc_ptr = MEMMAN_API_AllocStaticP(g_prv_memory_pool, size_to_allocate);
#ifdef PRV_MEMORY_LEAK_ANALYSIS
        for(; loop_idx < MAX_NUM_OF_SLOT; loop_idx++)
        {
            if(memory_leak[loop_idx].ptr == NULL)
            {
                memory_leak[loop_idx].ptr  = ppsc_alloc_ptr;
                memory_leak[loop_idx].size = size_to_allocate;
                break;
            }
        }
        if(loop_idx >= MAX_NUM_OF_SLOT)
        {
             PRV_DBG_INFO(("Number of slots for memory leak analysis are not enough\n"));
             *ptr = 5;
        }
#endif
    }
    PRV_FN_EXIT(ppsc_alloc_ptr);
    return ppsc_alloc_ptr;
}


/******************************************************************************
 *  Function Name : PRV_MEM_POOL_FreeMemory
 *
 *  \brief        : Free memory
 *
 *  \param[in]    : prv_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS PRV_MEM_POOL_FreeMemory(void *prv_alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
#ifdef PRV_MEMORY_LEAK_ANALYSIS
    uint32_t loop_idx = 0;
#endif

    PRV_FN_ENTRY(__FUNCTION__);
    if(g_prv_memory_pool != NULL)
    {
#ifdef PRV_MEMORY_LEAK_ANALYSIS
        for(; loop_idx < MAX_NUM_OF_SLOT; loop_idx++)
        {
            if(memory_leak[loop_idx].ptr == prv_alloc_ptr)
            {
                memory_leak[loop_idx].ptr  = NULL;
                memory_leak[loop_idx].size = 0;
                break;
            }
        }
#endif
        status = MEMMAN_API_FreeStaticP(g_prv_memory_pool, prv_alloc_ptr);
        PRV_DBG_INFO(("Memory Freed[0x%x]\n", prv_alloc_ptr));
    }
    PRV_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 *  Function Name : PRV_CtxPrintLog
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int PRV_CtxPrintLog(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : PRV_CtxPrintError
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int PRV_CtxPrintError(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/*Post an event to PRV task */
PRV_STATUS PRV_PostEvent(PL_PRV_TASK_MSG *msg)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    PRV_FN_ENTRY(__FUNCTION__);
    status = SYSTEMITC_API_PostEvent(&g_prv_ev_queue, (msg->event),
                                     msg->payload, msg->payload_size);
    if(SYSTEM_STATUS_IS_OK(status))
    {
        prv_status = PRV_STATUS_OK;
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/*Query request state */
PRV_REQUEST_STATE PRV_GetRequestState(PRV_REQUEST_NODE *request_node)
{
    PRV_REQUEST_STATE current_state;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_global_var_mutex)
    current_state = request_node->request_state;
    PRV_UNLOCK_MUTEX(&g_prv_global_var_mutex)
    PRV_FN_EXIT(current_state);
    return(current_state);
}

/*Handle request state transition */
PRV_STATUS PRV_HandleStateTransition(PRV_REQUEST_NODE *request_node, PRV_REQUEST_STATE new_state)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    PRV_REQUEST_STATE current_state;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_global_var_mutex)
    current_state = request_node->request_state;
    PRV_DBG_INFO(("request_node [0x%x] current_state[%d] new_state[%d]", request_node, current_state, new_state));
    switch(new_state)
    {
        case PRV_REQUEST_STATE_IDLE:
            request_node->request_state = new_state;
            prv_status = PRV_STATUS_OK;
        break;
        case PRV_REQUEST_STATE_IN_PROGRESS:
            if (current_state == PRV_REQUEST_STATE_IDLE)
            {
                request_node->request_state = new_state;
                prv_status = PRV_STATUS_OK;
            }
        break;
        case PRV_REQUEST_STATE_AWAITING_RESPONSE:
            if (current_state == PRV_REQUEST_STATE_IN_PROGRESS)
            {
                request_node->request_state = new_state;
                prv_status = PRV_STATUS_OK;
            }
        break;
        case PRV_REQUEST_STATE_RESPONSE_RECVD:
            if (current_state == PRV_REQUEST_STATE_AWAITING_RESPONSE)
            {
                request_node->request_state = new_state;
                prv_status = PRV_STATUS_OK;
            }
        break;
        case PRV_REQUEST_STATE_RESPONSE_PROCESSED:
            if((current_state == PRV_REQUEST_STATE_RESPONSE_RECVD) ||
               (current_state == PRV_REQUEST_STATE_IN_PROGRESS)) /* In case of perform request failue, current state will be in-progress */
            {
                request_node->request_state = new_state;
                prv_status = PRV_STATUS_OK;
            }
        break;
        case PRV_REQUEST_STATE_DESTROYED:
            if ((current_state != PRV_REQUEST_STATE_DESTROYED) &&
                (current_state != PRV_REQUEST_STATE_RESPONSE_RECVD))
            {
                request_node->request_state = new_state;
                prv_status = PRV_STATUS_OK;
            }
        break;
        default:
        break;
    }
    PRV_UNLOCK_MUTEX(&g_prv_global_var_mutex)
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}


/* Reset and remove the request node from the list */
PRV_STATUS PRV_ResetRequestNode(SYSTEMUTIL_DLIST_ListNode_t node)
{
    PRV_STATUS prv_status = PRV_STATUS_NOT_OK;
    SYSTEM_STATUS system_status;
    
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_FREE(SYSTEMUTIL_DLIST_NodeGet(node));
    system_status  = SYSTEMUTIL_DLIST_Remove(g_prv_request_list, node);
    system_status |= SYSTEMUTIL_DLIST_NodeDestroy(node);
    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        prv_status = PRV_STATUS_OK;
    }
    PRV_FN_EXIT(prv_status);
    return(prv_status);
}

/******************************************************************************
 *  Function Name : PRV_Init
 *
 *  \brief        : Initialize the resources required by PRV
 *
 *  \param[in]    : None
 *
 *  \return       : None
 *
 *****************************************************************************/
void PRV_Init(void)
{
    SYSTEM_STATUS sys_status;
    PRV_INIT_STATE init_state = PRV_INIT_STATE_UNINITIALIZED;

    PRV_FN_ENTRY(__FUNCTION__);
    do
    {
        sys_status = PRV_DiagInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_DIAG_INITIALZED);
        sys_status = SYSTEMCONFIG_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_CONFIG_INITIALZED);
        sys_status = PRV_MEM_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_MEMMAN_INITIALZED);
        sys_status = PRV_CreateQueue();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_QUEUE_INITIALZED);
        sys_status = SYSTEMUTIL_CTX_ContextCreate( &g_prv_sysutil_context,  PRV_MEM_POOL_AllocateMemory,
                                                    PRV_MEM_POOL_FreeMemory,PRV_CtxPrintLog, PRV_CtxPrintError );
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_CONTEXT_INITIALZED);
        sys_status = SYSTEMUTIL_DLIST_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_DLIST_INITIALZED);
        sys_status = SYSTEMUTIL_DLIST_Create(&g_prv_request_list, g_prv_sysutil_context, PRV_REQUEST_MAX_NODES);
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_REQUEST_LIST_INITIALZED);
        sys_status = PRV_CreateTask();
        CHECK_SYSTEM_STATUS_AND_UPDATE_STATE(sys_status, init_state, PRV_INIT_STATE_INITIALIZATION_DONE);
        PRV_SetInitState(init_state);
    } while(FALSE);
    if(init_state != PRV_INIT_STATE_INITIALIZATION_DONE)
    {
        PRV_DBG_INFO(("Initialization failed"));
        (void)PRV_Term(init_state);
    }
    PRV_FN_EXIT(sys_status);
}

/******************************************************************************
 *  Function Name : PRV_Term
 *
 *  \brief        : De-initialize PRV
 *
 *  \param[in]    : Initialization state
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
PRV_STATUS PRV_Term(PRV_INIT_STATE init_state)
{
    PRV_STATUS     prv_status = PRV_STATUS_NOT_OK;
    PRV_STATUS status      = PRV_STATUS_OK;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_OK;
    PL_PRV_TASK_MSG  msg       = {0};

    PRV_FN_ENTRY(__FUNCTION__);
    switch(init_state)
    {
        case PRV_INIT_STATE_INITIALIZATION_DONE:
            is_terminate_task = true;
            /* post a dummy event */
            prv_status = PRV_PostEvent(&msg);
            if(prv_status != PRV_STATUS_OK)
            {
                system_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            /* Wait for PRV task to finish the termination seqeunce*/
            system_status |= SYSTEMUTIL_THR_CondWait(&g_prv_condition_wait, &g_prv_cond_wait_mutex);
            PRV_DBG_INFO(("Task Terminated::system_status[0x%x]", system_status));
            system_status |= SYSTEMUTIL_THR_CondDestroy(&g_prv_condition_wait);
            system_status |= SYSTEMUTIL_THR_Term();
        case PRV_INIT_STATE_REQUEST_LIST_INITIALZED:
            system_status |= SYSTEMUTIL_DLIST_Destroy(g_prv_request_list);
            g_prv_request_list = NULL;
        case PRV_INIT_STATE_DLIST_INITIALZED:
            system_status |= SYSTEMUTIL_DLIST_Term();
        case PRV_INIT_STATE_CONTEXT_INITIALZED:
            system_status |= SYSTEMUTIL_CTX_ContextDestroy(g_prv_sysutil_context);
            g_prv_sysutil_context = NULL;
        case PRV_INIT_STATE_QUEUE_INITIALZED:
            system_status |= SYSTEMITC_API_DeleteEventQueue(&g_prv_ev_queue);
            system_status |= SYSTEMITC_API_Term();
        case PRV_INIT_STATE_MEMMAN_INITIALZED:
            system_status |= MEMMAN_API_MemoryPoolDestroyP(g_prv_memory_pool);
            system_status |= MEMMAN_API_Term();
            g_prv_memory_pool = NULL;
        case PRV_INIT_STATE_CONFIG_INITIALZED:
            system_status |= SYSTEMCONFIG_Term();
        case PRV_INIT_STATE_DIAG_INITIALZED:
            PRV_DBG_INFO(("Termination Status[0x%x]", system_status));
            system_status |= DIAG_LOG_UnregisterTraceSegment(g_prv_diag_segId);
            system_status |= DIAG_LOG_Term();
        break;
        case PRV_INIT_STATE_UNINITIALIZED:
        default:
        break;
    }
    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        PRV_SetInitState(PRV_INIT_STATE_UNINITIALIZED);
        PRV_DBG_INFO(("Termination success\n"));
    }
    else
    {
        status = PRV_STATUS_NOT_OK;
        PRV_DBG_INFO(("Termination Failed\n"));
    }
    return( status );
}

/******************************************************************************
 *  Function Name : PRV_SetInitState
 *
 *  \brief              : Update init state
 *
 *  \param[in]      : initialization state
 *
 *  \return            : NONE
 *
 *****************************************************************************/

static void PRV_SetInitState(PRV_INIT_STATE init_state)
{
    PRV_FN_ENTRY(__FUNCTION__);
    g_prv_init_state = init_state;
    PRV_DBG_INFO(("Initialization State[%d]", g_prv_init_state));
}

/******************************************************************************
 *  Function Name : PRV_GetInitState
 *
 *  \brief              : Get initialization state
 *
 *  \param[in]      : none
 *
 *  \return            : Initialization state
 *
 *****************************************************************************/

PRV_INIT_STATE PRV_GetInitState(void)
{
    PRV_FN_ENTRY(__FUNCTION__);
    PRV_DBG_INFO(("Initialization State[%d]", g_prv_init_state));
    return( g_prv_init_state );
}

/******************************************************************************
 *  Function Name : PRV_DiagInit
 *
 *  \brief        : Initialize dig component
 *
 *  \param[in]    : None
 *
 *  \return       :  SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS PRV_DiagInit(void)
{
    SYSTEM_STATUS system_status;
    
    PRV_FN_ENTRY(__FUNCTION__);
    system_status = DIAG_LOG_Init();
    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        /*Register PRV for Diag Log*/
        system_status = DIAG_LOG_RegisterTraceSegment(PRV_COMP_NAME, strlen(PRV_COMP_NAME), NULL, &g_prv_diag_segId);
    }
    else
    {
        PRV_DBG_INFO(("Diag Init Failed"));
    }
    PRV_FN_EXIT(system_status);
    return( system_status );
}
/******************************************************************************
 *  Function Name : PRV_CreateTask
 *
 *  \brief               : Create task
 *
 *  \param[in]       : None
 *
 *  \return             : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS PRV_CreateTask(void)
{
    SYSTEMUTIL_THR_Thread_t prv_thread_hdl;
    SYSTEM_STATUS cfg_file_status;
    SYSTEM_STATUS util_thr_status;
    SYSTEM_STATUS system_status    = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t max_thread_name_len   = PRV_MAX_THREAD_NAME_LEN;
    uint32_t prv_thr_stack        = 0;
    uint8_t thread_name_buffer[PRV_MAX_THREAD_NAME_LEN] = {0};

    PRV_FN_ENTRY(__FUNCTION__);
    cfg_file_status = SYSTEMCONFIG_OpenFile(PRV_CONFIG_FILE, &cfg_handle);
    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        cfg_file_status = SYSTEMCONFIG_GetStringValue(cfg_handle, PRV_CFG_FILE_SECTION_THREAD, PRV_CFG_FILE_THREAD_NAME,
                                                      (uint32_t *)&max_thread_name_len, (char *)thread_name_buffer);
        if(SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            PRV_DBG_INFO(("Thread name: %s", thread_name_buffer));
        }
        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        PRV_DBG_INFO(("Config file open failed"));
    }
    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        util_thr_status = SYSTEMUTIL_THR_Init();
        if(SYSTEM_STATUS_IS_OK(util_thr_status))
        {
            util_thr_status = SYSTEMUTIL_THR_CondInit(&g_prv_condition_wait, NULL);
            if(SYSTEM_STATUS_IS_OK(util_thr_status))
            {
                util_thr_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&prv_thread_hdl, PRV_CONFIG_FILE,(const char *)thread_name_buffer);
                if(SYSTEM_STATUS_IS_OK(util_thr_status))
                {
                    PRV_DBG_INFO(( "Thread init done. Thread prio: %d, Thread stacksize: %u", prv_thread_hdl.prio, prv_thread_hdl.stacksize ));
                    SYSTEMUTIL_THR_SetStack(&prv_thread_hdl, prv_thread_hdl.stacksize, &prv_thr_stack);
                    util_thr_status = SYSTEMUTIL_THR_Create( &prv_thread_hdl, (const char *)thread_name_buffer,
                                                             (void*)PRV_Task, NULL, g_prv_sysutil_context );
                    if(SYSTEM_STATUS_IS_OK(util_thr_status))
                    {
                        system_status = SYSTEM_STATUS_OK;
                    }
                    else
                    {
                        PRV_DBG_INFO(("Thread creation failed"));
                    }
                }
                if(!SYSTEM_STATUS_IS_OK(util_thr_status))
                {
                    SYSTEMUTIL_THR_CondDestroy(&g_prv_condition_wait);
                    SYSTEMUTIL_THR_Term();
                    PRV_DBG_INFO(("Thread handle not intialized"));
                }
            }
            else
            {
                SYSTEMUTIL_THR_Term();
            }
        }
    }
    PRV_FN_EXIT(system_status);
    return( system_status );
}

/******************************************************************************
 *  Function Name : PRV_CreateQueue
 *
 *  \brief        : Creates Message Queue
 *
 *  \param[in]    : None
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS PRV_CreateQueue(void)
{
    SYSTEM_STATUS system_status;

    PRV_FN_ENTRY(__FUNCTION__);
    
    system_status = SYSTEMITC_API_Init();
    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        /* Create the event queue for PRV */
        system_status = SYSTEMITC_API_CreateEventQueue(&g_prv_ev_queue);
        if(!SYSTEM_STATUS_IS_OK(system_status))
        {
            SYSTEMITC_API_Term();
        }
    }
    else
    {
        PRV_DBG_INFO(("SYSTEMITC_API_Init failed"));
    }
    PRV_FN_EXIT(system_status);
    return( system_status );
}

/******************************************************************************
 *  Function Name : PRV_MEM_Init
 *
 *  \brief        : Creates memory pool
 *
 *  \param[in]    : None
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS PRV_MEM_Init(void)
{

    SYSTEM_STATUS system_status;
    SYSTEMCONFIG_HANDLE config_file_hdl;
    uint32_t prv_mem_pool_size = 0;

    PRV_FN_ENTRY(__FUNCTION__);

    /*Initialize the memman module*/
    system_status = MEMMAN_API_Init();
    if(SYSTEM_STATUS_IS_OK(system_status))
    {
        /* Get the Memory pool details from PRV config file */
        system_status = SYSTEMCONFIG_OpenFile(PRV_CONFIG_FILE, &config_file_hdl);
        if(SYSTEM_STATUS_IS_OK(system_status))
        {
            system_status = SYSTEMCONFIG_GetIntegerValue( config_file_hdl, PRV_CFG_FILE_SECTION_MEM,
                                                          PRV_CFG_FILE_MEM_POOL_SIZE, &prv_mem_pool_size );
            SYSTEMCONFIG_CloseFile(config_file_hdl);
        }
        if(SYSTEM_STATUS_IS_OK(system_status))
        {
            /* Create a memory pool for PRV internal use */
            system_status = MEMMAN_API_MemoryPoolCreateP(&g_prv_memory_pool, PRV_MEM_POOL_NAME, 0,
                                                          NULL, prv_mem_pool_size, MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0);
        }
        if(!SYSTEM_STATUS_IS_OK(system_status))
        {
            PRV_DBG_INFO(("MEMMAN_API_MemoryPoolCreateP failed"));
            MEMMAN_API_Term();
        }
    }
    else
    {
       PRV_DBG_INFO(("MEMMAN_API_Init failed"));
    }
    PRV_FN_EXIT(system_status);
    return( system_status );
}

/* Decode server params string */
static PRV_STATUS DecodeString(char* src_string, uint8_t **dst_string)
{
    PRV_STATUS prv_status  = PRV_STATUS_NOT_OK;
    uint32_t string_len;

    PRV_FN_ENTRY(__FUNCTION__);
    if(src_string != NULL)
    {
        string_len = strlen(src_string);
        PRV_DBG_INFO(("string_len [%d] \n",string_len));
        if((*dst_string == NULL) || (strlen((char *)*dst_string) != string_len))
        {
            *dst_string = PRV_REALLOC(*dst_string, string_len + 1);
        }
        if(*dst_string != NULL)
        {
            PRV_DBG_INFO(("*dst_string != NULL \n"));
            (*dst_string)[string_len] = 0;
            strncpy((char*)*dst_string, (const char *)src_string, string_len);
            PRV_DBG_INFO(("Decoded String: %s", *dst_string));
            prv_status = PRV_STATUS_OK;
        }
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/* Query root request URI */
void PRV_GetRootRequestURI(char *root_uri)
{
    PRV_FN_ENTRY(__FUNCTION__);

    PRV_LOCK_MUTEX(&g_prv_store_mutex)
    if( root_uri != NULL )
    {
        strncpy(root_uri, g_prv_root_request_uri, MAX_ROOT_REQUEST_URI_LENGTH);
    }
    PRV_UNLOCK_MUTEX(&g_prv_store_mutex);
}

/* Create root request URI */
static PRV_STATUS CreateRootRequestURI(void)
{
    PRV_STATUS prv_status = PRV_STATUS_OK;
    uint32_t root_request_uri_len = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    memset(g_prv_root_request_uri, 0x00, MAX_ROOT_REQUEST_URI_LENGTH);
    if( (g_prv_server_config.server_url != NULL) && (g_prv_server_config.additional_info != NULL) )
    {
        root_request_uri_len = snprintf((char*)g_prv_root_request_uri, MAX_ROOT_REQUEST_URI_LENGTH, "%s/%s", g_prv_server_config.server_url,
                                         g_prv_server_config.additional_info );
        PRV_DBG_INFO(("Server URL and additional info is set"));
    }
    else if((g_prv_server_config.server_url != NULL) && (g_prv_server_config.additional_info == NULL))
    {
    #ifdef ENABLE_ABR_SESSION_MANAGEMENT
        root_request_uri_len = snprintf((char*)g_prv_root_request_uri, MAX_ROOT_REQUEST_URI_LENGTH, "%s/sm", g_prv_server_config.server_url);
    #else
    root_request_uri_len = snprintf((char*)g_prv_root_request_uri, MAX_ROOT_REQUEST_URI_LENGTH, "%s", g_prv_server_config.server_url);
    #endif
        PRV_DBG_INFO(("Server URL is set but additional info is not set"));
    }
    else
    {
        PRV_DBG_INFO(("Server URL is not set"));
    }
    
    if( root_request_uri_len >= MAX_ROOT_REQUEST_URI_LENGTH )
    {
        prv_status = PRV_STATUS_NOT_OK;
        strcpy(g_prv_root_request_uri, "");
    }
    else
    {
        PRV_DBG_INFO(("Root Request URI [%s]", g_prv_root_request_uri));
    }
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

/* Check whether Server params are configured */
bool PRV_IsServerParamsConfigured(void)
{
    bool is_req_server_param_set;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_store_mutex)
    is_req_server_param_set = strlen((char *)g_prv_root_request_uri) ? true:false;
    PRV_UNLOCK_MUTEX(&g_prv_store_mutex);
    PRV_FN_EXIT(is_req_server_param_set);
    PRV_DBG_INFO(("PRV_IsServerParamsConfigured %d",is_req_server_param_set));
    return( is_req_server_param_set );
}

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
/* Store PRV Server Configuration */
PRV_STATUS PRV_StoreServerConfiguration(PRV_CONFIG_INFO *src_config_info)
{
    PRMC_API_CONFIG_PARAMS *config_params = NULL;
    PRV_STATUS prv_status = PRV_STATUS_OK;
    uint32_t count = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_store_mutex)
    config_params = src_config_info->config_params;
    for(; ((count < src_config_info->num_of_configs) && (prv_status == PRV_STATUS_OK)); count++, config_params++)
    {
        switch(config_params->config_type)
        {
           
            case PRMC_API_CONFIG_PARAM_TYPE_NUMBER_OF_RETRY:
                 g_prv_server_config.no_of_retry = config_params->params.no_of_retry;
            break;
            case PRMC_API_CONFIG_PARAM_TYPE_TIME_OUT:
                g_prv_server_config.no_of_retry = config_params->params.time_out;
            break;
            case PRMC_API_CONFIG_PARAM_TYPE_SERVER_URL:
                PRV_DBG_INFO(("Decode Server URL"));
                prv_status = DecodeString(config_params->params.server_url, &g_prv_server_config.server_url);
            break;
            case PRMC_API_CONFIG_PARAM_TYPE_ADD_INFO:
                PRV_DBG_INFO(("Decode Additional Info"));
                prv_status = DecodeString(config_params->params.additional_info, &g_prv_server_config.additional_info);
            break;
            case PRMC_API_CONFIG_PARAM_TYPE_HH_ID:
                PRV_DBG_INFO(("Decode House Hold ID"));
                prv_status = DecodeString(config_params->params.hh_id, &g_prv_server_config.house_hold_id);
            break;
            default:
                PRV_DBG_INFO(("Invalid Configuration Type"));
                prv_status = PRV_STATUS_NOT_OK;
            break;
        }
    }
    if(prv_status == PRV_STATUS_OK)
    {
        prv_status = CreateRootRequestURI();
    }
    PRV_UNLOCK_MUTEX(&g_prv_store_mutex);
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

#else
/* Store PRV Server Configuration */
PRV_STATUS PRV_StoreServerConfiguration(PRV_CONFIG_INFO *src_config_info)
{   
    MDRM_API_CONFIG_PARAMS *config_params = NULL;
    PRV_STATUS prv_status = PRV_STATUS_OK;
    uint32_t count = 0;

    PRV_FN_ENTRY(__FUNCTION__);
    PRV_LOCK_MUTEX(&g_prv_store_mutex)
    config_params = src_config_info->config_params;
    for(; ((count < src_config_info->num_of_configs) && (prv_status == PRV_STATUS_OK)); count++, config_params++)
    {
        switch(config_params->config_type)
        {
            case MDRM_API_CONFIG_PARAM_TYPE_NUMBER_OF_RETRY:
                g_prv_server_config.no_of_retry = config_params->params.no_of_retry;
            break;
            case MDRM_API_CONFIG_PARAM_TYPE_TIME_OUT:
                g_prv_server_config.no_of_retry = config_params->params.time_out;
            break;
            case MDRM_API_CONFIG_PARAM_TYPE_SERVER_URL:
                PRV_DBG_INFO(("Decode Server URL"));
                PRV_DBG_INFO(("config_params->params.server_url [%s]",config_params->params.server_url));
                prv_status = DecodeString(config_params->params.server_url, &g_prv_server_config.server_url);
            break;
            case MDRM_API_CONFIG_PARAM_TYPE_ADD_INFO:
                PRV_DBG_INFO(("Decode Additional Info"));
                prv_status = DecodeString(config_params->params.additional_info, &g_prv_server_config.additional_info);
            break;
            case MDRM_API_CONFIG_PARAM_TYPE_HH_ID:
                PRV_DBG_INFO(("Decode House Hold ID"));
                prv_status = DecodeString(config_params->params.hh_id, &g_prv_server_config.house_hold_id);
            break;
            default:
                PRV_DBG_INFO(("Invalid Configuration Type"));
                prv_status = PRV_STATUS_NOT_OK;
            break;
        }
    }

    if(prv_status == PRV_STATUS_OK)
    {
        prv_status = CreateRootRequestURI();
    }
    PRV_UNLOCK_MUTEX(&g_prv_store_mutex);
    PRV_FN_EXIT(prv_status);
    return( prv_status );
}

#endif
