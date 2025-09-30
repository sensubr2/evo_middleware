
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
*  File Name           		: vnc_server.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the interface for VNC Server operations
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

#include "vnc_if.h"
#include "vnc_common.h"
#include "vnc_interface.h"
#include "vnc_fb.h"
#include "vnc_config.h"
#include "vnc_debug.h"
#include "vnc_client.h"
#include "vnc_server.h"

extern VNC_ServerInfo g_vnc_server_data;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/* 1.Copies the IP address recieved to global structure
     to use for binding the socket.
   2. Copies the Interface name to global structure
   	  to use for setsockopt */
SYSTEM_STATUS vnc_set_active_interface_ip(const char * ipAddress_V4, const char * interface_Name_V4)
{
	strncpy(g_vnc_server_data.ipAddress, ipAddress_V4, (size_t)MAX_IPV6_ADDRESS_STRING_LENGTH -1U);
	strncpy(g_vnc_server_data.interfaceName, interface_Name_V4, (size_t)MAX_INTERFACE_STRING_LENGTH -1U);
	VNC_DBG_HIGH_MSG("VNC vnc_set_ip_to_gloabal_structure  success");
	return OK;
}
/* Copies the preferred operating mode to global structure */
SYSTEM_STATUS vnc_set_operating_mode(int operating_mode)
{
	g_vnc_server_data.operating_mode=operating_mode;
	return OK;
}
#endif

/* 1. Create a socket
   2. Bind ipaddress
   3. Listen on it indefinitely 
*/
SYSTEM_STATUS  vnc_server_start (void)
{
    int retval = 0,soc_val = -1;
    int reuse = 1;
    struct sockaddr_in serv_addr;
    SYSTEM_STATUS sys_status  = VNC_IF_STATUS_OK;

    VNC_INT_ENTRY_MSG("\n");

    do
    {
        /*Create socket and bind driver*/
        soc_val = socket(AF_INET, SOCK_STREAM, 0);
        if ( -1 ==  soc_val )
        {
            VNC_FATAL_MSG("VNC server socket created failed errno:%d\n",errno);
            sys_status= VNC_IF_STATUS_NOT_OK;
            break;
        }
        else
        {
            VNC_DBG_HIGH_MSG("VNC server socket created success\n");
        }
            /*Non-Blocking flag set to the socket*/    
        retval = fcntl(soc_val, F_SETFL, O_NONBLOCK);

        if (0  != retval)
        {
            VNC_ERROR_MSG("VNC server socket set to NON Blocking failed , errno :%d\n",errno);
        }
        else
        {
            VNC_DBG_HIGH_MSG("VNC server socket set to NON Blocking\n"); 
        }

            
        retval = setsockopt(soc_val,SOL_SOCKET,SO_REUSEADDR,(char*)&reuse,sizeof(reuse));
        if (0 != retval)
        {
            VNC_ERROR_MSG("VNC server setsockopt Failed , Errorno : %d\n",errno);
        }
        else
        {
            VNC_DBG_HIGH_MSG("VNC server setsockopt success\n");
        }
            
        memset(&serv_addr,0,sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;  /* Only IPV4 supported .   TBD - Handle IPV6 as well */ 
        serv_addr.sin_port  =   htons(g_vnc_server_data.port_no);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT

        if( g_vnc_server_data.operating_mode == PREFERRED)
        {
            serv_addr.sin_addr.s_addr = inet_addr(g_vnc_server_data.ipAddress);
            if (setsockopt(soc_val, SOL_SOCKET, SO_BINDTODEVICE,
                        (void *)g_vnc_server_data.interfaceName, sizeof(g_vnc_server_data.interfaceName)) < 0) 
            {
                VNC_FATAL_MSG("socket setsockopt SO_BINDTODEVICE failed\n");
            }

        }
        else
        {
            serv_addr.sin_addr.s_addr = INADDR_ANY;
        }
#else
        serv_addr.sin_addr.s_addr = INADDR_ANY;
#endif

        retval = bind(soc_val, &serv_addr, sizeof(serv_addr));
        if (0 != retval)
        {
            VNC_FATAL_MSG("VNC server socket bind failed errno:%d\n",errno);
            sys_status= VNC_IF_STATUS_NOT_OK;
            break;
        }
        VNC_DBG_HIGH_MSG("VNC server socket bind success\n");

        retval = listen(soc_val, g_vnc_server_data.max_nb_session);
        if ( 0 != retval )
        {
            VNC_FATAL_MSG("VNC server socket listen failed errno:%d\n",errno);
            sys_status= VNC_IF_STATUS_NOT_OK;
            break;
        }
        VNC_DBG_HIGH_MSG("VNC server socket listen success\n");
        g_vnc_server_data.server_soc_fd = soc_val;

        VNC_ACQUIRE_LOCK();
        
        g_vnc_server_data.server_state = VNC_IF_SERVER_RUNNING;

        VNC_RELEASE_LOCK();

    }while(0);
    
    if ((soc_val != -1) && (retval == -1))
    {
        /* Close the server socket */
        VNC_CLOSE (soc_val);
    }
    VNC_INT_EXIT_MSG("Server state : %d\n",g_vnc_server_data.server_state);
   
    return sys_status;
}

/* 1. Close the existing client connections which involves posting of the pending key up events 
   2. Close the server socket
   3. Freshen up the session memory 
*/
SYSTEM_STATUS vnc_server_stop(void)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;

    VNC_INT_ENTRY_MSG("\n");
    
    while (g_vnc_server_data.active_session_list)
    {
        vnc_status |= close_client_connection(g_vnc_server_data.active_session_list);

        if (vnc_status != VNC_IF_STATUS_OK)
        {
            VNC_ERROR_MSG("Failed to close the client connection\n");
        }
        
        /* List will be traversed by close_client_connection(). So its not required to traverse here */
    }
    
    /* Close Server socket */
    if (VNC_CLOSE(g_vnc_server_data.server_soc_fd) < 0)
    {
        VNC_FATAL_MSG("Closing server socket failed errno:%d\n",errno);
        vnc_status = VNC_IF_RESOURCE_ERROR;
    }
    
    /* reset the server states and outstanding requests */
    g_vnc_server_data.nb_pending_fb_requests = 0;

    VNC_ACQUIRE_LOCK();
    
    g_vnc_server_data.server_state = VNC_IF_SERVER_STOPPED;

    VNC_RELEASE_LOCK();
    
    /* reset the session list */
    vnc_setup_session();
    
    VNC_INT_EXIT_MSG("Server state : %d\n",g_vnc_server_data.server_state);
    
    return vnc_status;
}

/* 1. Remove all the dynamically allocated memory except mem pool, sem pool, ITC, tasks
   2. Reset the VNC Server state variables 
*/
SYSTEM_STATUS vnc_server_term(void)
{
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = VNC_IF_STATUS_OK;
    /* Free up all the dynamic memory */

    VNC_INT_ENTRY_MSG("\n");
    
    sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.pending_fb_requests );

    if ( MEMMAN_API_STATUS_OK !=  sys_status )
    {
        VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.pending_fb_requests, ErrorCode : %#x\n",sys_status);
        vnc_status = VNC_IF_STATUS_NOT_OK;
    }
    g_vnc_server_data.pending_fb_requests = NULL;
        
    sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.pollfds);

    if ( MEMMAN_API_STATUS_OK !=  sys_status )
    {
        VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.pollfds, ErrorCode : %#x\n",sys_status);
        vnc_status = VNC_IF_STATUS_NOT_OK;
    }
    g_vnc_server_data.pollfds = NULL;


    sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.base_address);

    if ( MEMMAN_API_STATUS_OK !=  sys_status )
    {
        VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.base_address, ErrorCode : %#x\n",sys_status);
        vnc_status = VNC_IF_STATUS_NOT_OK;
    }

    g_vnc_server_data.base_address = NULL;
    g_vnc_server_data.free_session_list = NULL;
    g_vnc_server_data.active_session_list = NULL;


    if (g_vnc_server_data.server_cut_message.msg)
    {
        sys_status = MEMMAN_API_FreeStaticP (g_vnc_server_data.vnc_mem_pool, g_vnc_server_data.server_cut_message.msg);

        if ( MEMMAN_API_STATUS_OK !=  sys_status )
        {
            VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for g_vnc_server_data.server_cut_message.msg, ErrorCode : %#x\n",sys_status);
            vnc_status = VNC_IF_STATUS_NOT_OK;
        }
    }
    
    g_vnc_server_data.server_cut_message.msg = NULL;
    g_vnc_server_data.server_cut_message.msg_len = 0; /* Any text copied from server */
    g_vnc_server_data.key_notify_fn = NULL;      /* On receiving a key from remote client */
    g_vnc_server_data.session_start_fn = NULL;   /* callback to notify, If a client is accepted */
    g_vnc_server_data.session_stop_fn = NULL;    /* callback to notify, If a client connection is closed/Rejected */
    g_vnc_server_data.fb_update_fn = NULL;       /* Callback for FB update request */
    g_vnc_server_data.nb_pending_fb_requests = 0;
    g_vnc_server_data.nb_temp_dirty_rect = 0;
    g_vnc_server_data.last_update_time = get_time_in_ticks();         /* last handled FB update request time in units of ticks */

    
    VNC_ACQUIRE_LOCK();
    
    g_vnc_server_data.server_state = VNC_IF_SERVER_TERMINATED;
    
    VNC_RELEASE_LOCK();
    
    VNC_INT_EXIT_MSG("Server state : %d\n",g_vnc_server_data.server_state);

    return vnc_status;

}

