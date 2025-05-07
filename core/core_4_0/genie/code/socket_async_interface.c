/*****************************************************************************
*  Copyright (c) 2014 : Cisco Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  ipdebug
*  File Name           :  socket_async_interface.c
*  Author              :  
*  Originated          :
*  Description         :  
******************************************************************************/
#include <stdio.h>
#include <netdb.h>
#include <errno.h>
#include <string.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <assert.h>

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "socket_async_interface.h"

typedef struct _accept_observer_info
{
    int socket_id;
    fp_observer_callback p_client_notify_cb;
}ACCEPT_OBSERVER_INFO;

static ACCEPT_OBSERVER_INFO g_observer_data;

 /******************************************************************************
 *
 *  Function Name : thread_handler
 *  Description   : This is the thread handler function
 *
 *  Parameters    : IN: void * : Pointer to thread argument
 *  Returns       : void *: Thread return status
 *
 *****************************************************************************/
static void * thread_handler(void * targ)
{
    int accept_socket;
    ACCEPT_OBSERVER_INFO observer_data ;
    struct sockaddr_in client_addr;
    int client_addrlen = sizeof(struct sockaddr_in);

    if(NULL != targ)
    {
        memcpy(&observer_data, (ACCEPT_OBSERVER_INFO *)targ, sizeof(ACCEPT_OBSERVER_INFO));

        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                   "thread_handler", "Received thread argument: %d", observer_data.socket_id));
        
         while(1)
        {       
            accept_socket = accept(observer_data.socket_id, (struct sockaddr *)&client_addr, &client_addrlen);  
            if(accept_socket < 0)
            {
                IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "thread_handler",
                        "accept(): errno: %d - %s", errno, strerror(errno)));
						break;
			 }
            else
            {
                IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "thread_handler",
                    "Accepted connection with client <%s:%d> on socket <%d>",
                    inet_ntoa(client_addr.sin_addr), client_addr.sin_port, accept_socket));
				if(NULL != observer_data.p_client_notify_cb)
                {
                    IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "thread_handler",
                        "Calling observer client notify callback function for accept socket id:%d", accept_socket));
                    observer_data.p_client_notify_cb(accept_socket); 
                }
            }
        }
    }
    else
    {
        IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "thread_handler","Received invalid Thread arguments..."));
    }
    pthread_exit((void *)NULL);
}

/******************************************************************************
 *
 *  Function Name : accept_async
 *  Description   : This function executes accept operation in asynchronous mode
 *
 *  Parameters    : IN: server_socket_id: Server socket ID on which accept operation
 *                      should work.
 *                  IN: fp_observer_callback: Caller's callback function handler for
 *                      new connections
 *  Changes       :
 *  Returns       : ACCEPT_ASYNC_STATUS
 *
 *****************************************************************************/
ACCEPT_ASYNC_STATUS accept_async(int server_socket_id, fp_observer_callback p_client_notify_cb)
{
    ACCEPT_ASYNC_STATUS ret_status = ACCEPT_ASYNC_OK;
    pthread_t tid;
	int retLocal;
    g_observer_data.socket_id = server_socket_id;
    g_observer_data.p_client_notify_cb = p_client_notify_cb;
    pthread_attr_t attr;
	retLocal = pthread_attr_init(&attr);
	if(retLocal ==0)
		{
		if(	pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED)==OK)
			{
			if(pthread_create(&tid, &attr, (void *)thread_handler, (void *)&g_observer_data))
				{//failure
	        IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, 
	            "accept_async", "Failed to create new thread <errno: %d - %s>",errno,strerror(errno)));       
	        ret_status = ACCEPT_ASYNC_NOT_OK;
			}
			else
				{//success
				IPDBG_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
	            "accept_async", "Successfully registered for accept()"));
				pthread_attr_destroy(&attr); 
				 ret_status = ACCEPT_ASYNC_OK;
				}
			}
		else{
			 IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, 
	            "accept_async", "Failed to make thread detachable <errno: %d - %s>",errno,strerror(errno))); 
	        ret_status = ACCEPT_ASYNC_NOT_OK;
			}
		}else 
			{
			 IPDBG_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, 
	            "accept_async", "Failed to initialize threatd attribute <errno: %d - %s>",errno,strerror(errno)));
	        ret_status = ACCEPT_ASYNC_NOT_OK;
			}
    return ret_status;
}
