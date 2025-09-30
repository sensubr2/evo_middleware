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
#include <assert.h>

#include <http_dbg.h>
#include <http_async_int.h>
#include <http_async_ext.h>

#define SYSTEMUTIL_THR_DestroyMemoryPool( __handle__ ) MEMMAN_API_MemoryPoolDestroyP( __handle__ )

#ifndef HTTP_CURL_ASYNC_MEM_USAGE
#define SYSTEMUTIL_THR_CreateMemoryPool( a, b, c, d ) MEMMAN_API_MemoryPoolCreateFixedSizeP(a, "HTTP_ASYNC_POOL", NULL, 32768)
#else
#define SYSTEMUTIL_THR_CreateMemoryPool( a, b, c, d ) MEMMAN_API_MemoryPoolCreateFixedSizeP(a, "HTTP_ASYNC_POOL", NULL, HTTP_CURL_ASYNC_MEM_USAGE*1024)
#endif

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
#define MEMMAN_API_GetMemorySizeP MEMMAN_GetMemorySizeP
#endif


/************************** global variables ***************************/

MEMMAN_API_MemoryPoolHandle *gHTTP_ASYNC_MemmanHdl;

SYSTEMUTIL_CTX_Context gHTTP_ASYNC_SUCtx;

HTTP_ASYNC_ThreadPool_t gThreadPool;


/************************** static variables ***************************/

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
static uint32_t memSizeAsync = 0U;
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

/* For store the user-agent from http config(DefaultHeader_UserAgent) file */
extern char gHttp_DefaultUserAgent[];

/************************** static functions ***************************/

static SYSTEM_STATUS HTTP_ASYNC_DestroyWorkerThreads(void);


static SYSTEM_STATUS HTTP_ASYNC_DestroyWorkerThreads(void)
{
   int *thread_return = NULL;
   SYSTEM_STATUS   l_ret = HTTP_API_E_OK;
   SYSTEM_STATUS   l_status = HTTP_API_E_OK;

   int thr = 0;

   DBG_ENTER(("HTTP_ASYNC_DestroyWorkerThreads"));


   /* Lock Shared Thread Pool Variables */
   (void)SYSTEMUTIL_THR_MutexLock(&(gThreadPool.access_mutex));

   if(gThreadPool.shared_threads == NULL)
   {
      goto clean_return;
   }

   /* If SYSTEMUTIL_DLIST_IsEmpty failed, then l_isEmpty should be true. */
   for(thr = 0; thr < gHTTP_ASYNC_MAX_THR_NBR; thr++)
   {
      int q;
      HTTP_ASYNC_MultiClientsThread_t *l_sharedThread = &(gThreadPool.shared_threads[thr]);
      if(l_sharedThread->sched_hdl != NULL)
      {
         for(q = 0; q < gHTTP_ASYNC_MAX_CLIENTS_PER_THR; q++)
         {
            /* We should send stop event on one ITC Worker (not on all ITC Workers */
            if(l_sharedThread->queueHandles[q] != NULL)
            {
               if(!SYSTEM_STATUS_IS_OK(l_status=HTTP_ASYNC_DestroyWorker(l_sharedThread->queueHandles[q])))
               {
                  DBG_PRINT_E(("Worker cannot be destroyed, status = %#x", l_status));
                  l_ret = HTTP_API_E_INTERNAL_ERROR;
               }
            }
         }

         /* stop the scheduler*/
         (void)http_scheduler_stop(l_sharedThread->sched_hdl);

         /* Now wait for the worker thread to exit */
         if (!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Join(&l_sharedThread->http_thread, (void **)&thread_return))))
         {
            DBG_PRINT_E(("Error while destroying worker thread %u: status = %#x", l_sharedThread->http_workerID, l_status));

            l_ret = HTTP_API_E_INTERNAL_ERROR;
         }

         DBG_PRINT_I(("Shared Thread exited with status %#x", *thread_return));

         for(q = 0; q < gHTTP_ASYNC_MAX_CLIENTS_PER_THR; q++)
         {
            if(l_sharedThread->queueHandles[q] != NULL)
            {
               /* Destroy scheduler handle */
               if(!SYSTEM_STATUS_IS_OK(l_status=HTTP_ASYNC_Scheduler_Term(l_sharedThread->queueHandles[q], false)))
               {
                  DBG_PRINT_E(("Error: Cannot terminate scheduler, status = %#x", l_status));
                  l_ret = HTTP_API_E_INTERNAL_ERROR;
               }
               /* Continue even if HTTP_ASYNC_DestroyWorker failed */
               HTTP_ASYNC_FreeQueue(l_sharedThread->queueHandles[q]);
               l_sharedThread->queueHandles[q] = NULL;
            }
         }
         gThreadPool.http_threads_number--;
         DBG_PRINT_I(("http_threads_number = %u", gThreadPool.http_threads_number));
      }
      memset(&(l_sharedThread->http_thread), 0, sizeof(SYSTEMUTIL_THR_Thread_t));
      l_sharedThread->http_workerID = 0U;
      l_sharedThread->priority = 0U;
      l_sharedThread->queue_mode = HTTP_API_ASYNC_QUEUE_MODE_NONE;
      l_sharedThread->sched_hdl = NULL;
      l_sharedThread->thread_created = false;
      if(l_sharedThread->queueHandles != NULL)
      {
         prvHTTP_ASYNC_MEMMAN_Free(l_sharedThread->queueHandles);
         l_sharedThread->queueHandles = NULL;
      }
   }
   clean_return:
   /* Unlock Shared Thread Pool Variables */
   (void)SYSTEMUTIL_THR_MutexUnlock(&(gThreadPool.access_mutex));

   DBG_RETURN(("HTTP_ASYNC_DestroyWorkerThreads"), l_ret);
}


/************************** public functions ***************************/

SYSTEM_STATUS HTTP_ASYNC_Init (void)
{
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   int thr = 0;
   uint32_t defaultUserAgentMaxLen = HTTP_DEFAULT_USERAGENT_MAX_LEN;

   SYSTEMCONFIG_HANDLE sysConfHdl = (SYSTEMCONFIG_HANDLE)0;

   DBG_ENTER(("HTTP_ASYNC_Init"));

   (void)l_status;

   (void)memset(&gThreadPool, 0, sizeof(gThreadPool));

#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL
   /********** Initialize special HTTP memory pool for asynchronous interface. **********/
   l_status = SYSTEMUTIL_THR_CreateMemoryPool(&gHTTP_ASYNC_MemmanHdl,
                                           SYSCONFIG_HTTP_FILENAME,
                                           SYSCONFIG_HTTP_ASYNC_POOL_PREFIX,
                                           true);
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      DBG_PRINT_E(("Cannot create memory pool %s: status = %#x\n",
            SYSCONFIG_HTTP_ASYNC_POOL_PREFIX,
            l_status));
      goto error;
   }

   l_status = SYSTEMCONFIG_Init();
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      goto error;
   }

   /* Open the configuration file for the HTTP component */
   l_status = SYSTEMCONFIG_OpenFile(SYSCONFIG_HTTP_FILENAME, &sysConfHdl);
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      DBG_PRINT_E(("Can not open the configuration file  named \"%s\" !\n",
            SYSCONFIG_HTTP_FILENAME));
      goto error;
   }

   l_status = SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_ASYNC_SECTION_CONFIG_STR, SYSCONFIG_HTTP_ASYNC_MAX_THR_NBR_INT, (uint32_t *)&gHTTP_ASYNC_MAX_THR_NBR);
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      SYSTEM_STATUS ret;
      DBG_PRINT_E(("Unable to find " SYSCONFIG_HTTP_ASYNC_MAX_THR_NBR_INT " property in the configuration file\n"));
      ret = SYSTEMCONFIG_CloseFile(sysConfHdl);
      DBG_PRINT_I(("SYSTEMCONFIG_CloseFile returned %#x\n", ret));
      goto error;
   }
   else
   {
      DBG_PRINT_I(("gHTTP_ASYNC_MAX_THR_NBR=%i\n", gHTTP_ASYNC_MAX_THR_NBR));
   }

   l_status = SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_ASYNC_SECTION_CONFIG_STR, SYSCONFIG_HTTP_ASYNC_MAX_CLIENTS_PER_THR_INT, (uint32_t *)&gHTTP_ASYNC_MAX_CLIENTS_PER_THR);
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      SYSTEM_STATUS ret;
      DBG_PRINT_E(("Unable to find " SYSCONFIG_HTTP_ASYNC_MAX_CLIENTS_PER_THR_INT " property in the configuration file\n"));
      ret = SYSTEMCONFIG_CloseFile(sysConfHdl);
      DBG_PRINT_I(("SYSTEMCONFIG_CloseFile returned %#x\n", ret));
      goto error;
   }
   else
   {
      DBG_PRINT_I(("gHTTP_ASYNC_MAX_CLIENTS_PER_THR=%i\n", gHTTP_ASYNC_MAX_CLIENTS_PER_THR));
   }

    if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_ASYNC_SECTION_CONFIG_STR, SYSCONFIG_HTTP_ASYNC_INACTIVITY_TIMEOUT_INT, (uint32_t *)&gHTTP_InactivityTimeout) !=
    		SYSTEMCONFIG_STATUS_OK)
    {
    	DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_ASYNC_INACTIVITY_TIMEOUT_INT " property in the configuration file, HTTP will use the default value %i\n", gHTTP_InactivityTimeout));
    	l_status = HTTP_API_E_INTERNAL_ERROR;
    	goto error;
    }
    else
    {
    	DBG_PRINT_I(("gHTTP_InactivityTimeout=%i\n", gHTTP_InactivityTimeout));
    }

    if(gHTTP_InactivityTimeout > 0)
    {
        gHTTP_InactivityTimeout *= 1000; /* convert to milliseconds */
    }

    if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_ASYNC_SECTION_CONFIG_STR, SYSCONFIG_HTTP_ASYNC_HEARTBEAT_TIMEOUT_INT, (uint32_t *)&gHTTP_HeartbeatTimeout) !=
          SYSTEMCONFIG_STATUS_OK)
    {
       DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_ASYNC_HEARTBEAT_TIMEOUT_INT " property in the configuration file, HTTP will use the default value %i\n", gHTTP_HeartbeatTimeout));
       gHTTP_HeartbeatTimeout = 1000; /* by default 1 second */
    }
    else
    {
        DBG_PRINT_I(("gHTTP_HeartbeatTimeout=%i\n", gHTTP_HeartbeatTimeout));
    }

    (void)memset(gHttp_DefaultUserAgent,0,(size_t)defaultUserAgentMaxLen);
    if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_DEFAULT_HEADERS_STR,
        SYSCONFIG_HTTP_DEFAULT_USERAGENT, &defaultUserAgentMaxLen, gHttp_DefaultUserAgent) !=
            SYSTEMCONFIG_STATUS_OK)
    {
        DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_DEFAULT_USERAGENT " property in the configuration file"));
        *gHttp_DefaultUserAgent = '\0';
    }

   /* Close the configuration file */
   l_status = SYSTEMCONFIG_CloseFile(sysConfHdl);
   if (!SYSTEM_STATUS_IS_OK(l_status))
   {
      DBG_PRINT_E(("Can not close the configuration file named \"%s\" ! , status = %#x\n",
            SYSCONFIG_HTTP_FILENAME, l_status));
      goto error;
   }

   gThreadPool.http_threads_number = 0U;
   gThreadPool.shared_threads = NULL;
   gThreadPool.shared_threads = (HTTP_ASYNC_MultiClientsThread_t*) prvHTTP_ASYNC_MEMMAN_Calloc((size_t)gHTTP_ASYNC_MAX_THR_NBR, sizeof(HTTP_ASYNC_MultiClientsThread_t));
   if(gThreadPool.shared_threads == NULL)
   {
      l_status = HTTP_API_E_INTERNAL_ERROR;
      DBG_PRINT_E(("Memory allocation of gThreadPool.shared_threads failed\n"));
      goto error;
   }
   DBG_PRINT_I(("gThreadPool is Created\n"));
   for(thr=0; thr<gHTTP_ASYNC_MAX_THR_NBR; thr++)
   {
      memset(&(gThreadPool.shared_threads[thr]), 0, sizeof(HTTP_ASYNC_MultiClientsThread_t));
      gThreadPool.shared_threads[thr].queueHandles = (HTTP_ASYNC_Handle_t**) prvHTTP_ASYNC_MEMMAN_Calloc((size_t)gHTTP_ASYNC_MAX_CLIENTS_PER_THR, sizeof(HTTP_ASYNC_Handle_t*));
      if(gThreadPool.shared_threads[thr].queueHandles == NULL)
      {
         l_status = HTTP_API_E_INTERNAL_ERROR;
         DBG_PRINT_E(("Memory allocation of gThreadPool.shared_threads[%d].queueHandles failed\n", thr));
         goto error;
      }
   }

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
    memSizeAsync = MEMMAN_API_GetMemorySizeP(gHTTP_ASYNC_MemmanHdl, MEMMAN_API_MemInfoPoolFreeSize);
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */

    /******************************* Create SU context *******************************/
    l_status = SYSTEMUTIL_CTX_ContextCreate(&gHTTP_ASYNC_SUCtx,
                                         HTTP_ASYNC_CTX_Malloc,
                                         HTTP_ASYNC_CTX_Free,
                                         HTTP_ASYNC_CTX_PrintMsg,
                                         HTTP_ASYNC_CTX_PrintErr);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
    	DBG_PRINT_F(("Cannot create SU context, status = %#x\n", l_status));
    	goto error;
    }

    /* Initialize Thread Pool Mutex */
    (void)SYSTEMUTIL_THR_MutexInit(&(gThreadPool.access_mutex), NULL, gHTTP_ASYNC_SUCtx);

    /* Every thing is OK! */
    /* l_status = HTTP_API_E_OK; */

    error:
    if(!(SYSTEM_STATUS_IS_OK(l_status)))
    {
       if(NULL != gThreadPool.shared_threads)
       {
          for(thr=0; thr<gHTTP_ASYNC_MAX_THR_NBR; thr++)
          {
             if(NULL != gThreadPool.shared_threads[thr].queueHandles)
             {
                prvHTTP_ASYNC_MEMMAN_Free(gThreadPool.shared_threads[thr].queueHandles);
                gThreadPool.shared_threads[thr].queueHandles = NULL;
             }
          }
          prvHTTP_ASYNC_MEMMAN_Free(gThreadPool.shared_threads);
          gThreadPool.shared_threads = NULL;
          DBG_PRINT_I(("gThreadPool is Freed\n"));
       }
    }
    DBG_RETURN(("HTTP_ASYNC_Init"), l_status);
}

SYSTEM_STATUS HTTP_ASYNC_Term (void)
{
	SYSTEM_STATUS l_ret = HTTP_API_E_OK;
	SYSTEM_STATUS l_status = HTTP_API_E_OK;
	int thr = 0;

	DBG_ENTER(("HTTP_ASYNC_Term"));

	l_status = HTTP_ASYNC_DestroyWorkerThreads();
	if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		DBG_PRINT_E(("Problem found while destroying worker threads, status = %#x", l_status));
		l_ret = HTTP_API_E_INTERNAL_ERROR;
	}

	/* Free Thread Pool */
	if(NULL != gThreadPool.shared_threads)
	{
	   for(thr=0; thr<gHTTP_ASYNC_MAX_THR_NBR; thr++)
	   {
	      if(NULL != gThreadPool.shared_threads[thr].queueHandles)
	      {
	         prvHTTP_ASYNC_MEMMAN_Free(gThreadPool.shared_threads[thr].queueHandles);
	         gThreadPool.shared_threads[thr].queueHandles = NULL;
	      }
	   }
	   prvHTTP_ASYNC_MEMMAN_Free(gThreadPool.shared_threads);
	   gThreadPool.shared_threads = NULL;

	   DBG_PRINT_I(("gThreadPool is Freed\n"));
	}

	/******************************* Destroy SU context *******************************/
	l_status = SYSTEMUTIL_CTX_ContextDestroy(gHTTP_ASYNC_SUCtx);
	if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		DBG_PRINT_E(("SU Context cannot not be destroyed, status = %#x", l_status));
		l_ret = HTTP_API_E_INTERNAL_ERROR;
	}

#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL
	/************** Destroy HTTP memory pool for asynchronous interface. **************/
#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
	/* Check there is no memory leak */
	if (memSizeAsync != MEMMAN_API_GetMemorySizeP(gHTTP_ASYNC_MemmanHdl, MEMMAN_API_MemInfoPoolFreeSize))
	{
		DBG_PRINT_E(("Memory leaks in pool %s !", SYSCONFIG_HTTP_ASYNC_POOL_PREFIX));
		l_status = MEMMAN_API_CheckMemoryP(gHTTP_ASYNC_MemmanHdl, (int32_t)(MEMMAN_API_MEMSTATUS_USED));
		if (!SYSTEM_STATUS_IS_OK(l_status))
		{
			DBG_PRINT_E(("MEMMAN_API_CheckMemoryP: status = %#x", l_status));
		}
		l_ret = HTTP_API_E_INTERNAL_ERROR;
	}
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

	l_status = SYSTEMUTIL_THR_DestroyMemoryPool(gHTTP_ASYNC_MemmanHdl);
	if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		DBG_PRINT_E(("Cannot destroy pool %s. status = %#x\n", SYSCONFIG_HTTP_ASYNC_POOL_PREFIX, l_status));
		l_ret = HTTP_API_E_INTERNAL_ERROR;
	}
#endif /* #ifndef _USE_LIBC_ALLOC */
#endif /* #ifndef _MEMMAN_DFLT_POOL */

	/* Destroy Thread Pool Mutex */
	l_status = SYSTEMUTIL_THR_MutexDestroy(&(gThreadPool.access_mutex));
	if (!SYSTEM_STATUS_IS_OK(l_status))
	{
		DBG_PRINT_E(("Cannot destroy gThreadPool.access_mutex. status = %#x\n", l_status));
		l_ret = HTTP_API_E_INTERNAL_ERROR;
	}

	DBG_RETURN(("HTTP_ASYNC_Term"), l_ret);
}


/* HTTP ASYNC MEMMAN functions */
#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL
#ifdef HTTP_MEMMAN_USE_MACRO
void *HTTP_ASYNC_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(gHTTP_ASYNC_MemmanHdl, (uint32_t)size));
}

void HTTP_ASYNC_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(gHTTP_ASYNC_MemmanHdl, ptr);
}

void *HTTP_ASYNC_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(gHTTP_ASYNC_MemmanHdl, ptr, (uint32_t)size));
}
#else /* !HTTP_MEMMAN_USE_MACRO */

void *prvHTTP_ASYNC_MEMMAN_Malloc(size_t size)
{
    return (MEMMAN_API_AllocStaticP(gHTTP_ASYNC_MemmanHdl, (uint32_t)size));
}

void prvHTTP_ASYNC_MEMMAN_Free(void *ptr)
{
    (void)MEMMAN_API_FreeStaticP(gHTTP_ASYNC_MemmanHdl, ptr);
}

void *prvHTTP_ASYNC_MEMMAN_Realloc(void *ptr, size_t size)
{
    return (MEMMAN_API_ReallocStaticP(gHTTP_ASYNC_MemmanHdl, ptr, (uint32_t)size));
}
#endif /* !HTTP_MEMMAN_USE_MACRO */
#endif /* _MEMMAN_DFLT_POOL */
#endif /* _USE_LIBC_ALLOC */

void *prvHTTP_ASYNC_MEMMAN_Calloc(size_t nmemb, size_t size)
{
    void *p = NULL;
    p = MEMMAN_API_AllocStaticAlignP(gHTTP_ASYNC_MemmanHdl,(uint32_t)nmemb*size, 8U);
    if(NULL != p)
    {
        memset(p, 0, nmemb * size);
    }
    return p;
}

/* HTTP ASYNC CTX functions */
void *HTTP_ASYNC_CTX_Malloc(uint32_t size)
{
    return ((void*)prvHTTP_ASYNC_MEMMAN_Malloc((size_t)size));
}

SYSTEM_STATUS HTTP_ASYNC_CTX_Free(void *ptr)
{
    prvHTTP_ASYNC_MEMMAN_Free(ptr);
    return SYSTEMUTIL_STATUS_OK;
}

int HTTP_ASYNC_CTX_PrintMsg(char *msg)
{
    DBG_DECLARE(("HTTP_SU_CTX_PrintMsg"));
    DBG_PRINT_I((msg));
    NOT_MODIFIED(msg);
    return 0;
}

int HTTP_ASYNC_CTX_PrintErr(char *msg)
{
    DBG_DECLARE(("HTTP_SU_CTX_PrintErr"));
    DBG_PRINT_E((msg));
    NOT_MODIFIED(msg);
    return 0;
}
