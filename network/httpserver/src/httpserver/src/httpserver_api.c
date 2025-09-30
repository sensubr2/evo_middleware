/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <httpserver_int.h>
#include <httpserver_api.h>
#include <httpserver_common.h>
#include <system_common.h>
#include <diag_log.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <httpserver_lighttpd.h>
#include <errno.h>


/* extern */
extern SYSTEMUTIL_DLIST_List_t g_HTTPSERVER_dlist_pbag;
extern SYSTEMUTIL_CTX_Context g_HTTPSERVER_context;
/**/

/* Static declarations */
static int32_t f_httpserver_init_counter = 0;
LINT_ERRORS_ONLY /* This is a systemutil error */
static SYSTEMUTIL_THR_Mutex_t f_httpserver_init_counter_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t f_httpserver_register_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
LINT_RESTORE
/**/


SYSTEM_STATUS HTTPSERVER_API_Init(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Init"));

    (void)l_status;
    (void)SYSTEMUTIL_THR_MutexLock(&f_httpserver_init_counter_mutex);

    if(0 > f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("f_httpserver_init_counter < 0 "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if (0 == f_httpserver_init_counter)
    {
        g_HTTPSERVER_context = NULL;
        g_HTTPSERVER_dlist_pbag = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        g_HTTPSERVER_dlist_authentication = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

        (void)memset(&g_httpserver_config,0,sizeof(HTTPSERVER_Config_t));

        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Traces())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Traces failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Read_Config())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Read_Config failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Memory())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Memory failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Time())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Time failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_ITC())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_ITC failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Context())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Context failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Dlist())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Dlist failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_MD5())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_MD5 failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        /*
         * Openssl (FUSION SSL) is currently compiled but not used as many issues remains.
         * #SSL_API_Init() does not work twice once it is really terminated. (a reboot is necessary => SSL issue).
         * #SSL methods for server are not compiled in current SSL REL. (=> SSL issue).
         * #When specifying the cipher list using SSL API, an error occurs due to the loading of the CA file (=> LIGHTTPD issue still not identified).
         *
         */
#if 0
#ifdef IP_SECURE_SOCKETS
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_SSL())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_SSL failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
#endif
#endif
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Lighttpd())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Lighttpd failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Initialise_Thread())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Initialise_Thread failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else
        {
            /* Misra */
            HTTPSERVER_DIAG_LOG_INFO(("To activate the opensource traces please add this in the diag.cfg file : TRACE_LEVEL_LIGHTTPD=\"AFEWIPR!<>\""));
            HTTPSERVER_DIAG_LOG_INFO(("Compilation must be done in DEBUG mode or at least in RELEASE_DBG mode"));
        }
    }
    else
    {
        /* nothing to do */
    }

    f_httpserver_init_counter++;
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_httpserver_init_counter_mutex);

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_Term(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Term"));

    (void)l_status;
    (void)SYSTEMUTIL_THR_MutexLock(&f_httpserver_init_counter_mutex);

    f_httpserver_init_counter--;

    if(0 > f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("f_httpserver_init_counter < 0 "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if (0 == f_httpserver_init_counter)
    {
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Thread())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Thread failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_MD5())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_MD5 failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Dlist())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Dlist failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Lighttpd())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Lighttpd failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
#if 0
#ifdef IP_SECURE_SOCKETS
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_SSL())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_SSL failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
#endif
#endif
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Context())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Context failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_ITC())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_ITC failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Time())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Time failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Memory())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Memory failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_Terminate_Traces())))
        {
            HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_Terminate_Traces failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }

        g_HTTPSERVER_context = NULL;
        g_HTTPSERVER_dlist_pbag = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        g_HTTPSERVER_dlist_authentication = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }
    else
    {
        /* Nothing to do */
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_httpserver_init_counter_mutex);
    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
    uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Register_Uri_CB"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p",pbag));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    /* Look if the max number of pbag has already been reached */
    else if(g_httpserver_config.pbag_registered_maxcount <= g_httpserver_srv->pbag_registered_count)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Too many pbag registered "));
        ret_status = HTTPSERVER_API_STATUS_TOO_MANY_CB;
    }
    else if(0 != HTTPSERVER_Check_Pbag_Rules(pbag_int))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("The pbag is not valid and cannot be registered"));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    /* Look for existing node with the same triplet (uri, IP addr, Port) */
    else
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_httpserver_register_mutex);

        lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_pbag,
                                      (const void *)pbag_int,
                                      (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) HTTPSERVER_SU_DLIST_PBAG_to_Register);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != lnode)
        {
            HTTPSERVER_DIAG_LOG_WARN(("Cannot register the pbag has a similar one already exists "));
            ret_status = HTTPSERVER_API_STATUS_ALREADY_EXIST;
            lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        }
        /* Create node */
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode,
                                                                             g_HTTPSERVER_context,
                                                                             (void *)pbag_int))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        /* Add the node to the list */
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Append(g_HTTPSERVER_dlist_pbag,
                                                                         lnode))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else
        {
            event = HTTPSERVER_ITC_EVENT_REGISTER;
            l_msg.ipaddr = pbag_int->ipaddr;
            l_msg.isSSL = pbag_int->isSSL;
            l_msg.port = pbag_int->port;
            l_msg.user = pbag_int->user;
            l_msg.passwd = pbag_int->passwd;
            l_msg.realm = pbag_int->realm;
            l_msg.sem = &pbag_int->register_sem;
            l_msg.return_status = &pbag_int->register_status;
            l_msg.lighttpd_conn = NULL;
            l_msg.header_name = NULL;
            l_msg.header_value = NULL;
            l_msg.isSocketUsed = false;
            l_msg.snd_buf_size = pbag_int ->snd_buf_size;

#ifdef ENABLE_LP64_SUPPORT
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uintptr_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#else
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uint32_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#endif
            {
                HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }

            /* This is blocking */
            if (0 != sem_wait(&pbag_int->register_sem))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("sem_wait error (errno : %d)",errno));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
            else
            {
                ret_status = pbag_int->register_status;
            }
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_httpserver_register_mutex);
    }

    /* cleanup */
    if(!SYSTEM_STATUS_IS_OK((ret_status)))
    {
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != lnode)
        {
            /* Remove node if it is in the list */
            (void)SYSTEMUTIL_DLIST_Remove(g_HTTPSERVER_dlist_pbag,
                                          lnode);

            /* Destroy the node */
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
        }
    }
    else
    {
        g_httpserver_srv->pbag_registered_count++;
        pbag_int->isRegistered = true;
    }

#ifdef HTTPSERVER_DEBUG
    if(0 < f_httpserver_init_counter)
    {
    (void)SYSTEMUTIL_DLIST_Process(g_HTTPSERVER_dlist_pbag,
                                   g_HTTPSERVER_context,
                                   SU_DLIST_Dump_PbagListContent);
    }
#endif

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
	size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
	uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Unregister_Uri_CB"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p",pbag));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    /* Look for the node */
    else
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_httpserver_register_mutex);

#ifdef HTTPSERVER_DEBUG
        (void)SYSTEMUTIL_DLIST_Process(g_HTTPSERVER_dlist_pbag,
                                       g_HTTPSERVER_context,
                                       SU_DLIST_Dump_PbagListContent);
#endif

        lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_pbag,
                                      (const void *)pbag_int,
                                      (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) HTTPSERVER_SU_DLIST_PBAG_Hdl);
        if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode)
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Cannot find the pbag "));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
        /* The pbag has been found, remove it from list */
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Remove(g_HTTPSERVER_dlist_pbag,
                                                                         lnode))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        /* Now destroy the node */
        else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
        else
        {
            pbag_int->isRegistered = false;
            g_httpserver_srv->pbag_registered_count--;

            /* Look in the pbag list if there is another pbag using the matching listening socket */
            if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != (lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_pbag,
                                                                                     (const void *)pbag_int,
                                                                                     (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) HTTPSERVER_FindMatchingHost)))
            {
                l_msg.isSocketUsed = true;
            }
            else
            {
                l_msg.isSocketUsed = false;
            }

            event = HTTPSERVER_ITC_EVENT_UNREGISTER;
            l_msg.ipaddr = pbag_int->ipaddr;
            l_msg.port = pbag_int->port;
            l_msg.user = pbag_int->user;
            l_msg.passwd = pbag_int->passwd;
            l_msg.realm = pbag_int->realm;
            l_msg.sem = &pbag_int->unregister_sem;
            l_msg.return_status = &pbag_int->unregister_status;

            l_msg.isSSL = false;  /* Does not matter */
            l_msg.lighttpd_conn = NULL;
            l_msg.header_name = NULL;
            l_msg.header_value = NULL;

#ifdef ENABLE_LP64_SUPPORT
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uintptr_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#else
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uint32_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#endif			
            {
                HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }

            /* This is blocking */
            if (0 != sem_wait(&pbag_int->unregister_sem))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("sem_wait error (errno : %d)",errno));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
            else
            {
                ret_status = pbag_int->unregister_status;
            }
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_httpserver_register_mutex);
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*
 * This API is called in the httpserver main thread context
 * during the call to the API Client CB, event REQUEST_RECEIVED.
 */
SYSTEM_STATUS HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn,
                                        int * socketfd)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t * connection_int = (HTTPSERVER_Connection_t *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Get_Socket"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, socketfd : %p",conn,socketfd));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == socketfd))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(true == connection_int->isSuspended)
    {
        HTTPSERVER_DIAG_LOG_WARN(("Illegal action : socket is managed by API client. "));
        // Not necessary as client is already using the socket
        //ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        lighttpd_conn = (connection *)connection_int->lighttpd_conn;

        *socketfd = lighttpd_conn->fd;

/* Unnecessary as state is set to wait for client */
#if 0
        /* Set the next state */
        lighttpd_conn->state = CON_STATE_RESPONSE_END;

        /* Make sure keep-alive is turned off (so later the state will pass to close state) */
        lighttpd_conn->keep_alive = false;
#endif
        /* Set the suspended connection flag */
        connection_int->isSuspended = true;

        /* Now the connection is suspended and httpserver does not do any actions on the fd */
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t * connection_int = (HTTPSERVER_Connection_t *)conn;
    connection * lighttpd_conn = NULL;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
    uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Close_Socket"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p",conn));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(false == connection_int->isSuspended)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Illegal action : socket is NOT managed by API client. "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        lighttpd_conn = (connection *)connection_int->lighttpd_conn;

        /* Set KeepAlive as false to force the connection to be closed */
        lighttpd_conn->keep_alive = false;

        /* Set the next state */
        lighttpd_conn->state = CON_STATE_RESPONSE_END;

        /* freeing complete post payload pointer */
        if (lighttpd_conn->complete_payload_buff)
        {
            if(!SYSTEM_STATUS_IS_OK(l_status = HTTPSERVER_CTX_free(
                lighttpd_conn->complete_payload_buff)))
            {
                HTTPSERVER_DIAG_LOG_WARN(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
            lighttpd_conn->complete_payload_buff = NULL;
        }

        /* Send itc message here for triggering the poll*/
        event = HTTPSERVER_ITC_EVENT_CLOSE_SOCKET;
        l_msg.lighttpd_conn = lighttpd_conn;

        /* reset the suspended connection flag - socket is available for further usage now*/
        connection_int->isSuspended = false;

        /* Dont care about the following values */
        l_msg.ipaddr = "";
        l_msg.isSSL = false;
        l_msg.port = 65535U;
        l_msg.user = NULL;
        l_msg.passwd = NULL;
        l_msg.realm = NULL;
        l_msg.sem = NULL;
        l_msg.header_name = NULL;
        l_msg.header_value = NULL;
        l_msg.isSocketUsed = false;
        l_msg.return_status = NULL;

#ifdef ENABLE_LP64_SUPPORT
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uintptr_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#else
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uint32_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#endif
		
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS HTTPSERVER_API_Return_Socket(HTTPSERVER_API_Connection_t conn)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t * connection_int = (HTTPSERVER_Connection_t *)conn;
    connection * lighttpd_conn = NULL;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
    uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif	
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Return_Socket"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p",conn));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(false == connection_int->isSuspended)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Illegal action : socket is NOT managed by API client. "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        lighttpd_conn = (connection *)connection_int->lighttpd_conn;

        /* Set the next state */
        lighttpd_conn->state = CON_STATE_RESPONSE_END;

        /* Send itc message here for triggering the poll*/
        event = HTTPSERVER_ITC_EVENT_CLOSE_SOCKET;
        l_msg.lighttpd_conn = lighttpd_conn;

        /* reset the suspended connection flag - socket is available for further usage now*/
        connection_int->isSuspended = false;

        /* Dont care about the following values */
        l_msg.ipaddr = "";
        l_msg.isSSL = false;
        l_msg.port = 65535U;
        l_msg.user = NULL;
        l_msg.passwd = NULL;
        l_msg.realm = NULL;
        l_msg.sem = NULL;
        l_msg.header_name = NULL;
        l_msg.header_value = NULL;
        if(lighttpd_conn->keep_alive == true)
            l_msg.isSocketUsed = true;
        else
            l_msg.isSocketUsed = false;
        l_msg.return_status = NULL;

#ifdef ENABLE_LP64_SUPPORT
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uintptr_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#else
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uint32_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#endif
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_Add_Custom_Header(HTTPSERVER_API_Connection_t conn,
                                               char * header_name,
                                               char * header_value)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT	
    size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
    uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Add_Custom_Header"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, header_name : %p, header_value : %p",conn,header_name,header_value));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == header_name) ||
            (NULL == header_value))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(header_name,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(header_value,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(true == httpserver_con_int->isSuspended)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Illegal action : socket is managed by API client. "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;

        /* This custom header and value should remain valid until the client receives the cb status :
         * HTTPSERVER_API_CB_STATUS_RESPONSE_SENT
         *  or HTTPSERVER_API_CB_STATUS_ERROR
         */

        /* Send itc message here for triggering the poll*/
        event = HTTPSERVER_ITC_EVENT_ADD_CUSTOM_HDR;
        l_msg.lighttpd_conn = lighttpd_conn;
        l_msg.header_name = header_name;
        l_msg.header_value = header_value;

        /* Dont care about the following values */
        l_msg.ipaddr = "";
        l_msg.isSSL = false;
        l_msg.port = 65535U;
        l_msg.sem = NULL;
        l_msg.user = NULL;
        l_msg.passwd = NULL;
        l_msg.realm = NULL;
        l_msg.isSocketUsed = false;
        l_msg.return_status = NULL;

#ifdef ENABLE_LP64_SUPPORT
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uintptr_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#else
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                    (uint32_t)event,
                                                                    (const void *)&l_msg,
                                                                    l_size))))
#endif
        {
            HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*
 * Support body NULL or empty ("").
 * If http_status code is not set by API client, 501 Not Implemented will be applied.
 */
SYSTEM_STATUS HTTPSERVER_API_SendBody(HTTPSERVER_API_Connection_t conn,
                                      uint8_t * body,
                                      size_t body_len,
                                      uint32_t http_status)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;
    HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
    HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
    size_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
    uint32_t l_size = sizeof(HTTPSERVER_ITC_msg_t);
#endif
    bool isValidCode = false;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_SendBody"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, body : %p, body_len : %u, http_status : %u",conn,body,body_len,http_status));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(true == httpserver_con_int->isSuspended)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Action not valid : socket is now managed by API client "));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;


        (void)HTTPSERVER_Check_StatusCode((int32_t)http_status,
                                          &isValidCode);
        if( lighttpd_conn != NULL)
        {
            if(true == isValidCode)
            {
                lighttpd_conn->http_status = (int)http_status;
            }
            else
            {
                lighttpd_conn->http_status = 501;
            }

            /* This buffer should remain valid until the client receives the cb status :
             * HTTPSERVER_API_CB_STATUS_RESPONSE_SENT
             *  or HTTPSERVER_API_CB_STATUS_ERROR
            */
            httpserver_con_int->write_buffer = (char *)body;
            httpserver_con_int->write_buffer_len = body_len;

            /* Send itc message here for triggering the poll*/
            event = HTTPSERVER_ITC_EVENT_SEND_BODY;
            l_msg.lighttpd_conn = lighttpd_conn;

            /* Dont care about the following values */
            l_msg.ipaddr = "";
            l_msg.isSSL = false;
            l_msg.port = 65535U;
            l_msg.sem = NULL;
            l_msg.header_name = NULL;
            l_msg.header_value = NULL;
            l_msg.user = NULL;
            l_msg.passwd = NULL;
            l_msg.realm = NULL;
            l_msg.isSocketUsed = false;
            l_msg.return_status = NULL;

#ifdef ENABLE_LP64_SUPPORT
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uintptr_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#else
            if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&g_httpserver_itc_event_qhandle,
                                                                        (uint32_t)event,
                                                                        (const void *)&l_msg,
                                                                        l_size))))
#endif
            {
                HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_PostEvent failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }
        else
        {
            HTTPSERVER_DIAG_LOG_ERROR((" lighttpd_conn == NULL "));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_Create"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p",pbag));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(NULL == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        pbag_int = HTTPSERVER_CTX_malloc(sizeof(HTTPSERVER_PBag_t));
        if(NULL == pbag_int)
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed "));
            ret_status = HTTPSERVER_API_STATUS_NOT_ENOUGH_MEMORY;
        }
        else
        {
            (void)memset(pbag_int,0,sizeof(HTTPSERVER_PBag_t));

            /* Init values */
            pbag_int->ipaddr = NULL;
            pbag_int->isSSL = false;
            pbag_int->port = 0U;
            pbag_int->realm = NULL;
            pbag_int->uri = NULL;
            pbag_int->uri_cb = NULL;
            pbag_int->user_data = NULL;
            pbag_int->user = NULL;
            pbag_int->passwd = NULL;
            pbag_int->alias = NULL;
            pbag_int->path_to_alias = NULL;

            pbag_int->isRegistered = false;
            pbag_int->magic = HTTPSERVER_MAGIC_IS_VALID;
            (void)sem_init(&pbag_int->register_sem,0,0U);
            (void)sem_init(&pbag_int->unregister_sem,0,0U);
            pbag_int->register_status = HTTPSERVER_API_STATUS_FAILURE;
            pbag_int->unregister_status = HTTPSERVER_API_STATUS_FAILURE;
            pbag_int->snd_buf_size  = 0U;

            *pbag = (HTTPSERVER_API_PBag_t)pbag_int;
        }
    }

    /* cleanup */
    if(!SYSTEM_STATUS_IS_OK(ret_status))
    {
        if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE != pbag_int)
        {
            /* Free the parameter bag */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int))))
            {
                HTTPSERVER_DIAG_LOG_WARN(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_Destroy"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p",pbag));

    (void)l_status;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        pbag_int->magic = HTTPSERVER_MAGIC_IS_INVALID;

        if(NULL != pbag_int->ipaddr)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->ipaddr))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->realm)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->realm))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->uri)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->uri))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->user)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->user))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->passwd)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->passwd))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->alias)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->alias))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        if(NULL != pbag_int->path_to_alias)
        {
            /* Free the pbag param */
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int->path_to_alias))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
                ret_status = HTTPSERVER_API_STATUS_FAILURE;
            }
        }

        (void)sem_destroy(&pbag_int->register_sem);
        (void)sem_destroy(&pbag_int->unregister_sem);

        pbag_int->register_status = HTTPSERVER_API_STATUS_FAILURE;
        pbag_int->unregister_status = HTTPSERVER_API_STATUS_FAILURE;

        /* Free the parameter bag */
        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(pbag_int))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag,
                                                 HTTPSERVER_API_Uri_CB_t uri_callback)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_UriCb"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, uri_callback : %p",pbag,uri_callback));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == uri_callback))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        pbag_int->uri_cb = uri_callback;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBag_t pbag,
                                                      HTTPSERVER_API_UserData_t user_data)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, user_data : %p",pbag,user_data));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        pbag_int->user_data = user_data;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag,
                                               char * uri)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Uri"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, uri : %p",pbag,uri));

    (void)uri;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == uri))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(uri,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(uri,".."))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(0 != strncmp(uri,"/",1U))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("uri : %s",uri));

        size = (uint32_t)strlen(uri) + 1U;
        if(NULL == (pbag_int->uri = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->uri,0,strlen(uri));
            (void)strncat(pbag_int->uri,uri,strlen(uri));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
                                                  char * ipaddr)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_IpAddr"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, ipaddr : %p",pbag,ipaddr));

    (void)ipaddr;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == ipaddr))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(ipaddr,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("ipaddr : %s",ipaddr));

        size = (uint32_t)strlen(ipaddr) + 1U;
        if(NULL == (pbag_int->ipaddr = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->ipaddr,0,strlen(ipaddr));
            (void)strncat(pbag_int->ipaddr,ipaddr,strlen(ipaddr));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
                                                uint16_t port)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Port"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, port : %u",pbag,port));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (0U == port))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("port : %u",port));

        pbag_int->port = port;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Ssl(HTTPSERVER_API_PBag_t pbag,
                                               bool isSSL)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Ssl"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, isSSL : %d",pbag,isSSL));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("isSSL : %d",isSSL));

        pbag_int->isSSL = isSSL;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_SndBufSize(HTTPSERVER_API_PBag_t pbag,
                                  uint32_t size)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_SndBufSize"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, sndBufSize : %u",pbag,size));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("SndBufSize : %u",size));

        pbag_int->snd_buf_size= size;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Realm(HTTPSERVER_API_PBag_t pbag,
                                                 char * realm)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Realm"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, realm : %p",pbag,realm));

    (void)realm;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == realm))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(realm,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("realm : %s",realm));

        size = (uint32_t)strlen(realm) + 1U;
        if(NULL == (pbag_int->realm = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->realm,0,strlen(realm));
            (void)strncat(pbag_int->realm,realm,strlen(realm));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_User(HTTPSERVER_API_PBag_t pbag,
                                                char * user)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_User"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, user : %p",pbag,user));

    (void)user;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == user))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(user,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("user : %s",user));

        size = (uint32_t)strlen(user) + 1U;
        if(NULL == (pbag_int->user = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->user,0,strlen(user));
            (void)strncat(pbag_int->user,user,strlen(user));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Passwd(HTTPSERVER_API_PBag_t pbag,
                                                  char * passwd)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Passwd"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, passwd : %p",pbag,passwd));

    (void)passwd;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == passwd))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(passwd,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("passwd : %s",passwd));

        size = (uint32_t)strlen(passwd) + 1U;
        if(NULL == (pbag_int->passwd = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->passwd,0,strlen(passwd));
            (void)strncat(pbag_int->passwd,passwd,strlen(passwd));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBag_t pbag,
                                                 char * alias)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Alias"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, alias : %p",pbag,alias));

    (void)alias;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == alias))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(alias,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(alias,".."))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(alias," "))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(alias,"*"))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("alias : %s",alias));

        size = (uint32_t)strlen(alias) + 1U;
        if(NULL == (pbag_int->alias = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->alias,0,strlen(alias));
            (void)strncat(pbag_int->alias,alias,strlen(alias));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBag_t pbag,
                                                         char * path_to_alias)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_PBag_t * pbag_int = (HTTPSERVER_PBag_t *)pbag;
    uint32_t size = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_PBAG_SetParam_Path_to_Alias"));
    HTTPSERVER_DIAG_LOG_PARAMS(("pbag : %p, path_to_alias : %p",pbag,path_to_alias));

    (void)path_to_alias;

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag) ||
            (NULL == path_to_alias))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(!strcmp(path_to_alias,""))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(path_to_alias,".."))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(path_to_alias," "))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != strstr(path_to_alias,"*"))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else if(HTTPSERVER_MAGIC_IS_VALID != pbag_int->magic)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("This pbag does not exist"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else if(true ==  pbag_int->isRegistered)
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Cannot change parameters while pbag is registered"));
        ret_status = HTTPSERVER_API_STATUS_FAILURE;
    }
    else
    {
        HTTPSERVER_DIAG_LOG_INFO(("path_to_alias : %s",path_to_alias));

        size = (uint32_t)strlen(path_to_alias) + 1U;
        if(NULL == (pbag_int->path_to_alias = HTTPSERVER_CTX_malloc(size)))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            (void)memset(pbag_int->path_to_alias,0,strlen(path_to_alias));
            (void)strncat(pbag_int->path_to_alias,path_to_alias,strlen(path_to_alias));
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetMethod(HTTPSERVER_API_Connection_t conn,
                                       char * method,
                                       size_t method_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetMethod"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, method : %p, method_len : %u",conn,method,method_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == method) ||
            (0U == method_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if( 0!= HTTPSERVER_getMatchingHttpMethod((int)lighttpd_conn->request.http_method,
                                                 method,
                                                 method_len))
        {

            HTTPSERVER_DIAG_LOG_ERROR(("Method not found "));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetHeaderById(HTTPSERVER_API_Connection_t conn,
                                           int idx,
                                           char ** header_name,
                                           size_t * header_name_len,
                                           char ** header_value,
                                           size_t * header_value_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetHeaderById"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, idx : %d, header_name : %p, header_name_len : %p, header_value : %p, header_value_len : %p",conn,idx,header_name,header_name_len,header_value,header_value_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (0 > idx) ||
            (NULL == header_name) ||
            (NULL == header_name_len) ||
            (NULL == header_value) ||
            (NULL == header_value_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 !=  HTTPSERVER_getHttpHeaderById(lighttpd_conn,
                                              idx,
                                              header_name,
                                              header_name_len,
                                              header_value,
                                              header_value_len))
        {
            /* Header not found.
             * MSCQ1852832: We will not emit any logging here. It is common for this API to be called
             * iteratively to process each header, until there are no more headers to process.
             * Hence, it is not necessarily an ERROR, nor is it interesting enough to be an INFO log.
             * We opt for silence.
             */

            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_Connection_t conn,
                                            char * header_name,
                                            char ** header_value,
                                            size_t * header_value_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetHeaderValue"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, header_name : %p, header_value : %p, header_value_len : %p",conn,header_name,header_value,header_value_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == header_name) ||
            (NULL == header_value) ||
            (NULL == header_value_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getHttpHeaderValue(lighttpd_conn,
                                              header_name,
                                              header_value,
                                              header_value_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Header not found "));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetPostPayload(HTTPSERVER_API_Connection_t conn,
                                            char ** payload,
                                            size_t * payload_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;
    size_t       payload_used_bytes = 0U;
    size_t       payload_chunks_count = 0U;

    /* NOTE: In lighttpd, most of the functions that involve received
     * data, append a trailing NULL and include this in the returned
     * byte count (See "payload_used_bytes" below).
     * In the case of HTTPSERVER_API_GetPostPayload(), the returned
     * bytecount (payload_len) does NOT include the trailing null,
     * but instead accurately reflects the Content-Length field in
     * the header.
     */

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetPostPayload"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, payload : %p, payload_len : %p",conn,payload,payload_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == payload) ||
            (NULL == payload_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        /*
        * US66313: enhancing/fixing the http server to support payload more than
        * 1200 bytes or 4k(or configurable).
        * problem: http server when it reads from socket, each read data will be
        * stored in one chunk of size 4k. so if we get bigger payload data will
        * be stored in muliple chunks. existing "HTTPSERVER_getPostPayload" is
        * not giving proper data as it read only last chunk. so to handle this
        * two apis are added to get number of chunks and to get complete payload
        * by doing malloc and free will be done while closing the socket.
        */
        if (0 != HTTPSERVER_getPostPayloadChunksCount(lighttpd_conn,
                                                    &payload_chunks_count))
        {
            HTTPSERVER_DIAG_LOG_WARN(("No chunks found"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
        else
        {
            if (payload_chunks_count > 1)
            {
                if (0 != HTTPSERVER_getCompletePostPayload(lighttpd_conn,
                                                    payload,
                                                    payload_len))
                {
                    HTTPSERVER_DIAG_LOG_WARN(("Not found"));
                    ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
                }
            }
            else
            {
                if (0 != HTTPSERVER_getPostPayload(lighttpd_conn,
                                              payload,
                                              &payload_used_bytes,
                                              payload_len
                                              ))
                {
                    HTTPSERVER_DIAG_LOG_WARN(("Not found"));
                    ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
                }
            }
        }
    }

    HTTPSERVER_DIAG_LOG_INFO(("payload_used_bytes=%d, payload_len=%d",
                                    payload_used_bytes, *payload_len));

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetQuery(HTTPSERVER_API_Connection_t conn,
                                      char ** query,
                                      size_t * query_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetQuery"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, query : %p, query_len : %p",conn,query,query_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == query) ||
            (NULL == query_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getQuery(lighttpd_conn,
                                    query,
                                    query_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Query field not found"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                                     char ** path,
                                     size_t * path_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetPath"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, path : %p, path_len : %p",conn,path,path_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == path) ||
            (NULL == path_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getPath(lighttpd_conn,
                                   path,
                                   path_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Path field not found"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetRawPath(HTTPSERVER_API_Connection_t conn,
                                        char ** path,
                                        size_t * path_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetRawPath"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, path : %p, path_len : %p",conn,path,path_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == path) ||
            (NULL == path_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getRawPath(lighttpd_conn,
                                      path,
                                      path_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Raw Path field not found"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                                           char * dst_ipaddr,
                                           size_t dst_ipaddr_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetDestIpAddr"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, dst_ipaddr : %p, dst_ipaddr_len : %u",conn,dst_ipaddr,dst_ipaddr_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == dst_ipaddr) ||
            (0U == dst_ipaddr_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getDstIpAddr(lighttpd_conn,
                                        dst_ipaddr,
                                        dst_ipaddr_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Destination Ip addr field not found"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS
HTTPSERVER_API_GetDocRoot(char **doc_root, size_t *doc_root_len)
{
   HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetDocRoot"));
   if(f_httpserver_init_counter > 0)
   {
      if(doc_root != NULL)
      {
         *doc_root = g_httpserver_config.server_docroot;
         *doc_root_len = strlen(g_httpserver_config.server_docroot);
         return HTTPSERVER_API_STATUS_OK;
      }
      else
      {
         HTTPSERVER_DIAG_LOG_ERROR(("ERROR: doc_root argument is NULL"));
         return HTTPSERVER_API_STATUS_INVALID_PARAMETER;
      }
   }
   else
   {
      HTTPSERVER_DIAG_LOG_ERROR(("ERROR: HTTPSERVER is not initialized yet. HTTPSERVER_API_GetDocRoot should be called after HTTPSERVER_API_Init"));
      return HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
   }
}


/*!
 * @brief
 *     Get the requested uri without the query.
 *
 * @param[in] conn : a pointer to the connection got from callback.
 * @param[out] uri : a pointer to the uri buffer allocated by client.
 *                          This will be filled as a null-terminated string containing the requested uri with the format. (scheme://(hostname)(path))
 * @param[in] uri_len : a pointer to the length of the uri buffer.
 *
 * @retval #HTTPSERVER_STATUS_OK if success,
 * @retval #HTTPSERVER_API_STATUS_INVALID_PARAMETER if one of the parameters was not valid,
 * @retval #HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED if the library was not initialised.
 * @retval #HTTPSERVER_API_STATUS_ITEM_NOT_FOUND if the destination address was not found.
 * @retval #HTTPSERVER_STATUS_FAILURE otherwise
 *
 * @par Description:
 *      Pass a buffer to get the requested uri, utf-8 encoded and null-terminated.
 *      This API can be called twice to get the size to allocate. The first call with uri field set to NULL.
 *      This API must be called in the API client context and before any call to #HTTPSERVER_API_SendBody().
 */
SYSTEM_STATUS HTTPSERVER_API_GetUri(HTTPSERVER_API_Connection_t conn,
                                    char * uri,
                                    size_t * uri_len)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t  * httpserver_con_int = (HTTPSERVER_Connection_t  *)conn;
    connection * lighttpd_conn = NULL;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_GetUri"));
    HTTPSERVER_DIAG_LOG_PARAMS(("conn : %p, uri : %p, uri_len : %p",conn,uri,uri_len));

    if(0 >= f_httpserver_init_counter)
    {
        HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER API not initialised "));
        ret_status = HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED;
    }
    else if((HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE == conn) ||
            (NULL == uri_len))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Invalid parameters "));
        ret_status = HTTPSERVER_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        lighttpd_conn = (connection *)httpserver_con_int->lighttpd_conn;
        if(0 != HTTPSERVER_getUri(lighttpd_conn,
                                  uri,
                                  uri_len))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Uri field cannot  be built"));
            ret_status = HTTPSERVER_API_STATUS_ITEM_NOT_FOUND;
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}
