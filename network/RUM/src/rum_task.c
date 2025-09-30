/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : Remote Ui Manager
*  File Name                : rum_task.c
*  Author                       : Sujit P
*  Originated               : 16/09/2011
*
*  Description              : Calls to support task creation and needed infrastructure
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
#include "rum_task.h"
#include "rum_protocol.h"
#include "rum_fifo.h"
#include "rum_service.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define RUM_UTIL_SECTION_THREAD    "SYSTEMUTIL_THREAD"
#define RUM_KEYWORD_THREAD_NAME    "SYSTEMUTIL_THREAD_NAME"

#define RUM_UTIL_SECTION_MEMPOOL   "RUM_UTIL_MEMPOOL"
#define RUM_KEYWORD_POOL_SIZE      "RUM_MEM_POOL_SIZE"
#define RUM_KEYWORD_POOL_NAME      "RUM_MEM_POOL_NAME"



#define RUM_MAX_CONFIG_LENGTH      (25)
#define RUM_MAX_PAYLOAD_SIZE       (255)

#define KEY_DOWN_BIT_SET            0x00010000

static SYSTEMITC_API_QUEUE              f_rum_queue_handle;
static uint32_t *                       f_rum_stack_addr;
static MEMMAN_API_MemoryPoolHandle *    f_rum_pool_handle;
SYSTEMUTIL_CTX_Context                  f_rum_sytemutil_ctx;
SYSTEMUTIL_THR_Thread_t                 f_rum_thread;



static void* RUM_Task ( void *payload);
static RUM_STATUS RUM_RunningStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size );
static RUM_STATUS RUM_StopStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size );



RemoteUIState g_remoteUIState = RUM_STATE_STOPPED;
extern RUM_DATA  g_remote_ui_data;

/******************************************************************************
 *  Function Name : RUM_CMC_Initialize
 *****************************************************************************/
 /*!
 *  \brief        : Init  CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_CMC_Initialize(void)
{
    SYSTEM_STATUS ret_status = RUM_TASK_STATUS_OK;
    bool memmanInit = true;
    bool sysitcInit = true;
    bool sysutilXMLInit = true;
    bool sysutilThrInit = true;
    bool sysConfigInit = true;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_CMC_Initialize"));
    if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
    {
        RUM_DIAG_LOG_ERROR(("Memman Init failed:ret_status:0x%x",ret_status));
        ret_status = RUM_TASK_STATUS_NOT_OK;
        /*We wont initialize anything else because of this failure*/
        memmanInit = false;
        sysitcInit = false;
        sysutilXMLInit = false;
        sysutilThrInit = false;
        sysConfigInit = false;

    }
    else if (SYSTEMITC_OK != SYSTEMITC_API_Init())
    {
        RUM_DIAG_LOG_ERROR(("SYSTEMITC_API_Init failed:ret_status:0x%x",ret_status));
        ret_status = RUM_TASK_STATUS_NOT_OK;
        sysitcInit = false;
        sysutilXMLInit = false;
        sysutilThrInit = false;
        sysConfigInit = false;
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed:ret_status:0x%x", ret_status));
        ret_status = RUM_TASK_STATUS_NOT_OK;
        sysutilThrInit = false;
        sysutilXMLInit = false;
        sysConfigInit = false;

    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
    {
        RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed:ret_status:0x%x", ret_status));
        ret_status = RUM_TASK_STATUS_NOT_OK;
        sysutilXMLInit = false;
        sysConfigInit = false;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Init())
    {
        RUM_DIAG_LOG_ERROR(("SYSTEMCONFIG_Init failed:ret_status:0x%x", ret_status));
        ret_status = RUM_TASK_STATUS_NOT_OK;
        sysConfigInit = false;
    }
    else
    {
        RUM_DIAG_LOG_INFO(("RUM : CMC component init done successfully"));
        ret_status = RUM_TASK_STATUS_OK;
    }

    if (ret_status != RUM_TASK_STATUS_OK)
    {
        /*Some init failed. So cleanup whatever was successfully initialized*/
        if (!memmanInit)
        {
            ret_status = MEMMAN_API_Term();
        }
        if (!sysitcInit)
        {
            ret_status = SYSTEMITC_API_Term();
        }
        if (!sysutilXMLInit)
        {
            ret_status = SYSTEMUTIL_XML_Term();
        }
        if (!sysConfigInit)
        {
            ret_status = SYSTEMCONFIG_Term();
        }
        if (!sysutilThrInit)
        {
            ret_status = SYSTEMUTIL_THR_Term();
        }
        /*Error code is still to be returned as NOT_OK*/
        ret_status = RUM_TASK_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;

}

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_CtxAllocMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : size
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
void* RUM_MEM_POOL_CtxAllocMem(uint32_t size)
{
    void    *rum_context_alloc = NULL;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_CtxAllocMem"));
    RUM_MEM_POOL_AllocateMemory(size, &rum_context_alloc);
    RUM_DIAG_LOG_FN_EXIT((0));

    return (rum_context_alloc);
}


/******************************************************************************
 *  Function Name : RUM_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_MEM_POOL_CtxFreeMem(void *ptBuffer)
{
    RUM_STATUS ret_status = RUM_TASK_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_CtxFreeMem"));
    /* To Avoid PC Lint Warning */
    ptBuffer = ptBuffer;
    RUM_MEM_POOL_FreeMemory(ptBuffer);
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_CtxPrintError
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

int RUM_CtxPrintError(char *msg)
{
    RUM_DIAG_LOG_FN_ENTRY("RUM_CtxPrintError");

    /* To Avoid PC Lint Warning */
    msg = msg;

    RUM_DIAG_LOG_FN_EXIT(0);
    return 0;
}


/******************************************************************************
 *  Function Name : RUM_CtxPrintLog
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

int RUM_CtxPrintLog(char *msg)
{
    RUM_DIAG_LOG_FN_ENTRY("RUM_CtxPrintError");
    /* To Avoid PC Lint Warning */
    msg = msg;
    RUM_DIAG_LOG_FN_EXIT(0);
    return 0;
}

/******************************************************************************
 *  Function Name : RUM_Task_Create
 *****************************************************************************/
 /*!
 *  \brief        : create RUM task and run it.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_Task_Create (void)
{
    RUM_STATUS             ret_status = RUM_TASK_STATUS_OK;
    SYSTEMCONFIG_HANDLE     cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                string_length = 0;
    char                    thread_name_buffer[RUM_MAX_CONFIG_LENGTH] = {0};
    bool                    memPoolCreated = false;
    bool                    queueCreated = false;
    bool                    memPoolAlloc = false;
    bool                    contextCreated = false;
    bool                    exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Task_Create"));
    do
    {

        if(RUM_TASK_STATUS_OK != RUM_MEM_POOL_Create())
        {
            ret_status = RUM_TASK_STATUS_NOT_OK;
            RUM_DIAG_LOG_ERROR(("MemoryPoolCreate request failed"));
            break;
        }
        else
        {
            memPoolCreated = true;
        }

        if (SYSTEMITC_OK != SYSTEMITC_API_CreateEventQueue(&f_rum_queue_handle))
        {
            RUM_DIAG_LOG_FATAL(("RUM create event queue failed return status %d", ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        else
        {
            queueCreated= true;
        }

        if ((SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(RUM_CONFIG_FILE, &cfg_handle)) && (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
        {
            RUM_DIAG_LOG_FATAL(("RUM Open Config File failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        string_length = RUM_MAX_CONFIG_LENGTH;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                              RUM_UTIL_SECTION_THREAD,
                              RUM_KEYWORD_THREAD_NAME,
                              &string_length,
                              &thread_name_buffer[0]))
        {
            RUM_DIAG_LOG_FATAL(("RUM read thread name from Config File failed return status %d",ret_status));
            ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
            /*Return fail anyway since we need to report error*/
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(cfg_handle))
        {
            RUM_DIAG_LOG_FATAL(("RUM thread config file close failed return status %d", ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                    &f_rum_thread,
                    RUM_CONFIG_FILE,
                    (const char *)&thread_name_buffer[0]))
        {
            RUM_DIAG_LOG_FATAL(("RUM InitThreadParam failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        ret_status = RUM_MEM_POOL_AllocateMemory (
                    f_rum_thread.stacksize,
                    (void **)&f_rum_stack_addr);
        if (RUM_TASK_STATUS_OK != ret_status)
        {
            RUM_DIAG_LOG_FATAL(("RUM_MEM_POOL_AllocateMemory() failed return status %d",ret_status));
            break;
        }
        else
        {
            if(NULL == f_rum_stack_addr)
            {
                RUM_DIAG_LOG_FATAL(("RUM_MEM_POOL_AllocateMemory() failed f_rum_stack_addr: NULL"));
                ret_status = RUM_TASK_STATUS_NOT_OK;
                break;
            }
            memPoolAlloc = true;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetStack(
                    &f_rum_thread,
                    f_rum_thread.stacksize,
                    f_rum_stack_addr))
        {
            RUM_DIAG_LOG_FATAL(("RUM set stack size failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                     &f_rum_sytemutil_ctx,
                     (SYSTEMUTIL_CTX_AllocMemFunc) RUM_MEM_POOL_CtxAllocMem,
                     (SYSTEMUTIL_CTX_FreeMemFunc)  RUM_MEM_POOL_CtxFreeMem,
                     (SYSTEMUTIL_CTX_PrintMsgFunc) RUM_CtxPrintLog,
                     (SYSTEMUTIL_CTX_PrintErrFunc) RUM_CtxPrintError))
        {
            RUM_DIAG_LOG_FATAL(("RUM CONTEXT create failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        else
        {
            contextCreated = true;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create (
                    &f_rum_thread,
                    thread_name_buffer,
                    RUM_Task,
                    NULL,
                    f_rum_sytemutil_ctx))
        {
            RUM_DIAG_LOG_FATAL(("RUM thread create failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        /*If we came here then all above steps were success*/
        ret_status = RUM_TASK_STATUS_OK;

    }
    while(exitCondition);

    if (RUM_TASK_STATUS_OK != ret_status)
    {
        if (contextCreated)
        {
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy(f_rum_sytemutil_ctx))
            {
                RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed return status %d",ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
        }

        if (memPoolAlloc)
        {
            ret_status = RUM_MEM_POOL_FreeMemory(&f_rum_stack_addr);
            if (ret_status != RUM_TASK_STATUS_OK)
            {
                RUM_DIAG_LOG_ERROR(("RUM_MEM_POOL_FreeMemory failed return status %d",ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
        }
        if (queueCreated)
        {
            if (SYSTEMITC_OK != SYSTEMITC_API_DeleteEventQueue(&f_rum_queue_handle))
            {
                RUM_DIAG_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed return status %d",ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
        }

        if (memPoolCreated)
        {
            ret_status = RUM_MEM_POOL_Destroy();
            if (ret_status != RUM_TASK_STATUS_OK)
            {
                RUM_DIAG_LOG_ERROR(("RUM_MEM_POOL_Destroy failed return status %d",ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
        }

        /*This is a failure case and we cleaned up. The value of return stat may be overwritten
        by calls above. SO again set it to error*/
        ret_status = RUM_TASK_STATUS_NOT_OK;

    }
    RUM_DIAG_LOG_INFO(("RUM thread return status rum:%x",ret_status));
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}

/******************************************************************************
 *  Function Name : RUM_Task_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy resources used by RUM.
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_Task_Destroy (void)
{
    RUM_STATUS  ret_status = RUM_TASK_STATUS_OK;
    bool        exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Task_Destroy"));
    do
    {
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy(f_rum_sytemutil_ctx))
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        ret_status = RUM_MEM_POOL_FreeMemory(&f_rum_stack_addr);
        if (ret_status != RUM_TASK_STATUS_OK)
        {
            RUM_DIAG_LOG_ERROR(("RUM_MEM_POOL_FreeMemory failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMITC_OK != SYSTEMITC_API_DeleteEventQueue(&f_rum_queue_handle))
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        ret_status = RUM_MEM_POOL_Destroy();
        if (ret_status != RUM_TASK_STATUS_OK)
        {
            RUM_DIAG_LOG_ERROR(("RUM_MEM_POOL_Destroy failed return status %d",ret_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        /*If we reached here, then all above was fine*/
        ret_status = RUM_TASK_STATUS_OK;
    }
    while (exitCondition);
    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_MEM_POOL_Create (void)
{
    SYSTEM_STATUS   ret_system_status   = SYSTEM_STATUS_OK;
    RUM_STATUS      ret_status          = RUM_TASK_STATUS_OK;
    MEMMAN_API_MemoryPoolHandle * rum_mem_pool = NULL;
    SYSTEMCONFIG_HANDLE           cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                      rum_pool_size;
    uint32_t                      string_length;
    char                          mempool_name_buffer[RUM_MAX_CONFIG_LENGTH];
    bool        exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_Create"));
    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(RUM_CONFIG_FILE, &cfg_handle);
        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
        {
            RUM_DIAG_LOG_FATAL(("RUM Open Config File failed return status 0x%X %lu",ret_system_status,cfg_handle));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        RUM_DIAG_LOG_INFO(("RUM SYSTEMCONFIG_OpenFile return status 0x%X %lu",ret_system_status,cfg_handle));

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                            RUM_UTIL_SECTION_MEMPOOL,
                            RUM_KEYWORD_POOL_SIZE,
                            &rum_pool_size);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            RUM_DIAG_LOG_FATAL(("RUM config read pool size failed return status 0x%X",ret_system_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        RUM_DIAG_LOG_INFO(("RUM SYSTEMCONFIG_GetIntegerValue RUM_KEYWORD_POOL_SIZE return status 0x%X size %lu",ret_system_status,rum_pool_size));

        string_length = RUM_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                              RUM_UTIL_SECTION_MEMPOOL,
                              RUM_KEYWORD_POOL_NAME,
                              &string_length,
                              &mempool_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            RUM_DIAG_LOG_FATAL(("RUM read thread name from Config File failed return status 0x%X",ret_system_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        RUM_DIAG_LOG_INFO(("RUM SYSTEMCONFIG_GetIntegerValue RUM_KEYWORD_POOL_NAME return status 0x%X name %s",ret_system_status,mempool_name_buffer));

        ret_system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            &rum_mem_pool,
                            &mempool_name_buffer[0],
                            NULL,
                            rum_pool_size);
        if ((MEMMAN_API_STATUS_OK != ret_system_status) || (NULL == rum_mem_pool))
        {
            RUM_DIAG_LOG_FATAL(("RUM Create Memory Pool failed return status 0x%X",ret_system_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }

        /*If we reached here , it means all previous steps were successful*/
        f_rum_pool_handle = rum_mem_pool;
        RUM_DIAG_LOG_INFO(("Have sucessfully created mem pool"));
        ret_status = RUM_TASK_STATUS_OK;


    }
    while(exitCondition);

    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_handle)
    {
        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            RUM_DIAG_LOG_FATAL(("RUM thread config file close failed return status 0x%X",ret_system_status));
            ret_status = RUM_TASK_STATUS_NOT_OK;
        }
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);

}

/******************************************************************************
 *  Function Name : RUM_MEM_POOL_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_MEM_POOL_Destroy (void)
{
    SYSTEM_STATUS ret_system_status = SYSTEM_STATUS_OK;
    RUM_STATUS      ret_status = RUM_TASK_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_Destroy"));
    ret_system_status = MEMMAN_API_MemoryPoolDestroyP(f_rum_pool_handle);
    if (MEMMAN_API_STATUS_OK != ret_system_status)
    {
        ret_status = RUM_TASK_STATUS_NOT_OK;
        RUM_DIAG_LOG_FATAL(("MEMMAN_API_MemoryPoolDestroyP() failed with status: 0x%08X",ret_status));
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : RUM_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 * \param[out]  :  rum_alloc_ptr pointer to pool
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   rum_alloc_ptr)
{
    RUM_STATUS      ret_status = RUM_TASK_STATUS_OK;
    bool        exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_AllocateMemory"));
    do
    {
        if (NULL == f_rum_pool_handle)
        {
            ret_status = RUM_TASK_STATUS_NOT_OK;
            RUM_DIAG_LOG_FATAL(("mem pool handle failed rum_alloc_handle:NULL"));
            break;
        }

        *rum_alloc_ptr = MEMMAN_API_AllocStaticP(
                        f_rum_pool_handle,
                        size_to_allocate);

        if(NULL == *rum_alloc_ptr)
        {
            ret_status = RUM_TASK_STATUS_NOT_OK;
            RUM_DIAG_LOG_FATAL(("MEMMAN_API_AllocStaticP() failed "
                                "f_rum_pool_handle: 0x%08X size_to_allocate: 0x%08X",
                                f_rum_pool_handle, size_to_allocate));
            break;
        }

        ret_status = RUM_TASK_STATUS_OK;
    }
    while(exitCondition);

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : RUM_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : rum_alloc_ptr
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_MEM_POOL_FreeMemory (void * rum_alloc_ptr)
{
    SYSTEM_STATUS                  ret_status = RUM_TASK_STATUS_NOT_OK;
    bool        exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_MEM_POOL_FreeMemory"));
    do
    {
        if (NULL == f_rum_pool_handle)
        {
            ret_status = RUM_TASK_STATUS_NOT_OK;
            RUM_DIAG_LOG_FATAL(("rum pool handle failed rum_alloc_handle:NULL"));
            break;
        }

        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(
                    f_rum_pool_handle,
                    rum_alloc_ptr))
        {
            ret_status = RUM_TASK_STATUS_NOT_OK;
            RUM_DIAG_LOG_FATAL(("MEMMAN_API_FreeStaticP() Failed system_status: 0x%08X",
            ret_status));
        }

        ret_status = RUM_TASK_STATUS_OK;
    } while(exitCondition);

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : RUM_CMC_Terminate
 *****************************************************************************/
 /*!
 *  \brief        : Terminate CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_CMC_Terminate(void)
{
    RUM_STATUS      ret_status = RUM_TASK_STATUS_OK;
    bool        exitCondition = false;

    RUM_DIAG_LOG_FN_ENTRY("RUM_CMC_Terminate");
    do
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Term())
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMCONFIG_Term failed"));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Term())
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_XML_Term failed"));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Term failed:"));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMITC_OK != SYSTEMITC_API_Term())
        {
            RUM_DIAG_LOG_ERROR(("SYSTEMITC_API_Term failed:"));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
        {
            RUM_DIAG_LOG_ERROR(("MEMMAN_API_Term failed:"));
            ret_status = RUM_TASK_STATUS_NOT_OK;
            break;
        }
        /*if we reached here, everything is fine*/
        ret_status = RUM_TASK_STATUS_OK;
    }while(exitCondition);
    return (ret_status);
}


/******************************************************************************
 *  Function Name : RUM_Task
 *****************************************************************************/
 /*!
 *  \brief        : Task for RUM.
 *
 *  \param[in]    : payload if any.
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

static void* RUM_Task ( void *payload)
{
    SYSTEM_STATUS     ret_system_status = SYSTEM_STATUS_OK;
    RUM_STATUS        ret_status = RUM_TASK_STATUS_NOT_OK;

#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t          event;
    size_t              payload_size = RUM_MAX_PAYLOAD_SIZE;
#else
    uint32_t          event;
    uint32_t          payload_size = RUM_MAX_PAYLOAD_SIZE;
#endif
    char              event_payload[RUM_MAX_PAYLOAD_SIZE];

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Task"));

    /* To Avoid PC Lint Warning */
    payload = payload;

    for(;;)
    {
        RUM_DIAG_LOG_INFO(("RUM task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
        &f_rum_queue_handle,SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
            RUM_DIAG_LOG_INFO(("RUM Pend on event failed return status %x",ret_status));
        }
        else
        {
            payload_size = RUM_MAX_PAYLOAD_SIZE;
            ret_system_status = SYSTEMITC_API_ReadEvent(&f_rum_queue_handle,
                                &event,
                                &event_payload[0],
                                &payload_size);
            if (SYSTEMITC_OK == ret_system_status)
            {
                if (event != (uint32_t)RUM_EV_SHUTDOWN_TASK)
                {
                    switch(g_remoteUIState)
                    {
                    case RUM_STATE_STOPPED:
                        ret_status = RUM_StopStateEventHandler(event,
                                     &event_payload[0],
                                     payload_size);
                        if (ret_status != RUM_TASK_STATUS_OK)
                        {
                            RUM_DIAG_LOG_ERROR(("RUM STOP STATE HANLDER FAIL ret_status 0x%X event %d",ret_status,event));
                            ret_status = RUM_TASK_STATUS_NOT_OK;
                        }
                        else
                        {
                            RUM_DIAG_LOG_INFO(("RUM STOP STATE success event 0x%X",event));
                            ret_status = RUM_TASK_STATUS_OK;
                        }
                        break;
                    case RUM_STATE_RUNNING:
                        ret_status = RUM_RunningStateEventHandler(event,
                                     &event_payload[0],
                                    payload_size);
                        if (ret_status != RUM_TASK_STATUS_OK)
                        {
                            RUM_DIAG_LOG_ERROR(("RUM RUNNING STATE HANLDER FAIL ret_status 0x%X event %d",ret_status,event));
                            ret_status = RUM_TASK_STATUS_NOT_OK;
                        }
                        else
                        {
                            RUM_DIAG_LOG_INFO(("RUM RUNNING STATE HANLDER success event 0x%X",event));
                            ret_status = RUM_TASK_STATUS_OK;
                        }
                        break;
                    default:
                        break;

                    }
                }
                else
                {
                    /*Task shutdown, so desroy service to have cleanup*/
                    RUM_HandleDestroyService();
                    RUM_DIAG_LOG_INFO(("RUM_Task getting returned! Task ends"));
                    ret_status = RUM_TASK_STATUS_OK;
                    break;
                }
            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM Read event failed return status %x",ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
        }
    }

/*lint -e550*/ /* To avoid PC Lint as, A portion of the program
cannot be reached.*/
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return NULL;
}


/******************************************************************************
 *  Function Name : RUM_StopStateEventHandler
 *****************************************************************************/
 /*!
 *  \brief        : Event handler for RUM Stop State.
 *
 *  \param[in]    : event - Event value.
 *  \param[in]    : event_payload - Event payload.
 *  \param[in]    : payload_size - Event payload size.
 *
 *  \changes      : None
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
static RUM_STATUS RUM_StopStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size )
{
    SYSTEM_STATUS ret_status = RUM_TASK_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_StopStateEventHandler"));
    RUM_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                            "0x%08X PayloadSize: 0x%08X",
                            event, event_payload, payload_size));
    /*Note : We will not receive SHUTDOWN event here. It is needs different handling and is done in the task function itself.*/

    /*To avoid lint warning*/
    event_payload = event_payload;
    payload_size  = payload_size;

    switch (event)
    {
        case RUM_EV_CREATE_SERVICE: /* CQ 1257882 */
            ret_status = RUM_HandleCreateService();
            /*No need to start protocol VNC here since we will get  UPNP up callback if we register with SSM. We will handle there*/
            if (ret_status != RUM_SERVICE_STATUS_OK)
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                ret_status = RUM_TASK_STATUS_NOT_OK;

            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM_HandleCreateService succeeded"));
                ret_status = RUM_TASK_STATUS_OK;
                g_remoteUIState = RUM_STATE_RUNNING;
            }
            break;

        /*No other event will be handled in STOP state*/
        case RUM_EV_SSM_UPNP_STATUS:
        case RUM_EV_GET_COMPATIBLE_UIS:
        case RUM_EV_HANDLE_KEY_EVENT:
        case RUM_EV_SEND_FRAME_UPDATE:
        case RUM_EV_DESTROY_SERVICE:
        case RUM_EV_FRAME_BUFFER_PARAM_CHANGE:
        case RUM_EV_UPDATE_DIRTY_RECT:
        default :
            RUM_DIAG_LOG_INFO(("Event 0x%08X is not handled in STOp state",event));
            break;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_RunningStateEventHandler
 *****************************************************************************/
 /*!
 *  \brief        : Event handler for RUM Running State.
 *
 *  \param[in]    : event - Event value.
 *  \param[in]    : event_payload - Event payload.
 *  \param[in]    : payload_size - Event payload size.
 *
 *  \changes      : None
 *
 *  \return       : RUM_TASK_STATUS_OK/ RUM_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
static RUM_STATUS RUM_RunningStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size )
{
    SYSTEM_STATUS ret_status = RUM_TASK_STATUS_NOT_OK;
    RUM_UPNP_STATUS *upnpStatus = NULL;
    RUM_PL_DATA *remoteUIPlData = NULL;
    RUM_KeyEvents *rumKeyEvents = NULL;
    int32_t     write_fd = 0;
    uint32_t    key_to_write = 0;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_RunningStateEventHandler"));
    RUM_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                        "0x%08X PayloadSize: 0x%08X",
                        event, event_payload, payload_size));
        /*Note : We will not receive SHUTDOWN event here. It is needs different handling and is done in the task function itself.*/

    switch (event)
    {
        case RUM_EV_CREATE_SERVICE:/* CQ 1257882 */
            break;
        case RUM_EV_DESTROY_SERVICE:
            if (RUM_PROTOCOL_STATUS_OK != RUM_HandleStopProtocol())
            {
                /*We need to stop protocol VNC here since we wont get any UPNP down callback if we unregister UPNP*/
                RUM_DIAG_LOG_FATAL(("Unable to stop protocol (VNC), but return success as we can disable UPNP"));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            /*No else-if since we can continue to stop service even if VNC stop failed*/
            if (RUM_SERVICE_STATUS_OK != RUM_HandleDestroyService())
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM_HandleDestroyService success"));
                ret_status = RUM_TASK_STATUS_OK;
                g_remoteUIState = RUM_STATE_STOPPED;
            }
            break;

        case RUM_EV_SSM_UPNP_STATUS:
            if (payload_size > 0)
            {
                upnpStatus = (RUM_UPNP_STATUS *)event_payload;
                ret_status = RUM_UPNP_UpdateStatus(upnpStatus->upnp_flag);
                if (ret_status != RUM_SERVICE_STATUS_OK)
                {
                    RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
                else
                {
                    RUM_DIAG_LOG_INFO(("RUM_UPNP_UpdateStatus success"));
                    ret_status = RUM_TASK_STATUS_OK;
                }
            }
            else
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed  Invalid payload",event));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            break;

        case RUM_EV_GET_COMPATIBLE_UIS:
            if (payload_size > 0)
            {
                remoteUIPlData = (RUM_PL_DATA *)event_payload;
                ret_status = RUM_GetCompatibleUIs(remoteUIPlData->action_request,remoteUIPlData->action_result,remoteUIPlData->ssm_cookie,remoteUIPlData->action_name);
                if (ret_status != RUM_SERVICE_STATUS_OK)
                {
                    RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
                else
                {
                    RUM_DIAG_LOG_INFO(("RUM_GetCompatibleUIs success"));
                    ret_status = RUM_TASK_STATUS_OK;
                }
            }
            else
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed  Invalid payload",event));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            break;

        case RUM_EV_HANDLE_KEY_EVENT:
            if (payload_size > 0)
            {
                rumKeyEvents = (RUM_KeyEvents *)event_payload;
                ret_status = RUM_ServiceGetWriteFD(&write_fd);
                key_to_write = 0;
                if (ret_status == RUM_SERVICE_STATUS_OK)
                {
                    if (rumKeyEvents->key_type == RUM_KEY_TYPE_CDI_COOKED)
                    {
                        if(rumKeyEvents->isKeydown)
                        {
                            key_to_write |= KEY_DOWN_BIT_SET;
                        }
                        key_to_write |= rumKeyEvents->key_value;
                    }
                    else
                    {
                        /*Do nothing, write as is without modfications*/
                    }

                    ret_status = RUM_FIFO_Write(write_fd,(char *)&key_to_write,sizeof(key_to_write));
                    if (ret_status != RUM_FIFO_STATUS_OK)
                    {
                        ret_status = RUM_TASK_STATUS_NOT_OK;
                        RUM_DIAG_LOG_ERROR(("Error in key FIFO write for write_fd %d, key_to_write %d",write_fd,key_to_write));
                    }
                    else
                    {
                        ret_status = RUM_TASK_STATUS_OK;
                        RUM_DIAG_LOG_INFO(("Success in key FIFO write for write_fd %d, key_to_write %d",write_fd,key_to_write));
                    }
                }
                else
                {
                    RUM_DIAG_LOG_ERROR(("Error in getting write fd"));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
            }
            else
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed  Invalid payload",event));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            break;

        case RUM_EV_SEND_FRAME_UPDATE:
        /*Call API to inform FB update is done*/
            ret_status = RUM_Protocol_SendFrameBufferUpdate(event_payload, payload_size);
            if (ret_status != RUM_PROTOCOL_STATUS_OK)
            {
                RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling failed RUM_Protocol_SendFrameBufferUpdate ret_status %d",event,ret_status));
                ret_status = RUM_TASK_STATUS_NOT_OK;
            }
            else
            {
                RUM_DIAG_LOG_INFO(("RUM_Protocol_SendFrameBufferUpdate success"));
                ret_status = RUM_TASK_STATUS_OK;
            }
            break;

        case RUM_EV_FRAME_BUFFER_PARAM_CHANGE:
            /*Graphics has informed of change. get changed param and update to VNC;*/
            ret_status = RUM_Protocol_UpdateFrameBufferParam();
            break;

        case RUM_EV_UPDATE_DIRTY_RECT:
            ret_status = RUM_Protocol_UpdateDirtyRect(event_payload,payload_size);
            break;

        /* CQ 1296894 */
        case RUM_EV_START_SERVICE:
            {
                ret_status = RUM_TASK_STATUS_OK;

                if (RUM_StartService() == RUM_SERVICE_STATUS_OK)
                {
                    if(g_remote_ui_data.upnp_ready == true)
                    {
                        if(RUM_HandleStartProtocol() != RUM_PROTOCOL_STATUS_OK)
                        {
                            RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling RUM_HandleStartProtocol failed !!!",event));
                            /* Protocol enabling failed so the disable the device as
                               no connections are possible without VNC being enabled */
                            (void)RUM_StopService();
                            ret_status = RUM_TASK_STATUS_NOT_OK;
                        }
                    }
                }
                else
                {
                    RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling RUM_StartService failed !!!",event));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
            }
            break;

        /* CQ 1296894 */
        case RUM_EV_STOP_SERVICE:
            {
                ret_status = RUM_TASK_STATUS_OK;

                if(RUM_StopService() != RUM_SERVICE_STATUS_OK)
                {
                    RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling RUM_StopService failed !!!",event));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
                if(RUM_HandleStopProtocol() != RUM_PROTOCOL_STATUS_OK)
                {
                    RUM_DIAG_LOG_ERROR(("Event: 0x%08X handling RUM_HandleStopProtocol failed !!!",event));
                    ret_status = RUM_TASK_STATUS_NOT_OK;
                }
            }
            break;

        default :
            break;
    }

    if (ret_status != RUM_TASK_STATUS_OK)
    {
        RUM_DIAG_LOG_INFO(("Event: 0x%08X handling failed",event));
    }
    RUM_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;

}

/******************************************************************************
*  Function Name : RUM_API_PostEventToRUM
*****************************************************************************/
/*!
*  \brief          This function shall post event to the RUM task, which in turn
*                  would call the event handler registered by RUM during task
*                  create.
*                  This is a synchronous call.
*
*  \param[in]      event - Message event.
*  \param[in]      payload - Payload of the event. This is variable length
*                  parameter size should be specified by payload_size parameter.
*  \param[in]      payload_size - Size of the payload in bytes.
*
*  \return         Returns the status of the request as RUM_STATUS.
*                  Possible values are
*                     RUM_TASK_STATUS_OK - Request executed successfully.
*                     RUM_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            RUM task was created successfully..
*
*  \post           Middleware shall post event to RUM task along with
*                  given payload.
*
*****************************************************************************/
SYSTEM_STATUS RUM_API_PostEventToRUM (
                    uint32_t    event,
                    void *      payload,
                    uint32_t    payload_size )
{
    RUM_STATUS return_status = RUM_TASK_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_API_PostEventToRUM"));
    RUM_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                            "0x%08X PayloadSize: 0x%08X",
                            event, payload, payload_size));

#ifdef ENABLE_LP64_SUPPORT
    ret_system_status = SYSTEMITC_API_PostEvent(
                    &f_rum_queue_handle,(uintptr_t)event,payload,(size_t)payload_size);
#else
    ret_system_status = SYSTEMITC_API_PostEvent(
                    &f_rum_queue_handle,event,payload,payload_size);
#endif

    if (SYSTEMITC_OK != ret_system_status)
    {
        RUM_DIAG_LOG_FATAL(("RUM post to event queue failed return status %d",
                            ret_system_status));
        return_status = RUM_TASK_STATUS_NOT_OK;
    }
    else
    {
        return_status = RUM_TASK_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT((return_status));
    return (return_status);
}

/******************************************************************************
*  Function Name : RUM_ThreadJoin
*****************************************************************************/
/*!
*  \brief          Thread join call.
*
*  \param[in]      void
*
*  \return         Returns the status of the request as RUM_STATUS.
*                  Possible values are
*                     RUM_TASK_STATUS_OK - Request executed successfully.
*                     RUM_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            RUM task was created successfully..
*
*  \post           thread ends
*
*****************************************************************************/

RUM_STATUS RUM_ThreadJoin(void)
{
    RUM_STATUS ret_status = RUM_TASK_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_ThreadJoin"));
    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(&f_rum_thread,NULL))
    {
        ret_status = RUM_TASK_STATUS_NOT_OK;
        RUM_DIAG_LOG_ERROR(("thread join failed"));
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
*  Function Name : RUM_GetRUMSystemUtilCtx
*****************************************************************************/
/*!
*  \brief          Thread join call.
*
*  \param[in]      void
*
*  \return         Returns the ctx. This is required since while creating document for GetCompatibleUI response, SYSTEMUTIL_XML requires a context.
*
*  \pre            RUM context was created successfully in init..
*
*  \post           thread ends
*
*****************************************************************************/

SYSTEMUTIL_CTX_Context RUM_GetRUMSystemUtilCtx(void)
{
    RUM_DIAG_LOG_FN_ENTRY(("RUM_GetRUMSystemUtilCtx"));
    RUM_DIAG_LOG_FN_EXIT((f_rum_sytemutil_ctx));
    return f_rum_sytemutil_ctx;
}

/*Below code is for test purpose only. Thjis will be enabled when we build code from pccompile for unit test*/
#ifdef TEST_RUM_SERVICE
RUM_STATUS Test_StopStateHandler(uint32_t event,void * event_payload,uint32_t payload_size)
{
    return RUM_StopStateEventHandler(event,event_payload,payload_size);
}

RUM_STATUS Test_RunningStateHandler(uint32_t event,void * event_payload,uint32_t payload_size)
{
    return RUM_RunningStateEventHandler(event,event_payload,payload_size);
}
#endif

