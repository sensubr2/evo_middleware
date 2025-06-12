/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <string.h>
#include <unistd.h>/*sleep*/
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <RProfConnection.h>
#include <RProfLocal.h>
#include <RProfSession.h>
#include <RProfTools.h>
#include <RProfDataIO.h>
#include <RProfBufferRW.h>

static void * RProfPollerThread(void * args);
static void * RProfProfilerThread(void * args);
static rprof_session_t sessions[RPROF_MAX_CLIENTS_NB];

rprof_status RProf_Native_Init(void)
{
	pthread_t RProfPollerId;
	pthread_t RProfProfilerId;
	int status;
	
    RPROF_PRINT_DEBUG("RProf_Native_Init");
    
    RPROF_PRINT_DEBUG("RProf_Native_Init: RProf Poller Thread will be created");
    status = pthread_create(&RProfPollerId,NULL,(void *)RProfPollerThread,NULL);
    if (status != 0)
    {
    	RPROF_PRINT_ERROR("RProf_Native_Init: RProf Poller Thread creation FAILED");
        return RPROF_STATUS_EXIT;
    }    

    RPROF_PRINT_DEBUG("RProf_Native_Init: RProf Data Thread will be created");
    status = pthread_create(&RProfProfilerId,NULL,(void *)RProfProfilerThread,NULL);
    if (status != 0)
    {
    	RPROF_PRINT_ERROR("RProf_Native_Init: RProf Data Thread creation FAILED");
        return RPROF_STATUS_EXIT;
    }
        
	RPROF_PRINT_INFO("RProf_Native_Init: SUCCESS ");
    return RPROF_STATUS_OK;
}

/*
int main(int argc,char ** args)
{
	RProf_Native_Init();
	while(1)
	{
		sleep(10000);
	}
}
*/

static rprof_session_t * getFreeSession(void)
{
	int i=0;
	for(;i<RPROF_MAX_CLIENTS_NB;i++)
	{
		if(sessions[i].sessionStatus == 0)
		{
			sessions[i].sessionStatus = 1;
			return &sessions[i];
		}
	}
	return NULL;
}

static void * RProfPollerThread(void * args)
{
	const int optval = 1;
    int PollSocket = -1;
    struct sockaddr_in addr;
    unsigned char answerBuffer[21],*ptr = &answerBuffer[0],*valPosition;
    int answerLen;

    (void) args;

    memset(&addr,0,sizeof(addr));
    
    {
    	/*Fill the answer*/    	
    	int val=RPROF_SESSION_getSessionNb();
    	int max = RPROF_MAX_CLIENTS_NB;
        short len = strlen(RPROF_VERSION);
        
        RPROF_BUFFER_WRITE_VALUE16(ptr, len);
        strcpy((char*)ptr, RPROF_VERSION);
        ptr += len;
        
        valPosition = ptr;
        
        RPROF_BUFFER_WRITE_VALUE32(ptr, val);
        RPROF_BUFFER_WRITE_VALUE32(ptr, max);
        answerLen = 4+4+2+len;
        
		/********For debug need********/ 
		int i=0;
		RPROF_PRINT_DEBUG(" RProfPollerThread versionLen %d  version %s users %d max %d",len,RPROF_VERSION,val,max );
		for(;i<answerLen;i++)
		{
			RPROF_PRINT_DEBUG("RProfPollerThread [%d] ",answerBuffer[i]);
		}
		RPROF_PRINT_DEBUG("\n");

		/*******************************/	
    }
	
    RPROF_PRINT_DEBUG("RProfPollerThread: socket will be created");
	PollSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (PollSocket < 0)
    {
    	RPROF_PRINT_ERROR("RProfPollerThread ERROR: failed to create socket");
        goto return_poller;
    }

    RPROF_PRINT_DEBUG("RProfPollerThread: setsockopt will be set");
    if (setsockopt(PollSocket, SOL_SOCKET, SO_REUSEADDR, (void *) &optval, 4) < 0)
    {
    	RPROF_PRINT_ERROR("RProf Poller Thread ERROR: failed to set socket option : SO_REUSEADDR");
        goto return_poller;
    }

    addr.sin_family = AF_INET;
    addr.sin_port =  htons(RPROF_POLL_SOCKET_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    RPROF_PRINT_DEBUG("RProfPollerThread: gonna bind to port %d", RPROF_POLL_SOCKET_PORT);
    if ((bind(PollSocket, (struct sockaddr *) &addr, sizeof(addr))) < 0)
    {
    	RPROF_PRINT_ERROR("RProfPollerThread ERROR: failed to bind to port %d", RPROF_POLL_SOCKET_PORT);
        goto return_poller;
    }

    while (1)
    {
        struct sockaddr_in from;
        char buffer[10];
        unsigned int socklen = sizeof(from);
        
        memset(&from,0,sizeof(from));

        RPROF_PRINT_DEBUG("RProfPollerThread: gonna recvfrom");

        if (recvfrom(PollSocket, buffer, 10, 0, (struct sockaddr *) &from, &socklen) >= 0)
        {
        	int val=RPROF_SESSION_getSessionNb();
        	RPROF_BUFFER_WRITE_VALUE32(valPosition, val);
            valPosition=valPosition-4;

            if (!strncmp(buffer, "polling", 7))
            {
            	sendto(PollSocket, answerBuffer, answerLen, 0/*regular vanilla*/, (struct sockaddr *) &from, socklen);
            }
            else if (!strncmp(buffer, "discovery", 9))
            {
                sendto(PollSocket, answerBuffer, answerLen, 0, (struct sockaddr *) &from, socklen);
            }
        }
        else
        {
        	RPROF_PRINT_ERROR("RProfPollerThread ERROR: failed recvfrom");
            goto return_poller;
        }
    }
    
return_poller:
	if(PollSocket > 0)
	{
		close(PollSocket);
	}
    RPROF_PRINT_ERROR("RProfPollerThread ERROR: Thread Exit Close Socket ");
    return NULL;
}

static void * RProfProfilerThread(void * args)
{
	const int optval = 1;
    int ServerSocket = -1;
	int ProfSocket = -1;
    struct sockaddr_in addr ;
    unsigned int socklen = sizeof(addr);
    
    (void) args;

    memset(&addr,0,sizeof(addr));

    RPROF_PRINT_DEBUG("RProfProfilerThread: socket will be created");
    ServerSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (ServerSocket < 0)
    {
        RPROF_PRINT_ERROR("RProfProfilerThread ERROR: failed to create socket");
        goto return_profiler;
    }

    RPROF_PRINT_DEBUG("RProfProfilerThread: setsockopt will be set");
    if (setsockopt(ServerSocket, SOL_SOCKET, SO_REUSEADDR, (void *) &optval, 4) < 0)
    {
    	RPROF_PRINT_ERROR("RProfProfilerThread ERROR: failed to set socket option : SO_REUSEADDR");
        goto return_profiler;
    }

    addr.sin_family = AF_INET;
    addr.sin_port =  htons(RPROF_DATA_SOCKET_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    RPROF_PRINT_DEBUG("RProfProfilerThread: gonna bind to port %d", RPROF_DATA_SOCKET_PORT);
    if ((bind(ServerSocket, (struct sockaddr *) & addr, sizeof(addr))) < 0)
    {
    	RPROF_PRINT_ERROR("RProfProfilerThread ERROR: failed to bind to port %d", RPROF_DATA_SOCKET_PORT);
        goto return_profiler;
    }
    
	
	RPROF_PRINT_INFO("RProfProfilerThread: gonna listen on port %d", RPROF_DATA_SOCKET_PORT);
	if (listen(ServerSocket, 1) < 0)
	{
		RPROF_PRINT_ERROR("RProfProfilerThread ERROR: listen error");
		goto return_profiler;
	}

    while (1)
    {
    	rprof_session_status_t status;
    	rprof_session_t *session;
    	unsigned char statusbuffer[4],*statusPtr = &statusbuffer[0];
    	
    	RPROF_PRINT_INFO("RProfProfilerThread: gonna accept");
        ProfSocket = accept(ServerSocket, (struct sockaddr*) &addr, &socklen);
        if (ProfSocket < 0)
        {
        	RPROF_PRINT_ERROR("RProfProfilerThread ERROR: accept failed");
            goto return_profiler;
        }
        RPROF_PRINT_INFO("RProfProfilerThread: Accept Success, fd = %d", ProfSocket);
        
        session = getFreeSession();
        if(session == NULL)
        {
    		RPROF_PRINT_ERROR(" RProfProfilerThread ERROR: getFreeSession error");
    		status = RPROF_SESSION_CREATION_REFUSED_MAX_REACHED;
    		goto return_switch;
        }

        (*session).inputID = RPROF_INPUT_SOCKET;
        (*session).outputID = RPROF_OUTPUT_SOCKET;

        (*session).input.socket = ProfSocket;
        (*session).output.socket = ProfSocket;
        
        (*session).cbk = RProfSessionCallback;
        
        status = RPROF_SESSION_CreateRProfProfiler(session,RPROF_SESSION_NO_WAIT);
        
    	RPROF_BUFFER_WRITE_VALUE32(statusPtr, status);
    	
        RProf_writeFully(RPROF_OUTPUT_SOCKET,&ProfSocket,(char *)statusbuffer,4);
        
return_switch:
        switch(status)
        {
    	
        case RPROF_SESSION_CREATION_OK:
        	break;
        	
        case RPROF_SESSION_CREATION_FAILED:
        	goto return_profiler;
        	break;

        case RPROF_SESSION_CREATION_REFUSED_MAX_REACHED:
        	RPROF_PRINT_DEBUG("RProfProfilerThread RPROF_SESSION_CREATION_REFUSED_MAX_REACHED closing ProfSocket");
    		close(ProfSocket);
        	break;
        }
        
    }
    
return_profiler:
	if(ProfSocket > 0)
	{
    	RPROF_PRINT_ERROR("RProfProfilerThread closing ProfSocket");
		close(ProfSocket);
	}

    if(ServerSocket > 0)
    {
    	RPROF_PRINT_ERROR("RProfProfilerThread closing ServerSocket");
        close(ServerSocket);
    }
    RPROF_PRINT_ERROR("RProfProfilerThread ERROR: Thread Exit ");
    return NULL;
}

void RProfSessionCallback(void *args,int id)
{
	if (id == RPROF_SESSION_CLOSED)
	{
		rprof_session_t * session = (rprof_session_t*)(args);
		session->sessionStatus = 0;

		if(session->output.socket > 0)
		{
			close(session->output.socket);
		}
		if((session->output.socket != session->input.socket) && (session->input.socket > 0))
		{
			close(session->input.socket);
		}
	}
}

#endif
