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

#include <pthread.h>
#include <semaphore.h>

#include <RProfLocal.h>
#include <RProfTools.h>
#include <RProfCaps.h>
#include <RProfTLV.h>
#include <RProfMemory.h>
#include <RProfSession.h>


static int sessionNb = 0;
static pthread_mutex_t session_mutex;
static sem_t session_sem;
static char init = 0;

void * RProfSession(void * args);

static rprof_status RPROF_SESSION_waitFree(void)
{
	if(sem_wait(&session_sem)!= 0)
	{
		RPROF_PRINT_ERROR(" RPROF_SESSION_CreateRProfProfiler ERROR SEM WAIT");
		return RPROF_STATUS_EXIT;
	}
	return RPROF_STATUS_OK;
}

rprof_session_status_t RPROF_SESSION_CreateRProfProfiler(rprof_session_t *session,rprof_session_create_mode_t flag)
{	rprof_status status;

	if(init == 0)
	{	
		pthread_mutex_lock(&session_mutex);
		
		if(sem_init(&session_sem, 0/*inter threads in one process*/, RPROF_MAX_CLIENTS_NB) != 0)
		{
			RPROF_PRINT_ERROR(" RPROF_SESSION_CreateRProfProfiler ERROR SEM CREATE");
			pthread_mutex_unlock(&session_mutex);
			return RPROF_SESSION_CREATION_FAILED;
		}
		pthread_mutex_unlock(&session_mutex);
		RPROF_PRINT_DEBUG(" RPROF_SESSION_CreateRProfProfiler SEM CREATED");
		
		init = 1;
	}
	
	if(flag == RPROF_SESSION_WAIT)
	{
		status = RPROF_SESSION_waitFree();
		if(status != RPROF_STATUS_OK)
		{
			return status;
		}
	}

	if (sessionNb < RPROF_MAX_CLIENTS_NB)
	{
		pthread_t RProfSessionId;

		if (pthread_create(&RProfSessionId,NULL,(void *)RProfSession,session) != 0)
		{
			RPROF_PRINT_ERROR("CreateRProfSessionThread:Session Thread creation FAILED");
			return RPROF_SESSION_CREATION_FAILED;
		}
		pthread_mutex_lock(&session_mutex);
		sessionNb++;
		pthread_mutex_unlock(&session_mutex);
		return RPROF_SESSION_CREATION_OK;
	}
	
	RPROF_PRINT_ERROR("CreateRProfSessionThread:Session Thread creation REFUSED -> MAX reached");
	return RPROF_SESSION_CREATION_REFUSED_MAX_REACHED;
}

void * RProfSession(void * args)
{
	char sendbuffer[RPROF_MAX_BUFFER_SIZE];
	char recbuffer[RPROF_MAX_BUFFER_SIZE];

	rprof_session_t * session = (rprof_session_t*)(args);
	session->buffer.sendbuffer = sendbuffer;
	session->buffer.recbuffer = recbuffer;


	while (1)
	{
		short type;
		short length;

		if (RProf_readTLV(session,&type,&length) == RPROF_STATUS_EXIT)
		{
			RPROF_PRINT_ERROR(" RProfSession ERROR RProf_readTLV received");
			goto return_session;
		}

		RPROF_PRINT_INFO(" RProfSession MSG received [session %p] [type %d] [length %d]",session,type,length);

		switch (type)
		{		
		case RPROF_CAPS_MSG_ID:
			if(RPROF_CAPS_get(session) == RPROF_STATUS_EXIT)
			{
				RPROF_PRINT_ERROR("RProf ERROR RPROF_CAPS_get");
				goto return_session;
			}				
			break;
			
		case RPROF_MEMORY_FIELDS_ID:
			if(RPROF_MEMORY_getFields(session) == RPROF_STATUS_EXIT)
			{
				RPROF_PRINT_ERROR("RProf ERROR RPROF_MEMORY_getFields");
				goto return_session;
			}				
			break;
			
		case RPROF_MEMORY_MSG_ID:
			if(RPROF_MEMORY_get(session) == RPROF_STATUS_EXIT)
			{
				RPROF_PRINT_ERROR("RProf ERROR RPROF_MEMORY_get");
				goto return_session;
			}				
			break;
			
		case RPROF_MEMORY_KEY_ID:
			if(RPROF_MEMORY_getKey(session) == RPROF_STATUS_EXIT)
			{
				RPROF_PRINT_ERROR("RProf ERROR RPROF_MEMORY_getKey");
				goto return_session;
			}				
			break;
		}
		
	}

return_session:
	pthread_mutex_lock(&session_mutex);
	sessionNb--;
	pthread_mutex_unlock(&session_mutex);
	
	RPROF_PRINT_INFO(" RProfSession Session Freed");
	
	if(sem_post(&session_sem)!= 0)
	{
		RPROF_PRINT_ERROR(" RProfSession ERROR SEM POST");
	}
	
	if(session->cbk != NULL)
		session->cbk(args,RPROF_SESSION_CLOSED);
	
	return NULL;
};

int RPROF_SESSION_getSessionNb(void)
{
	return sessionNb;
}

#endif
