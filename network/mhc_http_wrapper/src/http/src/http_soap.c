/*
    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

#include <http_soap.h>


/************************** Global variables ***************************/

static int32_t gHttpSoapIsInitialized = 0;

static SYSTEMUTIL_THR_Mutex_t gHTTP_Soap_InitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER; /* need to be initialised */

/*Fusion SYSTEMUTIL context*/
SYSTEMUTIL_CTX_Context gHTTP_SOAP_context = NULL;

/* Memory pool for this component */
MEMMAN_API_MemoryPoolHandle*		gHTTP_Soap_MemPool = NULL;

HTTP_API_ASYNC_Handle_t * gQueueHandle = NULL;

/* gMemSize to check for memory leaks*/
#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
uint32_t gMemSize = 0U;
#endif


/************************** public functions ***************************/

SYSTEM_STATUS HTTP_SOAP_Init(void)
{
    SYSTEM_STATUS l_rc = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_SOAP_Init"));

#ifdef HTTP_MODE_DEBUG
    printf("=> HTTP_SOAP_Init\n");
#endif /* HTTP_MODE_DEBUG */

    (void)SYSTEMUTIL_THR_MutexLock(&gHTTP_Soap_InitMutex);

    /* Already done ? */
    if (0 < gHttpSoapIsInitialized)
    {
#ifdef HTTP_MODE_DEBUG
        printf("<= HTTP_SOAP_Init\n"); /* Diag */
#endif /* HTTP_MODE_DEBUG */
        gHttpSoapIsInitialized++;
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        return (HTTP_API_E_OK);
    }

    /*call to http_api_init*/
    l_rc = HTTP_API_Init();
    if(HTTP_API_E_OK != l_rc)
    {
        DBG_PRINT_F(("HTTP_API_Init failed : %#x!\n", l_rc));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }

    /* Initialize the async http_api */
    l_rc = HTTP_API_ASYNC_Init();
    if(HTTP_API_E_OK != l_rc)
    {
        DBG_PRINT_F(("HTTP_API_ASYNC_Init failed : %#x!\n", l_rc));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }

    /* Initialize SOAP main pool */
    l_rc = SYSTEMUTIL_THR_CreateMemoryPool(&gHTTP_Soap_MemPool,
                                          SYSCONFIG_HTTP_FILENAME,
                                          SYSCONFIG_HTTP_SOAP_POOL_PREFIX,
                                          true);
    if(SYSTEMUTIL_STATUS_OK != l_rc)
    {
        DBG_PRINT_F(("Cannot create memory pool %s !\n", SYSCONFIG_HTTP_SOAP_POOL_PREFIX));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
    gMemSize = MEMMAN_API_GetMemorySizeP(gHTTP_Soap_MemPool, MEMMAN_API_MemInfoPoolFreeSize);
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */
    
    /* Create SYSTEMUTIL context for HTTP-SOAP */
    l_rc = HTTP_SOAP_CreateContext();
    if(SYSTEMUTIL_STATUS_OK != l_rc )
    {
        DBG_PRINT_F(("HTTP_SOAP_CreateContext failed, status = %#x\n", l_rc));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }
    
    /* Init SYSTEMUTIL xml API */
    l_rc = SYSTEMUTIL_XML_Init();
    if((SYSTEMUTIL_STATUS_OK != l_rc ) &&
         (SYSTEMUTIL_STATUS_ALREADY_DONE != l_rc))
    {
        DBG_PRINT_F(("SYSTEMUTIL_XML_Init failed, status = %#x\n", l_rc));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }

    /** Create the queue handle **/
    gQueueHandle = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, NULL);
    if(NULL == gQueueHandle)
    {
        DBG_PRINT_F(("HTTP_API_ASYNC_CreateQueue failed\n"));
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);
        DBG_RETURN(("HTTP_SOAP_Init"), l_rc);
    }

    /* Library is initialized */
    gHttpSoapIsInitialized++;
    (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);

    DBG_RETURN(("HTTP_SOAP_Init"), HTTP_API_E_OK);
}

SYSTEM_STATUS HTTP_SOAP_Term(void)
{

   SYSTEM_STATUS l_rc = HTTP_API_E_OK;

   DBG_ENTER(("HTTP_SOAP_Term"));

   (void)SYSTEMUTIL_THR_MutexLock(&gHTTP_Soap_InitMutex);

   if (0 >= gHttpSoapIsInitialized)
   {
      DBG_PRINT_E(("Too many calls to HTTP_SOAP_Term"));
   }
   else if (1 == gHttpSoapIsInitialized)
   {
      /* HTTP_API_ASYNC_DestroyQueue will call all the notifications CBs of the current downloads and clean up. */
      l_rc = HTTP_API_ASYNC_DestroyQueue(gQueueHandle);
      if( HTTP_API_E_OK != l_rc)
      {
         DBG_PRINT_E(("HTTP_API_ASYNC_DestroyQueue failed (status : %x)", l_rc));
      }

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
      /* Check there is no memory leak in http soap*/
      if (gMemSize != MEMMAN_API_GetMemorySizeP(gHTTP_Soap_MemPool, MEMMAN_API_MemInfoPoolFreeSize))
      {
         DBG_PRINT_E(("Memory leaks in pool %s !", SYSCONFIG_HTTP_SOAP_POOL_PREFIX));
         l_rc = MEMMAN_API_CheckMemoryP(gHTTP_Soap_MemPool, (int32_t)(MEMMAN_API_MEMSTATUS_USED));
         if (SYSTEM_STATUS_IS_OK(l_rc))
         {
            DBG_PRINT_E(("MEMMAN_API_CheckMemoryP ERROR %#x", l_rc));
         }
         l_rc = HTTP_API_E_INTERNAL_ERROR;
      }

#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

      (void)SYSTEMUTIL_XML_Term();

      (void)HTTP_SOAP_DestroyContext();

      /*Terminate the ASYNC http_api */
      l_rc = HTTP_API_ASYNC_Term();
      if(HTTP_API_E_OK != l_rc)
      {
         DBG_PRINT_E(("HTTP_API_ASYNC_Term failed : %#x!\n", l_rc));
      }

      /*call to http_api_term*/
      l_rc = HTTP_API_Term();
      if(HTTP_API_E_OK != l_rc)
      {
         DBG_PRINT_E(("HTTP_API_Term failed : %#x!\n", l_rc));
      }

      if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_DestroyMemoryPool(gHTTP_Soap_MemPool))
      {
         DBG_PRINT_E(("Cannot destroy pool %s\n", SYSCONFIG_HTTP_SOAP_POOL_PREFIX));
         l_rc = HTTP_API_E_INTERNAL_ERROR;
      }

      gHttpSoapIsInitialized--;
   }
   else
   {
      /* gHttpIsInitialized > 1 so do not decrease the counter */
      gHttpSoapIsInitialized--;
   }
   (void)SYSTEMUTIL_THR_MutexUnlock(&gHTTP_Soap_InitMutex);

   DBG_RETURN(("HTTP_SOAP_Term"), l_rc);
}


HTTP_SOAP_Handle_t * HTTP_SOAP_SendAction(char * action_url,
                                          SYSTEMUTIL_XML_Document_t action_xml_doc,
                                          SYSTEMUTIL_CTX_Context  client_ctx,
                                          HTTP_API_SOAP_NotificationCB_t soap_response_cb,
                                          void * userdata)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    int l_rc = -1;
    HTTP_SOAP_RequestInfo_t * l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
    SYSTEMUTIL_XML_Document_t l_envelope_xml_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    char * l_soapActionHeader = NULL;

    DBG_ENTER(("HTTP_SOAP_SendAction"));

    /** Check if parameters are valid **/
    if((NULL == action_url) ||
         (SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE == action_xml_doc) ||
         (NULL == client_ctx)  ||
         (NULL == soap_response_cb))
    {
        DBG_PRINT_E(("Invalid parameters"));
        goto end;
    }

    (void)action_url;

    /** Create the envelope **/
    /* The envelope xml doc should be freed using SYSTEMUTIL_XML_Document_free*/
    l_rc = HTTP_SOAP_CreateEnvelope(&l_envelope_xml_doc);
    if(0 != l_rc)
    {
        DBG_PRINT_E(("HTTP_SOAP_CreateEnvelope failed (status : %d)", l_rc));
        goto end;
    }

    /** Append envelope to a clone of the content node **/
    l_rc = HTTP_SOAP_AppendToEnvelope(l_envelope_xml_doc,
                                      action_xml_doc);
    if(0 != l_rc)
    {
        DBG_PRINT_E(("HTTP_SOAP_AppendToEnvelope failed (status : %d)", l_rc));
        goto end;
    }

    /** Create the SOAPACTION header **/
    /* Free the l_soapActionHeader */
    l_rc = HTTP_SOAP_CreateSoapactionHeader(action_xml_doc,
                                            &l_soapActionHeader);
    if(0 != l_rc)
    {
        DBG_PRINT_E(("HTTP_SOAP_CreateSoapactionHeader failed (status : %d)",l_rc));
        goto end;
    }

    l_reqInfo = HTTP_SOAP_CreateHandle(action_url,
                                       l_soapActionHeader,
                                       l_envelope_xml_doc,
                                       client_ctx,
                                       soap_response_cb,
                                       userdata);

    if(HTTP_SOAP_HANDLE_NULL_VALUE == l_reqInfo)
    {
        DBG_PRINT_E(("HTTP_SOAP_CreateHandle failed"));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        goto end;
    }

    /** Set http options **/
    l_status = HTTP_SOAP_setOptions(l_reqInfo);
    if( HTTP_API_E_OK != l_status)
    {
        DBG_PRINT_E(("HTTP_SOAP_setOptions failed (status : %x)", l_status));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        goto end;
    }

    /** Perform the request **/
    l_status = HTTP_API_ASYNC_Perform(gQueueHandle,
                                     l_reqInfo->handle,
                                     (HTTP_API_ASYNC_NotificationCB_t)HTTP_SOAP_Async_CB,
                                     (void *)l_reqInfo);
    if( HTTP_API_E_OK != l_status)
    {
        DBG_PRINT_E(("HTTP_API_ASYNC_Perform failed (status : %x)", l_status));
        HTTP_SOAP_CleanHandle(l_reqInfo);
        l_reqInfo = HTTP_SOAP_HANDLE_NULL_VALUE;
        goto end;
    }

end:
    /* Cleanup */
    if(NULL != l_soapActionHeader)
    {
        (void)prvHTTP_SOAP_MEMMAN_Free(l_soapActionHeader);
    }
    if(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE != l_envelope_xml_doc)
    {
        (void)SYSTEMUTIL_XML_Document_free(l_envelope_xml_doc);
    }

    DBG_RETURN(("HTTP_SOAP_SendAction"), l_reqInfo);
}



SYSTEM_STATUS HTTP_SOAP_AbortAction(HTTP_SOAP_Handle_t * soap_handle)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    SYSTEM_STATUS l_ret    = HTTP_API_E_OK;
    HTTP_SOAP_RequestInfo_t *l_reqInfo = (HTTP_SOAP_RequestInfo_t *) soap_handle;

    DBG_ENTER(("HTTP_SOAP_AbortAction"));

    if (l_reqInfo == HTTP_SOAP_HANDLE_NULL_VALUE)
    {
        DBG_PRINT_E(("HTTP_SOAP_AbortAction called with invalid handle."));
        l_ret = HTTP_API_E_BAD_FUNCTION_ARGUMENT;

        DBG_RETURN(("HTTP_SOAP_AbortAction"), l_ret);
    }

    l_status = SYSTEMUTIL_THR_MutexTrylock(l_reqInfo->reqInfo_mutex);
    if(SYSTEMUTIL_STATUS_OK == l_status)
    {
        /* Check handle validity */
        if(MAGIC_VALID != l_reqInfo->magic)
        {
            DBG_PRINT_E(("HTTP_SOAP_AbortAction SHOULD NOT be called now as handle %#x is not valid",soap_handle));
            l_ret = HTTP_API_E_INTERNAL_ERROR;

            (void)SYSTEMUTIL_THR_MutexUnlock(l_reqInfo->reqInfo_mutex);
        }
        else
        {
            (void)SYSTEMUTIL_THR_MutexUnlock(l_reqInfo->reqInfo_mutex);

            (void)HTTP_API_ASYNC_CancelDownload(gQueueHandle,
                                                l_reqInfo->handle);
        }
    }
    else
    {
        if(MAGIC_VALID != l_reqInfo->magic)
        {
            DBG_PRINT_E(("SYSTEMUTIL_THR_MutexTrylock failed with status : %#x. HTTP_SOAP client should have been notified!",l_status));
            l_ret = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
        }
        else
        {
            DBG_PRINT_I(("SYSTEMUTIL_THR_MutexTrylock failed with status : %#x. Client has not yet been notified...",l_status));
        }
    }

    DBG_RETURN(("HTTP_SOAP_AbortAction"), l_ret);
}
