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
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupm_init.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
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
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"
#ifdef ENABLE_DUPMC
#include "ca_core.h"
#endif
#include "dupm_init.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_http.h"
#include "dupm_prop_listener.h"
#include "dupm_cmdc_agent.h"
#include "dupmc_int.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


/*Defines*/
#define DUPM_MAX_CONFIG_BUFFER_LENGTH      (11)
#define DUPM_REQUEST_MAX_NODES            (10)
#define DUPM_CFG_FILE_SECTION_THREAD       "SYSTEMUTIL_THREAD"
#define DUPM_CFG_FILE_SECTION_MEM          "DUPM_MEM_POOL"
#define DUPM_CFG_FILE_THREAD_NAME          "DUPM_TASK_NAME"
#define DUPM_MEM_POOL_NAME                 "DUPM_MEM"
#define DUPM_CFG_FILE_MEM_POOL_SIZE        "DUPM_MEM_POOL_SIZE"
#define DUPM_CFG_FILE_SECTION_SECURITY_MODE  "HTTP_SECURITY_MODE"


/*Static defines*/
MEMMAN_API_MemoryPoolHandle *f_dupm_memory_pool;
SYSTEMITC_API_QUEUE f_dupm_ev_queue;
SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;
static SYSTEMUTIL_THR_Thread_t f_dupm_thread_hdl;
static uint32_t *f_dupm_stack_addr;
static BOOLEAN dupm_init_status = FALSE;
extern SYSTEMUTIL_DLIST_List_t f_dupm_request_list;

/*Enums*/
typedef enum
{
    DUPM_INIT_LEVEL_NONE,
    DUPM_INIT_LEVEL_CONFIG,
    DUPM_INIT_LEVEL_MEMMAN,
    DUPM_INIT_LEVEL_QUEUE,
    DUPM_INIT_LEVEL_CONTEXT,
    DUPM_INIT_LEVEL_DLIST,
    DUPM_INIT_LEVEL_REQUEST_LIST,
    DUPM_INIT_LEVEL_PROP_LISTENER_MUTEX,
    DUPM_INIT_LEVEL_NW_CLBK_REG,
    DUPM_INIT_LEVEL_SECURITY_MODE,
    DUPM_INIT_LEVEL_RETRY,
    DUPM_INIT_LEVEL_DONE
}DUPM_INIT_LEVEL;

/*******************************************************************************
 *  Function Name : DUPM_MEM_Init
 *  Description   : Initilizes the Memory Manager Interface for DUPM. This also creates
 *                  the memory pool which will be used for all memory requirements for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS DUPM_MEM_Init(void)
{
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE config_file_hdl;
    uint32_t dupm_mem_pool_size = 0;

    /*Initialize the memman module*/
    status = MEMMAN_API_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Get the Memory pool details from DUPM config file*/
        status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&config_file_hdl);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl,DUPM_CFG_FILE_SECTION_MEM,
                                                  "DUPM_MEM_POOL_SIZE",&dupm_mem_pool_size);

            SYSTEMCONFIG_CloseFile(config_file_hdl);
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            /*Create a memory pool for DUPM internal use*/
            status = MEMMAN_API_MemoryPoolCreateP(&f_dupm_memory_pool,DUPM_MEM_POOL_NAME,0,
                                                  NULL,dupm_mem_pool_size,MEMMAN_API_MEMORY_POOL_NO_CHUNK,0);
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            MEMMAN_API_Term();
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_MEM_Term
 *  Description   : Destroys the memory pool created for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DUPM_MEM_Term(void)
{
    /*Destroy the memory pool created for DUPM*/
    MEMMAN_API_MemoryPoolDestroyP(f_dupm_memory_pool);

    /*Term memman instance cretaes for DUPM*/
    MEMMAN_API_Term();
}

/*******************************************************************************
 *  Function Name : DUPM_CreateQueue
 *  Description   : Creates the DUPM Queue
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success Or Failure
 ******************************************************************************/
static SYSTEM_STATUS DUPM_CreateQueue(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMITC_API_Init();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        /*Create the event queue for DUPM*/
        status = SYSTEMITC_API_CreateEventQueue(&f_dupm_ev_queue);

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            SYSTEMITC_API_Term();
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_DestroyQueue
 *  Description   : Destroys the queue created for DUPM task
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DUPM_DestroyQueue(void)
{
    /*Destroy the memory pool created for DUPM*/
    SYSTEMITC_API_DeleteEventQueue(&f_dupm_ev_queue);

    /*Term memman instance cretaes for DUPM*/
    SYSTEMITC_API_Term();
}


/******************************************************************************
 *  Function Name : DUPM_MEM_POOL_AllocateMemory
 *
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static void *DUPM_MEM_POOL_AllocateMemory(uint32_t size_to_allocate)
{
    void *dupm_alloc_ptr = NULL;

    if(f_dupm_memory_pool != NULL)
    {
        dupm_alloc_ptr = MEMMAN_API_AllocStaticP(f_dupm_memory_pool,size_to_allocate);
    }
    return dupm_alloc_ptr;
}


/******************************************************************************
 *  Function Name : DUPM_MEM_POOL_FreeMemory
 *
 *  \brief        : Free memory pool
 *
 *  \param[in]    : dupm_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS DUPM_MEM_POOL_FreeMemory(void *dupm_alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if(f_dupm_memory_pool != NULL)
    {
        status = MEMMAN_API_FreeStaticP(f_dupm_memory_pool,dupm_alloc_ptr);
    }
    return (status);
}

/******************************************************************************
 *  Function Name : DUPM_CtxPrintLog
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int DUPM_CtxPrintLog(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : DUPM_CtxPrintError
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int DUPM_CtxPrintError(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/*******************************************************************************
 *  Function Name : DUPM_CreateSysUtilContext
 *  Description   : Creates the SystemUtil Context for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS DUPM_CreateSysUtilContext(void)
{
    SYSTEM_STATUS status;

    /*Create the event queue for DUPM*/
    status = SYSTEMUTIL_CTX_ContextCreate(&f_dupm_sysutil_context,
                                          DUPM_MEM_POOL_AllocateMemory,
                                          DUPM_MEM_POOL_FreeMemory,
                                          DUPM_CtxPrintLog,
                                          DUPM_CtxPrintError);
    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_DestroySysUtilContext
 *  Description   : Destroys the DUPM system util context
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DUPM_DestroySysUtilContext(void)
{
    /*Create the event queue for DUPM*/
    SYSTEMUTIL_CTX_ContextDestroy(f_dupm_sysutil_context);
}


/******************************************************************************
 *  Function Name : DUPM_CreateTask
 *
 *  \brief        : Create DUPM task and run it.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

static SYSTEM_STATUS DUPM_CreateTask(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS cfg_file_status;
    SYSTEM_STATUS util_thr_status;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    ULONG string_length = DUPM_MAX_CONFIG_BUFFER_LENGTH;
    UBYTE thread_name_buffer[DUPM_MAX_CONFIG_BUFFER_LENGTH] = {0};
    uint32_t **dupm_thr_stack = &f_dupm_stack_addr;
    SYSTEMUTIL_THR_Thread_t *dupm_thread_hdl = &f_dupm_thread_hdl;

    cfg_file_status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&cfg_handle);

    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        cfg_file_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                    DUPM_CFG_FILE_SECTION_THREAD,DUPM_CFG_FILE_THREAD_NAME,
                                    (uint32_t *)&string_length,(char *)thread_name_buffer);
        if(SYSTEM_STATUS_IS_OK(cfg_file_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Thread name: %s",thread_name_buffer));
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Config file open failed"));
    }

    if(SYSTEM_STATUS_IS_OK(cfg_file_status))
    {
        util_thr_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(dupm_thread_hdl,
                                          DUPM_CONFIG_FILE,(const char *)thread_name_buffer);

        if(SYSTEM_STATUS_IS_OK(util_thr_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Thread init done. Thread prio: %d, Thread stacksize: %u",
                                                                        dupm_thread_hdl->prio,dupm_thread_hdl->stacksize));
            *dupm_thr_stack = DUPM_MEM_POOL_AllocateMemory(dupm_thread_hdl->stacksize);
            if(*dupm_thr_stack != NULL)
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Memory allocated for stack"));

                SYSTEMUTIL_THR_SetStack(dupm_thread_hdl,dupm_thread_hdl->stacksize,*dupm_thr_stack);

                util_thr_status = SYSTEMUTIL_THR_Create(dupm_thread_hdl,
                            (const char *)thread_name_buffer,DUPM_Task,NULL,f_dupm_sysutil_context);

                if(SYSTEM_STATUS_IS_OK(util_thr_status))
                {
                    status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Thread creation failed"));
                    /*Free the memory allocated for stack size*/
                    DUPM_MEM_POOL_FreeMemory(*dupm_thr_stack);
                }
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Memory not allocated for stack"));
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_CreateTask","Thread handle not intialized"));
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_Init
 *  Description   : Initializes DUPM and communicates with DUPM Client to establish
 *                  contact with UPM server
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_DListInit(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_DLIST_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_DListTerm
 *  Description   : Terminates the Dlist created for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_DListTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_ConfigInit
 *  Description   : Initializes Systemconfig for DUPM use
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
static SYSTEM_STATUS DUPM_ConfigInit(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMCONFIG_Init();

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_ConfigTerm
 *  Description   : Terminates Systemconfig for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_ConfigTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMCONFIG_Term();

    return status;
}

/*******************************************************************************
 *  Function Name : DUPM_GetInitStatus
 *  Description   : Gets the intialization status for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : TRUE => If intialized else FALSE
 ******************************************************************************/
BOOLEAN DUPM_GetInitStatus()
{
    return dupm_init_status;
}

/*******************************************************************************
 *  Function Name : DUPM_SetInitStatus
 *  Description   : Sets the intialization status for DUPM
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DUPM_SetInitStatus(BOOLEAN init_status)
{
    dupm_init_status = init_status;
}

/*******************************************************************************
 *  Function Name : DUPM_Term
 *  Description   : Terminates DUPM
 *
 *  Parameters    : [in] init_level => Initialization level
 *                  [in] nw_cb_handle => Network callback handle
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DUPM_Term(DUPM_INIT_LEVEL init_level,ULONG nw_cb_handle)
{
    switch(init_level)
    {
#ifdef ENABLE_DUPMC
        case DUPM_INIT_LEVEL_RETRY:
            DUPMCRetryTimerInfoDestroy();
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_SECURITY_MODE:
            DUPMCSACStatusMutexDestroy();
             /*lint -fallthrough */
        case DUPM_INIT_LEVEL_NW_CLBK_REG:
            NUUnregisterIPStatusNotification(nw_cb_handle);
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_PROP_LISTENER_MUTEX:
            DUPMPropChangeListenerMutexDestroy();
            /*lint -fallthrough */
#endif
        case DUPM_INIT_LEVEL_REQUEST_LIST:
            SYSTEMUTIL_DLIST_Destroy(f_dupm_request_list);
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_DLIST:
            DUPM_DListTerm();
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_CONTEXT:
            DUPM_DestroySysUtilContext();
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_QUEUE:
            DUPM_DestroyQueue();
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_MEMMAN:
            DUPM_MEM_Term();
            /*lint -fallthrough */
        case DUPM_INIT_LEVEL_CONFIG:
            DUPM_ConfigTerm();
            /*lint -fallthrough */
        default:
            break;
    }
}

#ifdef ENABLE_DUPMC
/*******************************************************************************
 *  Function Name : DUPM_SetupSACModeFromConfigFile
 *  Description   : Read security mode from dupm.cfg and creates mutex
 *                  
 *  Parameters    : None
 *  Returns       : None
 ******************************************************************************/
static STATUS DUPM_SetupSACModeFromConfigFile(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS return_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_file_hdl = 0;
    uint32_t mode = 0;

    status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&config_file_hdl);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMCONFIG_GetIntegerValue(config_file_hdl, DUPM_CFG_FILE_SECTION_SECURITY_MODE,
                                  "HTTP_SECURITY_MODE", &mode);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (TRUE == DUPMC_IsValidSecurityMode(mode))
            {
                DUPM_SetSecurityMode(mode);
                if (HTTP_API_SECURITY_MODE_CLEAR_SCHEME != mode)
                {
                    status = DUPMCSACStatusMutexInit();
                    if (!SYSTEM_STATUS_IS_OK(status))
                        return_status = SYSTEM_STATUS_NOT_OK;
                }
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSACModeFromConfigFile","Invalid security mode"));
                return_status = SYSTEM_STATUS_NOT_OK;
            }
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSACModeFromConfigFile"," mode : %d",mode));
        }

        SYSTEMCONFIG_CloseFile(config_file_hdl);
    }
    else
    {
        return_status = SYSTEM_STATUS_NOT_OK;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSACModeFromConfigFile","Config file open failed"));
    }

    return return_status;
}


/*******************************************************************************
 *  Function Name : DUPM_SetupProvInfoConfigParams
 *  Description   : Read prov info config from dupm.cfg
 *
 *  Parameters    : None
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS DUPM_SetupProvInfoConfigParams(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS return_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = 0;
    DUPM_PROV_INFO_VERSION prov_info_version = DUPM_PROV_INFO_VER_UNDEF;
    DUPM_API_PROVISION_INFO_TYPE prov_info_type = DUPM_API_PROVISION_INFO_TYPE_UNDEF;

    status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&cfg_handle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"PROV_INFO_CONFIG","PROV_INFO_VERSION",
                                              (DUPM_PROV_INFO_VERSION *)&prov_info_version);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetProvInfoVersion(prov_info_version);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupProvInfoConfigParams"," prov_info_version : %u", prov_info_version));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupProvInfoConfigParams"," failed reading prov_info_version value"));
            return_status = SYSTEM_STATUS_OK;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"PROV_INFO_CONFIG","PROV_INFO_TYPE",
                                              (DUPM_API_PROVISION_INFO_TYPE *)&prov_info_type);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetProvInfoType((USHORT)prov_info_type);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupProvInfoConfigParams"," prov_info_type : %u", prov_info_type));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupProvInfoConfigParams"," failed reading prov_info_type value"));
            return_status = SYSTEM_STATUS_OK;
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        return_status = SYSTEM_STATUS_NOT_OK;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupProvInfoConfigParams","Config file open failed"));
    }

    return return_status;
}


/*******************************************************************************
 *  Function Name : DUPM_SetupSSLConfigParams
 *  Description   : Read SSL configurations from dupm.cfg
 *
 *  Parameters    : None
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS DUPM_SetupSSLConfigParams(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS return_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = 0;
    uint32_t ssl_version = 0;
    uint32_t host_header_length = DUPM_MAX_HOST_HEADER_LENGTH-1;
    uint32_t ssl_certificate_path_length = DUPM_SSL_CERTIFICATE_PATH_LENGTH-1;
    uint32_t ssl_cipher_list_length = DUPM_SSL_CERTIFICATE_PATH_LENGTH-1;
    uint8_t host_header[DUPM_MAX_HOST_HEADER_LENGTH] = {0};
    uint8_t ssl_certificate_path[DUPM_SSL_CERTIFICATE_PATH_LENGTH] = {0};
    uint8_t ssl_cipher_list[DUPM_SSL_CERTIFICATE_PATH_LENGTH] = {0};

    status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&cfg_handle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMCONFIG_GetStringValue(cfg_handle,"SSL_INFO","HOST_HEADER",&host_header_length,
                                         host_header);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetHostHeader(host_header);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," host header : %s ", host_header));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," failed reading host header"));
            return_status = SYSTEM_STATUS_OK;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"SSL_INFO","SSL_VERSION", (uint32_t *)&ssl_version);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetSSLVersion(ssl_version);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," SSL_VERSION : %u", ssl_version));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," failed reading ssl_version value"));
            return_status = SYSTEM_STATUS_OK;
        }

        status = SYSTEMCONFIG_GetStringValue(cfg_handle, "SSL_INFO","SSL_CERTIFICATE_PATH", &ssl_certificate_path_length,
                                         ssl_certificate_path);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetSSLCertPath(ssl_certificate_path);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," ssl_certificate_path : %s ", ssl_certificate_path));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," failed reading ssl_certificate_path"));
            return_status = SYSTEM_STATUS_OK;
        }

        status = SYSTEMCONFIG_GetStringValue(cfg_handle, "SSL_INFO","SSL_CIPHER_LIST", &ssl_cipher_list_length,
                                         ssl_cipher_list);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetSSLCipherList(ssl_cipher_list);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," ssl_cipher_list : %s ", ssl_cipher_list));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams"," failed reading ssl_cipher_list"));
            return_status = SYSTEM_STATUS_OK;
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        return_status = SYSTEM_STATUS_NOT_OK;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupSSLConfigParams","Config file open failed"));
    }

    return return_status;
}


/*******************************************************************************
 *  Function Name : DUPM_SetupRetryOpFromConfigFile
 *  Description   : Read retry config from dupm.cfg
 *  Parameters    : None
 *  Returns       : None
 ******************************************************************************/
static STATUS DUPM_SetupRetryOpFromConfigFile(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    SYSTEM_STATUS return_status = SYSTEM_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_handle = 0;
    BOOLEAN polling_enabled = FALSE;
    uint32_t timer_interval = 0;

    status = SYSTEMCONFIG_OpenFile(DUPM_CONFIG_FILE,&cfg_handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMCONFIG_GetBooleanValue(cfg_handle,"PROPINFO_RETRY_TIMER","POLLING_ENABLED",
                                              (bool *)&polling_enabled);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetPollingEnabled(polling_enabled);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," polling_enabled : %u", polling_enabled));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," failed reading polling enabled value"));
            return_status = SYSTEM_STATUS_NOT_OK;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"PROPINFO_RETRY_TIMER","POLLING_TIMER_INTERVAL",
                                         &timer_interval);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetPollingTimerInterval(timer_interval);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," polling_timer_interval : %u msec", timer_interval));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," failed reading polling timer value"));
            return_status = SYSTEM_STATUS_NOT_OK;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"PROPINFO_RETRY_TIMER","RETRY_TIMER_INTERVAL",
                                         &timer_interval);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetRetryTimerInterval(timer_interval);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," retry_timer_interval : %u msec", timer_interval));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," failed reading retry timer value"));
            return_status = SYSTEM_STATUS_NOT_OK;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,"PROPINFO_RETRY_TIMER","TRIGGER_CACHE_TIMER_INTERVAL",
                                         &timer_interval);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            DUPM_SetTriggerCacheTimerInterval(timer_interval);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," TRIGGER_CACHE_TIMER_INTERVAL : %u msec", timer_interval));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile"," failed reading polling timer value"));
            return_status = SYSTEM_STATUS_OK;
        }

        SYSTEMCONFIG_CloseFile(cfg_handle);
    }
    else
    {
        return_status = SYSTEM_STATUS_NOT_OK;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SetupRetryOpFromConfigFile","Config file open failed"));
    }

    return return_status;
}
#endif /* ENABLE_DUPMC */

/*******************************************************************************
 *  Function Name : DUPM_Init
 *  Description   : Initializes DUPM by intializing components required for
 *                  DUPM functionality and creates the DUPM Queue and Thread.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void DUPM_Init()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    ULONG nw_cb_handle;
    DUPM_INIT_LEVEL init_level = DUPM_INIT_LEVEL_NONE;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_Init","Initializing DUPM"));

    do
    {
        /*First initialize the system config, as the confugration values need to be
          read from config file*/
        status = DUPM_ConfigInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_CONFIG);

        /*Initialize DUPM memory pool*/
        status = DUPM_MEM_Init();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_MEMMAN);

        /*Cretae the queue used for DUPM Task*/
        status = DUPM_CreateQueue();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_QUEUE);

        /*Create a system util context*/
        status = DUPM_CreateSysUtilContext();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_CONTEXT);

        /*Initialise Dlist*/
        status = DUPM_DListInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_DLIST);

        /*Create the DUPM request list. This is required irrespective of which client is enabled*/
        status = SYSTEMUTIL_DLIST_Create(&f_dupm_request_list,f_dupm_sysutil_context,DUPM_REQUEST_MAX_NODES);
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_REQUEST_LIST);

#ifdef ENABLE_DUPMC
        status = DUPMPropChangeListenerMutexInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_PROP_LISTENER_MUTEX);

        status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0,DUPMNetworkCB,&nw_cb_handle);
        CHECK_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPM_INIT_LEVEL_NW_CLBK_REG);

        status = DUPM_SetupSACModeFromConfigFile();
        CHECK_STATUS_AND_UPDATE_LEVEL(status, init_level, DUPM_INIT_LEVEL_SECURITY_MODE);

        status = DUPM_SetupRetryOpFromConfigFile();
        CHECK_STATUS_AND_UPDATE_LEVEL(status, init_level, DUPM_INIT_LEVEL_RETRY);

        status = DUPM_SetupProvInfoConfigParams();
        CHECK_STATUS_AND_UPDATE_LEVEL(status, init_level, DUPM_INIT_LEVEL_RETRY);

        status = DUPM_SetupSSLConfigParams();
        CHECK_STATUS_AND_UPDATE_LEVEL(status, init_level, DUPM_INIT_LEVEL_RETRY);
#endif
        /*Create DUPM Task*/
        status = DUPM_CreateTask();
        if(status == SYSTEM_STATUS_OK)
        {
            DUPM_SetInitStatus(TRUE);
            init_level = DUPM_INIT_LEVEL_DONE;
        }
    }while(false);

    if(init_level != DUPM_INIT_LEVEL_DONE)
    {
        /*If status is not OK, something has gone wrong in intialization.
          Terminating the components which were successfully initialized*/
        DUPM_Term(init_level,nw_cb_handle);
        DUPM_SetInitStatus(FALSE);
    }
    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_Init","Init status: %X, init level: %d",status,init_level));
}

#ifdef ENABLE_DUPMC
/*Handle SAC notification if secuity mode configured as  HTTP_API_SECURITY_MODE_DRM_SCHEME*/
void DUPM_SACStatusNotification(ULONG sac_status)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PL_DUPM_TASK_MSG msg;

    if (HTTP_API_SECURITY_MODE_CLEAR_SCHEME != DUPM_GetSecurityMode())
    {
        switch ((SAC_STATUS)sac_status)
        {
            case SAC_STATUS_OK:
            msg.event = DUPM_EV_SAC_UP;
            break;
            default:
            msg.event = DUPM_EV_SAC_DOWN;
            break;
        }

        msg.payload = NULL;

        sys_status = DUPM_PostEvent(&msg);

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_SACStatusNotification","DUPM_PostEvent Successful"));
        }
    }
}
#endif /* ENABLE_DUPMC */

