/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           :  rtsps.c
*  Author              :  Mohammed Nazeel
*  Originated          :  
*
*  Description         : The rtsp os support module.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "ucos.h"
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspos.h"
#include "rtspdef.h"

#define RTSP_TASK_ID    200

static uint32_t rtsp_stack [RTSP_STACK_SIZE];
static void *rtsp_ev_queue[RTSP_EVENT_Q_SIZE];
OS_EVENT*RTSP_EV_QUEUE;
OS_EVENT * rtsp_sem[MAX_NO_OF_SESSIONS]={0};

/*ULive01139207*/
#ifdef NDS_CA
uint16_t Nds_Authenticate(char * nonce, char * username, char * response) ;
#endif
void RTSP_Ucos_Task(void * data);
RTSP_THREAD thread_posix;

/*******************************************************************************
 *
 *  Important Note : This wrapper is implemented for metro. This see ucos as OS though
 *  underlying layer is linux. Hence UCOS api's used in this wrapper. This will be modified
 *                  
 *  
 *  
 *  
 *    
 ******************************************************************************/ 
/*******************************************************************************
 *
 *  Function Name : RTSPThreadCreate
 *  Description   : This function will create a thread on which RTSP will run. 
 *                        The api is loosely based on posix.  Implementation is platform
 *                        dependent.
 *                  
 *  Parameters    : see   pthreadcreate_t
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
 
int32_t RTSPThreadCreate(pthread_t *thread, const pthread_attr_t *attr,
    RTSP_THREAD rtsp_thread, void *arg)

{
	thread_posix=rtsp_thread;
	if(OSAddTask(RTSP_Ucos_Task,RTSP_THREAD_PRIORITY, (ULONG)rtsp_stack,RTSP_STACK_SIZE ))
		{
			return RTSP_ERR_OS_ERR;
		}
	else
		{
			return RTSP_ERR_OK;
		}

}

/*******************************************************************************
 *
 *  Function Name : RTSPMessageQueueCreate
 *  Description   : This function will create a message Queue on which RTSP will send and 
 *                        recieve messages. The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see mq_create
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
 
mqd_t RTSPMessageQueueCreate (const char *name, int oflag, mode_t mode,struct mq_attr attr)
{
	uint16_t status=RTSP_ERR_OK;
	RTSP_EV_QUEUE= OSQCreate(rtsp_ev_queue, RTSP_EVENT_Q_SIZE);
	if(RTSP_EV_QUEUE)
		{
			return (uint32_t)RTSP_EV_QUEUE;
		}
	else
		{
			return -1;
		}
	return status;
	
}

/*******************************************************************************
 *
 *  Function Name : RTSPSemaphoreCreate
 *  Description   : This function will create a semaphore which RTSP will use for synchronization
 *                        and sharing resources.The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see sem_create
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/

sem_t * RTSPSemaphoreCreate (const char *name, int oflag,mode_t mode,unsigned int value)
{
	OS_EVENT *temp=NULL;
	temp=OSSemCreate(value);
	if(temp)
		{
			return (sem_t *)temp;
		}

	else
		{
		      return NULL;
		}

}

/*******************************************************************************
 *
 *  Function Name : RTSPMessageQueuePost
 *  Description   : This function will post a message on the message queue. 
 *                       The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see mq_send
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/

int32_t RTSPMessageQueuePost (mqd_t mqdes, const char *msg_ptr, size_t msg_len,unsigned int msg_prio)
{

	uint32_t event;
	memcpy((void *)&event,(const void *)msg_ptr,sizeof(uint32_t));

	if(OSQEasyPost((void *)(msg_ptr+sizeof(uint32_t)), (uint8_t)(msg_len-sizeof(uint32_t)), (OS_EVENT *) mqdes, OSGetTaskID(), RTSP_TASK_ID, event))
		{
		  	return RTSP_ERR_OS_ERR;
		}
	else
		{
			return RTSP_ERR_OK;
		}

}

/*******************************************************************************
 *
 *  Function Name : RTSPMessageQueuePend
 *  Description   : This function will pend on the message queue untill a message is recieved or timeout. 
 *                       The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see mq_recieve
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/

int32_t RTSPMessageQueuePend (mqd_t mqdes, char *msg_ptr, size_t msg_len,unsigned int *msg_prio)
{

	uint16_t status=0;
	ULONG event=0;
	uint16_t mess_size;
	status=OSQPendPayload((OS_EVENT *) mqdes, (uint32_t*)&event, (OS_PAYLOAD *) (msg_ptr+sizeof(uint32_t)),(uint16_t *) &mess_size,0);
	if(status==OS_TIMEOUT)
		{
			return RTSP_ERR_REQ_TIMED_OUT;
		}
	else
		{
			memcpy((void *)msg_ptr,(const void *)&event,sizeof(uint32_t));
			return status;
		}
	
}

/*******************************************************************************
 *
 *  Function Name : RTSPSemaphoreWait
 *  Description   : This function will wait for a semaphore.
 *                       The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see sem_wait
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
 
int32_t RTSPSemaphoreWait (sem_t * sem)
{

	uint8_t err;
	OSSemPend((OS_EVENT *) sem, 0, &err);
	if(err)
		{
			return -1;
		}
	else
		{
			return err;
		}

}


int32_t RTSPSemaphoreRelease (sem_t * sem)
{

	uint16_t status;
	status=OSSemPost((OS_EVENT *)sem);
	if(status)
		{
			return -1;
		}
	else
		{
			return 0;
		}
	
}

/*******************************************************************************
 *
 *  Function Name : RTSPSemaphoreRelease
 *  Description   : This function will release a semaphore.
 *                       The api is based on posix. Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see sem_release
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
void * RTSPMalloc(uint32_t size)
{

	return malloc(size);
	
}

/*******************************************************************************
 *
 *  Function Name : RTSPMalloc
 *  Description   : This function will allocate memory as per size.
 *                       Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see malloc
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
void RTSPFree(void * ptr)
{

   free(ptr);
   
}

/*******************************************************************************
 *
 *  Function Name : RTSP_Ucos_Task
 *  Description   : This function will run inside the posix thread as ucos thread.
 *                       
 *                        
 *                  
 *  Parameters    : void * data
 *  Changes       :
 *  Returns       : never.
 *    
 ******************************************************************************/

void RTSP_Ucos_Task(void * data)
{

data=NULL;
thread_posix(data);

}


/*******************************************************************************
 *
 *  Function Name : NDSRtspAuthenticateUser
 *  Description   : This function will query verifier for authorisation.
 *                       
 *                        
 *                  
 *  Parameters    : AUTHORISE_DATA * auth_data
 *  Changes       :
 *  Returns       : status .
 *    
 ******************************************************************************/

uint16_t NDSRtspAuthenticateUser(AUTHORISE_DATA * auth_data)
{
#ifdef NDS_CA
return Nds_Authenticate(auth_data->nonce, auth_data->username,auth_data->response);
#else
return 0;
#endif
}




