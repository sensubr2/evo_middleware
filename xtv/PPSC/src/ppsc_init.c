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
*  Task/Module Name  : PPSC
*  File Name         : ppsc_init.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the implementations for intializing PPS client
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/*Includes*/
#include <stdint.h>
#include <stdbool.h>
#include "http_api_async.h"
#include "memman.h"
#include "diag_log.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "ppsc_init.h"
#include "ppsc_api.h"
#include "ppsc_task.h"
#include "ppsc_int.h"
#include "ppsc_http.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


/*Defines*/
#define PPSC_MAX_THREAD_NAME_LEN           (11)
#define PPSC_COMP_NAME                     "PPSC"
#define PPSC_CFG_FILE_SECTION_THREAD       "SYSTEMUTIL_THREAD"
#define PPSC_CFG_FILE_SECTION_MEM          "PPSC_MEM_POOL"
#define PPSC_CFG_FILE_THREAD_NAME          "PPSC_TASK_NAME"
#define PPSC_MEM_POOL_NAME                 "PPSC_MEM"
#define PPSC_CFG_FILE_MEM_POOL_SIZE        "PPSC_MEM_POOL_SIZE"


/*Static defines*/
MEMMAN_API_MemoryPoolHandle *g_ppsc_memory_pool;
SYSTEMITC_API_QUEUE g_ppsc_ev_queue;
SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;
DIAG_LOG_uiSegmentId_t g_ppsc_diag_segId;
static SYSTEMUTIL_THR_Thread_t f_ppsc_thread_hdl;
static PPSC_INIT_LEVEL f_ppsc_init_level = PPSC_INIT_LEVEL_NONE;
extern SYSTEMUTIL_DLIST_List_t g_ppsc_request_list;
extern SYSTEMUTIL_THR_Mutex_t ppsc_store_mutex;
extern SYSTEMUTIL_THR_Mutex_t ppsc_req_mutex;
extern SYSTEMUTIL_DLIST_List_t g_ppsc_http_response_list;

/*******************************************************************************
 *  Function Name : PPSC_MEM_Init
 *  Description   : Initilizes the Memory Manager Interface for PPSC. This also creates
 *                  the memory pool which will be used for all memory requirements for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_MEM_Init()
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE config_file_hdl;
    uint32_t ppsc_mem_pool_size = 0;

    /*Initialize the memman module*/
    status = MEMMAN_API_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Get the Memory pool details from PPSC config file*/
        status = SYSTEMCONFIG_OpenFile(PPSC_CONFIG_FILE,&config_file_hdl);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,PPSC_CFG_FILE_SECTION_MEM,
                                                  PPSC_CFG_FILE_MEM_POOL_SIZE,&ppsc_mem_pool_size);

            SYSTEMCONFIG_CloseFile(config_file_hdl);
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            /*Create a memory pool for PPSC internal use*/
            status = MEMMAN_API_MemoryPoolCreateP(&g_ppsc_memory_pool,PPSC_MEM_POOL_NAME,0,
                                                  NULL,ppsc_mem_pool_size,MEMMAN_API_MEMORY_POOL_NO_CHUNK,0);
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            MEMMAN_API_Term();
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_MEM_Term
 *  Description   : Destroyes the PPSC memory pool
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_MEM_Term()
{
    /*Destroy the memory pool created for PPSC*/
    MEMMAN_API_MemoryPoolDestroyP(g_ppsc_memory_pool);

    /*Term memman instance cretaes for PPSC*/
    MEMMAN_API_Term();
}

/*******************************************************************************
 *  Function Name : PPSC_CreateQueue
 *  Description   : Creates the PPSC Queue
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success Or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_CreateQueue()
{
    SYSTEM_STATUS status;

    status = SYSTEMITC_API_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Create the event queue for PPSC*/
        status = SYSTEMITC_API_CreateEventQueue(&g_ppsc_ev_queue);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            SYSTEMITC_API_Term();
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DestroyQueue
 *  Description   : Destroys the PPSC queue
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_DestroyQueue()
{
    /*Destroy the memory pool created for PPSC*/
    SYSTEMITC_API_DeleteEventQueue(&g_ppsc_ev_queue);

    /*Term memman instance cretaes for PPSC*/
    SYSTEMITC_API_Term();
}


/******************************************************************************
 *  Function Name : PPSC_MEM_POOL_AllocateMemory
 *
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static void *PPSC_MEM_POOL_AllocateMemory(uint32_t size_to_allocate)
{
    void *ppsc_alloc_ptr = NULL;

    if(g_ppsc_memory_pool != NULL)
    {
        ppsc_alloc_ptr = MEMMAN_API_AllocStaticP(g_ppsc_memory_pool,size_to_allocate);
    }
    return ppsc_alloc_ptr;
}


/******************************************************************************
 *  Function Name : PPSC_MEM_POOL_FreeMemory
 *
 *  \brief        : Free memory pool
 *
 *  \param[in]    : ppsc_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPSC_MEM_POOL_FreeMemory(void *ppsc_alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if(g_ppsc_memory_pool != NULL)
    {
        status = MEMMAN_API_FreeStaticP(g_ppsc_memory_pool,ppsc_alloc_ptr);
    }
    return (status);
}

/******************************************************************************
 *  Function Name : PPSC_CtxPrintLog
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int PPSC_CtxPrintLog(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : PPSC_CtxPrintError
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int PPSC_CtxPrintError(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/*******************************************************************************
 *  Function Name : PPSC_CreateSysUtilContext
 *  Description   : Creates the SystemUtil Context for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_CreateSysUtilContext()
{
    SYSTEM_STATUS status;

    /*Create the event queue for PPSC*/
    status = SYSTEMUTIL_CTX_ContextCreate(&g_ppsc_sysutil_context,
                                          PPSC_MEM_POOL_AllocateMemory,
                                          PPSC_MEM_POOL_FreeMemory,
                                          PPSC_CtxPrintLog,
                                          PPSC_CtxPrintError);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DestroySysUtilContext
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_DestroySysUtilContext()
{
    /*Create the event queue for PPSC*/
    SYSTEMUTIL_CTX_ContextDestroy(g_ppsc_sysutil_context);
}

/******************************************************************************
 *  Function Name : PPSC_CreateTask
 *
 *  \brief        : Create PPSC task and run it.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

static SYSTEM_STATUS PPSC_CreateTask()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS cfg_file_status;
    SYSTEM_STATUS util_thr_status;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t max_thread_name_len = PPSC_MAX_THREAD_NAME_LEN;
    uint8_t thread_name_buffer[PPSC_MAX_THREAD_NAME_LEN] = {0};
    uint32_t ppsc_thr_stack = 0;
    SYSTEMUTIL_THR_Thread_t *ppsc_thread_hdl = &f_ppsc_thread_hdl;

    PPSC_FN_ENTRY("PPSC_CreateTask");

    cfg_file_status = SYSTEMCONFIG_OpenFile(PPSC_CONFIG_FILE,&cfg_handle);

    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        cfg_file_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                    PPSC_CFG_FILE_SECTION_THREAD,PPSC_CFG_FILE_THREAD_NAME,
                                    (uint32_t *)&max_thread_name_len,(char *)thread_name_buffer);
        if(SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            PPSC_DBG_INFO(("Thread name: %s",thread_name_buffer));
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        PPSC_DBG_INFO(("Config file open failed"));
    }

    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        util_thr_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(ppsc_thread_hdl,
                                          PPSC_CONFIG_FILE,(const char *)thread_name_buffer);

        if(SYSTEM_STATUS_IS_OK(util_thr_status))
        {
            PPSC_DBG_INFO(("Thread init done. Thread prio: %d, Thread stacksize: %u",
                                                                        ppsc_thread_hdl->prio,ppsc_thread_hdl->stacksize));

            SYSTEMUTIL_THR_SetStack(ppsc_thread_hdl,ppsc_thread_hdl->stacksize,&ppsc_thr_stack);

            util_thr_status = SYSTEMUTIL_THR_Create(ppsc_thread_hdl,
                        (const char *)thread_name_buffer,PPSC_Task,NULL,g_ppsc_sysutil_context);

            if(SYSTEM_STATUS_IS_OK(util_thr_status))
            {
                status = SYSTEM_STATUS_OK;
            }
            else
            {
                PPSC_DBG_INFO(("Thread creation failed"));
            }
        }
        else
        {
            PPSC_DBG_INFO(("Thread handle not intialized"));
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DListInit
 *  Description   : Initializes DLIST for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_DListInit()
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_DLIST_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DListTerm
 *  Description   : Terminates DLIST instance for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_DListTerm()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_ConfigInit
 *  Description   : Initializes Systemconfig for PPSC use
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_ConfigInit()
{
    SYSTEM_STATUS status;

    status = SYSTEMCONFIG_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_StringInit
 *  Description   : Initializes SystemString for PPSC use
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_StringInit()
{
    SYSTEM_STATUS status;

    status = SYSTEMSTRING_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_LocatorInit
 *  Description   : Initializes Systemlocator for PPSC use
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS PPSC_LocatorInit()
{
    SYSTEM_STATUS status;

    status = SYSTEMLOCATOR_Init();

    return status;
}


/*******************************************************************************
 *  Function Name : PPSC_ConfigTerm
 *  Description   : Terminates SystemConfig for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_ConfigTerm()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMCONFIG_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_StringTerm
 *  Description   : Terminates Systemstring for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_StringTerm()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMSTRING_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DiagInit
 *  Description   : Initializes Diag for PPSC.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_DiagInit()
{
    SYSTEM_STATUS status;

    status = DIAG_LOG_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Register PPSC for Diag Log*/
        status = DIAG_LOG_RegisterTraceSegment(PPSC_COMP_NAME,strlen(PPSC_COMP_NAME),NULL,&g_ppsc_diag_segId);
    }
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_DiagTerm
 *  Description   : Terminates Diag for PPSC.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_DiagTerm()
{
    SYSTEM_STATUS status;

    status = DIAG_LOG_UnregisterTraceSegment(g_ppsc_diag_segId);

    status = DIAG_LOG_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_LocatorTerm
 *  Description   : Terminates SystemLocator for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS PPSC_LocatorTerm()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMLOCATOR_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_GetInitLevel
 *  Description   : Returns the PPSC init level
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : PPSC init level
 ******************************************************************************/
PPSC_INIT_LEVEL PPSC_GetInitLevel(void)
{
    return f_ppsc_init_level;
}

/*******************************************************************************
 *  Function Name : PPSC_SetInitLevel
 *  Description   : Set the PPSC init level
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_SetInitLevel(PPSC_INIT_LEVEL init_level)
{
    f_ppsc_init_level = init_level;
}

/*******************************************************************************
 *  Function Name : PPSC_Term
 *  Description   : Terminate PPSC from the specified initialization level
 *
 *  Parameters    : [in] init_level => PPSC initialization level
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_Term(PPSC_INIT_LEVEL init_level)
{
    switch(init_level)
    {
        /*The case for PPSC_INIT_LEVEL_DONE should be always at the top*/
        case PPSC_INIT_LEVEL_DONE:
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_HTTP:
            HTTP_API_ASYNC_Term();
            HTTP_API_Term();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_REQUEST_LIST:
            SYSTEMUTIL_DLIST_Destroy(g_ppsc_request_list);
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_MUTEX:
            SYSTEMUTIL_THR_MutexDestroy(&ppsc_store_mutex);
            SYSTEMUTIL_THR_MutexDestroy(&ppsc_req_mutex);
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_HTTP_LIST:
            SYSTEMUTIL_DLIST_Destroy(g_ppsc_http_response_list);
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_DLIST:
            PPSC_DListTerm();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_CONTEXT:
            PPSC_DestroySysUtilContext();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_QUEUE:
            PPSC_DestroyQueue();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_MEMMAN:
            PPSC_MEM_Term();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_LOCATOR:
            PPSC_LocatorTerm();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_STRING:
            PPSC_StringTerm();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_DIAG:
            PPSC_DiagTerm();
            /*lint -fallthrough */
        case PPSC_INIT_LEVEL_CONFIG:
            PPSC_ConfigTerm();
            /*lint -fallthrough */
        default:
            break;
    }
}

/*******************************************************************************
 *  Function Name : PPSC_Init
 *  Description   : Initializes PPSC by intializing components required for PPSC functionality
 *                  and creates the PPSC Queue and Thread.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_Init()
{
    SYSTEM_STATUS sys_status;
    PPSC_INIT_LEVEL init_level = PPSC_INIT_LEVEL_NONE;

    PPSC_FN_ENTRY("PPSC_Init");
    PPSC_DBG_INFO(("Initializing PPSC"));

    do
    {
        /*First initialize the system config, as the confugration values need to be
          read from config file*/
        sys_status = PPSC_ConfigInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_CONFIG);

        /*Initialize Diag*/
        sys_status = PPSC_DiagInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_DIAG);

        /*Initialize System String*/
        sys_status = PPSC_StringInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_STRING);

        /*Initialize System Locator*/
        sys_status = PPSC_LocatorInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_LOCATOR);

        /*Initialize PPSC memory pool*/
        sys_status = PPSC_MEM_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_MEMMAN);

        /*Cretae the queue used for PPSC Task*/
        sys_status = PPSC_CreateQueue();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_QUEUE);

        /*Create a system util context*/
        sys_status = PPSC_CreateSysUtilContext();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_CONTEXT);

        /*Initialise Dlist*/
        sys_status = PPSC_DListInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_DLIST);

        /* Create the PPSC response list which will be same as max number of requests. */
        sys_status = SYSTEMUTIL_DLIST_Create(&g_ppsc_http_response_list,
                                             g_ppsc_sysutil_context,
                                             PPSC_HTTP_RESPONSE_MAX_NODES);
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_HTTP_LIST);

        /*Initialise the mutexes required*/
        /*PPSC Store mutex*/
        sys_status = SYSTEMUTIL_THR_MutexInit(&ppsc_store_mutex,NULL,NULL);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            /*PPSC Request State mutex*/
            sys_status = SYSTEMUTIL_THR_MutexInit(&ppsc_req_mutex,NULL,NULL);
            if(!SYSTEM_STATUS_IS_OK(sys_status))
            {
                SYSTEMUTIL_THR_MutexDestroy(&ppsc_store_mutex);
            }
        }
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_MUTEX);

        /*Create the PPSC request list. This is required irrespective of which client is enabled*/
        sys_status = SYSTEMUTIL_DLIST_Create(&g_ppsc_request_list,
                                             g_ppsc_sysutil_context,
                                             PPSC_REQUEST_MAX_NODES);
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(sys_status,init_level,PPSC_INIT_LEVEL_REQUEST_LIST);

        PPSC_RequestMutexLock();
        /*Create PPSC Task*/
        sys_status = PPSC_CreateTask();
        if(sys_status == SYSTEM_STATUS_OK)
        {
            PPSC_SetInitLevel(init_level);
        }
        PPSC_RequestMutexUnlock();
    }while(false);

    if(init_level != PPSC_INIT_LEVEL_REQUEST_LIST)
    {
        /*If status is not OK, something has gone wrong in intialization.
          Terminating the components which were successfully initialized*/
        PPSC_Term(init_level);
    }
    PPSC_DBG_INFO(("Init level: %d",init_level));
}

/*******************************************************************************
 *  Function Name : PPSC_Terminate
 *  Description   : Terminate all the resources configured for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_Terminate()
{
    FreeHeaderList();

    PPSC_Term(PPSC_INIT_LEVEL_DONE);
}
