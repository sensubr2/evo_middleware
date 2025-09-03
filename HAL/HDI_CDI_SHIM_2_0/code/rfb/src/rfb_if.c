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
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_if.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : function definitions for RFB Server interface
*                             are given here
******************************************************************************/


#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/fcntl.h>

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_common.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_config.h"
#include "rfb_debug.h"
#include "rfb_client.h"
#include "rfb_server.h"
#include "rfb_task.h"
 

SYSTEMUTIL_THR_Mutex_t g_rfb_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static int32_t  mutex_initialised = FALSE;


RFB_ServerInfo   g_rfb_server_data = {0};

/*
RFB_IF_ServerInit        
It initializes the server with the init parameters supplied. It also creates the vnc server task if its called for the first time.
*/
SYSTEM_STATUS RFB_IF_ServerInit(RFB_IF_InitParams *init_params_p)
{
    SYSTEM_STATUS rfb_status =  RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    RFB_ConfigurationParams rfb_config= { .rfbpoolname = {0},
                                          .rfb_server_name={0},
                                          .rfb_poolsize=0,
                                          .rfb_sempoolsize=0,
                                          .rfb_server_prio=0,
                                          .rfb_server_stack_size =0,
                                          .auto_refresh_period =0,
                                          };

    static int32_t  mutex_acquired = FALSE;

    RFB_ENTRY_MSG("Params : %p\n",init_params_p);
    
    if ((FALSE == mutex_initialised) && 
       ( (sys_status = SYSTEMUTIL_THR_MutexInit(&g_rfb_mutex,NULL,NULL)) != SYSTEMUTIL_STATUS_OK))
    {
        RFB_FATAL_MSG("Unable to initialise the vnc mutex, ErrorCode : %#x\n",sys_status);
        return RFB_IF_RESOURCE_ERROR;
    }
    mutex_initialised = TRUE;
    do
    {
        if ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            mutex_acquired = FALSE;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        mutex_acquired = TRUE;
        
        if (g_rfb_server_data.server_state > RFB_IF_SERVER_STATUS_UNDEF && 
            g_rfb_server_data.server_state < RFB_IF_SERVER_TERMINATED)
        {
            RFB_DBG_HIGH_MSG("Server already initialised , server state : %d\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_STATUS_OK;
            break;
        }
        
        if (init_params_p == NULL)
        {
            RFB_ERROR_MSG("NULL PARAMS passed\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        
        RFB_DBG_LOW_MSG("Conn.Timeout : %u  Auth:%u \n",
                        init_params_p->connection_timeout,
                        init_params_p->auth);
        RFB_DBG_LOW_MSG("screen_buffer : %p, Rect (%u,%u),(%u,%u) , Pitch : %u\n",
                        init_params_p->screen.screen_buffer,init_params_p->screen.screen_rect.start_x,
                        init_params_p->screen.screen_rect.start_y,init_params_p->screen.screen_rect.height,
                        init_params_p->screen.screen_rect.width,init_params_p->screen.pitch);

        /* Validate the init parameters */
        if ( (init_params_p->auth < RFB_IF_AUTHENTICATION_NONE) ||
            (init_params_p->auth > RFB_IF_AUTHENTICATION_ENABLED ))
        {
            RFB_ERROR_MSG("Invalid parameter passed\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        
        /* Initialise g_rfb_server_data */
        g_rfb_server_data.screen             = init_params_p->screen;              /* frame buffer parameters */

        if (init_params_p->connection_timeout != -1U)
        {
            g_rfb_server_data.connection_timeout = init_params_p->connection_timeout / RFB_CLOCK_NUM_OF_MILLISEC_IN_SEC;  /* Timeout for a connection in ms - converting to seconds */
        }
        else
        {
            g_rfb_server_data.connection_timeout = -1U;
        }
        g_rfb_server_data.rfb_auth           = init_params_p->auth;         /* Authentication configuration */
        
        RFB_DBG_HIGH_MSG("Server State : %u\n",g_rfb_server_data.server_state);
        
        /* If the server is initialised for the first time, do these operations */
        if (RFB_IF_SERVER_STATUS_UNDEF == g_rfb_server_data.server_state )
        {
            /* Identify the endianess of this system */
            rfb_identify_endian();

            if (rfb_read_configuration_file(&rfb_config) != RFB_IF_STATUS_OK)
            {
                RFB_FATAL_MSG ("rfb_read_configuration_file failed \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;
            }
            RFB_DBG_HIGH_MSG("rfb_read_configuration_file succeded\n");

            strcpy(g_rfb_server_data.server_name,rfb_config.rfb_server_name);

            strcpy(g_rfb_server_data.fifo_name,rfb_config.rfb_fifo_name);

            g_rfb_server_data.max_nb_session     = rfb_config.rfb_max_clients;         /* max number of sessions allowed */
            g_rfb_server_data.port_no            = rfb_config.rfb_session_port_nb;   /* port number, on which server shall wait on */

            
        
            if (rfb_memman_setup(&rfb_config,&g_rfb_server_data.rfb_mem_pool) != RFB_IF_STATUS_OK)
            {
                RFB_FATAL_MSG ("rfb_memman_setup failed \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;
            }
            RFB_DBG_HIGH_MSG("rfb_memman_setup succeded\n");

            if(rfb_create_fifo("/fifo/vnctask", &g_rfb_server_data.rfb_fifo_rd,&g_rfb_server_data.rfb_fifo_wr) == -1)
            {
                RFB_FATAL_MSG ("rfb_create_fifo failed \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;                    
            }
            RFB_DBG_HIGH_MSG("rfb_create_fifo succeded\n");

            if (rfb_itc_setup(&g_rfb_server_data.rfb_queue) != RFB_IF_STATUS_OK)
            {
                RFB_FATAL_MSG ("rfb_itc_setup failed \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;                    
            }
            RFB_DBG_HIGH_MSG("rfb_itc_setup succeded\n");
            
            if (rfb_semaphore_setup(g_rfb_server_data.rfb_mem_pool,
                                    &g_rfb_server_data.server_sem,
                                    &g_rfb_server_data.sem_pool,
                                    rfb_config.rfb_sempoolsize) != RFB_IF_STATUS_OK)
            {
                RFB_FATAL_MSG ("rfb_semaphore_setup failed \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;  
            }
            RFB_DBG_HIGH_MSG("rfb_semaphore_setup succeded\n");
            g_rfb_server_data.nb_semaphores= rfb_config.rfb_sempoolsize;
            
        }
        else if ( RFB_IF_SERVER_TERMINATED  == g_rfb_server_data.server_state )
        {
            /*Currently the Server is in terminated state so ski with the api init and sem inits*/    
            RFB_DBG_HIGH_MSG("Currently the Server is in terminated state so ski with the api init and sem inits\n");
        }


        g_rfb_server_data.server_protocol.major_nb = RFB_SERVER_PROTOCOL_MAJOR_NB;
        g_rfb_server_data.server_protocol.minor_nb = RFB_SERVER_PROTOCOL_MINOR_NB;
        
        g_rfb_server_data.encoding_supported = RFB_SERVER_SUPPORTED_ENCODING; /* Hardcoded by vnc lib based on its capability */
        g_rfb_server_data.event_handling = RFB_PASSTHRU_KEY_EVENTS;     /* Will be fixed to passthru for processing CDI keys */

        g_rfb_server_data.last_update_time = rfb_get_time_in_ticks();         /* last handled FB update request time in units of ticks */
        
        g_rfb_server_data.auto_refresh_period = rfb_config.auto_refresh_period;

        /* +2 pollfd's for internal fifo and server socket */
        g_rfb_server_data.pollfds = MEMMAN_API_AllocStaticP(g_rfb_server_data.rfb_mem_pool,
                                                                (sizeof (struct pollfd) * (g_rfb_server_data.max_nb_session + 2)));

        if ( NULL == g_rfb_server_data.pollfds )
        {
            RFB_FATAL_MSG("Mem allocation failed for g_rfb_server_data.pollfds, size = %d bytes\n",(sizeof (struct pollfd) * (g_rfb_server_data.max_nb_session + 2)));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_HIGH_MSG("MEMMAN_API_AllocStaticP succeded for pollfds\n");
        
        g_rfb_server_data.allocated_session_list = MEMMAN_API_AllocStaticP(g_rfb_server_data.rfb_mem_pool,
                                                                     (sizeof (RFB_SessionList) * g_rfb_server_data.max_nb_session));

        if (NULL == g_rfb_server_data.allocated_session_list)
        {
            RFB_FATAL_MSG("Mem allocation failed for g_rfb_server_data.allocated_session_list , Size : %u bytes\n",(sizeof (RFB_SessionList) * g_rfb_server_data.max_nb_session));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_HIGH_MSG("MEMMAN_API_AllocStaticP succeded for pollfds\n");
        
        /* set up the session list */
        rfb_setup_session();
    
        if (g_rfb_server_data.server_state == RFB_IF_SERVER_STATUS_UNDEF)
        {

            if (rfb_create_task(g_rfb_server_data.rfb_mem_pool,&rfb_config,rfb_server_task) != RFB_IF_STATUS_OK)
            {
                RFB_FATAL_MSG("rfb_create_task failed .. \n");
                rfb_status = RFB_IF_RESOURCE_ERROR;
                break;
            }
            
            RFB_DBG_HIGH_MSG("rfb_create_task Succeded\n");
        }

        if ((sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,RFB_EVENT_SERVER_INIT,NULL,0)) != SYSTEMITC_OK)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }

        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
        RFB_DBG_LOW_MSG("Notified RFB task and Completing initialisation\n");
        
        g_rfb_server_data.server_state = RFB_IF_SERVER_INITIALIZED;
        
    }while (0);
    /* Free up all the dynamic memory */
    /* TBD -- Free Up the semaphores, mem pool , ITC */
    if (rfb_status != RFB_IF_STATUS_OK)
    {
        if (g_rfb_server_data.pollfds)
        {
            sys_status = MEMMAN_API_FreeStaticP (g_rfb_server_data.rfb_mem_pool, g_rfb_server_data.pollfds);

            if ( MEMMAN_API_STATUS_OK !=  sys_status )
            {
                RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_rfb_server_data.pollfds, ErrorCode : %#x\n",sys_status);
            }
            g_rfb_server_data.pollfds = NULL;
        }
        if (g_rfb_server_data.allocated_session_list)
        {
            sys_status = MEMMAN_API_FreeStaticP (g_rfb_server_data.rfb_mem_pool, g_rfb_server_data.allocated_session_list);

            if ( MEMMAN_API_STATUS_OK !=  sys_status )
            {
                RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_rfb_server_data.allocated_session_list, ErrorCode : %#x\n",sys_status);
            }

            g_rfb_server_data.allocated_session_list = NULL;
        }
    }
    if ((mutex_acquired == TRUE) && 
        ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
    {
        RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode ; %#x\n",sys_status);
    }
    else if (mutex_acquired == TRUE)
    {
        RFB_DBG_LOW_MSG("Released the Lock\n");
    }
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));

    return rfb_status;
}

/*
RFB_IF_ServerStart
It informs the RFB server task to create a socket and listen on it for client interaction. The RFB server shall be initialized before using this API
*/
SYSTEM_STATUS RFB_IF_ServerStart(void)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    RFB_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) || 
            ((sys_status =SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, Error Code : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((RFB_IF_SERVER_INITIALIZED != g_rfb_server_data.server_state)
            &&(RFB_IF_SERVER_STOPPED != g_rfb_server_data.server_state))
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to start\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,RFB_EVENT_SERVER_START,NULL,0)) != SYSTEMITC_OK)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }

        /* Wakeup the RFB Task */
        RFB_DBG_LOW_MSG("Notified RFB task and Completing server start\n");
        RFB_Wakeuptask();  
        
    }while(0);    
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    return rfb_status;
    
}


/*
RFB_IF_ServerStop
It informs the RFB server to post the pending key events, clear all the outstanding  frame buffer update requests from clients and close the sockets SYSTEM_STATUS RFB_IF_ServerStop(void); 
*/
SYSTEM_STATUS RFB_IF_ServerStop(void)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    RFB_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        if ((RFB_IF_SERVER_RUNNING != g_rfb_server_data.server_state) && 
            (RFB_IF_SERVER_CONNECTED != g_rfb_server_data.server_state))
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to stop\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,RFB_EVENT_SERVER_STOP,NULL,0)) != SYSTEMITC_OK)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
            /* Wakeup the RFB Task */
        RFB_Wakeuptask();       
        
        RFB_DBG_LOW_MSG("Notified RFB task and Completing server stop\n");
    }while(0);
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    return rfb_status;
    
}

/*
RFB_IF_GetServerStatus
It provides the current status of the RFB server. This API shall block till the RFB server handles all the pending requests.
*/
SYSTEM_STATUS RFB_IF_GetServerStatus(RFB_IF_SERVER_STATUS *server_status)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    RFB_EventData *event = NULL;
    
    RFB_ENTRY_MSG("server_status : %p\n",server_status);
    do
    {

        if (server_status == NULL)
        {
            RFB_ERROR_MSG("Bad params\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            *server_status = RFB_IF_SERVER_STATUS_UNDEF;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_STATUS_UNDEF == g_rfb_server_data.server_state)
        {
            *server_status = RFB_IF_SERVER_STATUS_UNDEF;
            RFB_DBG_HIGH_MSG("RFB server is in RFB_IF_SERVER_STATUS_UNDEF state\n");
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (*server_status == RFB_IF_SERVER_STATUS_UNDEF)
        {
            break;
        }

        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        /* get the pool sem */
        event->event_sem = rfb_get_pool_sem();
        if (event->event_sem == NULL)
        {
            RFB_ERROR_MSG("Unable to get the free semaphore \n");
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        event->event_data = (void *)server_status;
        event->no_events = 1; /* only one entry is possible */
        
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                                    RFB_EVENT_GET_SERVER_STATUS,
                                                    &event,
                                                    sizeof (RFB_EventData *))) != SYSTEMITC_OK)
        {            
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();

        /* Wait on the semaphore - which will be released by the server */
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_wait failed\n");
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }

       
        /* the server status shall be updated by the vnc server task */
        RFB_DBG_HIGH_MSG("server_status : %#x\n",*server_status);
    }while (0);



    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            rfb_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }

    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}

/*
RFB_IF_GetSessionStatus
It retrieves the current status and details of the RFB clients if any. The memory for session_id shall be allocated by caller and the size of which shall be max_session given during initialisation
*/
SYSTEM_STATUS RFB_IF_GetSessionInfo(uint16_t *nb_session,RFB_IF_SessionID *session_id)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    RFB_EventData *event = NULL;
    
    RFB_ENTRY_MSG("nb_session : %p session_id : %p\n",nb_session,session_id);
    do
    {
        if (session_id == NULL || nb_session == NULL)
        {
            RFB_ERROR_MSG("Bad params\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_BAD_STATE;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_STATUS_UNDEF == g_rfb_server_data.server_state)
        {
            rfb_status = RFB_IF_BAD_STATE;
            RFB_DBG_HIGH_MSG("RFB server is in RFB_IF_SERVER_STATUS_UNDEF state\n");
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }
       
        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data.rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event , size: %u bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wait on the semaphore - which will be released by the server */
        event->event_sem = rfb_get_pool_sem();
        if (event->event_sem == NULL)
        {
            RFB_ERROR_MSG("Unable to get the free semaphore \n");
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Got pool sem %p\n",event->event_sem);
        event->event_data = session_id;
        event->no_events = (uint32_t )*nb_session; /* only one entry is possible */
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                            RFB_EVENT_GET_SESSION_STATUS,
                            &event,
                            sizeof (RFB_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
        
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, Errorcode :  %#x. \
                            So releasing pool sem %p\n",sys_status,event->event_sem);
            
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_wait failed\n");
            rfb_status =  RFB_IF_STATUS_NOT_OK;
        }
        *nb_session = (uint16_t)event->no_events;

        RFB_DBG_LOW_MSG("releasing pool sem %p\n",event->event_sem);
    }while(0);

    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            rfb_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event , ErrorCode : %#x\n",sys_status);
        }
    }

    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    return rfb_status;
}

/*
RFB_IF_RegisterCallback 
It registers the interested callbacks with the server. The valid_callback_flags shall have the or-ed values of RFB_IF_CALLBACK_**  
*/
SYSTEM_STATUS RFB_IF_RegisterCallback(uint32_t valid_callback_flags, RFB_IF_Callback *callback)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = RFB_IF_STATUS_OK;
    
    RFB_ENTRY_MSG("CallBack Flags : %#x  callback : %p\n",valid_callback_flags,callback);
    do
    {
        if ((NULL == callback) || (0 == valid_callback_flags))
        {
            RFB_ERROR_MSG("Bad parameter\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((RFB_IF_SERVER_STATUS_UNDEF >= g_rfb_server_data.server_state) || 
            (RFB_IF_SERVER_TERMINATED <= g_rfb_server_data.server_state))
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to register callbacks\n",
                            g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex))!= SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }

        
        if (sem_wait(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_wait failed for server sem\n");
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        if (RFB_IF_CALLBACK_KEY_EVENTS & valid_callback_flags )
        {
            g_rfb_server_data.key_notify_fn = callback->key_notify_fn;
        }
        if (RFB_IF_CALLBACK_SESSION_START & valid_callback_flags )
        {
            g_rfb_server_data.session_start_fn = callback->session_start_fn;
        }
        if (RFB_IF_CALLBACK_SESSION_STOP & valid_callback_flags )
        {
            g_rfb_server_data.session_stop_fn = callback->session_stop_fn;
        }
        if (RFB_IF_CALLBACK_REQUEST_FB_UPDATE & valid_callback_flags )
        {
            g_rfb_server_data.fb_update_fn = callback->fb_update_fn;
        }
        
        if (sem_post(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_post failed for server sem\n");
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
    }while (0);
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;

}

/*
RFB_IF_NotifyFBUpdateComplete
The completion of frame buffer update request by vnc server using registered callback (RFB_FBUpdateRequestCallback  )  be signaled using this API. The fb_update_request_id shall be the same given during callback. The fb_update_status flag shall be 0 for success and non-zero for failure of FB updation.
*/
SYSTEM_STATUS RFB_IF_NotifyFBUpdateComplete(uint32_t fb_update_request_id, uint32_t fb_update_status)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = RFB_IF_STATUS_OK;
    
    RFB_EventData *event = NULL;
    
    RFB_ENTRY_MSG("fb_update_request_id : %u  fb_update_status : %u\n",
                    fb_update_request_id,fb_update_status);
    
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_CONNECTED != g_rfb_server_data.server_state)
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to process RFB_IF_NotifyFBUpdateComplete\n",
                            g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }

        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while Allocating event, size: %u bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_rfb_server_data.rfb_mem_pool,  
                                                      sizeof(RFB_FBUpdateStatus));
        if (event->event_data == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event_data, size: %u bytes\n", sizeof(RFB_FBUpdateStatus));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        (*(RFB_FBUpdateStatus *)event->event_data).fb_update_request_id = fb_update_request_id;
        (*(RFB_FBUpdateStatus *)event->event_data).fb_update_status = fb_update_status;
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                                    RFB_EVENT_FB_UPDATE_COMPLETE,
                                                    &event,
                                                    sizeof (RFB_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        RFB_DBG_HIGH_MSG("RFB_IF_NotifyFBUpdateComplete posted to vnc server task\n");
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
    }while (0);

    if ((rfb_status != RFB_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                RFB_ERROR_MSG("MEMMAN_API_FreeStaticP while freeing event_data failed, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event , ErrorCode : %#x\n",sys_status);
        }
    }
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}

/*
RFB_IF_UpdateScreenInfo
Any updates in the frame buffer and its parameters shall be updated using this API.  This API shall inform the RFB client to update the frame buffer parameters. The caller shall free up the memory allocated for the previous frame buffer.
*/
SYSTEM_STATUS RFB_IF_UpdateScreenInfo(RFB_IF_ScreenInfo *screen_info)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = RFB_IF_STATUS_OK;
    
    RFB_EventData *event = NULL;
    
    RFB_ENTRY_MSG("screen_info : %p\n",screen_info);
    
    do
    {
        if (NULL == screen_info)
        {
            RFB_ERROR_MSG("screen_info is NULL\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_STATUS_UNDEF >= g_rfb_server_data.server_state || 
            RFB_IF_SERVER_TERMINATED <= g_rfb_server_data.server_state)
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to Process RFB_IF_UpdateScreenInfo\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }

        RFB_DBG_LOW_MSG("screen_buffer : %p, Rect (%u,%u),(%u,%u) , Pitch : %u, Port: %u\n",
                screen_info->screen_buffer,screen_info->screen_rect.start_x,
                screen_info->screen_rect.start_y,screen_info->screen_rect.height,
                screen_info->screen_rect.width,screen_info->pitch, screen_info->port_nb);

        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event, size: %u bytes\n", sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  
                                                       sizeof(RFB_IF_ScreenInfo));
        if (event->event_data == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event_data, size: %u bytes\n", sizeof(RFB_IF_ScreenInfo));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        memcpy(event->event_data, screen_info, sizeof (RFB_IF_ScreenInfo ));
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                                    RFB_EVENT_SCREEN_INFO_UPDATE,
                                                    &event,
                                                    sizeof (RFB_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        RFB_DBG_HIGH_MSG("RFB_IF_UpdateScreenInfo posted to vnc server task\n");
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
    }while (0);

     if ((rfb_status != RFB_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }

        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}
/*
RFB_IF_SendBellMsg
This API sends the bell message to the specific client as given in session_id
*/
SYSTEM_STATUS RFB_IF_SendBellMsg(RFB_IF_SessionID *session_id)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    RFB_EventData *event = NULL;
    RFB_ENTRY_MSG("session id : %p\n",session_id);
    
    do
    {
        if (session_id == NULL)
        {
            RFB_ERROR_MSG("Bad parameter\n");
            rfb_status = RFB_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
           ( (sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_CONNECTED != g_rfb_server_data.server_state)
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to send Bell msg\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }

        
        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data.rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, Size : %u bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  
                                                                                 sizeof(RFB_IF_SessionID));
        if (event->event_data == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event_data, size : %u bytes\n", sizeof(RFB_IF_SessionID));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        memcpy(event->event_data, session_id, sizeof (RFB_IF_SessionID));
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                            RFB_EVENT_SEND_BELL_MSG,
                                            &event,
                                            sizeof (RFB_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        RFB_DBG_HIGH_MSG("RFB_IF_SendBellMsg posted to vnc server task\n");
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
    }while (0);


     if ((rfb_status != RFB_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed, while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}

/*
RFB_IF_SendServerCutMsg
It provides the text message copied by server application. The same shall be sent to all the clients
*/
SYSTEM_STATUS RFB_IF_SendServerCutMsg(char *server_cut_msg)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    RFB_EventData *event = NULL;
    uint32_t   msg_len = 0;
    
    RFB_ENTRY_MSG("server_cut_msg = %s\n",server_cut_msg);
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (RFB_IF_SERVER_CONNECTED != g_rfb_server_data.server_state)
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to send server cut text\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }

        
        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data.rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        msg_len =  strlen(server_cut_msg);
        event->event_data = MEMMAN_API_AllocStaticP  (g_rfb_server_data.rfb_mem_pool,  msg_len);
        if (event->event_data == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event_data, size : %u bytes\n",msg_len);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = msg_len; 
        
        memcpy(event->event_data, server_cut_msg, msg_len);
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                                    RFB_EVENT_SERVER_CUT_TEXT,
                                                    &event,
                                                    sizeof (RFB_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
    }while (0);


     if ((rfb_status != RFB_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode :%#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
     
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}

/*
RFB_IF_ServerTerm
It frees up all the resources used by the RFB server. The server shall be stopped before invoking this API
*/
SYSTEM_STATUS RFB_IF_ServerTerm(void)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    RFB_EventData *event = NULL;
    
    RFB_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) ||
            (sys_status = SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex) != SYSTEMUTIL_STATUS_OK))
        {
            RFB_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        RFB_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((RFB_IF_SERVER_STOPPED != g_rfb_server_data.server_state) &&
            (RFB_IF_SERVER_INITIALIZED != g_rfb_server_data.server_state))
        {
            RFB_ERROR_MSG("RFB server is in invalid state : %d to terminate it\n",g_rfb_server_data.server_state);
            rfb_status = RFB_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            RFB_FATAL_MSG("Unable to release the vnc mutex, ErrorCode :%#x\n",sys_status);
        }
        RFB_DBG_LOW_MSG("Released the Lock\n");
        
        if (rfb_status != RFB_IF_STATUS_OK)
        {
            break;
        }
        
        event = MEMMAN_API_AllocStaticP  ( g_rfb_server_data. rfb_mem_pool,  sizeof(RFB_EventData));
        if (event == NULL)
        {
            RFB_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u Bytes\n",sizeof(RFB_EventData));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wait on the semaphore - which will be released by the server */
        event->event_sem = rfb_get_pool_sem();
        if (event->event_sem == NULL)
        {
            RFB_ERROR_MSG("Unable to get the free semaphore \n");
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }
        
        event->event_data = NULL;
        event->no_events = 0; /* only one entry is possible */
        
        sys_status = SYSTEMITC_API_PostEvent(&g_rfb_server_data.rfb_queue,
                                                    RFB_EVENT_SERVER_TERMINATE,
                                                    &event,
                                                    sizeof (RFB_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
    
            RFB_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the RFB Task */
        RFB_Wakeuptask();
        
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_wait failed\n");
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
    }while (0);

    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            rfb_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            RFB_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event\n",sys_status);
        }
    }
    
    RFB_EXIT_MSG("Status : %s\n",rfb_get_error_string(rfb_status));
    
    return rfb_status;
}


char *rfb_get_fifo_name()
{
    return g_rfb_server_data.fifo_name;
}



