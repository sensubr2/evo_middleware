/*****************************************************************************
*  Copyright (c) 2000 - 2001 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsTask.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The OFS task handling events from dsmcc and http
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.21  $$Author:   dharmendrap  $$Date:   Jul 03 2007 16:13:34  $
*
******************************************************************************/

/*Ansi includes*/
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"
#include "file.h"
#ifdef DSM_USE_I_PACKAGER
#include "device.h"
#include "apisvm.h"
#include "xt_t048.h"
#include "database.h"
#include "apisienq.h"
#include "sienq.h"
#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#else
#include "dsm_pu.h"
#include "dsm_nq.h"
#endif /* CORE_DSMCC_OPEN_FILTER */
#include "xconn.h"
#endif /*DSM_USE_I_PACKAGER*/
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
#include "httpcevt.h"
#endif
#include "coredbg.h"

/* Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"


/* declare global data */
OS_EVENT *OFS_EV_QUEUE;


/*Local functions*/

#ifdef DSM_USE_I_PACKAGER
static void SimulateDsmccPmtDesc(void);/*DEMO ONLY*/
#endif
#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *info_string); /*DEBUG ONLY*/
#endif

static void OfsActionCheckOfsObjStatus(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);


/*******************************************************************************
 *
 *  Function Name : OFSTask
 *  Description   : the ofs task for comunicating with the dsmcc
 *                  http and application tasks
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void OfsTask (void *pdata)
{
    OSMsg *msg;
    UBYTE err;

    pdata = pdata; /*to remove Lint warning 715*/
    /* synchronise all tasks */
    OSSemPend(task_sync_sem, 0, &err);

    /* initialise the OFS */
    OfsInit ();

    /* post to next task */
    OSSemPost(task_sync_sem);

    /* initialise File system */
    FMInitFile ();

    /* initialise USBFS */

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    InitialiseUsbfs();
#endif 
    /* loop around in task */
    for (;;)
    {
        /* get a message from the queue */
        msg = OSQPend(OFS_EV_QUEUE, 0, &err);

        /* check for NULL msg */
        if (msg != NULL)
        {
          DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsTask", "received event: 0x%X [%d]", msg->msg_ev,msg->msg_ev));
          switch (msg->msg_ev)
          {
#ifdef HTTPC_USED
            case OFS_API_EV_CONFIG_PROXY_SERVER:
              OfsApiActionConfigProxyServer((MEMORY_TAG *)msg->msg_pl);
              break;

            case OFS_API_EV_CONFIG_USER_AGENT:
              OfsApiActionConfigUserAgent((MEMORY_TAG *)msg->msg_pl);
              break;

#ifndef ENABLE_IP_MPF_SUPPORT
            case OFS_EV_CONFIG_RETURN_PATH:
              OfsActionConfigReturnPath(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_API_EV_CONFIG_RETURN_PATH:
              OfsApiActionConfigReturnPath(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_MAKE_CONNECTION:
              OfsActionMakeConnection((OFSFNCLBK *)msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_API_EV_MAKE_CONNECTION:
              OfsApiActionEstablishConnection(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_MAKE_CONNECTION_EX:
              OfsActionMakeConnectionEx(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_IF_ACCESS_STATUS:
                OfsActionInferfaceAccessStatus(msg->msg_pl, msg->mailbox, msg->mb_count);
                break;

            case OFS_API_EV_MAKE_CONNECTION_EX:
              OfsApiActionEstablishConnectionEx(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

/* added to enable CQ9452 - Simple dial up API's */
            case OFS_API_EV_SET_REMOTE_LOGIN_DETAILS:
                OfsApiActionSetRemoteLoginDetails(msg->msg_pl, msg->mailbox, msg->mb_count);
                break;

            case OFS_API_EV_SET_REMOTE_PHONE_NUMBER:
                OfsApiActionSetRemotePhoneNumber(msg->msg_pl, msg->mailbox, msg->mb_count);
                break;

            case OFS_EV_CLOSE_CONNECTION:
              OfsActionCloseConnection(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_API_EV_CLOSE_CONNECTION:
              OfsApiActionCloseConnection(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_REGISTER_NETWORK_STATUS:
                OfsApiActionRegisterNetworkCallback(msg->msg_pl, msg->mailbox, msg->mb_count);
                break;

            case OFS_EV_GET_NETWORK_STATUS:
                OfsApiActionGetNetworkStatus(msg->msg_pl);
                break;               
  
            case OFS_EV_HTTP_COMM_LINK_STATUS:
              OfsActionHttpCommLinkReport(msg->msg_pl);
              break;
            
            case OFS_EV_HTTP_RTNPATH_CONFIG_STATUS:
              OfsActionHttpRtnPathStatus(msg->msg_pl);
              break;
            
#endif

            case OFS_API_EV_POST_DATA:
              OfsApiActionPostData(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_HTTP_RESULT:
              OfsActionHttpResult(msg->msg_pl);
              break;

            case OFS_EV_HTTP_READ_STATUS:
              OfsActionHttpReadStatus(msg->msg_pl);
              break;

            case OFS_EV_HTTP_SERVER_CONFIG_STATUS:
              OfsActionServerConfigStatus(msg->msg_pl);
              break;

            case OFS_EV_POST_OBJECT:
              OfsActionPostObject(msg->msg_pl);
              break;

            case OFS_EV_SET_CLIENT_PROPERTY:
              OfsActionSetClientProperty(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;
              
/* Refer CR 898856, CQ 1261155 */
            case OFS_EV_REGISTER_CLIENT:
              OfsApiActionRegisterClient(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

#endif  /* HTTPC_USED */
            case OFS_EV_CHECK_OFS_OBJ_STATUS_SYNC:
              OfsActionCheckOfsObjStatus(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_DSMCC_CAROUSEL_DISABLED:
              OfsProcessDsmccCarouselDisabled();
              break;

            case OFS_EV_DSMCC_CAROUSEL_UPDATED:
              OfsProcessDsmccCarouselUpdated();
              break;

            case OFS_EV_DSMCC_OBJECT_ACQUIRED:
              OfsProcessDsmccObjectAcquired(msg->msg_pl);
              break;

            case OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED:
              OfsProcessDsmccObjectNotAcquired(msg->msg_pl);
              break;

            case OFS_EV_SERVICE_FOUND:

#ifdef DSM_USE_I_PACKAGER
              SimulateDsmccPmtDesc();/*DEMO ONLY*/
#endif /*DSM_USE_I_PACKAGER*/
              break;

            case OFS_EV_OPEN_OBJECT:
              OfsActionOpenObject(msg->msg_pl);
              break;

            case OFS_EV_CLOSE_OBJECT:
              OfsActionCloseObject(msg->msg_pl);
              break;

            case OFS_EV_TRG_ATVEF_TRIGGER:
              OfsActionAtvefTrigger(msg->msg_pl);
              break;

            case OFS_EV_DSMCC_START_URL:
              OfsProcessDsmccCarouselEnabled(msg->msg_pl);
              break;

            case OFS_EV_ADD_MONITOR_OBJ:
              OfsStartMonitoringObject(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_REMOVE_MONITOR_OBJ:
              OfsStopMonitoringObject(msg->msg_pl);
              break;

            case OFS_EV_PURGE_CACHE:
              OfsActionPurgeCache(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_SET_OBJECT_PROPERTY:
            case OFS_EV_SET_OBJECT_PROPERTY_ASYNC:
              OfsActionSetObjectProperty(msg->msg_ev,msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_GET_OBJECT_PROPERTY:
              OfsActionGetObjectProperty(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_READ_OBJECT:
                OfsActionReadObject(msg->msg_pl);
              break;    
              
            case OFS_EV_WRITE_OBJECT:
                OfsActionWriteObject(msg->msg_pl);
              break;

            case OFS_EV_CACHE_CLEAR:
              OfsActionCacheClear(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_OPEN_OBJECT_SYNC:
              OfsActionOpenObjectSync(msg->msg_pl, msg->mailbox, msg->mb_count);
              break;

            case OFS_EV_DSMCC_SRG_ACQUIRED:
              OfsProcessDsmccSRGAcquired(msg->msg_pl);
              break;
             
            default:
              OfsError(OFS_UNHANDLED_OS_MSG_RECEIVED);
              break;
          }

          /* free the buffer */
          OSFreeMsgBuffer (msg);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsSendEventToClient
 *  Description   :
 *
 *  Parameters    : client           destination of event
 *                  event            event to send
 *                  payload          payload to send
 *                  payload_size     payload size
 *
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsSendEventToClient(const OFS_SEND_CLIENT_EVENT *send_event, ULONG event, void *payload, UBYTE payload_size)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

    /* If we have an event queue to post the event on */
    if (send_event != NULL)
    {
        if (send_event->send_event_type == EV_QUEUE)
        {
            if (send_event->send_event.client_ev_queue)
            {
                status = OSQEasyPost(payload, payload_size, send_event->send_event.client_ev_queue,
                    OFS_TASK, DUMMY_TASK, event);
            }
        }
        else /* send_event->send_event_type == FN_CALLBACK */
        {
            if (send_event->send_event.client_callback_fn)
            {
                send_event->send_event.client_callback_fn(event, payload, payload_size);
                status = OK;
            }
        }
    }
    else
    {
      OfsError(OFS_UNKNOWN_CLIENT);
    }

    if (status != OK)
    {
      OfsError(OFS_POST_TO_CLIENT_FAILURE);
      status = ERR_OFS_UNSPECIFIED;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsObjTagToIndex
 *  Description   : validate an object tag and return the index of the
 *                  corresponding entry in the object_tag_list
 *
 *  Parameters    : object_tag      The tag to be checked
 *                  p_index         Where to return the index value
 *  Changes       : *p_index        Contains the desired index value (if OK)
 *  Returns       : STATUS          OK if successful,
 *                                  otherwise ERR_OFS_INVALID_OBJECT_TAG
 *
 ******************************************************************************/
STATUS OfsObjTagToIndex(OBJ_TAG object_tag, USHORT *p_index)
{
    STATUS status = ERR_OFS_INVALID_OBJECT_TAG;
    ULONG indx = 0;

    /* This will remove signature or corrupt the value if sig is missing */
    indx = object_tag ^ OFS_TAG_SIG;

    if (indx < NO_OF_OBJECT_HANDLES
        && g_ofs_data.object_tag_list[indx].scheme != NO_SCHEME)
    {
      *p_index = (USHORT)indx;
      status = OK;
    }

    return (status);
}
/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *
 *  Function Name : IsOfsObjOpen
 *  Description   : Check if the object is open corresponding to the filename
 *
 *  Parameters    : filename      name of the file to be removed
 *                 
 *  Changes       : nothing
 *  Returns       : status             TRUE if object is open,
 *                                     otherwise FALSE
 *
 ******************************************************************************/
BOOLEAN IsOfsObjOpen(UBYTE *filename)
{
    BOOLEAN obj_status = FALSE;
    OFS_PL_OBJ_FILE_NAME pld = {NULL};
    OFS_PL_SYNC_OBJ_STATUS ret_pld = {FALSE};
    ULONG ret_event;

    pld.filename = filename;

    /* ULive01732516: Crash in OFS while accessing thumbnails */
    if(OS_NO_ERR == OSQEasyPostSyncTimeout(&pld, 
                                           sizeof(pld), 
                                           OFS_EV_QUEUE, 
                                           OSGetTaskID(), 
                                           OFS_TASK,
                                           OFS_EV_CHECK_OFS_OBJ_STATUS_SYNC,
                                           &ret_event,
                                           &ret_pld,
                                           sizeof(ret_pld),
                                           0))
    {
        obj_status = ret_pld.obj_status;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "IsOfsObjOpen", "Error: OSQEasyPostSyncTimeout failed"));
    }

    return (obj_status);
}

/****************************************************************************
*
*  Function Name : OfsActionIsOfsObjOpen   
*  Description   : Handler for OFS_EV_CHECK_OFS_OBJ_STATUS_SYNC
*  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
*                  mailbox_count
*  Returns       : void
*  
*  ULive01732516: Crash in OFS while accessing thumbnails  
*****************************************************************************/
static void OfsActionCheckOfsObjStatus(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_OBJ_STATUS ret_pld = {FALSE};
#ifdef SAM_USED
    OFS_PL_OBJ_FILE_NAME *pld = payload;
    UBYTE *filename = pld->filename;
    ULONG indx = 0;
#endif /* SAM_USED */
   
#ifdef SAM_USED
    for(indx=0; indx < NO_OF_OBJECT_HANDLES; indx++)
    {           
        if(HDD_SCHEME == g_ofs_data.object_tag_list[indx].scheme)
        {
			if(g_ofs_data.object_tag_list[indx].cache_filename != NULL)
			{
            	if(strcmp((char *)g_ofs_data.object_tag_list[indx].cache_filename, (char *)filename) == 0)
            	{
            	    ret_pld.obj_status = TRUE;
            	    break;
            	}
			}
        }
    }
#else
    payload = payload;
#endif /* SAM_USED */

    if(OS_NO_ERR != OSSyncResponse(&ret_pld, 
                                   sizeof(ret_pld), 
                                   mailbox, 
                                   OFS_TASK,
                                   0,
                                   OFS_EV_SYNC_RETURN, 
                                   mailbox_count))
    {
        CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "OfsActionIsOfsObjOpen", "Error: OSSyncResponse failed"));
    }    
}

/*******************************************************************************
 *
 *  Function Name : OfsSchemeObjTagToIndex
 *  Description   : validate an object tag for a specific scheme and return the
 *                  index of the corresponding entry in the object_tag_list
 *
 *  Parameters    : scheme_type     DSMCC_SCHEME, HTTP_SCHEME, etc.
 *                  object_tag      The tag to be checked
 *                  p_index         Where to return the index value
 *  Changes       : *p_index        Contains the desired index value (if OK)
 *  Returns       : STATUS          OK if successful,
 *                                  otherwise ERR_OFS_INVALID_OBJECT_TAG
 *
 ******************************************************************************/
STATUS OfsSchemeObjTagToIndex(UBYTE scheme_type, OBJ_TAG object_tag, USHORT *p_index)
{
  STATUS status = ERR_OFS_INVALID_OBJECT_TAG;
  ULONG indx;

  /* This will remove signature or corrupt the value if sig is missing */
  indx = object_tag ^ OFS_TAG_SIG;

  if (indx < NO_OF_OBJECT_HANDLES
      && g_ofs_data.object_tag_list[indx].scheme == scheme_type)
  {
    *p_index = (USHORT)indx;
    status = OK;
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsGetObjectInformation
 *  Description   : Read info for this object
 *
 *  Parameters      object_tag     object_tag - A reference to the object
 *                  index          index in cache
 *                  ofs_obj_info   the Object information
 *
 *  Changes       :
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS OfsGetObjectInformation(USHORT indx, OFS_OBJECT_INFORMATION *ofs_obj_info)
{
    STATUS status = NOT_OK;
    UBYTE *ofs_object_type;

    switch(g_ofs_data.object_tag_list[indx].scheme)
    {
        case HTTP_SCHEME:

            if (g_ofs_data.object_tag_list[indx].object_type_tag == NULL)
            {
                status = ERR_OFS_NO_HTTP_CONTENT_TYPE;
            }
            else
            {
                ofs_obj_info->src = HTTP_SOURCE;
                if(OK == (status = CMIMemoryLock(g_ofs_data.object_tag_list[indx].object_type_tag, (void **)&ofs_object_type)))
                {
                    ofs_obj_info->information.http_info.mime_type = &(g_ofs_data.object_tag_list[indx].object_type_tag);
                    ofs_obj_info->information.http_info.mime_type_len = strlen((char *)ofs_object_type);
                    CMIMemoryUnlock(g_ofs_data.object_tag_list[indx].object_type_tag);
                }
            }
            break;
        case DSMCC_SCHEME:
            ofs_obj_info->src = DSMCC_SOURCE;
            status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
        case FILE_SCHEME:
            ofs_obj_info->src = FILE_SOURCE;
            status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
        default:
            status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsError
 *  Description   :
 *
 *  Parameters    : error_code
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsError(UBYTE error_code)
{
  UBYTE error_string[TEMP_BUFFER_LENGTH];
  UBYTE error_num[TEMP_BUFFER_LENGTH];

  sprintf((char*)error_string, "OFS Error: ");
  sprintf((char*)error_num, "%u\n", (unsigned int)error_code);
  strncat((char*)error_string, (char*)error_num, TEMP_BUFFER_LENGTH - strlen((char*)error_string));
  error_string[TEMP_BUFFER_LENGTH - 1] = '\0'; /* just in case it got truncated */

  /*Output error_string for OFS error reporting */

#ifdef DEBUG_STRINGS_TO_RS232
  SendRs232Info(error_string);
#endif
}


/*******************************************************************************
 *
 *  Function Name : OfsInfo
 *  Description   :
 *
 *  Parameters    : info
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
#ifdef OFS_INFO_DEBUG_STRINGS
void OfsInfo(UBYTE *info)
{
  UBYTE info_string[TEMP_BUFFER_LENGTH];

  sprintf((char*)info_string, "OFS Info : ");
  if( ( strlen((char*)info_string) + strlen((char*)info)) < TEMP_BUFFER_LENGTH )
    strcat((char*)info_string, (char*)info);

  /*Output error_string for OFS error reporting */

#ifdef DEBUG_STRINGS_TO_RS232
  SendRs232Info(info_string);
#endif
}
#endif /*OFS_INFO_DEBUG_STRINGS*/




/*******************************************************************************
 *  DEMO ONLY
 *  Function Name : SimulateDsmccPmtDesc
 *  Description   : Simulate SVM task sending DSM task a DSM_EV_ENABLE_DSMCC msg
 *                  on receipt of an Assoc Tag PMT descriptor
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
#ifdef DSM_USE_I_PACKAGER

static void SimulateDsmccPmtDesc(void)
{
  SERVICE_REF service_ref;
    SERVICE_STATUS service_status;
  DSM_PL_ENABLE_DSMCC_CAROUSEL dsmcc_payload;
  DSM_PL_ENABLE_TRIGGER_HANDLER trg_payload;


  /* Get service_ref and service_status, we are supposing here there will be
  always a live-viewing running in this point */
  XCGetLiveServiceAndStatus(&service_ref, &service_status);

  /*Simulate SVM enabling DSM engine on receipt of DSMCC PMT descriptor*/
  dsmcc_payload.service_ref.service_id = service_ref.service_id;
  dsmcc_payload.service_ref.transport_stream_id = service_ref.transport_stream_id;
  dsmcc_payload.service_ref.original_network_id = service_ref.original_network_id;
  trg_payload.service_ref.service_id = service_ref.service_id;
  trg_payload.service_ref.transport_stream_id = service_ref.transport_stream_id;
  trg_payload.service_ref.original_network_id = service_ref.original_network_id;

  /*Simulate DSMCC PMT descriptor*/
  switch(service_ref.service_id)
  {
    case I_SERVICE_ID_A1:
    case I_SERVICE_ID_A2:
      /*Disable Trigger Handler*/
      OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_DISABLE_TRIGGER_HANDLER, 1, 0);

      /*Enable Trigger Handler*/
      trg_payload.es_pid = I_PID_A;
      OSQEasyPostDlyLoop(&trg_payload, sizeof(DSM_PL_ENABLE_TRIGGER_HANDLER), DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_ENABLE_TRIGGER_HANDLER, 1, 0);

      /*Disable dsmcc*/
      OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_DISABLE_DSMCC_CAROUSEL, 1, 0);

      /*Enable Dsmcc*/
      dsmcc_payload.es_pid = I_PID_A;
      OSQEasyPostDlyLoop(&dsmcc_payload, sizeof(DSM_PL_ENABLE_DSMCC_CAROUSEL), DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_ENABLE_DSMCC_CAROUSEL, 1, 0);

          break;

    case I_SERVICE_ID_B1:
    case I_SERVICE_ID_B2:
      /*Disable dsmcc*/
      OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_DISABLE_DSMCC_CAROUSEL, 1, 0);

      /*Enable Dsmcc*/
      dsmcc_payload.es_pid = I_PID_B;
      OSQEasyPostDlyLoop(&dsmcc_payload, sizeof(DSM_PL_ENABLE_DSMCC_CAROUSEL), DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_ENABLE_DSMCC_CAROUSEL, 1, 0);
      break;

    case I_SERVICE_ID_C1:
    case I_SERVICE_ID_C2:
       /*Disable dsmcc*/
      OSQEasyPostDlyLoop(NULL, 0, DSM_EV_QUEUE, SVM_TASK,
      DSM_TASK, DSM_EV_DISABLE_DSMCC_CAROUSEL, 1, 0);

      /*Enable Dsmcc*/
      dsmcc_payload.es_pid = I_PID_C;
      OSQEasyPostDlyLoop(&dsmcc_payload, sizeof(DSM_PL_ENABLE_DSMCC_CAROUSEL), DSM_EV_QUEUE, SVM_TASK,
        DSM_TASK, DSM_EV_ENABLE_DSMCC_CAROUSEL, 1, 0);
      break;

    default:
      /*Do not enable DSMCC engine*/
      break;
   }
}
#endif /*DSM_USE_I_PACKAGER*/


