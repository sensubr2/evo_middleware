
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
*  File Name                   : rfb_task.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the definition for RFB Server Task
******************************************************************************/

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

/* RFB Server information data structure,
 which holds the link for all the data associated with RFB server */
extern RFB_ServerInfo g_rfb_server_data;


/* RFB Server task 
1. Monitors and handles requests from RFB API's
2. Monitors and handles the client connection requests
3. Monitor and handle the Command requests from various clients 
*/
void* rfb_server_task(void *data)
{
    struct pollfd *pollfds = NULL;
    struct pollfd queue_fd = {0};
    uint32_t       nb_pollfds = 0;
    RFB_SessionList *client_session = NULL;
    RFB_SessionList *temp_session = NULL;
    RFB_EventData *event_data = NULL;
    int poll_rval  = 0;
    uint32_t i = 0;
    SYSTEM_STATUS   sysstatus = SYSTEM_STATUS_OK;
    RFB_IF_SessionID    *pSessionID = NULL;
    int NbSession = 0;
    queue_fd.fd = g_rfb_server_data.rfb_fifo_rd;
    queue_fd.events = POLLIN;
    queue_fd.revents = 0;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t  wakeup_event = 0;
    size_t payloadsize;
#else
    uint32_t  wakeup_event = 0;
    uint32_t payloadsize;
#endif /*ENABLE_LP64_SUPPORT*/
    int32_t poll_timer = -1;
    uint32_t client_timeout = 0;
    uint32_t cur_systemtime = 0;

    RFB_DBG_HIGH_MSG("Entered the task rfb_server_task\n");

    
    while (TRUE) /* Never terminating and Never ending loop */
    {
        nb_pollfds = 1; /* atleast one fifo will always be polled */
        poll_timer = -1U;
        if (sem_wait(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            RFB_FATAL_MSG("sem_wait failed for server sem. Quiting the task\n");
            return NULL;
        }
        if (g_rfb_server_data.server_state > RFB_IF_SERVER_STATUS_UNDEF && 
            g_rfb_server_data.server_state < RFB_IF_SERVER_TERMINATED )
        {
            g_rfb_server_data.pollfds[0].fd = queue_fd.fd;
            g_rfb_server_data.pollfds[0].events = POLLIN;
            if ( RFB_IF_SERVER_RUNNING == g_rfb_server_data.server_state ||
                RFB_IF_SERVER_CONNECTED == g_rfb_server_data.server_state)
            {
                /* Check for the availability of server socket */
                if (g_rfb_server_data.server_soc_fd != -1)
                {
                    g_rfb_server_data.pollfds[1].fd = g_rfb_server_data.server_soc_fd;
                    g_rfb_server_data.pollfds[1].events = POLLIN | POLLERR | POLLHUP | POLLPRI;
                    
                    nb_pollfds++;                    
                }                
            }

            if (g_rfb_server_data.session_info)
            {
                cur_systemtime = rfb_gettime_in_sec  ();
            }
            /* check if any of the clients are connected to it */
            client_session = g_rfb_server_data.session_info;
            while(client_session != NULL)
            {
                g_rfb_server_data.pollfds[nb_pollfds].fd = client_session->session.client_sock_fd;
                g_rfb_server_data.pollfds[nb_pollfds].events = POLLIN | POLLERR | POLLHUP | POLLPRI;

                poll_timer = g_rfb_server_data.auto_refresh_period;

                client_session = client_session->next_session;
                nb_pollfds++;
            }            
            
            pollfds = g_rfb_server_data.pollfds;

            if (g_rfb_server_data.nb_pending_fb_requests > 0 )
            {
                poll_timer = -1;
            }
#if 0
            RFB_DBG_LOW_MSG("Polling on %d number of FD's, poll timeout = %d \
                            (1=>Only Fifo, 2=> Fifo + Server Soc, >2 => FIFO + Server + Clients)\r\n",nb_pollfds,(int32_t)poll_timer);
#endif
        }
        else
        {
            RFB_DBG_LOW_MSG("Polling only on vnc fifo, Server State : %d\n",g_rfb_server_data.server_state);
            pollfds = &queue_fd; /* nb_pollfds = 1 by default */             
        }
        if (sem_post(&g_rfb_server_data.server_sem) != SYSTEM_STATUS_OK)
        {
            RFB_ERROR_MSG("sem_post failed for server sem\n");
        }


        poll_rval = poll(pollfds,nb_pollfds, (int32_t)poll_timer);

                            
        /* if timeout occured */
        if (poll_rval == 0)
        {

             auto_frame_buffer_tx();

            /* Find the reason for timeout and handle the same */

            if (g_rfb_server_data.connection_timeout != -1U)
            {
               /* 1. Check if any of the client's connection timeout expired */
               cur_systemtime =  rfb_gettime_in_sec  ();

               client_session = g_rfb_server_data.session_info;
               while(client_session != NULL)
               {

                   /* The next session is read before close_client_connection(),
                        since the memory associated with the clientsession would be freed inside close_client_connection */
                   temp_session = client_session->next_session;

                   if (client_session->session.wakeup_time <= cur_systemtime)
                   {
                       rfb_close_client_connection(client_session);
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
                payloadsize = sizeof (RFB_EventData *);

                sysstatus =  SYSTEMITC_API_PendEvent (&g_rfb_server_data.rfb_queue,0);
                if (SYSTEMITC_OK != sysstatus)
                {
                    RFB_FATAL_MSG("SYSTEMITC_API_PendEvent failed for rfb_queue, ErrorCode : %#x\n",sysstatus);
                    continue;
                }
                sysstatus = SYSTEMITC_API_ReadEvent  (&g_rfb_server_data.rfb_queue, &wakeup_event,
                                                             (void *)&event_data,&payloadsize);
                if (SYSTEMITC_OK != sysstatus)
                {
                    RFB_FATAL_MSG("SYSTEMITC_API_ReadEvent failed for rfb_queue, ErrorCode : %#x\n",sysstatus);
                    continue;
                }
                switch( wakeup_event )
                {            
                    case RFB_EVENT_SERVER_INIT:
                        // g_rfb_server_data.server_state = RFB_IF_SERVER_INITIALIZED;
                        RFB_ClearWakeup();
                        break;
                        
                    case RFB_EVENT_SERVER_TERMINATE:
                        if ((RFB_IF_SERVER_STOPPED == g_rfb_server_data.server_state) ||
                            (RFB_IF_SERVER_INITIALIZED == g_rfb_server_data.server_state))
                        {
                            rfb_server_term();
                        }
                        if ( SYSTEM_STATUS_OK != sem_post(event_data ->event_sem) )
                        {
                            RFB_FATAL_MSG("RFB_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        RFB_ClearWakeup();
                        break;
                        
                    case RFB_EVENT_SERVER_START:
                        if ((RFB_IF_SERVER_INITIALIZED == g_rfb_server_data.server_state)
                            ||(RFB_IF_SERVER_STOPPED == g_rfb_server_data.server_state))
                        {
                            sysstatus =  rfb_server_start();

                            if (RFB_IF_STATUS_OK ==  sysstatus)
                            {
                                RFB_DBG_HIGH_MSG("rfb_server_start Success\n");                                                                
                            }
                            else
                            {
                                RFB_FATAL_MSG("rfb_server_start Failed\n");                                                                                        
                            }
                        }
                        else
                        {
                            RFB_ERROR_MSG("RFB server is in invalid state : %d to start\n",g_rfb_server_data.server_state);
                        }
                        RFB_ClearWakeup();
                        break;

                    case RFB_EVENT_SERVER_STOP:
                        if ((RFB_IF_SERVER_RUNNING == g_rfb_server_data.server_state) || 
                             (RFB_IF_SERVER_CONNECTED == g_rfb_server_data.server_state))
                        {
                            sysstatus = rfb_server_stop();
                            if (RFB_IF_STATUS_OK ==  sysstatus)
                            {
                                RFB_DBG_HIGH_MSG("rfb_server_stop Success\n");                                                                
                            }
                            else
                            {
                                RFB_FATAL_MSG("rfb_server_stop Failed\n");                                                                                        
                            }
                        }
                        else
                        {
                            RFB_ERROR_MSG("RFB server is in invalid state : %d to stop\n",g_rfb_server_data.server_state);
                        }

                        RFB_ClearWakeup();
                        break;
                        
                    case RFB_EVENT_FB_UPDATE_COMPLETE:
                        handle_fb_updation_complete(event_data);
                        RFB_ClearWakeup();
                        break;
                    case RFB_EVENT_SCREEN_INFO_UPDATE:
                        handle_screen_info_updates(event_data);
                        RFB_ClearWakeup();
                        break;
                    case RFB_EVENT_GET_SERVER_STATUS:
                    
                        RFB_DBG_HIGH_MSG("RFB_EVENT_GET_SERVER_STATUS state : %#x\n",g_rfb_server_data.server_state);
                         /*Fill the Server Status in to data*/   
                        *((RFB_IF_SERVER_STATUS *)(event_data ->event_data)) = g_rfb_server_data.server_state;

                        if ( SYSTEM_STATUS_OK != sem_post(event_data->event_sem) )
                        {
                            RFB_FATAL_MSG("RFB_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        RFB_ClearWakeup();                        
                        break;
                    case RFB_EVENT_GET_SESSION_STATUS:
                        pSessionID = (RFB_IF_SessionID *) event_data->event_data;                    
                        
                        NbSession  = event_data->no_events;

                        rfb_get_session_info( pSessionID, &event_data->no_events);
                        
                        if ( SYSTEM_STATUS_OK != sem_post(event_data->event_sem) )
                        {
                            RFB_FATAL_MSG("RFB_EVENT_GET_SERVER_STATUS sem_post failed for event_sem\n");                     
                        }
                        RFB_ClearWakeup();
                        break;
                        
                    case RFB_EVENT_SEND_BELL_MSG:
                    case RFB_EVENT_SERVER_CUT_TEXT:
                        RFB_ClearWakeup();
                        break;

                    default:
                        RFB_FATAL_MSG("Unknown message received on vnc fifo\n");
                        RFB_ClearWakeup();
                } /*  switch( wakeup_event ) */        
                
            } /* if (pollfds[0].revents && POLLIN) */
            /* Server socket has waken up the poll */
            else if (pollfds[1].revents && POLLIN)
            {
                RFB_DBG_LOW_MSG("Poll woken up for server socket\n");
                poll_rval--;            
                if( FALSE != rfb_handle_client_connection() )
                {
                   RFB_FATAL_MSG("handle_client_connection failed\n");                       
                }
            }/* else if (pollfds[1].revents && POLLIN) */
            /* Handle all the client requests */
            for (i=2;(i<nb_pollfds) && (poll_rval > 0);i++)
            {
                if (pollfds[i].revents && POLLIN)
                {
                    poll_rval--;
                    rfb_handle_client_request(pollfds[i].fd);
                }
            }/* for (i=2;(i<nb_pollfds) && (poll_rval > 0);i++) */
        } /* else if (poll_rval > 0) */
    } /* while (TRUE)  */
}


