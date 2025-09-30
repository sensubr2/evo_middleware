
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
*  File Name           		: vnc_task.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the definition for VNC Server Task
******************************************************************************/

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

/* VNC Server information data structure,
 which holds the link for all the data associated with VNC server */
extern VNC_ServerInfo g_vnc_server_data;


/* VNC Server task 
1. Monitors and handles requests from VNC API's
2. Monitors and handles the client connection requests
3. Monitor and handle the Command requests from various clients 
*/
void* vnc_server_task(void *data)
{
    struct pollfd *pollfds = NULL;
    struct pollfd queue_fd = {0};
    uint32_t       nb_pollfds = 0;
    VNC_SessionList *client_session = NULL;
    VNC_SessionList *temp_session = NULL;

#ifdef ENABLE_LP64_SUPPORT
    uintptr_t  wakeup_event = 0;
    size_t payloadsize;
#else
    uint32_t  wakeup_event = 0;
    uint32_t payloadsize;
#endif

    VNC_EventData *event_data = NULL;
    int poll_rval  = 0;
    uint32_t i = 0;
    SYSTEM_STATUS   sysstatus = SYSTEM_STATUS_OK;
    VNC_IF_SessionID    *pSessionID = NULL;
    int NbSession = 0;
    queue_fd.fd = g_vnc_server_data.vnc_fifo_rd;
    queue_fd.events = POLLIN;
    queue_fd.revents = 0;

    uint32_t poll_timeout = -1U;
    uint32_t client_timeout = 0;
    uint32_t cur_systemtime = 0;

    VNC_DBG_HIGH_MSG("Entered the task vnc_server_task\n");
    
    while (TRUE) /* Never terminating and Never ending loop */
    {
        nb_pollfds = 1; /* atleast one fifo will always be polled */
        poll_timeout = -1U;
        if (sem_wait(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            VNC_FATAL_MSG("sem_wait failed for server sem. Quiting the task\n");
            return NULL;
        }
        if (g_vnc_server_data.server_state > VNC_IF_SERVER_STATUS_UNDEF && 
            g_vnc_server_data.server_state < VNC_IF_SERVER_TERMINATED )
        {
            g_vnc_server_data.pollfds[0].fd = queue_fd.fd;
            g_vnc_server_data.pollfds[0].events = POLLIN;
            if ( VNC_IF_SERVER_RUNNING == g_vnc_server_data.server_state ||
                VNC_IF_SERVER_CONNECTED == g_vnc_server_data.server_state)
            {
                /* Check for the availability of server socket */
                if (g_vnc_server_data.server_soc_fd != -1)
                {
                    g_vnc_server_data.pollfds[1].fd = g_vnc_server_data.server_soc_fd;
                    g_vnc_server_data.pollfds[1].events = POLLIN | POLLERR | POLLHUP | POLLPRI;
                    
                    nb_pollfds++;                    
                }                
            }

            if (g_vnc_server_data.active_session_list)
            {
            	cur_systemtime = vnc_gettime_in_sec  ();
            }
            /* check if any of the clients are connected to it */
            client_session = g_vnc_server_data.active_session_list;
            while(client_session != NULL)
            {
                g_vnc_server_data.pollfds[nb_pollfds].fd = client_session->session.client_sock_fd;
                g_vnc_server_data.pollfds[nb_pollfds].events = POLLIN | POLLERR | POLLHUP | POLLPRI;

                if (g_vnc_server_data.connection_timeout != -1U)
                {
                    if (client_session->session.wakeup_time <= cur_systemtime)
                    {
                        poll_timeout = 0;
                    }
                    else
                    {
                        client_timeout =  (client_session->session.wakeup_time - cur_systemtime) * 1000; /* Conversion from sec to milli sec */

                        if (poll_timeout > client_timeout)
                        {
                            poll_timeout = client_timeout;
                        }
                    }
                }
                client_session = client_session->next_session;
                nb_pollfds++;
            }            
            
            pollfds = g_vnc_server_data.pollfds;

            VNC_DBG_LOW_MSG("Polling on %d number of FD's, poll timeout = %d \
                            (1=>Only Fifo, 2=> Fifo + Server Soc, >2 => FIFO + Server + Clients)\r\n",nb_pollfds,(int32_t)poll_timeout);
        }
        else
        {
            VNC_DBG_LOW_MSG("Polling only on vnc fifo, Server State : %d\n",g_vnc_server_data.server_state);
            pollfds = &queue_fd; /* nb_pollfds = 1 by default */             
        }
        if (sem_post(&g_vnc_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            VNC_ERROR_MSG("sem_post failed for server sem\n");
        }


        poll_rval = poll(pollfds,nb_pollfds, (int32_t)poll_timeout);

        VNC_DBG_LOW_MSG("Poll woken up for %d number of FD's\n",poll_rval);
                            
        /* if timeout occured */
        if (poll_rval == 0)
        {

            VNC_DBG_LOW_MSG("Time out occured .... \n");
            /* Find the reason for timeout and handle the same */

            if (g_vnc_server_data.connection_timeout != -1U)
            {
               /* 1. Check if any of the client's connection timeout expired */
               cur_systemtime =  vnc_gettime_in_sec  ();

               client_session = g_vnc_server_data.active_session_list;
               while(client_session != NULL)
               {

                   /* The next session is read before close_client_connection(),
                        since the memory associated with the clientsession would be freed inside close_client_connection */
                   temp_session = client_session->next_session;

                   if (client_session->session.wakeup_time <= cur_systemtime)
                   {
                       close_client_connection(client_session);
                   }

                   client_session = temp_session;
               }
            }
        }
        else if (poll_rval > 0)
        {
            /* Internal fifo has waken up the poll. */
            if (pollfds[0].revents && POLLIN) /* If Poll wakes up for internal fifo */
            {
                poll_rval--;
                payloadsize = sizeof (VNC_EventData *);

                sysstatus =  SYSTEMITC_API_PendEvent (&g_vnc_server_data.vnc_queue,0);
                if (SYSTEMITC_OK != sysstatus)
                {
                    VNC_FATAL_MSG("SYSTEMITC_API_PendEvent failed for vnc_queue, ErrorCode : %#x\n",sysstatus);
                    continue;
                }
                sysstatus = SYSTEMITC_API_ReadEvent  (&g_vnc_server_data.vnc_queue, &wakeup_event,
                                                             (void *)&event_data,&payloadsize);
                if (SYSTEMITC_OK != sysstatus)
                {
                    VNC_FATAL_MSG("SYSTEMITC_API_ReadEvent failed for vnc_queue, ErrorCode : %#x\n",sysstatus);
                    continue;
                }
                switch( wakeup_event )
                {            
                    case VNC_EVENT_SERVER_INIT:
                        // g_vnc_server_data.server_state = VNC_IF_SERVER_INITIALIZED;
                        VNC_ClearWakeup();
                        break;
                        
                    case VNC_EVENT_SERVER_TERMINATE:
                        if ((VNC_IF_SERVER_STOPPED == g_vnc_server_data.server_state) ||
                            (VNC_IF_SERVER_INITIALIZED == g_vnc_server_data.server_state))
                        {
                            vnc_server_term();
                        }
                        if ( SYSTEM_STATUS_OK != sem_post(event_data ->event_sem) )
                        {
                            VNC_FATAL_MSG("VNC_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        VNC_ClearWakeup();
                        break;
                        
                    case VNC_EVENT_SERVER_START:
                        if ((VNC_IF_SERVER_INITIALIZED == g_vnc_server_data.server_state)
                            ||(VNC_IF_SERVER_STOPPED == g_vnc_server_data.server_state))
                        {
                            sysstatus =  vnc_server_start();

                            if (VNC_IF_STATUS_OK ==  sysstatus)
                            {
                                VNC_DBG_HIGH_MSG("vnc_server_start Success\n");                                                                
                            }
                            else
                            {
                                VNC_FATAL_MSG("vnc_server_start Failed\n");                                                                                        
                            }
                        }
                        else
                        {
                            VNC_ERROR_MSG("VNC server is in invalid state : %d to start\n",g_vnc_server_data.server_state);
                        }
                        VNC_ClearWakeup();
                        break;

                    case VNC_EVENT_SERVER_STOP:
                        if ((VNC_IF_SERVER_RUNNING == g_vnc_server_data.server_state) || 
                             (VNC_IF_SERVER_CONNECTED == g_vnc_server_data.server_state))
                        {
                            sysstatus = vnc_server_stop();
                            if (VNC_IF_STATUS_OK ==  sysstatus)
                            {
                                VNC_DBG_HIGH_MSG("vnc_server_stop Success\n");                                                                
                            }
                            else
                            {
                                VNC_FATAL_MSG("vnc_server_stop Failed\n");                                                                                        
                            }
                        }
                        else
                        {
                            VNC_ERROR_MSG("VNC server is in invalid state : %d to stop\n",g_vnc_server_data.server_state);
                        }

                        VNC_ClearWakeup();
                        break;
                        
                    case VNC_EVENT_DIRTY_RECT_UPDATE:
                    case VNC_EVENT_FB_UPDATE_COMPLETE:
                    case VNC_EVENT_SCREEN_INFO_UPDATE:
                        VNC_ClearWakeup();
                        break;
                    case VNC_EVENT_GET_SERVER_STATUS:
                    
                        VNC_DBG_HIGH_MSG("VNC_EVENT_GET_SERVER_STATUS state : %#x\n",g_vnc_server_data.server_state);
                         /*Fill the Server Status in to data*/   
                        *((VNC_IF_SERVER_STATUS *)(event_data ->event_data)) = g_vnc_server_data.server_state;

                        if ( SYSTEM_STATUS_OK != sem_post(event_data->event_sem) )
                        {
                            VNC_FATAL_MSG("VNC_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        VNC_ClearWakeup();                        
                        break;
                    case VNC_EVENT_GET_SESSION_STATUS:
                        pSessionID = (VNC_IF_SessionID *) event_data->event_data;                    
                        
                        NbSession  = event_data->no_events;

                        vnc_get_active_session_list( pSessionID, &event_data->no_events);
                        
                        if ( SYSTEM_STATUS_OK != sem_post(event_data->event_sem) )
                        {
                            VNC_FATAL_MSG("VNC_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        VNC_ClearWakeup();
                        break;
                        
                    case VNC_EVENT_SEND_BELL_MSG:
                    case VNC_EVENT_SERVER_CUT_TEXT:
                        VNC_ClearWakeup();
                        break;

                    default:
                        VNC_FATAL_MSG("Unknown message received on vnc fifo\n");
                        VNC_ClearWakeup();
                } /*  switch( wakeup_event ) */        
                
            } /* if (pollfds[0].revents && POLLIN) */
            /* Server socket has waken up the poll */
            else if (pollfds[1].revents && POLLIN)
            {
                poll_rval--;            
                if( FALSE != handle_client_connection() )
                {
                   VNC_FATAL_MSG("handle_client_connection failed\n");                       
                }
            }/* else if (pollfds[1].revents && POLLIN) */
            /* Handle all the client requests */
            for (i=2;(i<nb_pollfds) && (poll_rval > 0);i++)
            {
                if (pollfds[i].revents && POLLIN)
                {
                    poll_rval--;
                    handle_client_request(pollfds[i].fd);
                }
            }/* for (i=2;(i<nb_pollfds) && (poll_rval > 0);i++) */
        } /* else if (poll_rval > 0) */
    } /* while (TRUE)  */
}
