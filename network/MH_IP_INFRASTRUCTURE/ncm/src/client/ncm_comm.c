/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <errno.h>
#include <semaphore.h>
#include <string.h>
#include <sys/time.h>

#include <ipc_client.h>
#include <ssm_api.h>
#include <ssm_api_componentrecord.h>
#include <ssm_api_search.h>

#include <ncm.h>
#include <ncm_comm.h>
#include <ncm_client_mem.h>
#include <ncm_common.h>


struct ncm_comm_st {
    ncm_comm_get_message_t      get_message_func;
    ncm_comm_treat_event_t      treat_event_func;
    IPC_ConnectionHandle        conn_hdl;    
    SSM_API_Search_Hdl          search_hdl;
    SSM_API_Search_NResults     nb_results;
    sem_t                       oIpcAddressSync;
    uint32_t                    ref_cnt;
};

ncm_comm_t  *g_comm=NULL;

static SYSTEM_STATUS ncm_comm_init(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_comm_init");

    l_ret = IPC_CLIENT_Init();
    if(l_ret != IPC_CLIENT_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to initialize IPC client: %#lx",
                    l_ret)); 
        l_ret = NCM_STATUS_FAILURE;
    }
    else
    {
        /* Initialize SSM client */
        l_ret = SSM_API_Init();
        if(l_ret != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to initialize SSM client: %#lx",
                        l_ret)); 
            l_ret = NCM_STATUS_FAILURE;
        }
        else
        {
            l_ret = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static SYSTEM_STATUS ncm_comm_term(void)
{
    SYSTEM_STATUS   l_ret;
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_comm_term");
    /* Initialize SSM client */
    l_ret = SSM_API_Term();
    if(l_ret != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not terminate SSM client")); 
        l_status = NCM_STATUS_FAILURE;
    }

    l_ret = IPC_CLIENT_Term();
    if(l_ret != IPC_CLIENT_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not terminate IPC client")); 
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_comm_msg_recv(
            IPC_MessageId   oMsgId,
            uint8_t         *puiMessage,
            uint16_t        uiMessageLen)
{
    SYSTEM_STATUS l_status = IPC_CLIENT_STATUS_OK;
    ncm_ipc_msg_t   *l_msg_ipc;
    ncm_msg_t       *l_msg_orig;

    NCM_LOG_FN_ENTRY("ncm_comm_msg_recv");
    l_msg_ipc = (ncm_ipc_msg_t *)puiMessage;
    if (l_msg_ipc == NULL)
    {
        NCM_LOG_ERROR(("Received a NULL message with the type %#lx "
                    "and length %#lx.", oMsgId, uiMessageLen));
        l_status = IPC_CLIENT_STATUS_ERROR;
    }
    else
    {
        NCM_LOG_INFO(("received msgid=%#x , len=%d, type=%d",
                    oMsgId,uiMessageLen,l_msg_ipc->type));

        if ( uiMessageLen != ncm_common_get_msg_real_size(l_msg_ipc))
        {
            l_status = IPC_CLIENT_STATUS_ERROR;
        }
        else
        {
            if ( (uint32_t)oMsgId == (uint32_t)K_ALL_SESSIONS_ID )
            {
                l_status = g_comm->treat_event_func(
                        (uint32_t)oMsgId,
                        l_msg_ipc);
            }
            else
            {
                l_msg_orig = g_comm->get_message_func((void *)oMsgId);
                if (l_msg_orig != NULL)
                {
                    if ( l_msg_ipc->type == SEND_EVENT )
                    {
                        l_status = g_comm->treat_event_func(
                                (uint32_t)oMsgId,
                                l_msg_ipc);
                    }
                    else
                    {
                        /* post message in the fifo buffered space */
                        NCM_LOG_INFO(("sent message type: %d ",l_msg_ipc->type));
                        ncm_itc_send_size(ncm_msg_fifo(l_msg_orig),
                                          (const ncm_itc_msg_t *)l_msg_ipc,
                                          uiMessageLen);
                        l_status = ncm_msg_post(l_msg_orig);
                        if ( !SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to post message: %#lx",
                                        l_status));
                        }
                        l_status = IPC_CLIENT_STATUS_OK;
                    }
                }
                else
                {
                    l_status = IPC_CLIENT_STATUS_ERROR;
                }
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_comm_close_channel(ncm_comm_t *comm)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS l_st = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_comm_close_channel");  

    l_ret = IPC_CLIENT_Close(comm->conn_hdl);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to close IPC channel: %#lx.", l_ret)); 
        l_st = NCM_STATUS_FAILURE;
    }
    memset(&(comm->conn_hdl), 0, sizeof(comm->conn_hdl));

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


static SYSTEM_STATUS ncm_comm_search_open_ipc_address(
    ncm_comm_t              *comm )
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS status = NCM_STATUS_FAILURE;
		
    register uint32_t i;

    IPC_ComponentVersion oComponentVersion;
    uint8_t auiIpcAddress[SSM_API_ComponentRecord_MAX_ADDRESS_LENGTH];

    NCM_LOG_FN_ENTRY("ncm_comm_search_open_ipc_address");

    for(i = 0U; i < comm->nb_results; i++)
    {
        SSM_API_ComponentRecord_Hdl oComponentRecordHandle;

        /* Get result from SSM search handle */
        l_ret = SSM_API_Search_GetResult(
                comm->search_hdl,
                i,
                &oComponentRecordHandle);
        if(l_ret != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to get information about component record: %#lx.\n",
                        l_ret));
            status = NCM_STATUS_FAILURE;
            goto onExitLabel;
        }

        /* Get the IPC address for a component */
        l_ret = SSM_API_ComponentRecord_GetIpcAddress(
                    oComponentRecordHandle, auiIpcAddress); 
        if(l_ret != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to get IPC address: %#lx.\n", l_ret)); 
            status = NCM_STATUS_FAILURE;
            goto onExitLabel;
        }

        NCM_LOG_INFO(("[INFO] Nb_Results = %d.\n", comm->nb_results));
        NCM_LOG_INFO(("[INFO] auiIpcAddress = %s.\n", auiIpcAddress));   
        NCM_LOG_INFO(("[INFO] NCM_VERSION_NUMBER = %i.\n", NCM_VERSION_NUMBER));   

        /* Open IPC client to send/receive request */
        l_ret = IPC_CLIENT_Open(
                auiIpcAddress,
                (unsigned char *)"NCM_RPC_CLIENT"/*NCM_RPC_CLT_ID*/,
                "NCM_RPC_CLIENT_THREAD", /* Madhusudhann */
                NCM_VERSION_NUMBER,
                ncm_comm_msg_recv,
                &(comm->conn_hdl),
                &oComponentVersion);
        if(l_ret != IPC_CLIENT_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to open client communication channel: %#lx.\n",
                        l_ret)); 
            status = NCM_STATUS_FAILURE;
            goto onExitLabel;
        }

        /* Check NCM_SVR component version */
        if(oComponentVersion != NCM_VERSION_NUMBER)
        {
            /** @todo : Check version compatibility between client/server */
            NCM_LOG_ERROR(("Invalid component version: %lu (!= %lu)\n",
                        oComponentVersion,
                        NCM_VERSION_NUMBER)); 
            l_ret = ncm_comm_close_channel(comm);
            if (l_ret != NCM_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to close client communication channel: %#lx.\n",
                    l_ret)); 
            }
            status = NCM_STATUS_FAILURE;
        }
        else
        {
            status = NCM_STATUS_OK;
        }
    }

onExitLabel:
    NCM_LOG_FN_EXIT(status);
    return status;
}


static void ncm_ipc_addr_cbk(
        SSM_API_Search_Hdl oSearchHdl,
        SSM_API_Search_NResults oNbResults)
{
    g_comm->search_hdl = oSearchHdl;
    g_comm->nb_results = oNbResults;

    (void)sem_post(&g_comm->oIpcAddressSync);
}

static SYSTEM_STATUS ncm_comm_open_channel(ncm_comm_t *comm)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE, l_status = NCM_STATUS_FAILURE;

    SSM_API_SearchCriteria_Hdl oSearchCriteriaHdl;
    SSM_API_Search_Hdl oSearchHdl;

    struct timespec tTimeSpec;
    struct timeval  tTimeValNow;

    NCM_LOG_FN_ENTRY("ncm_comm_open_channel");  

    if (sem_init(&comm->oIpcAddressSync, 0, 0U))
    {
        NCM_LOG_ERROR(("Failed to initialize the IPC semaphore: %#lx",
                    l_ret)); 
        l_ret = NCM_STATUS_FAILURE;
        goto onErrorLabel;
    }

    /* Build a lookup query to get information about NCM IPC server */
    l_status = SSM_API_SearchCriteria_Create(&oSearchCriteriaHdl);
    if (l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to create SSM search criteria: %#lx",
                    l_status)); 
        if (sem_destroy(&comm->oIpcAddressSync))
        {
            NCM_LOG_ERROR(("Failed to destroy the IPC semaphore: %ld",
                        errno)); 
        }
        memset(&comm->oIpcAddressSync,
                0,
                sizeof(comm->oIpcAddressSync));
        l_ret = NCM_STATUS_FAILURE;
        goto onErrorLabel;
    }

    /* Set the name of the component from which we get information */
    l_status = SSM_API_SearchCriteria_SetComponentName(
            oSearchCriteriaHdl,
            (unsigned char *)"NCM_RPC_SERVER"/*NCM_RPC_SRV_ID*/);
    if (l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to register component name: %#lx",
                    l_status)); 
        l_status = SSM_API_SearchCriteria_Delete(oSearchCriteriaHdl);
        if (l_status != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to delete component record: %#lx.",
                        l_status)); 
        }
        if (sem_destroy(&comm->oIpcAddressSync))
        {
            NCM_LOG_ERROR(("Failed to destroy the IPC semaphore: %ld",
                        errno)); 
        }
        memset(&comm->oIpcAddressSync,
                0,
                sizeof(comm->oIpcAddressSync));
        l_ret = NCM_STATUS_FAILURE;
        goto onErrorLabel;
    }

    /* Register the call from which the information can be obtained */
    l_status = SSM_API_Search_Create(&oSearchHdl, oSearchCriteriaHdl, 
            ncm_ipc_addr_cbk );
    if(l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to create SSM search request: %#lx",
                    l_status)); 
        l_status = SSM_API_SearchCriteria_Delete(oSearchCriteriaHdl);
        if (l_status != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to delete component record: %#lx.",
                        l_status)); 
        }
        if (sem_destroy(&comm->oIpcAddressSync))
        {
            NCM_LOG_ERROR(("Failed to destroy the IPC semaphore: %ld",
                        errno)); 
        }
        memset(&comm->oIpcAddressSync,
                0,
                sizeof(comm->oIpcAddressSync));
        l_ret = NCM_STATUS_FAILURE;
        goto onErrorLabel;
    }

    /* Information available */
    if (0 != gettimeofday(&tTimeValNow, NULL))
    {
        NCM_LOG_ERROR(("Failed to get time of day: %ld",
                    errno));
        l_ret = NCM_STATUS_FAILURE;
        goto cleanAndQuitLabel;
    }

    tTimeSpec.tv_sec  = tTimeValNow.tv_sec  + 10/*NCM_RPC_CLIENT_REQUEST_TIMEOUT*/;
    tTimeSpec.tv_nsec = tTimeValNow.tv_usec * 1000;

    if(sem_timedwait(&comm->oIpcAddressSync, &tTimeSpec) == -1)
    {
        /* Handle the request event */
        if (errno == ETIMEDOUT)
        {
            /* Information not found */
            NCM_LOG_ERROR(("SSM search timeout.")); 
            l_ret = NCM_STATUS_FAILURE;
            goto cleanAndQuitLabel;
        }
        else
        {
			NCM_LOG_ERROR(("SSM search failed (errno = %d)",
                        errno)); 
            l_ret = NCM_STATUS_FAILURE;
            goto cleanAndQuitLabel;
        }
    }
    else
    {
        l_ret = ncm_comm_search_open_ipc_address(comm);
        if (l_ret != NCM_STATUS_OK)
        {
            NCM_LOG_ERROR(("SSM search result parsing failed: %#lx.",
                        l_ret)); 
        }
        else
        {
            NCM_LOG_INFO(("Channel communication successfully created..."));
        }
    }

cleanAndQuitLabel:
    /* Register the call from which the information can be obtained */
    l_status = SSM_API_Search_Delete(oSearchHdl);
    if(l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to delete SSM search request: %#lx",
                    l_status)); 
        l_ret = NCM_STATUS_FAILURE;
    }

    /* Delete lookup query */
    l_status = SSM_API_SearchCriteria_Delete(oSearchCriteriaHdl);
    if (l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to delete component record: %#lx.",
                    l_status)); 
        l_ret = NCM_STATUS_FAILURE;
    }
    memset(&(comm->search_hdl), 0, sizeof(comm->search_hdl));
    comm->nb_results = 0U;

    /* Destroy the IPC semaphore */
    if (sem_destroy(&comm->oIpcAddressSync))
    {
        NCM_LOG_ERROR(("Failed to destroy the IPC semaphore: %ld",
                    errno)); 
        l_ret = NCM_STATUS_FAILURE;
    }
    memset(&comm->oIpcAddressSync,
            0,
            sizeof(comm->oIpcAddressSync));

onErrorLabel:
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


SYSTEM_STATUS ncm_comm_create(
    ncm_comm_get_message_t      get_message_func,
    ncm_comm_treat_event_t      treat_event_func)
{
    SYSTEM_STATUS   l_st = NCM_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("ncm_comm_create");

    if (g_comm == NULL)
    {
        l_st = ncm_comm_init();
        if ( !SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_ERROR(("Failed to initialize ncm_msg_comm: %#lx",
                        l_st));
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {
            g_comm = NCM_CLIENT_ALLOC(sizeof(ncm_comm_t));
            if (g_comm == NULL)
            {
                NCM_LOG_FATAL(("Failed to allocate ncm_comm_t."));
                l_st = ncm_comm_term();
                if (!SYSTEM_STATUS_IS_OK(l_st))
                {
                    NCM_LOG_ERROR(("Failed to terminate ncm_comm: %#lx",
                                l_st));
                }
                l_st = NCM_STATUS_FAILURE;
            }
            else
            {
#ifdef NCM_DEBUG_MEMORY
                NCM_LOG_INFO(("Allocated a communication channel of %uo at address %#x.",
                        sizeof(ncm_comm_t), g_comm));
#endif
                l_st = ncm_comm_open_channel(g_comm);
                if ( !SYSTEM_STATUS_IS_OK(l_st) )
                {
                    NCM_LOG_FATAL(("Failed to open channel ncm_comm_t: %#lx.",
                                l_st));
                    NCM_CLIENT_FREE(g_comm);
                    g_comm = NULL;
                    l_st = ncm_comm_term();
                    if (!SYSTEM_STATUS_IS_OK(l_st))
                    {
                        NCM_LOG_ERROR(("Failed to terminate ncm_comm: %#lx",
                                    l_st));
                    }
                    l_st = NCM_STATUS_FAILURE;
                }
                else
                {
                    g_comm->get_message_func = get_message_func;
                    g_comm->treat_event_func = treat_event_func;
                    g_comm->ref_cnt = 1U;
                    l_st = NCM_STATUS_OK;
                }
            }
        }
    }
    else
    {
        g_comm->ref_cnt++;
        l_st = NCM_STATUS_OK;
    }

    NCM_LOG_INFO(("g_comm->ref_cnt = %lu.",
    ((g_comm != NULL) ? g_comm->ref_cnt : 0)));

    return l_st;
}


SYSTEM_STATUS ncm_comm_send_msg(
    void                * id,
    ncm_msg_t           * msg )
{
    SYSTEM_STATUS   l_st;
    size_t size;
    
    NCM_LOG_FN_ENTRY("ncm_comm_send_msg");

    size = ncm_common_get_msg_real_size(ncm_msg_get(msg));
    NCM_LOG_INFO(("will send size=%d",size));
    l_st = IPC_CLIENT_Send( g_comm->conn_hdl,
                            (IPC_MessageId)id,
                            (uint8_t *)ncm_msg_get(msg),
                            (uint16_t)size);

    if (l_st != IPC_CLIENT_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not send request: %#lx", l_st)); 
        l_st = NCM_STATUS_FAILURE;      
    }
    else
    {
        l_st = NCM_STATUS_OK;
    }

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_comm_destroy(void)
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS   l_st = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_comm_destroy");

    if (g_comm == NULL)
    {
        NCM_LOG_ERROR(("No comm to destroy."));
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("g_comm->ref_cnt = %lu.",
                    g_comm->ref_cnt));
        if (g_comm->ref_cnt <= 1U)
        {
            l_ret = ncm_comm_close_channel(g_comm);
            if ( !SYSTEM_STATUS_IS_OK(l_ret) )
            {
                NCM_LOG_ERROR(("Failed to close IPC channel: %#lx.",
                            l_ret)); 
                l_st = NCM_STATUS_FAILURE;
            }
            l_ret = ncm_comm_term();
            if ( !SYSTEM_STATUS_IS_OK(l_ret) )
            {
                NCM_LOG_ERROR(("Failed to terminate ncm_comm: %#lx",
                            l_ret));
                l_st = NCM_STATUS_FAILURE;
            }
            memset(g_comm, 0, sizeof(*g_comm));
            NCM_CLIENT_FREE(g_comm);
            g_comm = NULL;
        }
        else
        {
            g_comm->ref_cnt--;
            l_st = NCM_STATUS_OK;
        }
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}
