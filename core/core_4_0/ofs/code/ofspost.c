/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsPost.c
*  Author              :    K.Cheung/W.Fookes
*  Originated          :
*
*  Description         :    OFS Post function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.8  $$Author:   MCKEER  $$Date:   Dec 04 2002 17:05:34  $
*
******************************************************************************/

#ifdef HTTPC_USED
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "httpcevt.h"
#include "dsmevent.h"
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "httpc.h"
#include "coredbg.h"

#define MAX_LOCAL_HOST_NAME_LEN 32
static char *f_local_host_ip_addr = "127.0.0.1";

/* Forward References
   ==================
*/
static STATUS PostHttpObject(MEMORY_TAG object_name_tag,
                             UBYTE *cache_filename,
                             ULONG data_size,
                             MEMORY_TAG data_tag,
                             USHORT indx,
                             BOOLEAN is_local_host);

extern BOOLEAN IsIpAddressAcquired(void);

/*******************************************************************************
 *
 *  Function Name : OfsActionPostObject
 *  Description   : Handles the event OFS_EV_POST_OBJECT within the context of
 *                  the OFS task, sent in the App context from OFSPost().
 *
 *  Parameters    : payload             the OFS_EV_POST_OBJECT payload contains
 *                     object_name      in a PseudoMalloc'd buffer (we free it)
 *                     object_tag       identifies allocated object list entry
 *                     data_size        amount of data to be posted
 *                     p_data           pointer to data to post
 *                     client           who wants the reply
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void OfsActionPostObject(OFS_PL_POST_OBJECT *payload)
{
  USHORT       indx;
  UBYTE        *p_name = NULL;
  STATUS       status = ERR_OFS_UNSPECIFIED;
  OBJECT_LIST  *object_entry = NULL;
  char                  host_name[MAX_LOCAL_HOST_NAME_LEN] = {0};
  unsigned char   host_name_start_index;
  BOOLEAN          local_host_req = FALSE;


  status = OfsObjTagToIndex(payload->object_tag, &indx);

  if (status == OK)
  {
    if(CMIMemoryLock(payload->object_name_tag, (void**)&p_name) == OK)
    {
      object_entry = &g_ofs_data.object_tag_list[indx];
      object_entry->send_event = payload->send_event;
      object_entry->state = OBJ_STATE_CHECKING;
      object_entry->cache_index = OFS_CACHE_INVALID_INDEX; /* default */
      /* Get the Cache Filename built in a dynamic buffer (the Cache file
      provides the memory space where we can save the response if any) */
      status = OfsCacheNameBuild(p_name,
                                 &object_entry->cache_filename,
                                 &object_entry->scheme);
      if (status != OK)
      {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsActionPostObject",
                 "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

        OfsError(OFS_BUILD_CACHE_NAME_FAILED);
      }
      else
      {
        switch (object_entry->scheme)
        {
        case HTTP_SCHEME:
        case HTTPS_SCHEME:
            if((object_entry->cache_filename != NULL) && (strlen((char *)object_entry->cache_filename) >= strlen((const char *)f_local_host_ip_addr)))
            {
                host_name_start_index = (object_entry->scheme == HTTP_SCHEME)? (strlen(HTTP_SCHEME_TAG)+1):(strlen(HTTPS_SCHEME_TAG)+1);
                strncpy((char *)host_name,(char *)object_entry->cache_filename+host_name_start_index,strlen((const char *)f_local_host_ip_addr));
                host_name[strlen((const char *)f_local_host_ip_addr)] = '\0';
                if(strcmp((const char *)host_name,(const char *)f_local_host_ip_addr) == 0)
                {
                    local_host_req= TRUE;
                }
                
            }
            status = PostHttpObject(payload->object_name_tag,
                                                     object_entry->cache_filename,
                                                     payload->data_size,
                                                     payload->data_tag,
                                                     indx,
                                                     local_host_req);
          break;

        case FILE_SCHEME:
        case DSMCC_SCHEME:
        default:
          OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsActionPostObject",
                   "ERROR - ERR_OFS_INVALID_SCHEME"));

          status = ERR_OFS_INVALID_SCHEME;
          OfsError(OFS_SCHEME_NOT_SUPPORTED);
          break;
        } /* End of switch */
      }
    }
    else
    {
      OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
               "OfsActionPostObject",
               "ERROR - OFS_INVALID_OBJ_TAG"));

      OfsError(OFS_INVALID_OBJ_TAG);
      /* NB. This should never happen. If it does, we must not attempt to clean
      up the object_tag_list and we cannot send an event back to the client
      because we don't know who he is!
      */
    }
  }

  if (status != OK && status != ERR_OFS_INVALID_OBJECT_TAG)
  {
    CMIMemoryRelease(&payload->object_name_tag);
    CMIMemoryRelease(&payload->data_tag);

    /* Send EV_OFS_OBJECT_NOT_ACQUIRED event back to the App */
    OfsOpenFailed(indx, status);
  }
}

/*******************************************************************************
 *
 *  Function Name : PostHttpObject
 *  Description   : Post an object via HTTP
 *
 *  Parameters    : object_name         the name of the object passed from API
 *                  cache_filename      the converted name for cache enquiries
 *                  data_size           amount of data to be posted
 *                  p_data              pointer to data to post
 *                  index               index of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS PostHttpObject(MEMORY_TAG object_name_tag,
                             UBYTE *cache_filename,
                             ULONG data_size,
                             MEMORY_TAG data_tag,
                             USHORT indx,
                             BOOLEAN is_local_host)
{
  STATUS      status = OK, http_hdr_cache_status = NOT_OK;
  BOOLEAN     security_scheme = FALSE;   /* default to non secure HTTP */
  HTTP_EXTRA_PARAMS extra_params = {FALSE};

  /* If object is in cache, lock it and save index to locked cache file (if any)
     for unlocking in OfsClose */
  (void)OfsCacheLock(cache_filename, &g_ofs_data.object_tag_list[indx].cache_index);

  /* Unlike Open, here we NEVER use the cached file if present, but ALWAYS post
     the data supplied and return the response received.
     Furthermore, we NEVER link together multiple Posts to the same URI - they
     must all be handled separately.
  */

  /* Schedule posting of data via HTTP task */
  if (g_ofs_data.object_tag_list[indx].scheme == HTTPS_SCHEME)
  {
    security_scheme = TRUE;
  }

  /* Copy the extra parameters */
  extra_params.http_acq_priority = g_ofs_data.object_tag_list[indx].extra_obj_info.http_acq_priority;
  extra_params.http_response_hdr_req = g_ofs_data.object_tag_list[indx].extra_obj_info.http_response_hdr_req;
  extra_params.obj_acquisition_timeout = g_ofs_data.object_tag_list[indx].extra_obj_info.obj_acquisition_timeout;
  extra_params.client_provides_memory = g_ofs_data.object_tag_list[indx].extra_obj_info.client_provides_memory;
  extra_params.validation_obj.type = OFS_HTTP_VALIDATION_NONE; /* Initialising so as to avoid garbage values */
  /* CQ 1000971 */
  extra_params.http_error_resp_required = g_ofs_data.object_tag_list[indx].extra_obj_info.http_error_resp_required;
  /*CQ1146554- */
  extra_params.http_is_streaming_data = g_ofs_data.object_tag_list[indx].extra_obj_info.http_is_streaming_data;

  switch(g_ofs_data.object_tag_list[indx].extra_obj_info.ofs_download_priority)
  {
      case OFS_OBJ_DOWNLOAD_PRIORITY_LOW:
      {
          extra_params.http_download_priority = HTTP_PRIORITY_LOW;
      }
      break;
      
      case OFS_OBJ_DOWNLOAD_PRIORITY_MEDIUM:
      {
          extra_params.http_download_priority = HTTP_PRIORITY_MEDIUM;
      }
      break;  
      
      case OFS_OBJ_DOWNLOAD_PRIORITY_HIGH:
      {
          extra_params.http_download_priority = HTTP_PRIORITY_HIGH;
      }
      break;  
  
      default:
      {
          OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "OpenHttpObject",
                  "ERROR - invalid ofs priority. setting default http priority to HIGH")); 
          
          extra_params.http_download_priority = HTTP_PRIORITY_HIGH;
      }
      break;                  
  }

  /* by default, http client will do SGW if HTTP_SGW_USED is defined */
  extra_params.enable_sgw_processing = TRUE;

  /*Get the actual value */
  OFSGetClientSpecificProp(OFS_CLIENT_PROPERTY_TYPE_SGW,
                           &extra_params.enable_sgw_processing,
                           g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn);

  http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                                                              HTTP_HEADER_TYPE_FULL,
                                                              &extra_params.http_std_or_full_hdr_size,
                                                              &extra_params.http_std_or_full_hdr_tag);

  if(http_hdr_cache_status != OK)
  {
      http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                                                                  HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                                                  &extra_params.http_std_or_full_hdr_size,
                                                                  &extra_params.http_std_or_full_hdr_tag);

      if(OK == http_hdr_cache_status)
      {
        extra_params.header_type_bitmask = HTTP_HEADER_TYPE_ENTRY_STD_HTTP;
      }

      http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                                                                  HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                                                  &extra_params.http_client_proprietary_hdr_size,
                                                                  &extra_params.http_client_proprietary_hdr_tag);

      if(OK == http_hdr_cache_status)
      {
        extra_params.header_type_bitmask |= HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP;
      }
  }
  else
  {
    extra_params.header_type_bitmask = HTTP_HEADER_TYPE_FULL;
  }
#ifdef ENABLE_IP_MPF_SUPPORT
  //TODO: Need to implement for IP Multi Process Env.
  if(1)
#else
  if(TRUE == IsIpAddressAcquired() || is_local_host == TRUE)
#endif  	
  {
      if (FN_CALLBACK == g_ofs_data.object_tag_list[indx].send_event.send_event_type)
      {
            status = HTTPost(g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn,
                             object_name_tag,
                             data_size,
                             data_tag,
                             OFS_INDEX_TO_TAG(indx),
                             security_scheme,
                             &extra_params);
      }
      else
      {
         status = HTTPost(OfsApplCallbackFn,
                          object_name_tag,
                          data_size,
                          data_tag,
                          OFS_INDEX_TO_TAG(indx),
                          security_scheme,
                          &extra_params);
      }
  }
  else
  {

    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
             "PostHttpObject",
             "IsIpAddressAcquired() returned false"));

    status = ERR_OFS_IP_NETWORK_DOWN;
  }

  /* If we fail, return error code */
  if ( (OK != status ) && ( ERR_OFS_IP_NETWORK_DOWN != status) )
  {
    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
             "PostHttpObject",
             "ERROR - ERR_OFS_UNSPECIFIED"));

    status = ERR_OFS_UNSPECIFIED;
    OfsError(OFS_HTTP_POST_ERROR);
  }

  return (status);
}


#else
static char dummy; /*for ST20 compiler*/
#endif /*HTTPC_USED*/

