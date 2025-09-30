/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : pkr_task.c
*  Author              : Anoop Samar
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

/* cmcf includes */
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

/* API includes */
#include "dp_api.h"
#include "db_log.h"

/* Internal Includes */
#include "pkr_init.h"
#include "dp_event.h"
#include "pkr_task.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "apisvm.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"

/* Internal Includes */
#ifdef ENABLE_FEATURE_VOD_PHASE3
#include "sqlite3.h"
#include "dp_vod_db.h"
#endif

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define DP_TASK_STACK_SIZE             (8192U)
#define DP_TASK_PRIORITY               (199U)
#define DP_MAX_PAYLOAD_SIZE            (255)

#define DP_MAX_EVENT_BASE_HANDLERS     (4U) /* For DP, XTV Agent, NPVR Agent and MRDVR Agent */

#define DP_MEMPOOL_NAME   "DP_POOL"

#ifdef DP_MEM_POOL_SIZE
#define DP_MEMPOOL_SIZE   (DP_MEM_POOL_SIZE * 1024U)
#else
#define DP_MEMPOOL_SIZE   (4 * 1024U)
#endif /* DP_MEM_POOL_SIZE */


/* Event Base Handler structure */
typedef struct _DP_EVENT_BASE_HANDLER_INFO
{
    uint32_t                    event_base;
    DP_EVENT_BASE_HANDLER      handler;
} DP_EVENT_BASE_HANDLER_INFO;

/* ******** Global Variable Declarations **************/

SYSTEMUTIL_CTX_Context   g_dp_sysutil_context; //need to check "exten"
#ifdef ENABLE_FEATURE_VOD_PHASE3
    SYSTEMUTIL_THR_Mutex_t g_dp_sync_sem;
#endif

static SYSTEMITC_API_QUEUE      f_dp_ev_queue;
static SYSTEMUTIL_THR_Thread_t  f_dp_task_handle = SYSTEMUTIL_THR_INITIALIZER;

/* Mem man pool mangament variables */
static unsigned char  f_dp_stack_mem[DP_TASK_STACK_SIZE];
static MEMMAN_API_MemoryPoolHandle *f_dp_mempool_handle = NULL;

/* ******** Function Declarations **************/
static void* DP_Task(void *pdata);
static void *DP_PKR_Malloc(uint32_t size);
static void DP_PKR_Free(void *ptr);
static SYSTEM_STATUS DP_EventBaseHandler(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length);
static SYSTEM_STATUS DP_SysUtilCtx_Free(void *ptr);
static int DP_PrintMsg(char *msg);
static int DP_PrintError(char *msg);
DP_EVENT_BASE_HANDLER_INFO dp_ev_base_handler [DP_MAX_EVENT_BASE_HANDLERS] =
                            {
                                { DP_SEARCH_EVENT_BASE,               DP_EventBaseHandler }, /* Register DP base handler by default */
                            };

/******************************************************************************
*  Function Name : DP_TaskInit
******************************************************************************/
SYSTEM_STATUS DP_TaskInit(void)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;

    sys_status = MEMMAN_API_Init();

    if (MEMMAN_API_STATUS_OK == sys_status)
    {
        sys_status = MEMMAN_API_MemoryPoolCreateP(&f_dp_mempool_handle,
                                                  (char *)DP_MEMPOOL_NAME,
                                                  0U,
                                                  NULL,
                                                  DP_MEMPOOL_SIZE,
                                                  MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                  0U);

        if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
        }
        else
        {
        }
    }

    sys_status  = SYSTEMUTIL_CTX_ContextCreate(&g_dp_sysutil_context,
                                                   DP_PKR_Malloc,
                                                   DP_SysUtilCtx_Free,
                                                   DP_PrintMsg,
                                                   DP_PrintError);

    /* Create DP Queue */
    sys_status = DP_CreateQueue();

    /* Start DP Task */
    sys_status = DP_CreateTask();

    /* Create DP Mutex */
#ifdef ENABLE_FEATURE_VOD_PHASE3
    sys_status = SYSTEMUTIL_THR_MutexInit(&g_dp_sync_sem, NULL, NULL);
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
    return (SYSTEMUTIL_STATUS_OK);
}


/******************************************************************************
*  Function Name : DP_CreateQueue
******************************************************************************/
SYSTEM_STATUS DP_CreateQueue(void)
{
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    sys_status = SYSTEMITC_API_Init();

    if (SYSTEMITC_OK != sys_status )
    {
        //DP_LOG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_CreateEventQueue(&f_dp_ev_queue)))
    {
        //DP_LOG_ERROR(("Queue creation Failed with sys_status = 0x%x", sys_status));
    }
    else
    {
        //int_status = OK;
    }

    return DP_API_STATUS_OK;
}

/******************************************************************************
*  Function Name : DP_DestroyQueue
******************************************************************************/
SYSTEM_STATUS DP_DestroyQueue(void)
{
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    /*DP_DECLARE_FUNCTION(("DP_DestroyQueue"));
    DP_LOG_FN_ENTRY();*/

    sys_status = SYSTEMITC_API_DeleteEventQueue(&f_dp_ev_queue);

    if (SYSTEMITC_OK != sys_status )
    {
        //DP_LOG_ERROR(("Failed to delete Queue satus = 0x%x", sys_status));
    }
    else if (SYSTEMITC_OK != (sys_status = SYSTEMITC_API_Term()))
    {
        //DP_LOG_ERROR(("SYSTEMITC_API_Term Failed sys_status = 0xs%x", sys_status));
    }
    else
    {
        //int_status = DP_API_STATUS_OK;
    }

    return DP_API_STATUS_OK;
}

/******************************************************************************
*  Function Name : DP_CreateTask
******************************************************************************/
SYSTEM_STATUS DP_CreateTask(void)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    /*  Set task priority */
    sys_status = SYSTEMUTIL_THR_SetPriority(&f_dp_task_handle, DP_TASK_PRIORITY);

    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        //DP_LOG_ERROR(("Failed to Set Task priority sys_status 0x%x", sys_status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_SetStack(&f_dp_task_handle,
                                                                           DP_TASK_STACK_SIZE,
                                                                           (void *)f_dp_stack_mem)))
    {
        //DP_LOG_ERROR(("Failed to Set stack sys_status 0x%x", sys_status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_THR_Create(&f_dp_task_handle,
                                                                         "DP_TASK",
                                                                         DP_Task,
                                                                         NULL,
                                                                         g_dp_sysutil_context)))
    {
        //DP_LOG_ERROR(("Failed to create task sys_status 0x%x", sys_status));
    }
    else
    {
        //int_status = DP_API_STATUS_OK;
    }

    return DP_API_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : DP_DestroyTask
*
******************************************************************************/
SYSTEM_STATUS DP_DestroyTask(void)
{
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
    DB_DECLARE_FUNCTION(("DP_DestroyTask"));
    DB_LOG_FN_ENTRY();

    sys_status  = SYSTEMUTIL_CTX_ContextDestroy(g_dp_sysutil_context);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        DB_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy sys_status:%d", sys_status));
    }
    DB_LOG_FN_EXIT(DP_API_STATUS_OK);

    return DP_API_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : DP_PostEventToDPTask
*
******************************************************************************/
SYSTEM_STATUS DP_PostEventToDPTask(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length)
{
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;

    DB_DECLARE_FUNCTION(("DP_PostEventToDPTask"));
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("event 0x%X, payload_length %d, payload 0x%p",
        event, payload_length, payload));

#ifdef ENABLE_LP64_SUPPORT
    sys_status = SYSTEMITC_API_PostEvent(&f_dp_ev_queue,
                        (uintptr_t)event, payload, (size_t)payload_length);
#else
    sys_status = SYSTEMITC_API_PostEvent(&f_dp_ev_queue,
                        event, payload, payload_length);
#endif

    if (SYSTEMITC_OK == sys_status)
    {
        //int_status = DP_API_STATUS_OK;
    }
    else
    {
        DB_LOG_ERROR(("Posting event Failed with sys_status:%d", sys_status));
    }
    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : DP_Task
*
******************************************************************************/
static void* DP_Task(void *pdata)
{
    SYSTEM_STATUS sys_status = SYSTEMITC_NOT_OK;
    uint8_t event_payload[DP_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT
    size_t payload_size;
    uintptr_t event = 0U;
#else
    uint32_t payload_size;
    uint32_t event = 0U;
#endif /*ENABLE_LP64_SUPPORT*/
    uint32_t event_base = 0U;
    uint8_t task_flag = 1U;
    uint8_t indx = 0;

    /* To Remove warnings */
    (void) pdata;

    DB_DECLARE_FUNCTION(("DP_Task"));
    DB_LOG_FN_ENTRY();

    while (task_flag)
    {
        sys_status = SYSTEMITC_API_PendEvent(&f_dp_ev_queue,
                                             SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != sys_status)
        {
            //DP_LOG_ERROR(("Pending on Event Failed. sys_status = 0x%X", sys_status ));

            (void)sleep(2U);
            continue;
        }

        payload_size = DP_MAX_PAYLOAD_SIZE;

        sys_status = SYSTEMITC_API_ReadEvent(&f_dp_ev_queue,
                                             &event,
                                             &event_payload,
                                             &payload_size);
        DB_LOG_INFO3(("sys_status[0X%08x] event[0X%08x] payload_size[%d]",
            sys_status, event, payload_size));

        if (SYSTEMITC_OK == sys_status)
        {
            /* Get the event base value */
            event_base = event & 0xFFFFF000;

            for(indx = 0; indx < DP_MAX_EVENT_BASE_HANDLERS; indx++)
            {
                if (dp_ev_base_handler[indx].event_base == event_base)
                {
                    if (dp_ev_base_handler[indx].handler != NULL)
                    {
                        dp_ev_base_handler[indx].handler(event, event_payload,
                                                          payload_size);
                    }
                    else
                    {
                        DB_LOG_ERROR(("No base Handlers are registered 0x%X", event));
                    }
                    break;
                }
            }
        }
        else
        {
            DB_LOG_INFO3(("Failed to read event sys_status: 0x%X", sys_status));
        }
    }
    return (void*)NULL;
}

/******************************************************************************
*
*  Function Name : DP_EventBaseHandler
*
******************************************************************************/
static SYSTEM_STATUS DP_EventBaseHandler(
                            uint32_t     event,
                            const void*  payload,
                            uint32_t     payload_length)
{
    DP_PKR_PAYLOAD *pl = (DP_PKR_PAYLOAD *)payload;

    DB_DECLARE_FUNCTION(("DP_EventBaseHandler"));
    DB_LOG_FN_ENTRY();

    DB_LOG_INFO3(("event[0x%08x]", event));

    switch (event)
    {
#ifdef ENABLE_FEATURE_VOD_PHASE3
        case DP_EVENT_SEARCH_START:
        case DP_EVENT_SEARCH_STOP:
        case DP_EVENT_SEARCH_RETRIEVE:
        case DP_EVENT_SEARCH_DISPOSE:
        case DP_EVENT_MULTI_SEARCH_START:
        case DP_EVENT_MULTI_SEARCH_STOP:
        case DP_EVENT_MULTI_SEARCH_DISPOSE:
#ifndef ENABLE_EMD_SUPPORT			
            DP_EventHandler(event, (void *)payload, payload_length);
#endif
        break;

        case DP_EVENT_VOD_DB_UPDATE:
        case DP_EVENT_RCMD_DB_UPDATE:            
            DPVODDB_EventHandler(event, (void *)payload);
        break;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
        case DP_EVENT_MDM_START:
            if (pl->caller_handler)
                pl->caller_handler(event, (void *)payload, payload_length);
        break;
        case DP_EVENT_MDM_DESTROY:
            if (pl->caller_handler)
                pl->caller_handler(event, (void *)payload, payload_length);
        break;

        default:
            break;
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS DP_SysUtilCtx_Free(void *ptr)
{
    DP_PKR_Free(ptr);
    return(DP_API_STATUS_OK);
}

static void DP_PKR_Free(void *ptr)
{
    SYSTEM_STATUS sys_status;
    DB_DECLARE_FUNCTION(("DP_PKR_Free"));
    DB_LOG_FN_ENTRY();

#ifndef VALG_MEM_TEST
    sys_status = MEMMAN_API_FreeStaticP(f_dp_mempool_handle, ptr);
#else
    free(ptr);
    sys_status = MEMMAN_API_STATUS_OK;
#endif
    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        DB_LOG_ERROR(("MEMMAN_API_FreeStaticP sys_status:%d", sys_status));
    }
    DB_LOG_FN_EXIT(sys_status);

}

static void *DP_PKR_Malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

#ifndef VALG_MEM_TEST
    ptr = MEMMAN_API_AllocStaticP(f_dp_mempool_handle, size);
#else
    ptr = malloc(size);
#endif

    if (!ptr)
    {
    }
    else
    {
        memset(ptr, 0x0U, size);
    }
    return (void *)ptr;
}

static int DP_PrintMsg(char *msg)
{
    printf("%s", msg);
    return 0;
}

static int DP_PrintError(char *msg)
{
    printf("%s", msg);
    return 0;
}
