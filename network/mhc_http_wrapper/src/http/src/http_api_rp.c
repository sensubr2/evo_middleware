/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* Description : API functions for Return Path functionalities */

#include <systemutil_dlist.h>
#include <http_api_rp.h>
#include <http_api_int.h>
#include <http_cmn_su.h>
#include <vgc_rp.h>
#include <http_rp_int.h>
#include <http_rp_bilat_int.h>
#include <http_rp_thr.h>
#include <http_dbg.h>
#include <http_mem.h>
#include <curl_http/curl_http_rp.h>
#include <string.h>


#ifdef HTTP_ENABLE_LIBCURL_LOGS
static size_t debugFunction(HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t infoType, char *info, size_t size, void *userData)
{
  char *type, *msg;
  
  DBG_ENTER(("debugFunction"));

  /* MISRA */
  handle   = handle;
  info     = info;
  
  switch (infoType)
  {
    case HTTP_API_DEBUG_INFO_TEXT:
      type = "INFO";
      break;
      
    case HTTP_API_DEBUG_INFO_HEADER_IN:
      type = "HEADER IN";
      break;
      
    case HTTP_API_DEBUG_INFO_HEADER_OUT:
      type = "HEADER OUT";
      break;
      
    case HTTP_API_DEBUG_INFO_DATA_IN:
      type = "DATA IN";
      break;
      
    case HTTP_API_DEBUG_INFO_DATA_OUT:
      type = "DATA OUT";
      break;
    
    default:
      type = "UNKNOWN";
      break;
  }
  
  if (infoType == HTTP_API_DEBUG_INFO_DATA_IN)
  {
    DBG_PRINT_I(("HTTP %#x %s : %u bytes\n", userData, type, size));
  }
  else
  {
    msg = malloc(size + 2U);
    if (NULL == msg)
    {
      DBG_PRINT_I(("HTTP %#x alloc error\n", userData));
      return 0U;
    }
    else
    {
      memcpy(msg, info, size);
      if (msg[size - 1U] != '\n')
      {
        msg[size] = '\n';
        msg[size + 1U] = '\0';
      }
      else
      {
        msg[size] = '\0';
      }
      DBG_PRINT_I(("HTTP %#x %s: %s", userData, type, msg)); 
      free(msg);
    }
  }
  
  return size;
}
#endif /* HTTP_ENABLE_LIBCURL_LOGS */


HTTP_API_Handle_t *HTTP_API_RP_SessionCreate (HTTP_API_RP_BilateralAuthentication_Handle_t *bilatAuthHandle)
{
    HTTP_API_Handle_t *handle;
    SYSTEM_STATUS status;
    VGC_RP_HANDLE vgcHdl;
    
    DBG_ENTER(("HTTP_API_RP_SessionCreate"));
    DBG_PRINT_PARAMS((" - bilatAuthHandle = 0x%x", bilatAuthHandle));
    
    /* Remove one MISRA warning */
    NOT_MODIFIED(bilatAuthHandle);
    
    if (bilatAuthHandle == NULL)
    {
      handle = NULL;
    }
    else
    {
      vgcHdl = * ( (VGC_RP_HANDLE *) bilatAuthHandle);
    
      handle = (HTTP_API_Handle_t *) curl_easy_init();

      HTTP_MutexCreate(handle);

      if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DNS_USE_GLOBAL_CACHE, true )) != HTTP_API_E_OK)
      {
          DBG_PRINT_W(("Cannot set global DNS cache.\n"));
      }

      if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DNS_CACHE_TIMEOUT, gHTTP_DNSCacheTTL )) != HTTP_API_E_OK)
      {
          DBG_PRINT_W(("Cannot set the TTL of the DNS cache. Default value in libcurl is 60s.\n"));
      }

#ifdef HTTP_ENABLE_LIBCURL_LOGS
      if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_VERBOSE, 1 )) != HTTP_API_E_OK)
      {
          DBG_PRINT_W(("Cannot set the verbose option.\n"));
      }

      if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DEBUGFUNCTION, debugFunction )) != HTTP_API_E_OK)
      {
          DBG_PRINT_W(("Cannot set the debug function.\n"));
      }
#endif /* HTTP_ENABLE_LIBCURL_LOGS */

      /* Do not test (handle == NULL), it is done in HTTP_RP_VgcObjectSet()
       (and we gain one branch for gcov) */
      status = HTTP_RP_VgcObjectSet(handle, vgcHdl);
      if ( !SYSTEM_STATUS_IS_OK(status) )
      {
        if (handle != NULL)
        {
          HTTP_MutexDestroy(handle);
        }

        DBG_PRINT_F(("Cannot associate VGC handle to session handle"));
        /* Do not test (handle == NULL), it is done in curl_easy_cleanup */
        curl_easy_cleanup((CURL *) handle);
        handle = NULL;
      }
    }
    DBG_RETURN(("HTTP_API_RP_SessionCreate"), handle);
}



void HTTP_API_RP_SessionDestroy(HTTP_API_Handle_t * handle)
{
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    HTTP_RP_RequestInfo_t *reqInfo = NULL;
    CURLM     *multi = NULL;
    CURLMcode  curlmRet;
    
    DBG_ENTER(("HTTP_API_RP_SessionDestroy"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));

    if (!handle)
    {
        DBG_VOID_RETURN(("HTTP_API_RP_SessionDestroy"));
    }
    
    /* Check if this easy handle is associated to a multi handle, 
       if so remove the association */
    (void)SYSTEMUTIL_THR_MutexLock(&HTTP_RP_MultiHandleMutex);
    multi = curl_http_rp_get_multi(handle);
    if (multi)
    {
        curlmRet = curl_multi_remove_handle(multi, handle);
        if (CURLM_OK != curlmRet)
            {DBG_PRINT_E(("Cannot remove easy handle %#x from multi handle %#x", handle, multi));}
    }

    while ( SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != (l_node = SYSTEMUTIL_DLIST_Find(httpRpRequestList, (void *)handle, HTTP_RP_HldMatch)))
    {
        reqInfo = (HTTP_RP_RequestInfo_t *) SYSTEMUTIL_DLIST_NodeGet(l_node);
        if (NULL != reqInfo)
        {
            DBG_PRINT_E(("EASY HANDLE WAS IN REQUEST INFO LIST! Remove it."));
            (void)HTTP_API_RP_RequestHandleFree((HTTP_API_RP_RequestHandle_t *)reqInfo);
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&HTTP_RP_MultiHandleMutex);

    HTTP_MutexDestroy(handle);

    curl_easy_cleanup((CURL *) handle);

    DBG_VOID_RETURN(("HTTP_API_RP_SessionDestroy"));
}

/* Performs request asynchronously */
SYSTEM_STATUS HTTP_API_RP_Perform(HTTP_API_Handle_t * handle,
                                         HTTP_API_RP_RequestHandle_t **requestHandle,
                                         void *httpTag,
                                         HTTP_API_RP_NotificationCB_t httpCB,
                                         uint32_t encryptionFlags)
{
  SYSTEM_STATUS status = HTTP_API_E_OK;
  SYSTEMUTIL_DLIST_ListNode_t listNode;
  HTTP_RP_RequestInfo_t *requestInfo;
  
  DBG_ENTER(("HTTP_API_RP_Perform"));
  DBG_PRINT_PARAMS((" - handle = 0x%x", handle));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  DBG_PRINT_PARAMS((" - httpTag = 0x%x", httpTag));
  DBG_PRINT_PARAMS((" - httpCB = 0x%x", httpCB));
  DBG_PRINT_PARAMS((" - encryptionFlags = 0x%x", encryptionFlags));
  
  *requestHandle = NULL;
  
  /* Maybe some protection should be included here. Now that the asynchronous perform 
     has been called, the caller MUST NOT set options on this session */
  
  /* Check thread exists, if it does not create it. */
  if (!bHTTP_RP_PerformThreadCreated)
  {
    status = HTTP_RP_PerformThreadCreate();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
      DBG_PRINT_F(("Cannot create thread, status = %#x\n", status));
      status = HTTP_API_E_INTERNAL_ERROR;
      goto exit;
    }
  }

  /* If there are too many transfers in progress, return HTTP_API_RP_STATUS_NO_MORE_CONNECTIONS */
  HTTP_RP_INCREASE_RUNNING_TRANSFERS(status);

  if (SYSTEM_STATUS_IS_OK(status))
  {
    /* Create and initialize information structure for the request */
    requestInfo = prvHTTP_MEMMAN_Malloc(sizeof(*requestInfo));
    if (NULL == requestInfo)
    {
      DBG_PRINT_F(("Allocation failed"));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
      memset(requestInfo, 0, sizeof(*requestInfo));
      requestInfo->handle          = handle;
      requestInfo->httpRpCallback  = httpCB;
      requestInfo->httpTag         = httpTag;
      requestInfo->encryptionFlags = (uint8_t)encryptionFlags;
      requestInfo->state           = REQUEST_STATE_PENDING;
    
      /* Create list node and initialize it with request info */
      status = SYSTEMUTIL_DLIST_NodeCreate(&listNode, gHTTP_SUCtx, (void *) requestInfo);
      if (status != SYSTEMUTIL_STATUS_OK)
      {
        DBG_PRINT_F(("List node cannot be created, status = %#x\n", status));
        prvHTTP_MEMMAN_Free(requestInfo);
        status = HTTP_API_E_INTERNAL_ERROR;
      }
      else
      {
        /* Insert node at the end of the list */
        status = SYSTEMUTIL_DLIST_Append(httpRpRequestList, listNode);
        if (status != SYSTEMUTIL_STATUS_OK)
        {
          DBG_PRINT_F(("Insertion in list failed, status = %#x\n", status));
          /* Destroy node */
#if defined(DEBUG) || defined(RELEASE_DBG)
          status = SYSTEMUTIL_DLIST_NodeDestroy(listNode);
          if (SYSTEMUTIL_STATUS_OK != status)
             {DBG_PRINT_F(("Cannot destroy list node"));}
#else
          (void) SYSTEMUTIL_DLIST_NodeDestroy(listNode);
#endif /* defined(DEBUG) || defined(RELEASE_DBG) */

          prvHTTP_MEMMAN_Free(requestInfo);
          status = HTTP_API_E_INTERNAL_ERROR;
        }
        else
        {
          /* Return a request handle */
          *requestHandle = (HTTP_API_RP_RequestHandle_t *) requestInfo;
          DBG_PRINT_I(("The RP request handle is 0x%x", requestInfo));
          
          /* sem_post to wake up the thread if it is not active */
          (void)sem_post(&HTTP_RP_PerformThreadSem);
          
          status = HTTP_API_E_OK;
        }
      }
    }
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        HTTP_RP_DECREASE_RUNNING_TRANSFERS();
    }
  }
exit:
  DBG_RETURN(("HTTP_API_RP_Perform"), status);
}


/* Get number of headers received */
SYSTEM_STATUS HTTP_API_RP_HeaderGetNumber (HTTP_API_RP_RequestHandle_t *requestHandle,
                                           uint32_t                    *headerNumber)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status;
  SYSTEMUTIL_DLIST_Count_t listCount;
  
  DBG_ENTER(("HTTP_API_RP_HeaderGetNumber"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  DBG_PRINT_PARAMS((" - headerNumber = 0x%x", headerNumber));
  
  /* Get number of elements */
  if( requestInfo == NULL)
  {
    status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
  }
  else
  {
    status =  SYSTEMUTIL_DLIST_Count(requestInfo->headerList, &listCount);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
      DBG_PRINT_F(("Cannot get number of elements in header list"));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
      *headerNumber = (uint32_t) listCount;
      status = HTTP_API_E_OK;
    }
  }
  
  DBG_RETURN(("HTTP_API_RP_HeaderGetNumber"), status);
}


/* Get number of headers received */
uint32_t HTTP_API_RP_HeaderGet (HTTP_API_RP_RequestHandle_t *requestHandle,
                                HTTP_API_RP_Header_t        *headerHandle,
                                uint32_t                     headerNumber)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status;
  SYSTEMUTIL_DLIST_Count_t     listCount;
  SYSTEMUTIL_DLIST_ListNode_t  listNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
  HTTP_RP_header_t *headerContainer;
  uint32_t copiedHeaders = (uint32_t)0;
  uint32_t headerNb = (uint32_t)0;
  
  DBG_ENTER(("HTTP_API_RP_HeaderGet"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  DBG_PRINT_PARAMS((" - headerHandle = 0x%x", headerHandle));
  DBG_PRINT_PARAMS((" - headerNumber = %u", headerNumber));
  
  /* Get number of elements */
  if(requestInfo == NULL)
  {
    status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
  }
  else
  {
    status = SYSTEMUTIL_DLIST_Count(requestInfo->headerList, &listCount);
    if (SYSTEMUTIL_STATUS_OK != status)
    {
      DBG_PRINT_F(("Cannot get number of elements in header list"));
    }
    else
    {
      /* Copy min(headerNumber, listCount) headers */
      headerNb = (listCount <= headerNumber) ? listCount : headerNumber;
      listNode = SYSTEMUTIL_DLIST_First(requestInfo->headerList);
      while ((copiedHeaders < headerNb) && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != listNode))
      {
        headerContainer = (HTTP_RP_header_t *) SYSTEMUTIL_DLIST_NodeGet(listNode);
        if (NULL == headerContainer)
        {
          listNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE; /* To notify the error and exit the loop - replaces a break */
          DBG_PRINT_E(("Cannot data from list node"));
        }
        else
        {
          headerHandle[copiedHeaders].header = headerContainer->data;
          headerHandle[copiedHeaders].size   = (uint32_t) headerContainer->size;
          copiedHeaders++;
          listNode = SYSTEMUTIL_DLIST_Next(requestInfo->headerList, listNode);
#if defined(DEBUG) || defined(RELEASE_DBG)
          if ((listNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (copiedHeaders < headerNb))
            {DBG_PRINT_E(("Cannot get next list node"));}
          if ((listNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (copiedHeaders == headerNb))
            {DBG_PRINT_E(("SYSTEMUTIL returned an element after the last one !"));}
#endif /* defined(DEBUG) || defined(RELEASE_DBG) */
        }
      }
    }
  }
  
  /* Two errors from the while loop : 
     1. An error occured before the end of the list, while getting data from
        node or while getting next list node (both led to copiedHeaders < headerNb).
     2. Very unlikely : SYSTEMUTIL returned an element after the last element.
  */
  if ( (!SYSTEM_STATUS_IS_OK(status)) ||
       (copiedHeaders < headerNb)     ||
      ((copiedHeaders == headerNb) && (listNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)) )
    {copiedHeaders = (uint32_t)0;}
    
  DBG_RETURN(("HTTP_API_RP_HeaderGet"), copiedHeaders);
}

/* Free received headers */
SYSTEM_STATUS HTTP_API_RP_HeaderFree (HTTP_API_RP_RequestHandle_t *requestHandle)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status;
  
  DBG_ENTER(("HTTP_API_RP_HeaderFree"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  if(requestInfo == NULL)
  {
    status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
  }
  else
  {
    status = HTTP_RP_DataListDestroy(requestInfo->headerList);
    requestInfo->headerList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    if (!SYSTEM_STATUS_IS_OK(status))
    {  
      DBG_PRINT_E(("Error while destroying header list")); 
    }
  }

  DBG_RETURN(("HTTP_API_RP_HeaderFree"), status);
}




/* Get total size of received data chunks */
uint32_t HTTP_API_RP_DataGetLen (HTTP_API_RP_RequestHandle_t *requestHandle)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status;
  int32_t dataLen = 0;
  
  DBG_ENTER(("HTTP_API_RP_DataGetLen"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  
  /* Process each node of the list with HTTP_API_RP_ProcessListToGetDataLen to get data size */
  if(requestInfo == NULL)
  {
    status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
  }
  else
  {
    status = SYSTEMUTIL_DLIST_Process(requestInfo->dataList,
                                    (void *)(&dataLen),
                                    HTTP_RP_ProcessListToGetDataLen);
  }

  if ((!SYSTEM_STATUS_IS_OK(status)) || (dataLen == -1))
    {dataLen = 0;}
  
  DBG_RETURN(("HTTP_API_RP_DataGetLen"), (uint32_t) dataLen);
}



/* Get all data chunks reassembled */
uint32_t HTTP_API_RP_DataGet (HTTP_API_RP_RequestHandle_t *requestHandle, char* data, uint32_t dataLen)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status = HTTP_API_E_OK;
  int32_t dataLenCopied = 0; /* Value -1 is used internally to signal an error, then
                                it is possibly changed at the end of the function */
  void *array[3];
  char *p = data;
  uint32_t dataLenRequested = dataLen;
  
  DBG_ENTER(("HTTP_API_RP_DataGet"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  DBG_PRINT_PARAMS((" - data = 0x%x", data));
  DBG_PRINT_PARAMS((" - dataLen = %u", dataLen));
  
  /* Pass buffer and requested length to processing function */
  array[0] = (void *) (&p);
  array[1] = (void *) (&dataLenRequested);
  array[2] = (void *) (&dataLenCopied);

  /* Process each node of the list with HTTP_API_RP_ProcessListToGetData to get data */
  if (requestInfo == NULL)
  {
    status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
    dataLenCopied = -1;
  }
  else
  {
    /* Copy data into provided buffer, if requested */
    if (data != NULL)
    {
      status = SYSTEMUTIL_DLIST_Process(requestInfo->dataList,
                                        (void *)array,
                                        HTTP_RP_ProcessListToGetData);
      /* There are 2 possible errors : the two tested in the 'if' below and "dataLenCopied = -1".
      As dataLenCopied = -1 is chosen in HTTP_API_RP_DataGet() as the way to report an error at the end,
      there is no need to test it in the 'if' */
      if ( (!SYSTEM_STATUS_IS_OK(status)) || ((uint32_t) dataLenCopied < dataLenRequested) )
      {
        dataLenCopied = -1;
      }
    }
    
    /* Free data, destroy data list */
    status = HTTP_RP_DataListDestroy(requestInfo->dataList);
    requestInfo->dataList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    if (!SYSTEM_STATUS_IS_OK(status))
    {  
      DBG_PRINT_E(("Error while destroying data list"));
      dataLenCopied = -1;
    }
  }
  
  /* If data != NULL, signal error by returning zero. If data == NULL, signal error by returning non zero */
  if ( -1 == dataLenCopied )
  {
    if (NULL != data)
    {
      dataLenCopied = 0;
    }
  }
  
  DBG_RETURN(("HTTP_API_RP_DataGet"), (uint32_t) dataLenCopied);
}


/* Free the RP Request Info handle */
uint32_t HTTP_API_RP_RequestHandleFree (HTTP_API_RP_RequestHandle_t *requestHandle)
{
  HTTP_RP_RequestInfo_t * requestInfo = (HTTP_RP_RequestInfo_t *) requestHandle;
  SYSTEM_STATUS status = HTTP_API_E_BAD_FUNCTION_ARGUMENT;
  
  DBG_ENTER(("HTTP_API_RP_RequestHandleFree"));
  DBG_PRINT_PARAMS((" - requestHandle = 0x%x", requestHandle));
  
  /* Process each node of the list with HTTP_API_RP_ProcessListToGetDataLen to get data size */
  if(requestInfo == NULL)
  {
    DBG_PRINT_E(("Error : either invalid request handle, or error occurred during transfer, or transfer not yet completed"));
  }
  else
  {
    SYSTEMUTIL_DLIST_ListNode_t l_node;

    l_node = SYSTEMUTIL_DLIST_Find(httpRpRequestList, (void *)requestInfo, HTTP_RP_RequestHldMatch);
    if (l_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
      status = SYSTEMUTIL_DLIST_Remove(httpRpRequestList, l_node);
      if (!SYSTEM_STATUS_IS_OK(status))
      {
        DBG_PRINT_E(("Failed to remove the request handle node, status = %#x", status));
      }
      else
      {
        status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
          DBG_PRINT_E(("Failed to remove the request handle node, status = %#x", status));
        }
        else
        {
          if ((requestInfo->state == REQUEST_STATE_PENDING) || (requestInfo->state == REQUEST_STATE_ACTIVE))
          {
              DBG_PRINT_E(("PENDING or ACTIVE transfer. Decrement counter."));
              HTTP_RP_DECREASE_RUNNING_TRANSFERS();
          }
          /* l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE; */
          /* Free data, destroy data list */
          /* Free received headers */
          HTTP_RP_RequestInfoCleanUp(requestInfo);
          /* requestInfo->state = REQUEST_STATE_CANCELLED; */

          memset(requestInfo, 0, sizeof(*requestInfo));    

          prvHTTP_MEMMAN_Free(requestInfo);
          requestInfo = NULL;

          status = HTTP_API_E_OK;
        }
      }
      if (!SYSTEM_STATUS_IS_OK(status))
      {
        status = HTTP_API_E_INTERNAL_ERROR;
      }
    }
    else
    {
      DBG_PRINT_W(("Failed to find the request handle node"));
    }
  }
  
  DBG_RETURN(("HTTP_API_RP_RequestHandleFree"), status);
}





SYSTEM_STATUS HTTP_API_RP_BilateralAuthenticationDo (HTTP_API_RP_BilateralAuthentication_Handle_t **bilatAuthHandle,
                                                     char              * url,
                                                     HTTP_RP_APP_ID_t  * appId)
{
  SYSTEM_STATUS    status = HTTP_API_E_OK;
  SYSTEM_STATUS    cleanStatus;
  VGC_RP_HANDLE    backChanHdl =(VGC_RP_HANDLE)0;
  uint8_t          challengeForAusHeader       [VGC_RP_MAX_CHALLENGE_LENGTH + 6U]; /* 5 for "B-A: ", 1 for '\0' */
  uint8_t          responseToAusChallengeHeader[VGC_RP_MAX_RESPONSE_LENGTH  + 6U]; /* 5 for "C-A: ", 1 for '\0' */
  uint8_t          initStage = (uint8_t)0;
  SYSTEMUTIL_DLIST_List_t   headerList = NULL;
  HTTP_API_Handle_t        *handle     = NULL;
  
  DBG_ENTER(("HTTP_API_RP_BilateralAuthenticationDo"));
  DBG_PRINT_PARAMS((" - bilatAuthHandle = 0x%x", bilatAuthHandle));
  DBG_PRINT_PARAMS((" - url = 0x%x (\"%s\")", url, url));
  DBG_PRINT_PARAMS((" - appId = 0x%x", appId));
  
  /* Create a session handle for http requests to AUS */
  handle = HTTP_API_SessionCreate();
  if (NULL == handle)
  {
    DBG_PRINT_F(("Session creation failed, status = %#x\n", status));
    status = HTTP_API_E_INTERNAL_ERROR;
  }
  else
  {
    /* VGC initialization */
    memset(challengeForAusHeader, 0, sizeof (*challengeForAusHeader));
    status = HTTP_RP_BilatAuth_VgcInit(handle, appId, &backChanHdl, (uint8_t *) challengeForAusHeader + 5, &initStage);
    if (!(SYSTEM_STATUS_IS_OK(status)))
    {
      DBG_PRINT_F(("VGC initialization failed, status = %#x\n", status));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
  }
  
  if ( SYSTEM_STATUS_IS_OK(status) )
  {
    /* Create list to store headers received from AUS */
    status = SYSTEMUTIL_DLIST_Create(&headerList, gHTTP_SUCtx, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    if (status != SYSTEMUTIL_STATUS_OK)
    {
      DBG_PRINT_F(("Cannot create header list, status = %d\n", status));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
    else
    {
      /***********************/
      /* STB bilateral login */
      /***********************/
  
      /* Prepare the header containing the challenge for the AUS */
      memcpy((char *) challengeForAusHeader, "B-A: ", (size_t)5);
      challengeForAusHeader[sizeof(challengeForAusHeader) - (size_t)1] = (uint8_t)('\0');
      
      status = HTTP_RP_BilatAuth_LoginReq(handle, url, challengeForAusHeader, headerList);
      
      if (!(SYSTEM_STATUS_IS_OK(status)))
        {DBG_PRINT_F(("HTTP_RP_BilatAuth_LoginReq failed, status = %#x\n", status));}
      else
      {
        /* Check AUS response to bilateral login */
        status = HTTP_RP_BilatAuth_CheckAusResponse(headerList);
        if (!(SYSTEM_STATUS_IS_OK(status)))
          {DBG_PRINT_F(("Bilateral login request rejected by AUS"));}
        else
        {
          /* No error headers, get AUS response from headers, have it processed by VGC */
          memset(responseToAusChallengeHeader, 0, sizeof (*responseToAusChallengeHeader));
          status = HTTP_RP_BilatAuth_ProcessLoginResponse(headerList, responseToAusChallengeHeader + 5, backChanHdl);
          if (!(SYSTEM_STATUS_IS_OK(status)))
            {DBG_PRINT_F(("Failed to process bilateral login response"));}
          else
          {
            
            /****************/
            /* STB Continue */
            /****************/
            
            /* Empty header list of headers received from AUS */
            status = HTTP_RP_DataListEmpty(headerList);
            if (!(SYSTEM_STATUS_IS_OK(status)))
              {DBG_PRINT_F(("Failed to empty header list, status = %#x\n", status));}
            else
            {
              /* Prepare the header containing response to AUS challenge */
              memcpy((char *) responseToAusChallengeHeader, "C-A: ", (size_t)5);
              responseToAusChallengeHeader[sizeof(responseToAusChallengeHeader) - (size_t)1] = (uint8_t)('\0');
      
              status = HTTP_RP_BilatAuth_ContinueReq(handle, url, responseToAusChallengeHeader);
              if (!(SYSTEM_STATUS_IS_OK(status)))
                {DBG_PRINT_F(("HTTP_RP_BilatAuth_ContinueReq failed, status = %#x\n", status));}
              else
              {
                /* Check AUS response to bilateral login */
                status = HTTP_RP_BilatAuth_CheckAusResponse(headerList);
                if (!(SYSTEM_STATUS_IS_OK(status)))
                  {DBG_PRINT_F(("Continue request rejected by AUS"));}
                else
                {
                  /* No error headers, check authentication is completed */
                  status = HTTP_RP_BilatAuth_ProcessContinueResponse(headerList);
                  if (!(SYSTEM_STATUS_IS_OK(status)))
                    {DBG_PRINT_F(("Failed to process bilateral login response"));}
                  else
                  {
                    /* Bilateral authentication completed */
                  }
                }
              }
            }
          }
        }
      }
    }
  }

  
  /************/
  /* Clean up */
  /************/  
  
  /* Free header list */
  if (headerList != NULL)
  {
    cleanStatus = HTTP_RP_DataListDestroy(headerList);
    if (!(SYSTEM_STATUS_IS_OK(cleanStatus)))
    {
      DBG_PRINT_F(("Freeing header list failed, status = %#x\n", cleanStatus));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
  }
  
  /* Tell VGC we're done with bilateral auth */
  if (initStage == (uint8_t)3)
  {
    cleanStatus = VGC_RP_BackChannel_ExitBilateralAuthentication(backChanHdl);
    if (VGC_RP_STATUS_OK != cleanStatus)
    {
      DBG_PRINT_F(("VGC_RP_BackChannel_ExitBilateralAuthentication failed, status = %#x\n", cleanStatus));
      status = HTTP_API_E_INTERNAL_ERROR;
    }
  }
  
  /* Destroy session */
  HTTP_API_SessionDestroy(handle);
  
  /* If everything went all right, we must keep the backChanHdl */
  if ( SYSTEM_STATUS_IS_OK(status) )
  {
    /* Allocate memory for the VGC object (also called back channel handle) but return
       an opaque type to the caller */
    *bilatAuthHandle = (HTTP_API_RP_BilateralAuthentication_Handle_t *) prvHTTP_MEMMAN_Malloc(sizeof (backChanHdl) );
    if (NULL == *bilatAuthHandle)
    {
      DBG_PRINT_F(("Allocation failed"));
      status = HTTP_API_E_OUT_OF_MEMORY;
    }
    else
    {
      * ( (VGC_RP_HANDLE *) (*bilatAuthHandle) ) = backChanHdl;
    }
  }
  else
  {
    if ( initStage >= (uint8_t)2 )
    {
#if defined(DEBUG) || defined(RELEASE_DBG)
      cleanStatus = VGC_RP_BackChannel_DestroyObject(backChanHdl);
      if (VGC_RP_STATUS_OK != cleanStatus)
      {
        DBG_PRINT_F(("Cannot destroy VGC handle"));
      }
#else
      (void) VGC_RP_BackChannel_DestroyObject(backChanHdl);
#endif /* defined(DEBUG) || defined(RELEASE_DBG) */
    }
    if ( initStage >= (uint8_t)1 )
    {
      (void) VGC_RP_Term();
    }
  }
  
  DBG_RETURN(("HTTP_API_RP_BilateralAuthenticationDo"), status);
}



/* Clean up bilateral authentication session */
SYSTEM_STATUS HTTP_API_RP_BilateralAuthenticationCleanup (HTTP_API_RP_BilateralAuthentication_Handle_t *bilatAuthHandle)
{
  VGC_RP_HANDLE *vgcHdl = (VGC_RP_HANDLE *) bilatAuthHandle;
  SYSTEM_STATUS  status = HTTP_API_E_OK;
  VGC_RP_STATUS  vgcStatus;
  
  DBG_ENTER(("HTTP_API_RP_BilateralAuthenticationCleanup"));
  DBG_PRINT_PARAMS((" - bilatAuthHandle = 0x%x", bilatAuthHandle));
  
  /* Destroy VGC object */
  vgcStatus = VGC_RP_BackChannel_DestroyObject (*vgcHdl);
  if ( !(SYSTEM_STATUS_IS_OK(vgcStatus)) )
  {
    DBG_PRINT_F(("Cannot destroy VGC handle"));
    status = HTTP_API_E_INTERNAL_ERROR;
  }
  
  /* Terminate VGC_RP interface */
  (void) VGC_RP_Term();
  
  /* Free handle */
  prvHTTP_MEMMAN_Free(bilatAuthHandle);
  
  DBG_RETURN(("HTTP_API_RP_BilateralAuthenticationCleanup"), status);
}
