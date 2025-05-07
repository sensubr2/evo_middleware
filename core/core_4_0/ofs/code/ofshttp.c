/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object filing system
*  Task/Module Name    :    OFS
*  File Name           :    OfsHttp.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS to HTTP conversion Functions
*                      :    Functions within this module are called ONLY in
*                      :    the context of the OFS Task.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   SudiptoR  $$Date:   Jan 22 2007 18:46:24  $
*
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */


/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "httpcevt.h"  /* OFS/HTTPC events and payload definitions */
#include "httpc.h"     /* OFS/HTTPC interface function prototypes */
#include "ip_util.h"
#endif /* HTTPC_USED*/
#include "dsmevent.h"
#include "ofs.h"
#include "ofsevent.h"
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "coredbg.h"
#include "strlib.h"

/* CQ 962911*/
#define MAX_HTTP_STATUS_LINE_LEN (24)



#ifdef HTTPC_USED

/***********************************************************************************
 * HTTPC Code
 ***********************************************************************************/

static void ReadHttpObject(OFS_PL_HTTP_RESULT *payload);
static void HttpNotModified(USHORT object_index,TIME_STAMP cache_lifetime);
static void HttpNewResourceCreated(OFS_PL_HTTP_RESULT *payload, USHORT object_index);
static void HandleHttpNoReply(USHORT object_index);
static void HandleHttpError(OFS_PL_HTTP_RESULT *payload, USHORT object_index);
static void RemoveHttpObject(USHORT object_index);
static void RestoreHttpCacheLocks(USHORT object_index);

/* CQ 962911*/  /*CQ 1152950, changed buffer_len from  UBYTE to ULONG as header can be more than UBYTE */
static STATUS ReadHttpStatusCode(UBYTE *buffer, ULONG buffer_len, ULONG *status_code);
static void HttpStopObjAcquisition(USHORT object_index);


/*******************************************************************************
 *
 *  Function Name : OfsHttpCloseObject
 *  Description   : Close all OFS resources associated with this object.
 *                  This will be deferred if HTTP is still actively processing
 *                  the acquisition request.
 *
 *  Input Params  : indx    indx of object in object_tag_list
 *  Output Params : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsHttpCloseObject(USHORT indx)
{
  STATUS status = OK; /* Assume it's not being acquired (using cached copy) */

  /* If object is not yet acquired */
  if (g_ofs_data.object_tag_list[indx].state != OBJ_STATE_PROCESSED)
  {
    if (g_ofs_data.object_tag_list[indx].extra_obj_info.close_notification_required == FALSE)
    {
        /* Ensure we don't send a reply to the client */
        g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue = NULL;
    }

    if (g_ofs_data.object_tag_list[indx].state == OBJ_STATE_CHECKING)
    {
      /* Cancel object acquisition request */
      status = HTTCancelAcquisition(OFS_INDEX_TO_TAG(indx));
      if (status == OK)
      {
        /* The acquisition request has been removed from the HTTP queue.
           Perform processing for a failed HTTP event message */

        /* Delete the old version of the cached object (if it exists) */
        RemoveHttpObject(indx);

        /* OfsObjectAcqCloseSucceeded() will perform a close for this request
           and also a close or reply for any linked acquisition requests */

        /* CQ 975685 : Box reboots while stop key is pressed during fast forward. */
        OfsObjectAcqCloseSucceeded(indx);

        status = ERR_OFS_OBJ_IN_USE; /* Avoid closing twice */
      }
      else
      {
        if (status != ERR_OFS_OBJ_IN_USE)
        {
          OfsError(OFS_HTTP_OBJECT_CANCEL_ACQ_ERROR);
          status = ERR_OFS_UNSPECIFIED;
        }
        /* else wait for the HTTP event message before closing */
      }
    }
    else
    {
      if (g_ofs_data.object_tag_list[indx].state == OBJ_STATE_LINKED)
      {
        /* This is a link to an acquisition still in progress.
           Wait for the HTTP event message before closing */
        status = ERR_OFS_OBJ_IN_USE;
      }
    }
  }

  if((g_ofs_data.object_tag_list[indx].extra_obj_info.obj_memory_alignment) && \
		(g_ofs_data.object_tag_list[indx].state != OBJ_STATE_CHECKING))
  {
      /* Delete the old version of the cached object (if it exists) */
      RemoveHttpObject(indx);

      /* OfsObjectAcqCloseSucceeded() will perform a close for this request
      and also a close or reply for any linked acquisition requests */

      /* CQ 975685 : Box reboots while stop key is pressed during fast forward. */
      OfsObjectAcqCloseSucceeded(indx);

      status = ERR_OFS_OBJ_IN_USE; /* Avoid closing twice */
   }

  return (status);
}
/*******************************************************************************
 *
 *  Function Name : OfsHttpSuspendObject
 *  Description   : Post message to http stack to suspend the download of object
 *
 *  Input Params  : indx    indx of object in object_tag_list
 *  Output Params : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsHttpSuspendObject(USHORT indx)
{
    STATUS status = OK;

    HTTP_PL_SUSPEND_OBJECT payload = {0};

    /*post message to http task to suspend the download*/
    payload.object_tag = OFS_INDEX_TO_TAG(indx);

    if (OSQEasyPost(&payload,
                     sizeof(HTTP_PL_SUSPEND_OBJECT),
                     HTT_EV_QUEUE,
                     OSGetTaskID(),
                     HTT_TASK,
                     HTTP_EV_SUSPEND_OBJECT)  != OK)
    {
        status = NOT_OK;

                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsHttpSuspendObject",
                        "ERROR - Cant post  HTTP_EV_SUSPEND_OBJECT to HTTP task"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsSendClientValidateObjResponse
 *  Description   : Determine consequent actions according to the HTTP result
 *                  and notifies it to the client.
 *
 *  Input Params  : payload  containing object tag, size and modification date
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsSendClientValidateObjResponse(OFS_PL_HTTP_RESULT *payload, ULONG obj_index)
{

    PL_OFS_OBJECT_VALIDATION_RESPONSE pl_ofs_obj_validation_response;
    ULONG error_code = ERR_OFS_UNSPECIFIED;
    BOOLEAN is_modified = FALSE;
    STATUS status = ERR_OFS_UNSPECIFIED;

    memset(&pl_ofs_obj_validation_response, 0, sizeof(PL_OFS_OBJECT_VALIDATION_RESPONSE));

    switch (payload->http_result)
    {
        case HTT_RESPONSE_RECVD_WITH_PAYLOAD: /* 200  object has been modified */
        case HTT_NEW_RESOURCE_CREATED:
        case HTT_ACCEPTED_FOR_PROCESSING:
        case HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD:
            error_code = NO_ERROR;
        break;

        case HTT_RESOURCE_NOT_MODIFIED: /* 304 Not modified */
            is_modified = FALSE;
            error_code = NO_ERROR;
        break;

        case HTT_RESOURCE_MOVED: /* 301, 302 */
            error_code = ERR_OFS_OBJECT_MOVED;
        break;

        case HTT_RESOURCE_REDIRECTED:/* 303 */
            error_code = ERR_OFS_OBJECT_REDIRECTED;
        break;

        /* only error codes */

        case HTT_BAD_REQUEST:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_BAD_REQUEST "));
                error_code = ERR_OFS_BAD_REQUEST;
            break;

        case HTT_NO_INTERNAL_RESOURCE:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_NO_INTERNAL_RESOURCE "));
                error_code = ERR_OFS_NO_INTERNAL_RESOURCE;
            break;

        case HTT_ACCESS_FORBIDDEN:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_ACCESS_FORBIDDEN "));
                error_code = ERR_OFS_ACCESS_FORBIDDEN;
            break;

        case HTT_CONTENT_NOT_FOUND:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_CONTENT_NOT_FOUND "));
                error_code = ERR_OFS_CONTENT_NOT_FOUND;
            break;

        case HTT_CONTENT_GONE:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_CONTENT_GONE "));
                error_code = ERR_OFS_CONTENT_GONE;
            break;

        case HTT_SERVER_ERROR:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_SERVER_ERROR "));
                error_code = ERR_OFS_SERVER_ERROR;
            break;

        case HTT_DATA_CORRUPTION:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_DATA_CORRUPTION "));
                error_code = ERR_OFS_OBJ_NOT_FOUND;
            break;

        case HTT_SOCKET_CONNECTION_ERROR:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_SOCKET_CONNECTION_ERROR "));
                error_code = ERR_OFS_SOCKET_CONNECTION_ERROR;
            break;

        case HTT_IP_NETWORK_DOWN:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR -  HTT_IP_NETWORK_DOWN "));
                error_code = ERR_OFS_IP_NETWORK_DOWN;
            break;

        case HTT_UNAUTHORISED_ACCESS:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_UNAUTHORISED_ACCESS "));
                error_code = ERR_OFS_UNAUTHORISED_REQUEST;
            break;

        case HTT_DNS_NAME_RESOLVE_ERROR:
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OfsSendClientValidateObjResponse",
                        "ERROR - HTT_DNS_NAME_RESOLVE_ERROR "));
                error_code = ERR_OFS_DNS_NAME_RESOLVE_ERROR;
            break;

        case HTT_UNSPECIFIED_ERROR:
        case BAD_REQUEST:
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                "OfsSendClientValidateObjResponse",
                                "ERROR - HTT_UNSPECIFIED_ERROR"));
                        error_code = ERR_OFS_UNSPECIFIED;
                    break;

        default:
            break;
    }

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OfsSendClientValidateObjResponse",
            "The HTTP result is %d and the error code is %lu ",payload->http_result, error_code));

    if(payload->last_modified > g_ofs_data.object_tag_list[obj_index].extra_obj_info.validation_obj.validation_params.download_time)
    {
        is_modified = TRUE;
    }
    pl_ofs_obj_validation_response.http_validation_resp.error_code = error_code;
    pl_ofs_obj_validation_response.http_validation_resp.is_object_modified = is_modified;
    pl_ofs_obj_validation_response.http_validation_resp.last_modified_time = payload->last_modified;
    pl_ofs_obj_validation_response.http_validation_resp.object_tag = payload->object_tag;
    pl_ofs_obj_validation_response.http_validation_resp.responded_entity_tag = NULL;

     status = OfsSendEventToClient(&g_ofs_data.object_tag_list[obj_index].send_event,
                          EV_OFS_OBJECT_VALIDATION_RESPONSE ,
                          &pl_ofs_obj_validation_response,
                          sizeof(PL_OFS_OBJECT_VALIDATION_RESPONSE));

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsSendClientValidateObjResponse",
                "ERROR !!! OfsSendEventToClient failed wiht status = %d",status));
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsActionHttpResult
 *  Description   : Determine consequent actions according to the HTTP result.
 *
 *  Input Params  : payload  containing object tag, size and modification date
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsActionHttpResult(OFS_PL_HTTP_RESULT *payload)
{
    STATUS status;
    USHORT object_index;
    MEMORY_TAG header_tag = NULL;
    UBYTE   *header_buff_ptr = NULL;
    PL_OFS_OBJ_HEADER_ACQUIRED pl_ofs_obj_header_acquired;
    PL_OFS_OBJ_RESPONSE_RECEIVED pl_ofs_obj_response_received;
    UBYTE * temp_http_resp_hdr_ptr ; /*Header we got from HTTP*/

    /* Free the HTTP request header in cache, if any */
    OfsCacheFreeHttpHeaderMemory(payload->object_tag, HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP);
    OfsCacheFreeHttpHeaderMemory(payload->object_tag, HTTP_HEADER_TYPE_ENTRY_STD_HTTP);
    OfsCacheFreeHttpHeaderEntry(payload->object_tag);

    if (TRUE == payload->security_scheme)
    {
        status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, payload->object_tag, &object_index);
    }
    else
    {
        status = OfsSchemeObjTagToIndex(HTTP_SCHEME, payload->object_tag, &object_index);
    }

    /********** CQ755370 *********/
    /* If OFS Object is closed before Server response arrives then acquired object should
       be ignored and there will be no reference to closed object. But unreferenced object
       was accessed leading to crash as there was no status check. */
    if(OK == status)
    {
        /* ULive01149729 - CLONE of 1131052: [PTM][LIVE]: AV freez observed on ABR service
           in time shift viewing [Kept for overnight] */
        g_ofs_data.object_tag_list[object_index].object_type_tag = payload->object_type_tag;

        if( g_ofs_data.object_tag_list[object_index].extra_obj_info.validation_obj.type != OFS_HTTP_VALIDATION_NONE)
        {
            OfsSendClientValidateObjResponse(payload, object_index);
        }
        else
        {
            if(payload->hdr_tag != NULL)
            {
                /* Store header in cache */
                status = OfsCacheAllocHttpHeaderMemory(payload->object_tag,
                                                       HTTP_HEADER_TYPE_FULL,
                                                       payload->hdr_size,
                                                       &header_tag);
                if (OK == status)
                {
                    status = CMIMemoryLock(header_tag, (void**)&header_buff_ptr);
                }

                if (OK == status && NULL != header_buff_ptr)
                {
                    /* CQ867808: HTTP response is corrupted.
                       Reason  : Header data Memory(payload->hdr_tag) was freed before we copy it here.
                       Solution: Memory is now assigned for HTTP Response Header data and we copy data here
                                 From that memory.*/

                    if(OK==CMIMemoryLock(payload->hdr_tag, (void**)&temp_http_resp_hdr_ptr ))
                    {
                        memcpy(header_buff_ptr, temp_http_resp_hdr_ptr , payload->hdr_size);
                        CMIMemoryUnlock(payload->hdr_tag);

                    }
                    pl_ofs_obj_header_acquired.object_tag = payload->object_tag;
                    pl_ofs_obj_header_acquired.header_ptr = (UBYTE *)header_buff_ptr;
                    pl_ofs_obj_header_acquired.header_size = payload->hdr_size;

                    OfsSendEventToClient(&g_ofs_data.object_tag_list[object_index].send_event,
                                         EV_OFS_OBJ_HEADER_ACQUIRED,
                                         &pl_ofs_obj_header_acquired,
                                         sizeof(PL_OFS_OBJ_HEADER_ACQUIRED));

                }
                else
                {
                    OfsCacheFreeHttpHeaderMemory(payload->object_tag, HTTP_HEADER_TYPE_FULL);
                    OfsCacheFreeHttpHeaderEntry(payload->object_tag);
                }

                /* Normal flow is not disrupted */
                status = OK;
            }

            if (payload->http_result == HTT_RESPONSE_RECVD_WITH_PAYLOAD)
            {
                if (FALSE == g_ofs_data.object_tag_list[object_index].extra_obj_info.client_provides_memory)
                {
                    ReadHttpObject(payload);
                }
                else
                {
                     pl_ofs_obj_response_received.object_tag = payload->object_tag;

                     OfsSendEventToClient(&g_ofs_data.object_tag_list[object_index].send_event,
                                          EV_OFS_OBJ_RESPONSE_RECEIVED,
                                          &pl_ofs_obj_response_received,
                                          sizeof(PL_OFS_OBJ_RESPONSE_RECEIVED));
                }
            }
            else
            {
                if (status != OK)
                {
                    OfsError(OFS_INVALID_OBJ_TAG);
                    /* This should never happen, but if it does we cannot use the index to free
                       the object_tag_list entry, and we cannot find the client to report the
                       failure to!
                    */

                    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                             "OfsActionHttpResult",
                             "ERROR - OFS_INVALID_OBJ_TAG status = %d ", status));
                }
                else
                {
                    switch (payload->http_result)
                    {
                        case HTT_NEW_RESOURCE_CREATED:
                            HttpNewResourceCreated(payload, object_index);
                        break;

                        case HTT_ACCEPTED_FOR_PROCESSING:
                            OfsOpenSucceeded(object_index, NULL, 0);
                        break;

                        case HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD:
                            HandleHttpNoReply(object_index);
                        break;

                        case HTT_RESOURCE_NOT_MODIFIED:
                            HttpNotModified(object_index,payload->cache_lifetime);
                        break;

                        case HTT_REQ_ABORTED_BY_CLIENT:
                            HttpStopObjAcquisition(object_index);
                        break;

                        default:
                            HandleHttpError(payload, object_index);
                        break;
                    }
                }
            }
        }
    }
    /* CQ867808:HTTP response is corrupted */
    if(payload->hdr_tag != NULL)
    {
        CMIMemoryRelease(&payload->hdr_tag);
        payload->hdr_tag = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : ReadHttpObject
 *  Description   : Remove any old cached version and create a new cache entry
 *                  before sending the read request message to the HTTP task.
 *
 *  Input Params  : payload
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void ReadHttpObject(OFS_PL_HTTP_RESULT *payload)
{
  USHORT obj_index;
  NDS_TIME nds_time;
  UBYTE *ptr_object = NULL;
  BOOLEAN read_action = FALSE;
  STATUS status = ERROR;
  ULONG header_size = 0;
  MEMORY_TAG header_tag = NULL;
  OFS_OBJ_CACHE_REQUEST   obj_cache;
  ULONG ofs_sector_alignment = 0;

  /* find ofs obj tag from HTTP obj tag */
  if ( payload->security_scheme == TRUE )
  {
    status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, payload->object_tag, &obj_index);
  }
  else
  {
    status = OfsSchemeObjTagToIndex(HTTP_SCHEME, payload->object_tag, &obj_index);
  }

  if (status == OK)
  {
    /* Delete the old version of the cached object (if it exists) */
    RemoveHttpObject(obj_index);

    /* Calculate last checked timestamp for the cached object */
    if (GetUtcNdsCurrentTime(&nds_time) == OK)  /* time n/a if never tuned to a TS */
    {
     obj_cache.validity.http.last_checked = ConvertNdsTimeToTimeStamp(&nds_time);  /* set last check value */
    }
    else
    {
      obj_cache.validity.http.last_checked = 0; /* ensure we always regard it as 'expired' */
    }

    /* set last modified value */
    obj_cache.validity.http.last_modified = payload->last_modified;

    /* set cache_lifetime */
    obj_cache.validity.http.cache_lifetime= payload->cache_lifetime;

    g_ofs_data.object_tag_list[obj_index].object_type_tag = payload->object_type_tag;

    /* Add a new entry */

    obj_cache.object_name       = g_ofs_data.object_tag_list[obj_index].cache_filename;
    obj_cache.object_size       = payload->object_size;
    obj_cache.scheme            = HTTP_SCHEME;
    obj_cache.cache_priority    = g_ofs_data.object_tag_list[obj_index].extra_obj_info.obj_cache_priority;

    ofs_sector_alignment	= g_ofs_data.object_tag_list[obj_index].extra_obj_info.obj_memory_alignment;
    if(ofs_sector_alignment)
    {
       obj_cache.object_size	= payload->object_size + ofs_sector_alignment;
    }

    status =  OfsCacheObject(&obj_cache);

    if (OK == status)
    {
        g_ofs_data.object_tag_list[obj_index].file_tag      = obj_cache.file_handle;
        g_ofs_data.object_tag_list[obj_index].cache_index   = obj_cache.cache_index;

        if(ofs_sector_alignment)
        {
#ifdef ENABLE_LP64_SUPPORT
			ptr_object = (UBYTE *)((uintptr_t)obj_cache.p_obj_data + ofs_sector_alignment - \
                                        (((uintptr_t)obj_cache.p_obj_data) % ofs_sector_alignment));
#else
            ptr_object = (UBYTE *)((unsigned int)obj_cache.p_obj_data + ofs_sector_alignment - \
                                        (((unsigned int)obj_cache.p_obj_data) % ofs_sector_alignment));
#endif /* ENABLE_LP64_SUPPORT */

        }
        else
        {
           payload->object_size = obj_cache.object_size;
           ptr_object  = obj_cache.p_obj_data;
        }
    }
    /* Entry remains locked to prevent flushing before OfsClose is called */
  }

  /* sets read_action */
  if (OK == status)
  {
    if (TRUE == g_ofs_data.object_tag_list[obj_index].extra_obj_info.http_response_hdr_req)
    {
        status = OfsGetHeaderInfoFromHttpHeaderCache(payload->object_tag,
                                                     HTTP_HEADER_TYPE_FULL,
                                                     &header_size,
                                                     &header_tag);

        if ((status == OK) && (header_tag != NULL) && (header_size > 0))
        {
            OfsAttachHttpHeaderInfoToObjectCache(g_ofs_data.object_tag_list[obj_index].cache_index,
                                                 header_size,
                                                 header_tag);

            /* Free the header entry in cache. This function only clears
               the entry in the structure but it doesnt release the
               allocated memory. */
            OfsCacheFreeHttpHeaderEntry(payload->object_tag);
        }
    }

    /* restore the lock count for the new cache entry (if links exist) */
    RestoreHttpCacheLocks(obj_index);
    read_action = TRUE;
  }

  /* activate or abandon read */
  HTTReadObject(payload->object_tag, ptr_object, payload->object_size, read_action);

  /* handle error occurs */
  if (status != OK)
  {
    if (status != ERR_OFS_INVALID_OBJECT_TAG)
    {
      /* Send EV_OFS_OBJECT_NOT_ACQUIRED event back to the App */
      OfsOpenFailed(obj_index, status);
    }

    OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
             "ReadHttpObject",
             "ERROR - status = %d ", status));
  }
}

/*******************************************************************************
 *
 *  Function Name : OfsAddHttpRequestHeader
 *  Description   : Adds user supplied http headers to the cache.
 *
 *  Paramters     : OBJ_TAG object_tag
 *                  OFS_OBJ_PROPERTY *obj_property
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsAddHttpRequestHeader(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
   UBYTE *header_buff_ptr = NULL,
         *old_buffer_ptr = NULL,
         *temp_entry_ptr = NULL,
         *temp_value_ptr = NULL,
         *temp_header_entry_ptr = NULL;

    ULONG entry_size = 0,
          value_size = 0,
          header_entry_size = 0,
          size_in_cache = 0,
          framed_http_header_size = 0;

    MEMORY_TAG previous_tag = NULL,
               temp_entry_tag = NULL,
               temp_value_tag = NULL,
               temp_header_enrty_tag = NULL,
               current_tag = NULL;

    BOOLEAN is_std_http_entry = FALSE;
    STATUS status = ERROR;

    if ((obj_property != NULL) &&
        (obj_property->type == OFS_HTTP_HEADER_ENTRY))
    {
        if ((obj_property->property.one_header_entry.entry != NULL) &&
            (obj_property->property.one_header_entry.entry_length > 0) &&
            (obj_property->property.one_header_entry.value != NULL) &&
            (*obj_property->property.one_header_entry.value_length > 0))
        {

            HTTIsStrStdHttpHdrAndConvertToLowerCase(obj_property->property.one_header_entry.entry,
                                                    obj_property->property.one_header_entry.entry_length,
                                                    &is_std_http_entry);


            /* Check whether the same entry type has already been added */
            if (TRUE == is_std_http_entry)
            {
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                               HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                               &size_in_cache,
                                               &previous_tag);
            }
            else
            {
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                               HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                               &size_in_cache,
                                               &previous_tag);
            }

            if ((OK == status) && (previous_tag != NULL))
            {
                framed_http_header_size += size_in_cache;
            }

            entry_size = obj_property->property.one_header_entry.entry_length;
            value_size = *(obj_property->property.one_header_entry.value_length);
            HTTHeaderSizeForThisEnrtyAndValue(entry_size,
                                              value_size,
                                              &header_entry_size);

            framed_http_header_size += header_entry_size;

            /* Allocate memory for the new entry + the old entry */
            if (TRUE == is_std_http_entry)
            {
                status = OfsCacheAllocHttpHeaderMemory(object_tag,
                                                       HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                                       framed_http_header_size,
                                                       &current_tag);
            }
            else
            {
                status = OfsCacheAllocHttpHeaderMemory(object_tag,
                                                       HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                                       framed_http_header_size,
                                                       &current_tag);
            }

            if (status == OK)
            {
                status = CMIMemoryLock(current_tag, (void**)&header_buff_ptr);

                if (OK == status)
                {
                    memset((void *)header_buff_ptr, 0, framed_http_header_size);

                    if (previous_tag != NULL)
                    {
                        status = CMIMemoryLock(previous_tag, (void**)&old_buffer_ptr);

                        if (status == OK)
                        {
                            /* copy data from the old buffer */
                            memcpy(header_buff_ptr, old_buffer_ptr, (size_t)size_in_cache);

                            CMIMemoryUnlock(previous_tag);
                        }

                        /* release the old memory */
                        (void)CMIMemoryRelease(&previous_tag);
                    }

                    if(OK == status)
                    {
                        /* entry_size + 1 for NULL char */
                        if (((status = CMIMemoryRequest(&temp_entry_tag, 0, (size_t)(entry_size + 1))) == OK) &&
                            ((status = CMIMemoryRequest(&temp_value_tag, 0, (size_t)(value_size + 1))) == OK)&&
                            ((status = CMIMemoryRequest(&temp_header_enrty_tag, 0, (size_t)(header_entry_size + 1))) == OK))
                        {
                            if (((status = CMIMemoryLock(temp_entry_tag, (void**)&temp_entry_ptr)) == OK) &&
                                ((status = CMIMemoryLock(temp_value_tag, (void**)&temp_value_ptr)) == OK) &&
                                ((status = CMIMemoryLock(temp_header_enrty_tag, (void**)&temp_header_entry_ptr)) == OK))
                            {
                                memset(temp_entry_ptr, 0, (entry_size + 1));

                                memcpy(temp_entry_ptr, obj_property->property.one_header_entry.entry, entry_size);

                                memset(temp_value_ptr, 0, (value_size + 1));

                                memcpy(temp_value_ptr, obj_property->property.one_header_entry.value, value_size);

                                memset(temp_header_entry_ptr, 0, (header_entry_size + 1));

                                HTTAttachEntryValueStrAndFormHttpHdr(temp_header_entry_ptr,
                                                                     header_entry_size,
                                                                     temp_entry_ptr,
                                                                     temp_value_ptr);

                                memcpy((header_buff_ptr + size_in_cache), temp_header_entry_ptr, strlen((char *)temp_header_entry_ptr));
                            }
                        }

                        if (temp_entry_tag != NULL)
                        {
                            if(temp_entry_ptr != NULL)
                                CMIMemoryUnlock(temp_entry_tag);

                            (void)CMIMemoryRelease(&temp_entry_tag);
                        }

                        if (temp_value_tag != NULL)
                        {
                            if(temp_value_ptr != NULL)
                                CMIMemoryUnlock(temp_value_tag);

                            (void)CMIMemoryRelease(&temp_value_tag);
                        }

                        if (temp_header_enrty_tag != NULL)
                        {
                            if(temp_header_entry_ptr != NULL)
                                CMIMemoryUnlock(temp_header_enrty_tag);

                            (void)CMIMemoryRelease(&temp_header_enrty_tag);
                        }
                    }
                    CMIMemoryUnlock(current_tag);
                }
            }
        }
    }
    else if ((obj_property != NULL) && (obj_property->type == OFS_HTTP_HEADER_ENTRY_EX))
    {
        if ((obj_property->property.one_header_entry.entry != NULL) &&
                (obj_property->property.one_header_entry.entry_length > 0))
        {

            HTTIsStrStdHttpHdrAndConvertToLowerCase(obj_property->property.one_header_entry.entry,
                                                    obj_property->property.one_header_entry.entry_length,
                                                    &is_std_http_entry);


            /* Check whether the same entry type has already been added */
            if (TRUE == is_std_http_entry)
            {
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                               HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                               &size_in_cache,
                                               &previous_tag);
            }
            else
            {
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                               HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                               &size_in_cache,
                                               &previous_tag);
            }

            if ((OK == status) && (previous_tag != NULL))
            {
                framed_http_header_size += size_in_cache;
            }

            entry_size = obj_property->property.one_header_entry.entry_length;

            HTTHeaderSizeForThisEnrty(entry_size,
                                       &header_entry_size);

            framed_http_header_size += header_entry_size;

            /* Allocate memory for the new entry + the old entry */
            if (TRUE == is_std_http_entry)
            {
                status = OfsCacheAllocHttpHeaderMemory(object_tag,
                                                       HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                                       framed_http_header_size,
                                                       &current_tag);
            }
            else
            {
                status = OfsCacheAllocHttpHeaderMemory(object_tag,
                                                       HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                                       framed_http_header_size,
                                                       &current_tag);
            }

            if (status == OK)
            {
                status = CMIMemoryLock(current_tag, (void**)&header_buff_ptr);

                if (OK == status)
                {
                    memset((void *)header_buff_ptr, 0, framed_http_header_size);

                    if (previous_tag != NULL)
                    {
                        status = CMIMemoryLock(previous_tag, (void**)&old_buffer_ptr);

                        if (status == OK)
                        {
                            /* copy data from the old buffer */
                            memcpy(header_buff_ptr, old_buffer_ptr, (size_t)size_in_cache);

                            CMIMemoryUnlock(previous_tag);
                        }

                        /* release the old memory */
                        (void)CMIMemoryRelease(&previous_tag);
                    }

                    if(OK == status)
                    {
                        /* entry_size + 1 for NULL char */
                        if (((status = CMIMemoryRequest(&temp_entry_tag, 0, (size_t)(entry_size + 1))) == OK) &&
                            ((status = CMIMemoryRequest(&temp_header_enrty_tag, 0, (size_t)(header_entry_size + 1))) == OK))
                        {
                            if (((status = CMIMemoryLock(temp_entry_tag, (void**)&temp_entry_ptr)) == OK) &&
                               ((status = CMIMemoryLock(temp_header_enrty_tag, (void**)&temp_header_entry_ptr)) == OK))
                            {
                                memset(temp_entry_ptr, 0, (entry_size + 1));

                                memcpy(temp_entry_ptr, obj_property->property.one_header_entry.entry, entry_size);

                                memset(temp_header_entry_ptr, 0, (header_entry_size + 1));

                                HTTAttachEntryStrAndFormHttpHdr(temp_header_entry_ptr,
                                                                     header_entry_size,
                                                                     temp_entry_ptr);

                                memcpy((header_buff_ptr + size_in_cache), temp_header_entry_ptr, strlen((char *)temp_header_entry_ptr));
                            }
                        }

                        if (temp_entry_tag != NULL)
                        {
                            if(temp_entry_ptr != NULL)
                                CMIMemoryUnlock(temp_entry_tag);

                            (void)CMIMemoryRelease(&temp_entry_tag);
                        }


                        if (temp_header_enrty_tag != NULL)
                        {
                            if(temp_header_entry_ptr != NULL)
                                CMIMemoryUnlock(temp_header_enrty_tag);

                            (void)CMIMemoryRelease(&temp_header_enrty_tag);
                        }
                    }
                    CMIMemoryUnlock(current_tag);
                }
            }
        }

    }
    else if ((obj_property != NULL) && (obj_property->type == OFS_HTTP_HEADER_FULL))
    {
        if ((obj_property->property.full_http_header.header_full != NULL) &&
            (obj_property->property.full_http_header.full_header_length != NULL))
        {
            status = OfsCacheAllocHttpHeaderMemory(object_tag,
                                                   HTTP_HEADER_TYPE_FULL,
                                                   *obj_property->property.full_http_header.full_header_length,
                                                   &current_tag);

            if (OK == status)
            {
                status = CMIMemoryLock(current_tag, (void**)&header_buff_ptr);

                if ((OK == status) && (header_buff_ptr != NULL))
                {
                    /* Not a header string - so not memsetting */
                    memcpy(header_buff_ptr,
                           obj_property->property.full_http_header.header_full,
                           (size_t)*obj_property->property.full_http_header.full_header_length);

                    CMIMemoryUnlock(current_tag);
                }
            }
        }
    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsAddHttpRequestHeader",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetHttpResponseHeaderEntry
 *  Description   : Gets the header value corresponding to input entry
 *
 *  Paramters     : OBJ_TAG object_tag
 *                  OFS_OBJ_PROPERTY *obj_property
 *
 *  Changes       :
 *  Returns       : OK - If successfull
 *                  ERROR - Some error occurred
 *                  ILLEGAL_PARAMETER - Invalid parameter passed
 ******************************************************************************/
STATUS OfsGetHttpResponseHeaderEntry(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERROR;
    USHORT indx;
    ULONG size_in_cache = 0;
    MEMORY_TAG header_tag = NULL;
    char      *header_buff_ptr = NULL;

    if (obj_property != NULL)
    {
        status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, object_tag, &indx);

        if (ERR_OFS_INVALID_OBJECT_TAG == status)
        {
            status = OfsSchemeObjTagToIndex(HTTP_SCHEME, object_tag, &indx);
        }

        if (OK == status)
        {
            if (OFS_CACHE_INVALID_INDEX == g_ofs_data.object_tag_list[indx].cache_index)
            {
                /* Object has no cache entry, hence get the header info from f_ofs_http_header_cache */
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                                             HTTP_HEADER_TYPE_FULL,
                                                             &size_in_cache,
                                                             &header_tag);
            }
            else
            {
                /* Object has a cache entry, hence get the header info from f_ofs_cache */
                status = OfsGetHttpHeaderInfoFromObjectCache(g_ofs_data.object_tag_list[indx].cache_index,
                                                             &size_in_cache,
                                                             &header_tag);
            }

            /* Parse the header and retrieve the corresponding value */
            status = CMIMemoryLock(header_tag, (void**)&header_buff_ptr);

            if ((OK == status) &&
                (header_buff_ptr != NULL) &&
                (obj_property->property.one_header_entry.entry != NULL) &&
                (obj_property->property.one_header_entry.entry_length > 0) &&
                (obj_property->property.one_header_entry.value != NULL) &&
                (*obj_property->property.one_header_entry.value_length > 0))
            {
                status = HTTReadResponseHdrEntry((UBYTE *)header_buff_ptr,
                                                 size_in_cache,
                                                 obj_property->property.one_header_entry.entry,
                                                 obj_property->property.one_header_entry.entry_length,
                                                 obj_property->property.one_header_entry.value,
                                                 obj_property->property.one_header_entry.value_length);
            }
            else /* CQ775921 */
            {
                status = ILLEGAL_PARAMETER;
            }

            if (NULL != header_buff_ptr)
            {
                if(OK != CMIMemoryUnlock(header_tag))
                {
                    OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "OfsGetHttpResponseHeaderEntry",
                             "CMIMemoryUnlock Failed for header_tag "));
                }
            }
        }
    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsGetHttpResponseHeaderEntry",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetHttpResponseHeaderFull
 *  Description   : Returns the complete http response header
 *
 *  Paramters     : OBJ_TAG object_tag
 *                  OFS_OBJ_PROPERTY *obj_property
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsGetHttpResponseHeaderFull(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERROR;
    USHORT indx;
    ULONG size_in_cache = 0;
    MEMORY_TAG header_tag = NULL;
    char      *header_buff_ptr = NULL;
    ULONG length_to_copy;

    if (obj_property != NULL)
    {
        status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, object_tag, &indx);

        if (ERR_OFS_INVALID_OBJECT_TAG == status)
        {
            status = OfsSchemeObjTagToIndex(HTTP_SCHEME, object_tag, &indx);
        }

        if (OK == status)
        {
            if (OFS_CACHE_INVALID_INDEX == g_ofs_data.object_tag_list[indx].cache_index)
            {
                /* Object has no cache entry, hence get the header info
                   from f_ofs_http_header_cache */
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                                             HTTP_HEADER_TYPE_FULL,
                                                             &size_in_cache,
                                                             &header_tag);
            }
            else
            {
                /* Object has a cache entry, hence get the header info
                   from f_ofs_cache */
                status = OfsGetHttpHeaderInfoFromObjectCache(g_ofs_data.object_tag_list[indx].cache_index,
                                                            &size_in_cache,
                                                            &header_tag);
            }
            if (OK == status)
            {
                status = CMIMemoryLock(header_tag, (void**)&header_buff_ptr);

                if ((OK == status) &&
                    (obj_property->property.full_http_header.header_full != NULL))
                {
                    length_to_copy = (((*obj_property->property.full_http_header.full_header_length) < (size_in_cache)) ?
                                     (*obj_property->property.full_http_header.full_header_length) : (size_in_cache));

                    memcpy(obj_property->property.full_http_header.header_full,
                           header_buff_ptr,
                           (size_t)length_to_copy);

                    /* If insufficient buffer supplied */
                    if(size_in_cache > *obj_property->property.full_http_header.full_header_length)
                    {
                        status = NOT_OK;
                    }

                    *obj_property->property.full_http_header.full_header_length = length_to_copy;

                }

                if (header_buff_ptr != NULL)
                {
                    status = CMIMemoryUnlock(header_tag);
                }
            }
        }
    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsGetHttpResponseHeaderFull",
                 "ERROR - status = %d ", status));
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : OfsGetHttpResponseCode
 *  Description   : Fetches the HTTP header from the object cache and retreives
 *                  response code
 *
 *  Paramters     : OBJ_TAG object_tag - Object tag corresponding to the object
 *                  OFS_OBJ_PROPERTY *obj_property - pointer to object property where
 *                                                   response code will be copied
 *
 *  Changes       :
 *  Returns       : OK - Successfull
 *                  NOT_OK - Failure
 *
 * CQ 962911
 ******************************************************************************/

STATUS OfsGetHttpResponseCode(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = NOT_OK;
    USHORT indx;
    ULONG size_in_cache = 0;
    MEMORY_TAG header_tag = NULL;
    UBYTE  *header_buff_ptr = NULL;

    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "OfsGetHttpResponseCode",
             "Entered object_tag = %lu ", object_tag));

    if (obj_property != NULL)
    {
        /* Here we get the index based on scheme type because if this function is
           called for any other scheme by mistake it should fail here itself */

        status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, object_tag, &indx);

        if (ERR_OFS_INVALID_OBJECT_TAG == status)
        {
            status = OfsSchemeObjTagToIndex(HTTP_SCHEME, object_tag, &indx);
        }

        if (OK == status)
        {
            if (OFS_CACHE_INVALID_INDEX == g_ofs_data.object_tag_list[indx].cache_index)
            {
                /* Object has no cache entry, hence get the header info
                   from f_ofs_http_header_cache */
                status = OfsGetHeaderInfoFromHttpHeaderCache(object_tag,
                                                             HTTP_HEADER_TYPE_FULL,
                                                             &size_in_cache,
                                                             &header_tag);
            }
            else
            {
                /* Object has a cache entry, hence get the header info
                   from f_ofs_cache */
                status = OfsGetHttpHeaderInfoFromObjectCache(g_ofs_data.object_tag_list[indx].cache_index,
                                                            &size_in_cache,
                                                            &header_tag);
            }
            if (OK == status)
            {
                status = CMIMemoryLock(header_tag, (void**)&header_buff_ptr);

                if(OK == status)
                {
                    status = ReadHttpStatusCode(header_buff_ptr,
                                                size_in_cache,      /* CQ 1152950, instead of doing strlen of the stored header, this is correct */
                                                &(obj_property->property.response_code.response_code));

                    CMIMemoryUnlock(header_tag);
                }
                else
                {
                    status = NOT_OK;

                    OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "OfsGetHttpResponseCode",
                             "CMIMemoryLock failed for header tag "));

                }
            }
            else
            {
                OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "OfsGetHttpResponseCode",
                         "Header not found in cache "));
            }
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "OfsGetHttpResponseCode",
                     "Object is not of HTTP scheme "));
        }
    }

    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
             "OfsGetHttpResponseCode",
             "return status = %d ",status));

    return status;

}
/*******************************************************************************
 *
 *  Function Name : ReadHttpStatusCode
 *  Description   : Reads the HTTP status code from the HTTP response header passed
 *
 *  Paramters     : UBYTE *buffer - pointer to the HTTP header
 *                  buffer_len - length of the input buffer
 *                  ULONG *status_code - pointer where response code will be copied to
 *  Changes       :
 *  Returns       : OK - Successfull
 *                  NOT_OK - Failure
 *  CQ 962911,
 *  CQ 1152110, changed buffer_len from  UBYTE to ULONG as header can be more than UBYTE
 ******************************************************************************/
static STATUS ReadHttpStatusCode(UBYTE *buffer, ULONG buffer_len, ULONG *status_code)
{
  STATUS status = NOT_OK;
  char *temp_ptr = NULL;
  UBYTE temp_buffer[MAX_HTTP_STATUS_LINE_LEN] = {0};
  /*   CQ 1152950, changed count from  UBYTE to ULONG as header can be more than UBYTE */
  ULONG count = 0;

  OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
           "ReadHttpStatusCode",
           "Entered "));

  /* No NULL check included intentionally as this is a static function */
  if(buffer_len > 0)
  {
      /* Copy the HTTP status line to temp buffer and convert it to lower case */
      while((count<MAX_HTTP_STATUS_LINE_LEN) && (count<buffer_len))
      {
          temp_buffer[count] = tolower(buffer[count]);
          count++;
      }

      /* The HTTP response line would look something like
         HTTP/1.1 200 OK  or HTTP/1.0 404 Not Found etc */
      temp_ptr = (char *)strstr((char *)temp_buffer, HTTP_VER_1);

      if(NULL == temp_ptr)
      {
          temp_ptr = (char *)strstr((char *)temp_buffer, HTTP_VER_1_1);
      }
      if(NULL != temp_ptr)
      {
          /* We use HTTP_VER_1_1 to skip because the length of HTTP 1.0 and HTTP 1.1 wil be same */
          temp_ptr+= strlen(HTTP_VER_1_1);

          /* Skip any space characters */
          temp_ptr = strskp((char *)temp_ptr);

          *status_code = atoi(temp_ptr);
          status = OK;
      }
  }
  else
  {
      OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
               "ReadHttpStatusCode",
               "Invalid Input"));
  }


  OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
           "ReadHttpStatusCode",
           "Return status = %d ",status));

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : HttpNotModified
 *  Description   : The Cached Object has not changed.
 *                  Read from the Cache and inform the APP of a successful
 *                  acquisition.
 *
 *  Input Params  : object_index     index of object in object_tag_list
                    cache_lifetime   time till which the object can be cached
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void HttpNotModified(USHORT object_index,TIME_STAMP cache_lifetime)
{
  OFS_CACHE_VALIDITY validity;
  NDS_TIME nds_time;

  /* Result of Conditional Get: cached version has not been modified
     We must update its last checked timestamp in the cache */
  (void)OfsCacheGetValidity(g_ofs_data.object_tag_list[object_index].cache_index, &validity);
  /* Calculate new last checked timestamp for the cached object */
  if (GetUtcNdsCurrentTime(&nds_time) == OK)  /* time n/a if never tuned to a TS */
  {
    validity.http.last_checked = ConvertNdsTimeToTimeStamp(&nds_time);
  }
  else
  {
    validity.http.last_checked = 0; /* this will ensure we always regard it as 'expired' */
  }

  /* set cache_lifetime */
  validity.http.cache_lifetime= cache_lifetime;

  (void)OfsCacheSetValidity(g_ofs_data.object_tag_list[object_index].cache_index, &validity);

  OfsCacheRead(g_ofs_data.object_tag_list[object_index].cache_index, object_index);

}

/*******************************************************************************
 *
 *  Function Name : HttpNewResourceCreated
 *  Description   : A new resource has been created.
 *                  Inform the APP of a successful creation.
 *
 *  Input Params  : payload  containing :
 *                  new_url          memory tag for newly created URL
 *
 *                  object_index     index of object in object_tag_list
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void HttpNewResourceCreated(OFS_PL_HTTP_RESULT *payload, USHORT object_index)
{
  UBYTE *p_newURL;

  /* store memory tag to be released later when Close is done */
  g_ofs_data.object_tag_list[object_index].add_info_tag = payload->new_url;
  if ((g_ofs_data.object_tag_list[object_index].add_info_tag != NULL) &&
      (CMIMemoryLock(g_ofs_data.object_tag_list[object_index].add_info_tag,
                     (void**)&p_newURL) == OK))
  {
    OfsOpenSucceeded(object_index, p_newURL, strlen((char *)p_newURL));
  }
  else
  {
    OfsOpenFailed(object_index, ERR_OFS_UNSPECIFIED);
  }

}

/*******************************************************************************
 *
 *  Function Name : HandleHttpNoReply
 *  Description   : inform client of HTTP 204 response via
 *                  EV_OFS_REQUEST_ACK_NO_REPLY event
 *
 *  Input Params  : object_index    of item
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void HandleHttpNoReply(USHORT object_index)
{
  PL_OFS_REQUEST_ACK_NO_REPLY no_reply_payload;
  USHORT next_index;

  /* Delete the old version of the cached object (if it exists) */
  RemoveHttpObject(object_index);

  /* Send the client an event to tell it the request was acknowledged */

  /* Note that there may be several object acquisitions chained together:
     we need to report back on each of them  */

  while (object_index != NO_LINK)
  {
    g_ofs_data.object_tag_list[object_index].state = OBJ_STATE_PROCESSED;
    next_index = g_ofs_data.object_tag_list[object_index].link;

    /*If a client is awaiting acknowledgment that this object has arrived*/
    if (g_ofs_data.object_tag_list[object_index].send_event.send_event.client_ev_queue != NULL)
    {
      /* send message to the client */
      no_reply_payload.object_tag = OFS_INDEX_TO_TAG(object_index);
      OfsSendEventToClient(&g_ofs_data.object_tag_list[object_index].send_event,
                           EV_OFS_REQUEST_ACK_NO_REPLY,
                           &no_reply_payload,
                           sizeof(no_reply_payload));
    }
    else
    {
      /* Either a preload object or acquisition cancelled - clean up */
      OfsFreeObjectTag(object_index);
    }

    object_index = next_index;
  }
}

/*******************************************************************************
 *
 *  Function Name : HttpStopObjAcquisition
 *  Description   : Remove any old cached version and inform the APP that the
 *                  object acquisition stop successfully
 *
 *  Input Params  : object_index     index of object in object_tag_list
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void HttpStopObjAcquisition(USHORT object_index)
{
    /* Delete the old version of the cached object (if it exists) */
    RemoveHttpObject(object_index);
    OfsObjectAcqCloseSucceeded(object_index);
}


/*******************************************************************************
 *
 *  Function Name : HandleHttpError
 *  Description   : Remove any old cached version and inform the APP that the
 *                  object has not been acquired
 *
 *  Input Params  : payload  containing :
 *                  http_result      HTT_RESULT values
 *                  new_url          valid for some http_result values
 *
 *                  object_index     index of object in object_tag_list
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void HandleHttpError(OFS_PL_HTTP_RESULT *payload, USHORT object_index)
{
    STATUS status;
    BOOLEAN http_read_err_resp  = FALSE; /* CQ 1000971 */

    switch (payload->http_result)
    {
        case HTT_RESOURCE_REDIRECTED:
                status = ERR_OFS_OBJECT_REDIRECTED;
                g_ofs_data.object_tag_list[object_index].add_info_tag = payload->new_url;
            break;

        case HTT_RESOURCE_MOVED:
                status = ERR_OFS_OBJECT_MOVED;
                g_ofs_data.object_tag_list[object_index].add_info_tag = payload->new_url;
            break;

        case HTT_BAD_REQUEST:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_BAD_REQUEST;
            break;

        case HTT_NO_INTERNAL_RESOURCE:
                status = ERR_OFS_NO_INTERNAL_RESOURCE;
            break;

        case HTT_ACCESS_FORBIDDEN:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_ACCESS_FORBIDDEN;
            break;

        case HTT_CONTENT_NOT_FOUND:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_CONTENT_NOT_FOUND;
            break;

        case HTT_CONTENT_GONE:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_CONTENT_GONE;
            break;

        case HTT_SERVER_ERROR:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_SERVER_ERROR;
            break;

        case HTT_DATA_CORRUPTION:
                status = ERR_OFS_OBJ_NOT_FOUND;
            break;

        case HTT_SOCKET_CONNECTION_ERROR:
                status = ERR_OFS_SOCKET_CONNECTION_ERROR;
            break;

        case HTT_IP_NETWORK_DOWN:
                status = ERR_OFS_IP_NETWORK_DOWN;
            break;

        case HTT_UNAUTHORISED_ACCESS:
                status = ERR_OFS_UNAUTHORISED_REQUEST;
            break;

        case HTT_DNS_NAME_RESOLVE_ERROR:
                status = ERR_OFS_DNS_NAME_RESOLVE_ERROR;
            break;

        case HTT_REQUESTED_RANGE_NOT_SUPPORTED:
                http_read_err_resp  = TRUE;
                status = ERR_OFS_REQUESTED_RANGE_NOT_SUPPORTED;
            break;

        default:
                status = ERR_OFS_UNSPECIFIED;
            break;
    }

    /* CQ 1000971 - HTTP error status response handling in core HTTP client */
    if ((TRUE == g_ofs_data.object_tag_list[object_index].extra_obj_info.http_error_resp_required) &&
        (TRUE == http_read_err_resp ) &&
        (payload->object_size > 0))
    {
        ReadHttpObject(payload);
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
             "HandleHttpError",
             "ERROR - status = %d ", status));

        /* Delete the old version of the cached object (if it exists) */
        RemoveHttpObject(object_index);
        OfsOpenFailed(object_index, status);
    }
}

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
/*******************************************************************************
 *
 *  Function Name : ConvertHttpStatusToOfsStatus
 *  Description   : Converts the HTTP status code to OFS status code
 *
 *  Input Params  : payload  containing :
 *                  USHORT http_resp_status_code
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ConvertHttpStatusToOfsStatus(USHORT http_resp_status_code)
{
    STATUS status;

    switch (http_resp_status_code)
    {
        case HTT_RESOURCE_REDIRECTED:
                status = ERR_OFS_OBJECT_REDIRECTED;
            break;

        case HTT_RESOURCE_MOVED:
                status = ERR_OFS_OBJECT_MOVED;
            break;

        case HTT_BAD_REQUEST:
                status = ERR_OFS_BAD_REQUEST;
            break;

        case HTT_NO_INTERNAL_RESOURCE:
                status = ERR_OFS_NO_INTERNAL_RESOURCE;
            break;

        case HTT_ACCESS_FORBIDDEN:
                status = ERR_OFS_ACCESS_FORBIDDEN;
            break;

        case HTT_CONTENT_NOT_FOUND:
                status = ERR_OFS_CONTENT_NOT_FOUND;
            break;

        case HTT_CONTENT_GONE:
                status = ERR_OFS_CONTENT_GONE;
            break;

        case HTT_SERVER_ERROR:
                status = ERR_OFS_SERVER_ERROR;
            break;

        case HTT_DATA_CORRUPTION:
                status = ERR_OFS_OBJ_NOT_FOUND;
            break;

        case HTT_SOCKET_CONNECTION_ERROR:
                status = ERR_OFS_SOCKET_CONNECTION_ERROR;
            break;

        case HTT_IP_NETWORK_DOWN:
                status = ERR_OFS_IP_NETWORK_DOWN;
            break;

        case HTT_UNAUTHORISED_ACCESS:
                status = ERR_OFS_UNAUTHORISED_REQUEST;
            break;

        case HTT_DNS_NAME_RESOLVE_ERROR:
                status = ERR_OFS_DNS_NAME_RESOLVE_ERROR;
            break;

        case HTT_REQUESTED_RANGE_NOT_SUPPORTED:
                status = ERR_OFS_REQUESTED_RANGE_NOT_SUPPORTED;
            break;

        default:
                status = ERR_OFS_UNSPECIFIED;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsActionHttpReadStatus
 *  Description   : report read object status to APP. If there is >1 outstanding
 *                  request for a particular object, the event will be repeated
 *                  for each request.
 *
 *  Input Params  : payload  containing object tag, address of object data,
 *                           size of object and reported status
 *  Output Params : nil
 *
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/

void OfsActionHttpReadStatus(OFS_PL_HTTP_READ_STATUS *payload)
{
  USHORT indx;
  STATUS status;

    /* find ofs obj tag from HTTP obj tag */
  if ( payload->security_scheme == TRUE )
  {
    status = OfsSchemeObjTagToIndex(HTTPS_SCHEME, payload->object_tag, &indx);
  }
  else
  {
    status = OfsSchemeObjTagToIndex(HTTP_SCHEME, payload->object_tag, &indx);
  }

  if (status != OK)
  {
    OfsError(OFS_INVALID_OBJ_TAG);
    /* This should never happen, but if it does we cannot use the indx to free
       the object_tag_list entry, and we cannot find the client to report the
       failure to!
    */
    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
             "OfsActionHttpReadStatus",
             "ERROR - OFS_INVALID_OBJ_TAG status = %d ", status));
  }
  else
  {
    if (payload->rpt_status == READ_COMPLETED )
    {
      /* Send the client an event to tell it the object has arrived */
      /* Object is now open*/
      OfsOpenSucceeded(indx, payload->ptr_object, payload->object_size);
    }
    /*CQ 1000971 - HTTP error status response handling in core HTTP client*/
    else if (READ_ERROR_RESPONSE_COMPLETED == payload->rpt_status)
    {
       g_ofs_data.object_tag_list[indx].ofs_cache_not_required = TRUE;
       status = ConvertHttpStatusToOfsStatus(payload->http_resp_status_code);
       /* Notify application of failed acq */
       OfsObjectErrorResponseRead(indx, payload->ptr_object, payload->object_size, status);

    }
    else
    {
       OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OfsActionHttpReadStatus",
                "ERROR - OFS_HTTP_OBJECT_READ_ERROR "));

      OfsError(OFS_HTTP_OBJECT_READ_ERROR);

      /* Delete the cache entry */
      RemoveHttpObject(indx);

      /* CQ 975685 : Box reboots while stop key is pressed during fast forward. */
      if(payload->rpt_status == READ_ABORTED_BY_CLIENT)
      {
          OfsObjectAcqCloseSucceeded(indx);
      }
      else
      {
          /* Notify application of failed acq */
          OfsOpenFailed(indx, ERR_OFS_OBJ_ACQUISITION_FAILED);
      }
    }
  }
}

/*******************************************************************************
 *
 *  Function Name : RemoveHttpObject
 *  Description   : Remove the HTTP object from the cache if it exists
 *
 *  Input Params  : object_index    index of object in object_tag_list
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void RemoveHttpObject(USHORT object_index)
{
  USHORT next_index;
  USHORT cache_index;

  cache_index = g_ofs_data.object_tag_list[object_index].cache_index;
  if (cache_index != OFS_CACHE_INVALID_INDEX)
  {
    /* object exists in the cache */
    while (object_index != NO_LINK)
    {
      next_index = g_ofs_data.object_tag_list[object_index].link;
      /* remove the reference to the cache entry for the acquisition request */
      g_ofs_data.object_tag_list[object_index].cache_index = OFS_CACHE_INVALID_INDEX;
      object_index = next_index;
    }
    while (OfsCacheGetLockCount(cache_index) > 0)
    {
      /* Decrement the Cache lock count */
      (void)OfsCacheUnlock(cache_index);
    }
    (void)OfsCacheRemoveObject(cache_index);
  }
}

/*******************************************************************************
 *
 *  Function Name : RestoreHttpCacheLocks
 *  Description   : Restore the cache lock count for any linked acquisitions.
 *
 *  Input Params  : object_index    index of object in object_tag_list
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void RestoreHttpCacheLocks(USHORT object_index)
{
  USHORT next_index;
  USHORT cache_index;

  cache_index = g_ofs_data.object_tag_list[object_index].cache_index;
  object_index = g_ofs_data.object_tag_list[object_index].link;
  while (object_index != NO_LINK)
  {
    next_index = g_ofs_data.object_tag_list[object_index].link;
    /* create a reference to the cache entry for the acquisition request */
    g_ofs_data.object_tag_list[object_index].cache_index = cache_index;
    /* increment the cache and CMI memory lock counts */
    (void)OfsCacheIncLock(cache_index);
    (void)OfsCacheIncMemoryLock(cache_index);
    object_index = next_index;
  }
}

#endif /* HTTPC_USED */

