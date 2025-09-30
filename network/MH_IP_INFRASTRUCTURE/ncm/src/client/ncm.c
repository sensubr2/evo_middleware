/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

/***************************************************************************
 *          Includes
 ***************************************************************************/

#include <unistd.h>
#include <string.h>

#include <nds/xmcast.h>

#include <systemconfig.h>
#include <ipc_client.h>

#include <ncm.h>
#include <ncm_interface.h>
#include <ncm_ip.h>
#include <ncm_portmapping.h>
#include <ncm_wanip.h>
#include <ncm_cablelink.h>
#include <ncm_dhcp_alg.h>
#include <ncm_dhcp_server.h>
#include <ncm_wifi.h>
#include <ncm_time.h>
#include <ncm_session.h>
#include <ncm_route.h>
#include <ncm_common.h>
#include <ncm_client_mem.h>
#include <ncm_config.h>
#include <ncm_comm.h>
#include <ncm_msg.h>

/***************************************************************************
 *          MACRO
 ***************************************************************************/

#define NCM_RPC_MEMORY_POOL_SECTION_NAME    "MEMORY_CONFIGURATION"
#define NCM_RPC_TRACE_LEVEL_SECTION_NAME    "TRACE_LEVEL"

#define NCM_RPC_MEMORY_POOL_NAME            "CLIENT_POOL_NAME"
#define NCM_RPC_MEMORY_POOL_SIZE            "CLIENT_POOL_SIZE"
#define NCM_RPC_MEMORY_POOL_FLAGS           "CLIENT_POOL_FLAGS"

#define NCM_CLIENT_IPC_THREAD_NAME          "NCM_CLIENT_IPC_THREAD"

#define NCM_RPC_TRACE_LEVEL                 "TRACE_LEVEL_CLIENT"
#define K_SESSION_TAG                       "NCM_SESSION"


/* MACROS */

#define NCM_IF_NULL_PARAM_GOTO_END(param)               \
    do {                                                \
        if (NULL == param) {                            \
            NCM_LOG_ERROR(("%s is NULL.", #param));     \
            l_st = NCM_STATUS_INVALID_PARAMETER;        \
            goto end;                                   \
        }                                               \
    } while (0)

#define NCM_IF_NOT_TRUE_GOTO_END(cond)                  \
    do {                                                \
        if (!(cond)) {                                  \
            NCM_LOG_ERROR(("%s is not true.", #cond));  \
            l_st = NCM_STATUS_INVALID_PARAMETER;        \
            goto end;                                   \
        }                                               \
    } while (0)

#define NCM_IS_ADDRESS_FILTER_VALID(filter)     (!NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(filter, 0xFFFFFE00U))

/***************************************************************************
 *          GLOBAL VARIABLES
 ***************************************************************************/

/* DIAG LOG */
DIAG_LOG_uiSegmentId_t NCM_DiagID;
/* MEMMAN POOL */
MEMMAN_API_MemoryPoolHandle * G_NCM_CLIENT_MemoryPool=NULL;
#ifndef DIAG_RELEASE
/* Global to count the apply started. Used in the tests also. */
uint32_t g_ncm_apply_ID = 1U;
#endif /* !DIAG_RELEASE */

/***************************************************************************
 *          STATIC VARIABLES
 ***************************************************************************/

static SYSTEMUTIL_THR_Mutex_t s_ncm_client_mtx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t               s_ncm_client_init_done=0U;

static uint32_t               s_ncm_client_trace_level = (uint32_t)NCM_LOG_ALL;
static char                   s_ncm_client_memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
static uint32_t               s_ncm_client_memory_pool_size = 0U;
static uint32_t               s_ncm_client_memory_pool_flags = 0U;

static SYSTEMUTIL_CTX_Context s_ncm_client_ctx;
#define K_NB_MAX_EVTS   30U
typedef struct ncm_st {
    SYSTEMUTIL_THR_Mutex_t  mtx;
    ncm_msg_t             * msg;
    NCM_SESSION_Listener_t  listener;
    NCM_SESSION_Event_t     evts_ex[K_NB_MAX_EVTS];
    uint32_t                nb_evts;
    NCM_Configuration_t     config;
    void                  * uc;
    char                  * tag;
} ncm_t;


typedef struct listener_st {
    ncm_t                 * client;
    struct listener_st    * next;
} listener_t;

listener_t      *g_listeners=NULL;

const NCM_Wifi_MacAddress_t ncm_wifi_bss_any = {{0U,0U,0U,0U,0U,0U}};

void *ncm_client_alloc(uint32_t size);

SYSTEM_STATUS ncm_client_free(void *ptr);

int ncm_client_log_info(const char *msg);

int ncm_client_log_error(const char *msg);


static ncm_t *ncm_client_get_from_handle_and_lock(NCM_SESSION_Handle_t    sessionHandle)
{
    ncm_t *l_ncm = NULL;
    DIAG_DECLARE_FUNCTION("ncm_client_get_from_handle");

    if ((sessionHandle == (NCM_SESSION_Handle_t)NULL) ||
        (sessionHandle == NCM_SESSION_ILLEGAL_HANDLE))
    {
        NCM_LOG_ERROR(("SessionHandle is invalid."));
        l_ncm = NULL;
    }
    else
    {
        l_ncm = (ncm_t *)sessionHandle;

        if ( l_ncm->tag == NULL )
        {
            NCM_LOG_ERROR(("TAG UNAVAILABE !!!!!!"));
            l_ncm = NULL;
        }
        else
        {
            if ( strncmp( K_SESSION_TAG, l_ncm->tag, strlen(K_SESSION_TAG) ) )
            {
                NCM_LOG_ERROR(("TAG ERROR !!!!!!"));
                l_ncm = NULL;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX( &(l_ncm->mtx) , "NCM client session mutex" );
            }
        }
    }
    return l_ncm;
}

#ifdef NCM_DEBUG
#define ncm_client_free_handle_and_unlock( ncm ) \
    NCM_COMMON_UNLOCK_MUTEX( &(ncm->mtx) , "NCM client session mutex" ); \
    ncm = NULL
#else
#define ncm_client_free_handle_and_unlock( ncm ) \
    NCM_COMMON_UNLOCK_MUTEX( &(ncm->mtx) , "NCM client session mutex" )
#endif

static SYSTEM_STATUS ncm_check_tag(const ncm_t *ncm)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_check_tag");
    if ( strncmp( K_SESSION_TAG, ncm->tag, strlen(K_SESSION_TAG) ) )
    {
        NCM_LOG_ERROR(("TAG ERROR !!!!!!"));
        l_status = NCM_STATUS_FAILURE;
    }
    return l_status;
}

static SYSTEM_STATUS ncm_add_listener(ncm_t *ncm)
{
    listener_t      *l_listener;
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_add_listener");

    /* global mtx already get by caller -> g_listeners are protected */
    l_listener = (listener_t *)NCM_CLIENT_ALLOC(sizeof(listener_t));
    if (l_listener != NULL)
    {
        l_listener->next = g_listeners;
        l_listener->client = ncm;
        g_listeners = l_listener;
        l_status = NCM_STATUS_OK;
    }
#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated a listener node of %uo at address %#x.",
            sizeof(listener_t), l_listener));
#endif

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_remove_listener(const ncm_t *ncm)
{
    listener_t      *l_listener = NULL;
    listener_t      *l_prev = NULL;
    SYSTEM_STATUS   l_status = NCM_STATUS_NO_EXIST;

    NCM_LOG_FN_ENTRY("ncm_remove_listener");
    /* global mtx already get by caller -> g_listeners are protected */
    l_prev = g_listeners;
    for(    l_listener=g_listeners;
            l_listener;
            l_listener=l_listener->next)
    {
        if ( l_listener->client == ncm )
        {
            if ( l_listener == g_listeners )
            {
                g_listeners = l_listener->next;
            }
            else
            {
                l_prev->next = l_listener->next;
            }
#ifdef DEBUG
            memset(l_listener, 0, sizeof(*l_listener));
#endif
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Freeing the listener node %#x.", l_listener));
#endif
            NCM_CLIENT_FREE(l_listener);
            l_status = NCM_STATUS_OK;
            break;
        }
        else
        {
            l_prev = l_listener;
        }
    }
    if ( l_status == NCM_STATUS_NO_EXIST)
    {
        NCM_LOG_ERROR(("Failed to find ncm listener to remove."));
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* Read and parse config file */
static SYSTEM_STATUS ncm_read_config_file(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    SYSTEMCONFIG_HANDLE configHandle;
    uint32_t l_memoryPoolNameLength = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;

    NCM_LOG_FN_ENTRY("ncm_read_config_file");

    /* Read the config file */
    l_status = SYSTEMCONFIG_OpenFile(NCM_COMPONENT_CONFIG_FILE_NAME, &configHandle);
    if (l_status == SYSTEMCONFIG_STATUS_OK)
    {
        l_status = SYSTEMCONFIG_GetIntegerValue(configHandle, NCM_RPC_TRACE_LEVEL_SECTION_NAME, NCM_RPC_TRACE_LEVEL,
                &s_ncm_client_trace_level);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("%s : failed to get NCM trace level\n", "ncm_read_config_file"));
            (void) SYSTEMCONFIG_CloseFile(configHandle);
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        NCM_LOG_INFO((" NCM CLIENT TRACE LEVEL : 0x%x", s_ncm_client_trace_level));

        l_status = SYSTEMCONFIG_GetStringValue(configHandle, NCM_RPC_MEMORY_POOL_SECTION_NAME, NCM_RPC_MEMORY_POOL_NAME,
                &l_memoryPoolNameLength, s_ncm_client_memory_pool_name);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("%s : failed to get NCM memory pool name\n", "ncm_read_config_file"));
            (void) SYSTEMCONFIG_CloseFile(configHandle);
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        NCM_LOG_INFO((" NCM CLIENT MEMORY POOL NAME : %s", s_ncm_client_memory_pool_name));

        l_status = SYSTEMCONFIG_GetIntegerValue(configHandle, NCM_RPC_MEMORY_POOL_SECTION_NAME, NCM_RPC_MEMORY_POOL_SIZE,
                &s_ncm_client_memory_pool_size);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("%s : failed to get NCM memory pool size\n", "ncm_read_config_file"));
            (void) SYSTEMCONFIG_CloseFile(configHandle);
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        NCM_LOG_INFO((" NCM CLIENT MEMORY POOL SIZE : %d", s_ncm_client_memory_pool_size));

        l_status = SYSTEMCONFIG_GetIntegerValue(configHandle, NCM_RPC_MEMORY_POOL_SECTION_NAME, NCM_RPC_MEMORY_POOL_FLAGS,
                &s_ncm_client_memory_pool_flags);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("%s : failed to get NCM memory pool flags\n", "ncm_read_config_file"));
            (void) SYSTEMCONFIG_CloseFile(configHandle);
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        NCM_LOG_INFO((" NCM CLIENT MEMORY POOL FLAGS : 0x%x", s_ncm_client_memory_pool_flags));

        l_status = SYSTEMCONFIG_CloseFile(configHandle);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("%s : failed to close NCM config file\n", "ncm_read_config_file"));
            l_status = NCM_STATUS_FAILURE;
            goto error;
        }
        l_status = NCM_STATUS_OK;
    }
    else
    {
        NCM_LOG_ERROR(("%s : failed to open NCM config file\n", "ncm_read_config_file"));
        l_status = NCM_STATUS_FAILURE;
        goto error;
    }

error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static int ncm_test_evt_for_send(const ncm_t *ncm,const NCM_SESSION_Event_t *evt)
{
    uint32_t     l_i;
    int         l_for_send = 0;

    NCM_LOG_FN_ENTRY("ncm_test_evt_for_send");

    if ( !SYSTEM_STATUS_IS_OK(ncm_check_tag(ncm)) )
    {
        l_for_send = 0;
        NCM_LOG_ERROR(("ncm_check_tag not OK"));
        goto Error;
    }
    for( l_i=0U; l_i<ncm->nb_evts; l_i++ )
    {
        if (evt->events == ncm->evts_ex[l_i].events)
        {
                l_for_send = 1;
                NCM_LOG_INFO(("evt %d is for send:",  evt->events));
                NCM_COMMON_DISPLAY_EVENT((*evt), INFO, true);
            break;
        }
    }
Error:
    NCM_LOG_FN_EXIT(l_for_send);
    return l_for_send;
}


static ncm_msg_t * ncm_get_message(const void *id)
{
    ncm_msg_t           *l_ncm_msg = NULL;

    NCM_LOG_FN_ENTRY("ncm_get_message");
    if ( SYSTEM_STATUS_IS_OK(ncm_check_tag((ncm_t *)id)) )
    {
        l_ncm_msg = ((ncm_t *)id)->msg;
    }
    NCM_LOG_FN_EXIT(l_ncm_msg);
    return l_ncm_msg;
}

/*
 * The function is to notify NCM client about an event.
 * This function shall return a IPC system status.
 */
static SYSTEM_STATUS ncm_treat_event(
        uint32_t        session_id,
        const ncm_ipc_msg_t   *ipc_msg)
{
    SYSTEM_STATUS   l_ret = IPC_CLIENT_STATUS_OK;
    SYSTEM_STATUS   l_st = IPC_CLIENT_STATUS_ERROR;
    ncm_t         * l_ncm = NULL;
    NCM_SESSION_Event_t  l_evt_ex;
    listener_t          *l_listen;
    NCM_LOG_FN_ENTRY("ncm_treat_event");

    l_st = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Failed to unlock the global NCM client mutex: %#lx.",
                            l_st));
        NCM_LOG_FN_EXIT(IPC_CLIENT_STATUS_ERROR);
        return IPC_CLIENT_STATUS_ERROR;
    }

    if ( ipc_msg->type != SEND_EVENT )
    {
        l_ret = IPC_CLIENT_STATUS_ERROR;
        goto out;
    }
    memcpy( &l_evt_ex,
            &ipc_msg->data.send_evt.evt,
            sizeof(NCM_SESSION_Event_t) );
    if ( session_id == (uint32_t)(K_ALL_SESSIONS_ID) )
    {
        for( l_listen=g_listeners; l_listen; l_listen=l_listen->next )
        {
            l_ncm = l_listen->client;
            if ( ncm_test_evt_for_send(l_ncm, &l_evt_ex) )
            {
                NCM_LOG_INFO(("The following event will be notified to the client %#x:",
                            l_ncm));
                NCM_COMMON_DISPLAY_EVENT(l_evt_ex, INFO, true);

                l_ncm->listener((NCM_SESSION_Handle_t)l_ncm,
                                &l_evt_ex,
                                l_ncm->uc);
            }
        }
    }
    else
    {
        l_ncm = (ncm_t *)session_id;

        if (ncm_test_evt_for_send(l_ncm, &l_evt_ex))
        {
            NCM_LOG_INFO(("The following event will be notified to the client %#x:",
                    l_ncm));
            NCM_COMMON_DISPLAY_EVENT(l_evt_ex, INFO, true);

            l_ncm->listener((NCM_SESSION_Handle_t)l_ncm,
                            &l_evt_ex,
                            l_ncm->uc);
        }
        l_ret = IPC_CLIENT_STATUS_OK;
    }

out:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

/* Used to alloc in the NCM_CLIENT pool by SYSTEMUTIL */
void *ncm_client_alloc(uint32_t size)
{
    return NCM_CLIENT_ALLOC(size);
}

/* Used to free pointer from the NCM_CLIENT pool by SYSTEMUTIL */
SYSTEM_STATUS ncm_client_free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(G_NCM_CLIENT_MemoryPool, ptr);
}

int ncm_client_log_info(const char *msg)
{
    DIAG_DECLARE_FUNCTION("ncm_client_log_info");
    NCM_LOG_INFO(("%s", msg));
    return 0;
}

int ncm_client_log_error(const char *msg)
{
    DIAG_DECLARE_FUNCTION("ncm_client_log_error");
    NCM_LOG_ERROR(("%s", msg));
    return 0;
}

static SYSTEM_STATUS ncm_client_mutex_init(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_OK;
    SYSTEM_STATUS   l_st;
    DIAG_DECLARE_FUNCTION("ncm_client_mutex_init");

    l_st = SYSTEMUTIL_CTX_ContextCreate(&s_ncm_client_ctx,
                                        ncm_client_alloc,
                                        ncm_client_free,
                                        (SYSTEMUTIL_CTX_PrintMsgFunc)ncm_client_log_info,
                                        (SYSTEMUTIL_CTX_PrintMsgFunc)ncm_client_log_error);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Failed to create the NCM client SYSTEMUTIL context: %#x", l_st));
        l_ret = NCM_STATUS_FAILURE;
        goto end;
    }
    l_st = SYSTEMUTIL_THR_Init();
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Failed to initialize the SYSTEMUTIL thread API: %#x", l_st));
        l_ret = NCM_STATUS_FAILURE;
        goto end;
    }

end:
    return l_ret;
}

static SYSTEM_STATUS ncm_client_mutex_term(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_OK;
    SYSTEM_STATUS   l_st;
    DIAG_DECLARE_FUNCTION("ncm_client_mutex_term");
    l_st = SYSTEMUTIL_THR_Term();
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Failed to terminate the SYSTEMUTIL thread API: %#x", l_st));
        l_ret = NCM_STATUS_FAILURE;
        goto end;
    }

    l_st = SYSTEMUTIL_CTX_ContextDestroy(s_ncm_client_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Failed to destroy the NCM client SYSTEMUTIL context: %#x", l_st));
        l_ret = NCM_STATUS_FAILURE;
        goto end;
    }

end:
    return l_ret;
}

SYSTEM_STATUS NCM_Client_Evo_Init(void)
{
  SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    l_status = NCM_Init();

    return l_status;
}

SYSTEM_STATUS NCM_Init(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS   l_st;
    DIAG_DECLARE_FUNCTION("NCM_Init");

    l_st = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);

    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        if (s_ncm_client_init_done > 0U)
        {
            DIAG_LOG_FN_ENTRY(NCM_DiagID);
            NCM_LOG_ERROR(("Failed to lock the mutex."));
        }
        else
        {
            /*
             * NCM_client library is not initialized
             * so the NCM_LOG_* can not be used.
             */
        }
        goto out;
    }

    if (s_ncm_client_init_done > 0U)
    {
        DIAG_LOG_FN_ENTRY(NCM_DiagID);
        s_ncm_client_init_done++;
        l_ret = NCM_STATUS_OK;
        goto out;
    }

    l_ret = DIAG_LOG_Init();
    if (l_ret != DIAG_LOG_STATUS_SUCCESS)
    {
        /* No log can be done. */
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }

    if ( DIAG_LOG_RegisterTraceSegment(
            (char *)K_NCM_CLT_NAME,
            (uint32_t)strlen(K_NCM_CLT_NAME),
            (DIAG_CMN_tRPCTable_t *)NULL,
            &NCM_DiagID) == DIAG_LOG_STATUS_SUCCESS )
    {
        DIAG_LOG_FN_ENTRY(NCM_DiagID);

        if ( DIAG_LOG_SetTraceSettings(NCM_DiagID, s_ncm_client_trace_level) !=
                DIAG_LOG_STATUS_SUCCESS )
        {
            /* No log can be done. */
            l_ret = NCM_STATUS_FAILURE;
            goto out;
        }
        else
        {
            /* Nothing to do */
        }
    }
    else
    {
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }
    if (ncm_read_config_file() != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Unable to read or parse config file."));
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }

    if (DIAG_LOG_SetTraceSettings(NCM_DiagID, s_ncm_client_trace_level) !=
            DIAG_LOG_STATUS_SUCCESS)
    {
        NCM_LOG_ERROR(("Unable to set trace level : 0x%x.", s_ncm_client_trace_level));
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }
    NCM_LOG_INFO(("DIAG init succeeds"));

    /* MEMMAN INIT */
    l_ret = MEMMAN_API_Init();
    if (l_ret != MEMMAN_API_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to initialize MEMMAN: %#lx.",
                    l_ret));
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }

    l_ret = MEMMAN_API_MemoryPoolCreateP(&G_NCM_CLIENT_MemoryPool,
                                         s_ncm_client_memory_pool_name,
                                         s_ncm_client_memory_pool_flags,
                                         NULL,
                                         s_ncm_client_memory_pool_size,
                                         MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                         0U);
    if( (l_ret != MEMMAN_API_STATUS_OK) &&
        (l_ret != MEMMAN_API_STATUS_POOL_EXISTS) )
    {
        NCM_LOG_ERROR(("MEMMAN_API_MemoryPoolCreateP failed: %#lx.",
                    l_ret));
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }

    NCM_LOG_INFO(("MEMMAN init succeeds"));

    /* NCM create its context */
    l_ret = ncm_client_mutex_init();
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to create the NCM client SYSTEMUTIL context: %#lx.",
                    l_ret));
        l_ret = MEMMAN_API_MemoryPoolDestroyP(G_NCM_CLIENT_MemoryPool);
        if (l_ret != MEMMAN_API_STATUS_OK)
        {
            NCM_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed: %#lx.",
                        l_ret));
        }
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }
    NCM_LOG_INFO(("SYSTEMUTIL init succeeds"));


    l_ret = ncm_comm_create(
            ncm_get_message,
            ncm_treat_event );
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to create the communication between the client and the server: %#lx.",
                    l_ret));
        (void)ncm_client_mutex_term();
        l_ret = MEMMAN_API_MemoryPoolDestroyP(G_NCM_CLIENT_MemoryPool);
        if (l_ret != MEMMAN_API_STATUS_OK)
        {
            NCM_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed: %#lx.",
                        l_ret));
        }
        l_ret = NCM_STATUS_FAILURE;
        goto out;
    }

    s_ncm_client_init_done = 1U;
out:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
    if (s_ncm_client_init_done > 0U)
    {
        NCM_LOG_INFO(("The NCM client library has been initialized %lu time%s.",
                    s_ncm_client_init_done, ((s_ncm_client_init_done>1U)?"s":"") ));
        NCM_LOG_FN_EXIT(l_ret);
    }
    else
    {
        /* No NCM_LOG_* can be used without previous succesful initialization */
    }
    return l_ret;
}

SYSTEM_STATUS NCM_Term(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_FAILURE, l_status = NCM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("NCM_Term");
    if (s_ncm_client_init_done == 1U)
    {
        DIAG_LOG_FN_ENTRY(NCM_DiagID);
        /*
         * It's the latest client
         * so we can terminate every thing
         */
        while (g_listeners != NULL)
        {
            ncm_ipc_msg_t   *l_ipc_msg = NULL;
            ncm_t           *l_ncm = NULL;

            NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

            if(g_listeners->client != NULL)
            {
            l_ncm = g_listeners->client;
            }
            /* ncm_remove_listener will update g_listeners */
            l_ret = ncm_remove_listener(l_ncm);
            NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
            NCM_COMMON_LOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");

            l_ipc_msg = ncm_msg_get(l_ncm->msg);
            l_ipc_msg->type = DESTROY_SESSION;

            l_ret = ncm_comm_send_msg(
                    (void *)l_ncm,
                    l_ncm->msg);
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Failed to send the DESTROY_SESSION "
                            "(%#lx) message to the server: %#lx.",
                            l_ncm, l_ret));
                l_status = l_ret;
            }

            l_ipc_msg = ncm_msg_read(l_ncm->msg);
            if ( l_ipc_msg->type == DESTROY_SESSION_RESP )
            {
                l_ret = l_ipc_msg->data.destroy_sess_resp.rtn_status;
                if ( !SYSTEM_STATUS_IS_OK(l_ret) )
                {
                    NCM_LOG_ERROR(("Failed to destroy the session "
                                "(%#lx): %#lx.", l_ncm, l_ret));
                    l_status = l_ret;
                }
            }
            else
            {
                NCM_LOG_ERROR(("Failed to recieve the answer "
                            "DESTROY_SESSION_RESP for session "
                            "(%#lx): %#lx.", l_ncm, l_ret));
                l_status = NCM_STATUS_FAILURE;
            }

            l_ret = ncm_msg_destroy( l_ncm->msg );
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Failed to destroy the message queue: %#lx.",
                            l_ret));
                l_status = NCM_STATUS_FAILURE;
            }
            /*
             * We shall erase the tag pointer in order
             * to be sure that we don't use this session anymore
             */
            NCM_COMMON_UNLOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");
            l_ret = SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(
                        ("Failed to destroy the NCM client session (%#x) mutex: %#x.",
                         l_ncm, l_ret));
                l_status = NCM_STATUS_FAILURE;
            }
            memset(l_ncm, 0, sizeof(*l_ncm));
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Freeing the session %#x.", l_ncm));
#endif
            NCM_CLIENT_FREE(l_ncm);
#ifdef DEBUG
            l_ncm = NULL;
#endif
        }
        NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

        /* Destroy the comminucation tunnel between the client and the server */
        l_ret = ncm_comm_destroy();
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to destroy the communication "
                        "with server: %#lx.", l_ret));
            l_status = NCM_STATUS_FAILURE;
        }
        /* NCM create its context */
        l_ret = ncm_client_mutex_term();
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to destroy the NCM client SYSTEMUTIL context: %#lx.",
                        l_ret));
            l_ret = NCM_STATUS_FAILURE;
        }
        NCM_LOG_INFO(("SYSTEMUTIL term succeeds"));


        /* Destroy the pool of MEMMAN */
        l_ret = MEMMAN_API_MemoryPoolDestroyP(G_NCM_CLIENT_MemoryPool);
        if (l_ret != MEMMAN_API_STATUS_OK)
        {
            NCM_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed: %#lx.",
                        l_ret));
            l_status = NCM_STATUS_FAILURE;
        }

        /* MEMMAN Term */
        l_ret = MEMMAN_API_Term();
        if (l_ret != MEMMAN_API_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to terminate MEMMAN: %#lx.",
                        l_ret));
            l_status = NCM_STATUS_FAILURE;
        }

        NCM_LOG_FN_EXIT(NCM_STATUS_OK);

        /* Terminate the DIAG LOG client library. */
        l_ret = DIAG_LOG_Term();
        if (l_ret != DIAG_LOG_STATUS_SUCCESS)
        {
            /* No log can be done. */
            l_status = NCM_STATUS_FAILURE;
        }
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

        s_ncm_client_init_done = 0U;
    }
    else
    {
        if (s_ncm_client_init_done > 0U)
        {
            DIAG_LOG_FN_ENTRY(NCM_DiagID);
            s_ncm_client_init_done--;
            NCM_LOG_INFO(("The NCM client library has been "
                        "terminated %lu time%s.",
                        s_ncm_client_init_done, ((s_ncm_client_init_done>1U)?"s":"") ));
            NCM_LOG_FN_EXIT(l_ret);
        }
        else
        {
            /*
             * Do not decrease s_ncm_client_init_done if the NCM client library
             * has not been previously initialized.
             */
        }
    }
    return l_status;
}

SYSTEM_STATUS NCM_SESSION_CreateSession(
        NCM_SESSION_Handle_t    * sessionHandle,
        NCM_SESSION_Listener_t    sListener,
        void                    * sUserContext )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    DIAG_DECLARE_FUNCTION("NCM_SESSION_CreateSession");

    if (s_ncm_client_init_done == 0U)
    {
        *sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;
        return NCM_STATUS_FAILURE;
    }

    DIAG_LOG_FN_ENTRY(NCM_DiagID);
    NCM_LOG_PARAMS(("sessionHandle = %#x, sListener = %#x, sUserContext = %#x", sessionHandle, sListener, sUserContext));

    /* we serialize the session creations */
    l_ret = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);

    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to lock the global NCM client mutex: %#x.", l_ret));
        *sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;
        NCM_LOG_FN_EXIT(l_st);
        return l_st;
    }

    l_ncm = NCM_CLIENT_ALLOC(sizeof(ncm_t));
    if (!l_ncm)
    {
        NCM_LOG_ERROR(("Failed to allocate the NCM client session (%lu bytes).", sizeof(ncm_t)));
        l_st = NCM_STATUS_FAILURE;
        goto out;
    }
#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated a session of %uo at address %#x.",
            sizeof(ncm_t), l_ncm));
#endif

    memset( l_ncm, 0, sizeof(ncm_t) );
    /* Maybe we should pass a context */
    l_ret = SYSTEMUTIL_THR_MutexInit(&(l_ncm->mtx), NULL, s_ncm_client_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to create the NCM client session mutex: %#x.", l_ret));
        l_st = NCM_STATUS_FAILURE;
        goto out;
    }
    l_ret = SYSTEMUTIL_THR_MutexLock(&(l_ncm->mtx));
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to lock the NCM client session (%#x) mutex: %#x.", l_ncm, l_ret));
        (void) SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
        l_st = NCM_STATUS_FAILURE;
        goto out;
    }
    l_ncm->config = NCM_CONFIG_UNDEF;
    l_ncm->listener = sListener;

    l_st = ncm_msg_create( &l_ncm->msg );
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_COMMON_UNLOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");
        (void) SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
        goto out;
    }
    l_st = ncm_add_listener(l_ncm);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        (void) ncm_msg_destroy( l_ncm->msg );
        NCM_COMMON_UNLOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");
        (void) SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
        goto out;
    }
    l_ncm->tag = K_SESSION_TAG;
    l_ncm->uc = sUserContext;
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CREATE_SESSION;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        (void) ncm_remove_listener(l_ncm);
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

        NCM_COMMON_UNLOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");
        (void) SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
        (void) ncm_msg_destroy( l_ncm->msg );
#ifdef DEBUG
        memset( &l_ncm, 0, sizeof(l_ncm));
#endif
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing the session %#x.", l_ncm));
#endif
        NCM_CLIENT_FREE(l_ncm);
        *sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;
        NCM_LOG_FN_EXIT(l_st);
        return l_st;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == CREATE_SESSION_RESP )
    {
        l_st = l_ipc_msg->data.create_sess_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
    if ( SYSTEM_STATUS_IS_OK(l_st) )
    {
        *sessionHandle = (NCM_SESSION_Handle_t)l_ncm;
        NCM_LOG_INFO(("The created sessionHandle is : %#x.", *sessionHandle));
    }
    else
    {
        NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        (void) ncm_remove_listener(l_ncm);
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

        NCM_COMMON_UNLOCK_MUTEX(&(l_ncm->mtx),"NCM client session mutex");
        (void) SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
        (void) ncm_msg_destroy( l_ncm->msg );
#ifdef DEBUG
        memset( &l_ncm, 0, sizeof(l_ncm));
#endif
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing the session %#x.", l_ncm));
#endif
        NCM_CLIENT_FREE(l_ncm);
        *sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;
    }

    ncm_client_free_handle_and_unlock( l_ncm );
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
out:
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
    if (l_ncm != NULL)
    {
#ifdef DEBUG
        memset( &l_ncm, 0, sizeof(l_ncm));
#endif
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing the session %#x.", l_ncm));
#endif
        NCM_CLIENT_FREE(l_ncm);
    }
    *sessionHandle = NCM_SESSION_ILLEGAL_HANDLE;
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_SESSION_DestroySession(NCM_SESSION_Handle_t sessionHandle)
{
    SYSTEM_STATUS       l_st  = NCM_STATUS_FAILURE;
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_SESSION_DestroySession");
    NCM_LOG_PARAMS(("sessionHandle = %#x", sessionHandle));

    l_ret = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to lock the NCM client mutex: %#lx.",
                        l_ret));
        l_st = NCM_STATUS_FAILURE;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        goto end;
    }

    l_st = ncm_remove_listener(l_ncm);

    l_ret = SYSTEMUTIL_THR_MutexUnlock(&s_ncm_client_mtx);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to unlock the NCM client mutex: %#lx.",
                    l_ret));
        l_st = NCM_STATUS_FAILURE;
        ncm_client_free_handle_and_unlock(l_ncm);
        goto end;
    }

    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        ncm_client_free_handle_and_unlock(l_ncm);
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DESTROY_SESSION;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        ncm_client_free_handle_and_unlock(l_ncm);
        goto end;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == DESTROY_SESSION_RESP )
    {
        l_st = l_ipc_msg->data.destroy_sess_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
    if ( SYSTEM_STATUS_IS_OK(l_st) )
    {
        l_st = ncm_msg_destroy( l_ncm->msg );
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            NCM_LOG_ERROR(
                    ("Failed to destroy the message queue: %#x.", l_st));
        }
        else
        {
            l_ncm->msg = NULL;
            NCM_COMMON_UNLOCK_MUTEX( &(l_ncm->mtx) , "NCM client session mutex" );
            l_st = SYSTEMUTIL_THR_MutexDestroy(&(l_ncm->mtx));
            if (!SYSTEM_STATUS_IS_OK(l_st))
            {
                NCM_LOG_ERROR(
                        ("Failed to destroy the NCM client session (%#x) mutex: %#x.",
                         l_ncm, l_st));
            }
            memset(l_ncm, 0, sizeof(*l_ncm));
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Freeing the session %#x.", l_ncm));
#endif
            NCM_CLIENT_FREE(l_ncm);
            l_st = NCM_STATUS_OK;
        }
    }
    if ( !SYSTEM_STATUS_IS_OK(l_st) )
    {
        NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

        if (ncm_add_listener(l_ncm) != NCM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to add back the ncm in the listener list."));
        }

        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        ncm_client_free_handle_and_unlock( l_ncm );
    }
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


static SYSTEM_STATUS ncm_remove_all_evts(
    ncm_t                   *ncm )
{
    ncm->nb_evts = 0U;
    return NCM_STATUS_OK;
}

static int32_t ncm_event_cmp (
    const NCM_SESSION_Event_t   *event1,
    const NCM_SESSION_Event_t   *event2 )
{
    int32_t l_cmp = -1;

    if (event1->events == event2->events)
    {
        switch(NCM_SESSION_EVENT_GET_SUBSCR_CONTENT_TYPE(event1->events))
        {
            case NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME:
            {
                l_cmp = strncmp(event1->ncm_event_u.interface,
                                event2->ncm_event_u.interface,
                                (size_t)IF_NAMESIZE);
                break;
            }
            case CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME):
            {
                size_t l_event1_interface_length = strlen(event1->ncm_event_u.interface);
                size_t l_event2_interface_length = strlen(event2->ncm_event_u.interface);

                if ((0U != l_event1_interface_length) &&
                    (0U != l_event2_interface_length))
                {
                    if (l_event1_interface_length == l_event2_interface_length)
                    {
                        l_cmp = strncmp(event1->ncm_event_u.interface,
                                        event2->ncm_event_u.interface,
                                        (size_t)IF_NAMESIZE);
                    }
                    else
                    {
                        /* As the length is not the same, the interfaces are different. */
                        l_cmp = -1;
                    }
                }
                else
                {
                    l_cmp = 0;
                }
                break;
            }
            case NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG:
            {
                if(event1->ncm_event_u.config == event2->ncm_event_u.config)
                {
                    l_cmp = 0;
                }
                break;
            }
            case NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE:
            {
                if (event1->ncm_event_u.portMappingHandle == event2->ncm_event_u.portMappingHandle)
                {
                    l_cmp = 0;
                }
                break;
            }
            case CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE):
            {
                if ((event1->ncm_event_u.portMappingHandle != NCM_PORTMAPPING_INVALID_HANDLE)
                    && (event2->ncm_event_u.portMappingHandle != NCM_PORTMAPPING_INVALID_HANDLE))
                {
                    l_cmp = (event1->ncm_event_u.portMappingHandle == event2->ncm_event_u.portMappingHandle) ? 0 : -1;
                }
                else
                {
                    l_cmp = 0;
                }
                break;
            }
            case NCM_SESSION_EVENT_CONTENT_TYPE_NONE:
            case NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF:
            default:
            {
                l_cmp = 0;
                break;
            }
        }
    }
    return l_cmp;
}

static SYSTEM_STATUS ncm_add_event(
    ncm_t                       *ncm,
    const NCM_SESSION_Event_t   *event )
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    uint32_t l_i;

    if ( ncm->nb_evts >= (K_NB_MAX_EVTS-1U) )
    {
        return NCM_STATUS_NO_MEMORY;
    }
    for(l_i = 0U; l_i < ncm->nb_evts; l_i++)
    {
        if (ncm_event_cmp(&ncm->evts_ex[l_i], event) == 0)
        {
            return NCM_STATUS_EXIST;
        }
    }

    memcpy( &ncm->evts_ex[ncm->nb_evts],
            event,
            sizeof(NCM_SESSION_Event_t) );
    ncm->nb_evts++;
    return l_ret;
}

static SYSTEM_STATUS ncm_del_event(
    ncm_t                       *ncm,
    const NCM_SESSION_Event_t   *event )
{
    uint32_t l_i;
    SYSTEM_STATUS l_ret = NCM_STATUS_NO_EXIST;

    for (l_i = 0U;
         l_i < ncm->nb_evts;
         l_i++)
    {
        /* Looking for the event in the list */
        if (ncm_event_cmp(&ncm->evts_ex[l_i],event) == 0)
        {
            if ((l_i+1U) < ncm->nb_evts)
            {
                /* Overwrite the next events on it */
                memmove(&ncm->evts_ex[l_i],
                        &ncm->evts_ex[l_i+1U],
                        ((size_t)(ncm->nb_evts-1U)-(size_t)l_i) * sizeof(NCM_SESSION_Event_t));
            }
            ncm->nb_evts--;
            l_ret = NCM_STATUS_OK;
            break;
        }
    }

    return l_ret;
}


static SYSTEM_STATUS ncm_session_no_monitor_events (
        ncm_t                * l_ncm,
        const NCM_SESSION_Event_t  * sEvents,
        uint32_t               sNumEvents)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    ncm_ipc_msg_t * l_ipc_msg = NULL;
    uint32_t        l_i;

    NCM_LOG_FN_ENTRY("ncm_session_no_monitor_events");

    l_ipc_msg = ncm_msg_get(l_ncm->msg);

    for( l_i=0U; l_i<sNumEvents; l_i++ )
    {
        l_ipc_msg->type = NO_MONITOR_EVENTS;

        memcpy( &l_ipc_msg->data.no_monitor_evt.evt,
                sEvents+l_i,
                sizeof(NCM_SESSION_Event_t) );

        l_status = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send ipc message: %#lx.", l_status));
        }
        else
        {

            l_ipc_msg = ncm_msg_read(l_ncm->msg);
            if ( l_ipc_msg->type != NO_MONITOR_EVENTS_RESP )
            {
                NCM_LOG_ERROR(("Failed to get response message: invalid message type %lu (!=%lu).",
                                l_ipc_msg->type, NO_MONITOR_EVENTS_RESP));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                l_status = l_ipc_msg->data.no_monitor_evt_resp.rtn_status;
                if ( !SYSTEM_STATUS_IS_OK(l_status) )
                {
                    NCM_LOG_ERROR(("The event could not be unsubscribed: %#lx", l_status));
                }
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS NCM_SESSION_MonitorEvents(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_SESSION_Event_t * sEvents,
        uint32_t                    sNumEvents)
{
    SYSTEM_STATUS   l_ret    = NCM_STATUS_OK;
    SYSTEM_STATUS   l_st     = NCM_STATUS_OK;
    uint32_t        l_i = 0U, l_j = 0U;
    ncm_t           *l_ncm = NULL;
    ncm_ipc_msg_t   *l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_SESSION_MonitorEvents");
    NCM_LOG_PARAMS(("sessionHandle = %#x, sEvents = %#x, sNumEvents = %u", sessionHandle, sEvents, sNumEvents));

    NCM_IF_NULL_PARAM_GOTO_END(sEvents);

    for (l_i=0U; l_i<sNumEvents; l_i++)
    {
        /*lint -save -e506 As it is a MACRO, the params seem constant for lint */
        NCM_COMMON_DISPLAY_EVENT( sEvents[l_i] , PARAMS , false );
        /*lint -restore */
    }

    l_st = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        l_st = NCM_STATUS_FAILURE;
        goto end;
    }


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        goto end;
    }

    for( l_i=0U; l_i<sNumEvents; l_i++)
    {
        if ( sEvents[l_i].events == NCM_SESSION_EVENT_TYPE_NONE )
        {
            /* Remove all events from client list */
            l_st = ncm_remove_all_evts(l_ncm);
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                goto out_with_unlock;               /* If error, exit the loop */
            }
        }
        else
        {
            /* Insert in the client's list all the events that will be monitored */
            l_st = ncm_add_event( l_ncm, &sEvents[l_i]);
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                goto out_locked_with_error;    /* If error, exit the loop */
            }
        }
    }
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

    /* Subscribe to events in the server */
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    for( l_j=0U; l_j<sNumEvents; l_j++ )
    {
        l_ipc_msg->type = MONITOR_EVENTS;
        memcpy( &l_ipc_msg->data.monitor_evt.evt,
                sEvents+l_j,
                sizeof(NCM_SESSION_Event_t) );

        l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto out_with_error;
        }

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == MONITOR_EVENTS_RESP )
        {
            l_st = l_ipc_msg->data.monitor_evt_resp.rtn_status;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                /* If an event is not successfully subscribed, we unsubscribe the previous ones. */
                l_ret = ncm_session_no_monitor_events(
                        l_ncm,
                        sEvents,
                        l_j/*+1U*/);      /* We should not try to unsubscribe the current event as it was unsuccessfully subscribed. */
#ifdef NCM_DEBUG
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to unsubscribe events in server: %#lx.",
                                l_ret));
                }
#endif /* NCM_DEBUG */
                goto out_with_error; /* Exit the loop */
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
        }
    }

    ncm_client_free_handle_and_unlock( l_ncm );
    goto end;
out_with_error:
    NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
out_locked_with_error:
    /* We shall be locked before going to here. */
    /* l_i is the number of events previously subscribed in the client part. */
    /* The events previously inserted in the client's list and that will not be monitored must be deleted from the list. */
    for (l_j = 0U; l_j < l_i; l_j++)
    {
        l_ret = ncm_del_event(l_ncm,
                              sEvents + l_j);
#ifdef NCM_DEBUG
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to unsubscribe events in client: %#lx.",
                           l_ret));
        }
#endif /* NCM_DEBUG */
    }
out_with_unlock:
    ncm_client_free_handle_and_unlock( l_ncm );
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_SESSION_UnmonitorEvents(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_SESSION_Event_t * sEvents,
        uint32_t                    sNumEvents)
{
    SYSTEM_STATUS   l_ret    = NCM_STATUS_OK;
    SYSTEM_STATUS   l_st     = NCM_STATUS_OK;
    uint32_t        l_i = 0U, l_j = 0U;
    ncm_t           *l_ncm = NULL;

    NCM_LOG_FN_ENTRY("NCM_SESSION_UnmonitorEvents");
    NCM_LOG_PARAMS(("sessionHandle = %#x, sEvents = %#x, sNumEvents = %u", sessionHandle, sEvents, sNumEvents));

    NCM_IF_NULL_PARAM_GOTO_END(sEvents);

    for (l_i=0U; l_i<sNumEvents; l_i++)
    {
        /*lint -save -e506 As it is a MACRO, the params seem constant for lint */
        NCM_COMMON_DISPLAY_EVENT( sEvents[l_i] , PARAMS , false );
        /*lint -restore */
    }

    NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        goto end;
    }

#if 0   /* Should not happen. */
    for( l_i=0U; l_i<sNumEvents; l_i++)
    {
        if ( sEvents[l_i].events == NCM_SESSION_EVENT_TYPE_NONE )
        {
            /* Remove all events from client list */
            l_st = ncm_remove_all_evts(l_ncm);
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                goto out_with_unlock;               /* If error, exit the loop */
            }
        }
        else
        {
            /* Insert in the client's list all the events that will be monitored */
            l_st = ncm_add_event( l_ncm, &sEvents[l_i]);
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                goto out_locked_with_error;    /* If error, exit the loop */
            }
        }
    }
#endif
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

    l_ret = ncm_session_no_monitor_events(l_ncm, sEvents, sNumEvents);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to unsubscribe events in server: %#x.",
                l_ret));
        /*goto end;*/ /* Continue and try to remove events from client side. */
    }

    NCM_COMMON_LOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");

    /* Unsubscribe from events in the client. */
    for (l_j = 0U; l_j < l_i; l_j++)
    {
        l_ret = ncm_del_event(l_ncm, sEvents + l_j);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to unsubscribe events in client: %#x.",
                           l_ret));
            l_st = l_ret;
            goto out_with_unlock;               /* If error, exit the loop */
        }
    }

out_with_unlock:
    ncm_client_free_handle_and_unlock( l_ncm );
    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_SESSION_GetMonitoredEvents(
    NCM_SESSION_Handle_t        sessionHandle,
    NCM_SESSION_Event_t       * sEvents,
    uint32_t                    sNumEvents,
    uint32_t                  * sNumEventsReturned )
{
    SYSTEM_STATUS   l_st = NCM_STATUS_FAILURE;
    ncm_t         * l_ncm = NULL;
    uint32_t        l_i = 0U;

    NCM_LOG_FN_ENTRY(("NCM_SESSION_GetMonitoredEvents"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, sEvents = %#x, sNumEvents = %u, sNumEventsReturned = %#x",
                sessionHandle, sEvents, sNumEvents, sNumEventsReturned));

    NCM_IF_NULL_PARAM_GOTO_END(sEvents);
    NCM_IF_NULL_PARAM_GOTO_END(sNumEventsReturned);

    l_st = SYSTEMUTIL_THR_MutexLock(&s_ncm_client_mtx);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        l_st = NCM_STATUS_FAILURE;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
        goto end;
    }

    *sNumEventsReturned = l_ncm->nb_evts;
    if ( *sNumEventsReturned > sNumEvents )
    {
        *sNumEventsReturned = sNumEvents;
        l_st = NCM_STATUS_OVERFLOW;
    }
    else
    {
        l_st = NCM_STATUS_OK;
    }

    /*copy ext event to normal event*/
    for(l_i =0; l_i<*sNumEventsReturned; l_i++)
    {
        memcpy( &sEvents[l_i],
                l_ncm->evts_ex,
                sizeof(NCM_SESSION_Event_t) );
    }

/*
    memcpy( sEvents,
            l_ncm->evts,
            (size_t)(*sNumEventsReturned) * sizeof(NCM_SESSION_Event_t) );*/

    ncm_client_free_handle_and_unlock( l_ncm );

    NCM_COMMON_UNLOCK_MUTEX(&s_ncm_client_mtx,"global NCM client mutex");
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_SESSION_GetEventContentType(
        NCM_SESSION_EventType_t         eventType,
        NCM_SESSION_EventContentType_t *contentType)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("NCM_SESSION_GetEventContentType"));
    NCM_LOG_PARAMS(("eventType = %#x, contentType = %#x", eventType, contentType));


    if (!NCM_SESSION_EVENT_IS_VALID(eventType))
    {
        NCM_LOG_ERROR(("Invalid event type %#x.", eventType));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    *contentType = NCM_SESSION_EVENT_GET_CONTENT_TYPE(eventType);

Error:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_ROUTES_AddRoute(
    NCM_SESSION_Handle_t    sessionHandle,
    const NCM_Route_t           * rtRoute )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_ROUTES_AddRoute"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, rtRoute = %#x", sessionHandle, rtRoute));

    NCM_IF_NULL_PARAM_GOTO_END(rtRoute);
    NCM_COMMON_DISPLAY_ROUTE(rtRoute, PARAMS);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = ADD_ROUTE;
    memcpy( &l_ipc_msg->data.add_route.rt,
            rtRoute,
            sizeof(NCM_Route_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm, l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == ADD_ROUTE_RESP )
    {
        l_st = l_ipc_msg->data.add_route_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_ROUTES_DelRoute(
    NCM_SESSION_Handle_t    sessionHandle,
    const NCM_Route_t           * rtRoute)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_ROUTES_DelRoute"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, rtRoute = %#x", sessionHandle, rtRoute));

    if (rtRoute == NULL)
    {
        NCM_LOG_ERROR(("rtRoute is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_COMMON_DISPLAY_ROUTE(rtRoute, PARAMS);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DEL_ROUTE;
    memcpy( &l_ipc_msg->data.del_route.rt,
            rtRoute,
            sizeof(NCM_Route_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == DEL_ROUTE_RESP )
    {
        l_st = l_ipc_msg->data.del_route_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_ROUTES_GetEntries(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_Route_t           * rtRoutes,
    uint32_t                rtNumRoutes,
    uint32_t              * rtNumRoutesReturned,
    uint32_t                rtFilter )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS        l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_ROUTES_GetEntries"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, rtRoutes = %#x, rtNumRoutes = %u, rtNumRoutesReturned = %#x, rtFilter = %#x",
                sessionHandle, rtRoutes, rtNumRoutes, rtNumRoutesReturned, rtFilter));

    if (((rtRoutes == NULL) && (rtNumRoutes != 0U)) ||
        (rtNumRoutesReturned == NULL))
    {
        l_st = NCM_STATUS_INVALID_PARAMETER;
        if (rtNumRoutesReturned != NULL)
        {
            *rtNumRoutesReturned = 0U;
        }
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        *rtNumRoutesReturned = 0U;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = ROUTES_GET_NB_ENTRIES;
    l_ipc_msg->data.rt_get_nb_entries.filter = rtFilter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *rtNumRoutesReturned = 0U;
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == ROUTES_GET_NB_ENTRIES_RESP )
    {
        l_st = l_ipc_msg->data.rt_get_nb_entries_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint32_t l_index = 0U, l_max_index = 0U;

            *rtNumRoutesReturned =
                l_ipc_msg->data.rt_get_nb_entries_resp.nb_routes;
            NCM_LOG_INFO(("The number of routes in conf is : %lu.", *rtNumRoutesReturned));
            if ((rtNumRoutes > 0U)
                && (*rtNumRoutesReturned > 0U))
            {
                if ( *rtNumRoutesReturned <= rtNumRoutes )
                {
                    l_max_index = *rtNumRoutesReturned;
                }
                else
                {
                    l_max_index = rtNumRoutes;
                }
                /*
                 * Translate number of entries into max index : -1
                 */
                if (l_max_index >= 1U)
                {
                    l_max_index -= 1U;
                }
                else
                {
                    l_max_index = 0U;
                }
                for(l_index = 0U;
                    l_index <= l_max_index;
                    l_index++)
                {
                    l_ipc_msg->type = ROUTES_GET_ENTRY;
                    if (l_index == l_max_index)
                    {
                        /*
                         * we shall always finish the last query
                         * by the max index in order to inform the NCM server
                         * to delete the cached list.
                         */
                        l_ipc_msg->data.rt_get_entry.route_index =
                            (*rtNumRoutesReturned - 1U);
                    }
                    else
                    {
                        l_ipc_msg->data.rt_get_entry.route_index =
                            l_index;
                    }
                    l_st = ncm_comm_send_msg(
                            (void *)l_ncm,
                            l_ncm->msg);
                    if (!SYSTEM_STATUS_IS_OK(l_st))
                    {
                        goto Error;
                    }

                    l_ipc_msg = ncm_msg_read(l_ncm->msg);
                    if ( l_ipc_msg->type == ROUTES_GET_ENTRY_RESP )
                    {
                        l_st = l_ipc_msg->data.rt_get_entry_resp.rtn_status;
                        if ( SYSTEM_STATUS_IS_OK(l_st) )
                        {
                            memcpy( (rtRoutes + l_index),
                                    &l_ipc_msg->data.rt_get_entry_resp.rt,
                                    sizeof(NCM_Route_t) );
                        }
                        else
                        {
                            goto Error;
                        }
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
                        l_st = NCM_STATUS_FAILURE;
                        goto Error;
                    }
                }
                l_st = NCM_STATUS_OK;
            }
            else
            {
                if (*rtNumRoutesReturned > 0U)
                {
                    l_st = NCM_STATUS_OVERFLOW;
                }
            }
        }
        else
        {
            *rtNumRoutesReturned = 0U;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    if ((rtNumRoutesReturned != NULL) &&
        (*rtNumRoutesReturned != 0U) &&
        (*rtNumRoutesReturned > rtNumRoutes))
    {
        l_st = NCM_STATUS_OVERFLOW;
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DNS_GetServers(
    NCM_SESSION_Handle_t       sessionHandle,
    struct sockaddr_storage  * dnsAddresses,
    uint8_t                    dnsNumAddresses,
    uint8_t                  * dnsNumAddressesReturned )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS        l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_DNS_GetServers"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, dnsAddresses = %#x, dnsNumAddresses = %#x, dnsNumAddressesReturned = %#x",
                sessionHandle, dnsAddresses, dnsNumAddresses, dnsNumAddressesReturned));

    if (((dnsAddresses == NULL) && (dnsNumAddresses != 0U)) ||
        (dnsNumAddressesReturned == NULL))
    {
        l_st = NCM_STATUS_INVALID_PARAMETER;
        if (dnsNumAddressesReturned != NULL)
        {
            *dnsNumAddressesReturned = 0U;
        }
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        *dnsNumAddressesReturned = 0U;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DNS_GET_NB_SERVERS;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *dnsNumAddressesReturned = 0U;
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == DNS_GET_NB_SERVERS_RESP )
    {
        l_st = l_ipc_msg->data.dns_get_nb_srv_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint8_t l_index = 0U, l_max_index = 0U;

            *dnsNumAddressesReturned =
                l_ipc_msg->data.dns_get_nb_srv_resp.nb_dns;
            NCM_LOG_INFO(("The number of DNS server addresses in conf is : %lu.", *dnsNumAddressesReturned));
            if ((dnsNumAddresses > 0U)
                && (*dnsNumAddressesReturned > 0U))
            {
                if ( *dnsNumAddressesReturned <= dnsNumAddresses )
                {
                    l_max_index = *dnsNumAddressesReturned;
                }
                else
                {
                    l_max_index = dnsNumAddresses;
                }
                /*
                 * Translate number of entries into max index : -1
                 */
                if (l_max_index >= 1U)
                {
                    l_max_index -= 1U;
                }
                else
                {
                    l_max_index = 0U;
                }
                for(l_index = 0U;
                    l_index <= l_max_index;
                    l_index++)
                {
                    l_ipc_msg->type = DNS_GET_SERVER;
                    if (l_index == l_max_index)
                    {
                        /*
                         * we shall always finish the last query
                         * by the max index in order to inform the NCM server
                         * to delete the cached list.
                         */
                        l_ipc_msg->data.dns_get_srv.dns_index =
                            (*dnsNumAddressesReturned - 1U);
                    }
                    else
                    {
                        l_ipc_msg->data.dns_get_srv.dns_index =
                            l_index;
                    }
                    l_st = ncm_comm_send_msg(
                            (void *)l_ncm,
                            l_ncm->msg);
                    if (!SYSTEM_STATUS_IS_OK(l_st))
                    {
                        goto Error;
                    }

                    l_ipc_msg = ncm_msg_read(l_ncm->msg);
                    if ( l_ipc_msg->type == DNS_GET_SERVER_RESP )
                    {
                        l_st = l_ipc_msg->data.dns_get_srv_resp.rtn_status;
                        if ( SYSTEM_STATUS_IS_OK(l_st) )
                        {
                            memcpy( (dnsAddresses + l_index),
                                    &l_ipc_msg->data.dns_get_srv_resp.dns,
                                    sizeof(*dnsAddresses) );
                        }
                        else
                        {
                            goto Error;
                        }
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
                        l_st = NCM_STATUS_FAILURE;
                        goto Error;
                    }
                }
                l_st = NCM_STATUS_OK;
            }
            else
            {
                if (*dnsNumAddressesReturned > 0U)
                {
                    l_st = NCM_STATUS_OVERFLOW;
                }
            }
        }
        else
        {
            *dnsNumAddressesReturned = 0U;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    if ((dnsNumAddressesReturned != NULL) &&
        (*dnsNumAddressesReturned != 0U) &&
        (*dnsNumAddressesReturned > dnsNumAddresses))
    {
        l_st = NCM_STATUS_OVERFLOW;
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DNS_SetServers(
    NCM_SESSION_Handle_t       sessionHandle,
    const struct sockaddr_storage  * dnsAddresses,
    uint8_t                    dnsNumAddresses )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    uint8_t             l_i = 0U;
#ifndef DIAG_RELEASE
    char                l_addr[INET6_ADDRSTRLEN];
#endif

    NCM_LOG_FN_ENTRY(("NCM_DNS_SetServers"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, dnsAddresses = %#x, dnsNumAddresses = %u",
                sessionHandle, dnsAddresses, dnsNumAddresses));

    if ((dnsAddresses == NULL) &&
        (dnsNumAddresses != 0U))
    {
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DNS_SET_NB_SERVERS;
    l_ipc_msg->data.dns_set_nb_srv.nb_addr = dnsNumAddresses;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == DNS_SET_NB_SERVERS_RESP )
    {
        l_st = l_ipc_msg->data.dns_set_nb_srv_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            for(l_i=0U;
                l_i<dnsNumAddresses;
                l_i++)
            {
#ifndef DIAG_RELEASE
                (void)ncm_common_display_sockaddr_storage(dnsAddresses+l_i, l_addr, sizeof(l_addr));
                NCM_LOG_PARAMS(("dnsAddresses[%u] = %s", l_i, l_addr));
#endif
                l_ipc_msg->type = DNS_SET_SERVER;
                memcpy( &l_ipc_msg->data.dns_set_srv.dns,
                        dnsAddresses+l_i,
                        sizeof(struct sockaddr_storage) );
                l_ipc_msg->data.dns_set_srv.dns_index = l_i;
                l_st = ncm_comm_send_msg(
                                (void *)l_ncm,
                                l_ncm->msg);
                if (!SYSTEM_STATUS_IS_OK(l_st))
                {
                    goto Error;
                }

                l_ipc_msg = ncm_msg_read(l_ncm->msg);
                if ( l_ipc_msg->type != DNS_SET_SERVER_RESP )
                {
                    NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
                    l_st = NCM_STATUS_FAILURE;
                }
                else
                {
                    l_st = l_ipc_msg->data.dns_set_srv_resp.rtn_status;
                }
                if (!SYSTEM_STATUS_IS_OK(l_st))
                {
                    goto Error;
                }
            }
            l_st = NCM_STATUS_OK;
            goto Error;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DNS_GetCurrentServers(
        NCM_SESSION_Handle_t            sessionHandle,
        struct sockaddr_storage       * dnsAddresses,
        uint8_t                         dnsNumAddresses,
        uint8_t                       * dnsNumAddressesReturned,
        uint32_t                        filter)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS        l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_DNS_GetCurrentServers"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, dnsAddresses = %#x, dnsNumAddresses = %#x, dnsNumAddressesReturned = %#x, filter = %#x",
                sessionHandle, dnsAddresses, dnsNumAddresses, dnsNumAddressesReturned, filter));

    NCM_IF_NULL_PARAM_GOTO_END(dnsNumAddressesReturned);
    NCM_IF_NOT_TRUE_GOTO_END((0U == dnsNumAddresses)
                            || ((0U != dnsNumAddresses) && (NULL != dnsAddresses)));

    *dnsNumAddressesReturned = 0U;


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DNS_GET_CURRENT_SERVERS;
    l_ipc_msg->data.dns_get_current_servers.dnsNumAddresses = dnsNumAddresses;
    l_ipc_msg->data.dns_get_current_servers.filter = filter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    NCM_LOG_INFO(("Get current DNS servers:"));

    do
    {

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == DNS_GET_CURRENT_SERVERS_RESP )
        {
            /* Received an entry. Copy it in client buffer. */
            if (l_ipc_msg->data.dns_get_current_servers_resp.rtn_status == 0U)
            {
                NCM_LOG_INFO(("\t.dnsAddressIndex = #%u:", l_ipc_msg->data.dns_get_current_servers_resp.dnsAddressIndex));
                NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&l_ipc_msg->data.dns_get_current_servers_resp.dnsAddress, 0U, INFO);

                memcpy(&dnsAddresses[l_ipc_msg->data.dns_get_current_servers_resp.dnsAddressIndex],
                        &l_ipc_msg->data.dns_get_current_servers_resp.dnsAddress,
                        sizeof(dnsAddresses[l_ipc_msg->data.dns_get_current_servers_resp.dnsAddressIndex]));
            }
            else    /* This is the last message, which contains the action result. */
            {
                NCM_LOG_INFO(("\t.dnsNumAddressesReturned #%u:", l_ipc_msg->data.dns_get_current_servers_resp.dnsNumAddressesReturned));
                NCM_LOG_INFO(("\t.status %#x:", l_ipc_msg->data.dns_get_current_servers_resp.rtn_status));

                *dnsNumAddressesReturned = l_ipc_msg->data.dns_get_current_servers_resp.dnsNumAddressesReturned;
                l_st = l_ipc_msg->data.dns_get_current_servers_resp.rtn_status;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %#x.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
    } while (l_ipc_msg->data.dns_get_current_servers_resp.rtn_status == 0U);

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IF_GetAddresses(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t    ifName,
    NCM_IF_Address_t     * ifAddresses,
    uint32_t               ifNumAddresses,
    uint32_t             * ifNumAddressesReturned,
    uint32_t               ifFilter)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS        l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("NCM_IF_GetAddresses"));
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifAddresses = %#x, ifNumAddresses = %u, ifNumAddressesReturned = %#x, ifFilter = %#x", sessionHandle, ifName, ifAddresses, ifNumAddresses, ifNumAddressesReturned, ifFilter));

    if (((ifAddresses == NULL) && (ifNumAddresses != 0U)) ||
        (ifNumAddressesReturned == NULL))
    {
        l_st = NCM_STATUS_INVALID_PARAMETER;
        if (ifNumAddressesReturned != NULL)
        {
            *ifNumAddressesReturned = 0U;
        }
        goto end;
    }

    if (!NCM_IS_ADDRESS_FILTER_VALID(ifFilter))
    {
        NCM_LOG_ERROR(("Invalid filter: %#lx", ifFilter));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        *ifNumAddressesReturned = 0U;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_NB_ADDRESSES;
    strncpy(l_ipc_msg->data.if_get_nb_addr.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.if_get_nb_addr.filter = ifFilter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *ifNumAddressesReturned = 0U;
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_NB_ADDRESSES_RESP )
    {
        l_st = l_ipc_msg->data.if_get_nb_addr_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint32_t l_index = 0U, l_max_index = 0U;

            *ifNumAddressesReturned =
                l_ipc_msg->data.if_get_nb_addr_resp.nb_addresses;
            NCM_LOG_INFO(("The number of IP addresses on the interface \"%s\" in conf is : %lu.",
                        ifName, *ifNumAddressesReturned));
            if ((ifNumAddresses > 0U)
                && (*ifNumAddressesReturned > 0U))
            {
                if ( *ifNumAddressesReturned <= ifNumAddresses )
                {
                    l_max_index = *ifNumAddressesReturned;
                }
                else
                {
                    l_max_index = ifNumAddresses;
                }
                /*
                 * Translate number of entries into max index : -1
                 */
                if (l_max_index >= 1U)
                {
                    l_max_index -= 1U;
                }
                else
                {
                    l_max_index = 0U;
                }
                for(l_index = 0U;
                    l_index <= l_max_index;
                    l_index++)
                {
                    l_ipc_msg->type = IF_GET_ADDRESS;
                    strncpy(l_ipc_msg->data.if_get_nb_addr.if_name,
                                ifName,
                                sizeof(NCM_IF_Name_t));
                    l_ipc_msg->data.if_get_addr.filter = ifFilter;
                    if (l_index == l_max_index)
                    {
                        /*
                         * we shall always finish the last query
                         * by the max index in order to inform the NCM server
                         * to delete the cached list.
                         */
                        l_ipc_msg->data.if_get_addr.add_index =
                            (*ifNumAddressesReturned - 1U);
                    }
                    else
                    {
                        l_ipc_msg->data.if_get_addr.add_index =
                            l_index;
                    }
                    l_st = ncm_comm_send_msg(
                            (void *)l_ncm,
                            l_ncm->msg);
                    if (!SYSTEM_STATUS_IS_OK(l_st))
                    {
                        goto Error;
                    }

                    l_ipc_msg = ncm_msg_read(l_ncm->msg);
                    if ( l_ipc_msg->type == IF_GET_ADDRESS_RESP )
                    {
                        l_st = l_ipc_msg->data.if_get_addr_resp.rtn_status;
                        if ( SYSTEM_STATUS_IS_OK(l_st) )
                        {
                            memcpy( (ifAddresses + l_index),
                                    &l_ipc_msg->data.if_get_addr_resp.if_addr,
                                    sizeof(NCM_IF_Address_t) );
                        }
                        else
                        {
                            goto Error;
                        }
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
                        l_st = NCM_STATUS_FAILURE;
                        goto Error;
                    }
                }
                l_st = NCM_STATUS_OK;
            }
            else
            {
                if (*ifNumAddressesReturned > 0U)
                {
                    l_st = NCM_STATUS_OVERFLOW;
                }
            }
        }
        else
        {
            *ifNumAddressesReturned = 0U;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    if ((ifNumAddressesReturned != NULL) &&
        (*ifNumAddressesReturned != 0U) &&
        (*ifNumAddressesReturned > ifNumAddresses))
    {
        l_st = NCM_STATUS_OVERFLOW;
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_AddAddress(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    const NCM_IF_Address_t     * ifAddress )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_AddAddress");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifAddress = %#x", sessionHandle, ifName, ifAddress));

    if (ifAddress == NULL)
    {
        NCM_LOG_ERROR(("ifAddress is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_COMMON_DISPLAY_ADDRESS(ifAddress, PARAMS);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_ADD_ADDRESS;
    strncpy( l_ipc_msg->data.if_add_addr.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.if_add_addr.if_addr,
            ifAddress,
            sizeof(NCM_IF_Address_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_ADD_ADDRESS_RESP )
    {
        l_st = l_ipc_msg->data.if_add_addr_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_DelAddress(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    const NCM_IF_Address_t     * ifAddress )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_DelAddress");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifAddress = %#x", sessionHandle, ifName, ifAddress));

    if (ifAddress == NULL)
    {
        NCM_LOG_ERROR(("ifAddress is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_COMMON_DISPLAY_ADDRESS(ifAddress, PARAMS);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_DEL_ADDRESS;
    strncpy( l_ipc_msg->data.if_del_addr.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.if_del_addr.if_addr,
            ifAddress,
            sizeof(NCM_IF_Address_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_DEL_ADDRESS_RESP )
    {
        l_st = l_ipc_msg->data.if_del_addr_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_SetFlags(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    const NCM_IF_Flags_t       * ifFlags )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_SetFlags");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifFlags = %#x", sessionHandle, ifName, ifFlags));

    if (ifFlags == NULL)
    {
        NCM_LOG_ERROR(("ifFlags is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_LOG_PARAMS(("*ifFlags = %#x", *ifFlags));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_SET_FLAGS;
    strncpy( l_ipc_msg->data.if_set_flags.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.if_set_flags.if_flags,
            ifFlags,
            sizeof(NCM_IF_Flags_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_SET_FLAGS_RESP )
    {
        l_st = l_ipc_msg->data.if_set_flags_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;

}

SYSTEM_STATUS NCM_IF_GetFlags(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    NCM_IF_Flags_t       * ifFlags )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetFlags");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifFlags = %#x", sessionHandle, ifName, ifFlags));

    if (ifFlags == NULL)
    {
        NCM_LOG_ERROR(("ifFlags is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_FLAGS;
    strncpy( l_ipc_msg->data.if_set_flags.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_FLAGS_RESP )
    {
        l_st = l_ipc_msg->data.if_get_flags_resp.rtn_status;
        memcpy( ifFlags,
                &l_ipc_msg->data.if_get_flags_resp.if_flags,
                sizeof(NCM_IF_Flags_t) );
        NCM_LOG_INFO(("The flags of \"%s\" are %#x.", ifName, *ifFlags));
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_GetHWAddress(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    NCM_IF_HWAddress_t   * ifHWAddress )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetHWAddress");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifHWAddress = %#x", sessionHandle, ifName, ifHWAddress));

    if (ifHWAddress == NULL)
    {
        NCM_LOG_ERROR(("ifHWAddress is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_HWADDR;
    strncpy( l_ipc_msg->data.if_get_hwaddr.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_HWADDR_RESP )
    {
        l_st = l_ipc_msg->data.if_get_hwaddr_resp.rtn_status;
        memcpy( ifHWAddress,
                &l_ipc_msg->data.if_get_hwaddr_resp.if_hwaddr,
                sizeof(NCM_IF_HWAddress_t) );
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_GetStats(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t    ifName,
    NCM_IF_Stats_t       * ifStats )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetStats");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifStats = %#x", sessionHandle, ifName, ifStats));

    if (ifStats == NULL)
    {
        NCM_LOG_ERROR(("ifStats is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_STATS;
    strncpy( l_ipc_msg->data.if_get_stats.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_STATS_RESP )
    {
        l_st = l_ipc_msg->data.if_get_stats_resp.rtn_status;
        if (SYSTEM_STATUS_IS_OK(l_ipc_msg->data.if_get_stats_resp.rtn_status))
        {
            memcpy( ifStats,
                    &l_ipc_msg->data.if_get_stats_resp.if_stats,
                    sizeof(NCM_IF_Stats_t) );
            NCM_LOG_INFO(("The returned statistics of the interface \"%s\" are:", ifName));
            NCM_LOG_INFO(("Number of bytes transmitted: %u.", ifStats->tx.bytes));
            NCM_LOG_INFO(("Number of packets sent: %u.", ifStats->tx.packetsSent));
            NCM_LOG_INFO(("Number of erroneous transmissions: %u.", ifStats->tx.packetErrors));
            NCM_LOG_INFO(("Number of packets dropped due to the transmission queue being full: %u.", ifStats->tx.packetsDropped));
            NCM_LOG_INFO(("Number of collisions on transmission: %u.", ifStats->tx.collisions));
            NCM_LOG_INFO(("Number of bytes received: %u.", ifStats->rx.bytes));
            NCM_LOG_INFO(("Number of packets received: %u.", ifStats->rx.packetsReceived));
            NCM_LOG_INFO(("Number of erroneous receptions: %u.", ifStats->rx.packetErrors));
            NCM_LOG_INFO(("Number of packets dropped due to the receive queue being full: %u.", ifStats->rx.packetsDropped));
            NCM_LOG_INFO(("Number of multicast packets received: %u.", ifStats->rx.multicast));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_ResetStats(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_ResetStats");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s", sessionHandle, ifName));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_RESET_STATS;
    strncpy( l_ipc_msg->data.if_reset_stats.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_RESET_STATS_RESP )
    {
        l_st = l_ipc_msg->data.if_reset_stats_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_SetMTU(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    const NCM_IF_MTU_t         * ifMtu )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_SetMTU");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifMtu = %#x", sessionHandle, ifName, ifMtu));

    if (ifMtu == NULL)
    {
        NCM_LOG_ERROR(("ifMtu is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_LOG_PARAMS(("*ifMtu = %#x", *ifMtu));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_SET_MTU;
    strncpy( l_ipc_msg->data.if_set_mtu.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.if_set_mtu.if_mtu,
            ifMtu,
            sizeof(NCM_IF_MTU_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_SET_MTU_RESP )
    {
        l_st = l_ipc_msg->data.if_set_mtu_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_GetMTU(
    NCM_SESSION_Handle_t   sessionHandle,
    const NCM_IF_Name_t          ifName,
    NCM_IF_MTU_t         * ifMtu )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetMTU");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifMtu = %#x", sessionHandle, ifName, ifMtu));

    if (ifMtu == NULL)
    {
        NCM_LOG_ERROR(("ifMtu is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_MTU;
    strncpy( l_ipc_msg->data.if_get_mtu.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_MTU_RESP )
    {
        l_st = l_ipc_msg->data.if_get_mtu_resp.rtn_status;
        memcpy( ifMtu,
                &l_ipc_msg->data.if_get_mtu_resp.if_mtu,
                sizeof(NCM_IF_MTU_t) );
        NCM_LOG_INFO(("The MTU of \"%s\" are %#x.", ifName, *ifMtu));
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_GetTransportPhysicalStatus(
    NCM_SESSION_Handle_t                       sessionHandle,
    const NCM_IF_Name_t                        ifName,
    NCM_IF_TransportPhysicalSettings_t       * ifTransportPhysicalSettings,
    bool                                     * ifTransportPhysicalCarrier )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetTransportPhysicalStatus");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, ifTransportPhysicalSettings = %#x, ifTransportPhysicalCarrier = %#x", sessionHandle, ifName, ifTransportPhysicalSettings, ifTransportPhysicalCarrier));

    if ((ifTransportPhysicalSettings == NULL) ||
        (ifTransportPhysicalCarrier == NULL))
    {
        NCM_LOG_ERROR(("ifTransportPhysicalSettings or ifTransportPhysicalCarrier is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_TRSP_PHYS_STAT;
    strncpy( l_ipc_msg->data.if_get_tr_ph_st.if_name,
            ifName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_TRSP_PHYS_STAT_RESP )
    {
        l_st = l_ipc_msg->data.if_get_tr_ph_st_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( ifTransportPhysicalSettings,
                    &l_ipc_msg->data.if_get_tr_ph_st_resp.if_phys_set,
                    sizeof(NCM_IF_TransportPhysicalSettings_t) );
            *ifTransportPhysicalCarrier =
                l_ipc_msg->data.if_get_tr_ph_st_resp.if_phys_carr;
            NCM_LOG_INFO(("The carrier is %sdetected.",*ifTransportPhysicalCarrier?"":"not "));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_DHCP_NegotiateLease(
    NCM_SESSION_Handle_t                 sessionHandle,
    const NCM_IF_Name_t                        ifDHCPName,
    const NCM_DHCPFlags_t                    * ifDHCPOptions )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_DHCP_NegotiateLease");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s, ifDHCPOptions = %#x", sessionHandle, ifDHCPName, ifDHCPOptions));

    if (ifDHCPOptions == NULL)
    {
        NCM_LOG_ERROR(("ifDHCPOptions is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_LOG_PARAMS(("*ifDHCPOptions = %#x",*ifDHCPOptions));
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_DHCP_NEGO_LEASE;
    strncpy( l_ipc_msg->data.if_dhcp_negolease.if_name,
            ifDHCPName,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.if_dhcp_negolease.if_dhcp_options,
            ifDHCPOptions,
            sizeof(NCM_DHCPFlags_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_DHCP_NEGO_LEASE_RESP )
    {
        l_st = l_ipc_msg->data.if_dhcp_negolease_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_DHCP_GetLease(
    NCM_SESSION_Handle_t           sessionHandle,
    const NCM_IF_Name_t            ifDHCPName,
    NCM_DHCPFlags_t              * ifDHCPOptions,
    NCM_IF_Address_t             * ifDHCPAddress,
    NCM_AddressString_t            ifDHCPGateway,
    NCM_AddressString_t            ifDHCPDNS[2] )
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_DHCP_GetLease");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s, ifDHCPOptions = %#x, ifDHCPAddress = %#x, ifDHCPGateway = %#x, ifDHCPDNS = %#x", sessionHandle, ifDHCPName, ifDHCPOptions, ifDHCPAddress, ifDHCPGateway, ifDHCPDNS));

    if ((ifDHCPOptions == NULL) ||
        (ifDHCPAddress == NULL))
    {
        NCM_LOG_ERROR(("ifDHCPOptions or ifDHCPAddress is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_DHCP_GET_LEASE;
    strncpy( l_ipc_msg->data.if_dhcp_getlease.if_name,
            ifDHCPName,
            sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_DHCP_GET_LEASE_RESP )
    {
        l_st = l_ipc_msg->data.if_dhcp_getlease_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( ifDHCPOptions,
                    &l_ipc_msg->data.if_dhcp_getlease_resp.if_dhcp_options,
                    sizeof(NCM_DHCPFlags_t) );
            memcpy( ifDHCPAddress,
                    &l_ipc_msg->data.if_dhcp_getlease_resp.if_dhcp_addr,
                    sizeof(NCM_IF_Address_t) );
            memcpy( ifDHCPGateway,
                    l_ipc_msg->data.if_dhcp_getlease_resp.if_dhcp_gw,
                    sizeof(NCM_AddressString_t) );
            memcpy( ifDHCPDNS,
                    l_ipc_msg->data.if_dhcp_getlease_resp.if_dhcp_dns,
                    2U * sizeof(NCM_AddressString_t) );
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_DHCP_Release(
    NCM_SESSION_Handle_t                 sessionHandle,
    const NCM_IF_Name_t                  ifDHCPName)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_IF_DHCP_Release");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s", sessionHandle, ifDHCPName));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_DHCP_RELEASE;
    strncpy( l_ipc_msg->data.if_dhcp_release.if_name,
            ifDHCPName,
            sizeof(NCM_IF_Name_t) );
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_DHCP_RELEASE_RESP )
    {
        l_st = l_ipc_msg->data.if_dhcp_release_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_DHCP6_NegotiateLease(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifDHCPName,
        const NCM_DHCPFlags_t   * ifDHCPOptions)
    {
        ncm_t             * l_ncm = NULL;
        ncm_ipc_msg_t     * l_ipc_msg = NULL;
        SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

        NCM_LOG_FN_ENTRY("NCM_IF_DHCP6_NegotiateLease");
        NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s, ifDHCPOptions = %#x", sessionHandle, ifDHCPName, ifDHCPOptions));

        if (ifDHCPOptions == NULL)
        {
            NCM_LOG_ERROR(("ifDHCPOptions is NULL."));
            l_st = NCM_STATUS_INVALID_PARAMETER;
            goto end;
        }
        NCM_LOG_PARAMS(("*ifDHCPOptions = %#x",*ifDHCPOptions));
        l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
        if ( NULL == l_ncm )
        {
            NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
            l_st = NCM_STATUS_INVALID_PARAMETER;
            goto end;
        }
        l_ipc_msg = ncm_msg_get(l_ncm->msg);
        memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
        l_ipc_msg->type = IF_DHCP6_NEGO_LEASE;
        strncpy( l_ipc_msg->data.if_dhcp6_negolease.if_name,
                ifDHCPName,
                sizeof(NCM_IF_Name_t) );
        memcpy( &l_ipc_msg->data.if_dhcp6_negolease.if_dhcp6_options,
                ifDHCPOptions,
                sizeof(NCM_DHCPFlags_t) );

        l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto Error;
        }

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == IF_DHCP6_NEGO_LEASE_RESP )
        {
            l_st = l_ipc_msg->data.if_dhcp6_negolease_resp.rtn_status;
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
        }
    Error:
        ncm_client_free_handle_and_unlock( l_ncm );
    end:
        NCM_LOG_FN_EXIT(l_st);
        return l_st;
    }



SYSTEM_STATUS NCM_IF_DHCP6_Release(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName)
    {
        ncm_t             * l_ncm = NULL;
        ncm_ipc_msg_t     * l_ipc_msg = NULL;
        SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
        NCM_LOG_FN_ENTRY("NCM_IF_DHCP6_Release");
        NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s", sessionHandle, ifDHCPName));

        l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
        if ( NULL == l_ncm )
        {
            NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
            l_st = NCM_STATUS_INVALID_PARAMETER;
            goto end;
        }
        l_ipc_msg = ncm_msg_get(l_ncm->msg);
        memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
        l_ipc_msg->type = IF_DHCP6_RELEASE;
        strncpy( l_ipc_msg->data.if_dhcp6_release.if_name,
                ifDHCPName,
                sizeof(NCM_IF_Name_t) );
        l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto Error;
        }

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == IF_DHCP6_RELEASE_RESP )
        {
            l_st = l_ipc_msg->data.if_dhcp6_release_resp.rtn_status;
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
        }
    Error:
        ncm_client_free_handle_and_unlock( l_ncm );
    end:
        NCM_LOG_FN_EXIT(l_st);
        return l_st;
    }



SYSTEM_STATUS NCM_IF_DHCP6_GetLease(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName,
        NCM_DHCPFlags_t       * ifDHCPOptions,
        NCM_IF_Address_t      * ifDHCPAddress,
        NCM_AddressString_t     ifDHCPGateway,
        NCM_AddressString_t     ifDHCPDNS[2])
    {
        ncm_t             * l_ncm = NULL;
        ncm_ipc_msg_t     * l_ipc_msg = NULL;
        SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

        NCM_LOG_FN_ENTRY("NCM_IF_DHCP6_GetLease");
        NCM_LOG_PARAMS(("sessionHandle = %#x, ifDHCPName = %s, ifDHCPOptions = %#x, ifDHCPAddress = %#x, ifDHCPGateway = %#x, ifDHCPDNS = %#x", sessionHandle, ifDHCPName, ifDHCPOptions, ifDHCPAddress, ifDHCPGateway, ifDHCPDNS));

        if ((ifDHCPOptions == NULL) ||
            (ifDHCPAddress == NULL))
        {
            NCM_LOG_ERROR(("ifDHCPOptions or ifDHCPAddress is NULL."));
            l_st = NCM_STATUS_INVALID_PARAMETER;
            goto end;
        }
        l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
        if ( NULL == l_ncm )
        {
            NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
            l_st = NCM_STATUS_INVALID_PARAMETER;
            goto end;
        }
        l_ipc_msg = ncm_msg_get(l_ncm->msg);
        memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
        l_ipc_msg->type = IF_DHCP6_GET_LEASE;
        strncpy( l_ipc_msg->data.if_dhcp6_getlease.if_name,
                ifDHCPName,
                sizeof(NCM_IF_Name_t) );

        l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto Error;
        }

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == IF_DHCP6_GET_LEASE_RESP )
        {
            l_st = l_ipc_msg->data.if_dhcp6_getlease_resp.rtn_status;
            if ( SYSTEM_STATUS_IS_OK(l_st) )
            {
                memcpy( ifDHCPOptions,
                        &l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_options,
                        sizeof(NCM_DHCPFlags_t) );
                NCM_LOG_INFO(("DHCPv6 options returned: %u",l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_options));
                memcpy( ifDHCPAddress,
                        &l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_addr,
                        sizeof(NCM_IF_Address_t) );
                NCM_LOG_INFO(("Address negotiated by DHCPv6: "));
                NCM_COMMON_DISPLAY_ADDRESS(&(l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_addr), INFO );
                memcpy( ifDHCPGateway,
                        l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_gw,
                        sizeof(NCM_AddressString_t) );
                NCM_LOG_INFO(("Gateway address negotiated by DHCPv6: %s", ifDHCPGateway));
                memcpy( ifDHCPDNS,
                        l_ipc_msg->data.if_dhcp6_getlease_resp.if_dhcp6_dns,
                        2U * sizeof(NCM_AddressString_t) );
                NCM_LOG_INFO(("Primary DNS address negotiated by DHCPv6: %s", ifDHCPDNS[0U]));
                NCM_LOG_INFO(("Secondary DNS address negotiated by DHCPv6: %s", ifDHCPDNS[1U]));
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
        }
    Error:
        ncm_client_free_handle_and_unlock( l_ncm );
    end:
        NCM_LOG_FN_EXIT(l_st);
        return l_st;
    }



SYSTEM_STATUS NCM_CONFIG_OpenConfiguration(
        NCM_SESSION_Handle_t  sessionHandle,
        NCM_Configuration_t   configuration)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_CONFIG_OpenConfiguration");
    NCM_LOG_PARAMS(("sessionHandle = %#x, configuration = %u(%s)",
                sessionHandle, configuration, NCM_COMMON_TRANSLATE_CONF_TO_STRING(configuration)));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = OPEN_CONF;
    l_ipc_msg->data.open_conf.conf = configuration;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == OPEN_CONF_RESP )
    {
        l_st = l_ipc_msg->data.open_conf_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            l_ncm->config = configuration;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_CONFIG_GetConfiguration(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_Configuration_t     * configuration)
{
    SYSTEM_STATUS l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    NCM_LOG_FN_ENTRY("NCM_CONFIG_GetConfiguration");
    NCM_LOG_PARAMS(("sessionHandle = %#x, configuration = %#x", sessionHandle, configuration));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    if ( configuration == NULL )
    {
        NCM_LOG_ERROR(("configuration is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (( l_ncm->config <= NCM_CONFIG_UNDEF ) ||
            ( l_ncm->config >= NCM_CONFIG_LASTVALUE ))
        {
            l_st = NCM_STATUS_NO_CONFIG;
        }
        else
        {
            *configuration = l_ncm->config;
            NCM_LOG_INFO(("The configuration is %s.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(*configuration)));
            l_st = NCM_STATUS_OK;
        }
    }
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_CONFIG_ApplyConfiguration(
    NCM_SESSION_Handle_t  sessionHandle)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_CONFIG_ApplyConfiguration");
    NCM_LOG_PARAMS(("sessionHandle = %#x", sessionHandle));

    NCM_LOG_INFO(("Apply identifier: %u ",++g_ncm_apply_ID));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = APPLY_CONF;
    if ( ( l_ncm->config <= NCM_CONFIG_UNDEF ) ||
        ( l_ncm->config >= NCM_CONFIG_LASTVALUE ) )
    {
        l_st = NCM_STATUS_NO_CONFIG;
        goto Error;
    }

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == APPLY_CONF_RESP )
    {
        l_st = l_ipc_msg->data.apply_conf_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
#ifndef DIAG_RELEASE
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        /* Decrease the ID only if the apply fails to start. */
        g_ncm_apply_ID--;
    }
#endif /* !DIAG_RELEASE */
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_CONFIG_CloseConfiguration(
    NCM_SESSION_Handle_t  sessionHandle)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_CONFIG_CloseConfiguration");
    NCM_LOG_PARAMS(("sessionHandle = %#x", sessionHandle));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CLOSE_CONF;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == CLOSE_CONF_RESP )
    {
        l_st = l_ipc_msg->data.close_conf_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st))
        {
            l_ncm->config = NCM_CONFIG_UNDEF;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_PPP_GetOptions(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_IF_Name_t           pppInterfaceName,
    uint32_t                *pppMTU,
    uint32_t                *pppMRU,
    NCM_AddressString_t     pppLocalAddress,
    NCM_AddressString_t     pppPeerAddress,
    NCM_AddressString_t     pppDefaultGateway,
    NCM_AddressString_t     pppPrimaryDNS,
    NCM_AddressString_t     pppSecondaryDNS)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_GetOptions");
    NCM_LOG_PARAMS(("sessionHandle = %#x, pppInterfaceName = %s, pppMTU = %#x, pppMRU = %#x", sessionHandle, pppInterfaceName, pppMTU, pppMRU));
    NCM_LOG_PARAMS(("pppLocalAddress = %#x, pppPeerAddress = %#x, pppDefaultGateway = %#x, pppPrimaryDNS = %#x, pppSecondaryDNS = %#x", pppLocalAddress, pppPeerAddress, pppDefaultGateway, pppPrimaryDNS, pppSecondaryDNS));

    if ((pppMTU == NULL) ||
        (pppMRU == NULL))
    {
        NCM_LOG_ERROR(("pppMTU or pppMRU is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_GET_OPT;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == PPP_GET_OPT_RESP )
    {
        l_st = l_ipc_msg->data.ppp_get_opt_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            strncpy( pppInterfaceName,
                     l_ipc_msg->data.ppp_get_opt_resp.if_name,
                     sizeof(NCM_IF_Name_t));
            *pppMTU = l_ipc_msg->data.ppp_get_opt_resp.MTU;
            *pppMRU = l_ipc_msg->data.ppp_get_opt_resp.MRU;
            memcpy( pppLocalAddress,
                    l_ipc_msg->data.ppp_get_opt_resp.local_address,
                    sizeof(NCM_AddressString_t) );
            memcpy( pppPeerAddress,
                    l_ipc_msg->data.ppp_get_opt_resp.peer_address,
                    sizeof(NCM_AddressString_t) );
            memcpy( pppDefaultGateway,
                    l_ipc_msg->data.ppp_get_opt_resp.default_gateway,
                    sizeof(NCM_AddressString_t) );
            memcpy( pppPrimaryDNS,
                    l_ipc_msg->data.ppp_get_opt_resp.primary_dns,
                    sizeof(NCM_AddressString_t) );
            memcpy( pppSecondaryDNS,
                    l_ipc_msg->data.ppp_get_opt_resp.secondary_dns,
                    sizeof(NCM_AddressString_t) );
            NCM_LOG_INFO(("pppInterfaceName = %s, *pppMTU = %#x, *pppMRU = %#x", pppInterfaceName, *pppMTU, *pppMRU));
            NCM_LOG_INFO(("pppLocalAddress = %s, pppPeerAddress = %s, pppDefaultGateway = %s, pppPrimaryDNS = %s, pppSecondaryDNS = %s", pppLocalAddress, pppPeerAddress, pppDefaultGateway, pppPrimaryDNS, pppSecondaryDNS));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

#ifdef NCM_DEBUG
static void ncm_print_ppp_options(  const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
                            const NCM_PPP_ChatConfiguration_t * pppChatConf,
                            const NCM_PPP_UserConfiguration_t * pppUserConf,
                            const NCM_PPP_PPPConfiguration_t  * pppConf,
                            const NCM_PPP_IPConfiguration_t   * pppIPConf,
                            const NCM_PPP_AppConfiguration_t  * pppAppConf,
                            const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
                            NCM_PPP_Baudrate_t            pppMinBaudRate,
                            NCM_PPP_Baudrate_t            pppMaxBaudRate,
                            uint32_t                      pppTimeout)
{
    NCM_LOG_FN_ENTRY("ncm_print_ppp_options");

    NCM_LOG_INFO(("TTYConf"));

    if (pppTTYConf != NULL)
    {
        if(pppTTYConf->Name != NULL)
        {
          NCM_LOG_INFO(("Name: %s",pppTTYConf->Name));
        }
        NCM_LOG_INFO(("StopBits = %d",pppTTYConf->StopBits));
        NCM_LOG_INFO(("Parity = %d",pppTTYConf->Parity));
        NCM_LOG_INFO(("DataBits: %u",pppTTYConf->DataBits));
        NCM_LOG_INFO(("FlowControl = %d",pppTTYConf->FlowControl));
        if(pppTTYConf->XOn != '\0')
        {
          NCM_LOG_INFO(("XOn = %c",pppTTYConf->XOn));
        }
        if(pppTTYConf->XOff != '\0')
        {
          NCM_LOG_INFO(("XOff = %c",pppTTYConf->XOff));
        }
        NCM_LOG_INFO(("FlowControl = %d",pppTTYConf->ModemLine));
    }

    if (pppChatConf != NULL)
    {
        NCM_LOG_INFO(("ChatConf"));
        if(pppChatConf->ChatSequence != NULL)
        {
         NCM_LOG_INFO(("ChatSequence: %s",pppChatConf->ChatSequence));
        }
    }

    if (pppUserConf != NULL)
    {
        NCM_LOG_INFO(("UserConf"));
        if(pppUserConf->UserName != NULL)
        {
          NCM_LOG_INFO(("UserName: %s",pppUserConf->UserName));
        }
        if(pppUserConf->ChapSecrets != NULL)
        {
          NCM_LOG_INFO(("ChapSecrets: %s",pppUserConf->ChapSecrets));
        }
        if(pppUserConf->AusDomain != NULL)
        {
          NCM_LOG_INFO(("AusDomain: %s",pppUserConf->AusDomain));
        }
        if(pppUserConf->PapSecrets != NULL)
        {
          NCM_LOG_INFO(("PapSecrets: %s",pppUserConf->PapSecrets));
        }
    }

    if (pppConf != NULL)
    {
        NCM_LOG_INFO(("PPPConf"));
        NCM_LOG_INFO(("Asyncmap = %u",pppConf->Asyncmap));
        NCM_LOG_INFO(("Compressions = %u",pppConf->Compressions));
        NCM_LOG_INFO(("Debug = %u",pppConf->Debug));
        NCM_LOG_INFO(("Bytes_nr = %u",pppConf->Bytes_nr));
        NCM_LOG_INFO(("Bytes_nt = %u",pppConf->Bytes_nt));
    }

    if (pppIPConf != NULL)
    {
        NCM_LOG_INFO(("IPConf"));
        NCM_LOG_INFO(("MRU = %u",pppIPConf->MRU));
        NCM_LOG_INFO(("MTU = %u",pppIPConf->MTU));
        NCM_LOG_INFO(("IPCPOptions = %u",pppIPConf->IPCPOptions));
    }

    if (pppAppConf != NULL)
    {
        NCM_LOG_INFO(("AppConf"));
        NCM_LOG_INFO(("ApplicationId = %u",pppAppConf->ApplicationId));
        NCM_LOG_INFO(("InstanceId = %u",pppAppConf->InstanceId));
        NCM_LOG_INFO(("TerminalId = %u",pppAppConf->TerminalId));
    }

    NCM_LOG_INFO(("pppMinBaudRate = %u",pppMinBaudRate));
    NCM_LOG_INFO(("pppMaxBaudRate = %u",pppMaxBaudRate));
    NCM_LOG_INFO(("timeout = %u",pppTimeout));

    if (pppPhoneNums != NULL)
    {
        NCM_LOG_INFO(("PhoneNums"));
        NCM_LOG_INFO(("NbPhoneNumbers: %d", pppPhoneNums->NbPhoneNumbers));
        if(pppPhoneNums->PhoneNumber != NULL)
        {
          uint32_t l_i;
          for (l_i = 0U ; l_i < pppPhoneNums->NbPhoneNumbers; l_i++)
          {
            if (pppPhoneNums->PhoneNumber[l_i] != NULL)
            {
              NCM_LOG_INFO(("PhoneNumber: %s",pppPhoneNums->PhoneNumber[l_i]));
            }
          }
        }
    }
    NCM_LOG_FN_EXIT(NULL);
}
#endif /* NCM_DEBUG*/

static SYSTEM_STATUS ncm_ppp_open(
    NCM_SESSION_Handle_t          sessionHandle,
    const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
    const NCM_PPP_ChatConfiguration_t * pppChatConf,
    const NCM_PPP_UserConfiguration_t * pppUserConf,
    const NCM_PPP_PPPConfiguration_t  * pppConf,
    const NCM_PPP_IPConfiguration_t   * pppIPConf,
    const NCM_PPP_AppConfiguration_t  * pppAppConf,
    const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
    NCM_PPP_Baudrate_t            pppMinBaudRate,
    NCM_PPP_Baudrate_t            pppMaxBaudRate,
    uint32_t                      pppTimeout,
    bool                          isPrefixUsed)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    size_t              l_len = 0;
    uint32_t            l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_ppp_open");
    NCM_LOG_PARAMS(("sessionHandle = %#x, isPrefixUsed = %#x", sessionHandle, isPrefixUsed));

#ifdef NCM_DEBUG
    ncm_print_ppp_options(  pppTTYConf,
                            pppChatConf,
                            pppUserConf,
                            pppConf,
                            pppIPConf,
                            pppAppConf,
                            pppPhoneNums,
                            pppMinBaudRate,
                            pppMaxBaudRate,
                            pppTimeout);
#endif /* NCM_DEBUG */
    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_OPEN;
    if (pppTTYConf != NULL)
    {
        l_len = strlen(pppTTYConf->Name) + 1U;
        if ( l_len > K_MAX_DEVICE_NAME_SIZE )
        {
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
        memcpy( l_ipc_msg->data.ppp_open.tty_conf.name,
                pppTTYConf->Name,
                l_len );
        l_ipc_msg->data.ppp_open.tty_conf.stop_bits = pppTTYConf->StopBits;
        l_ipc_msg->data.ppp_open.tty_conf.parity = pppTTYConf->Parity;
        l_ipc_msg->data.ppp_open.tty_conf.data_bits = pppTTYConf->DataBits;
        l_ipc_msg->data.ppp_open.tty_conf.flow_ctrl = pppTTYConf->FlowControl;
        l_ipc_msg->data.ppp_open.tty_conf.xon = pppTTYConf->XOn;
        l_ipc_msg->data.ppp_open.tty_conf.xoff = pppTTYConf->XOff;
        l_ipc_msg->data.ppp_open.tty_conf.modem_line = pppTTYConf->ModemLine;
    }

    if (pppChatConf != NULL)
    {
        l_len = strlen(pppChatConf->ChatSequence) + 1U;
        if ( l_len > K_MAX_CHAT_SEQ_SIZE )
        {
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
        memcpy( l_ipc_msg->data.ppp_open.chat_conf.chat_seq,
                pppChatConf->ChatSequence,
                l_len );
        l_ipc_msg->data.ppp_open.chat_conf.is_file_path =
            pppChatConf->IsFilePath;
    }

    if (pppUserConf != NULL)
    {
        if (pppUserConf->UserName != NULL)
        {
            l_len = strlen( pppUserConf->UserName ) + 1U;
            if ( l_len > K_MAX_USER_NAME_SIZE )
            {
                l_st = NCM_STATUS_FAILURE;
                goto Error;
            }
            memcpy( l_ipc_msg->data.ppp_open.user_conf.user,
                    pppUserConf->UserName,
                    l_len );
        }

        if (pppUserConf->ChapSecrets != NULL)
        {
            l_len = strlen( pppUserConf->ChapSecrets ) + 1U;
            if ( l_len > K_MAX_SECRETS_SIZE )
            {
                l_st = NCM_STATUS_FAILURE;
                goto Error;
            }
            memcpy( l_ipc_msg->data.ppp_open.user_conf.chap_sec,
                    pppUserConf->ChapSecrets,
                    l_len );
        }

        if (pppUserConf->AusDomain != NULL)
        {
            l_len = strlen( pppUserConf->AusDomain ) + 1U;
            if ( l_len > K_MAX_SECRETS_SIZE )
            {
                l_st = NCM_STATUS_FAILURE;
                goto Error;
            }
            memcpy( l_ipc_msg->data.ppp_open.user_conf.aus_domain,
                    pppUserConf->AusDomain,
                    l_len );
        }

        if (pppUserConf->PapSecrets != NULL)
        {
            l_len = strlen( pppUserConf->PapSecrets ) + 1U;
            if ( l_len > K_MAX_SECRETS_SIZE )
            {
                l_st = NCM_STATUS_FAILURE;
                goto Error;
            }
            memcpy( l_ipc_msg->data.ppp_open.user_conf.pap_sec,
                    pppUserConf->PapSecrets,
                    l_len );
        }
        l_ipc_msg->data.ppp_open.user_conf.is_file_path =
            pppUserConf->IsFilePath;
    }

    if (pppConf != NULL)
    {
        memcpy( &l_ipc_msg->data.ppp_open.conf,
                pppConf,
                sizeof(NCM_PPP_PPPConfiguration_t) );
    }

    if (pppIPConf != NULL)
    {
        memcpy( &l_ipc_msg->data.ppp_open.ip_conf,
                pppIPConf,
                sizeof(NCM_PPP_IPConfiguration_t) );
    }

    if (pppAppConf != NULL)
    {
        memcpy( &l_ipc_msg->data.ppp_open.app_conf,
                pppAppConf,
                sizeof(NCM_PPP_AppConfiguration_t) );
    }

    if (pppPhoneNums != NULL)
    {
        if ( pppPhoneNums->NbPhoneNumbers > K_MAX_PHONE_NUMBERS )
        {
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
        l_ipc_msg->data.ppp_open.nb_phone_nb = pppPhoneNums->NbPhoneNumbers;
        for( l_i=0U; l_i<pppPhoneNums->NbPhoneNumbers; l_i++ )
        {
            l_len = 1U+strlen( pppPhoneNums->PhoneNumber[l_i] );
            if ( l_len > K_STR_PHONE_NUMBER_SIZE )
            {
                l_st = NCM_STATUS_FAILURE;
                goto Error;
            }
            memcpy( l_ipc_msg->data.ppp_open.phone_nb[l_i],
                    pppPhoneNums->PhoneNumber[l_i],
                    l_len);
        }
    }
    l_ipc_msg->data.ppp_open.min_br = pppMinBaudRate;
    l_ipc_msg->data.ppp_open.max_br = pppMaxBaudRate;
    l_ipc_msg->data.ppp_open.is_prefix_used = isPrefixUsed;
    l_ipc_msg->data.ppp_open.timeout = pppTimeout;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == PPP_OPEN_RESP )
    {
        l_st = l_ipc_msg->data.ppp_open_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;

}

SYSTEM_STATUS NCM_PPP_OpenNoPrefix(
    NCM_SESSION_Handle_t          sessionHandle,
    const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
    const NCM_PPP_ChatConfiguration_t * pppChatConf,
    const NCM_PPP_UserConfiguration_t * pppUserConf,
    const NCM_PPP_PPPConfiguration_t  * pppConf,
    const NCM_PPP_IPConfiguration_t   * pppIPConf,
    const NCM_PPP_AppConfiguration_t  * pppAppConf,
    const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
    NCM_PPP_Baudrate_t            pppMinBaudRate,
    NCM_PPP_Baudrate_t            pppMaxBaudRate,
    uint32_t                      pppTimeout)
{
    SYSTEM_STATUS l_st;
    NCM_LOG_FN_ENTRY("NCM_PPP_OpenNoPrefix");

    l_st = ncm_ppp_open(sessionHandle, pppTTYConf, pppChatConf, pppUserConf, pppConf, pppIPConf,
                        pppAppConf, pppPhoneNums, pppMinBaudRate, pppMaxBaudRate, pppTimeout,
                        false);

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_Open(
    NCM_SESSION_Handle_t          sessionHandle,
    const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
    const NCM_PPP_ChatConfiguration_t * pppChatConf,
    const NCM_PPP_UserConfiguration_t * pppUserConf,
    const NCM_PPP_PPPConfiguration_t  * pppConf,
    const NCM_PPP_IPConfiguration_t   * pppIPConf,
    const NCM_PPP_AppConfiguration_t  * pppAppConf,
    const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
    NCM_PPP_Baudrate_t            pppMinBaudRate,
    NCM_PPP_Baudrate_t            pppMaxBaudRate,
    uint32_t                      pppTimeout)
{
    SYSTEM_STATUS l_st;
    NCM_LOG_FN_ENTRY("NCM_PPP_Open");

    l_st = ncm_ppp_open(sessionHandle, pppTTYConf, pppChatConf, pppUserConf, pppConf, pppIPConf,
                        pppAppConf, pppPhoneNums, pppMinBaudRate, pppMaxBaudRate, pppTimeout,
                        true);

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_Close(
    NCM_SESSION_Handle_t    sessionHandle,
    const NCM_IF_Name_t     pppInterfaceName)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_Close");

    if (pppInterfaceName == NULL)
    {
        NCM_LOG_ERROR(("pppInterfaceName is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    NCM_LOG_PARAMS(("sessionHandle = %#x, pppInterfaceName = \"%s\"", sessionHandle, pppInterfaceName));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_CLOSE;
    strncpy( l_ipc_msg->data.ppp_close.if_name,
            pppInterfaceName,
            sizeof(NCM_IF_Name_t) );
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == PPP_CLOSE_RESP )
    {
        l_st = l_ipc_msg->data.ppp_close_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_DialTypeSet(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_PPP_DialType_t      dialType)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_DialTypeSet");
    NCM_LOG_PARAMS(("sessionHandle = %#x, dialType = %s", sessionHandle, ((dialType==NCM_PPP_DIAL_TYPE_PULSE)?"Pulse":((dialType==NCM_PPP_DIAL_TYPE_TONE)?"Tone":"UNKNOWN"))));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_DIAL_TYPE_SET;
    l_ipc_msg->data.ppp_dial_type_set.dial_type = dialType;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == PPP_DIAL_TYPE_SET_RESP )
    {
        l_st = l_ipc_msg->data.ppp_dial_type_set_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_DialTypeGet(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_PPP_DialType_t    * dialType)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_DialTypeGet");
    NCM_LOG_PARAMS(("sessionHandle = %#x, dialType = %#x", sessionHandle, dialType));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_DIAL_TYPE_GET;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PPP_DIAL_TYPE_GET_RESP) )
    {
        l_st = l_ipc_msg->data.ppp_dial_type_get_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *dialType = l_ipc_msg->data.ppp_dial_type_get_resp.dial_type;
            NCM_LOG_INFO(("The dial type is %s.",
                        ((*dialType==NCM_PPP_DIAL_TYPE_PULSE)?"Pulse":((*dialType==NCM_PPP_DIAL_TYPE_TONE)?"Tone":"UNKNOWN"))));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_DialPrefixSet(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_PPP_DialPrefix_t    dialPrefix)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_DialPrefixSet");
    NCM_LOG_PARAMS(("sessionHandle = %#x, dialPrefix = %s", sessionHandle, dialPrefix));


#ifdef DEBUG
    if (dialPrefix == NULL)
    {
        NCM_LOG_ERROR(("dialPrefix is NULL."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
#endif

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_DIAL_PREFIX_SET;
    memcpy( l_ipc_msg->data.ppp_dial_prefix_set.dial_prefix,
            dialPrefix,
            NCM_PPP_DIAL_PREFIX_MAX_LEN );
    l_ipc_msg->data.ppp_dial_prefix_set.dial_prefix[NCM_PPP_DIAL_PREFIX_MAX_LEN - 1U] = '\0';
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == PPP_DIAL_PREFIX_SET_RESP )
    {
        l_st = l_ipc_msg->data.ppp_dial_prefix_set_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;

        /* Make MISRA happy */
        dialPrefix = dialPrefix;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_PPP_DialPrefixGet(
    NCM_SESSION_Handle_t    sessionHandle,
    NCM_PPP_DialPrefix_t    dialPrefix)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_PPP_DialPrefixGet");
    NCM_LOG_PARAMS(("sessionHandle = %#x, dialPrefix = %#x", sessionHandle, dialPrefix));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PPP_DIAL_PREFIX_GET;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PPP_DIAL_PREFIX_GET_RESP) )
    {
        l_st = l_ipc_msg->data.ppp_dial_prefix_get_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            strncpy( dialPrefix,
                     l_ipc_msg->data.ppp_dial_prefix_get_resp.dial_prefix,
                     NCM_PPP_DIAL_PREFIX_MAX_LEN);
            NCM_LOG_INFO(("The dialPrefix is %s.", dialPrefix));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_CONFIG_AbortConfiguration(
    NCM_SESSION_Handle_t  sessionHandle)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_CONFIG_AbortConfiguration");
    NCM_LOG_PARAMS(("sessionHandle = %#x", sessionHandle));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = ABORT_APPLY;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == ABORT_APPLY_RESP )
    {
        l_st = l_ipc_msg->data.abort_apply_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_SESSION_GetUptime(
        NCM_SESSION_Handle_t sessionHandle,
        uint32_t* uptime,
        NCM_UptimeFilter_t type_filter,
        const NCM_IF_Name_t if_name)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_SESSION_Get_Uptime");
    NCM_LOG_PARAMS(("sessionHandle = %#x, filter %#x, Interface Name: %s", sessionHandle, type_filter, if_name));

    if (uptime == NULL)
    {
        NCM_LOG_ERROR(("Uptime parameter is NULL, impossible to put a value there"));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    if ((type_filter != NCM_SESSION_UPTIME_ETHERNET_CABLE) &&
        (type_filter != NCM_SESSION_UPTIME_GLOBAL_NETWORK))
    {
        NCM_LOG_ERROR(("Unknow filter"));
        *uptime = 0U;
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    if ((type_filter == NCM_SESSION_UPTIME_ETHERNET_CABLE) &&
        (if_name == NULL))
    {
        NCM_LOG_ERROR(("Interface name parameter is NULL with ethernet uptime asked: inconsistent parameters"));
        *uptime = 0U;
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        *uptime = 0U;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));

    l_ipc_msg->type = UPTIME_GET;
    l_ipc_msg->data.uptime_get.filter = type_filter;

    /* The interface name is optional. */
    if(if_name != NULL)
    {
        strncpy(l_ipc_msg->data.uptime_get.if_name,
                if_name,
                sizeof(NCM_IF_Name_t));
    }

    l_st = ncm_comm_send_msg((void *)l_ncm, l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        NCM_LOG_ERROR(("Unable to send IPC message: %#x", l_st));
        *uptime = 0U;
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);

    if ( l_ipc_msg->type == UPTIME_GET_RESP )
    {
        if(l_ipc_msg->data.uptime_get_resp.rtn_status == NCM_STATUS_OK)
        {
            *uptime = l_ipc_msg->data.uptime_get_resp.uptime;
            NCM_LOG_INFO(("The uptime is %u.", *uptime));
            l_st = NCM_STATUS_OK;
        }
        else
        {
            *uptime = 0U;
            l_st = l_ipc_msg->data.uptime_get_resp.rtn_status;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        *uptime = 0U;
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_GetInterfacesByType(
                        NCM_SESSION_Handle_t   sessionHandle,
                        NCM_Interface_t      * interfaces,
                        uint32_t               numInterfaces,
                        uint32_t             * numInterfacesReturned,
                        NCM_IF_Type_t          ifType,
                        NCM_IF_AccessMethod_t  accessMethodFilter)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_IF_GetInterfacesByType");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interfaces = %#x, numInterfaces = %lu, numInterfacesReturned: %#x, ifType = %#x, accessMethodFilter = %u",
            sessionHandle, interfaces, numInterfaces, numInterfacesReturned, ifType, accessMethodFilter));


    NCM_IF_NULL_PARAM_GOTO_END(numInterfacesReturned);
    NCM_IF_NOT_TRUE_GOTO_END((ifType < NCM_IF_TYPE_LASTVALUE));
    NCM_IF_NOT_TRUE_GOTO_END((0U == numInterfaces)
                            || ((0U != numInterfaces) && (NULL != interfaces)));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        *numInterfacesReturned = 0U;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_NB_INTERFACES;
    l_ipc_msg->data.if_get_nb_interf.if_type = ifType;
    l_ipc_msg->data.if_get_nb_interf.filter = accessMethodFilter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *numInterfacesReturned = 0U;
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ( l_ipc_msg->type == IF_GET_NB_INTERFACES_RESP )
    {
        l_st = l_ipc_msg->data.if_get_nb_interf_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint32_t l_index = 0U, l_max_index = 0U;

            *numInterfacesReturned =
                l_ipc_msg->data.if_get_nb_interf_resp.nb_interfaces;
            NCM_LOG_INFO(("The number of interfaces is: %u.", *numInterfacesReturned));
            if ((numInterfaces > 0U)
                && (*numInterfacesReturned > 0U))
            {
                if ( *numInterfacesReturned <= numInterfaces )
                {
                    l_max_index = *numInterfacesReturned;
                }
                else
                {
                    l_max_index = numInterfaces;
                }
                /*
                 * Translate number of entries into max index : -1
                 */
                if (l_max_index >= 1U)
                {
                    l_max_index -= 1U;
                }
                else
                {
                    l_max_index = 0U;
                }
                for(l_index = 0U;
                    l_index <= l_max_index;
                    l_index++)
                {
                    l_ipc_msg->type = IF_GET_INTERFACE;
                    l_ipc_msg->data.if_get_interf.if_type = ifType;
                    l_ipc_msg->data.if_get_interf.filter = accessMethodFilter;
                    if (l_index == l_max_index)
                    {
                        /*
                         * we shall always finish the last query
                         * by the max index in order to inform the NCM server
                         * to delete the cached list.
                         */
                        l_ipc_msg->data.if_get_interf.if_index =
                            (*numInterfacesReturned - 1U);
                    }
                    else
                    {
                        l_ipc_msg->data.if_get_interf.if_index =
                            l_index;
                    }
                    l_st = ncm_comm_send_msg(
                            (void *)l_ncm,
                            l_ncm->msg);
                    if (!SYSTEM_STATUS_IS_OK(l_st))
                    {
                        goto Error;
                    }

                    l_ipc_msg = ncm_msg_read(l_ncm->msg);
                    if ( l_ipc_msg->type == IF_GET_INTERFACE_RESP )
                    {
                        l_st = l_ipc_msg->data.if_get_interf_resp.rtn_status;
                        if ( SYSTEM_STATUS_IS_OK(l_st) )
                        {
                            memcpy( (interfaces + l_index),
                                    &l_ipc_msg->data.if_get_interf_resp.interface,
                                    sizeof(NCM_Interface_t) );
                            NCM_LOG_INFO(("N#%u interface: name \"%s\", type %u, access method %u.",
                                        l_index, (interfaces + l_index)->name, (interfaces + l_index)->type, (interfaces + l_index)->accessMethod));
                        }
                        else
                        {
                            goto Error;
                        }
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
                        l_st = NCM_STATUS_FAILURE;
                        goto Error;
                    }
                }
                l_st = NCM_STATUS_OK;
            }
            else
            {
                if (*numInterfacesReturned > 0U)
                {
                    l_st = NCM_STATUS_OVERFLOW;
                }
            }
        }
        else
        {
            *numInterfacesReturned = 0U;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    if ((numInterfacesReturned != NULL) &&
        (*numInterfacesReturned != 0U) &&
        (*numInterfacesReturned > numInterfaces))
    {
        l_st = NCM_STATUS_OVERFLOW;
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_GetInterfaces(
        NCM_SESSION_Handle_t   sessionHandle,
        NCM_Interface_t      * interfaces,
        uint32_t               numInterfaces,
        uint32_t             * numInterfacesReturned,
        NCM_IF_AccessMethod_t  accessMethodFilter)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetInterfaces");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interfaces: buffer %#x, number of available interfaces in buffer: %lu, number of interfaces to return: %#x, access method filter: %u", sessionHandle, interfaces, numInterfaces, numInterfacesReturned, accessMethodFilter));

    l_st = NCM_IF_GetInterfacesByType(
            sessionHandle,
            interfaces,
            numInterfaces,
            numInterfacesReturned,
            NCM_IF_TYPE_UNDEF,
            accessMethodFilter);

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IF_GetInterfaceByName(
                        NCM_SESSION_Handle_t   sessionHandle,
                        const NCM_IF_Name_t    ifName,
                        NCM_Interface_t      * interface)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IF_GetInterfaceByName");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", interface pointer: %#x", sessionHandle, ifName, interface));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(interface);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_INTERFACE_BY_NAME;
    strncpy(l_ipc_msg->data.if_get_interf_by_name.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IF_GET_INTERFACE_BY_NAME_RESP) )
    {
        l_st = l_ipc_msg->data.if_get_interf_by_name_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( interface,
                    &l_ipc_msg->data.if_get_interf_by_name_resp.interface,
                    sizeof(NCM_Interface_t) );
            NCM_LOG_INFO(("The interface is name \"%s\", type %u, access method %u.",
                            interface->name, interface->type, interface->accessMethod));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_GetDefaultLANInterface(
                        NCM_SESSION_Handle_t   sessionHandle,
                        NCM_Interface_t      * interface)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_IF_GetDefaultLANInterface");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = %#x", sessionHandle, interface));

    NCM_IF_NULL_PARAM_GOTO_END(interface);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_DEFAULT_LAN_INTERFACE;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IF_GET_DEFAULT_LAN_INTERFACE_RESP) )
    {
        l_st = l_ipc_msg->data.if_get_dfl_lan_interf_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( interface,
                    &l_ipc_msg->data.if_get_dfl_lan_interf_resp.interface,
                    sizeof(NCM_Interface_t) );
            NCM_LOG_INFO(("The default LAN interface is  \"%s\", type %u, access method %u.",
                    interface->name, interface->type, interface->accessMethod));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_GetDefaultWANInterface(
                        NCM_SESSION_Handle_t    sessionHandle,
                        NCM_Interface_t       * interface)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_IF_GetDefaultWANInterface");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = %#x", sessionHandle, interface));

    NCM_IF_NULL_PARAM_GOTO_END(interface);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_DEFAULT_WAN_INTERFACE;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IF_GET_DEFAULT_WAN_INTERFACE_RESP) )
    {
        l_st = l_ipc_msg->data.if_get_dfl_wan_interf_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( interface,
                    &l_ipc_msg->data.if_get_dfl_wan_interf_resp.interface,
                    sizeof(NCM_Interface_t) );
            NCM_LOG_INFO(("The default WAN interface is \"%s\", type %u, access method %u.",
                    interface->name, interface->type, interface->accessMethod));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IF_SetEnabled(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        bool                    isEnabled)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_IF_SetEnabled");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = \"%s\", isEnabled = %s",
            sessionHandle, ifName, ncm_common_bool_to_str(isEnabled)));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_SET_ENABLED;
    strncpy(l_ipc_msg->data.if_set_enabled.if_name, ifName, sizeof(l_ipc_msg->data.if_set_enabled.if_name));
    l_ipc_msg->data.if_set_enabled.is_enabled = isEnabled;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IF_SET_ENABLED_RESP) )
    {
        l_st = l_ipc_msg->data.if_set_enabled_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IF_GetEnabled(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        bool                  * isEnabled)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_IF_GetEnabled");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = \"%s\", isEnabled = %#x",
            sessionHandle, ifName, isEnabled));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(isEnabled);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IF_GET_ENABLED;
    strncpy(l_ipc_msg->data.if_get_enabled.if_name, ifName, sizeof(l_ipc_msg->data.if_get_enabled.if_name));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IF_GET_ENABLED_RESP) )
    {
        l_st = l_ipc_msg->data.if_get_enabled_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("The interface \"%s\" is %s.",
                    ifName,
                    ncm_common_enabled_to_str(l_ipc_msg->data.if_get_enabled_resp.is_enabled)));

            *isEnabled = l_ipc_msg->data.if_get_enabled_resp.is_enabled;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


/* All IP functions */

SYSTEM_STATUS NCM_IP_GetGateway(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        struct sockaddr_storage * ifGwAddress,
        uint32_t               ifFilter)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IP_GetGateway");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", gw address pointer: %#x filter: %#x",
                sessionHandle, ifName, ifGwAddress, ifFilter));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(ifGwAddress);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IP_GET_GATEWAY;
    strncpy(l_ipc_msg->data.ip_get_gateway.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.ip_get_gateway.filter = ifFilter;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IP_GET_GATEWAY_RESP) )
    {
        l_st = l_ipc_msg->data.ip_get_gateway_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
#ifndef DIAG_RELEASE
            char ll_addr[INET6_ADDRSTRLEN] = "";
#endif

            memcpy( ifGwAddress,
                    &l_ipc_msg->data.ip_get_gateway_resp.gateway,
                    sizeof(struct sockaddr_storage) );
#ifndef DIAG_RELEASE
            (void)ncm_common_display_sockaddr_storage(ifGwAddress, ll_addr, sizeof(ll_addr));
#endif
            NCM_LOG_INFO(("The gateway address of the interface named \"%s\" is %s.",
                            ifName, ll_addr));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_IP_GetDNSAddresses(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        struct sockaddr_storage * ifPrimaryDNSAddress,
        struct sockaddr_storage * ifSecondaryDNSAddress,
        uint32_t                  ifFilter)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IP_GetDNSAddresses");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", primary dns address pointer: %#x "
            " secondary dns address pointer: %#x filter: %#x",
                sessionHandle, ifName, ifPrimaryDNSAddress, ifSecondaryDNSAddress, ifFilter));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(ifPrimaryDNSAddress);
    NCM_IF_NULL_PARAM_GOTO_END(ifSecondaryDNSAddress);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IP_GET_DNS_ADDRESSES;
    strncpy(l_ipc_msg->data.ip_get_dns_addresses.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.ip_get_dns_addresses.filter = ifFilter;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IP_GET_DNS_ADDRESSES_RESP) )
    {
        l_st = l_ipc_msg->data.ip_get_dns_addresses_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
#ifndef DIAG_RELEASE
            char ll_addr[INET6_ADDRSTRLEN] = "";
#endif
            memcpy( ifPrimaryDNSAddress,
                    &l_ipc_msg->data.ip_get_dns_addresses_resp.primary_dns,
                    sizeof(struct sockaddr_storage) );
#ifndef DIAG_RELEASE
            (void)ncm_common_display_sockaddr_storage(ifPrimaryDNSAddress, ll_addr, sizeof(ll_addr));
#endif
            NCM_LOG_INFO(("The primary DNS address of the interface named \"%s\" is %s.",
                            ifName, ll_addr));
            if (NULL != ifSecondaryDNSAddress)
            {
                memcpy( ifSecondaryDNSAddress,
                        &l_ipc_msg->data.ip_get_dns_addresses_resp.secondary_dns,
                        sizeof(struct sockaddr_storage) );
#ifndef DIAG_RELEASE
                (void)ncm_common_display_sockaddr_storage(ifSecondaryDNSAddress, ll_addr, sizeof(ll_addr));
#endif
                NCM_LOG_INFO(("The secondary DNS address of the interface named \"%s\" is %u.",
                                ifName, ll_addr));
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IP_GetAddressingType(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        NCM_IF_AddressingType_t * addressingType)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_IP_GetAddressingType");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", addressing type address pointer: %#x",
                sessionHandle, ifName, addressingType));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(addressingType);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = IP_GET_ADDRESSING_TYPE;
    strncpy(l_ipc_msg->data.ip_get_addressing_type.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == IP_GET_ADDRESSING_TYPE_RESP) )
    {
        l_st = l_ipc_msg->data.ip_get_addressing_type_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *addressingType = l_ipc_msg->data.ip_get_addressing_type_resp.addressingType;
            NCM_LOG_INFO(("The addressing type of the interface named \"%s\" is %s(%u).",
                            ifName, ncm_common_addressing_type_itos(*addressingType), *addressingType));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


/* All CableLink function */

SYSTEM_STATUS NCM_CableLink_GetState(
        NCM_SESSION_Handle_t sessionHandle,
        const NCM_IF_Name_t ifName,
        NCM_CableLink_State_t * state)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_CableLink_GetState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", cable link state pointer: %#x",
                sessionHandle, ifName, state));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(state);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CL_GET_STATE;
    strncpy(l_ipc_msg->data.cl_get_state.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == CL_GET_STATE_RESP) )
    {
        l_st = l_ipc_msg->data.cl_get_state_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( state,
                    &l_ipc_msg->data.cl_get_state_resp.state,
                    sizeof(NCM_CableLink_State_t) );
            NCM_LOG_INFO(("The cable link state of the interface named \"%s\" is %u.",
                            ifName, *state));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_CableLink_GetInfo(
        NCM_SESSION_Handle_t sessionHandle,
        const NCM_IF_Name_t ifName,
        NCM_CableLink_Info_t * info)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_CableLink_GetInfo");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", cable link info pointer: %#x",
                sessionHandle, ifName, info));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(info);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CL_GET_INFO;
    strncpy(l_ipc_msg->data.cl_get_info.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == CL_GET_INFO_RESP) )
    {
        l_st = l_ipc_msg->data.cl_get_info_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( info,
                    &l_ipc_msg->data.cl_get_info_resp.info,
                    sizeof(NCM_CableLink_Info_t) );
#if 0
            NCM_LOG_INFO(("The cable link info of the interface named \"%s\" is %u.",
                            ifName, *info));
#endif
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_CableLink_GetScanStatus(
        NCM_SESSION_Handle_t sessionHandle,
        const NCM_IF_Name_t ifName,
        NCM_CableLink_ScanStatus_t * scanStatus)
{
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("NCM_CableLink_GetScanStatus");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", cable link scan status pointer: %#x",
                sessionHandle, ifName, scanStatus));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(scanStatus);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CL_GET_SCAN_STATUS;
    strncpy(l_ipc_msg->data.cl_get_scan_status.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == CL_GET_SCAN_STATUS_RESP) )
    {
        l_st = l_ipc_msg->data.cl_get_scan_status_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( scanStatus,
                    &l_ipc_msg->data.cl_get_scan_status_resp.scan_status,
                    sizeof(NCM_CableLink_State_t) );
            NCM_LOG_INFO(("The cable link scan status of the interface named \"%s\" is %u.",
                            ifName, *scanStatus));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_CableLink_SetScanList(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    uint32_t            l_i = 0U;

    NCM_LOG_FN_ENTRY("NCM_CableLink_SetScanList");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", cable link frequency list pointer: %#x, Number of frequencies to set: %u",
                sessionHandle, ifName, frequencies, nbFreq));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(frequencies);
    NCM_IF_NOT_TRUE_GOTO_END((nbFreq <= K_NCM_MAX_SCAN_FREQ_NB ));
    NCM_IF_NOT_TRUE_GOTO_END(((nbFreq > 0U)
                            || ((0U == nbFreq) && (NULL == frequencies))));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CL_SET_SCAN_FREQ;
    strncpy(l_ipc_msg->data.cl_set_scan_freq.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.cl_set_scan_freq.nb_freq = nbFreq;
    for (l_i=0U; l_i < nbFreq; l_i++)
    {
        l_ipc_msg->data.cl_set_scan_freq.freq[l_i] = frequencies[l_i];
    }
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == CL_SET_SCAN_FREQ_RESP) )
    {
        l_st = l_ipc_msg->data.cl_set_scan_freq_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_WANIP_GetConnectionStatus(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifName,
        NCM_WANIP_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_WANIP_GetConnectionStatus");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", WAN IP connection status pointer: %#x",
                sessionHandle, ifName, connectionStatus));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(connectionStatus);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WANIP_GET_CONNECTION_STATUS;
    strncpy(l_ipc_msg->data.wanip_get_conn_status.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WANIP_GET_CONNECTION_STATUS_RESP) )
    {
        l_st = l_ipc_msg->data.wanip_get_conn_status_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( connectionStatus,
                    &l_ipc_msg->data.wanip_get_conn_status_resp.conn_status,
                    sizeof(NCM_WANIP_ConnectionStatus_t) );
            NCM_LOG_INFO(("The WAN IP connection status of the interface named \"%s\" is %u.",
                            ifName, *connectionStatus));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_WANIP_GetLastConnectionError(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifName,
        NCM_WANIP_ConnectionError_t * lastConnectionError)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_WANIP_GetLastConnectionError");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface name: \"%s\", WAN IP last connection error pointer: %#x",
                sessionHandle, ifName, lastConnectionError));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(lastConnectionError);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WANIP_GET_LAST_CONNECTION_ERROR;
    strncpy(l_ipc_msg->data.wanip_get_last_conn_error.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WANIP_GET_LAST_CONNECTION_ERROR_RESP) )
    {
        l_st = l_ipc_msg->data.wanip_get_last_conn_error_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( lastConnectionError,
                    &l_ipc_msg->data.wanip_get_last_conn_error_resp.last_error,
                    sizeof(NCM_WANIP_ConnectionError_t) );
            NCM_LOG_INFO(("The WAN IP last connection error of the interface named \"%s\" is %u.",
                            ifName, *lastConnectionError));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_PORTMAPPING_GetEntryByDescr(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const char            * description,
                        NCM_PortMapping_t     * portMapping,
                        NCM_PortMapping_Handle_t * portMappingHandle)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_NOT_SUPPORTED;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_PORTMAPPING_GetEntryByDescr");
    NCM_LOG_PARAMS(("sessionHandle = %#x, description pointer: %#x, port mapping entry pointer: %#x, handle pointer: %#x",
                sessionHandle, description, portMapping, portMappingHandle));


    NCM_IF_NULL_PARAM_GOTO_END(description);
    NCM_IF_NULL_PARAM_GOTO_END(portMapping);
    NCM_IF_NULL_PARAM_GOTO_END(portMappingHandle);

    NCM_LOG_PARAMS(("description: \"%s\"", description));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PM_GET_ENTRY_BY_DESCR;
    strncpy(l_ipc_msg->data.pm_get_entry_by_descr.description,
            description,
            NCM_PORTMAPPING_DESCR_SIZE);
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PM_GET_ENTRY_BY_DESCR_RESP) )
    {
        l_st = l_ipc_msg->data.pm_get_entry_by_descr_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            ncm_common_extract_ipc_pm(
                    portMapping,
                    &l_ipc_msg->data.pm_get_entry_by_descr_resp.portMapping);
            *portMappingHandle = l_ipc_msg->data.pm_get_entry_by_descr_resp.portMappingHandle;

            NCM_LOG_INFO(("The Port Mapping \"%s\" has handle %#x.",
                    description, *portMappingHandle));
            NCM_COMMON_DISPLAY_PORTMAPPING(portMapping, INFO);
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_PORTMAPPING_GetEntryByHandle(
                        NCM_SESSION_Handle_t    sessionHandle,
                        NCM_PortMapping_Handle_t portMappingHandle,
                        NCM_PortMapping_t     * portMapping)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_NOT_SUPPORTED;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_PORTMAPPING_GetEntryByHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, portMappingHandle: %#x, port mapping entry pointer: %#x",
                sessionHandle, portMappingHandle, portMapping));


    NCM_IF_NOT_TRUE_GOTO_END((NCM_PORTMAPPING_INVALID_HANDLE != portMappingHandle));
    NCM_IF_NULL_PARAM_GOTO_END(portMapping);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PM_GET_ENTRY_BY_HANDLE;
    l_ipc_msg->data.pm_get_entry_by_handle.portMappingHandle = portMappingHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PM_GET_ENTRY_BY_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.pm_get_entry_by_handle_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            ncm_common_extract_ipc_pm(
                    portMapping,
                    &l_ipc_msg->data.pm_get_entry_by_handle_resp.portMapping);

            NCM_LOG_INFO(("Found the Port Mapping \"%s\" from handle %#x.",
                    portMapping->description, portMappingHandle));
            NCM_COMMON_DISPLAY_PORTMAPPING(portMapping, INFO);
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_PORTMAPPING_AddEntry(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_PortMapping_t * portMapping,
                        NCM_PortMapping_Handle_t * portMappingHandle)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_PORTMAPPING_AddEntry");
    NCM_LOG_PARAMS(("sessionHandle = %#x, portMapping = %#x, portMappingHandle = %#x",
                sessionHandle, portMapping, portMappingHandle));


    NCM_IF_NULL_PARAM_GOTO_END(portMapping);
    NCM_IF_NULL_PARAM_GOTO_END(portMappingHandle);

    NCM_COMMON_DISPLAY_PORTMAPPING(portMapping, PARAMS);


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PM_ADD_ENTRY;
    ncm_common_fill_ipc_pm(
            &l_ipc_msg->data.pm_add_entry.portMapping,
            portMapping);

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PM_ADD_ENTRY_RESP) )
    {
        l_st = l_ipc_msg->data.pm_add_entry_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *portMappingHandle = l_ipc_msg->data.pm_add_entry_resp.portMappingHandle;

            NCM_LOG_INFO(("set a new port mapping \"%s\" entry with handle %#x",
                    portMapping->description,
                    *portMappingHandle));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );

    /* Subscribe to events on this PM handle. */
    if ( SYSTEM_STATUS_IS_OK(l_st) )
    {
        NCM_SESSION_Event_t l_pm_evts[2];

        l_pm_evts[0].events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED;
        l_pm_evts[0].ncm_event_u.portMappingHandle = *portMappingHandle;
        l_pm_evts[1].events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED;
        l_pm_evts[1].ncm_event_u.portMappingHandle = *portMappingHandle;
        l_st = NCM_SESSION_MonitorEvents(sessionHandle, l_pm_evts, 2U);

        /* This is not really an error */
        if(NCM_STATUS_EXIST == l_st)
        {
            l_st = NCM_STATUS_OK;
        }
    }

end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_PORTMAPPING_DeleteEntryByHandle(
                        NCM_SESSION_Handle_t     sessionHandle,
                        NCM_PortMapping_Handle_t portMappingHandle)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_NOT_SUPPORTED;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_PORTMAPPING_DeleteEntryByHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, port mapping handle: %#x",
                sessionHandle, portMappingHandle));


    NCM_IF_NOT_TRUE_GOTO_END((NCM_PORTMAPPING_INVALID_HANDLE != portMappingHandle));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = PM_DEL_ENTRY_BY_HANDLE;
    l_ipc_msg->data.pm_del_entry_by_handle.portMappingHandle = portMappingHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == PM_DEL_ENTRY_BY_HANDLE_RESP) )
    {
        NCM_SESSION_Event_t l_pm_evts[2];

        l_st = l_ipc_msg->data.pm_del_entry_by_handle_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("Deleted the Port Mapping with handle %#x.",
                    portMappingHandle));
        }

        /* Unsubscribe from events on this PM handle. */
        l_pm_evts[0].events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED;
        l_pm_evts[0].ncm_event_u.portMappingHandle = portMappingHandle;
        l_pm_evts[1].events = NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED;
        l_pm_evts[1].ncm_event_u.portMappingHandle = portMappingHandle;
        l_st = ncm_session_no_monitor_events(l_ncm, l_pm_evts, 2U);

        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            NCM_LOG_ERROR(("Failed to unsuscribe for events on the portmapping %#x.", portMappingHandle));
            goto Error;
        }

        (void)ncm_del_event(l_ncm, &l_pm_evts[0]);
        (void)ncm_del_event(l_ncm, &l_pm_evts[1]);
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_GetCapabilities(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_Capabilities_t * capabilites)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_Wifi_GetCapabilities");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, NCM_Wifi_Capabilities_t =%#x",
                sessionHandle, ifName, capabilites));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(capabilites);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_GET_CAPABILITIES;
    strncpy(l_ipc_msg->data.wifi_get_capabilities.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_GET_CAPABILITIES_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_get_capabilities_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( capabilites,
                    &l_ipc_msg->data.wifi_get_capabilities_resp.capabilites,
                    sizeof(NCM_Wifi_Capabilities_t) );
            NCM_LOG_INFO(("The retrieved Wifi capabilities of the interface named \"%s\" is at %#x.",
                            ifName, capabilites));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

#if 0
SYSTEM_STATUS NCM_Wifi_InterfaceConfigure(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_InterfaceConfig_t * interfaceConfig)
{

    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_Wifi_InterfaceConfigure");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, NCM_Wifi_InterfaceConfig_t =%#x",
                sessionHandle, ifName, interfaceConfig));

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}
#endif

SYSTEM_STATUS NCM_Wifi_InterfaceGetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_InterfaceConfig_t * interfaceConfig)
{

    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_InterfaceGetConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, NCM_Wifi_InterfaceConfig_t =%#x",
                sessionHandle, ifName, interfaceConfig));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(interfaceConfig);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_INTERFACE_GET_CONFIG;
    strncpy(l_ipc_msg->data.wifi_interface_get_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_INTERFACE_GET_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_interface_get_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( interfaceConfig,
                    &l_ipc_msg->data.wifi_interface_get_config_resp.interfaceConfig,
                    sizeof(NCM_Wifi_InterfaceConfig_t) );
            NCM_LOG_INFO(("The retrieved Wifi interface conf of the interface named \"%s\" is at %#x.",
                            ifName, interfaceConfig));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_ResetDefaultSettings(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName)
{

    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_ResetDefaultSettings");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s",
                sessionHandle, ifName));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_RESET_DEFAULT_CONFIG;
    strncpy(l_ipc_msg->data.wifi_reset_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_RESET_DEFAULT_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_reset_config_resp.rtn_status;
        if ( !SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_ERROR(("Failed to reset Wifi config: %#lx", l_st));
        }
        else
        {
            NCM_LOG_INFO(("The Wifi reset was done on interface named \"%s\"", ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_ScanRequest(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_FrequencyBand_t  band)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_Wifi_ScanRequest");

    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, band = %#x",
                sessionHandle, ifName, band));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NOT_TRUE_GOTO_END((band <= NCM_WIFI_FREQUENCY_BAND_5GHZ));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_SCAN_REQUEST;
    strncpy(l_ipc_msg->data.wifi_scan_request.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.wifi_scan_request.band = band;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_SCAN_REQUEST_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_scan_request_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("Wifi scan request initiated on interface %s",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_AbortScanRequest(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_Wifi_AbortScanRequest");

    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s",
                sessionHandle, ifName));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_ABORT_SCAN_REQUEST;
    strncpy(l_ipc_msg->data.wifi_abort_scan_request.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_ABORT_SCAN_REQUEST_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_abort_scan_request_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("Wifi scan request aborted on interface %s",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_ScanRetrieveResults(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_ScanInfo_t * scanInfo,
                        uint32_t          numScanInfo,
                        uint32_t          * numScanInfoReturned)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    uint32_t            l_i = 0U;

    NCM_LOG_FN_ENTRY("NCM_Wifi_ScanRetrieveResults");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, scanInfo = %#x, numScanInfo = %lu, numScanInfoReturned = %#x",
                sessionHandle, ifName, scanInfo, numScanInfo, numScanInfoReturned));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(numScanInfoReturned);
    NCM_IF_NOT_TRUE_GOTO_END((0U == numScanInfo)
                            || ((0U != numScanInfo) && (NULL != scanInfo)));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_SCAN_RETRIEVE_RESULTS;
    strncpy(l_ipc_msg->data.wifi_scan_retrieve_results.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.wifi_scan_retrieve_results.numScanInfo = numScanInfo;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *numScanInfoReturned = 0U;
        goto Error;
    }

    do
    {

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == WIFI_SCAN_RETRIEVE_RESULTS_RESP )
        {
            NCM_LOG_INFO(("Received scan result info on interface \"%s\":", ifName));
            NCM_LOG_INFO(("\t.numScanInfoReturned = %#x", l_ipc_msg->data.wifi_scan_retrieve_results_resp.numScanInfoReturned));
            NCM_LOG_INFO(("\t.rtn_status = %#x", l_ipc_msg->data.wifi_scan_retrieve_results_resp.rtn_status));
            NCM_LOG_INFO(("\t.numScanInfoReturned = %#x", l_ipc_msg->data.wifi_scan_retrieve_results_resp.scanInfoIndex));

            /* The message contains a scan result if the entry index is valid. */
            if ((l_ipc_msg->data.wifi_scan_retrieve_results_resp.scanInfoIndex != NCM_WIFI_INVALID_DEVICE_INDEX)
                && (l_i < numScanInfo))
            {
                NCM_Wifi_ScanInfo_t * l_scanInfo = &(scanInfo[l_i]);

                /* copy the node in the array*/
                memcpy(l_scanInfo,
                        &l_ipc_msg->data.wifi_scan_retrieve_results_resp.scanInfo,
                        sizeof(NCM_Wifi_ScanInfo_t));

                NCM_COMMON_DISPLAY_WIFI_BSSID(&(l_scanInfo->AP.BSSID), INFO);
                NCM_LOG_INFO(("\t.SSID = %s", l_scanInfo->AP.SSID));

                l_i++;
            }

            /* This is the last message, which contains the action result. */
            if (l_ipc_msg->data.wifi_scan_retrieve_results_resp.rtn_status != 0U)
            {
                *numScanInfoReturned = l_ipc_msg->data.wifi_scan_retrieve_results_resp.numScanInfoReturned;
                l_st = l_ipc_msg->data.wifi_scan_retrieve_results_resp.rtn_status;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %#x.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
    } while (l_ipc_msg->data.wifi_scan_retrieve_results_resp.rtn_status == 0U);

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_GetAccessPointInfo(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        NCM_Wifi_AP_Information_t * APInfo)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_Wifi_GetAccessPointInfo");

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(AP);
    NCM_IF_NULL_PARAM_GOTO_END(APInfo);

    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, AP.BSSID = %02X:%02X:%02X:%02X:%02X:%02X, AP.SSID = %s, APInfo = %#x",
                sessionHandle, ifName,
                AP->BSSID.hwaddr[0], AP->BSSID.hwaddr[1], AP->BSSID.hwaddr[2], AP->BSSID.hwaddr[3], AP->BSSID.hwaddr[4], AP->BSSID.hwaddr[5],
                AP->SSID,
                APInfo));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_GET_AP_INFO;
    strncpy(l_ipc_msg->data.wifi_get_ap_info.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(&l_ipc_msg->data.wifi_get_ap_info.AP,
            AP,
            sizeof(NCM_Wifi_AP_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_GET_AP_INFO_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_get_ap_info_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( APInfo,
                    &l_ipc_msg->data.wifi_get_ap_info_resp.APInfo,
                    sizeof(NCM_Wifi_AP_Information_t) );
            NCM_LOG_INFO(("Retrieved Wifi access point info from the interface named \"%s\".",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_SetConnectionConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        const NCM_Wifi_Connect_t * encryption)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_SetConnectionConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, AP = %#x, encryption = %#x",
                sessionHandle, ifName, AP, encryption));


    NCM_IF_NULL_PARAM_GOTO_END(AP);
    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(encryption);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_SET_CONNECTION_CONFIG;
    strncpy(l_ipc_msg->data.wifi_set_connection_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(&l_ipc_msg->data.wifi_set_connection_config.AP,
            AP,
            sizeof(NCM_Wifi_AP_t));
    memcpy(&l_ipc_msg->data.wifi_set_connection_config.encryption,
            encryption,
            sizeof(NCM_Wifi_Connect_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_SET_CONNECTION_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_set_connection_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("set a new Wifi connection config on interface %s",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_GetConnectionConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_AP_t * AP,
                        NCM_Wifi_Connect_t * encryption)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_GetConnectionConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, AP = %#x, encryption = %#x",
                sessionHandle, ifName, AP, encryption));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(AP);
    NCM_IF_NULL_PARAM_GOTO_END(encryption);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_GET_CONNECTION_CONFIG;
    strncpy(l_ipc_msg->data.wifi_get_connection_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_GET_CONNECTION_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_get_connection_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( AP,
                    &l_ipc_msg->data.wifi_get_connection_config_resp.AP,
                    sizeof(NCM_Wifi_AP_t) );
            memcpy( encryption,
                    &l_ipc_msg->data.wifi_get_connection_config_resp.encryption,
                    sizeof(NCM_Wifi_Connect_t) );
            NCM_LOG_INFO(("The retrieved Wifi connection conf of the interface named \"%s\" is at %#x and %#x",
                            ifName, AP, encryption));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_GetConnectionStatus(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_GetConnectionInfo");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, connectionStatus = %#x",
                sessionHandle, ifName, connectionStatus));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(connectionStatus);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_GET_CONNECTION_STATUS;
    strncpy(l_ipc_msg->data.wifi_get_connection_status.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_GET_CONNECTION_STATUS_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_get_connection_status_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *connectionStatus = l_ipc_msg->data.wifi_get_connection_status_resp.connectionStatus;

            NCM_LOG_INFO(("The retrieved Wifi connection status of the interface named \"%s\" is %lu.",
                            ifName, *connectionStatus));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_SetConnectionPassphrase(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        const NCM_Wifi_Passphrase_t passphrase)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_SetConnectionPassphrase");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, passphrase = %s",
                sessionHandle, ifName, passphrase));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(passphrase);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_SET_CONNECTION_PASSPHRASE;
    strncpy(l_ipc_msg->data.wifi_set_connection_passphrase.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    strncpy(l_ipc_msg->data.wifi_set_connection_passphrase.passphrase,
            passphrase,
            sizeof(NCM_Wifi_Passphrase_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_SET_CONNECTION_PASSPHRASE_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_set_connection_passphrase_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("set a new Wifi connection passphrase \"%s\" on interface %s",
                    passphrase, ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_GetConnectionPassphrase(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_Wifi_Passphrase_t       passphrase)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_Wifi_GetConnectionPassphrase");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, passphrase = %#x",
                sessionHandle, ifName, passphrase));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(passphrase);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_GET_CONNECTION_PASSPHRASE;
    strncpy(l_ipc_msg->data.wifi_get_connection_passphrase.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_GET_CONNECTION_PASSPHRASE_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_get_connection_passphrase_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(passphrase, l_ipc_msg->data.wifi_get_connection_passphrase_resp.passphrase, sizeof(NCM_Wifi_Passphrase_t));

            NCM_LOG_INFO(("The retrieved Wifi connection passphrase of the interface \"%s\" is \"%s\".",
                            ifName, passphrase));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


#if 0

SYSTEM_STATUS NCM_Wifi_Connect (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_Wifi_Connect");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s",
                sessionHandle, ifName));

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_Disconnect (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("NCM_Wifi_Disconnect");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s",
                sessionHandle, ifName));

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}
#endif

SYSTEM_STATUS NCM_Wifi_PowerControl (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_PowerState_t   powerState)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_PowerControl");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, powerState = %lu",
                sessionHandle, ifName, powerState));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_POWER_CONTROL;
    strncpy(l_ipc_msg->data.wifi_power_control.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.wifi_power_control.powerState = powerState;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_POWER_CONTROL_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_power_control_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("The Wifi power state of the interface named \"%s\" is set to %lu.",
                            ifName, powerState));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_PowerGetState (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_PowerState_t * powerState)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_PowerGetState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, powerState = %#x",
                sessionHandle, ifName, powerState));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(powerState);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_POWER_GET_STATE;
    strncpy(l_ipc_msg->data.wifi_power_get_state.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_POWER_GET_STATE_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_power_get_state_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *powerState = l_ipc_msg->data.wifi_power_get_state_resp.powerState;
            NCM_LOG_INFO(("The Wifi power state of the interface named \"%s\" is %lu.",
                            ifName, *powerState));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_WPS_InitiateRegistration (
                        NCM_SESSION_Handle_t        sessionHandle,
                        const NCM_IF_Name_t         ifName,
                        const NCM_Wifi_Register_t * registerInfo)
{
  SYSTEM_STATUS            l_st = NCM_STATUS_FAILURE;
  NCM_Wifi_Register_Ex_t   l_registerInfoEx;

  NCM_LOG_FN_ENTRY("NCM_Wifi_WPS_InitiateRegistration");
  NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, registerInfo = %#x",
              sessionHandle, ifName, registerInfo));

  NCM_IF_NULL_PARAM_GOTO_END(ifName);
  NCM_IF_NULL_PARAM_GOTO_END(registerInfo);

  memcpy(&l_registerInfoEx, registerInfo, sizeof(NCM_Wifi_Register_t));
  l_registerInfoEx.SSID[0] = '\0';

  l_st = NCM_Wifi_WPS_InitiateRegistration_Ex(sessionHandle, ifName, &l_registerInfoEx);

end:
  NCM_LOG_FN_EXIT(l_st);
  return l_st;
}

SYSTEM_STATUS NCM_Wifi_WPS_InitiateRegistration_Ex (
                        NCM_SESSION_Handle_t           sessionHandle,
                        const NCM_IF_Name_t            ifName,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_WPS_InitiateRegistration_Ex");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, registerInfoEx = %#x",
                sessionHandle, ifName, registerInfoEx));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(registerInfoEx);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_WPS_INITIATE_REGISTRATION;
    strncpy(l_ipc_msg->data.wifi_wps_initiate_registration.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(&l_ipc_msg->data.wifi_wps_initiate_registration.registerInfoEx,
            registerInfoEx,
            sizeof(NCM_Wifi_Register_Ex_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_WPS_INITIATE_REGISTRATION_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_wps_initiate_registration_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("The Wifi registration initiation on iface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_WPS_CancelRegistration (
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_WPS_CancelRegistration");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s",
                sessionHandle, ifName));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_WPS_CANCEL_REGISTRATION;
    strncpy(l_ipc_msg->data.wifi_wps_cancel_registration.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_WPS_CANCEL_REGISTRATION_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_wps_cancel_registration_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("The Wifi registration cancellation on iface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_WPS_GetCredentials(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_Credentials_t * credentials)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_WPS_GetCredentials");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, credentials = %#x",
                sessionHandle, ifName, credentials));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(credentials);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_WPS_GET_CREDENTIALS;
    strncpy(l_ipc_msg->data.wifi_wps_get_credentials.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_WPS_GET_CREDENTIALS_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_wps_get_credentials_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(credentials,
                    &l_ipc_msg->data.wifi_wps_get_credentials_resp.credentials,
                    sizeof(NCM_Wifi_Credentials_t));
            NCM_LOG_INFO(("The Wifi credentials were retrieved on interface named \"%s\" at %#x.",
                            ifName, credentials));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_WPS_GenerateDevPwd(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_DevicePwd_t  devicePwd)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_WPS_GenerateDevPwd");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, devicePwd = %#x",
                sessionHandle, ifName, devicePwd));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(devicePwd);

     l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
     if ( NULL == l_ncm )
     {
         NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
         l_st = NCM_STATUS_INVALID_PARAMETER;
         goto end;
     }
     l_ipc_msg = ncm_msg_get(l_ncm->msg);
     memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
     l_ipc_msg->type = WIFI_WPS_GENERATE_DEV_PWD;
     strncpy(l_ipc_msg->data.wifi_wps_generate_dev_pwd.if_name,
             ifName,
             sizeof(NCM_IF_Name_t));

     l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
     if (!SYSTEM_STATUS_IS_OK(l_st))
     {
         goto Error;
     }

     l_ipc_msg = ncm_msg_read(l_ncm->msg);
     if ((l_ipc_msg != NULL) &&
         (l_ipc_msg->type == WIFI_WPS_GENERATE_DEV_PWD_RESP) )
     {
         l_st = l_ipc_msg->data.wifi_wps_generate_dev_pwd_resp.rtn_status;
         if ( SYSTEM_STATUS_IS_OK(l_st) )
         {
             memcpy(devicePwd,
                    l_ipc_msg->data.wifi_wps_generate_dev_pwd_resp.devicePwd,
                     sizeof(NCM_Wifi_DevicePwd_t));
             NCM_LOG_INFO(("The Wifi device passwd of the interface named \"%s\" is generated at %#x.",
                             ifName, devicePwd));
         }
     }
     else
     {
         NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
         l_st = NCM_STATUS_FAILURE;
     }

 Error:
     ncm_client_free_handle_and_unlock( l_ncm );
 end:
     NCM_LOG_FN_EXIT(l_st);
     return l_st;
}


SYSTEM_STATUS NCM_Wifi_AP_SetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_Config_t * config)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_AP_Configure");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, config = %#x",
                sessionHandle, ifName, config));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(config);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_AP_SET_CONFIG;
    strncpy(l_ipc_msg->data.wifi_ap_set_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(&l_ipc_msg->data.wifi_ap_set_config.config,
            config,
            sizeof(NCM_Wifi_AP_Config_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_AP_SET_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_ap_set_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("The Wifi AP configuration on interface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_Wifi_AP_GetConfig(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_AP_Config_t * config)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_Wifi_AP_GetConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, config = %#x",
                sessionHandle, ifName, config));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(config);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_AP_GET_CONFIG;
    strncpy(l_ipc_msg->data.wifi_ap_get_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == WIFI_AP_GET_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.wifi_ap_get_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(config,
                    &l_ipc_msg->data.wifi_ap_get_config_resp.config,
                    sizeof(NCM_Wifi_AP_Config_t));
            NCM_LOG_INFO(("The Wifi AP configuration on interface named \"%s\" is retrieved at %#x",
                            ifName, config));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_Wifi_AP_GetAssociatedDevices(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_MacAddress_t * addr,
                        uint32_t 			  numDevices,
                        uint32_t 			* numDevicesReturned)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;
    uint32_t l_i = 0U;

    NCM_LOG_FN_ENTRY("NCM_Wifi_AP_GetAssociatedDevices");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, addr = %#x, numDevices = %lu, numDevicesReturned = %#x",
                sessionHandle, ifName, addr, numDevices, numDevicesReturned));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(numDevicesReturned);
    NCM_IF_NOT_TRUE_GOTO_END((0U == numDevices)
                            || ((0U != numDevices) && (NULL != addr)));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = WIFI_AP_GET_ASSOCIATED_DEVICES;
    strncpy(l_ipc_msg->data.wifi_ap_get_associated_devices.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.wifi_ap_get_associated_devices.numDevices = numDevices;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        *numDevicesReturned = 0;
        goto Error;
    }

    do
    {

        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ( l_ipc_msg->type == WIFI_AP_GET_ASSOCIATED_DEVICES_RESP )
        {
            NCM_LOG_INFO(("Received associated device info on interface \"%s\":", ifName));
            NCM_LOG_INFO(("\t.numDevicesReturned = %#x", l_ipc_msg->data.wifi_ap_get_associated_devices_resp.numDevicesReturned));
            NCM_LOG_INFO(("\t.rtn_status = %#x", l_ipc_msg->data.wifi_ap_get_associated_devices_resp.rtn_status));
            NCM_LOG_INFO(("\t.deviceIndex = %#x", l_ipc_msg->data.wifi_ap_get_associated_devices_resp.deviceIndex));

            /* The message contains a result if the entry index is valid. */
            if ((l_ipc_msg->data.wifi_ap_get_associated_devices_resp.deviceIndex != NCM_WIFI_INVALID_DEVICE_INDEX)
                && (l_i < numDevices))
            {
                NCM_Wifi_MacAddress_t * l_assoc = &(addr[l_i]);

                /* copy the node in the array*/
                memcpy(l_assoc,
                        &l_ipc_msg->data.wifi_ap_get_associated_devices_resp.addr,
                        sizeof(NCM_Wifi_MacAddress_t));

                NCM_COMMON_DISPLAY_WIFI_BSSID(l_assoc, INFO);

                l_i++;
            }

            /* This is the last message, which contains the action result. */
            if (l_ipc_msg->data.wifi_ap_get_associated_devices_resp.rtn_status != 0U)
            {
                *numDevicesReturned = l_ipc_msg->data.wifi_ap_get_associated_devices_resp.numDevicesReturned;
                l_st = l_ipc_msg->data.wifi_ap_get_associated_devices_resp.rtn_status;
            }
        }
            else
            {
            NCM_LOG_ERROR(("Received unexpected message: %#x.", l_ipc_msg->type));
                l_st = l_ipc_msg->data.wifi_ap_get_associated_devices_resp.rtn_status;
                goto Error;
            }
    } while (l_ipc_msg->data.wifi_ap_get_associated_devices_resp.rtn_status == 0U);

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_GetCapabilities(
            NCM_SESSION_Handle_t    sessionHandle,
            const NCM_IF_Name_t     ifName,
            NCM_DHCP_ALG_Capabilities_t * capabilities)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_GetCapabilities");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, capabilities = %#x", sessionHandle, ifName,capabilities));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(capabilities);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_GET_CAPABILITIES;
    strncpy(l_ipc_msg->data.dhcp_alg_get_capabilities.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_GET_CAPABILITIES_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_get_capabilities_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint32_t l_i = 0U;

            memcpy( capabilities,
                    &l_ipc_msg->data.dhcp_alg_get_capabilities_resp.capabilities,
                    sizeof(*capabilities) );
            NCM_LOG_INFO(("The interface \"%s\" supports the DHCP ALG on %d interface(s) "
                    "(%d at the same time):",
                    ifName, capabilities->numSupportedInterfaces,
                    capabilities->maxInterfacesInConfig));
            for (l_i = 0U; l_i < capabilities->numSupportedInterfaces; l_i++)
            {
                NCM_LOG_INFO(("DHCP ALG possible on interface \"%s\";",
                                        capabilities->supportedInterfaces[l_i].ifName));
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_GetInfo(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName,
                    NCM_DHCP_ALG_Info_t   * status)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_GetInfo");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, status = %#x", sessionHandle, ifName, status));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(status);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_GET_INFO;
    strncpy(l_ipc_msg->data.dhcp_alg_get_info.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_GET_INFO_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_get_info_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( status,
                    &l_ipc_msg->data.dhcp_alg_get_info_resp.status,
                    sizeof(*status) );
            NCM_LOG_INFO(("The DHCP ALG info on interface \"%s\": status \"%s\", "
                    "configured interface \"%s\".",
                    ifName,
                    ncm_common_dhcp_alg_status_itos(status->status),
                    status->currentActiveInterface));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_GetConfig(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName,
                    NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_GetConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, config = %#x", sessionHandle, ifName, config));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(config);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_GET_CONFIG;
    strncpy(l_ipc_msg->data.dhcp_alg_get_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_GET_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_get_config_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            uint32_t l_i = 0U;

            memcpy( config,
                    &l_ipc_msg->data.dhcp_alg_get_config_resp.config,
                    sizeof(*config) );
            NCM_LOG_INFO(("The DHCP ALG config on interface \"%s\": is enabled %u, "
                    "apply last search result %u, nb interface %u.",
                    ifName,
                    config->isEnabled,
                    config->applyLastSearchResult,
                    config->numInterfaces));
            for (l_i = 0; l_i < config->numInterfaces; l_i++)
            {
                NCM_LOG_INFO(("Configured interface (%u/%u): \"%s\", config method %#x",
                        l_i+1, config->numInterfaces,
                        config->interfaces[l_i].ifName,
                        config->interfaces[l_i].configMethod));
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_SetConfig(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName,
                    const NCM_DHCP_ALG_Config_t * config)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_SetConfig");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, config = %#x", sessionHandle, ifName, config));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(config);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_SET_CONFIG;
    strncpy(l_ipc_msg->data.dhcp_alg_set_config.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(&l_ipc_msg->data.dhcp_alg_set_config.config,
            config,
            sizeof(l_ipc_msg->data.dhcp_alg_set_config.config));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_SET_CONFIG_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_set_config_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_InitiateSearch(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName,
                    uint32_t                numInterfaces,
                    const NCM_DHCP_ALG_InterfaceInfo_t * interfaces)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_InitiateSearch");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, numInterfaces = %lu, interfaces = %#x", sessionHandle, ifName, numInterfaces, interfaces));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NOT_TRUE_GOTO_END((0U != numInterfaces));
    NCM_IF_NULL_PARAM_GOTO_END(interfaces);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_INITIATE_SEARCH;
    strncpy(l_ipc_msg->data.dhcp_alg_initiate_search.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.dhcp_alg_initiate_search.numInterfaces = numInterfaces;
    memcpy(&l_ipc_msg->data.dhcp_alg_initiate_search.interfaces,
            interfaces,
            sizeof(l_ipc_msg->data.dhcp_alg_initiate_search.interfaces));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_INITIATE_SEARCH_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_initiate_search_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;

}


SYSTEM_STATUS NCM_DHCP_ALG_CancelSearch(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_CancelSearch");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s", sessionHandle, ifName));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_CANCEL_SEARCH;
    strncpy(l_ipc_msg->data.dhcp_alg_cancel_search.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_CANCEL_SEARCH_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_cancel_search_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_ALG_GetSearchStatus(
                    NCM_SESSION_Handle_t    sessionHandle,
                    const NCM_IF_Name_t     ifName,
                    NCM_DHCP_ALG_SearchStatus_t * searchStatus)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_DHCP_ALG_GetSearchStatus");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = \"%s\", searchStatus = %#x", sessionHandle, ifName, searchStatus));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(searchStatus);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_ALG_GET_SEARCH_STATUS;
    strncpy(l_ipc_msg->data.dhcp_alg_get_search_status.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_ALG_GET_SEARCH_STATUS_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_alg_get_search_status_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( searchStatus,
                    &l_ipc_msg->data.dhcp_alg_get_search_status_resp.searchStatus,
                    sizeof(*searchStatus) );
            NCM_LOG_INFO(("The DHCP ALG search status on interface \"%s\": status \"%s\", "
                    "current interface \"%s\".",
                    ifName,
                    ncm_common_dhcp_alg_status_itos(searchStatus->status),
                    searchStatus->interface.ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_DHCP_SERVER_GetAddressesPool(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        struct sockaddr_storage * poolStartAddress,
        struct sockaddr_storage * poolEndAddress,
        uint32_t                  poolFilter)
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_DHCP_SERVER_GetAddressesPool");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = %s, poolStartAddress = %#x, poolEndAddress = %lu, poolFilter = %#x",
                sessionHandle, ifName, poolStartAddress, poolEndAddress, poolFilter));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(poolStartAddress);
    NCM_IF_NULL_PARAM_GOTO_END(poolEndAddress);


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DHCP_SERVER_GET_ADDRESSES_POOL;
    strncpy(l_ipc_msg->data.dhcp_server_get_addresses_pool.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.dhcp_server_get_addresses_pool.filter = poolFilter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == DHCP_SERVER_GET_ADDRESSES_POOL_RESP) )
    {
        l_st = l_ipc_msg->data.dhcp_server_get_addresses_pool_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
#ifndef DIAG_RELEASE
            char ll_addr[INET6_ADDRSTRLEN] = "";
#endif
            memcpy( poolStartAddress,
                    &l_ipc_msg->data.dhcp_server_get_addresses_pool_resp.poolStartAddress,
                    sizeof(struct sockaddr_storage) );
#ifndef DIAG_RELEASE
            (void)ncm_common_display_sockaddr_storage(poolStartAddress, ll_addr, sizeof(ll_addr));
            NCM_LOG_INFO(("The DHCP Server pool start address of the interface \"%s\" is %s.",
                            ifName, ll_addr));
#endif

            memcpy( poolEndAddress,
                    &l_ipc_msg->data.dhcp_server_get_addresses_pool_resp.poolEndAddress,
                    sizeof(struct sockaddr_storage) );
#ifndef DIAG_RELEASE
            (void)ncm_common_display_sockaddr_storage(poolEndAddress, ll_addr, sizeof(ll_addr));
            NCM_LOG_INFO(("The DHCP Server pool end address of the interface \"%s\" is %s.",
                            ifName, ll_addr));
#endif
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IP_IsValidAddress(
        const struct sockaddr_storage   * address,
        bool                            * isValid,
        uint32_t                          flags)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_OK;
    uint32_t           l_local_flags = 0U;

    NCM_LOG_FN_ENTRY("NCM_IP_IsValidAddress");
    NCM_LOG_PARAMS(("address = %#x, isValid = %#x, flags = %#x", address, isValid, flags));

    NCM_IF_NULL_PARAM_GOTO_END(address);
    NCM_IF_NULL_PARAM_GOTO_END(isValid);
    NCM_IF_NOT_TRUE_GOTO_END(((flags & (NCM_IP_ADDRESS_CHECK_RESERVED|NCM_IP_ADDRESS_CHECK_AUTO_IP|NCM_IP_ADDRESS_CHECK_MULTICAST)) == flags));

    if ((flags & NCM_IP_ADDRESS_CHECK_RESERVED) == NCM_IP_ADDRESS_CHECK_RESERVED)
    {
        l_local_flags |= (NCM_COMMON_ADDRESS_REJECT_ANY|NCM_COMMON_ADDRESS_REJECT_BROADCAST);
    }
    if ((flags & NCM_IP_ADDRESS_CHECK_AUTO_IP) == NCM_IP_ADDRESS_CHECK_AUTO_IP)
    {
        l_local_flags |= NCM_COMMON_ADDRESS_REJECT_AUTO_IP;
    }
    if ((flags & NCM_IP_ADDRESS_CHECK_MULTICAST) == NCM_IP_ADDRESS_CHECK_MULTICAST)
    {
        l_local_flags |= NCM_COMMON_ADDRESS_REJECT_MULTICAST;
    }
    /* Defaulty set to true */
    (*isValid) = ncm_common_check_sockaddr_storage(address, l_local_flags);
#ifndef DIAG_RELEASE
    {
        char l_addr_string[INET6_ADDRSTRLEN] = "";

        memset(l_addr_string, 0, sizeof(l_addr_string));
        (void)ncm_common_display_sockaddr_storage(address, l_addr_string, sizeof(l_addr_string));
        NCM_LOG_INFO(("The address \"%s\" is %s.", l_addr_string, ((*isValid)?"valid":"not valid")));
    }
#endif /* !DIAG_RELEASE */

end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_TIME_SetEnableState(
          NCM_SESSION_Handle_t      sessionHandle,
          bool                      enable )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_TIME_SetEnableState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, enable = %#x", sessionHandle, enable));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = TIME_SET_ENABLE;
    l_ipc_msg->data.time_set_enable_state.enable = enable;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == TIME_SET_ENABLE_RESP) )
    {
        l_st = l_ipc_msg->data.time_set_enable_state_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_TIME_GetEnableState(
          NCM_SESSION_Handle_t      sessionHandle,
          bool                    * enable )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_TIME_GetEnableState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, enable = %#x", sessionHandle, enable));


    NCM_IF_NULL_PARAM_GOTO_END(enable);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = TIME_GET_ENABLE;
    /* No param to fill... */

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == TIME_GET_ENABLE_RESP) )
    {
        l_st = l_ipc_msg->data.time_get_enable_state_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *enable = l_ipc_msg->data.time_get_enable_state_resp.enable;

            NCM_LOG_INFO(("Time synchronization is %s.", (*enable) ? "enabled" : "disabled"));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_TIME_SetServers(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_URL_t           primaryServerURL,
        const NCM_URL_t           secondaryServerURL )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_TIME_SetServers");
    NCM_LOG_PARAMS(("sessionHandle = %#x, primaryServerURL = \"%s\", secondaryServerURL = \"%s\"",
            sessionHandle,
            (primaryServerURL == NULL) ? "NULL" : primaryServerURL,
            (secondaryServerURL == NULL) ? "NULL" : secondaryServerURL));


    /*NCM_IF_NULL_PARAM_GOTO_END(primaryServerURL);
    NCM_IF_NULL_PARAM_GOTO_END(secondaryServerURL);*/

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = TIME_SET_SERVERS;
    strncpy(l_ipc_msg->data.time_set_servers.primaryServerURL,
            ((primaryServerURL == NULL) ? "" : primaryServerURL),
            sizeof(NCM_URL_t)/*sizeof(l_ipc_msg->data.time_set_servers.primaryServerURL)*/);
    strncpy(l_ipc_msg->data.time_set_servers.secondaryServerURL,
            ((secondaryServerURL == NULL) ? "" : secondaryServerURL),
            sizeof(NCM_URL_t)/*sizeof(l_ipc_msg->data.time_set_servers.secondaryServerURL)*/);

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == TIME_SET_SERVERS_RESP) )
    {
        l_st = l_ipc_msg->data.time_set_servers_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_TIME_GetServers(
        NCM_SESSION_Handle_t      sessionHandle,
        NCM_URL_t                 primaryServerURL,
        NCM_URL_t                 secondaryServerURL )
{
    SYSTEM_STATUS       l_st = NCM_STATUS_FAILURE;
    ncm_t             * l_ncm = NULL;
    ncm_ipc_msg_t     * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_TIME_GetServers");
    NCM_LOG_PARAMS(("sessionHandle = %#x, primaryServerURL = %#x, secondaryServerURL = %#x", sessionHandle, primaryServerURL, secondaryServerURL));


    NCM_IF_NULL_PARAM_GOTO_END(primaryServerURL);
    NCM_IF_NULL_PARAM_GOTO_END(secondaryServerURL);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = TIME_GET_SERVERS;
    /* No param to fill... */

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == TIME_GET_SERVERS_RESP) )
    {
        l_st = l_ipc_msg->data.time_get_servers_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            strncpy(primaryServerURL,
                    l_ipc_msg->data.time_get_servers_resp.primaryServerURL,
                    sizeof(NCM_URL_t)/*sizeof(primaryServerURL)*/);

            strncpy(secondaryServerURL,
                    l_ipc_msg->data.time_get_servers_resp.secondaryServerURL,
                    sizeof(NCM_URL_t)/*sizeof(secondaryServerURL)*/);

            NCM_LOG_INFO(("Primary time server: \"%s\"", primaryServerURL));
            NCM_LOG_INFO(("Secondary time server: \"%s\"", secondaryServerURL));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


/*
 * New Handle API
 */


/*
 * Route
 * ncm_route.h
 */
SYSTEM_STATUS NCM_ROUTES_CreateRouteHandle(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t        *routeHandle)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_CreateRouteHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandle = %#x", sessionHandle, routeHandle));

    NCM_IF_NULL_PARAM_GOTO_END(routeHandle);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CREATE_ROUTE_HANDLE;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == CREATE_ROUTE_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.create_route_handle_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(routeHandle,
                   &l_ipc_msg->data.create_route_handle_resp.routeHandle,
                   sizeof(NCM_RouteHandle_t));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );

end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_ROUTES_GetRouteHandles(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t     * routeHandles,
        uint32_t                numHandles,
        uint32_t              * numHandlesReturned,
        uint32_t                filter)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    uint32_t		   l_i = 0U;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_GetRouteHandles");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandles = %#x, numHandles = %#x, numHandlesReturned = %#x, filter = %#x", sessionHandle, routeHandles, numHandles, numHandlesReturned, filter));

    NCM_IF_NULL_PARAM_GOTO_END(numHandlesReturned);
    NCM_IF_NOT_TRUE_GOTO_END((0U == numHandles)
                            || ((0U != numHandles) && (NULL != routeHandles)));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ROUTE_HANDLES;
    l_ipc_msg->data.get_route_handles.nb = numHandles;
    l_ipc_msg->data.get_route_handles.filter = filter;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    do
    {
        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ROUTE_HANDLES_RESP) )
        {
            /*Last message containing status and real number of element*/
            if(l_ipc_msg->data.get_route_handles_resp.rtn_status != 0U)
            {
                *numHandlesReturned = l_ipc_msg->data.get_route_handles_resp.nb_return;
                l_st = l_ipc_msg->data.get_route_handles_resp.rtn_status;

                NCM_LOG_INFO(("numHandlesReturned = %u, status: %#x.",
                        *numHandlesReturned, l_st));
            }
            else
            {
                routeHandles[l_i] = l_ipc_msg->data.get_route_handles_resp.routeHandle;
                NCM_LOG_INFO(("The route handle N#%u is %#x.", l_i, routeHandles[l_i]));
                l_i++;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %#x.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
    } while(l_ipc_msg->data.get_route_handles_resp.rtn_status == 0U);


Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_ROUTES_SetSourceAddress(
        NCM_SESSION_Handle_t            sessionHandle,
        NCM_RouteHandle_t               routeHandle,
        const struct sockaddr_storage * routeSource)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_SetSourceAddressByHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandle = %#x, routeSource = %#x", sessionHandle, routeHandle, routeSource));

    NCM_IF_NOT_TRUE_GOTO_END((NCM_ROUTE_ILLEGAL_HANDLE != routeHandle));
    NCM_IF_NULL_PARAM_GOTO_END(routeSource);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = SET_RT_SRC_ADRESS;
    l_ipc_msg->data.set_route_src_addr.routeHandle = routeHandle;
    memcpy( &l_ipc_msg->data.set_route_src_addr.routeSource,
             routeSource,
             sizeof(struct sockaddr_storage) );


    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == SET_RT_SRC_ADRESS_RESP) )
    {
        l_st = l_ipc_msg->data.set_route_src_addr_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_ROUTES_SetRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle,
        const NCM_Route_t     * route)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_SetRoute");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandle = %#x,  route = %#x", sessionHandle, routeHandle, route));

    NCM_IF_NOT_TRUE_GOTO_END((NCM_ROUTE_ILLEGAL_HANDLE != routeHandle));
    NCM_IF_NULL_PARAM_GOTO_END(route);

    NCM_COMMON_DISPLAY_ROUTE( route, INFO );

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = SET_ROUTE;
    l_ipc_msg->data.set_route.routeHandle = routeHandle;
    memcpy( &l_ipc_msg->data.set_route.route,
             route,
             sizeof(NCM_Route_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == SET_ROUTE_RESP) )
    {
        l_st = l_ipc_msg->data.set_route_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_ROUTES_GetRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle,
        NCM_Route_t           * route)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_GetRoute");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandle = %#x,  route = %#x", sessionHandle, routeHandle, route));

    NCM_IF_NOT_TRUE_GOTO_END((NCM_ROUTE_ILLEGAL_HANDLE != routeHandle));
    NCM_IF_NULL_PARAM_GOTO_END(route);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ROUTE;
    l_ipc_msg->data.get_route.routeHandle = routeHandle;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ROUTE_RESP) )
    {
        l_st = l_ipc_msg->data.get_route_resp.rtn_status;
        memcpy( route, &l_ipc_msg->data.get_route_resp.route, sizeof(*route) );

        NCM_COMMON_DISPLAY_ROUTE( route, INFO );
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_ROUTES_DelRouteByHandle(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_ROUTES_DelRouteByHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, routeHandle = %#x", sessionHandle, routeHandle));

    NCM_IF_NOT_TRUE_GOTO_END((NCM_ROUTE_ILLEGAL_HANDLE != routeHandle));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DEL_ROUTE_BY_HANDLE;
    l_ipc_msg->data.del_route_by_handle.routeHandle = routeHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == DEL_ROUTE_BY_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.del_route_by_handle_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );


end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



static SYSTEM_STATUS NCM_ROUTES_GetDefaultRoute_int(
        ncm_t                     * ncm,
        ncm_ipc_msg_t             * ipc_msg,
        NCM_RouteHandle_t         * defaultRouteHandle,
        bool                        is_v6)
{
    SYSTEM_STATUS      l_status = NCM_STATUS_OK;
    ncm_t            * l_ncm = ncm;
    ncm_ipc_msg_t    * l_ipc_msg = ipc_msg;

    NCM_LOG_FN_ENTRY("NCM_ROUTES_GetDefaultRoute_int");

    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_DEFAULT_ROUTE_HANDLE;
    l_ipc_msg->data.get_default_route_handle.is_v6 = is_v6;

    l_status = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_DEFAULT_ROUTE_HANDLE_RESP) )
    {
        l_status = l_ipc_msg->data.get_default_route_handle_resp.rtn_status;
        if (NCM_STATUS_NO_EXIST == l_status)
        {
            NCM_LOG_INFO(("Default route v%d currently not present.", is_v6 ?6:4));

            *defaultRouteHandle = NCM_ROUTE_ILLEGAL_HANDLE;
            l_status = NCM_STATUS_OK;
            goto Error;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the route v%d handle: %#x.", is_v6 ?6:4, l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Get default route v%d handle %#x",
                l_ipc_msg->data.get_default_route_handle_resp.defaultRouteHandle, is_v6 ?6:4));

        *defaultRouteHandle = l_ipc_msg->data.get_default_route_handle_resp.defaultRouteHandle;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS NCM_ROUTES_GetDefaultRouteHandles(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t     * defaultRouteHandle,
        NCM_RouteHandle_t     * defaultRouteV6Handle)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_OK;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_ROUTES_GetDefaultRouteHandles");
    NCM_LOG_PARAMS(("sessionHandle = %#x, defaultRouteHandle = %#x, defaultRouteV6Handle = %#x",
                     sessionHandle, defaultRouteHandle, defaultRouteV6Handle));

    /* At least one handle must be retrieved. */
    NCM_IF_NOT_TRUE_GOTO_END((NULL != defaultRouteHandle) || (NULL != defaultRouteV6Handle));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);

    if (NULL != defaultRouteHandle)
    {
        l_st = NCM_ROUTES_GetDefaultRoute_int(
                l_ncm,
                l_ipc_msg,
                defaultRouteHandle,
                false);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto Error;
        }
    }

    if (NULL != defaultRouteV6Handle)
    {
        l_st = NCM_ROUTES_GetDefaultRoute_int(
                l_ncm,
                l_ipc_msg,
                defaultRouteV6Handle,
                true);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            goto Error;
        }
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


/*
 * Addresses
 * ncm_ip.h
 */

SYSTEM_STATUS NCM_IP_GetAddressHandles(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        NCM_IP_AddressHandle_t  * addressHandles,
        uint32_t                  numHandles,
        uint32_t                * numHandlesReturned,
        uint32_t                  filter)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    uint32_t		   l_i = 0U;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAddressHandles");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = \"%s\", addressHandles = %#x, numHandles = %#x, numHandlesReturned = %#x, ifFilter = %#x",
                     sessionHandle, ifName, addressHandles, numHandles, numHandlesReturned, filter));


    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(numHandlesReturned);
    NCM_IF_NOT_TRUE_GOTO_END((0U == numHandles)
                            || ((0U != numHandles) && (NULL != addressHandles)));

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ADDR_HANDLES;
    strncpy( l_ipc_msg->data.get_addr_handles.ifName,
                ifName,
                sizeof(NCM_IF_Name_t) );
    l_ipc_msg->data.get_addr_handles.nb = numHandles;
    l_ipc_msg->data.get_addr_handles.filter = filter;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    do
    {
        l_ipc_msg = ncm_msg_read(l_ncm->msg);
        if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ADDR_HANDLES_RESP) )
        {
            if(l_ipc_msg->data.get_addr_handles_resp.rtn_status != 0U)
            {
                /* Last message containing status and real number of element*/
                *numHandlesReturned = l_ipc_msg->data.get_addr_handles_resp.nb_return;
                l_st = l_ipc_msg->data.get_addr_handles_resp.rtn_status;

                NCM_LOG_INFO(("numHandlesReturned = %#x", l_ipc_msg->data.get_addr_handles_resp.nb_return));
                NCM_LOG_INFO(("rtn_status = %#x", l_ipc_msg->data.get_addr_handles_resp.rtn_status));
            }
            else
            {
                /* Otherwise, the message contains an element. */
                addressHandles[l_i] = l_ipc_msg->data.get_addr_handles_resp.addressHandle;
                NCM_LOG_INFO(("The address handle N#%lu is %#x.", l_i, addressHandles[l_i]));
                l_i++;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Received unexpected message: %#x.", l_ipc_msg->type));
            l_st = NCM_STATUS_FAILURE;
            goto Error;
        }
    } while(l_ipc_msg->data.get_addr_handles_resp.rtn_status == 0U);

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_GetAddress(
        NCM_SESSION_Handle_t       sessionHandle,
        NCM_IP_AddressHandle_t     addressHandle,
        struct sockaddr_storage   * address,
        uint32_t                  * prefixLength)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAddress");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, address = %#x, prefixLength = %#x",
            sessionHandle, addressHandle, address, prefixLength));


    NCM_IF_NULL_PARAM_GOTO_END(address);
    NCM_IF_NULL_PARAM_GOTO_END(prefixLength);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ADDR_BY_HANDLE;
    l_ipc_msg->data.get_addr_by_handle.addressHandle = addressHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ADDR_BY_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.get_addr_by_handle_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy( address,
                    &l_ipc_msg->data.get_addr_by_handle_resp.address.address,
                    sizeof(*address) );
            *prefixLength = l_ipc_msg->data.get_addr_by_handle_resp.address.prefixLength;

            NCM_COMMON_DISPLAY_SOCKADDR_STORAGE( address, *prefixLength, INFO );
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_GetAddressAddressingType(
        NCM_SESSION_Handle_t      sessionHandle,
        NCM_IP_AddressHandle_t    addressHandle,
        NCM_IF_AddressingType_t * addressAddressingType)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAddressAddressingType");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, addressAddressingType = %#x", sessionHandle, addressHandle, addressAddressingType));

    NCM_IF_NULL_PARAM_GOTO_END(addressAddressingType);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ADDR_TYPE;
    l_ipc_msg->data.get_addr_type.addressHandle = addressHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ADDR_TYPE_RESP) )
    {
        l_st = l_ipc_msg->data.get_addr_type_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(addressAddressingType,
                    &l_ipc_msg->data.get_addr_type_resp.addressAddressingType,
                    sizeof(NCM_IF_AddressingType_t));
            NCM_LOG_INFO(("The addressing type of the address which has the following handle (%#x) is %s(%#x).",
                        addressHandle, ncm_common_addressing_type_itos(*addressAddressingType), (*addressAddressingType)));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_CreateAddressHandle(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        NCM_IP_AddressHandle_t  * addressHandle)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_CreateAddressHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, ifName = \"%s\", addressHandle = %#x", sessionHandle, ifName, addressHandle));


    NCM_IF_NULL_PARAM_GOTO_END(addressHandle);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = CREATE_ADDR_HANDLE;
    strncpy( l_ipc_msg->data.create_addr_handle.ifName,
             ifName,
             sizeof(NCM_IF_Name_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == CREATE_ADDR_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.create_addr_handle_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(addressHandle,
                    &l_ipc_msg->data.create_addr_handle_resp.addressHandle,
                    sizeof(NCM_IP_AddressHandle_t));
            NCM_LOG_INFO(("The returned Handle is \"%#x\".", *addressHandle));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IP_GetAddressState(
        NCM_SESSION_Handle_t      sessionHandle,
        NCM_IP_AddressHandle_t    addressHandle,
        NCM_IP_AddressState_t   * addressState)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAddressState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, addressState = %#x", sessionHandle, addressHandle, addressState));


    NCM_IF_NULL_PARAM_GOTO_END(addressState);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ADDR_STATE;
    l_ipc_msg->data.get_addr_state.addressHandle = addressHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ADDR_STATE_RESP) )
    {
        l_st = l_ipc_msg->data.get_addr_state_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(addressState,
                    &l_ipc_msg->data.get_addr_state_resp.addressState,
                    sizeof(NCM_IP_AddressState_t));
            NCM_LOG_INFO(("The state of the address which has the handle %#x is %s(%#x).",
                        addressHandle, ncm_common_ip_address_state_itos(*addressState), *addressState));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_GetAddressLifetime(
        NCM_SESSION_Handle_t            sessionHandle,
        const NCM_IP_AddressHandle_t    addressHandle,
        NCM_Time_t                    * preferredLifetime,
        NCM_Time_t                    * validLifetime)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAddressLifetime");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, preferredLifetime = %#x, validLifetime = %#x", sessionHandle, addressHandle, preferredLifetime, validLifetime));


    NCM_IF_NULL_PARAM_GOTO_END(preferredLifetime);
    NCM_IF_NULL_PARAM_GOTO_END(validLifetime);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_ADDR_LIFETIME;
    l_ipc_msg->data.get_addr_lifetime.addressHandle = addressHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_ADDR_LIFETIME_RESP) )
    {
        l_st = l_ipc_msg->data.get_addr_lifetime_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(preferredLifetime,
                    &l_ipc_msg->data.get_addr_lifetime_resp.preferredLifetime,
                    sizeof(NCM_Time_t));
            memcpy(validLifetime,
                    &l_ipc_msg->data.get_addr_lifetime_resp.validLifetime,
                    sizeof(NCM_Time_t));
            NCM_LOG_INFO(("The preferred lifetime is %lu, the valid lifetime is %lu.",
                        *preferredLifetime, *validLifetime));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_SetAddress(
        NCM_SESSION_Handle_t              sessionHandle,
        NCM_IP_AddressHandle_t            addressHandle,
        const struct sockaddr_storage   * address,
        uint8_t                           prefixLength)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_SetAddress");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, address = %#x, prefixLength = %#x", sessionHandle, addressHandle, address, prefixLength));


    NCM_IF_NULL_PARAM_GOTO_END(address);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }
    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = SET_ADDR;
    l_ipc_msg->data.set_addr.addressHandle = addressHandle;
    memcpy( &l_ipc_msg->data.set_addr.address,
            address,
            sizeof(struct sockaddr_storage) );
    l_ipc_msg->data.set_addr.prefixLength = prefixLength;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == SET_ADDR_RESP) )
    {
        l_st = l_ipc_msg->data.set_addr_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IP_SetAddressByPrefix(
        NCM_SESSION_Handle_t            sessionHandle,
        NCM_IP_AddressHandle_t          addressHandle,
        const struct sockaddr_storage * prefix,
        uint8_t                         prefixLength)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_SetAddressByPrefix");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x, prefix = %#x, prefixLength = %#x", sessionHandle, addressHandle, prefix, prefixLength));


    NCM_IF_NULL_PARAM_GOTO_END(prefix);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = SET_ADDR_BY_PREFIX;
    l_ipc_msg->data.set_addr_by_prefix.addressHandle = addressHandle;
    memcpy( &l_ipc_msg->data.set_addr_by_prefix.address,
            prefix,
            sizeof(struct sockaddr_storage) );
    l_ipc_msg->data.set_addr_by_prefix.prefixLength = prefixLength;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == SET_ADDR_BY_PREFIX_RESP) )
    {
        l_st = l_ipc_msg->data.set_addr_by_prefix_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_IP_DelAddressByHandle(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IP_AddressHandle_t      addressHandle)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_DelAddressByHandle");
    NCM_LOG_PARAMS(("sessionHandle = %#x, addressHandle = %#x", sessionHandle, addressHandle));


    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DEL_ADDR_BY_HANDLE;
    l_ipc_msg->data.del_addr_by_handle.addressHandle = addressHandle;
    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == DEL_ADDR_BY_HANDLE_RESP) )
    {
        l_st = l_ipc_msg->data.del_addr_by_handle_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_EnableAutoconf(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IF_Name_t               interface,
        NCM_IP_AUTOCONF_Options_t   options)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_EnableAutoconf");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", options = %#x", sessionHandle, interface, options));


    NCM_IF_NULL_PARAM_GOTO_END(interface);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = ENABLE_AUTOCONF;
    strncpy( l_ipc_msg->data.enable_autoconf.interface,
            interface,
            sizeof(NCM_IF_Name_t) );
    memcpy( &l_ipc_msg->data.enable_autoconf.options,
            &options,
            sizeof(NCM_IP_AUTOCONF_Options_t) );

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == ENABLE_AUTOCONF_RESP) )
    {
        l_st = l_ipc_msg->data.enable_autoconf_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_DisableAutoconf(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_IF_Name_t           interface)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_DisableAutoconf");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\"", sessionHandle, interface));


    NCM_IF_NULL_PARAM_GOTO_END(interface);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = DISABLE_AUTOCONF;
    strncpy( l_ipc_msg->data.disable_autoconf.interface,
            interface,
            sizeof(NCM_IF_Name_t) );


    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == DISABLE_AUTOCONF_RESP) )
    {
        l_st = l_ipc_msg->data.disable_autoconf_resp.rtn_status;
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_IP_GetAutoconfOption(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IF_Name_t               interface,
        NCM_IP_AUTOCONF_Options_t * options)
{

    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;
    NCM_LOG_FN_ENTRY("NCM_IP_GetAutoconfOption");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", options = %#x", sessionHandle, interface, options));

    NCM_IF_NULL_PARAM_GOTO_END(interface);
    NCM_IF_NULL_PARAM_GOTO_END(options);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = GET_AUTOCONF_OPT;
    strncpy( l_ipc_msg->data.get_autoconf_opt.interface,
             interface,
             sizeof(NCM_IF_Name_t) );


    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
            (l_ipc_msg->type == GET_AUTOCONF_OPT_RESP) )
    {
        l_st = l_ipc_msg->data.get_autoconf_opt_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            memcpy(options,
                    &l_ipc_msg->data.get_autoconf_opt_resp.options,
                    sizeof(NCM_IP_AUTOCONF_Options_t));
            NCM_LOG_INFO(("The autoconfiguration options are %#x.", *options));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


#ifdef MOCA_SUPPORTED
SYSTEM_STATUS NCM_MOCA_SetPassword(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        const NCM_MOCA_Password_t   password)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_SetPassword");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", password = \"%s\" ", sessionHandle, ifName, password));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(password);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_SET_PASSWORD;
    strncpy(l_ipc_msg->data.moca_set_password.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    memcpy(l_ipc_msg->data.moca_set_password.password,
            password,
            sizeof(NCM_MOCA_Password_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_SET_PASSWORD_RESP) )
    {
        l_st = l_ipc_msg->data.moca_set_password_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("NCM_MOCA_SetPassword on interface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_MOCA_GetPassword(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_Password_t         password)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_GetPassword");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\" ", sessionHandle, ifName));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(password);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_GET_PASSWORD;
    strncpy(l_ipc_msg->data.moca_get_password.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_GET_PASSWORD_RESP) )
    {
        l_st = l_ipc_msg->data.moca_get_password_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            strncpy(password,
                    l_ipc_msg->data.moca_get_password_resp.password,
                    sizeof(NCM_MOCA_Password_t));
            NCM_LOG_INFO(("NCM_MOCA_GetPassword on interface named \"%s\" is ok. password = \"%s\".",
                            ifName, password));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_MOCA_SetOperatingBand(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_FrequencyBand_t    operatingBand)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_SetOperatingBand");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", operatingBand = %#x", sessionHandle, ifName, operatingBand));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_SET_OPERATING_BAND;
    strncpy(l_ipc_msg->data.moca_set_operating_band.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.moca_set_operating_band.operatingBand = operatingBand;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_SET_OPERATING_BAND_RESP) )
    {
        l_st = l_ipc_msg->data.moca_set_operating_band_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("NCM_MOCA_SetOperatingBand on interface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS NCM_MOCA_GetOperatingBand(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_FrequencyBand_t  * operatingBand)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_GetOperatingBand");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\" ", sessionHandle, ifName));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(operatingBand);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_GET_OPERATING_BAND;
    strncpy(l_ipc_msg->data.moca_get_operating_band.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_GET_OPERATING_BAND_RESP) )
    {
        l_st = l_ipc_msg->data.moca_get_operating_band_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *operatingBand = l_ipc_msg->data.moca_get_operating_band_resp.operatingBand;
            NCM_LOG_INFO(("NCM_MOCA_GetOperatingBand on interface named \"%s\" is ok. operatingBand = %#x",
                            ifName, *operatingBand));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_MOCA_SetFrequency(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_ChannelFrequency_t frequency)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_SetFrequency");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", frequency = %#x", sessionHandle, ifName, frequency));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_SET_FREQUENCY;
    strncpy(l_ipc_msg->data.moca_set_freq.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.moca_set_freq.frequency = frequency;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }

    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_SET_FREQUENCY_RESP) )
    {
        l_st = l_ipc_msg->data.moca_set_freq_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_INFO(("NCM_MOCA_SetFrequency on interface named \"%s\" is ok",
                            ifName));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }

Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS NCM_MOCA_GetCurrentFrequency(
        NCM_SESSION_Handle_t            sessionHandle,
        const NCM_IF_Name_t             ifName,
        NCM_MOCA_ChannelFrequency_t   * frequency)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_GetCurrentFrequency");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", frequency_ptr = %#x", sessionHandle, ifName, frequency));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(frequency);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_GET_CURRENT_FREQUENCY;
    strncpy(l_ipc_msg->data.moca_get_current_freq.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }
    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_GET_CURRENT_FREQUENCY_RESP) )
    {
        l_st = l_ipc_msg->data.moca_get_current_freq_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *frequency = l_ipc_msg->data.moca_get_current_freq_resp.channelFrequency;
            NCM_LOG_INFO(("NCM_MOCA_GetCurrentFrequency on interface named \"%s\" is ok. frequency = %#x",
                            ifName, *frequency));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_MOCA_SetWakeOnBeaconEnabled(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        bool                        isWoBEnabled)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_SetWakeOnBeaconEnabled");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", isWoBEnabled = %u", sessionHandle, ifName, isWoBEnabled));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_SET_WOB_ENABLED;
    strncpy(l_ipc_msg->data.moca_set_wob_enabled.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));
    l_ipc_msg->data.moca_set_wob_enabled.isWoBEnabled = isWoBEnabled;

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }
    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_SET_WOB_ENABLED_RESP) )
    {
        l_st = l_ipc_msg->data.moca_set_wob_enabled_resp.rtn_status;
        /*if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *frequency = l_ipc_msg->data.moca_get_current_freq_resp.channelFrequency;
            NCM_LOG_INFO(("NCM_MOCA_GetCurrentFrequency on interface named \"%s\" is ok. frequency = %#x",
                            ifName, *frequency));
        }*/
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}



SYSTEM_STATUS NCM_MOCA_GetState(
        NCM_SESSION_Handle_t            sessionHandle,
        const NCM_IF_Name_t             ifName,
        NCM_MOCA_InterfaceState_t     * interfaceState)
{
    SYSTEM_STATUS      l_st = NCM_STATUS_FAILURE;
    ncm_t            * l_ncm = NULL;
    ncm_ipc_msg_t    * l_ipc_msg = NULL;

    NCM_LOG_FN_ENTRY("NCM_MOCA_GetState");
    NCM_LOG_PARAMS(("sessionHandle = %#x, interface = \"%s\", interfaceState_ptr = %#x", sessionHandle, ifName, interfaceState));

    NCM_IF_NULL_PARAM_GOTO_END(ifName);
    NCM_IF_NULL_PARAM_GOTO_END(interfaceState);

    l_ncm = ncm_client_get_from_handle_and_lock( sessionHandle );
    if ( NULL == l_ncm )
    {
        NCM_LOG_ERROR(("Failed to get ncm from sessionHandle."));
        l_st = NCM_STATUS_INVALID_PARAMETER;
        goto end;
    }

    l_ipc_msg = ncm_msg_get(l_ncm->msg);
    memset(l_ipc_msg, 0, sizeof(*l_ipc_msg));
    l_ipc_msg->type = MOCA_GET_STATE;
    strncpy(l_ipc_msg->data.moca_get_state.if_name,
            ifName,
            sizeof(NCM_IF_Name_t));

    l_st = ncm_comm_send_msg((void *)l_ncm,l_ncm->msg);
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        goto Error;
    }
    l_ipc_msg = ncm_msg_read(l_ncm->msg);
    if ((l_ipc_msg != NULL) &&
        (l_ipc_msg->type == MOCA_GET_STATE_RESP) )
    {
        l_st = l_ipc_msg->data.moca_get_state_resp.rtn_status;
        if ( SYSTEM_STATUS_IS_OK(l_st) )
        {
            *interfaceState = l_ipc_msg->data.moca_get_state_resp.interfaceState;
            NCM_LOG_INFO(("NCM_MOCA_GetState on interface named \"%s\" returned ok. interfaceState = %#x",
                            ifName, *interfaceState));
        }
    }
    else
    {
        NCM_LOG_ERROR(("Received unexpected message: %d.", l_ipc_msg->type));
        l_st = NCM_STATUS_FAILURE;
    }
Error:
    ncm_client_free_handle_and_unlock( l_ncm );
end:
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

#endif /* MOCA_SUPPORTED */
