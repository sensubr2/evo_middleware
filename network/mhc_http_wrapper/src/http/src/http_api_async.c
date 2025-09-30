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

#include <string.h>

#include <memman_api.h>
#include <systemutil_ctx.h>
#include <systemutil_dlist.h>

#include <http_dbg.h>
#include <http_async_int.h>
#include <http_api_int.h>
#include <http_async_ext.h>
#include <http_async_thr.h>
#ifdef USE_HTTP_SAC
#include <http_sac.h>
#endif


/************************* external variables **************************/

#if 0
extern CURLSH* gHttp_shared_dns_n_cookie_cache_handle;
#endif

extern void *HTTP_ASYNC_WorkerThreadMain(void *args);

extern void HTTP_ASYNC_ITC_Event_Handler(http_scheduler_handle_t *sched_hdl,
                                         void *user_ctx,
                                         int fd,
                                         unsigned short unused_event);


/************************** static variables ***************************/

static uint32_t sHTTP_ASYNC_WorkerID = 0U;

static int32_t gHttpAsyncIsInitialized = 0;

static SYSTEMUTIL_THR_Mutex_t gHTTP_ASYNC_InitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER; /* need to be initialised */




/************************** static functions ***************************/

static SYSTEM_STATUS HTTP_ASYNC_ThreadCreate(HTTP_ASYNC_MultiClientsThread_t *sharedThread, uint32_t priority);

static downloadElem_t *HTTP_ASYNC_FindEmptyElem(HTTP_ASYNC_Handle_t *queueHandle);

static SYSTEM_STATUS HTTP_ASYNC_Scheduler_Init(HTTP_ASYNC_Handle_t *l_queueHandle);

static SYSTEM_STATUS HTTP_ASYNC_InternalResetQueue(HTTP_ASYNC_Handle_t *queueHandle);

static SYSTEM_STATUS HTTP_ASYNC_SwitchQueueToSeparateThread(HTTP_ASYNC_Handle_t *queue_handle);

static SYSTEM_STATUS HTTP_ASYNC_ThreadCreate(HTTP_ASYNC_MultiClientsThread_t *sharedThread, uint32_t priority)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    char l_thr_name[SYSTEMUTIL_THR_MAX_NAME_SIZE] = {0};

    DBG_ENTER(("HTTP_ASYNC_ThreadCreate"));

    l_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile ( /* SYSTEMUTIL thread     */  &sharedThread->http_thread,
                                                              /* HTTP config file      */  SYSCONFIG_HTTP_FILENAME,
                                                              /* prefix in config file */  HTTP_ASYNC_THREAD);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed: status = %#x",l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_THR_SetDetachState (&sharedThread->http_thread, SYSTEMUTIL_THR_STATE_JOINABLE);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_SetDetachState failed: status = %#x",l_status));
        goto error;
    }

    l_status = SYSTEMUTIL_THR_SetPriority (&sharedThread->http_thread, priority);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_SetPriority failed: status = %#x",l_status));
        goto error;
    }

    sprintf(l_thr_name,"HTTP_ASYNC_Worker_%u", sharedThread->http_workerID);

    l_status = SYSTEMUTIL_THR_Create(/* thread             */ &sharedThread->http_thread,
                                     /* thread name        */ l_thr_name,
                                     /* start routine      */ HTTP_ASYNC_WorkerThreadMain,
                                     /* routine arguments  */ (void *)sharedThread,
                                     /* SYSTEMUTIL_Context */ gHTTP_ASYNC_SUCtx);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        DBG_PRINT_E(("SYSTEMUTIL_THR_Create failed: status = %#x",l_status));
        /* goto error; */
    }

error:
    DBG_RETURN(("HTTP_ASYNC_ThreadCreate"), l_status);
}


/* This function is NOT thread safe. Should be called with mutex locked. */
static downloadElem_t *HTTP_ASYNC_FindEmptyElem(HTTP_ASYNC_Handle_t *queueHandle)
{
    downloadElem_t *l_elem = NULL;
    uint32_t i = 0U;
    HTTP_ASYNC_state_t l_state = HTTP_ASYNC_STATE_UNDEF;

    DBG_ENTER(("HTTP_ASYNC_FindEmptyElem"));

    for (i = 0U; i < HTTP_ASYNC_MAX_DOWNLOAD_NB; i++)
    {
        l_state = ((queueHandle->dlwTab)[i]).state;
        if (l_state == HTTP_ASYNC_STATE_IDLE)
        {
            l_elem = &((queueHandle->dlwTab)[i]);
            break;
        }
    }
    DBG_RETURN(("HTTP_ASYNC_FindEmptyElem"), l_elem);
}

static SYSTEM_STATUS HTTP_ASYNC_Scheduler_Init(HTTP_ASYNC_Handle_t *l_queueHandle)
{
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   HTTP_ASYNC_MultiClientsThread_t *shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread);
   int l_read_fd = -1;

   DBG_ENTER(("HTTP_ASYNC_Scheduler_Init"));

   /* Init SYSTEMITC */
   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_Init())))
   {
      DBG_PRINT_F(("SYSTEMITC_API_Init failed (status = %#x)",l_status));
   }
   /* Create ITC queue */
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_CreateEventQueue(&l_queueHandle->itc_worker))))
   {
      DBG_PRINT_F(("SYSTEMITC_API_CreateEventQueue failed (status = %#x)",l_status));
   }
   else if(NULL == shared_thread->sched_hdl)
   {
	   /* Create a scheduler instance */
	   if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_create(&gHTTP_ASYNC_SUCtx,
										   &(shared_thread->sched_hdl)))))
	   {
		   DBG_PRINT_F(("Cannot create scheduler: status = %#x",l_status));

		   if(l_status != HTTP_API_E_OUT_OF_MEMORY)
		   {
		      /* Try to destroy scheduler insstance */
		      (void)http_scheduler_destroy(shared_thread->sched_hdl);
		   }
		   shared_thread->sched_hdl = NULL;
		   shared_thread->thread_created = false;

		   /* Try to destroy ITC queue */
		   (void)SYSTEMITC_API_DeleteEventQueue(&l_queueHandle->itc_worker);

		   /* Term SYSTEMITC */
		   (void)SYSTEMITC_API_Term();
	   }
   }
   else
   {
	   /* Misra */
   }

   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       l_status = SYSTEMITC_API_GetFileDescriptor(&l_queueHandle->itc_worker, &l_read_fd);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
           DBG_PRINT_F(("SYSTEMITC_API_GetFileDescriptor failed (status = %#x)",l_status));
       }
       else
       {
          /* Listen events on ITC worker*/
          l_status = http_scheduler_add_fd_to_monitor(shared_thread->sched_hdl,
                  l_read_fd,
                  (unsigned short)FD_SUBSCRIBE_LISTEN_AND_ERRORS,
                  (http_scheduler_fd_to_monitor_cb)HTTP_ASYNC_ITC_Event_Handler,
                  NULL,
                  -1,
                  l_queueHandle,
                  true);
          if(!SYSTEM_STATUS_IS_OK(l_status))
          {
              DBG_PRINT_F(("http_scheduler_add_fd_to_monitor failed (status : %#x)", l_status));
              /* Try to remove monitoring on itc fd */
              (void)http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl, l_read_fd, true);
          }
       }
   }

   return l_status;
}

static SYSTEM_STATUS HTTP_ASYNC_InternalResetQueue(HTTP_ASYNC_Handle_t *queueHandle)
{
   SYSTEM_STATUS ret_status = HTTP_API_E_INTERNAL_ERROR;
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   HTTP_ASYNC_ITC_msg_t l_msg;
   uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);

   DBG_ENTER(("HTTP_ASYNC_InternalResetQueue"));
   DBG_PRINT_PARAMS((" - queueHandle = 0x%#x", queueHandle));

   (void)l_status;

   if (NULL != queueHandle)
   {
      /* Send the reset command */
      (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
      if(SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&queueHandle->itc_worker,
                                                                 (uint32_t)HTTP_ASYNC_ITC_EVENT_INTERNAL_RESET_AND_CLOSE,
                                                                 &l_msg,
                                                                 l_msg_size))))
      {
         DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_INTERNAL_RESET_AND_CLOSE in itc_worker"));

         /* We should reset alarm_id in order to allow creation of new alarm for the next perform */
         queueHandle->inactivity_alarm_id = HTTP_SCHEDULER_INVALID_ALARM_ID;
         ret_status = HTTP_API_E_OK;
      }
      else
      {
         DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
      }
   }
   else
   {
      DBG_PRINT_E(("Queue Handle is NULL."));
   }

   DBG_RETURN(("HTTP_ASYNC_InternalResetQueue"), ret_status);
}

static void HTTP_ASYNC_InactivityAlarmCallback(http_scheduler_handle_t *sched_hdl, void *user_ctx, http_scheduler_alarm_id intern_id)
{
    HTTP_ASYNC_Handle_t *queueHandle = (HTTP_ASYNC_Handle_t*)user_ctx;

    DBG_ENTER(("HTTP_ASYNC_InactivityAlarmCallback"));

    (void)sched_hdl;
    (void)intern_id;

    if((queueHandle != NULL) && (queueHandle->inactivity_alarm_id == intern_id))
    {
        DBG_PRINT_I(("HTTP_ASYNC_InactivityAlarmCallback: Inactivity timer elapsed\n"));
        (void)HTTP_ASYNC_InternalResetQueue(queueHandle);
    }
    else
    {
        DBG_PRINT_E(("HTTP_ASYNC_InactivityAlarmCallback: False alarm ID\n"));
    }
    DBG_VOID_RETURN(("HTTP_ASYNC_InactivityAlarmCallback"));
}



/************************** public functions ***************************/

int HTTP_ASYNC_IsInitialized()
{
   int is_initialized = 1;

   (void)SYSTEMUTIL_THR_MutexLock(&gHTTP_ASYNC_InitMutex);

   /* Already done ? */
   is_initialized = (0 < gHttpAsyncIsInitialized);

   (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_ASYNC_InitMutex);

   return is_initialized;
}

SYSTEM_STATUS
HTTP_API_ASYNC_Init(void)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    DBG_ENTER(("HTTP_API_ASYNC_Init"));

    (void)SYSTEMUTIL_THR_MutexLock(&gHTTP_ASYNC_InitMutex);

    DBG_PRINT_I(("gHttpAsyncIsInitialized = %i\n", gHttpAsyncIsInitialized));

    /* Already done ? */
    if (0 < gHttpAsyncIsInitialized)
    {
        gHttpAsyncIsInitialized++;
    }
    else
    {
       DBG_PRINT_I(("calling internal ASYNC_Init \n"));
        l_status = HTTP_ASYNC_Init();
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
           gHttpAsyncIsInitialized++;
           l_status = HTTP_API_E_OK;
        }
        else
        {
           DBG_PRINT_E(("Initialization of the HTTP_API_ASYNC failed: %#x", l_status));
           l_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_ASYNC_InitMutex);

    DBG_RETURN(("HTTP_API_ASYNC_Init"), l_status);
}

SYSTEM_STATUS
HTTP_API_ASYNC_Term(void)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    DBG_ENTER(("HTTP_API_ASYNC_Term"));

    (void)SYSTEMUTIL_THR_MutexLock(&gHTTP_ASYNC_InitMutex);

    DBG_PRINT_I(("gHttpAsyncIsInitialized = %i\n", gHttpAsyncIsInitialized));

    if (0 >= gHttpAsyncIsInitialized)
    {
        DBG_PRINT_E(("Too many calls to HTTP_API_ASYNC_Term"));
        l_status = HTTP_API_E_FAILED_INIT;
    }
    else if (gHttpAsyncIsInitialized == 1)
    {
       DBG_PRINT_I(("calling internal ASYNC_Term \n"));
        l_status = HTTP_ASYNC_Term();
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
           gHttpAsyncIsInitialized--;
           l_status = HTTP_API_E_OK;
        }
        else
        {
           DBG_PRINT_E(("Termination of the HTTP_API_ASYNC failed: %#x", l_status));
           l_status = HTTP_API_E_INTERNAL_ERROR;
        }
    }
    else
    {
        /* gHttpAsyncIsInitialized > 1 so decrease the counter */
        gHttpAsyncIsInitialized--;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_ASYNC_InitMutex);

    DBG_RETURN(("HTTP_API_ASYNC_Term"), l_status);
}



HTTP_API_ASYNC_Handle_t *
HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
   HTTP_ASYNC_Handle_t *l_queueHandle = NULL;
   int thr = 0;
   uint32_t l_thr_prio = priority;
   SYSTEM_STATUS l_status = HTTP_API_E_OK;

   int thread_pos = -1;
   uint8_t nbr_clients_min = (uint8_t)gHTTP_ASYNC_MAX_CLIENTS_PER_THR;

#ifdef SET_CURL_MULTI_OPTIONS   /* Only supported by latest libcurl. */
   CURLMcode     l_curl_status = CURLM_OK;
#endif

   DBG_ENTER(("HTTP_API_ASYNC_CreateQueue"));
   DBG_PRINT_PARAMS((" - priority = %u", priority));

   if (/* (priority < HTTP_API_ASYNC_THR_PRIORITY_MIN) || */(priority > HTTP_API_ASYNC_THR_PRIORITY_MAX))
   {
      DBG_PRINT_W(("Requested priority is not between HTTP_API_ASYNC_THR_PRIORITY_MIN and HTTP_API_ASYNC_THR_PRIORITY_MAX!\n"));
      DBG_PRINT_W(("Setting HTTP_API_ASYNC_THR_PRIORITY_DEFAULT (%u) for download thread.\n", HTTP_API_ASYNC_THR_PRIORITY_DEFAULT));
      l_thr_prio = HTTP_API_ASYNC_THR_PRIORITY_DEFAULT;
   }

   /* Lock Shared Thread Pool Variables */
   (void)SYSTEMUTIL_THR_MutexLock(&(gThreadPool.access_mutex));

   if(NULL == gThreadPool.shared_threads)
   {
      DBG_PRINT_E(("gThreadPool.shared_threads is NULL, HTTP_API_ASYNC_Init should not fail\n"));
      goto clean_exit;
   }

   /* Find the thread which has the requested priority and the smallest number of clients */
   for(thr=0; thr < gHTTP_ASYNC_MAX_THR_NBR; thr++)
   {
      if(	(gThreadPool.shared_threads[thr].sched_hdl != NULL)
            && (gThreadPool.shared_threads[thr].queue_mode == HTTP_API_ASYNC_QUEUE_MODE_SHARED)
            && (gThreadPool.shared_threads[thr].priority == l_thr_prio)
            && (gThreadPool.shared_threads[thr].http_clients_number < nbr_clients_min))
      {
         thread_pos = thr;
         nbr_clients_min = gThreadPool.shared_threads[thr].http_clients_number;
      }
   }

   /* Look for an empty element in the table */
   if((thread_pos == -1) && (gThreadPool.http_threads_number < (uint8_t)gHTTP_ASYNC_MAX_THR_NBR))
   {
      /* We are here because of one of the following situations: */
      /* 	1- The requested priority does not exist, so a new thread should be created */
      /* 	2- Threads having the requested priority are all full, so a new thread should be created */
      for(thr = 0; thr < gHTTP_ASYNC_MAX_THR_NBR; thr++)
      {
         if(NULL == gThreadPool.shared_threads[thr].sched_hdl)
         {
            thread_pos = thr;
            break;
         }
      }
   }

   DBG_PRINT_I(("thread_pos: %i for prio: %u\n", thread_pos, l_thr_prio));

   /* No resources found in Thread Pool */
   if(thread_pos == -1)
   {
      goto clean_exit;
   }

   /* Create the queue handle for API client */
   l_queueHandle = prvHTTP_ASYNC_MEMMAN_Malloc(sizeof(*l_queueHandle));

   if (NULL == l_queueHandle)
   {
      DBG_PRINT_F(("Impossible allocate %u bytes.", sizeof(*l_queueHandle)));
   }
   else
   {
      memset(l_queueHandle, 0, sizeof(*l_queueHandle));

      l_queueHandle->queue_stopped = false;



      /* Add the queue handle to its container (MultiClientsThread) */
      HTTP_ASYNC_AddQueueHandleToThread(&(gThreadPool.shared_threads[thread_pos]), l_queueHandle);

      l_queueHandle->inactivity_alarm_id = HTTP_SCHEDULER_INVALID_ALARM_ID;
      l_queueHandle->heartbeat_alarm_id = HTTP_SCHEDULER_INVALID_ALARM_ID;

      l_queueHandle->valid = true;

      l_status = HTTP_ASYNC_MutexCreate(l_queueHandle);
      if (!SYSTEM_STATUS_IS_OK(l_status))
      {
         DBG_PRINT_F(("Mutex Init failed: status = %#x",l_status));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }

      l_status = HTTP_ASYNC_SemInit(l_queueHandle);
      if (!SYSTEM_STATUS_IS_OK(l_status))
      {
         DBG_PRINT_F(("Conditional variable Init failed: status = %#x",l_status));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }

      if(0 != sem_init(&l_queueHandle->http_reset_sem,
                       0,
                       0U))
      {
         DBG_PRINT_F(("Conditional variable Init failed: status = %#x",l_status));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }

      l_queueHandle->multiHandle = curl_multi_init();
      if (NULL == l_queueHandle->multiHandle)
      {
         DBG_PRINT_F(("Cannot init curl multi interface."));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }

#ifdef SET_CURL_MULTI_OPTIONS   /* Only supported by latest libcurl. */
      l_curl_status = curl_multi_setopt(l_queueHandle->multiHandle,
                                        CURLMOPT_MAXCONNECTS,
                                        HTTP_ASYNC_MAX_DOWNLOAD_NB);
      if (CURLM_BAD_HANDLE == l_curl_status)
      {
         DBG_PRINT_F(("Cannot set CURLMOPT_MAXCONNECTS option in curl multi handle."));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }
#endif /* SET_CURL_MULTI_OPTIONS */

      HTTP_ASYNC_SetDownloadState(l_queueHandle, HTTP_ASYNC_STATE_IDLE);

      l_queueHandle->queue_handle_status = HTTP_API_E_OK;

      /* Init scheduler */
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTP_ASYNC_Scheduler_Init(l_queueHandle))))
      {
         DBG_PRINT_F(("Cannot init scheduler: status = %#x",l_status));
         HTTP_ASYNC_FreeQueue(l_queueHandle);
         l_queueHandle = NULL;
         goto clean_exit;
      }

      /* Queue handle is successfully created */
      DBG_PRINT_I(("The queue handle is successfully created: QH = %#x", l_queueHandle));

      if (NULL != maxDlNb)
      {
         *maxDlNb = HTTP_ASYNC_MAX_DOWNLOAD_NB;
      }
      /* We should create a new thread when sched_hdl is NULL*/
      if(!(gThreadPool.shared_threads[thread_pos].thread_created))
      {
         /* We are here because a new priority is requested or other threads are full */

         l_status = HTTP_ASYNC_ThreadCreate (&(gThreadPool.shared_threads[thread_pos]), l_thr_prio);
         if (!SYSTEM_STATUS_IS_OK(l_status))
         {
            DBG_PRINT_F(("Cannot init Worker thread: status = %#x",l_status));
            (void)HTTP_ASYNC_DeleteAlarms(l_queueHandle);
            (void)HTTP_ASYNC_Scheduler_Term(l_queueHandle, true);
            HTTP_ASYNC_FreeQueue(l_queueHandle);
            l_queueHandle = NULL;
            goto clean_exit;
         }
         else
         {
            /* By default queue mode is SHARED */
            gThreadPool.shared_threads[thread_pos].queue_mode = HTTP_API_ASYNC_QUEUE_MODE_SHARED;

            gThreadPool.shared_threads[thread_pos].thread_created = true;
            gThreadPool.shared_threads[thread_pos].http_workerID = sHTTP_ASYNC_WorkerID++;
            gThreadPool.shared_threads[thread_pos].priority = l_thr_prio;
            gThreadPool.http_threads_number++;

            DBG_PRINT_I(("Thread %#x created with ID %u.", &(gThreadPool.shared_threads[thread_pos]), gThreadPool.shared_threads[thread_pos].http_workerID));
            DBG_PRINT_I(("[HTTP_API_ASYNC_CreateQueue] gThreadPool.http_threads_number = %u", gThreadPool.http_threads_number));
         }
      }
      DBG_PRINT_I(("Thread[%i].clients_nbr = %u", thread_pos, gThreadPool.shared_threads[thread_pos].http_clients_number));
   }

   clean_exit:

   /* Unlock Shared Thread Pool Variables */
   (void)SYSTEMUTIL_THR_MutexUnlock(&(gThreadPool.access_mutex));

   DBG_RETURN(("HTTP_API_ASYNC_CreateQueue"), (HTTP_API_ASYNC_Handle_t *)l_queueHandle);
}


SYSTEM_STATUS HTTP_API_ASYNC_Set_Inactivity_Timeout(HTTP_API_ASYNC_Handle_t *queueHandle, uint32_t inactivity_timer_value)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;
    if(queueHandle!=NULL && ((HTTP_ASYNC_Handle_t *)queueHandle)->inactivity_timer_value == HTTP_API_ASYNC_DEFAULT_INACTIVE_TIMEOUT)   //value ofinactive timer can be set only once
    {
        ((HTTP_ASYNC_Handle_t *)queueHandle)->inactivity_timer_value = inactivity_timer_value * 1000; //in milliseconds
        l_status = HTTP_API_E_OK;
        DBG_PRINT_E((" Inactivity Timeout Set with value %d (in milliseconds) ",((HTTP_ASYNC_Handle_t *)queueHandle)->inactivity_timer_value));
    }
    else
    {
        DBG_PRINT_E(("Either Queue handle is NULL or value is already set"));
    }
    return l_status;
}


SYSTEM_STATUS
HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                        HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *userData)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_int_status = HTTP_API_E_OK;
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t*)queueHandle;
    downloadElem_t *l_elem = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_len = sizeof(HTTP_ASYNC_ITC_msg_t);
    uint32_t inactivity_timer_value = 0;

    (void)HTTP_ASYNC_GetInactivityTimeoutValue(queueHandle,&inactivity_timer_value);


    DBG_ENTER(("HTTP_API_ASYNC_Perform"));
    DBG_PRINT_PARAMS((" - queueHandle = 0x%#x", queueHandle));
    DBG_PRINT_PARAMS((" - sessionHandle = 0x%#x", sessionHandle));
    DBG_PRINT_PARAMS((" - httpAsyncCB = 0x%#x", httpAsyncCB));
    DBG_PRINT_PARAMS((" - userData = 0x%#x", userData));

    (void)l_int_status;

    if ((NULL == l_queueHandle) || (NULL == sessionHandle) || (NULL == httpAsyncCB))
    {
        DBG_PRINT_E(("One ore more parameters are NULL."));
        l_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    if(!HTTP_IsInitialized())
    {
        DBG_PRINT_E(("ASYNC_Perform is called while HTTP is not initialized\n"));
        l_status = HTTP_API_E_FAILED_INIT;
        goto error;
    }

    if(!HTTP_ASYNC_IsInitialized())
    {
        DBG_PRINT_E(("ASYNC_Perform is called while HTTP ASYNC is not initialized\n"));
        l_status = HTTP_API_E_FAILED_INIT;
        goto error;
    }

    HTTP_ASYNC_MutexLock(l_queueHandle);

    l_queueHandle->perform_launched = true;

    l_elem = HTTP_ASYNC_FindEmptyElem(l_queueHandle);

    if (NULL != l_elem)
    {
        DBG_PRINT_I(("Perform download for session handle %#x on thread %u (QH=%#x)", sessionHandle, ((HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread))->http_workerID, l_queueHandle));

        l_elem->sessionHandle = sessionHandle;
        l_elem->httpAsyncCB = httpAsyncCB;
        l_elem->userData = userData;
        l_elem->state = HTTP_ASYNC_STATE_PENDING;

        (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
        if(!SYSTEM_STATUS_IS_OK((l_int_status = SYSTEMITC_API_PostEvent(&l_queueHandle->itc_worker,
                                                                      (uint32_t)HTTP_ASYNC_ITC_EVENT_PERFORM,
                                                                      &l_msg,
                                                                      l_msg_len))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_int_status));
            l_status = HTTP_API_E_INTERNAL_ERROR;
        }
        DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker"));

        if (inactivity_timer_value > 0)
        {
            HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;

            shared_thread = l_queueHandle->shared_thread;
            if(l_queueHandle->inactivity_alarm_id == HTTP_SCHEDULER_INVALID_ALARM_ID)
            {
                l_int_status = http_scheduler_add_alarm(shared_thread->sched_hdl,
                                                            inactivity_timer_value,
                                                            HTTP_ASYNC_InactivityAlarmCallback,
                                                            HTTP_SCHEDULER_ALARM_FLAG_PRECISE_TIME,
                                                            queueHandle,
                                                            &(l_queueHandle->inactivity_alarm_id));
            }
            else
            {
                l_int_status = http_scheduler_reschedule_alarm(shared_thread->sched_hdl,
                                                                inactivity_timer_value,
                                                                http_scheduler_relative,
                                                                l_queueHandle->inactivity_alarm_id);
            }

            if(!SYSTEM_STATUS_IS_OK(l_int_status))
            {
            DBG_PRINT_E(("add/reschedule alarm failed. status=0x%0x", l_int_status));
            }
            else
            {
            DBG_PRINT_I(("add/reschedule inactivity alarm"));
            }
        }
    }
    else
    {
        DBG_PRINT_E(("Maximum number of parallel downloads has been reached (%d).", HTTP_ASYNC_MAX_DOWNLOAD_NB));
        l_status = HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS;
    }

    HTTP_ASYNC_MutexUnlock(l_queueHandle);

error:
    DBG_RETURN(("HTTP_API_ASYNC_Perform"), l_status);
}

SYSTEM_STATUS
HTTP_API_ASYNC_CancelDownload( HTTP_API_ASYNC_Handle_t *queueHandle,
                               HTTP_API_Handle_t *sessionHandle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t*)queueHandle;
    downloadElem_t *l_elem = NULL;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_len = sizeof(HTTP_ASYNC_ITC_msg_t);

    DBG_ENTER(("HTTP_API_ASYNC_CancelDownload"));
    DBG_PRINT_PARAMS((" - queueHandle = 0x%#x", queueHandle));
    DBG_PRINT_PARAMS((" - sessionHandle = 0x%#x", sessionHandle));

    (void)l_status;

    if ((NULL == l_queueHandle) || (NULL == sessionHandle))
    {
        DBG_PRINT_E(("One ore more parameters are NULL."));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    HTTP_ASYNC_MutexLock(l_queueHandle);

    if(SYSTEM_STATUS_IS_OK((l_queueHandle->queue_handle_status)))
    {
       l_elem = HTTP_ASYNC_FindElem(l_queueHandle, sessionHandle);
       if (NULL != l_elem)
       {
		   DBG_PRINT_I(("Cancel download for session handle %#x on thread %u (QH=%#x)", sessionHandle, ((HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread))->http_workerID, l_queueHandle));

          /* Change download state to cancel */
          l_elem->state = HTTP_ASYNC_STATE_CANCELED;

          /* Trigger the perform callback to go through libcurl */
          (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
          if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&l_queueHandle->itc_worker,
                                                                      (uint32_t)HTTP_ASYNC_ITC_EVENT_PERFORM,
                                                                      &l_msg,
                                                                      l_msg_len))))
          {
             DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
             ret_status = HTTP_API_E_INTERNAL_ERROR;
          }
          else
          {
              DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_PERFORM in itc_worker"));
          }
       }
       else
       {
          DBG_PRINT_E(("There is not such download (%#x) being performed on queue %u (%#x)", sessionHandle, ((HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread))->http_workerID, l_queueHandle));
          ret_status = HTTP_API_E_INTERNAL_ERROR;
       }
    }
    else
    {
       DBG_PRINT_E(("Due to internal error during downloads, all downloads are being cancelled."));
       ret_status = HTTP_API_E_INTERNAL_ERROR;
    }

    HTTP_ASYNC_MutexUnlock(l_queueHandle);

    (void)sessionHandle; /* MISRA */
error:
    DBG_RETURN(("HTTP_ASYNC_ThreadCreate"), ret_status);
}

SYSTEM_STATUS
HTTP_API_ASYNC_DestroyQueue( HTTP_API_ASYNC_Handle_t *queueHandle)
{
	SYSTEM_STATUS ret_status = HTTP_API_E_OK;
	SYSTEM_STATUS l_status = HTTP_API_E_OK;
	HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t*)queueHandle;
	HTTP_ASYNC_ITC_msg_t l_msg;
	uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);
	int *thread_return = NULL;
	HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;

	DBG_ENTER(("HTTP_API_ASYNC_DestroyQueue"));
	DBG_PRINT_PARAMS((" - queueHandle = 0x%#x", queueHandle));

	(void)l_status;

	if (NULL == l_queueHandle)
	{
		DBG_PRINT_E(("Queue Handle is NULL."));
		ret_status = HTTP_API_E_INTERNAL_ERROR;
		goto error;
	}

	l_queueHandle->valid = false;

	l_status = HTTP_ASYNC_DeleteAlarms(l_queueHandle);

	if(!(SYSTEM_STATUS_IS_OK(l_status)))
	{
	   DBG_PRINT_E(("Cannot delete alarms for queue %p", l_queueHandle));
	}

	shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread);

	/* Send the stop command */
	(void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
	if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&l_queueHandle->itc_worker,
			(uint32_t)HTTP_ASYNC_ITC_EVENT_STOP,
			&l_msg,
			l_msg_size))))
	{
		DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
		ret_status = HTTP_API_E_INTERNAL_ERROR;
	}
	DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_STOP in itc_worker and waiting on l_queueHandle->http_sem "));

	/* Wait for scheduler to finish its tasks and terminate the encoding thread */
	(void)sem_wait(&l_queueHandle->http_sem);

	DBG_PRINT_EV(("Exiting the sem wait on l_queueHandle->http_sem "));

	/* Lock Shared Thread Pool Variables */
	(void)SYSTEMUTIL_THR_MutexLock(&(gThreadPool.access_mutex));

	/* We stop the scheduler if this queue handle is the last within its thread*/
	if(shared_thread->http_clients_number == 1U)
	{
	   /* Now the scheduler can be stopped */
	   (void)http_scheduler_stop(shared_thread->sched_hdl);
		/* Now wait for the worker thread to exit */
		if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Join(&shared_thread->http_thread, (void **)&thread_return))))
		{
			DBG_PRINT_E(("Error while destroying worker thread %u: status = %#x", shared_thread->http_workerID, l_status));
		}
	   else
	   {
		   if(NULL != thread_return)
		   {
		DBG_PRINT_I(("Worker thread exited with status %#x", *thread_return));
		   }
	   }
		DBG_PRINT_I(("Thread %u.", shared_thread->http_workerID));
	}

	/* Eventually destroy scheduler handle and sets shared_thread->sched_hdl to NULL */
	(void)HTTP_ASYNC_Scheduler_Term(l_queueHandle, false);

	/* Continue even if HTTP_ASYNC_DestroyWorker failed */
	/* 	- Remove QH from table */
	/* 	- Decrement shared_thear->http_clients_number */
	/* 	- Free QH memory */
	HTTP_ASYNC_FreeQueue(l_queueHandle);

	/* If all clients are destroyed, remove the thread from pool */
	if((shared_thread->http_clients_number == 0U) && (shared_thread->thread_created))
	{
		int q;
		/* The thread should be removed from Thread Pool */
		memset(&(shared_thread->http_thread), 0, sizeof(SYSTEMUTIL_THR_Thread_t));
		shared_thread->http_workerID = 0U;
		shared_thread->priority = 0U;
		shared_thread->queue_mode = HTTP_API_ASYNC_QUEUE_MODE_NONE;
		shared_thread->sched_hdl = NULL;
		shared_thread->thread_created = false;
		for(q=0; q<gHTTP_ASYNC_MAX_CLIENTS_PER_THR; q++)
		{
			shared_thread->queueHandles[q] = NULL;
		}

		gThreadPool.http_threads_number--;
		DBG_PRINT_I(("http_threads_number = %u", gThreadPool.http_threads_number));
	}

	/* Unlock Shared Thread Pool Variables */
	(void)SYSTEMUTIL_THR_MutexUnlock(&(gThreadPool.access_mutex));

	error:
	DBG_RETURN(("HTTP_API_ASYNC_DestroyQueue"), ret_status);
}

SYSTEM_STATUS
HTTP_API_ASYNC_SetQueueActiveState(HTTP_API_ASYNC_Handle_t *queueHandle, int state)
{
    int l_read_fd = -1;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_ASYNC_MultiClientsThread_t *shared_thread = NULL;
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t*)queueHandle;

    if( l_queueHandle->valid != state)
    {
    l_queueHandle->valid = state;

        shared_thread = (HTTP_ASYNC_MultiClientsThread_t*)(l_queueHandle->shared_thread);  
        /* Get itc read fd */
        if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_GetFileDescriptor(&l_queueHandle->itc_worker,
                                                                           &l_read_fd))))
        {
            DBG_PRINT_E(("SYSTEMITC_API_GetFileDescriptor failed (status : %#x)", l_status));
        }    

        if (l_queueHandle->valid == false )    
        {
            /* Remove monitoring on itc fd */
            if(!SYSTEM_STATUS_IS_OK((l_status = http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl,
                                   l_read_fd,
                                   true))))
            {
                DBG_PRINT_E(("http_scheduler_del_fd_to_monitor failed (status : %#x)", l_status));
            }
        }
        else
        {
            /* Listen events on ITC worker*/
            l_status = http_scheduler_add_fd_to_monitor(shared_thread->sched_hdl,
                  l_read_fd,
                  (unsigned short)FD_SUBSCRIBE_LISTEN_AND_ERRORS,
                  (http_scheduler_fd_to_monitor_cb)HTTP_ASYNC_ITC_Event_Handler,
                  NULL,
                  -1,
                  l_queueHandle,
                  true);
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
              DBG_PRINT_F(("http_scheduler_add_fd_to_monitor failed (status : %#x)", l_status));
              /* Try to remove monitoring on itc fd */
              (void)http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl, l_read_fd, true);
            }
        }
    }
    return (l_status);
}

SYSTEM_STATUS
HTTP_API_ASYNC_ResetQueue(HTTP_API_ASYNC_Handle_t *queueHandle)
{
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_ASYNC_Handle_t *l_queueHandle = (HTTP_ASYNC_Handle_t*)queueHandle;
    HTTP_ASYNC_ITC_msg_t l_msg;
    uint32_t l_msg_size = sizeof(HTTP_ASYNC_ITC_msg_t);

    DBG_ENTER(("HTTP_API_ASYNC_ResetQueue"));
    DBG_PRINT_PARAMS((" - queueHandle = 0x%#x", queueHandle));

    (void)l_status;

    if (NULL == l_queueHandle)
    {
        DBG_PRINT_E(("Queue Handle is NULL."));
        ret_status = HTTP_API_E_INTERNAL_ERROR;
        goto error;
    }

    /* Send the reset command */
    (void)memset(&l_msg,0,sizeof(HTTP_ASYNC_ITC_msg_t));
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PostEvent(&l_queueHandle->itc_worker,
                                                                (uint32_t)HTTP_ASYNC_ITC_EVENT_RESET_AND_CLOSE,
                                                                &l_msg,
                                                                l_msg_size))))
    {
       DBG_PRINT_E(("SYSTEMITC_API_PostEvent failed (status : %#x)",l_status));
       ret_status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
        DBG_PRINT_EV(("Posted Event HTTP_ASYNC_ITC_EVENT_RESET_AND_CLOSE in itc_worker"));

        /* Wait for queue to have reset */
        (void)sem_wait(&l_queueHandle->http_sem);


    }
error:
    DBG_RETURN(("HTTP_API_ASYNC_ResetQueue"), ret_status);
}



static SYSTEM_STATUS HTTP_ASYNC_SwitchQueueToSeparateThread(HTTP_ASYNC_Handle_t *queue_handle)
{
   SYSTEM_STATUS status = HTTP_API_E_OK;
   HTTP_ASYNC_MultiClientsThread_t *shared_thread;

   DBG_ENTER(("HTTP_ASYNC_SwitchQueueToSeparateThread"));

   shared_thread = queue_handle->shared_thread;

    /* Lock Shared Thread Pool Variables */
    (void)SYSTEMUTIL_THR_MutexLock(&(gThreadPool.access_mutex));

    if(!(queue_handle->perform_launched)) /* Before Perform is launched */
    {

      if(shared_thread->http_clients_number > 1U)
      {
         int thr, thread_pos;

         /* Check thread pool resources availability */
         thread_pos = -1;
         for(thr=0; thr<gHTTP_ASYNC_MAX_THR_NBR; thr++)
         {
            if(NULL == gThreadPool.shared_threads[thr].sched_hdl)
            {
               thread_pos = thr;
               break;
            }
         }

         if(thread_pos != -1) /* We found a place in thread pool */
         {
        	 int l_read_fd = -1;

            /* Remove queue from its previous thread */
            HTTP_ASYNC_RemoveQueueHandleFromThread(queue_handle);

            status = SYSTEMITC_API_GetFileDescriptor(&queue_handle->itc_worker, &l_read_fd);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
            	DBG_PRINT_F(("SYSTEMITC_API_GetFileDescriptor failed (status = %#x)", status));
            	status = HTTP_API_E_INTERNAL_ERROR;
            	goto wise_exit;
            }

            /* Delete FD from monitor */
            (void)http_scheduler_del_fd_to_monitor(shared_thread->sched_hdl, l_read_fd, true);

            /* Try to destroy ITC queue */
            (void)SYSTEMITC_API_DeleteEventQueue(&(queue_handle->itc_worker));

            /* Add queue to the new selected thread */
            HTTP_ASYNC_AddQueueHandleToThread(&(gThreadPool.shared_threads[thread_pos]), queue_handle);

            /* Init scheduler */
            if(!SYSTEM_STATUS_IS_OK((status = HTTP_ASYNC_Scheduler_Init(queue_handle))))
            {
               DBG_PRINT_F(("Cannot init scheduler: status = %#x",status));
               HTTP_ASYNC_FreeQueue(queue_handle);
               status = HTTP_API_E_INTERNAL_ERROR;
            }
            else
            {
               status = HTTP_ASYNC_ThreadCreate (&(gThreadPool.shared_threads[thread_pos]), shared_thread->priority);
               if (!SYSTEM_STATUS_IS_OK(status))
               {
                  DBG_PRINT_F(("Cannot init Worker thread: status = %#x",status));
                  (void)HTTP_ASYNC_DeleteAlarms(queue_handle);
                  (void)HTTP_ASYNC_Scheduler_Term(queue_handle, true);
                  HTTP_ASYNC_FreeQueue(queue_handle);
               }
               else
               {
                  gThreadPool.shared_threads[thread_pos].queue_mode = HTTP_API_ASYNC_QUEUE_MODE_SEPARATE;

                  gThreadPool.shared_threads[thread_pos].thread_created = true;
                  gThreadPool.shared_threads[thread_pos].http_workerID = sHTTP_ASYNC_WorkerID++;
                  gThreadPool.shared_threads[thread_pos].priority = shared_thread->priority;
                  gThreadPool.http_threads_number++;

                  DBG_PRINT_I(("Thread %#x created with ID %u.", &(gThreadPool.shared_threads[thread_pos]), gThreadPool.shared_threads[thread_pos].http_workerID));
                  DBG_PRINT_I(("[HTTP_API_ASYNC_CreateQueue] gThreadPool.http_threads_number = %u", gThreadPool.http_threads_number));

               }
            }
         }
         else
         {
            status = HTTP_API_E_INTERNAL_ERROR;
         }
      }
      else
      {
         shared_thread->queue_mode = HTTP_API_ASYNC_QUEUE_MODE_SEPARATE;
      }
    }
    else
    {
       status = HTTP_API_E_UNSUPPORTED_PROTOCOL;
    }

wise_exit:
    /* Unlock Shared Thread Pool Variables */
    (void)SYSTEMUTIL_THR_MutexUnlock(&(gThreadPool.access_mutex));

    return status;

}

/*!
 * @brief
 *  Allows the caller to specify options to a queue handle
 * @param[in]  queue  a queue handle
 * @param[in]  option  the option's identifier the caller wishes to specify
 * @param[in]  ...     option's parameter
 * @retval     #HTTP_API_E_OK  the option was set properly
 * @retval     #HTTP_API_E_OUT_OF_MEMORY out of memory
 * @retval     #HTTP_API_E_INTERNAL_ERROR internal error
 *
 * @see
 *
 * @par Description
 *  HTTP_API_ASYNC_Setopt() is used to tell component how to behave.
 *  By using the appropriate options to HTTP_API_ASYNC_Setopt(), a client
 *  can change the component's behaviour.
 *  All options are set with the option followed by a parameter.
 *  That parameter can be a long, a function pointer, an object pointer
 *  or an xoff_t, depending on what the specific option expects.\n
 *  A client can only set one option in each function call.
 *  A typical application uses many HTTP_API_ASYNC_Setopt() calls in the
 *  setup phase.\n
 *  \n
 *  Options set with this function call are valid for all forthcoming
 *  transfers performed using this handle. The options are not in any
 *  way reset between transfers, so if a client want subsequent
 *  transfers with different options, it must change them between the
 *  transfers.
 *  \n
 *  Strings passed to the component as 'char *' arguments will not be
 *  copied by the component. Instead the client should keep them
 *  available until the component no longer needs them.
 *  Failing to do so will cause very odd behavior.
 *  The component will need them until the client calls
 *  HTTP_API_ASYNC_DestroyQueue() or it sets the same option again to use a
 *  different pointer.\n
 *  \n
 *  The queue is the return value from an HTTP_API_ASYNC_CreateQueue() call.
 *
 * @par Options
 *  The following paragraph describes all available HTTP component
 *  options (ie. the option parameter).
 *
 *  HTTP_API_ASYNC_OPT_SEPARATE_THREAD:
 *    Many HTTP ASYNC API clients can share one thread (one HTTP scheduler) but each client has its own ITC Queue.
 *    An API client is assigned to a thread according to its priority and to the available thread pool resources.
 *    Max number of threads and max number of API clients (queues) per thread are defined in config file.
 *    An API client can request a separate thread. To do that, it should set this option to 1.
 *    HTTP_API_ASYNC_Setopt() call should be done before calling HTTP_API_ASYNC_Perfrom function.
 *    To have a separate thread, the API client should set option HTTP_API_ASYNC_OPT_SEPARATE_THREAD.
 *    Once set, this option cannot be unset.
 *    By default, the option is unset and the queue is belonging to a shared thread.
 *
 !*/

SYSTEM_STATUS HTTP_API_ASYNC_Setopt(HTTP_API_Handle_t * queue, HTTP_API_ASYNC_Option_t option, ...)
{
    SYSTEM_STATUS status = HTTP_API_E_OK;
    va_list arg;
    HTTP_ASYNC_Handle_t *queue_handle = (HTTP_ASYNC_Handle_t *)queue;

    DBG_ENTER(("HTTP_API_ASYNC_Setopt"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", queue));
    DBG_PRINT_PARAMS((" - option = %d", option));

    if (!queue)
    {
        status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
        DBG_RETURN(("HTTP_API_ASYNC_Setopt"), status);
    }

    /* Lock Queue Handle */
    HTTP_ASYNC_MutexLock(queue_handle);

    switch(option)
    {
    case HTTP_API_ASYNC_OPT_SEPARATE_THREAD:
    {
        HTTP_API_ASYNC_QueueMode_t queue_mode = HTTP_API_ASYNC_QUEUE_MODE_NONE;

        va_start(arg, option);
        queue_mode = (HTTP_API_ASYNC_QueueMode_t)(va_arg(arg, int));
        va_end(arg);

        switch(queue_mode)
        {
            case HTTP_API_ASYNC_QUEUE_MODE_SEPARATE:
            status = HTTP_ASYNC_SwitchQueueToSeparateThread(queue_handle);
            break;
            default:
            DBG_PRINT_E(("Queue mode not supported (queue_mode = %u\n)", queue_mode));
            status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
            break;
        }
        break;
    }
    default:
        DBG_PRINT_E(("Option not supported (option = %u\n)", option));
        status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
        break;
    }

    /* Unlock Queue Handle */
    HTTP_ASYNC_MutexUnlock(queue_handle);

    DBG_RETURN(("HTTP_API_ASYNC_Setopt"), status);
}
