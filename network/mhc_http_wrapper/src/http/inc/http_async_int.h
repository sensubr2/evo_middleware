/*
 * Copyright (c) NDS Limited 2005-20010
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _HTTP_ASYNC_INT_H
#define _HTTP_ASYNC_INT_H

#include <http_api_int.h>
#include <http_api_async.h>
#include <systemitc_api.h>
#include "ucos.h"
#include <http_scheduler.h>
#include <curl/curl.h>


/****************************** #defines  ******************************/
/* Maximum number of parallel downloads in the same queue */

/* BEGIN_IRIS_ENABLE_HTTP */
/* PURPOSE: To support IRIS Reporting. */
#ifdef IRIS_ENABLE_HTTP
#define HTTP_ASYNC_MAX_DOWNLOAD_NB 42U
/* END_IRIS_ENABLE_HTTP */
#else
#define HTTP_ASYNC_MAX_DOWNLOAD_NB 10U
#endif

/* Memory */
#define SYSCONFIG_HTTP_ASYNC_POOL_PREFIX    "HTTP_ASYNC_POOL"
/* Thread (prefix to find in config file for name, priority, stack size) */
#define HTTP_ASYNC_THREAD                   "HTTP_ASYNC_THREAD"

/************************** type definitions ***************************/

/* Enum defining the itc events */
typedef enum HTTP_ASYNC_ITC_event
{
    HTTP_ASYNC_ITC_EVENT_UNDEF      = 0,
    HTTP_ASYNC_ITC_EVENT_PERFORM,
    HTTP_ASYNC_ITC_EVENT_ENCRYPTING,
    HTTP_ASYNC_ITC_EVENT_ENCRYPTED,
    HTTP_ASYNC_ITC_EVENT_DECRYPTING,
    HTTP_ASYNC_ITC_EVENT_DECRYPTED,
    HTTP_ASYNC_ITC_EVENT_RESET,
    HTTP_ASYNC_ITC_EVENT_RESET_AND_CLOSE,
    HTTP_ASYNC_ITC_EVENT_STOP,
    HTTP_ASYNC_ITC_EVENT_INTERNAL_RESET_AND_CLOSE,
    HTTP_ASYNC_ITC_EVENT_LAST_VALUE
} HTTP_ASYNC_ITC_event_t;

/* Enum defining the state of a request */
typedef enum HTTP_ASYNC_state
{
    HTTP_ASYNC_STATE_UNDEF = 0,
    HTTP_ASYNC_STATE_IDLE,
    HTTP_ASYNC_STATE_PENDING,
    HTTP_ASYNC_STATE_CREATING_SAC,
    HTTP_ASYNC_STATE_ENCRYPTING,
    HTTP_ASYNC_STATE_ENCRYPTED,
    HTTP_ASYNC_STATE_ACTIVE,
    HTTP_ASYNC_STATE_DECRYPTING,
    HTTP_ASYNC_STATE_DECRYPTED,
    HTTP_ASYNC_STATE_CANCELED,
    HTTP_ASYNC_STATE_LAST_VALUE
} HTTP_ASYNC_state_t;

typedef struct downloadElem
{
   HTTP_API_Handle_t *sessionHandle;                       /* CURL easy handle */
   HTTP_API_ASYNC_NotificationCB_t httpAsyncCB;            /* User Callback */
   void *userData;                                         /* User data passed to the callback */
   HTTP_ASYNC_state_t state;                               /* State of the download */
   bool isCanceledInternal;                                /* Was the download canceled by user or internally: used for notification */
   bool isSAC;                                             /* Is the download using SAC  ? */
   bool isEncryptingDecrypting;                            /* Is the current download being encrypted or decrypted ? It is not used in case of multipart. It is not pertinent if SAC is not used. */
   bool isMultipart;                                       /* Is the current download performed in multipart ? It is not pertinent if SAC is not used. */
   void * sac_handle;                                      /* A pointer to the SAC Handle. NULL if SAC is not used. */
   SYSTEM_STATUS original_status;                          /* Original status  */
   HTTP_API_ASYNC_Event_t post_process_event;              /* Needed to save the event chosen after termination of the download. */
   SYSTEM_STATUS post_process_status;                      /* Needed to save the status chosen after termination of the download. */

}downloadElem_t;


typedef struct HTTP_ASYNC_ITC_msg
{
   HTTP_API_Handle_t *sessionHandle;                       /* HTTP API Session Handle used to identify a download */
   SYSTEM_STATUS status;                                   /* SYSTEM_STATUS : used for VGC API return status */
   void * multipart_data;                                  /* A pointer to a mutlipart data struct. Only used the case the download is using multipart */
   void * sac_handle;                                      /* A pointer to a sac handle */

}HTTP_ASYNC_ITC_msg_t;


typedef struct _HTTP_ASYNC_Handle
{
    SYSTEMUTIL_THR_Mutex_t http_mutex;                      /* Protect queue handle */
    sem_t http_sem;                                         /* Used to terminate both threads */
    sem_t http_reset_sem;                                   /* Used to block worker thread while encoding thread is resetting */
    bool  queue_stopped;                                    /* No more ITC Event must be processed */
    bool encodingThreadStarted;                             /* Is the encoding thread started */
    int runningHandles;                                     /* Number of running handles */
    CURLM *multiHandle;                                     /* CURL multi handle */
    downloadElem_t dlwTab[HTTP_ASYNC_MAX_DOWNLOAD_NB];      /* Keep download information */
    SYSTEMITC_API_QUEUE itc_worker;                         /* ITC queue of the scheduler*/
    SYSTEMITC_API_QUEUE itc_encoding;                       /* ITC queue of encryption/decryption thread */
    SYSTEMUTIL_THR_Thread_t encoding_thread;                /* Encoding thread */
    SYSTEM_STATUS queue_handle_status;                      /* Has a critical error occured ? */

    void *shared_thread;
    bool perform_launched;

    uint32_t inactivity_timer_value;                        /*keep the value for the inactivity timer if it is customizable per client*/

    http_scheduler_alarm_id inactivity_alarm_id;
    http_scheduler_alarm_id heartbeat_alarm_id;             /* Make sure the opensource is called on a regular basis to handle internal timeouts */
    sem_t async_handle_sem;

    bool valid;
}HTTP_ASYNC_Handle_t;

/****************** Thread Pool Types ***********************/

typedef struct _HTTP_ASYNC_MultiClientsThread
{
	http_scheduler_handle_t * sched_hdl;                    /* One scheduler handle per thread */
	bool thread_created;

	SYSTEMUTIL_THR_Thread_t http_thread;                    /* Worker thread */
	uint32_t http_workerID;                                 /* Worker thread ID */

	uint8_t http_clients_number;                            /* The number of API clients associated with the thread */
	HTTP_ASYNC_Handle_t **queueHandles;
	uint32_t priority;
	HTTP_API_ASYNC_QueueMode_t queue_mode;
} HTTP_ASYNC_MultiClientsThread_t;

typedef struct _HTTP_ASYNC_ThreadPool
{
	SYSTEMUTIL_THR_Mutex_t access_mutex;
	uint8_t http_threads_number;

	HTTP_ASYNC_MultiClientsThread_t *shared_threads;

} HTTP_ASYNC_ThreadPool_t;

extern HTTP_ASYNC_ThreadPool_t gThreadPool;


/****************************** #Macros  ******************************/

#define HTTP_ASYNC_MutexCreate(HANDLE)   SYSTEMUTIL_THR_MutexInit(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_mutex, NULL, gHTTP_ASYNC_SUCtx)

#define HTTP_ASYNC_MutexDestroy(HANDLE)  SYSTEMUTIL_THR_MutexDestroy(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_mutex)

#define HTTP_ASYNC_MutexLock(HANDLE)   (void)SYSTEMUTIL_THR_MutexLock(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_mutex)

#define HTTP_ASYNC_MutexUnlock(HANDLE)  (void)SYSTEMUTIL_THR_MutexUnlock(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_mutex)

#define HTTP_ASYNC_SemInit(HANDLE)    ((sem_init(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_sem, 0, 0U) != 0)? HTTP_API_E_INTERNAL_ERROR : HTTP_API_E_OK)

#define HTTP_ASYNC_SemDestroy(HANDLE)    ((sem_destroy(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_sem) != 0)? HTTP_API_E_INTERNAL_ERROR : HTTP_API_E_OK)

#define HTTP_ASYNC_SemWait(HANDLE)    (void)sem_wait(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_sem)

#define HTTP_ASYNC_SemPost(HANDLE)    (void)sem_post(&((HTTP_ASYNC_Handle_t*)(HANDLE))->http_sem)


/************************** public functions ***************************/

void HTTP_ASYNC_SetDownloadState(HTTP_ASYNC_Handle_t *queueHandle, HTTP_ASYNC_state_t state);

downloadElem_t *HTTP_ASYNC_FindElem(HTTP_ASYNC_Handle_t *queueHandle, const HTTP_API_Handle_t *sessionHandle);

SYSTEM_STATUS HTTP_ASYNC_DestroyWorker(HTTP_ASYNC_Handle_t *queueHandle);

void HTTP_ASYNC_FreeQueue(HTTP_ASYNC_Handle_t *queueHandle);

SYSTEM_STATUS HTTP_ASYNC_DeleteAlarms(HTTP_ASYNC_Handle_t *l_queueHandle);

SYSTEM_STATUS HTTP_ASYNC_Scheduler_Term(HTTP_ASYNC_Handle_t *l_queueHandle, bool deleteWorkerReadFD);

void HTTP_ASYNC_AddQueueHandleToThread(HTTP_ASYNC_MultiClientsThread_t *shared_thread, HTTP_ASYNC_Handle_t *queue_handle);

void HTTP_ASYNC_RemoveQueueHandleFromThread(HTTP_ASYNC_Handle_t *queue_handle);

void HTTP_ASYNC_GetInactivityTimeoutValue(HTTP_ASYNC_Handle_t *queue_handle,uint32_t *inactivity_timer_value);

extern int HTTP_ASYNC_IsInitialized(void);

#endif                          /* _HTTP_ASYNC_INT_H */
