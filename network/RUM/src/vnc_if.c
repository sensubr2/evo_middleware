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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_if.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: function definitions for VNC Server interface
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

#include "vnc_if.h"
#include "vnc_common.h"
#include "vnc_interface.h"
#include "vnc_fb.h"
#include "vnc_config.h"
#include "vnc_debug.h"
#include "vnc_client.h"
#include "vnc_server.h"
#include "vnc_task.h"
 

SYSTEMUTIL_THR_Mutex_t g_vnc_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static int32_t  mutex_initialised = FALSE;


VNC_ServerInfo   g_vnc_server_data = {0};

/*
VNC_IF_ServerInit        
It initializes the server with the init parameters supplied. It also creates the vnc server task if its called for the first time.
*/
SYSTEM_STATUS VNC_IF_ServerInit(VNC_IF_InitParams *init_params_p)
{
    SYSTEM_STATUS vnc_status =  VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    VNC_ConfigurationParams vnc_config= { .vncpoolname = {0},
                                          .vnc_server_name={0},
                                          .vnc_poolsize=0,
                                          .vnc_sempoolsize=0,
                                          .vnc_server_prio=0,
                                          .vnc_server_stack_size =0,
                                          .vnc_max_key_buffer =0,
                                          };

    static int32_t  mutex_acquired = FALSE;

    VNC_ENTRY_MSG("Params : %p\n",init_params_p);
    
    if ((FALSE == mutex_initialised) && 
       ( (sys_status = SYSTEMUTIL_THR_MutexInit(&g_vnc_mutex,NULL,NULL)) != SYSTEMUTIL_STATUS_OK))
    {
        VNC_FATAL_MSG("Unable to initialise the vnc mutex, ErrorCode : %#x\n",sys_status);
        return VNC_IF_RESOURCE_ERROR;
    }
    mutex_initialised = TRUE;
    do
    {
        if ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            mutex_acquired = FALSE;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        mutex_acquired = TRUE;
        
        if (g_vnc_server_data.server_state > VNC_IF_SERVER_STATUS_UNDEF && 
            g_vnc_server_data.server_state < VNC_IF_SERVER_TERMINATED)
        {
            VNC_DBG_HIGH_MSG("Server already initialised , server state : %d\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_STATUS_OK;
            break;
        }
        
        if (init_params_p == NULL)
        {
            VNC_ERROR_MSG("NULL PARAMS passed\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        
        VNC_DBG_LOW_MSG("Port : %u MaxSession : %u Conn.Timeout : %u  Auth:%u \n",
                        init_params_p->port_nb,init_params_p->max_session,init_params_p->connection_timeout,
                        init_params_p->auth);
        VNC_DBG_LOW_MSG("screen_buffer : %p, Rect (%u,%u),(%u,%u) , Pitch : %u\n",
                        init_params_p->screen.screen_buffer,init_params_p->screen.screen_rect.start_x,
                        init_params_p->screen.screen_rect.start_y,init_params_p->screen.screen_rect.height,
                        init_params_p->screen.screen_rect.width,init_params_p->screen.pitch);

        /* Validate the init parameters */
        if ((init_params_p->max_session  <= 0) || 
            (init_params_p->auth < VNC_IF_AUTHENTICATION_NONE) ||
            (init_params_p->auth > VNC_IF_AUTHENTICATION_ENABLED ) ||
            init_params_p->port_nb < 1024 )
        {
            VNC_ERROR_MSG("Invalid parameter passed\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        
        /* Initialise g_vnc_server_data */
        g_vnc_server_data.port_no            = init_params_p->port_nb;   /* port number, on which server shall wait on */
        g_vnc_server_data.screen             = init_params_p->screen;              /* frame buffer parameters */
        g_vnc_server_data.max_nb_session     = init_params_p->max_session;         /* max number of sessions allowed */
        if (init_params_p->connection_timeout != -1U)
        {
            g_vnc_server_data.connection_timeout = init_params_p->connection_timeout / VNC_CLOCK_NUM_OF_MILLISEC_IN_SEC;  /* Timeout for a connection in ms - converting to seconds */
        }
        else
        {
            g_vnc_server_data.connection_timeout = -1U;
        }
        g_vnc_server_data.vnc_auth           = init_params_p->auth;         /* Authentication configuration */
        
        VNC_DBG_HIGH_MSG("Server State : %u\n",g_vnc_server_data.server_state);
        
        /* If the server is initialised for the first time, do these operations */
        if (VNC_IF_SERVER_STATUS_UNDEF == g_vnc_server_data.server_state )
        {
            /* Identify the endianess of this system */
            vnc_identify_endian();

            if (vnc_read_configuration_file(&vnc_config) != VNC_IF_STATUS_OK)
            {
                VNC_FATAL_MSG ("vnc_read_configuration_file failed \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;
            }
            VNC_DBG_HIGH_MSG("vnc_read_configuration_file succeded\n");

            strcpy(g_vnc_server_data.server_name,vnc_config.vnc_server_name);
        
            if (vnc_memman_setup(&vnc_config,&g_vnc_server_data.vnc_mem_pool) != VNC_IF_STATUS_OK)
            {
                VNC_FATAL_MSG ("vnc_memman_setup failed \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;
            }
            VNC_DBG_HIGH_MSG("vnc_memman_setup succeded\n");

            if(vnc_create_fifo("/fifo/vnctask", &g_vnc_server_data.vnc_fifo_rd,&g_vnc_server_data.vnc_fifo_wr) == -1)
            {
                VNC_FATAL_MSG ("vnc_create_fifo failed \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;                    
            }
            VNC_DBG_HIGH_MSG("vnc_create_fifo succeded\n");

            if (vnc_itc_setup(&g_vnc_server_data.vnc_queue) != VNC_IF_STATUS_OK)
            {
                VNC_FATAL_MSG ("vnc_itc_setup failed \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;                    
            }
            VNC_DBG_HIGH_MSG("vnc_itc_setup succeded\n");
            
            if (vnc_semaphore_setup(g_vnc_server_data.vnc_mem_pool,
                                    &g_vnc_server_data.server_sem,
                                    &g_vnc_server_data.sem_pool,
                                    vnc_config.vnc_sempoolsize) != VNC_IF_STATUS_OK)
            {
                VNC_FATAL_MSG ("vnc_semaphore_setup failed \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;  
            }
            VNC_DBG_HIGH_MSG("vnc_semaphore_setup succeded\n");
            g_vnc_server_data.nb_semaphores= vnc_config.vnc_sempoolsize;
            
        }
        else if ( VNC_IF_SERVER_TERMINATED  == g_vnc_server_data.server_state )
        {
            /*Currently the Server is in terminated state so ski with the api init and sem inits*/    
            VNC_DBG_HIGH_MSG("Currently the Server is in terminated state so ski with the api init and sem inits\n");
        }


        g_vnc_server_data.server_protocol.major_nb = VNC_SERVER_PROTOCOL_MAJOR_NB;
        g_vnc_server_data.server_protocol.minor_nb = VNC_SERVER_PROTOCOL_MINOR_NB;
        
        g_vnc_server_data.encoding_supported = VNC_SERVER_SUPPORTED_ENCODING; /* Hardcoded by vnc lib based on its capability */
        g_vnc_server_data.event_handling = VNC_PASSTHRU_KEY_EVENTS;     /* Will be fixed to passthru for processing CDI keys */

        g_vnc_server_data.last_update_time = get_time_in_ticks();         /* last handled FB update request time in units of ticks */

        g_vnc_server_data.pending_fb_requests = MEMMAN_API_AllocStaticP(g_vnc_server_data.vnc_mem_pool,
                                                                (sizeof (VNC_FBUpdateRequestInfo) * (MAX_NB_FB_UPDATE_REQUEST * g_vnc_server_data.max_nb_session)));

        if ( NULL == g_vnc_server_data.pending_fb_requests )
        {
            VNC_FATAL_MSG("Mem allocation failed for g_vnc_server_data.pending_fb_requests, size : %u bytes\n",
                                (sizeof (VNC_FBUpdateRequestInfo) * (MAX_NB_FB_UPDATE_REQUEST * g_vnc_server_data.max_nb_session)));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_HIGH_MSG("MEMMAN_API_AllocStaticP succeded for pending_fb_requests\n");

        /* +2 pollfd's for internal fifo and server socket */
        g_vnc_server_data.pollfds = MEMMAN_API_AllocStaticP(g_vnc_server_data.vnc_mem_pool,
                                                                (sizeof (struct pollfd) * (g_vnc_server_data.max_nb_session + 2)));

        if ( NULL == g_vnc_server_data.pollfds )
        {
            VNC_FATAL_MSG("Mem allocation failed for g_vnc_server_data.pollfds, size = %d bytes\n",(sizeof (struct pollfd) * (g_vnc_server_data.max_nb_session + 2)));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_HIGH_MSG("MEMMAN_API_AllocStaticP succeded for pollfds\n");
        
        g_vnc_server_data.base_address = MEMMAN_API_AllocStaticP(g_vnc_server_data.vnc_mem_pool,
                                                                     (sizeof (VNC_SessionList) * g_vnc_server_data.max_nb_session));

        if (NULL == g_vnc_server_data.base_address)
        {
            VNC_FATAL_MSG("Mem allocation failed for g_vnc_server_data.base_address , Size : %u bytes\n",(sizeof (VNC_SessionList) * g_vnc_server_data.max_nb_session));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_HIGH_MSG("MEMMAN_API_AllocStaticP succeded for pollfds, g_vnc_server_data.vnc_mem_pool : %#x\n",g_vnc_server_data.vnc_mem_pool);
        
        /* set up the session list */
        vnc_setup_session();
    
        if (g_vnc_server_data.server_state == VNC_IF_SERVER_STATUS_UNDEF)
        {

            if (vnc_create_task(g_vnc_server_data.vnc_mem_pool,&vnc_config,vnc_server_task) != VNC_IF_STATUS_OK)
            {
                VNC_FATAL_MSG("vnc_create_task failed .. \n");
                vnc_status = VNC_IF_RESOURCE_ERROR;
                break;
            }
            
            VNC_DBG_HIGH_MSG("vnc_create_task Succeded\n");
        }

        if ((sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,VNC_EVENT_SERVER_INIT,NULL,0)) != SYSTEMITC_OK)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
        VNC_DBG_LOW_MSG("Notified VNC task and Completing initialisation\n");
        
        g_vnc_server_data.server_state = VNC_IF_SERVER_INITIALIZED;
        
    }while (0);
    /* Free up all the dynamic memory */
    /* TBD -- Free Up the semaphores, mem pool , ITC */
    if (vnc_status != VNC_IF_STATUS_OK)
    {
        if ( g_vnc_server_data.pending_fb_requests)
        {
            
            sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.pending_fb_requests );

            if ( MEMMAN_API_STATUS_OK !=  sys_status )
            {
                VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.pending_fb_requests, ErrorCode : %#x\n",sys_status);
            }
             g_vnc_server_data.pending_fb_requests = NULL;
        }

        if (g_vnc_server_data.pollfds)
        {
            sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.pollfds);

            if ( MEMMAN_API_STATUS_OK !=  sys_status )
            {
                VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.pollfds, ErrorCode : %#x\n",sys_status);
            }
            g_vnc_server_data.pollfds = NULL;
        }
        if (g_vnc_server_data.base_address)
        {
            sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.base_address);

            if ( MEMMAN_API_STATUS_OK !=  sys_status )
            {
                VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.base_address, ErrorCode : %#x\n",sys_status);
            }

            g_vnc_server_data.base_address = NULL;
        }
    }
    if ((mutex_acquired == TRUE) && 
        ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
    {
        VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode ; %#x\n",sys_status);
    }
    else if (mutex_acquired == TRUE)
    {
        VNC_DBG_LOW_MSG("Released the Lock\n");
    }
    
    VNC_EXIT_MSG("Status : %s, g_vnc_server_data.vnc_mem_pool: %p\n",vnc_get_error_string(vnc_status),g_vnc_server_data.vnc_mem_pool);

    return vnc_status;
}

/*
VNC_IF_ServerStart
It informs the VNC server task to create a socket and listen on it for client interaction. The VNC server shall be initialized before using this API
*/
SYSTEM_STATUS VNC_IF_ServerStart(void)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    VNC_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) || 
            ((sys_status =SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, Error Code : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((VNC_IF_SERVER_INITIALIZED != g_vnc_server_data.server_state)
            &&(VNC_IF_SERVER_STOPPED != g_vnc_server_data.server_state))
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to start\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,VNC_EVENT_SERVER_START,NULL,0)) != SYSTEMITC_OK)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }

        /* Wakeup the VNC Task */
        VNC_DBG_LOW_MSG("Notified VNC task and Completing server start\n");
        VNC_Wakeuptask();  
        
    }while(0);    
    
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    return vnc_status;
    
}


/*
VNC_IF_ServerStop
It informs the VNC server to post the pending key events, clear all the outstanding  frame buffer update requests from clients and close the sockets SYSTEM_STATUS VNC_IF_ServerStop(void); 
*/
SYSTEM_STATUS VNC_IF_ServerStop(void)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    VNC_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        if ((VNC_IF_SERVER_RUNNING != g_vnc_server_data.server_state) && 
            (VNC_IF_SERVER_CONNECTED != g_vnc_server_data.server_state))
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to stop\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,VNC_EVENT_SERVER_STOP,NULL,0)) != SYSTEMITC_OK)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
            /* Wakeup the VNC Task */
        VNC_Wakeuptask();       
        
        VNC_DBG_LOW_MSG("Notified VNC task and Completing server stop\n");
    }while(0);
    
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    return vnc_status;
    
}

/*
VNC_IF_GetServerStatus
It provides the current status of the VNC server. This API shall block till the VNC server handles all the pending requests.
*/
SYSTEM_STATUS VNC_IF_GetServerStatus(VNC_IF_SERVER_STATUS *server_status)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("server_status : %p , g_vnc_server_data.vnc_mem_pool : %#x\n",server_status,g_vnc_server_data.vnc_mem_pool);
    do
    {

        if (server_status == NULL)
        {
            VNC_ERROR_MSG("Bad params\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            *server_status = VNC_IF_SERVER_STATUS_UNDEF;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_STATUS_UNDEF == g_vnc_server_data.server_state)
        {
            *server_status = VNC_IF_SERVER_STATUS_UNDEF;
            VNC_DBG_HIGH_MSG("VNC server is in VNC_IF_SERVER_STATUS_UNDEF state\n");
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (*server_status == VNC_IF_SERVER_STATUS_UNDEF)
        {
            break;
        }

        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        /* get the pool sem */
        event->event_sem = vnc_get_pool_sem();
        if (event->event_sem == NULL)
        {
            VNC_ERROR_MSG("Unable to get the free semaphore \n");
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        event->event_data = (void *)server_status;
        event->no_events = 1; /* only one entry is possible */
        
        
        if ((sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_GET_SERVER_STATUS,
                                                    &event,
                                                    sizeof (VNC_EventData *))) != SYSTEMITC_OK)
        {            
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();

        /* Wait on the semaphore - which will be released by the server */
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_wait failed\n");
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }

       
        /* the server status shall be updated by the vnc server task */
        VNC_DBG_HIGH_MSG("server_status : %#x\n",*server_status);
    }while (0);



    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            vnc_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }

    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}

/*
VNC_IF_GetSessionStatus
It retrieves the current status and details of the VNC clients if any. The memory for session_id shall be allocated by caller and the size of which shall be max_session given during initialisation
*/
SYSTEM_STATUS VNC_IF_GetSessionInfo(uint16_t *nb_session,VNC_IF_SessionID *session_id)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("nb_session : %p session_id : %p\n",nb_session,session_id);
    do
    {
        if (session_id == NULL || nb_session == NULL)
        {
            VNC_ERROR_MSG("Bad params\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_BAD_STATE;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_STATUS_UNDEF == g_vnc_server_data.server_state)
        {
            vnc_status = VNC_IF_BAD_STATE;
            VNC_DBG_HIGH_MSG("VNC server is in VNC_IF_SERVER_STATUS_UNDEF state\n");
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }
       
        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data.vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event , size: %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wait on the semaphore - which will be released by the server */
        event->event_sem = vnc_get_pool_sem();
        if (event->event_sem == NULL)
        {
            VNC_ERROR_MSG("Unable to get the free semaphore \n");
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Got pool sem %p\n",event->event_sem);
        event->event_data = session_id;
        event->no_events = (uint32_t )*nb_session; /* only one entry is possible */
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                            VNC_EVENT_GET_SESSION_STATUS,
                            &event,
                            sizeof (VNC_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
        
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, Errorcode :  %#x. \
                            So releasing pool sem %p\n",sys_status,event->event_sem);
            
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_wait failed\n");
            vnc_status =  VNC_IF_STATUS_NOT_OK;
        }
        *nb_session = (uint16_t)event->no_events;

        VNC_DBG_LOW_MSG("releasing pool sem %p\n",event->event_sem);
    }while(0);

    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            vnc_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event , ErrorCode : %#x\n",sys_status);
        }
    }

    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    return vnc_status;
}

/*
VNC_IF_RegisterCallback 
It registers the interested callbacks with the server. The valid_callback_flags shall have the or-ed values of VNC_IF_CALLBACK_**  
*/
SYSTEM_STATUS VNC_IF_RegisterCallback(uint32_t valid_callback_flags, VNC_IF_Callback *callback)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = VNC_IF_STATUS_OK;
    
    VNC_ENTRY_MSG("CallBack Flags : %#x  callback : %p, g_vnc_server_data.vnc_mem_pool :%#x\n",valid_callback_flags,callback,g_vnc_server_data.vnc_mem_pool);
    do
    {
        if ((NULL == callback) || (0 == valid_callback_flags))
        {
            VNC_ERROR_MSG("Bad parameter\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((VNC_IF_SERVER_STATUS_UNDEF >= g_vnc_server_data.server_state) || 
            (VNC_IF_SERVER_TERMINATED <= g_vnc_server_data.server_state))
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to register callbacks\n",
                            g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex))!= SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        
        if (sem_wait(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_wait failed for server sem\n");
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        if (VNC_IF_CALLBACK_KEY_EVENTS & valid_callback_flags )
        {
            g_vnc_server_data.key_notify_fn = callback->key_notify_fn;
        }
        if (VNC_IF_CALLBACK_SESSION_START & valid_callback_flags )
        {
            g_vnc_server_data.session_start_fn = callback->session_start_fn;
        }
        if (VNC_IF_CALLBACK_SESSION_STOP & valid_callback_flags )
        {
            g_vnc_server_data.session_stop_fn = callback->session_stop_fn;
        }
        if (VNC_IF_CALLBACK_REQUEST_FB_UPDATE & valid_callback_flags )
        {
            g_vnc_server_data.fb_update_fn = callback->fb_update_fn;
        }
        
        if (sem_post(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_post failed for server sem\n");
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
    }while (0);
    
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;

}
/*
VNC_IF_UpdateDirtyRectangles
The clients of libVNC shall inform the VNC server with the affected areas in the frame buffer using the below API. Using this information, the VNC server shall invoke the registered callback for frame buffer update, to get the frame buffer.
*/
SYSTEM_STATUS VNC_IF_UpdateDirtyRectangles(uint32_t nb_rectangles, VNC_IF_Rectangle *rect)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("nb_rectangles : %u, rect : %p\n", nb_rectangles,rect);
    
    do
    {
        if ((0 == nb_rectangles) || (NULL == rect))
        {
            VNC_ERROR_MSG("Bad params, nb_rectangles = %d , rect = %p\n",nb_rectangles, rect);
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex , ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_CONNECTED != g_vnc_server_data.server_state)
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to stop\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        
        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data.vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event , size: %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  
                                                      nb_rectangles * sizeof(VNC_IF_Rectangle));
        if (event->event_data == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event_data, size: %u bytes\n",nb_rectangles * sizeof(VNC_IF_Rectangle));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = nb_rectangles; /* only one entry is possible */
        memcpy (event->event_data,rect,nb_rectangles * sizeof(VNC_IF_Rectangle));
        
#if VNC_DEBUG_ENABLED
        {
            uint32_t i = 0;
            for (i=0;i<nb_rectangles;i++)
            {
                VNC_DUMP_RECTANGLE(rect[i]);
            }
        }
#endif
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_DIRTY_RECT_UPDATE,
                                                    &event,
                                                    sizeof (VNC_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        VNC_DBG_HIGH_MSG("Dirty rectangle update posted to vnc server task\n");
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();

    }while (0);

    if ((vnc_status != VNC_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}
/*
VNC_IF_NotifyFBUpdateComplete
The completion of frame buffer update request by vnc server using registered callback (VNC_FBUpdateRequestCallback  )  be signaled using this API. The fb_update_request_id shall be the same given during callback. The fb_update_status flag shall be 0 for success and non-zero for failure of FB updation.
*/
SYSTEM_STATUS VNC_IF_NotifyFBUpdateComplete(uint32_t fb_update_request_id, uint32_t fb_update_status)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = VNC_IF_STATUS_OK;
    
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("fb_update_request_id : %u  fb_update_status : %u\n",
                    fb_update_request_id,fb_update_status);
    
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_CONNECTED != g_vnc_server_data.server_state)
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to process VNC_IF_NotifyFBUpdateComplete\n",
                            g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex , ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while Allocating event, size: %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_vnc_server_data.vnc_mem_pool,  
                                                      sizeof(VNC_FBUpdateStatus));
        if (event->event_data == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event_data, size: %u bytes\n", sizeof(VNC_FBUpdateStatus));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        (*(VNC_FBUpdateStatus *)event->event_data).fb_update_request_id = fb_update_request_id;
        (*(VNC_FBUpdateStatus *)event->event_data).fb_update_status = fb_update_status;
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_FB_UPDATE_COMPLETE,
                                                    &event,
                                                    sizeof (VNC_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        VNC_DBG_HIGH_MSG("VNC_IF_NotifyFBUpdateComplete posted to vnc server task\n");
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
    }while (0);

    if ((vnc_status != VNC_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                VNC_ERROR_MSG("MEMMAN_API_FreeStaticP while freeing event_data failed, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event , ErrorCode : %#x\n",sys_status);
        }
    }
    
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}

/*
VNC_IF_UpdateScreenInfo
Any updates in the frame buffer and its parameters shall be updated using this API.  This API shall inform the VNC client to update the frame buffer parameters. The caller shall free up the memory allocated for the previous frame buffer.
*/
SYSTEM_STATUS VNC_IF_UpdateScreenInfo(VNC_IF_ScreenInfo *screen_info)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = VNC_IF_STATUS_OK;
    
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("screen_info : %p\n",screen_info);
    
    do
    {
        if (NULL == screen_info)
        {
            VNC_ERROR_MSG("screen_info is NULL\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_STATUS_UNDEF >= g_vnc_server_data.server_state || 
            VNC_IF_SERVER_TERMINATED <= g_vnc_server_data.server_state)
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to Process VNC_IF_UpdateScreenInfo\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        VNC_DBG_LOW_MSG("screen_buffer : %p, Rect (%u,%u),(%u,%u) , Pitch : %u\n",
                screen_info->screen_buffer,screen_info->screen_rect.start_x,
                screen_info->screen_rect.start_y,screen_info->screen_rect.height,
                screen_info->screen_rect.width,screen_info->pitch);

        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event, size: %u bytes\n", sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  
                                                       sizeof(VNC_IF_ScreenInfo));
        if (event->event_data == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating event_data, size: %u bytes\n", sizeof(VNC_IF_ScreenInfo));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        memcpy(event->event_data, screen_info, sizeof (VNC_IF_ScreenInfo ));
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_SCREEN_INFO_UPDATE,
                                                    &event,
                                                    sizeof (VNC_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        VNC_DBG_HIGH_MSG("VNC_IF_UpdateScreenInfo posted to vnc server task\n");
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
    }while (0);

     if ((vnc_status != VNC_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }

        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}
/*
VNC_IF_SendBellMsg
This API sends the bell message to the specific client as given in session_id
*/
SYSTEM_STATUS VNC_IF_SendBellMsg(VNC_IF_SessionID *session_id)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    VNC_EventData *event = NULL;
    VNC_ENTRY_MSG("session id : %p\n",session_id);
    
    do
    {
        if (session_id == NULL)
        {
            VNC_ERROR_MSG("Bad parameter\n");
            vnc_status = VNC_IF_BAD_PARAM;
            break;
        }
        if ((mutex_initialised == FALSE) ||
           ( (sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_CONNECTED != g_vnc_server_data.server_state)
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to send Bell msg\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        
        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data.vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, Size : %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        event->event_data = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  
                                                                                 sizeof(VNC_IF_SessionID));
        if (event->event_data == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event_data, size : %u bytes\n", sizeof(VNC_IF_SessionID));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = 1; /* only one entry is possible */
        
        memcpy(event->event_data, session_id, sizeof (VNC_IF_SessionID));
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                            VNC_EVENT_SEND_BELL_MSG,
                                            &event,
                                            sizeof (VNC_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        VNC_DBG_HIGH_MSG("VNC_IF_SendBellMsg posted to vnc server task\n");
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
    }while (0);


     if ((vnc_status != VNC_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode : %#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed, while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}

/*
VNC_IF_SendServerCutMsg
It provides the text message copied by server application. The same shall be sent to all the clients
*/
SYSTEM_STATUS VNC_IF_SendServerCutMsg(char *server_cut_msg)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    
    VNC_EventData *event = NULL;
    uint32_t   msg_len = 0;
    
    VNC_ENTRY_MSG("server_cut_msg = %s\n",server_cut_msg);
    do
    {
        if ((mutex_initialised == FALSE) ||
            ((sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if (VNC_IF_SERVER_CONNECTED != g_vnc_server_data.server_state)
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to send server cut text\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode : %#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }

        
        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data.vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        event->event_sem = NULL;
        msg_len =  strlen(server_cut_msg);
        event->event_data = MEMMAN_API_AllocStaticP  (g_vnc_server_data.vnc_mem_pool,  msg_len);
        if (event->event_data == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event_data, size : %u bytes\n",msg_len);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        event->no_events = msg_len; 
        
        memcpy(event->event_data, server_cut_msg, msg_len);
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_SERVER_CUT_TEXT,
                                                    &event,
                                                    sizeof (VNC_EventData *));
        if (SYSTEMITC_OK != sys_status)
        {
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
    }while (0);


     if ((vnc_status != VNC_IF_STATUS_OK) &&  (NULL != event))
    {
        /* Free up the acquired resources */
        if (event->event_data)
        {
            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event->event_data );

            if (MEMMAN_API_STATUS_OK  !=  sys_status)
            {
                VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event_data, ErrorCode :%#x\n",sys_status);
            }
            event->event_data = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event, ErrorCode : %#x\n",sys_status);
        }
    }
     
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}

/*
VNC_IF_ServerTerm
It frees up all the resources used by the VNC server. The server shall be stopped before invoking this API
*/
SYSTEM_STATUS VNC_IF_ServerTerm(void)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    VNC_EventData *event = NULL;
    
    VNC_ENTRY_MSG("\n");
    do
    {
        if ((mutex_initialised == FALSE) ||
            (sys_status = SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex) != SYSTEMUTIL_STATUS_OK))
        {
            VNC_FATAL_MSG("Unable to acquire the vnc mutex, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        VNC_DBG_LOW_MSG("Acquired the Lock\n");
        
        if ((VNC_IF_SERVER_STOPPED != g_vnc_server_data.server_state) &&
            (VNC_IF_SERVER_INITIALIZED != g_vnc_server_data.server_state))
        {
            VNC_ERROR_MSG("VNC server is in invalid state : %d to terminate it\n",g_vnc_server_data.server_state);
            vnc_status = VNC_IF_BAD_STATE;
        }
        
        if ((sys_status = SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            VNC_FATAL_MSG("Unable to release the vnc mutex, ErrorCode :%#x\n",sys_status);
        }
        VNC_DBG_LOW_MSG("Released the Lock\n");
        
        if (vnc_status != VNC_IF_STATUS_OK)
        {
            break;
        }
        
        event = MEMMAN_API_AllocStaticP  ( g_vnc_server_data. vnc_mem_pool,  sizeof(VNC_EventData));
        if (event == NULL)
        {
            VNC_ERROR_MSG("MEMMAN_API_AllocStaticP failed while allocating for event, size : %u Bytes\n",sizeof(VNC_EventData));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        /* Wait on the semaphore - which will be released by the server */
        event->event_sem = vnc_get_pool_sem();
        if (event->event_sem == NULL)
        {
            VNC_ERROR_MSG("Unable to get the free semaphore \n");
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }
        
        event->event_data = NULL;
        event->no_events = 0; /* only one entry is possible */
        
        sys_status = SYSTEMITC_API_PostEvent(&g_vnc_server_data.vnc_queue,
                                                    VNC_EVENT_SERVER_TERMINATE,
                                                    &event,
                                                    sizeof (VNC_EventData *));
        
        if (SYSTEMITC_OK != sys_status)
        {
    
            VNC_ERROR_MSG("SYSTEMITC_API_PostEvent failed, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        /* Wakeup the VNC Task */
        VNC_Wakeuptask();
        
        if ( sem_wait (event->event_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_wait failed\n");
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
    }while (0);

    if (event)
    {
        /* Free up the acquired resources */
        if (event->event_sem)
        {
            vnc_release_pool_sem (event->event_sem);
            event->event_sem = NULL;
        }
                    
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, event );

        if (MEMMAN_API_STATUS_OK  !=  sys_status)
        {
            VNC_ERROR_MSG("MEMMAN_API_FreeStaticP failed while freeing event\n",sys_status);
        }
    }
    
    VNC_EXIT_MSG("Status : %s\n",vnc_get_error_string(vnc_status));
    
    return vnc_status;
}



