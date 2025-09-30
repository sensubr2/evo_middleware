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
*  File Name           :  rtspeng.c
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
#ifndef RTSP_OS_H
#define RTSP_OS_H

#ifdef RTSP_CDI
#include <pthread.h>
#include <mqueue.h>
#include <semaphore.h>
#include <fcntl.h>
#endif

#ifdef RTSP_HDI
#include <stdlib.h>

typedef int pthread_t;
typedef int pthread_attr_t;
typedef uint32_t mqd_t;
struct mq_attr
{
int dummy;
};
typedef uint32_t sem_t;
#define O_RDWR 0x02
#define O_CREAT 0x200
#endif

typedef void *(*RTSP_THREAD)(void*);
typedef uint32_t mode_t;

#define RTSP_MAX_MESSAGE  (10)
/* CQ587507: Increasing the RTSP_MAX_MESSAGE_SIZE to 260 Bytes, 
256Bytes for message and 4Bytes for event */
#define RTSP_EVENT_SIZE (4)
#define RTSP_MAX_MESSAGE_SIZE (OS_MAX_PAYLOAD_SIZE + RTSP_EVENT_SIZE)
#define RTSP_THREAD_PRIORITY  (158)
#define RTSP_STACK_SIZE (8192)
#define RTSP_EVENT_Q_SIZE (10)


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

int32_t RTSPThreadCreate(pthread_t *thread, const pthread_attr_t *attr,RTSP_THREAD rtsp_thread, void *arg);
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
mqd_t RTSPMessageQueueCreate (const char *name, int oflag, mode_t mode,struct mq_attr attr);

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
sem_t * RTSPSemaphoreCreate (const char *name, int oflag,mode_t mode,unsigned int value);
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
int32_t RTSPMessageQueuePost (mqd_t mqdes, const char *msg_ptr, size_t msg_len,unsigned int msg_prio);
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

int32_t RTSPMessageQueuePend (mqd_t mqdes, char *msg_ptr, size_t msg_len,unsigned int *msg_prio);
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
int32_t RTSPSemaphoreWait (sem_t * sem);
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

int32_t RTSPSemaphoreRelease (sem_t * sem);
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

void * RTSPMalloc(uint32_t size);

/*******************************************************************************
 *
 *  Function Name : RTSPFree
 *  Description   : This function will free memory created by RTSPMalloc.
 *                       Implementation is platform dependent.
 *                        
 *                  
 *  Parameters    : see free
 *  Changes       :
 *  Returns       : 0 success.
 *    
 ******************************************************************************/
void RTSPFree(void * ptr);


uint16_t NDSRtspAuthenticateUser(AUTHORISE_DATA * auth_data);


#endif /* RTSP_OS_H */
















