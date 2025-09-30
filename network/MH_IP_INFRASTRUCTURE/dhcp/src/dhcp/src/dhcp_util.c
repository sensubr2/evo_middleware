/*
   Copyright (c) NDS Limited 2010-2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
/*
 * dhcp_util.c is for dhcp internal functions that are not made using iscdhcp functions.
 */


#include <dhcp_api.h>
#include <dhcp_int.h>
#include <dhcp_iscdhcp.h>
#include <string.h>
#include <system_common.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <systemutil_handle.h>
#include <systemutil_dlist.h>
#include <systemutil_hash_md5.h>
#include <systemconfig.h>
#include <systemtime.h>
#include <memman_api.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <diag_log.h>


#include "memman.h"

/***************************** Global variables ********************************/
DHCP_Config_t g_dhcp_config;
MEMMAN_API_MemoryPoolHandle * g_DHCP_mem_pool = NULL;
SYSTEMUTIL_CTX_Context g_DHCP_context;
SYSTEMUTIL_THR_Thread_t g_dhcp_main_thread;
DIAG_LOG_uiSegmentId_t g_DHCP_diag_seg = DIAG_LOG_INVALID_SEGMENTID;
DIAG_LOG_uiSegmentId_t g_ISCDHCP_diag_seg = DIAG_LOG_INVALID_SEGMENTID;
int32_t g_StepLevelApiInitialised = 0;
SYSTEMUTIL_THR_Mutex_t apiToken = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
SYSTEMUTIL_DLIST_List_t g_If_Conf_List = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
SYSTEMUTIL_DLIST_List_t g_ofilter_List = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
SYSTEMUTIL_DLIST_List_t g_cb_usrdata_List = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

int dispatch_read_fd = -1 ;
int dispatch_write_fd = -1 ;

/******************************** static vars **********************************/
static SYSTEMUTIL_THR_Mutex_t cb_usr_ctx_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/************************** static function declarations***********************/
static int32_t DHCP_SU_ofilter_list_lookup(const void *data,
        const void *key);

static int DHCP_add_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_add);

static DHCP_cb_usrdata_t *DHCP_find_full_match_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_check);

static DHCP_cb_usrdata_t *DHCP_lookup_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_look);

static SYSTEM_STATUS DHCP_create_cb_usrdata(const char           ifName[IF_NAMESIZE],
        int                  family,
        DHCP_NotifyCb        dhcpNotifyCb,
        void               * userContext,
        bool                 notifRequired,
        DHCP_cb_usrdata_t ** cb_usrdata_ret);

static void DHCP_destroy_cb_usrdata(DHCP_cb_usrdata_t ** cb_usrdata_to_destroy);

static int32_t DHCP_SU_cb_usrdata_list_lookup(const void *data,
        const void *key);

static int32_t DHCP_SU_cb_usrdata_list_lookup_full_check(const void *data,
        const void *key);

static void DHCP_terminate_dispatch(void);

static SYSTEM_STATUS DHCP_Empty_Lists(void);

/****************************Functions implementations **************************/
SYSTEM_STATUS DHCP_Read_Config(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t buffer_len = MEMMAN_API_MAX_POOL_NAME_LEN;

    DIAG_DECLARE_FUNCTION("DHCP_Read_Config");

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_OpenFile(DHCP_COMPONENT_CONFIG_FILE_NAME,
                        &config_handle))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "MEMORY_CONFIGURATION",
                            "POOL_FLAGS_DHCP",
                            &g_dhcp_config.memory_pool_flags))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("POOL_FLAGS_DHCP : %u",g_dhcp_config.memory_pool_flags));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "MEMORY_CONFIGURATION",
                            "POOL_SIZE_DHCP",
                            &g_dhcp_config.memory_pool_size))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("POOL_SIZE_DHCP : %u",g_dhcp_config.memory_pool_size));
        }

        buffer_len = MEMMAN_API_MAX_POOL_NAME_LEN;
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetStringValue(config_handle,
                            "MEMORY_CONFIGURATION",
                            "POOL_NAME_DHCP",
                            &buffer_len,
                            g_dhcp_config.memory_pool_name))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetStringValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("POOL_NAME_DHCP : %s",g_dhcp_config.memory_pool_name));
        }

        buffer_len = MEMMAN_API_MAX_POOL_NAME_LEN;
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetStringValue(config_handle,
                            "SYSTEMUTIL_THREAD",
                            "DHCP_DISPATCHER_THREAD_NAME",
                            &buffer_len,
                            g_dhcp_config.dispatch_thread_name))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetStringValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("DHCP_DISPATCHER_THREAD_NAME : %s",g_dhcp_config.dispatch_thread_name));
        }

        buffer_len = MEMMAN_API_MAX_POOL_NAME_LEN;
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetStringValue(config_handle,
                            "SYSTEMUTIL_THREAD",
                            "DHCP_SYSINIT_THREAD_NAME",
                            &buffer_len,
                            g_dhcp_config.sysinit_thread_name))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetStringValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("DHCP_SYSINIT_THREAD_NAME : %s",g_dhcp_config.sysinit_thread_name));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "TIMEOUT",
                            &g_dhcp_config.timeout))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("TIMEOUT : %u",g_dhcp_config.timeout));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "SELECT_INTERVAL",
                            &g_dhcp_config.select_interval))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("SELECT_INTERVAL : %u",g_dhcp_config.select_interval));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "REBOOT_TIMEOUT",
                            &g_dhcp_config.reboot_timeout))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("REBOOT_TIMEOUT : %u",g_dhcp_config.reboot_timeout));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "RETRY_INTERVAL",
                            &g_dhcp_config.retry_interval))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("RETRY_INTERVAL : %u",g_dhcp_config.retry_interval));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "BACKOFF_CUTOFF",
                            &g_dhcp_config.backoff_cutoff))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("BACKOFF_CUTOFF : %u",g_dhcp_config.backoff_cutoff));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "INITIAL_INTERVAL",
                            &g_dhcp_config.initial_interval))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("INITIAL_INTERVAL : %u",g_dhcp_config.initial_interval));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "REQUESTED_LEASE",
                            &g_dhcp_config.requested_lease))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("REQUESTED_LEASE : %u",g_dhcp_config.requested_lease));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "ISCDHCP",
                            "INITIAL_DELAY",
                            &g_dhcp_config.initial_delay))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("INITIAL_DELAY : %u",g_dhcp_config.initial_delay));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                            "DHCP",
                            "GETOPTION_TIMEOUT",
                            &g_dhcp_config.getoption_timeout))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
        else
        {
            DHCP_DIAG_LOG_INFO(("GETOPTION_TIMEOUT : %u",g_dhcp_config.getoption_timeout));
        }

        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_CloseFile(config_handle))))
        {
            DHCP_DIAG_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Memory(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS memman_status;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Memory");

    memman_status = MEMMAN_Init();
    if(!SYSTEM_STATUS_IS_OK(memman_status))
    {
        DHCP_DIAG_LOG_ERROR(("MEMMAN_Init failed, status : %#x",memman_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else
    {
        memman_status = MEMMAN_API_MemoryPoolCreateP(&g_DHCP_mem_pool,
                g_dhcp_config.memory_pool_name,
                g_dhcp_config.memory_pool_flags,
                NULL,
                g_dhcp_config.memory_pool_size,
                MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                0U);

        if (!SYSTEM_STATUS_IS_OK(memman_status))
        {
            if (memman_status != MEMMAN_API_STATUS_POOL_EXISTS)
            {
                /* FAILURE (other error code) */
                DHCP_DIAG_LOG_ERROR(("MEMMAN_API_MemoryPoolCreateP failed, status : %#x",memman_status));
                ret_status = DHCP_STATUS_ERR_INTERNAL;
            }
        }
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Traces(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Traces");

    l_status = DIAG_LOG_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("DIAG_LOG_Init failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else
    {
        /* Register DHCP wrapper diag segment */
        l_status = DIAG_LOG_RegisterTraceSegment(DHCP_DIAG_NAME,
                (uint32_t)strlen(DHCP_DIAG_NAME),
                NULL,
                (DIAG_LOG_uiSegmentId_t*)&g_DHCP_diag_seg);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DHCP_DIAG_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }

        (void)DIAG_LOG_FormatTraceSegment(g_DHCP_diag_seg,
                "",
                "",
                " %p %t %T %f@%m %l");

        /* Register ISCDHCP opensource diag segment */
        l_status = DIAG_LOG_RegisterTraceSegment(ISCDHCP_DIAG_NAME,
                (uint32_t)strlen(ISCDHCP_DIAG_NAME),
                NULL,
                (DIAG_LOG_uiSegmentId_t*)&g_ISCDHCP_diag_seg);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DHCP_DIAG_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed, status : %#x",l_status));
            ret_status = DHCP_STATUS_ERR_INTERNAL;
        }

        (void)DIAG_LOG_FormatTraceSegment(g_ISCDHCP_diag_seg,
                "",
                "",
                " %p %t %T %f@%m %l");
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Thread(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Thread");

    l_status = SYSTEMUTIL_THR_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_dhcp_main_thread,
                        DHCP_COMPONENT_CONFIG_FILE_NAME,
                        g_dhcp_config.dispatch_thread_name))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_SetDetachState(&g_dhcp_main_thread,
                        SYSTEMUTIL_THR_STATE_JOINABLE))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Create(&g_dhcp_main_thread,
                        g_dhcp_config.dispatch_thread_name,
                        (dhcp_thread_routine_t)iscdhcp_main_thread_routine,
                        NULL,
                        g_DHCP_context))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Create failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else
    {
        /* Misra */
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Context(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Context");

    l_status = SYSTEMUTIL_CTX_ContextCreate(&g_DHCP_context,
            DHCP_CTX_malloc,
            DHCP_CTX_free,
            DHCP_CTX_printMsg,
            DHCP_CTX_printErr);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Time(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Time");

    l_status = SYSTEMTIME_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMTIME_Init failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Dlist(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Dlist");

    l_status = SYSTEMUTIL_DLIST_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&g_If_Conf_List,
                        g_DHCP_context,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&g_ofilter_List,
                        g_DHCP_context,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&g_cb_usrdata_List,
                        g_DHCP_context,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX))))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }
    else
    {
        /* Misra */
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_MD5(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_MD5");

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Init())))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Init failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Initialise_Iscdhcp(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_ERR_INTERNAL;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("DHCP_Initialise_Iscdhcp");

    ret = mkfifo(_PATH_DHCLIENT_SERVICE, (S_IWUSR|S_IRUSR));
    if ((ret == 0)
            || (errno == EEXIST))
    {
        dispatch_write_fd = open(_PATH_DHCLIENT_SERVICE, (O_NONBLOCK | O_RDWR));
        if (dispatch_write_fd < 0)
        {
            DHCP_DIAG_LOG_ERROR(("Failed to open writing dispatch fifo"));
        }
        else if(0 > (dispatch_read_fd = open(_PATH_DHCLIENT_SERVICE, (O_NONBLOCK | O_RDONLY))))
        {
            DHCP_DIAG_LOG_ERROR(("Failed to open reading dispatch fifo"));
        }
        else
        {
            ret_status = DHCP_STATUS_OK;
        }
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Memory(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Memory");

    l_status = MEMMAN_API_MemoryPoolDestroyP(g_DHCP_mem_pool);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = MEMMAN_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("MEMMAN_API_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Traces(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Traces");

    /* Unregister diag segment for DHCP wrapper */
    l_status = DIAG_LOG_UnregisterTraceSegment(g_DHCP_diag_seg);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    /* Unregister diag segment for ISCDHCP open source */
    l_status = DIAG_LOG_UnregisterTraceSegment(g_ISCDHCP_diag_seg);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = DIAG_LOG_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("DIAG_LOG_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Thread(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;
    int thread_return = -1;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Thread");

    DHCP_terminate_dispatch();

    l_status = SYSTEMUTIL_THR_Join(&g_dhcp_main_thread,
            (void *)&thread_return);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Join failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = SYSTEMUTIL_THR_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Context(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Context");

    (void)ret_status;

    l_status = SYSTEMUTIL_CTX_ContextDestroy(g_DHCP_context);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Time(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Time");

    l_status = SYSTEMTIME_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMTIME_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Dlist(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Dlist");

    l_status = DHCP_Empty_Lists();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("DHCP_Empty_Lists failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = SYSTEMUTIL_DLIST_Destroy(g_If_Conf_List);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = SYSTEMUTIL_DLIST_Destroy(g_ofilter_List);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    l_status = SYSTEMUTIL_DLIST_Destroy(g_cb_usrdata_List);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Term())))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_MD5(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_MD5");

    l_status = SYSTEMUTIL_HASH_MD5_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Term failed, status : %#x",l_status));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

SYSTEM_STATUS DHCP_Terminate_Iscdhcp(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_Terminate_Iscdhcp");

    if (close(dispatch_write_fd) != 0)
    {
        DHCP_DIAG_LOG_ERROR(("failed to close dispatch writing fd"));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    if (close(dispatch_read_fd) != 0)
    {
        DHCP_DIAG_LOG_ERROR(("failed to close dispatch reading fd"));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    if (unlink(_PATH_DHCLIENT_SERVICE) != 0)
    {
        DHCP_DIAG_LOG_ERROR(("failed to unlink dispach fifo"));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    if(DHCP_clean_iscdhcp_resources() != 0)
    {
        DHCP_DIAG_LOG_ERROR(("failed to destroy some iscdhcp resources"));
        ret_status = DHCP_STATUS_ERR_INTERNAL;
    }

    return ret_status;
}

/* due to issue related to CQ165201, DHCP_API_Init is splitted in 2 levels
 * first level contains instances of the survival kit of DHCP (MEMMAN, DIAG,SYSTEMUTIL )
 * that will block anywhere if they are not correctly initialised.
 * second level contains DHCP-related structures and functionnalities, that will not block
 * other components in the SYSINIT process.
 *
 */
SYSTEM_STATUS DHCP_First_Level_Init(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("DHCP_First_Level_Init"));

    (void)SYSTEMUTIL_THR_MutexLock(&apiToken);

    if (1 <= g_StepLevelApiInitialised)
    {
        DHCP_DIAG_LOG_INFO(("DHCP_First_Level_Init already called\n"));
    }
    else
    {
        DHCP_DIAG_LOG_INFO(("Initiating stage 1 ..."));

        dispatch_read_fd = -1;
        dispatch_write_fd = -1;
        g_DHCP_mem_pool = NULL;
        g_DHCP_context = NULL;

        ret_status = DHCP_Initialise_Traces();
        if(!SYSTEM_STATUS_IS_OK(ret_status))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Traces failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Read_Config())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Read_Config failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Memory())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Memory failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Time())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Time failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Context())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Context failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Dlist())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Dlist failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_MD5())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_MD5 failed  (status : %#x)",ret_status));
        }
        else
        {
            g_StepLevelApiInitialised = 1;

            /* Misra */
        }
    }

    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        g_StepLevelApiInitialised = 0;

        DHCP_DIAG_LOG_FATAL(("DHCP_First_Level_Init failed: %s\n", DHCP_StatusToText(ret_status)));

        (void)DHCP_Terminate_MD5();

        (void)DHCP_Terminate_Dlist();

        (void)DHCP_Terminate_Context();

        (void)DHCP_Terminate_Time();

        (void)DHCP_Terminate_Memory();

        (void)DHCP_Terminate_Traces();

        g_DHCP_context = NULL;
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&apiToken);

    return ret_status;
}

/* due to issue related to CQ165201, DHCP_API_Init is splitted in 2 levels
 * first level contains instances of the survival kit of DHCP (MEMMAN, DIAG,SYSTEMUTIL )
 * that will block anywhere if they are not correctly initialised.
 * second level contains DHCP-related structures and functionnalities, that will not block
 * other components in the SYSINIT process.
 *
 */
SYSTEM_STATUS DHCP_Second_Level_Init(void)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_API_Init"));

    (void) SYSTEMUTIL_THR_MutexLock(&apiToken);

    if (2 <= g_StepLevelApiInitialised)
    {
        g_StepLevelApiInitialised++;
    }
    else if( 0 >= g_StepLevelApiInitialised)
    {
        DHCP_DIAG_LOG_INFO(("DHCP_First_Init() was not previously called\n"));
    }
    else
    {
        DHCP_DIAG_LOG_INFO(("Initiating stage 2 ..."));

        if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Iscdhcp())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Lighttpd failed  (status : %#x)",ret_status));
        }
        else if(!SYSTEM_STATUS_IS_OK((ret_status = DHCP_Initialise_Thread())))
        {
            DHCP_DIAG_LOG_FATAL(("DHCP_Initialise_Thread failed  (status : %#x)",ret_status));
        }
        else
        {
            g_StepLevelApiInitialised = 2;
        }
    }

    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        DHCP_DIAG_LOG_FATAL(("DHCP_Second_Level_Init failed: %s\n", DHCP_StatusToText(ret_status)));

        (void)DHCP_Terminate_Thread();

        (void)DHCP_Terminate_Iscdhcp();
    }

    (void) SYSTEMUTIL_THR_MutexUnlock(&apiToken);

    DHCP_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/**
 * @brief SYSTEMUTIL Thread malloc
 */
void * DHCP_CTX_malloc (uint32_t size)
{
    return MEMMAN_API_AllocStaticP(g_DHCP_mem_pool, size);
}


/**
 * @brief SYSTEMUTIL Thread free
 */
SYSTEM_STATUS DHCP_CTX_free (void * ptr)
{
    return MEMMAN_API_FreeStaticP(g_DHCP_mem_pool, ptr);
}

/**
 * @brief SYSTEMUTIL Thread print messages
 */
int DHCP_CTX_printMsg (char *msg)
{
    return printf("[Info] %s\n",msg);
}

/**
 * @brief SYSTEMUTIL Thread print errors
 */
int DHCP_CTX_printErr (char *msg)
{
    return printf("[Err] %s\n",msg);
}

/*
 * The field ip of the ofilter is not filled here as there may be
 * no interfaces referenced by the opensource at this time.
 * The association will be done when a negociation is started.
 * TODO : Be able to update an existing filter.
 */
SYSTEM_STATUS DHCP_filter_set(const char    interfaceName[IF_NAMESIZE],
        DHCP_OptionCodes_e   optionCode,
        const uint8_t      * filterValue,
        uint8_t              length,
        int                family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_option_filter_t * ofilter_ref = NULL;
    DHCP_option_filter_t * ofilter_found = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_filter_set");

    /* Allocate a ofilter and initialize it */
    ofilter_ref = DHCP_CTX_malloc(sizeof(DHCP_option_filter_t));
    if(NULL == ofilter_ref)
    {
        ret_status = DHCP_STATUS_ERR_NO_MEMORY;
        goto end;
    }

    (void)memset(ofilter_ref,
            0,
            sizeof(DHCP_option_filter_t));
    (void)strncpy(ofilter_ref->if_name,
            interfaceName,
            sizeof(ofilter_ref->if_name));

    ofilter_ref->family = family;

    /* Look in the ofilter list */
    (void)DHCP_lookup_ofilter(ofilter_ref,
            &ofilter_found);
    if(NULL != ofilter_found)
    {
        (void)DHCP_CTX_free(ofilter_ref);
        ofilter_ref = ofilter_found;
    }

    if(DHCP_OFILTER_MAX > ofilter_ref->nb_elem)
    {
        DHCP_DIAG_LOG_INFO(("nb_elem %x", ofilter_ref->nb_elem));

        ofilter_ref->options[ofilter_ref->nb_elem].optionValue = (uint8_t*)DHCP_CTX_malloc(length * sizeof(char));
        if(NULL == ofilter_ref->options[ofilter_ref->nb_elem].optionValue)
        {
            DHCP_DIAG_LOG_ERROR(("Unable to allocate memory (%ub)", length * sizeof(char)));
            ret_status = DHCP_STATUS_ERR_NO_MEMORY;
            goto end;
        }
        (void)memcpy(ofilter_ref->options[ofilter_ref->nb_elem].optionValue,
                    filterValue,
                length);
        ofilter_ref->options[ofilter_ref->nb_elem].optionValueLength = length;
        ofilter_ref->options[ofilter_ref->nb_elem].optionCode = (char)optionCode;

        /* display what it is stored. */
        dump_raw(   (const unsigned char *)&ofilter_ref->options[ofilter_ref->nb_elem].optionValue,
                    ofilter_ref->options[ofilter_ref->nb_elem].optionValueLength);

        if(NULL == ofilter_found)
        {
            /* The ofilter has now to be appended to the list */
            if(0 != DHCP_add_ofilter(ofilter_ref))
            {
                /* Free the option we just try to added. */
                (void)DHCP_CTX_free(ofilter_ref->options[ofilter_ref->nb_elem].optionValue);
                ofilter_ref->options[ofilter_ref->nb_elem].optionValue = NULL;
                ofilter_ref->options[ofilter_ref->nb_elem].optionValueLength = 0U;
                ofilter_ref->options[ofilter_ref->nb_elem].optionCode = 0U;
                ret_status = DHCP_STATUS_ERR_INTERNAL;
                goto end;
            }
        }
        ofilter_ref->nb_elem++;
        ofilter_ref->enabled = true;
        ofilter_ref->match = false;
    }
    else
    {
        DHCP_DIAG_LOG_ERROR(("Too many filter added"));
        ret_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
    }

end:

    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        if((ofilter_ref != ofilter_found)
                && (NULL != ofilter_ref))
        {
            DHCP_CTX_free(ofilter_ref);
        }
    }

    return ret_status;
}

/*
 * The whole ofilter object is destoyed (if found).
 */
SYSTEM_STATUS DHCP_filter_unset(const char interfaceName[IF_NAMESIZE],
        int         family)
{
    SYSTEM_STATUS ret_status = DHCP_STATUS_OK;
    DHCP_option_filter_t ofilter_ref;
    DHCP_option_filter_t * ofilter_found = NULL;
    int i = -1;

    DIAG_DECLARE_FUNCTION("DHCP_filter_unset");

    (void)memset(&ofilter_ref,
            0,
            sizeof(DHCP_option_filter_t));

    (void)strncpy(ofilter_ref.if_name,
            interfaceName,
            sizeof(ofilter_ref.if_name));

    ofilter_ref.family = family;

    /* Look in the ofilter list */
    if(0 != DHCP_remove_ofilter(&ofilter_ref,
                &ofilter_found))
    {
        ret_status = DHCP_STATUS_ERR_INTERNAL;
        goto end;
    }

    /*  Free ofilter*/
    if(NULL != ofilter_found)
    {
        for ( i = 0; i < ofilter_found->nb_elem; i++)
        {
            if(NULL != ofilter_found->options[i].optionValue)
            {
                (void)DHCP_CTX_free(ofilter_found->options[i].optionValue);
            }
        }

        (void)memset(ofilter_found,0,sizeof(DHCP_option_filter_t));

        (void)DHCP_CTX_free(ofilter_found);
        ofilter_found = NULL;
    }

end:
    return ret_status;
}

int DHCP_add_ofilter(const DHCP_option_filter_t * ofilter_to_add)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    int ret = 0;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_add_ofilter"));

    /* Create node with data */
    l_status = SYSTEMUTIL_DLIST_NodeCreate(&l_node,
            g_DHCP_context,
            (void *)ofilter_to_add);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed with status : %#x",l_status));
        goto end;
    }

    /* Append created node to the global list */
    l_status =  SYSTEMUTIL_DLIST_Append(g_ofilter_List,
            l_node);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed with status : %#x",l_status));
        goto end;
    }

end:

    if(-1 == ret)
    {
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
        {
            (void)SYSTEMUTIL_DLIST_Remove(g_ofilter_List,
                    l_node);

            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret);
    return ret;
}

int DHCP_remove_ofilter(const DHCP_option_filter_t * ofilter_to_remove,
        DHCP_option_filter_t ** ofilter_found)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    int ret = -1;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_remove_ofilter"));

    *ofilter_found = NULL;

    if(NULL != ofilter_to_remove)
    {
        /* Find node in the list */
        l_node = SYSTEMUTIL_DLIST_Find(g_ofilter_List,
                ofilter_to_remove,
                (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_ofilter_list_lookup);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_node)
        {
            ret = 0; /* job already done */
            *ofilter_found = NULL;
            DHCP_DIAG_LOG_INFO(("ofilter not found, considering job is already done."));
            goto end;
        }

        /* remove node from the list */
        l_status = SYSTEMUTIL_DLIST_Remove(g_ofilter_List,
                l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto end;
        }

        /* Extract the data from node */
        *ofilter_found = SYSTEMUTIL_DLIST_NodeGet(l_node);

        /* Destroy node */
        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto end;
        }

        ret = 0;
    }

end:

    DHCP_DIAG_LOG_FN_EXIT(ret);
    return ret;
}

int DHCP_lookup_ofilter(const DHCP_option_filter_t * ofilter_to_look,
        DHCP_option_filter_t ** ofilter_found)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    DIAG_DECLARE_FUNCTION("DHCP_lookup_ofilter");

    *ofilter_found = NULL;

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find(g_ofilter_List,
            ofilter_to_look,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_ofilter_list_lookup);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        *ofilter_found = SYSTEMUTIL_DLIST_NodeGet(l_node);
    }

    return 0;
}

int DHCP_create_ofilter(const char              if_name[IF_NAMESIZE],
        int                  family,
        DHCP_option_filter_t ** ofilter_ret)
{
    DHCP_option_filter_t * ofilter_ret_int = NULL;
    int ret = 0;

    DIAG_DECLARE_FUNCTION("DHCP_create_ofilter");

    /* Register the callback and user data */
    /* Allocate an object and initialize it */
    ofilter_ret_int = DHCP_CTX_malloc(sizeof(DHCP_option_filter_t));
    if(NULL == ofilter_ret_int)
    {
        ret = -1;
    }
    else
    {
        (void)memset(ofilter_ret_int,
                0,
                sizeof(DHCP_option_filter_t));
        (void)strncpy(ofilter_ret_int->if_name,
                if_name,
                sizeof(ofilter_ret_int->if_name));

        ofilter_ret_int->family = family;
    }

    *ofilter_ret = ofilter_ret_int;

    return ret;
}

int DHCP_destroy_ofilter(DHCP_option_filter_t ** ofilter_to_destroy)
{
    int ret = -1, l_i = 0;

    DIAG_DECLARE_FUNCTION("DHCP_destroy_cb_usrdata");

    if(NULL != *ofilter_to_destroy)
    {
        for (l_i = 0U; l_i<DHCP_OFILTER_MAX; l_i++)
        {
            if (NULL != (*ofilter_to_destroy)->options[l_i].optionValue)
            {
                (void)DHCP_CTX_free((*ofilter_to_destroy)->options[l_i].optionValue);
            }
        }
        memset(*ofilter_to_destroy, 0, sizeof(** ofilter_to_destroy));
        (void)DHCP_CTX_free(*ofilter_to_destroy);
        *ofilter_to_destroy = NULL;
        ret = 0;
    }

    return ret;
}

int DHCP_destroy_if_config(DHCP_InterfaceConfig_t ** if_config_to_destroy)
{
    int ret = -1;

    DIAG_DECLARE_FUNCTION("DHCP_destroy_if_config");

    if(NULL != *if_config_to_destroy)
    {
        memset(*if_config_to_destroy, 0, sizeof(** if_config_to_destroy));
        (void)DHCP_CTX_free(*if_config_to_destroy);
        *if_config_to_destroy = NULL;
        ret = 0;
    }

    return ret;
}

SYSTEM_STATUS DHCP_Find_and_lock_cb_usrdata(
        const char           ifName[IF_NAMESIZE],
        int                  family,
        DHCP_cb_usrdata_t ** cbUsrDataRet)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_OK; 
    DHCP_cb_usrdata_t * l_cb_usr_data_ret = NULL;

    DIAG_DECLARE_FUNCTION("DHCP_Find_and_lock_cb_usrdata");

    (void)SYSTEMUTIL_THR_MutexLock(&cb_usr_ctx_mutex);

    *cbUsrDataRet = NULL;

    /* Create a temporary structure for finding the true one. */
    l_status = DHCP_create_cb_usrdata(  ifName,
            family,
            NULL,
            NULL,
            false,
            &l_cb_usr_data_ret);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        (*cbUsrDataRet) = DHCP_lookup_cb_usrdata(l_cb_usr_data_ret);
        if (NULL == (*cbUsrDataRet))
        {
            DHCP_DIAG_LOG_WARN(("Could not find any cb usrdata struct for interface name \"%s\" and family %d: already destroyed? API called twice ? Start was not called ?", ifName, family));
            l_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
        }
        /* Either we find the structure or not, we shall free the temp one. */
        DHCP_destroy_cb_usrdata(&l_cb_usr_data_ret);
    }

    /* Unlock if failure. */
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        (void)SYSTEMUTIL_THR_MutexUnlock(&cb_usr_ctx_mutex);
    }

    return l_status;
}

SYSTEM_STATUS DHCP_Unlock_cb_usrdata(DHCP_cb_usrdata_t * cbUsrDataRet)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    (void)SYSTEMUTIL_THR_MutexUnlock(&cb_usr_ctx_mutex);

    return l_status;
}


SYSTEM_STATUS DHCP_Find_or_createAndAdd_cb_usrdata( const char           ifName[IF_NAMESIZE],
        int                  family,
        DHCP_NotifyCb        dhcpNotifyCb,
        void               * userContext,
        bool                 notifRequired,
        DHCP_cb_usrdata_t ** cbUsrDataRet)
{
    int l_ret = 0;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK; 
    DHCP_cb_usrdata_t * l_cb_usr_data_ret = NULL;
    DHCP_cb_usrdata_t * l_cb_usr_data_found = NULL;
    DIAG_DECLARE_FUNCTION("DHCP_find_or_create_and_add_cb_usrdata");

    (void)SYSTEMUTIL_THR_MutexLock(&cb_usr_ctx_mutex);
    l_status = DHCP_create_cb_usrdata( ifName,
            family,
            dhcpNotifyCb,
            userContext,
            notifRequired,
            &l_cb_usr_data_ret);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_cb_usr_data_found = DHCP_find_full_match_cb_usrdata(l_cb_usr_data_ret);
        if (NULL ==  l_cb_usr_data_found)
        {
            l_ret = DHCP_add_cb_usrdata(l_cb_usr_data_ret);
            if(0 !=  l_ret)
            {
                DHCP_destroy_cb_usrdata(&l_cb_usr_data_ret);
                l_status = DHCP_STATUS_ERR_INTERNAL;
            }
            else
            {
                *cbUsrDataRet = l_cb_usr_data_ret;
                l_status = DHCP_STATUS_OK;
            }
        }
        else
        {
            /*
             * Update the notifRequired field
             * as it is not compared by the DHCP_find_full_match_cb_usrdata().
             */
            l_cb_usr_data_found->notifRequired = notifRequired;
            *cbUsrDataRet = l_cb_usr_data_found;
            DHCP_destroy_cb_usrdata(&l_cb_usr_data_ret);
        }
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&cb_usr_ctx_mutex);

    return l_status;
}

SYSTEM_STATUS DHCP_Remove_and_destroy_cb_usrdata(DHCP_cb_usrdata_t ** cb_usrdata_to_remove)
{
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DHCP_cb_usrdata_t * l_cb_usrdata_to_remove = NULL;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_remove_and_destroy_cb_usrdata"));

    (void)SYSTEMUTIL_THR_MutexLock(&cb_usr_ctx_mutex);
    if(NULL != cb_usrdata_to_remove)
    {
        /* Find node in the list */
        l_node = SYSTEMUTIL_DLIST_Find(g_cb_usrdata_List,
                *cb_usrdata_to_remove,
                (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_cb_usrdata_list_lookup);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_node)
        {
            DHCP_DIAG_LOG_ERROR(("Failed to find the cb usrdata for the interface \"%s\" and family %u: %#x", (*cb_usrdata_to_remove)->if_name, (*cb_usrdata_to_remove)->family, l_status));
            l_status = DHCP_STATUS_ERR_INVALID_PARAMETER;
            goto end;
        }

        /* Remove node from the list */
        l_status = SYSTEMUTIL_DLIST_Remove(g_cb_usrdata_List,
                l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DHCP_DIAG_LOG_ERROR(("Failed to remove the user context for the interface \"%s\": %#x", (*cb_usrdata_to_remove)->if_name, l_status));
            l_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        /* Extract the data from node */
        l_cb_usrdata_to_remove = SYSTEMUTIL_DLIST_NodeGet(l_node);
        if (*cb_usrdata_to_remove != l_cb_usrdata_to_remove)
        {
            DHCP_DIAG_LOG_FATAL(("Failed to retrieve the associated node of the user context for the interface \"%s\": %p != %p", (*cb_usrdata_to_remove)->if_name, *cb_usrdata_to_remove, l_cb_usrdata_to_remove));
            /* Try to add again the node to allow deletion later. */
            (void)SYSTEMUTIL_DLIST_Append(  g_cb_usrdata_List,
                    l_node);
            l_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        /* Destroy node */
        l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            DHCP_DIAG_LOG_FATAL(("Failed to destroy the associated node of the user context for the interface \"%s\": %#x", (*cb_usrdata_to_remove)->if_name, l_status));
            /* Try to add again the node to allow deletion later. */
            (void)SYSTEMUTIL_DLIST_Append(  g_cb_usrdata_List,
                    l_node);
            l_status = DHCP_STATUS_ERR_INTERNAL;
            goto end;
        }

        /* Destroy structure cb_usrdata */
        DHCP_destroy_cb_usrdata(cb_usrdata_to_remove);
        l_status = DHCP_STATUS_OK;
    }

end:
    (void)SYSTEMUTIL_THR_MutexUnlock(&cb_usr_ctx_mutex);
    DHCP_DIAG_LOG_FN_EXIT(l_status);
    return l_status;
}



/****** Static functions implementations *************/
static int32_t DHCP_SU_ofilter_list_lookup(const void *data,
        const void *key)
{
    DHCP_option_filter_t * ofilter_data = (DHCP_option_filter_t *)data;
    DHCP_option_filter_t * ofilter_key = (DHCP_option_filter_t *)key;

    DIAG_DECLARE_FUNCTION("DHCP_SU_ofilter_list_lookup");

    if(0 == strncmp(ofilter_key->if_name,
                ofilter_data->if_name,
                sizeof(ofilter_key->if_name)))
    {
        if(ofilter_key->family == ofilter_data->family)
        {
            return 0;
        }
    }
    return 1;
}

static int DHCP_add_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_add)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS l_status = DHCP_STATUS_ERR_INTERNAL;
    DHCP_cb_usrdata_t * cb_usrdata_int = NULL;
    int ret = 0;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_add_cb_usrdata"));

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find(g_cb_usrdata_List,
            cb_usrdata_to_add,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_cb_usrdata_list_lookup);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        DHCP_DIAG_LOG_INFO(("There is already a cb userdata object matching the interface/family criteria : removing the old one"));

        (void)SYSTEMUTIL_DLIST_Remove(g_cb_usrdata_List,
                l_node);

        cb_usrdata_int = SYSTEMUTIL_DLIST_NodeGet(l_node);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);

        (void)DHCP_destroy_cb_usrdata(&cb_usrdata_int);
    }

    /* Create node with data */
    l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    l_status = SYSTEMUTIL_DLIST_NodeCreate(&l_node,
            g_DHCP_context,
            (void *)cb_usrdata_to_add);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed with status : %#x",l_status));
        goto end;
    }

    /* Append created node to the global list */
    l_status =  SYSTEMUTIL_DLIST_Append(g_cb_usrdata_List,
            l_node);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        ret = -1;
        DHCP_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed with status : %#x",l_status));
        goto end;
    }

end:

    if(-1 == ret)
    {
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
        {
            (void)SYSTEMUTIL_DLIST_Remove(g_cb_usrdata_List,
                    l_node);

            (void)SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        }
    }

    DHCP_DIAG_LOG_FN_EXIT(ret);
    return ret;
}

static DHCP_cb_usrdata_t *DHCP_find_full_match_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_check)
{
    SYSTEMUTIL_DLIST_ListNode_t   l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DHCP_cb_usrdata_t           * l_user_data = NULL;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_find_full_match_cb_usrdata"));

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find( g_cb_usrdata_List,
            cb_usrdata_to_check,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_cb_usrdata_list_lookup_full_check);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        l_user_data = SYSTEMUTIL_DLIST_NodeGet(l_node);
    }

    DHCP_DIAG_LOG_FN_EXIT(l_user_data);
    return l_user_data;
}

static DHCP_cb_usrdata_t *DHCP_lookup_cb_usrdata(const DHCP_cb_usrdata_t * cb_usrdata_to_look)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DHCP_cb_usrdata_t           * l_user_data = NULL;

    DHCP_DIAG_LOG_FN_ENTRY(("DHCP_lookup_cb_usrdata"));

    /* Find node in the list */
    l_node = SYSTEMUTIL_DLIST_Find(g_cb_usrdata_List,
            cb_usrdata_to_look,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)DHCP_SU_cb_usrdata_list_lookup);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
    {
        l_user_data = SYSTEMUTIL_DLIST_NodeGet(l_node);
    }

    DHCP_DIAG_LOG_FN_EXIT(l_user_data);
    return l_user_data;
}

static SYSTEM_STATUS DHCP_create_cb_usrdata(
        const char           ifName[IF_NAMESIZE],
        int                  family,
        DHCP_NotifyCb        dhcpNotifyCb,
        void               * userContext,
        bool                 notifRequired,
        DHCP_cb_usrdata_t ** cb_usrdata_ret)
{
    DHCP_cb_usrdata_t * cb_usrdata_ret_int = NULL;
    SYSTEM_STATUS l_status = DHCP_STATUS_OK;

    DIAG_DECLARE_FUNCTION("DHCP_create_cb_usrdata");

    /* Register the callback and user data */
    /* Allocate an object and initialize it */
    cb_usrdata_ret_int = DHCP_CTX_malloc(sizeof(DHCP_cb_usrdata_t));
    if(NULL == cb_usrdata_ret_int)
    {
        l_status = DHCP_STATUS_ERR_NO_MEMORY;
    }
    else
    {
        (void)memset(cb_usrdata_ret_int,
                0,
                sizeof(DHCP_cb_usrdata_t));
        (void)strncpy(cb_usrdata_ret_int->if_name,
                ifName,
                sizeof(cb_usrdata_ret_int->if_name));

        cb_usrdata_ret_int->family = family;

        cb_usrdata_ret_int->usrCb = dhcpNotifyCb;

        cb_usrdata_ret_int->usrdata = userContext;

        cb_usrdata_ret_int->notifRequired = notifRequired;

        (void)sem_init(&(cb_usrdata_ret_int->release_sem),
                0,
                0);
    }

    *cb_usrdata_ret = cb_usrdata_ret_int;

    return l_status;
}

static void DHCP_destroy_cb_usrdata(DHCP_cb_usrdata_t ** cb_usrdata_to_destroy)
{
    DIAG_DECLARE_FUNCTION("DHCP_destroy_cb_usrdata");

    if(NULL != *cb_usrdata_to_destroy)
    {
        (void)sem_destroy(&((*cb_usrdata_to_destroy)->release_sem));

        (void)memset((*cb_usrdata_to_destroy),
                0,
                sizeof(DHCP_cb_usrdata_t));
        (void)DHCP_CTX_free(*cb_usrdata_to_destroy);
        *cb_usrdata_to_destroy = NULL;
    }

    return;
}


static int32_t DHCP_SU_cb_usrdata_list_lookup(const void *data,
        const void *key)
{
    DHCP_cb_usrdata_t * cb_usrdata_data = (DHCP_cb_usrdata_t *)data;
    DHCP_cb_usrdata_t * cb_usrdata_key = (DHCP_cb_usrdata_t *)key;

    DIAG_DECLARE_FUNCTION("DHCP_SU_cb_usrdata_list_lookup");

    if(0 == strncmp(cb_usrdata_key->if_name,
                cb_usrdata_data->if_name,
                sizeof(cb_usrdata_key->if_name)))
    {
        if(cb_usrdata_key->family == cb_usrdata_data->family)
        {
            return 0;
        }
    }
    return 1;
}

static int32_t DHCP_SU_cb_usrdata_list_lookup_full_check(const void *data,
        const void *key)
{
    DHCP_cb_usrdata_t * cb_usrdata_data = (DHCP_cb_usrdata_t *)data;
    DHCP_cb_usrdata_t * cb_usrdata_key = (DHCP_cb_usrdata_t *)key;

    DIAG_DECLARE_FUNCTION("DHCP_SU_cb_usrdata_list_lookup_full_check");

    if(0 == strncmp(cb_usrdata_key->if_name,
                cb_usrdata_data->if_name,
                sizeof(cb_usrdata_key->if_name)))
    {
        if(cb_usrdata_key->family == cb_usrdata_data->family)
        {
            if((cb_usrdata_key->usrCb == cb_usrdata_data->usrCb)
                    && (cb_usrdata_key->usrdata == cb_usrdata_data->usrdata))
            {
                return 0;
            }
        }
    }
    return 1;
}

static void DHCP_terminate_dispatch(void)
{
    unsigned long c = 0U;
    int ret = -1;

    DIAG_DECLARE_FUNCTION("DHCP_terminate_dispatch");

    c = (2 << 16  | (0x5624));
    ret = write(dispatch_write_fd, &c, 4);
    if (ret != 4)
    {
        DHCP_DIAG_LOG_ERROR(("Failed to write in dispatch fifo %s", strerror(errno)));
    }
    else
    {
        DHCP_DIAG_LOG_INFO(("Wake up the dispatcher %x", (int)c));
    }
}

static SYSTEM_STATUS DHCP_Empty_Lists(void)
{
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    DHCP_InterfaceConfig_t * if_config = NULL;
    DHCP_option_filter_t * ofilter = NULL;
    DHCP_cb_usrdata_t * cb_usrdata = NULL;
    SYSTEMUTIL_DLIST_Count_t result = 0U;
    int i = -1;

    DIAG_DECLARE_FUNCTION("DHCP_Empty_Lists");

    /* Free all lists content */
    result = 0U;
    l_status = SYSTEMUTIL_DLIST_Count(g_If_Conf_List,
            &result);
    if((SYSTEM_STATUS_IS_OK(l_status))
            && (0U != result))
    {
        for(i = 0; i < result ; i++)
        {
            l_status = SYSTEMUTIL_DLIST_RemoveLast(g_If_Conf_List,
                    &lnode);
            if((SYSTEM_STATUS_IS_OK(l_status))
                    && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode))
            {
                if_config = SYSTEMUTIL_DLIST_NodeGet(lnode);
                (void)DHCP_destroy_if_config(&if_config);

                (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
            }
        }
    }

    result = 0U;
    l_status = SYSTEMUTIL_DLIST_Count(g_ofilter_List,
            &result);
    if((SYSTEM_STATUS_IS_OK(l_status))
            && (0U != result))
    {
        for(i = 0; i < result ; i++)
        {
            l_status = SYSTEMUTIL_DLIST_RemoveLast(g_ofilter_List,
                    &lnode);
            if((SYSTEM_STATUS_IS_OK(l_status))
                    && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode))
            {
                ofilter = SYSTEMUTIL_DLIST_NodeGet(lnode);
                (void)DHCP_destroy_ofilter(&ofilter);

                (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
            }
        }
    }

    result = 0U;
    l_status = SYSTEMUTIL_DLIST_Count(g_cb_usrdata_List,
            &result);
    if((SYSTEM_STATUS_IS_OK(l_status))
            && (0U != result))
    {
        for(i = 0; i < result ; i++)
        {
            l_status = SYSTEMUTIL_DLIST_RemoveLast(g_cb_usrdata_List,
                    &lnode);
            if((SYSTEM_STATUS_IS_OK(l_status))
                    && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode))
            {
                cb_usrdata = SYSTEMUTIL_DLIST_NodeGet(lnode);
                DHCP_destroy_cb_usrdata(&cb_usrdata);

                (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
            }
        }
    }

    return DHCP_STATUS_OK;
}
