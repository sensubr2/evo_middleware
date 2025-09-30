/*
 * Copyright (c) NDS Limited 2009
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
/**********************************************************************/


#include <stdint.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/select.h>
#include <unistd.h>
#include <stdarg.h>
#include <memman_api.h>
#include <http_cmn_su.h>
//#include <systemutil_mempool.h>

#include <http_api_int.h>

#include <http_api.h>
#include <http_int.h> /* Contains the prototypes of the functions defined in this file */
#include <http_dbg.h>
#include <http_mem.h>
#include <curl_http/curl_http.h>
#include <http_libcurl.h>
#include <xstd.h>

/***********************************Static functions declarations ****************************/


/***********************************Non-static functions implementations********************************/

/* Return the mutex that protects the HTTP handle. */
SYSTEMUTIL_THR_Mutex_t * HTTP_MutexGet(HTTP_API_Handle_t *handle)
{
  return ( (SYSTEMUTIL_THR_Mutex_t *) (void *) curl_http_mutex_get((CURL *) handle) );
}

/* Associate the mutex used to protect the handle to the handle. */
SYSTEM_STATUS HTTP_MutexSet(HTTP_API_Handle_t *handle, SYSTEMUTIL_THR_Mutex_t *mutex)
{
  return ConvErrorCodeLib2HTTP((uint8_t)curl_easy_setopt((CURL *) handle, CURLOPT_SET_MUTEX, (void *) mutex));
}

/* If a list of custom headers has been set, returns it, otherwise NULL */
HTTP_API_Slist_t * HTTP_CustomHeadersGet(HTTP_API_Handle_t *handle)
{
  return ( (HTTP_API_Slist_t *) (void *) curl_http_custom_headers_get((CURL *) handle) );
}

/* Associate list of custom headers with session handle.
   This function is used internally to bypass the call to HTTP_DefaultHeadersListMake
   in HTTP_API_Setopt */
static SYSTEM_STATUS HTTP_CustomHeadersSet_Internal(HTTP_API_Handle_t *handle, HTTP_API_Slist_t *headerList)
{
  return ConvErrorCodeLib2HTTP((uint8_t)curl_easy_setopt((CURL *) handle, CURLOPT_HTTPHEADER, (void *) headerList));
}


/* If info on default headers has been set, returns it, otherwise NULL */
HTTP_Default_Headers_Info_t * HTTP_DefaultHeadersInfoGet(HTTP_API_Handle_t *handle)
{
   char * hdr_info_ret = NULL;

   (void)HTTP_Get_Default_Headers_Info(handle,
                                       &hdr_info_ret);

  return ((HTTP_Default_Headers_Info_t *)(void*)hdr_info_ret);
}


/* Associate list of default headers with session handle */
SYSTEM_STATUS HTTP_DefaultHeadersInfoSet(HTTP_API_Handle_t *handle, HTTP_Default_Headers_Info_t *info)
{
   return HTTP_Set_Default_Headers_Info(handle,
                                        (char *)(void *)info);
}

/* Make list of default headers, removing possible duplicate headers by comparing
   with custom headers (custom headers prevail) */
void HTTP_DefaultHeadersListMake (HTTP_API_Handle_t * handle)
{
  HTTP_Default_Headers_Info_t *info;
  HTTP_API_Slist_t            *customList;
  HTTP_API_Slist_t            *customList2;
  HTTP_API_Slist_t            *lastDfltHdrPicked = NULL;
  char                        *header;
  uint32_t  loopCount;
  int       headerFound;
  int       semiColonIndex;
  
  DBG_ENTER(("HTTP_DefaultHeadersListMake"));
  
  /* Get default headers info */
  info = HTTP_DefaultHeadersInfoGet(handle);
  if (NULL == info)
  {
    /* No default headers, so nothing to do */
    DBG_VOID_RETURN(("HTTP_DefaultHeadersListMake"));
  }
  if (false == info->hdrSet)
  {
    /* No default headers, so nothing to do */
    DBG_VOID_RETURN(("HTTP_DefaultHeadersListMake"));
  }  
  /* Get custom headers list */
  customList = HTTP_CustomHeadersGet(handle);
  if (NULL == customList)
  {
    /* Chain the list of default headers to include all of them */
    for (loopCount = 0U ; loopCount < gHTTP_defaultHeadersNumber ; loopCount++)
    {
      if ( loopCount != (gHTTP_defaultHeadersNumber - 1U) )
      {
        ((info->hdrArray)[loopCount]).next = &((info->hdrArray)[loopCount + 1U]);
      }
    }
    ((info->hdrArray)[gHTTP_defaultHeadersNumber - 1U]).next = NULL;
    info->hdrList = info->hdrArray;
    DBG_VOID_RETURN(("HTTP_DefaultHeadersListMake"));
  }
  
  /* From here, there are both custom headers and default headers */
  
  /* Reset pointer on first element of default headers list */
  info->hdrList = NULL;
  
  /* Compare each default header to all custom headers */
  for (loopCount = 0U; loopCount < gHTTP_defaultHeadersNumber ; loopCount++)
  {
    headerFound = 0;
    customList2 = customList;
    /* Go through custom headers list */
    do
    {
      /* Find semicolon, then compare the beginnings of the buffers up to the semi-colon */
      header = gHTTP_defaultHeaders[loopCount];
      semiColonIndex = 0;
      while( (header[semiColonIndex] != ':') && (header[semiColonIndex] != '\0') )
      {
        semiColonIndex++;
      }
      if ( ':' == header[semiColonIndex] )
      {
        if (0 == strncmp( gHTTP_defaultHeaders[loopCount], customList2->data, (size_t) semiColonIndex + 1U))
        {
          headerFound = 1;
        }
      }
      customList2 = customList2->next;
    }
    while( (0 == headerFound) && (customList2 != NULL) );
    
    /* If the default header was not in the custom headers, include it in the list of default headers */
    if (0 == headerFound)
    {
      if (NULL == lastDfltHdrPicked)
      {
        /* Store the address of the first default header */
        info->hdrList = &(info->hdrArray[loopCount]);
      }
      else
      {
        /* Chain the end of the current list previously found header with new header */
        lastDfltHdrPicked->next = &(info->hdrArray[loopCount]);
      }
      /* Update address of last default header chosen */
      lastDfltHdrPicked = &(info->hdrArray[loopCount]);
    }
  }
  
  /* Terminate the chained list */
  if (lastDfltHdrPicked != NULL)
  {
    lastDfltHdrPicked->next = NULL;
  }
  
  DBG_VOID_RETURN(("HTTP_DefaultHeadersListMake"));
}


/* Add default headers to the custom header list */
void  HTTP_DefaultHeadersAppend(HTTP_API_Handle_t * handle)
{
  SYSTEM_STATUS                status = HTTP_API_E_OK;
  HTTP_Default_Headers_Info_t *info;
  HTTP_API_Slist_t            *customList;
  HTTP_API_Slist_t            *customList2;
  
  DBG_ENTER(("HTTP_DefaultHeadersAppend"));
  
  /* Get default headers info */
  info = HTTP_DefaultHeadersInfoGet(handle);
  if (NULL == info)
  {
    /* No default headers, so nothing to do */
    DBG_VOID_RETURN(("HTTP_DefaultHeadersAppend"));
  }
  if (false == info->hdrSet)
  {
    /* No default headers, so nothing to do */
    DBG_VOID_RETURN(("HTTP_DefaultHeadersAppend"));
  }
  
  customList = HTTP_CustomHeadersGet(handle);
  if (NULL == customList)
  {
    /* No custom headers. Just set the list of default headers as the custom headers */
    status = HTTP_CustomHeadersSet_Internal(handle, info->hdrList);
    if (status != HTTP_API_E_OK)
    {
      DBG_PRINT_E(("Cannot set custom headers. This error should not happen, HTTP_API_Setopt cannot fail with option HTTP_API_OPT_HTTPHEADER"));
    }
    DBG_VOID_RETURN(("HTTP_DefaultHeadersAppend"));
  }
  
  /* From here, there are both custom headers and default headers */
  
  /* Find last element of custom header list */
  customList2 = customList;
  while (customList2->next != NULL)
  {
    customList2 = customList2->next;
  }
  /* Chain last custom header to first default header */
  customList2->next = info->hdrList;
  
  DBG_VOID_RETURN(("HTTP_DefaultHeadersAppend"));
}


/* Remove default headers from custom header list */
SYSTEM_STATUS HTTP_DefaultHeadersRemove(HTTP_API_Handle_t * handle)
{
  SYSTEM_STATUS                status = HTTP_API_E_OK;
  HTTP_Default_Headers_Info_t *info;
  HTTP_API_Slist_t            *customList;
  HTTP_API_Slist_t            *customList2;
  
  DBG_ENTER(("HTTP_DefaultHeadersRemove"));
  
  /* Get default headers info */
  info = HTTP_DefaultHeadersInfoGet(handle);
  if (NULL == info)
  {
    /* No default headers, so nothing to do */
    DBG_RETURN(("HTTP_DefaultHeadersRemove"), status);
  }
  if (false == info->hdrSet)
  {
    /* No default headers, so nothing to do */
    DBG_RETURN(("HTTP_DefaultHeadersRemove"), status);
  }
  
  customList = HTTP_CustomHeadersGet(handle);
  if (info->hdrList == customList)
  {
    /* Default headers == custom headers, so there were no custom headers.
       Just unset the list of default headers */
    status = HTTP_CustomHeadersSet_Internal(handle, NULL);
    if (status != HTTP_API_E_OK)
    {
       DBG_PRINT_E(("Cannot set custom headers. This error should not happen, HTTP_API_Setopt cannot fail with option HTTP_API_OPT_HTTPHEADER"));
    }
    DBG_RETURN(("HTTP_DefaultHeadersRemove"), status);
  }
  
  /* From here, there are both custom headers and default headers */
  
  /* Find last element of custom header list */
  customList2 = customList;
  while ((customList2 != NULL) && (customList2->next != info->hdrList))
  {
    customList2 = customList2->next;
  }

  if (customList == NULL)
  {
    status = HTTP_API_E_INTERNAL_ERROR;
    DBG_PRINT_E(("HTTP_DefaultHeadersRemove: Custom Header list is NULL."));
  }
  else if(customList2 == NULL)
  {
    status = HTTP_API_E_INTERNAL_ERROR;
    DBG_PRINT_E(("HTTP_DefaultHeadersRemove: Default Header list not found in Custom Header list."));
  }
  else
  {
    /* Unchain last custom header from first default header */
    customList2->next = NULL;
  }
  
  DBG_RETURN(("HTTP_DefaultHeadersRemove"), status);
}


/* Read default headers from configuration file */
SYSTEM_STATUS HTTP_DefaultHeadersReadFromConfigFile (void)
{
    SYSTEMCONFIG_HANDLE sysConfHdl = (SYSTEMCONFIG_HANDLE)0;
    char *readBuffer = NULL;
    char *headerIdStr= NULL;
    size_t headerIdStrLen = strlen(SYSCONFIG_HTTP_DEFAULT_HEADERS_PREFIX_STR) + 3U;
    uint32_t headerLen;
    uint32_t loopCount;
    SYSTEM_STATUS status = HTTP_API_E_INTERNAL_ERROR;
    
    DBG_ENTER(("HTTP_DefaultHeadersReadFromConfigFile"));
    
    
    /* Open the configuration file for the HTTP component */
    if (SYSTEMCONFIG_OpenFile(SYSCONFIG_HTTP_FILENAME, &sysConfHdl) != SYSTEMCONFIG_STATUS_OK)
    {
        DBG_PRINT_E(("Cannot open the configuration file !"));
        DBG_RETURN(("HTTP_API_DefaultHeadersSet"), HTTP_API_E_INTERNAL_ERROR);
    }

    /* Get the number of default headers */
    if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_DEFAULT_HEADERS_STR, SYSCONFIG_HTTP_DEFAULT_HEADERS_NUMBER_STR, &gHTTP_defaultHeadersNumber) !=
        SYSTEMCONFIG_STATUS_OK)
    {
        DBG_PRINT_E(("Unable to find " SYSCONFIG_HTTP_DEFAULT_HEADERS_NUMBER_STR " property in the configuration file"));
    }
    else
    {
      if (0U == gHTTP_defaultHeadersNumber)
      {
          DBG_PRINT_E(("Number of default headers in configuration file = zero"));
      }
      else
      {
        /*  Check there are not too many headers */
        if (gHTTP_defaultHeadersNumber >= 100U)
        {
          DBG_PRINT_E(("Too many default headers : %d", gHTTP_defaultHeadersNumber));
        }
        else
        {
          /* Get the maximum size of default headers */
          if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_DEFAULT_HEADERS_STR,
                                           SYSCONFIG_HTTP_DEFAULT_HEADERS_MAXLEN_STR, &gHTTP_defaultHeadersMaxLen) != SYSTEMCONFIG_STATUS_OK)
          {
            DBG_PRINT_E(("Unable to find " SYSCONFIG_HTTP_DEFAULT_HEADERS_MAXLEN_STR " property in the configuration file"));
          }
          else
          {
            /* Allocate array to store headers */
            gHTTP_defaultHeaders = (char **) prvHTTP_MEMMAN_Malloc((size_t)(gHTTP_defaultHeadersNumber * sizeof (char *)));
            if (NULL == gHTTP_defaultHeaders)
            {
              DBG_PRINT_E(("Not enough memory for array to store default headers"));
              status = HTTP_API_E_OUT_OF_MEMORY;
            }
            else
            {
              memset(gHTTP_defaultHeaders, 0, (size_t)(gHTTP_defaultHeadersNumber * sizeof (char *)));
      
              /* Allocate buffer to read headers from config file */
              readBuffer = (char *) prvHTTP_MEMMAN_Malloc((size_t)(gHTTP_defaultHeadersMaxLen + 1U));
              if (NULL == readBuffer)
              {
                DBG_PRINT_E(("Not enough memory for buffer to read headers from config file"));
                status = HTTP_API_E_OUT_OF_MEMORY;
              }
              else
              {
                /* Allocate buffer to construct header identifier */
                /* It will contain the header identifier prefix + a figure with at most 2 digits */
                headerIdStr = (char *) prvHTTP_MEMMAN_Malloc(headerIdStrLen);
                if (NULL == headerIdStr)
                {
                  DBG_PRINT_E(("Not enough memory for buffer to construct header identifier"));
                  status = HTTP_API_E_OUT_OF_MEMORY;
                }
                else
                {
                   status = HTTP_API_E_OK;

                  /* Read headers from config file and store them */
                  for (loopCount = 0U ; loopCount < gHTTP_defaultHeadersNumber ; loopCount++)
                  {
                    /* Construct header identifier */
                    sprintf(headerIdStr, "%s%d", SYSCONFIG_HTTP_DEFAULT_HEADERS_PREFIX_STR, loopCount + 1U);

                    /* Look for header */
                    headerLen = gHTTP_defaultHeadersMaxLen + 1U;
                    if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_DEFAULT_HEADERS_STR,
                                                    headerIdStr, &headerLen, readBuffer) != SYSTEMCONFIG_STATUS_OK)
                    {
                        DBG_PRINT_E(("Unable to find %s property in the configuration file", headerIdStr));
                        status = HTTP_API_E_INTERNAL_ERROR;
                    }
                    /* Allocate memory for header found and copy it */
                    gHTTP_defaultHeaders[loopCount] = (char *) prvHTTP_MEMMAN_Malloc((size_t)(headerLen + 1U));
                    if (NULL == gHTTP_defaultHeaders[loopCount])
                    {
                        DBG_PRINT_E(("Not enough memory for header"));
                        status = HTTP_API_E_OUT_OF_MEMORY;
                    }
                    else
                    {
                      strncpy(gHTTP_defaultHeaders[loopCount], readBuffer, (size_t)headerLen);
                      gHTTP_defaultHeaders[loopCount][headerLen] = '\0';
                    }
                  } /* end of for loop */
                }
              }
            }
          }
        }
      }
    }

    /* Close the configuration file */
    if (SYSTEMCONFIG_CloseFile(sysConfHdl) != SYSTEMCONFIG_STATUS_OK)
    {
        DBG_PRINT_E(("Cannot close the configuration file !"));
        status = HTTP_API_E_INTERNAL_ERROR;
    }
    
    /* Clean up */
    if (readBuffer)
    {
      prvHTTP_MEMMAN_Free(readBuffer);
    }
    if (headerIdStr)
    {
      prvHTTP_MEMMAN_Free(headerIdStr);
    }
    
    if (! SYSTEM_STATUS_IS_OK(status))
    {
      if (gHTTP_defaultHeaders != NULL)
      {
        loopCount = 0U;
        while ( (gHTTP_defaultHeaders[loopCount] != NULL) && (loopCount < gHTTP_defaultHeadersNumber) )
        {
          prvHTTP_MEMMAN_Free(gHTTP_defaultHeaders[loopCount]);
          loopCount++;
        }
        prvHTTP_MEMMAN_Free(gHTTP_defaultHeaders);
        gHTTP_defaultHeaders = NULL;
      }
    }
    

    DBG_RETURN(("HTTP_DefaultHeadersReadFromConfigFile"), status);

}

#ifndef HTTP_CURL_SGW
/* Description : Process range option.
 * + If client has set a maxfilesize option, do not modify it.
 * + If a client has not set a maxfilesize option, set it when possible.
 *
 */
SYSTEM_STATUS HTTP_Process_Range_Option(HTTP_API_Handle_t * handle,
                                        char * range)
{
    struct SessionHandle *data = handle;
    SYSTEM_STATUS ret_status = HTTP_API_E_OK;
    bool should_not_reset_maxfilesize = false;
    curl_off_t maxfilesize = 0;
    curl_off_t maxfilesize_clientvalue = 0;

    DBG_ENTER(("HTTP_Process_Range_Option"));

    /* Check if the user has already set the option maxfilesize or maxfilesizelarge */
    ret_status = HTTP_Get_Maxfilesize_ClientValue(handle,
                                                  &maxfilesize_clientvalue);
    if((HTTP_API_E_OK == ret_status)
            && (maxfilesize_clientvalue <= 0))
    {
        if(NULL != range)
        {
            /* Extract the data from the range string */
            if(0 == curl_http_parse_range(range, &maxfilesize))
            {
                /* Check if there is enough information to set the option maxfilesizelarge */
                ret_status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data,
                                                                              CURLOPT_MAXFILESIZE_LARGE,
                                                                              maxfilesize) );

                should_not_reset_maxfilesize = true;
            }
        }
    }
    else
    {
        should_not_reset_maxfilesize = true;
    }

    if(false == should_not_reset_maxfilesize)
    {
        /* Range option set with NULL string, so reset the maxfilesize */
        ret_status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data,
                                                                      CURLOPT_MAXFILESIZE_LARGE,
                                                                      ((curl_off_t)0)) );
    }

    DBG_RETURN(("HTTP_Process_Range_Option"), ret_status);
}
#endif

/******************************Static functions implementations ******************************/
