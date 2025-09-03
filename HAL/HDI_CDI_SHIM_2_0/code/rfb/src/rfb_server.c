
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
*  File Name                   : rfb_server.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the interface for RFB Server operations
******************************************************************************/


#include <sys/types.h>
#include <sys/socket.h>
#include <fcntl.h>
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

extern RFB_ServerInfo g_rfb_server_data;

/* 1. Create a socket
   2. Bind ipaddress
   3. Listen on it indefinitely 
*/
SYSTEM_STATUS  rfb_server_start (void)
{
    int retval = 0,soc_val = -1;
    int reuse = 1;
    struct sockaddr_in serv_addr;
    SYSTEM_STATUS sys_status  = RFB_IF_STATUS_OK;
    int  sendbuff;
    RFB_INT_ENTRY_MSG("\n");

    do
    {
        /*Create socket and bind driver*/
        soc_val = socket(AF_INET, SOCK_STREAM, 0);
        if ( -1 ==  soc_val )
        {
            RFB_FATAL_MSG("RFB server socket created failed errno:%d\n",errno);
            sys_status= RFB_IF_STATUS_NOT_OK;
            break;
        }
        else
        {
            RFB_DBG_HIGH_MSG("RFB server socket created success\n");
        }
            /*Non-Blocking flag set to the socket*/    
        retval = fcntl(soc_val, F_SETFL, O_NONBLOCK);

        if (0  != retval)
        {
            RFB_ERROR_MSG("RFB server socket set to NON Blocking failed , errno :%d\n",errno);
        }
        else
        {
            RFB_DBG_HIGH_MSG("RFB server socket set to NON Blocking\n"); 
        }

            
        retval = setsockopt(soc_val,SOL_SOCKET,SO_REUSEADDR,(char*)&reuse,sizeof(reuse));
        if (0 != retval)
        {
            RFB_ERROR_MSG("RFB server setsockopt Failed , Errorno : %d\n",errno);
        }
        else
        {
            RFB_DBG_HIGH_MSG("RFB server setsockopt success\n");
        }
          // Set buffer size
        sendbuff = 819200;

        if (setsockopt(soc_val, SOL_SOCKET, SO_SNDBUF, &sendbuff, sizeof(sendbuff)) < 0)
        {
            RFB_FATAL_MSG("Error setsockopt failed , errno:%d\n",errno);
        }
         
        memset(&serv_addr,0,sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;  /* Only IPV4 supported .   TBD - Handle IPV6 as well */ 
        serv_addr.sin_port  =   htons(g_rfb_server_data.port_no);
        serv_addr.sin_addr.s_addr = INADDR_ANY;
            
        retval = bind(soc_val, &serv_addr, sizeof(serv_addr));
        if (0 != retval)
        {
            RFB_FATAL_MSG("RFB server socket bind failed errno:%d\n",errno);
            sys_status= RFB_IF_STATUS_NOT_OK;
            break;
        }
        RFB_DBG_HIGH_MSG("RFB server socket bind success\n");

        retval = listen(soc_val, g_rfb_server_data.max_nb_session);
        if ( 0 != retval )
        {
            RFB_FATAL_MSG("RFB server socket listen failed errno:%d\n",errno);
            sys_status= RFB_IF_STATUS_NOT_OK;
            break;
        }
        RFB_DBG_HIGH_MSG("RFB server socket listen success\n");
        g_rfb_server_data.server_soc_fd = soc_val;

        RFB_ACQUIRE_LOCK();
        
        g_rfb_server_data.server_state = RFB_IF_SERVER_RUNNING;
        g_rfb_server_data.num_clients = 0;
        RFB_RELEASE_LOCK();

    }while(0);
    
    if ((soc_val != -1) && (retval == -1))
    {
        /* Close the server socket */
        RFB_CLOSE (soc_val);
    }
    RFB_INT_EXIT_MSG("Server state : %d\n",g_rfb_server_data.server_state);
   
    return sys_status;
}

/* 1. Close the existing client connections which involves posting of the pending key up events 
   2. Close the server socket
   3. Freshen up the session memory 
*/
SYSTEM_STATUS rfb_server_stop(void)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;

    RFB_INT_ENTRY_MSG("\n");
    
    while (g_rfb_server_data.session_info)
    {
        rfb_status |= rfb_close_client_connection(g_rfb_server_data.session_info);

        if (rfb_status != RFB_IF_STATUS_OK)
        {
            RFB_ERROR_MSG("Failed to close the client connection\n");
        }
        
        /* List will be traversed by close_client_connection(). So its not required to traverse here */
    }
    
    /* Close Server socket */
    if (RFB_CLOSE(g_rfb_server_data.server_soc_fd) < 0)
    {
        RFB_FATAL_MSG("Closing server socket failed errno:%d\n",errno);
        rfb_status = RFB_IF_RESOURCE_ERROR;
    }
    
    /* reset the server states and outstanding requests */
    g_rfb_server_data.nb_pending_fb_requests = 0;

    RFB_ACQUIRE_LOCK();
    
    g_rfb_server_data.server_state = RFB_IF_SERVER_STOPPED;

    RFB_RELEASE_LOCK();
    
    /* reset the session list */
    rfb_setup_session();
    
    RFB_INT_EXIT_MSG("Server state : %d\n",g_rfb_server_data.server_state);
    
    return rfb_status;
}

/* 1. Remove all the dynamically allocated memory except mem pool, sem pool, ITC, tasks
   2. Reset the RFB Server state variables 
*/
SYSTEM_STATUS rfb_server_term(void)
{
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = RFB_IF_STATUS_OK;
    /* Free up all the dynamic memory */

    RFB_INT_ENTRY_MSG("\n");
    sys_status = MEMMAN_API_FreeStaticP (g_rfb_server_data.rfb_mem_pool, g_rfb_server_data.pollfds);

    if ( MEMMAN_API_STATUS_OK !=  sys_status )
    {
        RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_rfb_server_data.pollfds, ErrorCode : %#x\n",sys_status);
        rfb_status = RFB_IF_STATUS_NOT_OK;
    }
    g_rfb_server_data.pollfds = NULL;


    sys_status = MEMMAN_API_FreeStaticP (g_rfb_server_data.rfb_mem_pool, g_rfb_server_data.allocated_session_list);

    if ( MEMMAN_API_STATUS_OK !=  sys_status )
    {
        RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_rfb_server_data.allocated_session_list, ErrorCode : %#x\n",sys_status);
        rfb_status = RFB_IF_STATUS_NOT_OK;
    }

    g_rfb_server_data.allocated_session_list = NULL;
    g_rfb_server_data.free_session_list = NULL;
    g_rfb_server_data.session_info = NULL;


    if (g_rfb_server_data.server_cut_message.msg)
    {
        sys_status = MEMMAN_API_FreeStaticP (g_rfb_server_data.rfb_mem_pool, g_rfb_server_data.server_cut_message.msg);

        if ( MEMMAN_API_STATUS_OK !=  sys_status )
        {
            RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_rfb_server_data.server_cut_message.msg, ErrorCode : %#x\n",sys_status);
            rfb_status = RFB_IF_STATUS_NOT_OK;
        }
    }
    
    g_rfb_server_data.server_cut_message.msg = NULL;
    g_rfb_server_data.server_cut_message.msg_len = 0; /* Any text copied from server */
    g_rfb_server_data.key_notify_fn = NULL;      /* On receiving a key from remote client */
    g_rfb_server_data.session_start_fn = NULL;   /* callback to notify, If a client is accepted */
    g_rfb_server_data.session_stop_fn = NULL;    /* callback to notify, If a client connection is closed/Rejected */
    g_rfb_server_data.fb_update_fn = NULL;       /* Callback for FB update request */
    g_rfb_server_data.nb_pending_fb_requests = 0;
//    g_rfb_server_data.nb_temp_dirty_rect = 0;
    g_rfb_server_data.last_update_time = rfb_get_time_in_ticks();         /* last handled FB update request time in units of ticks */

    
    RFB_ACQUIRE_LOCK();
    
    g_rfb_server_data.server_state = RFB_IF_SERVER_TERMINATED;
    
    RFB_RELEASE_LOCK();
    
    RFB_INT_EXIT_MSG("Server state : %d\n",g_rfb_server_data.server_state);

    return rfb_status;

}

