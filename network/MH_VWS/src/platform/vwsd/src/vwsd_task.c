/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name     : VSOAPI device
*  File Name                : vwsd_task.c
*  Author                       : Senthil Nathan D
*  Originated               : 02/04/2015
*
*  Description              : Calls to support task creation and needed infrastructure
*
*
******************************************************************************/
#include "system_common.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "vwsd.h"
#include "vwsd_task.h"
#include "vwsd_service.h"


#define VWSD_UTIL_SECTION_THREAD    "SYSTEMUTIL_THREAD"
#define VWSD_KEYWORD_THREAD_NAME    "SYSTEMUTIL_THREAD_NAME"

#define VWSD_UTIL_SECTION_MEMPOOL   "VWSD_UTIL_MEMPOOL"
#define VWSD_KEYWORD_POOL_SIZE      "VWSD_MEM_POOL_SIZE"
#define VWSD_KEYWORD_POOL_NAME      "VWSD_MEM_POOL_NAME"



#define VWSD_MAX_PAYLOAD_SIZE       (255)

static SYSTEMITC_API_QUEUE              f_vwsd_queue_handle;
static uint32_t *                       f_vwsd_stack_addr;
static MEMMAN_API_MemoryPoolHandle *    f_vwsd_pool_handle;
SYSTEMUTIL_CTX_Context                  f_vwsd_sytemutil_ctx;
SYSTEMUTIL_THR_Thread_t                 f_vwsd_thread;



static void* VWSDTask ( void *payload);
static VWSD_STATUS RunningStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size );
static VWSD_STATUS StopStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size );

uint32_t vws_port_Num;
#ifdef ENABLE_REF_API_SUPPORT
char vws_ref_uri_prefix[VWSD_MAX_CONFIG_LENGTH]={0};
#else
char vws_upm_uri_prefix[VWSD_MAX_CONFIG_LENGTH]={0};
#endif



VWSDState g_vwsdState = VWSD_STATE_STOPPED;

/******************************************************************************
 *  Function Name : VWSD_CMC_Initialize
 *****************************************************************************/
 /*!
 *  \brief        : Init  CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
VWSD_STATUS VWSD_CMC_Initialize(void)
{
    SYSTEM_STATUS ret_status = VWSD_TASK_STATUS_OK;
    bool memman_Init = true;
    bool sys_itc_Init = true;
    bool sys_util_XML_Init = true;
    bool sys_util_ThrInit = true;
    bool sys_Config_Init = true;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_CMC_Initialize"));
    if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
    {
        VWSD_DIAG_LOG_ERROR(("Memman Init failed:ret_status:0x%x",ret_status));
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        /*We wont initialize anything else because of this failure*/
        memman_Init = false;
        sys_itc_Init = false;
        sys_util_XML_Init = false;
        sys_util_ThrInit = false;
        sys_Config_Init = false;

    }
    else if (SYSTEMITC_OK != SYSTEMITC_API_Init())
    {
        VWSD_DIAG_LOG_ERROR(("SYSTEMITC_API_Init failed:ret_status:0x%x",ret_status));
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        sys_itc_Init = false;
        sys_util_XML_Init = false;
        sys_util_ThrInit = false;
        sys_Config_Init = false;
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        VWSD_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed:ret_status:0x%x", ret_status));
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        sys_util_ThrInit = false;
        sys_util_XML_Init = false;
        sys_Config_Init = false;

    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
    {
        VWSD_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed:ret_status:0x%x", ret_status));
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        sys_util_XML_Init = false;
        sys_Config_Init = false;
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Init())
    {
        VWSD_DIAG_LOG_ERROR(("SYSTEMCONFIG_Init failed:ret_status:0x%x", ret_status));
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        sys_Config_Init = false;
    }
    else
    {
        VWSD_DIAG_LOG_INFO(("VWSD : CMC component init done successfully"));
        ret_status = VWSD_TASK_STATUS_OK;
    }

    if (ret_status != VWSD_TASK_STATUS_OK)
    {
        /*Some init failed. So cleanup whatever was successfully initialized*/
        if (!memman_Init)
        {
            ret_status = MEMMAN_API_Term();
        }
        if (!sys_itc_Init)
        {
            ret_status = SYSTEMITC_API_Term();
        }
        if (!sys_util_XML_Init)
        {
            ret_status = SYSTEMUTIL_XML_Term();
        }
        if (!sys_Config_Init)
        {
            ret_status = SYSTEMCONFIG_Term();
        }
        if (!sys_util_ThrInit)
        {
            ret_status = SYSTEMUTIL_THR_Term();
        }
        /*Error code is still to be returned as NOT_OK*/
        ret_status = VWSD_TASK_STATUS_NOT_OK;
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;

}

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_CtxAllocMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : size
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
void* VWSD_MEM_POOL_CtxAllocMem(uint32_t size)
{
    void    *vwsd_context_alloc = NULL;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_CtxAllocMem"));
    VWSD_MEM_POOL_AllocateMemory(size, &vwsd_context_alloc);
    VWSD_DIAG_LOG_FN_EXIT((0));

    return (vwsd_context_alloc);
}


/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
VWSD_STATUS VWSD_MEM_POOL_CtxFreeMem(void *ptBuffer)
{
    VWSD_STATUS ret_status = VWSD_TASK_STATUS_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_CtxFreeMem"));
    /* To Avoid PC Lint Warning */
    ptBuffer = ptBuffer;
    VWSD_MEM_POOL_FreeMemory(ptBuffer);
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

VWSD_STATUS VWSD_GetPortNum(ULONG *port_num)
{
    VWSD_STATUS status = ERROR;
	if (port_num != NULL)
	{
		*port_num = vws_port_Num;
		status = OK;
	}
    return status;
}

#ifdef ENABLE_REF_API_SUPPORT
VWSD_STATUS VWSD_GetRefUriPrefix(char *uri_prefix)
{
    VWSD_STATUS status = ERROR;
    if (uri_prefix != NULL)
    {
        strcpy(uri_prefix,vws_ref_uri_prefix);
        status = OK;
    }
    return status;
}

#else
VWSD_STATUS VWSD_GetUpmUriPrefix(char *uri_prefix)
{
    VWSD_STATUS status = ERROR;
    if (uri_prefix != NULL)
    {
        strcpy(uri_prefix,vws_upm_uri_prefix);
        status = OK;
    }
    return status;
}
#endif


/******************************************************************************
 *  Function Name : VWSD_CtxPrintError
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

int VWSD_CtxPrintError(char *msg)
{
    VWSD_DIAG_LOG_FN_ENTRY("VWSD_CtxPrintError");

    /* To Avoid PC Lint Warning */
    msg = msg;

    VWSD_DIAG_LOG_FN_EXIT(0);
    return 0;
}


/******************************************************************************
 *  Function Name : VWSD_CtxPrintLog
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

int VWSD_CtxPrintLog(char *msg)
{
    VWSD_DIAG_LOG_FN_ENTRY("VWSD_CtxPrintError");
    /* To Avoid PC Lint Warning */
    msg = msg;
    VWSD_DIAG_LOG_FN_EXIT(0);
    return 0;
}

/******************************************************************************
 *  Function Name : VWSD_Task_Create
 *****************************************************************************/
 /*!
 *  \brief        : create VWSD task and run it.
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

VWSD_STATUS VWSD_Task_Create (void)
{
    VWSD_STATUS             ret_status = VWSD_TASK_STATUS_OK;
    SYSTEMCONFIG_HANDLE     cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                string_length = 0;
    char                    thread_name_buffer[VWSD_MAX_CONFIG_LENGTH] = {0};
    bool                    mem_Pool_Created = false;
    bool                    queue_Created = false;
    bool                    mem_Pool_Alloc = false;
    bool                    context_Created = false;
    bool                    exit_Condition = false;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_Task_Create"));
    do
    {

        if(VWSD_TASK_STATUS_OK != VWSD_MEM_POOL_Create())
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_ERROR(("MemoryPoolCreate request failed"));
            break;
        }
        else
        {
            mem_Pool_Created = true;
        }

        if (SYSTEMITC_OK != SYSTEMITC_API_CreateEventQueue(&f_vwsd_queue_handle))
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("VWSD create event queue failed return status %d", ret_status));
            break;
        }
        else
        {
            queue_Created= true;
        }

        if ((SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(VWSD_CONFIG_FILE, &cfg_handle)) && (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("VWSD Open Config File failed return status %d",ret_status));
            break;
        }

        string_length = VWSD_MAX_CONFIG_LENGTH;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                              VWSD_UTIL_SECTION_THREAD,
                              VWSD_KEYWORD_THREAD_NAME,
                              &string_length,
                              &thread_name_buffer[0]))
        {
            /*Return fail anyway since we need to report error*/
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("VWSD read thread name from Config File failed return status %d",ret_status));
            ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
            break;
        }

	if ( SYSTEMCONFIG_STATUS_OK!= SYSTEMCONFIG_GetIntegerValue(cfg_handle,
			"VWSD_CONFIG",
			"VWS_PORT_NO",
			&vws_port_Num))
	{
            	  ret_status = VWSD_TASK_STATUS_NOT_OK;
		  VWSD_DIAG_LOG_FATAL(("VWSD VWS PORT NUMBER  Config File failed return status %d",ret_status));
		  ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
		  break;
	}

#ifdef ENABLE_REF_API_SUPPORT
    string_length = VWSD_MAX_CONFIG_LENGTH;
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                          "REF_CONFIG",
                          "VWS_REF_URI_PREFIX",
                          &string_length,
                          vws_ref_uri_prefix))
    {
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        VWSD_DIAG_LOG_FATAL(("VWSD URI prefix  from Config File failed return status %d",ret_status));
        ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        break;
    }
#else
        string_length = VWSD_MAX_CONFIG_LENGTH;
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(cfg_handle,
                              "VWSD_CONFIG",
                              "VWS_UPM_URI_PREFIX",
                              &string_length,
                              vws_upm_uri_prefix))
        {
            /*Return fail anyway since we need to report error*/
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("VWSD URI prefix  from Config File failed return status %d",ret_status));
            ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
            break;
        }
#endif
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(cfg_handle))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD thread config file close failed return status %d", ret_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                    &f_vwsd_thread,
                    VWSD_CONFIG_FILE,
                    (const char *)&thread_name_buffer[0]))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD InitThreadParam failed return status %d",ret_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }

        ret_status = VWSD_MEM_POOL_AllocateMemory (
                    f_vwsd_thread.stacksize,
                    (void **)&f_vwsd_stack_addr);
        if (VWSD_TASK_STATUS_OK != ret_status)
        {
            VWSD_DIAG_LOG_FATAL(("VWSD_MEM_POOL_AllocateMemory() failed return status %d",ret_status));
            break;
        }
        else
        {
            if(NULL == f_vwsd_stack_addr)
            {
                VWSD_DIAG_LOG_FATAL(("VWSD_MEM_POOL_AllocateMemory() failed f_vwsd_stack_addr: NULL"));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
                break;
            }
            mem_Pool_Alloc = true;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetStack(
                    &f_vwsd_thread,
                    f_vwsd_thread.stacksize,
                    f_vwsd_stack_addr))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD set stack size failed return status %d",ret_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                     &f_vwsd_sytemutil_ctx,
                     (SYSTEMUTIL_CTX_AllocMemFunc) VWSD_MEM_POOL_CtxAllocMem,
                     (SYSTEMUTIL_CTX_FreeMemFunc)  VWSD_MEM_POOL_CtxFreeMem,
                     (SYSTEMUTIL_CTX_PrintMsgFunc) VWSD_CtxPrintLog,
                     (SYSTEMUTIL_CTX_PrintErrFunc) VWSD_CtxPrintError))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD CONTEXT create failed return status %d",ret_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        else
        {
            context_Created = true;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create (
                    &f_vwsd_thread,
                    thread_name_buffer,
                    VWSDTask,
                    NULL,
                    f_vwsd_sytemutil_ctx))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD thread create failed return status %d",ret_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }

        /*If we came here then all above steps were success*/
        ret_status = VWSD_TASK_STATUS_OK;

    }
    while(exit_Condition);

    if (VWSD_TASK_STATUS_OK != ret_status)
    {
        if (context_Created)
        {
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextDestroy(f_vwsd_sytemutil_ctx))
            {
                VWSD_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed return status %d",ret_status));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
        }

        if (mem_Pool_Alloc)
        {
            ret_status = VWSD_MEM_POOL_FreeMemory(&f_vwsd_stack_addr);
            if (ret_status != VWSD_TASK_STATUS_OK)
            {
                VWSD_DIAG_LOG_ERROR(("VWSD_MEM_POOL_FreeMemory failed return status %d",ret_status));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
        }
        if (queue_Created)
        {
            if (SYSTEMITC_OK != SYSTEMITC_API_DeleteEventQueue(&f_vwsd_queue_handle))
            {
                VWSD_DIAG_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed return status %d",ret_status));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
        }

        if (mem_Pool_Created)
        {
            ret_status = VWSD_MEM_POOL_Destroy();
            if (ret_status != VWSD_TASK_STATUS_OK)
            {
                VWSD_DIAG_LOG_ERROR(("VWSD_MEM_POOL_Destroy failed return status %d",ret_status));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
        }

        /*This is a failure case and we cleaned up. The value of return stat may be overwritten
        by calls above. SO again set it to error*/
        ret_status = VWSD_TASK_STATUS_NOT_OK;

    }
    VWSD_DIAG_LOG_INFO(("VWSD thread return status vwsd:%x",ret_status));
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}

/******************************************************************************
 *  Function Name : VWSD_Task_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy resources used by VWSD.
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
VWSD_STATUS VWSD_Task_Destroy (void)
{
	VWSD_STATUS ret_status = VWSD_API_STATUS_NOT_IMPLEMENTED;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_Task_Destroy"));

   /*TODO*/

    VWSD_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

VWSD_STATUS VWSD_MEM_POOL_Create (void)
{
    SYSTEM_STATUS   ret_system_status   = SYSTEM_STATUS_OK;
    VWSD_STATUS      ret_status          = VWSD_TASK_STATUS_OK;
    MEMMAN_API_MemoryPoolHandle * vwsd_mem_pool = NULL;
    SYSTEMCONFIG_HANDLE           cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                      vwsd_pool_size;
    uint32_t                      string_length;
    char                          mempool_name_buffer[VWSD_MAX_CONFIG_LENGTH];
    bool        exit_Condition = false;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_Create"));
    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(VWSD_CONFIG_FILE, &cfg_handle);
        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD Open Config File failed return status 0x%X %lu",ret_system_status,cfg_handle));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        VWSD_DIAG_LOG_INFO(("VWSD SYSTEMCONFIG_OpenFile return status 0x%X %lu",ret_system_status,cfg_handle));

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                            VWSD_UTIL_SECTION_MEMPOOL,
                            VWSD_KEYWORD_POOL_SIZE,
                            &vwsd_pool_size);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            VWSD_DIAG_LOG_FATAL(("VWSD config read pool size failed return status 0x%X",ret_system_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        VWSD_DIAG_LOG_INFO(("VWSD SYSTEMCONFIG_GetIntegerValue VWSD_KEYWORD_POOL_SIZE return status 0x%X size %lu",ret_system_status,vwsd_pool_size));

        string_length = VWSD_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                              VWSD_UTIL_SECTION_MEMPOOL,
                              VWSD_KEYWORD_POOL_NAME,
                              &string_length,
                              &mempool_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            VWSD_DIAG_LOG_FATAL(("VWSD read thread name from Config File failed return status 0x%X",ret_system_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        VWSD_DIAG_LOG_INFO(("VWSD SYSTEMCONFIG_GetIntegerValue VWSD_KEYWORD_POOL_NAME return status 0x%X name %s",ret_system_status,mempool_name_buffer));

        ret_system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            &vwsd_mem_pool,
                            &mempool_name_buffer[0],
                            NULL,
                            vwsd_pool_size);
        if ((MEMMAN_API_STATUS_OK != ret_system_status) || (NULL == vwsd_mem_pool))
        {
            VWSD_DIAG_LOG_FATAL(("VWSD Create Memory Pool failed return status 0x%X",ret_system_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }

        /*If we reached here , it means all previous steps were successful*/
        f_vwsd_pool_handle = vwsd_mem_pool;
        VWSD_DIAG_LOG_INFO(("Have sucessfully created mem pool"));
        ret_status = VWSD_TASK_STATUS_OK;


    }
    while(exit_Condition);

    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_handle)
    {
        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            VWSD_DIAG_LOG_FATAL(("VWSD thread config file close failed return status 0x%X",ret_system_status));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
        }
    }

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);

}

/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_Destroy
 *****************************************************************************/
 /*!
 *  \brief        : destroy mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
VWSD_STATUS VWSD_MEM_POOL_Destroy (void)
{
    SYSTEM_STATUS ret_system_status = SYSTEM_STATUS_OK;
    VWSD_STATUS      ret_status = VWSD_TASK_STATUS_OK;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_Destroy"));
    ret_system_status = MEMMAN_API_MemoryPoolDestroyP(f_vwsd_pool_handle);
    if (MEMMAN_API_STATUS_OK != ret_system_status)
    {
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        VWSD_DIAG_LOG_FATAL(("MEMMAN_API_MemoryPoolDestroyP() failed with status: 0x%08X",ret_status));
    }

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 * \param[out]  :  vwsd_alloc_ptr pointer to pool
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

VWSD_STATUS VWSD_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   vwsd_alloc_ptr)
{
    VWSD_STATUS      ret_status = VWSD_TASK_STATUS_OK;
    bool        exit_Condition = false;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_AllocateMemory"));
    do
    {
        if (NULL == f_vwsd_pool_handle)
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("mem pool handle failed vwsd_alloc_handle:NULL"));
            break;
        }

        *vwsd_alloc_ptr = MEMMAN_API_AllocStaticP(
                        f_vwsd_pool_handle,
                        size_to_allocate);

        if(NULL == *vwsd_alloc_ptr)
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("MEMMAN_API_AllocStaticP() failed "
                                "f_vwsd_pool_handle: 0x%08X size_to_allocate: 0x%08X",
                                f_vwsd_pool_handle, size_to_allocate));
            break;
        }

        ret_status = VWSD_TASK_STATUS_OK;
    }
    while(exit_Condition);

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : VWSD_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : vwsd_alloc_ptr
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

VWSD_STATUS VWSD_MEM_POOL_FreeMemory (void * vwsd_alloc_ptr)
{
    SYSTEM_STATUS                  ret_status = VWSD_TASK_STATUS_NOT_OK;
    bool        exit_Condition = false;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_MEM_POOL_FreeMemory"));
    do
    {
        if (NULL == f_vwsd_pool_handle)
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("vwsd pool handle failed vwsd_alloc_handle:NULL"));
            break;
        }

        if(MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(
                    f_vwsd_pool_handle,
                    vwsd_alloc_ptr))
        {
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            VWSD_DIAG_LOG_FATAL(("MEMMAN_API_FreeStaticP() Failed system_status: 0x%08X",
            ret_status));
        }

        ret_status = VWSD_TASK_STATUS_OK;
    } while(exit_Condition);

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return (ret_status);
}


/******************************************************************************
 *  Function Name : VWSD_CMC_Terminate
 *****************************************************************************/
 /*!
 *  \brief        : Terminate CMC components
 *
 *  \param[in]    : void
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

VWSD_STATUS VWSD_CMC_Terminate(void)
{
    VWSD_STATUS      ret_status = VWSD_TASK_STATUS_OK;
    bool        exit_Condition = false;

    VWSD_DIAG_LOG_FN_ENTRY("VWSD_CMC_Terminate");
    do
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Term())
        {
            VWSD_DIAG_LOG_ERROR(("SYSTEMCONFIG_Term failed"));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Term())
        {
            VWSD_DIAG_LOG_ERROR(("SYSTEMUTIL_XML_Term failed"));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
        {
            VWSD_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Term failed:"));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        if (SYSTEMITC_OK != SYSTEMITC_API_Term())
        {
            VWSD_DIAG_LOG_ERROR(("SYSTEMITC_API_Term failed:"));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
        {
            VWSD_DIAG_LOG_ERROR(("MEMMAN_API_Term failed:"));
            ret_status = VWSD_TASK_STATUS_NOT_OK;
            break;
        }
        /*if we reached here, everything is fine*/
        ret_status = VWSD_TASK_STATUS_OK;
    }while(exit_Condition);
    return (ret_status);
}


/******************************************************************************
 *  Function Name : VWSDTask
 *****************************************************************************/
 /*!
 *  \brief        : Task for VWSD.
 *
 *  \param[in]    : payload if any.
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/

static void* VWSDTask ( void *payload)
{
    SYSTEM_STATUS     ret_system_status = SYSTEM_STATUS_OK;
    VWSD_STATUS        ret_status = VWSD_TASK_STATUS_NOT_OK;
    char              event_payload[VWSD_MAX_PAYLOAD_SIZE]; 
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t         event;
    size_t            payload_size = VWSD_MAX_PAYLOAD_SIZE;
#else
    uint32_t          event;
    uint32_t          payload_size = VWSD_MAX_PAYLOAD_SIZE;
#endif /*ENABLE_LP64_SUPPORT*/

    VWSD_DIAG_LOG_FN_ENTRY(("VWSDTask"));

    /* To Avoid PC Lint Warning */
    payload = payload;

    for(;;)
    {
        VWSD_DIAG_LOG_INFO(("VWSD task pends on event"));

        ret_system_status = SYSTEMITC_API_PendEvent(
        &f_vwsd_queue_handle,SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK != ret_system_status)
        {
            VWSD_DIAG_LOG_INFO(("VWSD Pend on event failed return status %x",ret_status));
        }
        else
        {
            payload_size = VWSD_MAX_PAYLOAD_SIZE;
            ret_system_status = SYSTEMITC_API_ReadEvent(&f_vwsd_queue_handle,
                                &event,
                                &event_payload[0],
                                &payload_size);
            if (SYSTEMITC_OK == ret_system_status)
            {
                if (event != (uint32_t)VWSD_EV_SHUTDOWN_TASK)
                {
                    switch(g_vwsdState)
                    {
                    case VWSD_STATE_STOPPED:
                        ret_status = StopStateEventHandler(event,
                                     &event_payload[0],
                                     payload_size);
                        if (ret_status != VWSD_TASK_STATUS_OK)
                        {
                            VWSD_DIAG_LOG_ERROR(("VWSD STOP STATE HANLDER FAIL ret_status 0x%X event %d",ret_status,event));
                            ret_status = VWSD_TASK_STATUS_NOT_OK;
                        }
                        else
                        {
                            VWSD_DIAG_LOG_INFO(("VWSD STOP STATE success event 0x%X",event));
                            ret_status = VWSD_TASK_STATUS_OK;
                        }
                        break;
                    case VWSD_STATE_RUNNING:
                        ret_status = RunningStateEventHandler(event,
                                     &event_payload[0],
                                    payload_size);
                        if (ret_status != VWSD_TASK_STATUS_OK)
                        {
                            VWSD_DIAG_LOG_ERROR(("VWSD RUNNING STATE HANLDER FAIL ret_status 0x%X event %d",ret_status,event));
                            ret_status = VWSD_TASK_STATUS_NOT_OK;
                        }
                        else
                        {
                            VWSD_DIAG_LOG_INFO(("VWSD RUNNING STATE HANLDER success event 0x%X",event));
                            ret_status = VWSD_TASK_STATUS_OK;
                        }
                        break;
                    default:
                        break;

                    }
                }
                else
                {
                    /*Task shutdown, so desroy service to have cleanup*/
                    VWSD_HandleDestroyService();
                    VWSD_DIAG_LOG_INFO(("VWSDTask getting returned! Task ends"));
                    ret_status = VWSD_TASK_STATUS_OK;
                    break;
                }
            }
            else
            {
                VWSD_DIAG_LOG_INFO(("VWSD Read event failed return status %x",ret_status));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
        }
    }

/*lint -e550*/ /* To avoid PC Lint as, A portion of the program
cannot be reached.*/
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return NULL;
}


/******************************************************************************
 *  Function Name : StopStateEventHandler
 *****************************************************************************/
 /*!
 *  \brief        : Event handler for VWSD Stop State.
 *
 *  \param[in]    : event - Event value.
 *  \param[in]    : event_payload - Event payload.
 *  \param[in]    : payload_size - Event payload size.
 *
 *  \changes      : None
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
static VWSD_STATUS StopStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size )
{
    SYSTEM_STATUS ret_status = VWSD_TASK_STATUS_NOT_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("StopStateEventHandler"));
    VWSD_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                            "0x%08X PayloadSize: 0x%08X",
                            event, event_payload, payload_size));
    /*Note : We will not receive SHUTDOWN event here. It is needs different handling and is done in the task function itself.*/

    /*To avoid lint warning*/
    event_payload = event_payload;
    payload_size  = payload_size;

    switch (event)
    {
        case VWSD_EV_CREATE_SERVICE: /* CQ 1257882 */
            ret_status = VWSD_HandleCreateService();
            /*No need to start protocol VNC here since we will get  UPNP up callback if we register with SSM. We will handle there*/
            if (ret_status != VWSD_SERVICE_STATUS_OK)
            {
                VWSD_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                ret_status = VWSD_TASK_STATUS_NOT_OK;

            }
            else
            {
                VWSD_DIAG_LOG_INFO(("VWSD_HandleCreateService succeeded"));
                ret_status = VWSD_TASK_STATUS_OK;
                g_vwsdState = VWSD_STATE_RUNNING;
            }
            break;

        /*No other event will be handled in STOP state*/
        case VWSD_EV_SSM_UPNP_STATUS:
        case VWSD_EV_DESTROY_SERVICE:
        default :
            VWSD_DIAG_LOG_INFO(("Event 0x%08X is not handled in STOp state",event));
            break;
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
 *  Function Name : RunningStateEventHandler
 *****************************************************************************/
 /*!
 *  \brief        : Event handler for VWSD Running State.
 *
 *  \param[in]    : event - Event value.
 *  \param[in]    : event_payload - Event payload.
 *  \param[in]    : payload_size - Event payload size.
 *
 *  \changes      : None
 *
 *  \return       : VWSD_TASK_STATUS_OK/ VWSD_TASK_STATUS_NOT_OK.
 *
 *****************************************************************************/
static VWSD_STATUS RunningStateEventHandler (
                        uint32_t    event,
                        void *      event_payload,
                        uint32_t    payload_size )
{
    SYSTEM_STATUS ret_status = VWSD_TASK_STATUS_NOT_OK;

    VWSD_DIAG_LOG_FN_ENTRY(("RunningStateEventHandler"));
    VWSD_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                        "0x%08X PayloadSize: 0x%08X",
                        event, event_payload, payload_size));
        /*Note : We will not receive SHUTDOWN event here. It is needs different handling and is done in the task function itself.*/

    switch (event)
    {
        case VWSD_EV_CREATE_SERVICE:/* CQ 1257882 */
            break;
        case VWSD_EV_DESTROY_SERVICE:
            /*No else-if since we can continue to stop service even if VNC stop failed*/
            if (VWSD_SERVICE_STATUS_OK != VWSD_HandleDestroyService())
            {
                VWSD_DIAG_LOG_ERROR(("Event: 0x%08X handling failed",event));
                ret_status = VWSD_TASK_STATUS_NOT_OK;
            }
            else
            {
                VWSD_DIAG_LOG_INFO(("VWSD_HandleDestroyService success"));
                ret_status = VWSD_TASK_STATUS_OK;
                g_vwsdState = VWSD_STATE_STOPPED;
            }
            break;

        case VWSD_EV_SSM_UPNP_STATUS:
			ret_status = VWSD_TASK_STATUS_OK;
            break;


        /* CQ 1296894 */
        case VWSD_EV_START_SERVICE:
            {
                ret_status = VWSD_TASK_STATUS_OK;

                if (VWSD_StartService() != VWSD_SERVICE_STATUS_OK)
                {
                           (void)VWSD_StopService();
                            ret_status = VWSD_TASK_STATUS_NOT_OK;
                }
                else
                {
                    VWSD_DIAG_LOG_ERROR(("Event: 0x%08X handling VWSD_StartService failed !!!",event));
                    ret_status = VWSD_TASK_STATUS_NOT_OK;
                }
            }
            break;

        /* CQ 1296894 */
        case VWSD_EV_STOP_SERVICE:
            {
                ret_status = VWSD_TASK_STATUS_OK;

                if(VWSD_StopService() != VWSD_SERVICE_STATUS_OK)
                {
                    VWSD_DIAG_LOG_ERROR(("Event: 0x%08X handling VWSD_StopService failed !!!",event));
                    ret_status = VWSD_TASK_STATUS_NOT_OK;
                }
            }
            break;

        default :
            break;
    }

    if (ret_status != VWSD_TASK_STATUS_OK)
    {
        VWSD_DIAG_LOG_INFO(("Event: 0x%08X handling failed",event));
    }
    VWSD_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;

}

/******************************************************************************
*  Function Name : VWSD_API_PostEventToVWSD
*****************************************************************************/
/*!
*  \brief          This function shall post event to the VWSD task, which in turn
*                  would call the event handler registered by VWSD during task
*                  create.
*                  This is a synchronous call.
*
*  \param[in]      event - Message event.
*  \param[in]      payload - Payload of the event. This is variable length
*                  parameter size should be specified by payload_size parameter.
*  \param[in]      payload_size - Size of the payload in bytes.
*
*  \return         Returns the status of the request as VWSD_STATUS.
*                  Possible values are
*                     VWSD_TASK_STATUS_OK - Request executed successfully.
*                     VWSD_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            VWSD task was created successfully..
*
*  \post           Middleware shall post event to VWSD task along with
*                  given payload.
*
*****************************************************************************/
SYSTEM_STATUS VWSD_API_PostEventToVWSD (
                    uint32_t    event,
                    void *      payload,
                    uint32_t    payload_size )
{
    VWSD_STATUS return_status = VWSD_TASK_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_PostEventToVWSD"));
    VWSD_DIAG_LOG_INFO(("Event: 0x%08X Payload: "
                            "0x%08X PayloadSize: 0x%08X",
                            event, payload, payload_size));

    ret_system_status = SYSTEMITC_API_PostEvent(
                    &f_vwsd_queue_handle,event,payload,payload_size);

    if (SYSTEMITC_OK != ret_system_status)
    {
        VWSD_DIAG_LOG_FATAL(("VWSD post to event queue failed return status %d",
                            ret_system_status));
        return_status = VWSD_TASK_STATUS_NOT_OK;
    }
    else
    {
        return_status = VWSD_TASK_STATUS_OK;
    }

    VWSD_DIAG_LOG_FN_EXIT((return_status));
    return (return_status);
}

/******************************************************************************
*  Function Name : VWSD_ThreadJoin
*****************************************************************************/
/*!
*  \brief          Thread join call.
*
*  \param[in]      void
*
*  \return         Returns the status of the request as VWSD_STATUS.
*                  Possible values are
*                     VWSD_TASK_STATUS_OK - Request executed successfully.
*                     VWSD_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            VWSD task was created successfully..
*
*  \post           thread ends
*
*****************************************************************************/

VWSD_STATUS VWSD_ThreadJoin(void)
{
    VWSD_STATUS ret_status = VWSD_TASK_STATUS_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_ThreadJoin"));
    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(&f_vwsd_thread,NULL))
    {
        ret_status = VWSD_TASK_STATUS_NOT_OK;
        VWSD_DIAG_LOG_ERROR(("thread join failed"));
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/******************************************************************************
*  Function Name : VWSD_GetVWSDSystemUtilCtx
*****************************************************************************/
/*!
*  \brief          Thread join call.
*
*  \param[in]      void
*
*  \return         Returns the ctx. This is required since while creating document for GetCompatibleUI response, SYSTEMUTIL_XML requires a context.
*
*  \pre            VWSD context was created successfully in init..
*
*  \post           thread ends
*
*****************************************************************************/

SYSTEMUTIL_CTX_Context VWSD_GetVWSDSystemUtilCtx(void)
{
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_GetVWSDSystemUtilCtx"));
    VWSD_DIAG_LOG_FN_EXIT((f_vwsd_sytemutil_ctx));
    return f_vwsd_sytemutil_ctx;
}

/*Below code is for test purpose only. This will be enabled when we build code from pccompile for unit test*/
#ifdef BUILD_UNIT_TEST
VWSD_STATUS Test_StopStateHandler(uint32_t event,void * event_payload,uint32_t payload_size)
{
    return StopStateEventHandler(event,event_payload,payload_size);
}

VWSD_STATUS Test_RunningStateHandler(uint32_t event,void * event_payload,uint32_t payload_size)
{
    return RunningStateEventHandler(event,event_payload,payload_size);
}
#endif

