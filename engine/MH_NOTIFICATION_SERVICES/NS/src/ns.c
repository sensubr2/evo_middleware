/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  NS.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/
#include "type.h"

#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"

#include "tms_msg_target_ids.h"
#include "rnc_msg.h"
#include "ns.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#if defined(ENABLE_ANDROID_SUPPORT) && !defined(ENABLE_MULTI_PROCESS_FRAMEWORK)
#include "clienteventlistener.h"
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/

#define NS_CONTEXT_THREAD_NAME      "NS"
#define NS_CFG_FILE_NAME            "ns.cfg"

/* Default memory pool/thread configuration if cfg missing */
#define NS_DEFAULT_MEM_POOL_SIZE    102400
#define NS_DEFAULT_MEM_POOL_FLAGS   0
#define NS_DEFAULT_MEM_POOL_NAME    "NS"

#define NS_CONTEXT_PRIORITY         120
#define NS_CONTEXT_STACK_SIZE       (2*1024)
#define NS_MAX_CLIENTS              (128)


/**Enable following macro
 * ENABLE_NS_LOGS_WITHOUT_DIAG to enable debugs in NS with printf
 */
#ifdef ENABLE_NS_LOGS_WITHOUT_DIAG
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_FN_EXIT
#undef DIAG_LOG_INFO
#undef DIAG_LOG_MIL
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif

#define NS_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define NS_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_ns_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define NS_DBG_INFO(x)      do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define NS_DBG_WARN(x)      do {DIAG_LOG_WARN(f_ns_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define NS_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_ns_logging_id,x);} while (0)    /**<  Macro for error logging */
#define NS_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_ns_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define NS_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_ns_logging_id) /**< Macro for function entry logging */
#define NS_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_ns_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define NS_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_ns_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define NS_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */

/*****************************************************************************
 Structure and Unions
 ****************************************************************************/
typedef struct
{
    SYSTEMITC_API_QUEUE         msgq_hndl;
    SYSTEMUTIL_THR_Thread_t     thread;
    MEMMAN_API_MemoryPoolHandle *f_ns_memoryPool;
    SYSTEMUTIL_CTX_Context      f_ns_context;
}NS_CONTEXT;

typedef struct
{
    RNC_MSG_H           rnc_msg_handle;
    TMS_MSG_TARGET_ID   target;
    uint32_t            prv_data;
}NS_RNC_MESSAGE;

typedef enum
{
    NS_EVENT_RNC_MESSAGE,
    NS_EVENT_RNC_EXIT,
}NS_EVENT_ENUM;

typedef struct
{
    NS_MSG_EVENT_LISTENER_CB    cb;
    TMS_MSG_TARGET_ID           function_id;
    uint32_t                    prv_data;
    RNC_MSG_EVENT_LISTENER_H    listener_h;
}NS_PRIVDATA;

/*****************************************************************************
 Global static variables
 ****************************************************************************/
uint8_t  f_ns_logging_id;

static ULONG    f_ns_stackBaseAddr;
static NS_CONTEXT f_ns_hndl;
static bool f_ns_is_init = false;
static NS_PRIVDATA f_ns_client_list[NS_MAX_CLIENTS]= {0};

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static void *NSThread(void *pdata);
static void HandleRNCMessage(NS_RNC_MESSAGE *msg);
static void RNCListener( TMS_MSG_TARGET_ID function_id, RNC_MSG_H msg_h,
                RNC_MSG_EVENT_TYPE event_type, RNC_MSG_EVENT_PAYLOAD *event_payload,
                uint32_t prv_data );

static NS_STATUS CreateMemoryPoolAndContext(void);

static void* SystemUtilAllocStaticP(uint32_t size);
static SYSTEM_STATUS SystemUtilFreeStaticP(void *ptr);
static NS_PRIVDATA * GetFreeNSClient(void);

/*****************************************************************************
 Function Defintion
 ****************************************************************************/
NS_STATUS NS_Init(void)
{
    SYSTEM_STATUS status;
    NS_STATUS     retStatus = NS_STATUS_OK;
    uint32_t      ns_logging_id = NS_COMP_ID;

    NS_DBG_FN_ENTRY("NS_Init");

    /* Checking already initialized */
    if(false == f_ns_is_init)
    {
        /* Initalize */
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            NS_DBG_ERROR(("DIAG_LOG_Init Failed"));
            retStatus = NS_STATUS_FAILURE;
        }
        else
        {
            status = DIAG_LOG_RegisterTraceSegment( (const char*)"NotificationService",
                                        0U, NULL, &ns_logging_id );
            if(DIAG_LOG_STATUS_SUCCESS != status)
            {
                NS_DBG_ERROR(("DIAG_LOG_RegisterTraceSegment Failed"));
                retStatus = NS_STATUS_FAILURE;
            }
            else
            {
                f_ns_logging_id = (uint8_t)ns_logging_id;
                (void)DIAG_LOG_FormatTraceSegment(f_ns_logging_id, "", "",
                    "%p %t %f@%l");
            }
        }
        if (retStatus != NS_STATUS_FAILURE )
        {
            if (!SYSTEM_STATUS_IS_OK(status = SYSTEMTIME_Init()))
            {
                DIAG_LOG_ERROR(ns_logging_id,
                               ("SYSTEMTIME_Init() failed with status: 0x%08X", status));
                retStatus = NS_STATUS_FAILURE;
            }
        }
        if(retStatus != NS_STATUS_FAILURE )
        {
            /* Create a memory pool for NS memory pool and context */
            retStatus = CreateMemoryPoolAndContext( );
            if(retStatus != NS_STATUS_OK )
            {
                NS_DBG_ERROR(("CreateMemoryPoolAndContext: Failed retvalue[%d]",
                            retStatus));
                retStatus = NS_STATUS_FAILURE;
            }
            else
            {
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
                /* Register NS interface with MWS(middleware server) */
                status = NS_IPCInit();
                if(status != NS_STATUS_OK)
                {
                    NS_DBG_ERROR(("NS_IPCInit: Failed retvalue[%d]", status));
                    retStatus = NS_STATUS_FAILURE;
                }
                else
#endif /* ENABLE_MULTI_PROCESS_FRAMEWORK */
                {
                    /* Initalize RNC component from Notification Service */
                    status = RNC_Init();
                    if(status != RNC_MSG_STATUS_OK)
                    {
                        NS_DBG_ERROR(("RNC_Init: Failed retvalue[%d]", status));
                        retStatus = NS_STATUS_FAILURE;
                    }
                    else
                    {
                        status = RNC_MSG_Init();
                        if(status != RNC_MSG_STATUS_OK)
                        {
                            NS_DBG_ERROR(("RNC_MSG_Init: Failed retvalue[%d]",
                                    status));
                            retStatus = NS_STATUS_FAILURE;
                        }
                        else
                        {
                            f_ns_is_init = true;
#if defined(ENABLE_ANDROID_SUPPORT) && !defined(ENABLE_MULTI_PROCESS_FRAMEWORK)
                            RegisterForNSNotifications();
#endif
                        }
                    }
                }
            }
        }
    }

    NS_DBG_FN_EXIT(retStatus);
    return retStatus;
}

NS_STATUS APINSRegsiterEventListener ( TMS_MSG_TARGET_ID function_id,
            NS_MSG_EVENT_LISTENER_CB cb, uint32_t prv_data,
            NS_MSG_EVENT_LISTENER_H *listener_h )
{
    NS_STATUS       retStatus = NS_STATUS_OK;
    NS_PRIVDATA     *pPrivdata;
    RNC_MSG_STAT    rncstatus;

    NS_DBG_FN_ENTRY("APINSRegsiterEventListener");

    /* Validate the input paramenter...Listner handle should be valid pointer */
    if( listener_h != NULL && cb != NULL )
    {
        /* Form the local private data, which contains the client CB and priv data values */
        pPrivdata = GetFreeNSClient();
        if(pPrivdata)
        {
            pPrivdata->cb       = cb;
            pPrivdata->prv_data = prv_data;
            pPrivdata->function_id= function_id;

            /* For fixing Warning Type - [-Wpointer-to-int-cast] */
            #ifdef  ENABLE_LP64_SUPPORT
            rncstatus = RNC_MSG_RegisterEventListener( function_id, RNCListener,
                                    (uintptr_t)pPrivdata, &(pPrivdata->listener_h) );
            #else
            rncstatus = RNC_MSG_RegisterEventListener( function_id, RNCListener,
                                    (uint32_t)pPrivdata, &(pPrivdata->listener_h) );
            #endif /* ENABLE_LP64_SUPPORT */

            if( rncstatus != RNC_MSG_STATUS_OK )
            {
                memset_s((void *)pPrivdata,sizeof(NS_PRIVDATA),0,sizeof(NS_PRIVDATA));

                NS_DBG_ERROR(("RNC_MSG_RegisterEventListener: Failed retvalue[%d]",
                        rncstatus));
                retStatus = NS_STATUS_FAILURE;
            }
            else
            {
                *listener_h = (NS_MSG_EVENT_LISTENER_H)pPrivdata;
                NS_DBG_INFO(("RNC_MSG_RegisterEventListener: SUCCESS Function ID[%d] \
                        Handle[%d]", function_id, pPrivdata->listener_h ));
            }
        }
        else
        {
            NS_DBG_ERROR(("APIMalloc: Failed to allocate private data"));
            retStatus = NS_STATUS_FAILURE;
        }
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener: Failed Invalid params"));
        retStatus = NS_STATUS_INVALID_INPUT;
    }

    NS_DBG_FN_EXIT(retStatus);

    return retStatus;
}

NS_STATUS APINSUnRegsiterEventListener(NS_MSG_EVENT_LISTENER_H listener_h)
{
    NS_STATUS       retStatus = NS_STATUS_OK;
    RNC_MSG_STAT    rncstatus;
    NS_PRIVDATA     *pPrivdata = (NS_PRIVDATA *)listener_h;

    NS_DBG_FN_ENTRY("APINSUnRegsiterEventListener");

    if(pPrivdata)
    {
        rncstatus = RNC_MSG_UnregisterEventListener (pPrivdata->listener_h);
        if( rncstatus != RNC_MSG_STATUS_OK )
        {
            NS_DBG_ERROR(("APINSUnRegsiterEventListener: Failed retvalue[%d]",
                    rncstatus));
            retStatus = NS_STATUS_FAILURE;
        }
        memset_s((void *)pPrivdata,sizeof(NS_PRIVDATA),0,sizeof(NS_PRIVDATA));
    }
    else
    {
        NS_DBG_ERROR(("APINSUnRegsiterEventListener: Failed Invalid input param"));
        retStatus = NS_STATUS_INVALID_HANDLE;
    }

    NS_DBG_FN_EXIT(retStatus);
    return retStatus;
}

static void *NSThread(void *pdata)
{
    bool isActive = true;
    SYSTEM_STATUS status = SYSTEMITC_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t pl_size;
#else
    uint32_t event;
    uint32_t pl_size;
#endif /*ENABLE_LP64_SUPPORT*/
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    NS_RNC_MESSAGE *msg;
    uint32_t ret_val = 0;

    NS_DBG_FN_ENTRY("NSThread");

    while(isActive)
    {
        NS_DBG_INFO(("NSThread: Waiting for message"));

        status = SYSTEMITC_API_PendEvent(&f_ns_hndl.msgq_hndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            NS_DBG_ERROR(("SYSTEMITC_API_PendEvent return error : %d ", status));
            continue;
        }

        NS_DBG_INFO(("NSThread: Got message"));

        pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&f_ns_hndl.msgq_hndl, &event,
            (uint8_t *)pl, &pl_size);
        if (status != SYSTEMITC_OK)
        {
            NS_DBG_ERROR(("NSThread: ReadEvent Failed, Error : %d", status));
            continue;
        }

        switch (event)
        {
            case NS_EVENT_RNC_MESSAGE:
                msg = (NS_RNC_MESSAGE *)pl;
                HandleRNCMessage(msg);
            break;

            case NS_EVENT_RNC_EXIT:
                NS_DBG_INFO(("NSThread: Exit event"));
                isActive = false;
            break;

            default:
                NS_DBG_ERROR(("NSThread: Unknown event"));
            break;
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    NS_DBG_FN_EXIT(0);
     #ifdef  ENABLE_LP64_SUPPORT
        return status;
     #else
        return;
	#endif
	/* ENABLE_LP64_SUPPORT */
}

static void HandleRNCMessage(NS_RNC_MESSAGE *msg)
{
    int         out_size;
    int         payload_size = 0;
    uint32_t    index = 0;
    NS_PRIVDATA *pPrivdata;
    NS_EVENT_NOTIFY_PAYLOAD     event_msg = { 0 };
    uint32_t buffer_size_64bit = 0;

    NS_DBG_FN_ENTRY("HandleRNCMessage");

    if ((RNC_MSG_GetBodySize( msg->rnc_msg_handle, &buffer_size_64bit)
            == RNC_MSG_STATUS_OK ))
    {
        event_msg.buffer_size = (uint16_t)buffer_size_64bit;
        if (event_msg.buffer_size > NS_MAX_PAYLOAD_SIZE)
        {
            NS_DBG_ERROR(("HandleRNCMessage: Message Buffer Size %d is more...Max Size should be %d",
                event_msg.buffer_size, NS_MAX_PAYLOAD_SIZE ));
        }
        else
        {
            event_msg.function_id = msg->target;
            payload_size += sizeof(event_msg.function_id);

            out_size = (int)event_msg.buffer_size;
            payload_size += sizeof(event_msg.buffer_size);

            event_msg.buffer[0] = 0U;
            if( (RNC_MSG_CopyBodyToBuf(msg->rnc_msg_handle, &out_size,
                        event_msg.buffer)) == RNC_MSG_STATUS_OK )
            {
                event_msg.buffer[out_size] = 0U;
                payload_size += (out_size+1);
            }
            pPrivdata = (NS_PRIVDATA *)msg->prv_data;
            if(pPrivdata)
            {
                for(index =0; index < NS_MAX_CLIENTS; index++)
                {
                    if((f_ns_client_list[index].function_id == pPrivdata->function_id) &&
                        (f_ns_client_list[index].cb != NULL))
                    {
                        f_ns_client_list[index].cb(&event_msg, payload_size,
                                                        f_ns_client_list[index].prv_data );
                    }
                }
            }
        }

        if (RNC_MSG_FreeHandle(msg->rnc_msg_handle) != RNC_MSG_STATUS_OK)
        {
            NS_DBG_ERROR(("Failed to free the RNC message handle"));
        }
    }

    NS_DBG_FN_EXIT(0);
    return;
}

static void RNCListener( TMS_MSG_TARGET_ID function_id, RNC_MSG_H msg_h,
                RNC_MSG_EVENT_TYPE event_type, RNC_MSG_EVENT_PAYLOAD *event_payload,
                uint32_t prv_data )
{
    NS_RNC_MESSAGE message;
    NS_DBG_FN_ENTRY("RNCListener");

    SYSTEM_STATUS   status;

    event_payload = event_payload;

    if (event_type == E_RNC_MSG_EVENT_TYPE_NEW_MSG)
    {
        NS_DBG_INFO(("Message handle 0x%x", msg_h));
        message.target          = function_id;
        message.rnc_msg_handle  = msg_h;
        message.prv_data        = prv_data;

        status = SYSTEMITC_API_PostEvent( &f_ns_hndl.msgq_hndl, NS_EVENT_RNC_MESSAGE,
                                    &message,sizeof(NS_RNC_MESSAGE));

        if (status != SYSTEMITC_OK)
        {
            NS_DBG_ERROR(("SYSTEMITC_API_PostEvent return Error : %d", status));
        }
    }
    else
    {
        NS_DBG_ERROR(("Ignoring RNC message type %d", event_type));
    }

    NS_DBG_FN_EXIT(0);

    return;
}

static NS_STATUS CreateMemoryPoolAndContext(void)
{
    NS_STATUS       retStatus = NS_STATUS_OK;
    SYSTEM_STATUS   sys_status;

    uint32_t    pool_size;
    uint32_t    pool_flags;
    uint32_t    pool_name_len = 64;
    char        pool_name[64];

    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    NS_DBG_FN_ENTRY("CreateMemoryPoolAndContext");

    sys_status = MEMMAN_API_Init();

    if( sys_status == MEMMAN_API_STATUS_OK )
    {
        /* Get the mem configuration values from NS.cfg */
        sys_status = SYSTEMCONFIG_OpenFile( NS_CFG_FILE_NAME, &cfg_file_handle );

        if(sys_status == SYSTEMCONFIG_STATUS_OK )
        {
            pool_size = 0;
            sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                    "NS_MEMMAN_SECTION", "NS_MEM_POOL_SIZE", &pool_size );

            /* if not in configuration, load default value */
            if(sys_status != SYSTEMCONFIG_STATUS_OK )
            {
                NS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
                        NS_MEM_POOL_SIZE : Errno %d ", sys_status));
                NS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed.....\
                        So set Default value"));
                pool_size = NS_DEFAULT_MEM_POOL_SIZE;
            }

            pool_flags = 0;
            sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                    "NS_MEMMAN_SECTION", "NS_MEM_POOL_FLAGS", &pool_flags );

            /* if not in configuration, load default value */
            if(sys_status != SYSTEMCONFIG_STATUS_OK )
            {
                NS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed to get \
                    NS_MEM_POOL_FLAGS : Errno %d ", sys_status));
                NS_DBG_ERROR(("SYSTEMCONFIG_GetIntegerValue() Failed..... \
                    So set Default value"));
                pool_flags = NS_DEFAULT_MEM_POOL_FLAGS;
            }

            sys_status = SYSTEMCONFIG_GetStringValue( cfg_file_handle,
                    "NS_MEMMAN_SECTION", "NS_MEM_POOL_NAME", &pool_name_len, pool_name );

            if(sys_status != SYSTEMCONFIG_STATUS_OK )
            {
                NS_DBG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed to get \
                    NS_MEM_POOL_NAME : Errno %d ", sys_status));
                NS_DBG_ERROR(("SYSTEMCONFIG_GetStringValue() Failed..... \
                    So set Default value"));
                sprintf(pool_name,"%s", NS_DEFAULT_MEM_POOL_NAME );
            }

            (void)SYSTEMCONFIG_CloseFile( cfg_file_handle );

        }
        else
        {
            pool_size = NS_DEFAULT_MEM_POOL_SIZE;
            pool_flags = NS_DEFAULT_MEM_POOL_FLAGS;
            sprintf(pool_name,"%s", NS_DEFAULT_MEM_POOL_NAME );
            NS_DBG_ERROR(("SYSTEMCONFIG_OpenFile() Failed to open NS.cfg: \
                Errno %d ", sys_status));
        }

        NS_DBG_INFO(("NS_MEM_POOL_SIZE : %d ", pool_size));
        NS_DBG_INFO(("NS_MEM_POOL_FLAGS : %d ", pool_flags));
        NS_DBG_INFO(("NS_MEM_POOL_NAME : %s ", pool_name));

        /* Configuration are read from cfg, now create the context */
        if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolCreateP(&f_ns_hndl.f_ns_memoryPool,
                                 pool_name, pool_flags, NULL, pool_size,
                                 (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK, 0U)))
        {
            NS_DBG_ERROR(("Error in MEMMAN_API_MemoryPoolCreateP()"));
            retStatus = NS_STATUS_FAILURE;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_ns_hndl.f_ns_context,
                        SystemUtilAllocStaticP, SystemUtilFreeStaticP, NULL, NULL))
        {
            NS_DBG_ERROR(("Error in SYSTEMUTIL_CTX_ContextCreate"));
            retStatus = NS_STATUS_FAILURE;
        }
        else
        {
          sys_status = SYSTEMITC_API_Init();
          if( sys_status != SYSTEMITC_OK )
          {
                NS_DBG_ERROR(("SYSTEMITC_API_Init: Failed retvalue[%d]",
                        sys_status));
                retStatus = NS_STATUS_FAILURE;
          }
          else
          {
            /* Create message queue and thread context */
            sys_status = SYSTEMITC_API_CreateEventQueue(&f_ns_hndl.msgq_hndl);
            if( sys_status != SYSTEMITC_OK )
            {
                NS_DBG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed retvalue[%d]",
                        sys_status));
                retStatus = NS_STATUS_FAILURE;
            }
            else
            {
                sys_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile( &f_ns_hndl.thread,
                            NS_CFG_FILE_NAME, NS_CONTEXT_THREAD_NAME );

                if (SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    NS_DBG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile: \
                                        Failed retvalue[%d]", sys_status));

                    /* set default value */
                    f_ns_hndl.thread.stacksize = NS_CONTEXT_STACK_SIZE;
                    f_ns_hndl.thread.prio      = NS_CONTEXT_PRIORITY;
                }

                NS_DBG_INFO(("SYSTEMUTIL_THR_SetStack: stacksize[%d]",
                    f_ns_hndl.thread.stacksize));

                sys_status = SYSTEMUTIL_THR_Create(&f_ns_hndl.thread,
                            NS_CONTEXT_THREAD_NAME, NSThread, NULL, NULL);
                if (SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    NS_DBG_ERROR(("SYSTEMUTIL_THR_Create: Failed retvalue[%d]",
                        sys_status));
                    retStatus = NS_STATUS_FAILURE;
                }
                else
                {
                    retStatus = NS_STATUS_OK;
                }
            }
          }
        }
    }
    else
    {
        NS_DBG_ERROR(("MEMMAN_API_Init() Failed : Errno %d ", sys_status));
        retStatus = NS_STATUS_FAILURE;
    }

    NS_DBG_FN_EXIT(retStatus);

    return retStatus;
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SystemUtilAllocStaticP(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_ns_hndl.f_ns_memoryPool, size);
}

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
static SYSTEM_STATUS SystemUtilFreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_ns_hndl.f_ns_memoryPool, ptr);
}

static NS_PRIVDATA * GetFreeNSClient(void)
{
    uint32_t    index       = 0;
    NS_PRIVDATA *ns_client  = NULL;

    for(index = 0; index < NS_MAX_CLIENTS; index++)
    {
        if(f_ns_client_list[index].cb == NULL)
        {
            ns_client = &f_ns_client_list[index];
            break;
        }
    }
    return ns_client;
}

