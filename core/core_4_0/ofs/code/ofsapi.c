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
*  File Name           :    OFSAPI.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The OFS's API functions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.29  $$Author:   SudiptoR  $$Date:   Jan 22 2007 19:45:38  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI/SHIM Includes */
#include "hditype.h"
#include "hdimodem.h"
#ifdef CDI
#include "hdishim_pvr.h"
#include "osw_iface.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisvm.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "apidev.h"
#endif /*ENABLE_WIFI_SUPPORT*/
#include "apirtc.h"

/* Intermodule includes */
#include "file.h"
#include "rtc.h"
#include "coretask.h"
#include "dsmevent.h"
#include "ip_util.h"
#include "ipevent.h"
#include "network_dev.h"
#ifdef SAM_USED
#include "xi64api.h"
#include "sam.h"
#endif
#ifdef HTTPC_USED
#include "httpcevt.h"
#endif

#if (defined (HTTPC_USED) || defined (SELECT_NETWORK_DEVICE) || defined(ENABLE_DYNAMIC_RETURNPATH))
#include "ip_util.h"
#endif
#include "ofs.h"
#include "bfs.h"
#include "ffs.h"
#include "ofsevent.h"
#include "ca_core.h"
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#include "netutils.h"
#include "hmc_nwmgr.h"
#include "apihmcnwmgr.h"
#endif

#ifdef CDI
#include "osw_ether.h"
#include "osw_fs_mount.h"
#endif

#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#endif /*ENABLE_WIFI_SUPPORT*/

/* Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"
#include "coredbg.h"
#ifdef IP_CMDC_SI_CLIENT
#include "apisienq.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#endif

#ifdef ENABLE_MOCA_SUPPORT
#include "trmocadev.h"
#endif
#include "trbridgedev.h"
#define INT_PSTN_RETRIES 0
#define INT_PSTN_RETRY_DELAY 1
#ifndef CDI
#ifdef TRECK_USED
static RTNPATH_CONFIG_STATUS cb_rtnpath_cfg_status = RTNPATH_NOT_CONFIGURED;
static MODEM_CONNECTION cb_comm_link_status = MODEM_NOT_CONNECTED;
extern OS_EVENT* cb_sync_sem;
extern void GetIfaceName(USHORT port_index, UBYTE *iface_name);
extern void SetCurrentIfaceIndex(USHORT port_index);


static void OfsIntPstnCB(ULONG event, void *payload, UBYTE payload_size);
#endif /* TRECK_USED */
#endif /* !CDI */

#if (defined(CDI) && defined(TRECK_USED))
extern void HandleRetriggerIPAcquisition(void);
#endif

#ifndef ENABLE_IP_MPF_SUPPORT
#ifdef ENABLE_DYNAMIC_RETURNPATH
extern STATUS GetActiveNwDevType(NW_DEV_TYPE *nw_device_type);
#endif /* ENABLE_DYNAMIC_RETURNPATH */

#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
#define CABLE_MODEM_INDEX  1
#define WIFI_INDEX         2
STATUS SetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */
#endif /* ENABLE_IP_MPF_SUPPORT */

#ifdef SAM_USED
static STATUS OfsGetSAMObjectAttributes(
                        UBYTE                 *filename,
                        LONG                   sam_client_id,
                        OFS_OBJECT_ATTRIBUTES *pobjectattr);
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
STATUS WiFiSetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);
#endif
/*******************************************************************************
 *
 *  Function Name : OfsApplCallbackFn
 *  Description   : Application client callback function posts event and payload
 *                  to application event queue.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsApplCallbackFn(ULONG event, void *payload, UBYTE payload_size)
{
    if (OSQEasyPost(payload, payload_size, APP_EV_QUEUE,
                OFS_TASK, DUMMY_TASK, event) != OK)
    {
        OfsError(OFS_POST_TO_CLIENT_FAILURE);
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "OfsApplCallbackFn",
                 "ERROR - OSQEasyPost() failed to post event to APP_EV_QUEUE !!!"));
    }
}


/****************************************************************************
 *
 *  Function Name : APIOfsObjectOpen
 *  Description   : Open an object for use. Ptr to object will be posted
 *                  back. If the operation completes successfully then either
 *                  an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  open_mode       "r" open existing
 *                                  "w" to create new
 *                  size            The size of the object
 *                                  (valid only if "w" open mode)
 *                  object_tag      (output) where to return the reference to
 *                                  the object
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpen(const UBYTE *object_name, UBYTE  *open_mode, ULONG size, OBJ_TAG *object_tag)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    if((object_name != NULL) && (open_mode != NULL))
    {
        status = OFSOpen(object_name, open_mode, size, object_tag, APP_EV_QUEUE);

#ifdef OFS_INFO_DEBUG_STRINGS
        {
            UBYTE temp[TEMP_BUFFER_LENGTH];
            UBYTE status_string[TEMP_BUFFER_LENGTH];

            sprintf((char*)temp, "OP tag 0x%x, name ", (USHORT)*object_tag);
            sprintf((char*)status_string, ", status = 0x%x", status);
            if((strlen((char*)temp) + strlen((char*)object_name) + strlen((char*)status_string))< TEMP_BUFFER_LENGTH )
            {
                strcat((char*)temp, (char*)object_name);
                strcat((char*)temp, (char*)status_string);
            }

            OfsInfo(temp);
        }
#endif /*OFS_INFO_DEBUG_STRINGS*/
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsObjectOpen",
                 "ERROR - PARAMETER_ERROR"));
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectOpenSync
 *  Description   : Open an object for use. Ptr to object will be returned.
 *
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  open_mode       "r" open existing
 *                                  "w" to create new
 *                  file_base       pointer to object data
 *                  size            The size of the object
 *                                  (valid only if "w" open mode)
 *                  object_tag      (output) where to return the reference to
 *                                  the object
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpenSync(const UBYTE *object_name, UBYTE  *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
  STATUS status;

  OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
          "APIOfsObjectOpenSync",
          "Entry "));

  if((object_name != NULL) && (open_mode != NULL) && (file_base != NULL) && (size != NULL) && (object_tag != NULL))
  {
    status = OFSOpenSync(object_name, open_mode, file_base, size, object_tag);
  }
  else
  {
    status = ILLEGAL_PARAMETER;

    OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "APIOfsObjectOpenSync",
            "Error- ILLEGAL_PARAMETER object_name 0x%X open_mode 0x%X file_base 0x%X size 0x%X object_tag 0x%X",
             object_name,
             open_mode,
             file_base,
             size,
             object_tag));
  }

  OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
           "APIOfsObjectOpenSync",
           "returns status = %d ", status));

  return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectClose
 *  Description   : API interface to release an object
 *
 *  Parameters    : object_tag      A reference to the object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectClose (OBJ_TAG object_tag)
{
    STATUS status;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIOfsObjectClose ","object_tag=%u",object_tag));
    status = OFSClose(object_tag);

#ifdef OFS_INFO_DEBUG_STRINGS
    {
        UBYTE temp[TEMP_BUFFER_LENGTH];
        sprintf((char*)temp, "CL tag 0x%x, status = 0x%x", (USHORT)object_tag, status);
        OfsInfo(temp);
    }
#endif /*OFS_INFO_DEBUG_STRINGS*/

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectRemove
 *  Description   : API interface to remove an object resident in file system
 *  Parameters    : object_name         Pointer to string (NULL terminated)
 *                                      containing the URL of the object to delete
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectRemove (const UBYTE *object_name)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    if(object_name != NULL)
    {
        status = OFSRemove(object_name);

#ifdef OFS_INFO_DEBUG_STRINGS
        {
            UBYTE temp[TEMP_BUFFER_LENGTH];
            UBYTE status_string[TEMP_BUFFER_LENGTH];

            sprintf((char*)temp, "RM name ");
            sprintf((char*)status_string, ", status = 0x%x", status);

            if((strlen((char*)temp) + strlen((char*)object_name) + strlen((char*)status_string)) < TEMP_BUFFER_LENGTH )
            {
                strcat((char*)temp, (char*)object_name);
                strcat((char*)temp, (char*)status_string);
            }

            OfsInfo(temp);
        }
#endif /*OFS_INFO_DEBUG_STRINGS*/
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsObjectRemove",
                 "ERROR - PARAMETER_ERROR"));
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectPreload
 *  Description   : API interface to preload an object into cache
 *
 *  Parameters    :
 *                  object_name         The name of the object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectPreload (const UBYTE *object_name)
{
  STATUS status;
  ULONG dummy_size = 0xFFFFFFFF; /*Because we are reading this value, irrelevant*/
  OBJ_TAG dummy_tag; /*Because only preload, client needs no record of this object*/


  /* We are pre-loading so issue the request without providing an event queue
     to post a reponse on.  This will prevent any response being sent back. */
  status = OFSOpen(object_name, (UBYTE*)"r", dummy_size, &dummy_tag, NULL);

#ifdef OFS_INFO_DEBUG_STRINGS
  {
    UBYTE temp[TEMP_BUFFER_LENGTH];
    UBYTE status_string[TEMP_BUFFER_LENGTH];

    sprintf((char*)temp, "PL name ");
    sprintf((char*)status_string, ", status = 0x%x", status);

    if((strlen((char*)temp) + strlen((char*)object_name) + strlen((char*)status_string)) < TEMP_BUFFER_LENGTH )
    {
      strcat((char*)temp, (char*)object_name);
      strcat((char*)temp, (char*)status_string);
    }

    OfsInfo(temp);
  }
#endif /*OFS_INFO_DEBUG_STRINGS*/

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIOfsGetObjectInformation
 *  Description   : Retrieves the object type
 *
 *  Parameters    : object_tag - A reference to the object
 *  Out - param   : obj_info - The returned object type
 *  Changes       : Nothing
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIOfsGetObjectInformation(OBJ_TAG object_tag, OFS_OBJECT_INFORMATION *obj_info)
{
    STATUS status = NOT_OK;
    USHORT indx;

    if(obj_info != NULL)
    {
        status = OfsObjTagToIndex(object_tag, &indx);

        if(OK == status)
        {
            status = OfsGetObjectInformation(indx, obj_info);
        }
        else
        {
            status = NOT_OK;
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "APIOfsGetObjectInformation",
                 "ERROR - OfsObjTagToIndex() failed "));
        }

    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "APIOfsGetObjectInformation",
                 "ERROR - obj_info == NULL "));
    }

    return (status);
}

/******************************************************************************
 * Function: APIOfsGetArchiveInformation
 ******************************************************************************/
 /*!
 *
 * \brief      .            This function is used to retrieve the NDS Simple Archive
 *                          Information based on the request given by App.
 *
 * \param[in]  .            OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req        Object request info
 *
 * \param[in & out]  .      OFS_ARCHIVE_INFORMATION *archive_obj_info
 *
 * \return     .            OK      success
 *                          NOT_OK  Object tag found, but corrupted. Due to signature fail, crc fail, etc.,
 *                          ILLEGAL_PARAMETER - if ofs_archive_info_req or archive_obj_info is NULL
 *                          ERR_OFS_INVALID_OBJECT_TAG - When Invalid object_tag is passed in the request
 *                          ERR_OFS_INVALID_SCHEME - if object does not belong to valid scheme
 *
 * \Comments   .            Once Archive is downloaded, Application can request Core for the Archive information which includes Archive Version,
 *                          Number of files, File name for each file and if any flags / properties associated with the Archive / File.
 *                          Currently applicable for DSMCC and HTTP objects.
 *
 ******************************************************************************/
STATUS APIOfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    STATUS status = NOT_OK;

    if((ofs_archive_info_req != NULL) && (archive_obj_info != NULL) )
    {
         status = OfsGetArchiveInformation(ofs_archive_info_req, archive_obj_info);
    }
    else
    {
       OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
               "APIOfsGetArchiveInformation",
               "ERROR - obj_info == NULL "));
       status = ILLEGAL_PARAMETER;
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsConfigProxyServer
 *  Description   : API interface to set the proxy server configuration
 *
 *  Parameters    : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsConfigProxyServer (PROXY_SERVER *proxy_config)
{

#ifdef HTTPC_USED
    STATUS status = NOT_OK;
    PROXY_SERVER *p_proxy;
    MEMORY_TAG proxy_server_tag;

    if (proxy_config)
    {
        if (CMIMemoryRequest(&proxy_server_tag, 0, sizeof(PROXY_SERVER)) == OK)
        {
            if (CMIMemoryLock(proxy_server_tag, (void**)&p_proxy) == OK)
            /* only returns OK or MEMORY_DISCARDED */
            {
                memcpy(p_proxy, proxy_config, sizeof(PROXY_SERVER));
                CMIMemoryUnlock(proxy_server_tag);
                status = OK;
            }
            else
            {
                CMIMemoryRelease(&proxy_server_tag);
                status = ERR_OFS_NO_INTERNAL_RESOURCE;
            }
        }
    }
    else
    {
        proxy_server_tag = NULL;
        status = OK;
    }

    if (status == OK)
    {
        if (OSQEasyPost(&proxy_server_tag, sizeof(proxy_server_tag), OFS_EV_QUEUE,
            OSGetTaskID(), OFS_TASK, OFS_API_EV_CONFIG_PROXY_SERVER) != OK)
        {
            if (proxy_config)
            {
                CMIMemoryRelease(&proxy_server_tag);
            }
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
        }
    }
#else  /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsConfigProxyServer",
                 "ERROR - status = %d ", status));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsConfigUserAgent
 *  Description   : API interface to notify the name of the User Agent
 *                  (ie. the Browser)
 *
 *  Parameters    : user_agent  pointer to null-terminated string
 *                              name of Browser
 *  Changes       :
 *  Returns       : STATUS      if OK, final STATUS will be posted as payload
 *                              to EV_OFS_USER_AGENT_CONFIG
 *
 ******************************************************************************/
STATUS APIOfsConfigUserAgent(const UBYTE *user_agent)
{

#ifdef HTTPC_USED
    STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;
    UBYTE *p_user_agent;
    MEMORY_TAG user_agent_tag;
    size_t buffer_length = 0;

    if (user_agent)
    {
        buffer_length = strlen((char *)user_agent) + 1;

        if (CMIMemoryRequest(&user_agent_tag, 0, buffer_length) == OK)
        {
            if (CMIMemoryLock(user_agent_tag, (void**)&p_user_agent) == OK)
            {
                memcpy(p_user_agent, user_agent, buffer_length);
                CMIMemoryUnlock(user_agent_tag);
                status = OK;
            }
            else
            {
                CMIMemoryRelease(&user_agent_tag);
                status = ERR_OFS_NO_INTERNAL_RESOURCE;
            }
        }
    }
    else
    {
        user_agent_tag = NULL;
        status = OK;
    }

    if (status == OK)
    {
        if (OSQEasyPost(&user_agent_tag, sizeof(user_agent_tag), OFS_EV_QUEUE,
            OSGetTaskID(), OFS_TASK, OFS_API_EV_CONFIG_USER_AGENT) != OK)
        {
            if (user_agent)
            {
                CMIMemoryRelease(&user_agent_tag);
            }
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
        }
    }
#else  /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsConfigUserAgent",
                 "ERROR - status = %d ", status));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIOfsHttpGetExtendedError
 *  Description   : Retrieves the error codes
 *
 *  Parameters    : *area - where to put what we were doing when the fault occurred
 *                  *fault - where to put what went wrong
 *  Changes       : Nothing
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS APIOfsGetHttpExtendedError(UBYTE *area, UBYTE *fault)
{
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#ifdef HTTPC_USED
    status = GetExtendedError(area, fault);
#endif

    return (status);
}


/****************************************************************************
 *
 *  Function Name : APIOfsPostData
 *  Description   : Post data to an object (currently supported only for HTTP
 *                  objects).  If the operation completes successfully then
 *                  either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  post_data_size  The size of the data to be posted
 *                  post_data       Pointer to the data to be posted
 *                  object_tag      (output) where to return the reference to
 *                                  the object
 *  Changes       :
 *  Returns       : STATUS          if OK, final STATUS will be posted as event
 *                                         EV_OFS_OBJECT_ACQUIRED or
 *                                         EV_OFS_OBJECT_NOT_ACQUIRED
 *
 ******************************************************************************/
STATUS APIOfsPostData(const UBYTE *object_name,
                      ULONG post_data_size,
                      const UBYTE *post_data,
                      OBJ_TAG *object_tag)
{
  STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#ifdef HTTPC_USED

  ULONG return_event;
  OFS_PL_API_POST_DATA payload;
  OFS_PL_SYNC_RETURN return_payload;

  payload.object_name = object_name;
  payload.post_data_size = post_data_size;
  payload.post_data = post_data;
  payload.object_tag= object_tag;

  if (OSQEasyPostSync(&payload, sizeof(payload), OFS_EV_QUEUE, OSGetTaskID(),
        OFS_TASK, OFS_API_EV_POST_DATA, &return_event, &return_payload,
        sizeof(return_payload)) == OK )
  {
    status = return_payload.status;
  }

#ifdef OFS_INFO_DEBUG_STRINGS
  {
    UBYTE temp[TEMP_BUFFER_LENGTH];
    UBYTE status_string[TEMP_BUFFER_LENGTH];

    sprintf((char*)temp, "OP tag 0x%x: ", (USHORT)*object_tag);
    sprintf((char*)status_string, ", status = 0x%x", status);

    if((strlen((char*)temp) + strlen((char*)object_name) + strlen((char*)status_string)) < TEMP_BUFFER_LENGTH )
    {
      strcat((char*)temp, (char*)object_name);
      strcat((char*)temp, (char*)status_string);
    }
    OfsInfo(temp);
  }
#endif /*OFS_INFO_DEBUG_STRINGS*/

#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsPostData",
                 "ERROR - status = %d ", status));
    }

  return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsReadAtvefTriggerPayload
 *  Description   : API Read Atvef Trigger's payload
 *
 *  Parameters    : TAG tag
 *                : UBYTE *ptr
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsReadAtvefTriggerPayload(TAG tag,
                                     UBYTE *ptr,
                                     UBYTE ptr_len)
{
  STATUS status;

  status = OfsReadAtvefTriggerPayload(tag, ptr, ptr_len);

  #ifdef OFS_INFO_DEBUG_STRINGS
  {
      UBYTE temp[TEMP_BUFFER_LENGTH];
      sprintf((char*)temp, "ATVEF Payload Tag %lu, status = 0x%x", (ULONG)tag, status);
      OfsInfo(temp);
  }
  #endif /*OFS_INFO_DEBUG_STRINGS*/

  return(status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsReadStartUrlTriggerPayload
 *  Description   : API get start URL for interactive content.
 *
 *  Parameters    : TAG tag
 *                : UBYTE *ptr
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
  STATUS status;

  status = OfsReadDsmccStartUrl( tag,
                                 ptr,
                                 ptr_len);

  #ifdef OFS_INFO_DEBUG_STRINGS
  {
      UBYTE temp[TEMP_BUFFER_LENGTH];
      sprintf((char*)temp, "STURL Payload Tag %lu, status = 0x%x", (ULONG)tag, status);
      OfsInfo(temp);
  }
  #endif /*OFS_INFO_DEBUG_STRINGS*/

  return(status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsStartMoniteringObject
 *  Description   : API to allow the app to register an interest in
 *                : monitoring an object for updates.  If successful then any
 *                  update events will be posted on the application event
 *                  queue.
 *
 *  Parameters    : const UBYTE *object_name
 *                : TAG *tag
 *
 *  Changes       : TAG *tag
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsStartMonitoringObject(const UBYTE *object_name, TAG *tag)
{
  STATUS status;

  status = OFSRequestStartMonitoringObject(object_name, tag, APP_EV_QUEUE);

  #ifdef OFS_INFO_DEBUG_STRINGS
  {
      UBYTE temp[TEMP_BUFFER_LENGTH];
      sprintf((char*)temp, "Ofs Update Tag %lu Assigned, status = 0x%x", (ULONG)tag, status);
      OfsInfo(temp);
  }
  #endif

  return(status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsStopMoniteringObject
 *  Description   : API to allow the app to de-register interest in
 *                : monitoring an object.
 *
 *  Parameters    : TAG tag
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsStopMonitoringObject(TAG tag)
{
  STATUS status;

  status = OFSRequestStopMonitoringObject(tag);

  #ifdef OFS_INFO_DEBUG_STRINGS
  {
      UBYTE temp[TEMP_BUFFER_LENGTH];
      sprintf((char*)temp, "Ofs Update Tag %lu Unassigned, status = 0x%x", (ULONG)tag, status);
      OfsInfo(temp);
  }
  #endif

  return(status);
}



/****************************************************************************
 *
 *  Function Name : APIOfsSetSecurityMode
 *  Description   : API to allow the app to pass the security mode and its associated
 *                  data to the verifier.  This is used by the Remote iChannel.
 *
 *                  See CQ16009.
 *
 *  Parameters    : UBYTE *security_blob
 *
 *  Changes       : Nothing
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetSecurityMode(UBYTE *security_blob)
{
#ifndef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
    return OFSSetSecurityMode(security_blob);
#else
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#ifdef HTTPC_USED
    status = OFSSetSecurityMode(security_blob, OfsApplCallbackFn);
    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsSetSecurityMode",
                 "ERROR - status = %d ", status));
    }
#endif /* end of IOFS_NEW_INTERFACE */
    return status;
#endif
}


/****************************************************************************
 *
 *  Function Name : APIOfsConfigProxyServerEx
 *  Description   : API interface to set the proxy server configuration
 *
 *  Parameters    : PROXY_SERVER *proxy_config
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsConfigProxyServerEx (PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEvent)
{

#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;

    status = OFSConfigServer(proxy_config, OFSSendClientEvent);
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsConfigProxyServerEx",
                 "ERROR - status = %d ", status));
    }

    return status;

}

/****************************************************************************
 *
 *  Function Name : APIOfsSetRemoteLoginDetailsEx
 *  Description   : API interface to set the return path user name and
 *                  password if supported.
 *
 *  Parameters    : UBYTE* user_name
 *                  UBYTE* password
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIOfsSetRemoteLoginDetailsEx(UBYTE* user_name,
                                     UBYTE* password,
                                     OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;
    user_name = user_name;
    password = password;
    OFSSendClientEvent = OFSSendClientEvent;

    status = ERR_OFS_SCHEME_NOT_AVAILABLE;

    return status;

}


/****************************************************************************
 *
 *  Function Name : APIOfsSetRemoteDialNumberEx
 *  Description   :     API interface to set the return dial phone number if supported
 *              See document STA-8028
 *
 *  Parameters    :UBYTE* phone_number,  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteDialNumberEx(UBYTE* phone_number,
                                   OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;
    phone_number = phone_number;
    OFSSendClientEvent = OFSSendClientEvent;

    status = ERR_OFS_SCHEME_NOT_AVAILABLE;

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsConfigUserAgentEx
 *  Description   : API interface to notify the name of the User Agent
 *                  (ie. the Browser)
 *
 *  Parameters    : user_agent  pointer to null-terminated string
 *                              name of Browser
 *                  OFSFNCLBK   OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS      if OK, final STATUS will be posted as payload
 *                              to EV_OFS_USER_AGENT_CONFIG
 *
 ******************************************************************************/
STATUS APIOfsConfigUserAgentEx(const UBYTE *user_agent,
                               OFSFNCLBK OFSSendClientEvent)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;

    status = OFSConfigUserAgent(user_agent, OFSSendClientEvent);
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */


    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsConfigUserAgentEx",
                 "ERROR - status = %d ", status));
    }

    return status;


}


/****************************************************************************
 *
 *  Function Name : APIOfsRegisterClient
 *  Description      : This API allows a client to register itself with the OFS and Http.
 *
 *  Parameters      : OFSFNCLBK OFSSendClientEvent
 *  Changes          :
 *  Returns           : STATUS           OK if successful
 *
 ******************************************************************************/
/* Refer CR 898856 */
STATUS APIOfsRegisterClient (OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;

#ifdef HTTPC_USED
    status = ERR_OFS_UNSPECIFIED;
    status = OfsRegisterClient(OFSSendClientEvent);
#else
    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
#endif
    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "APIOfsRegisterClient",
                "status = %d ", status));

    return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsObjectOpenEx
 *  Description   : Open an object for use. If the operation completes successfully
 *                  then either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  open_mode       "r" open existing
 *                                  "w" to create new
 *                  size            The size of the object
 *                                  (valid only if "w" open mode)
 *                  object_tag
 *                  OFSFNCLBK       OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpenEx (const UBYTE *object_name,
                           UBYTE *open_mode,
                           ULONG size,
                           OBJ_TAG object_tag,
                           OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;


    status = OFSOpenObjectEx(object_name, open_mode, size, object_tag, OFSSendClientEvent);

#ifdef OFS_INFO_DEBUG_STRINGS
  {
    UBYTE temp[TEMP_BUFFER_LENGTH];
    UBYTE status_string[TEMP_BUFFER_LENGTH];

    sprintf((char*)temp, "OP tag 0x%x, name ", (USHORT)object_tag);
    sprintf((char*)status_string, ", status = 0x%x", status);

    if((strlen((char*)temp) + strlen((char*)object_name) + strlen((char*)status_string))< TEMP_BUFFER_LENGTH )
    {
      strcat((char*)temp, (char*)object_name);
      strcat((char*)temp, (char*)status_string);
    }

    OfsInfo(temp);
  }
#endif /*OFS_INFO_DEBUG_STRINGS*/

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsObjectOpenEx",
                 "ERROR - status = %d ", status));
    }

    return (status);
}

/****************************************************************************************
 *
 *  Function Name : APIOfsGetObjectNameList
 *  Description   : Gets the list of object names based on ofs_url which describes
 *                  the schema type & the id (e.g carousel id in case of DSMCC)
 *
 *  Parameters    : ofs_url    input: string describing the schema type & the id
 *                                 based on which search is to be performed
 *                  no_of_objects  i/o : no of objects requested & gets updated
 *                                       with no of objects returned
 *                  object_request  input : request structure
 *
 *                  obj_name_list   output : response structure for which application should
 *                                           allocate memory as per no of objects requested
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *                                  STATUS_MORE_DATA_AVAILABLE
 *****************************************************************************************/

STATUS APIOfsGetObjectNameList(UBYTE *ofs_url,
                               USHORT *no_of_objects,
                               OBJECT_REQUEST *object_request,
                               OBJ_NAME_LIST *obj_name_list)
{
    STATUS status = ILLEGAL_PARAMETER;
    UBYTE scheme;
    UBYTE scheme_len;

    if((ofs_url != NULL) && (no_of_objects != NULL)
        && (object_request != NULL) && (obj_name_list != NULL)
         && (*no_of_objects != 0))
    {
        OfsFindSchemeType(ofs_url, &scheme, &scheme_len);

        if(DSMCC_SCHEME == scheme)
        {
            status = OfsGetDSMCCObjNameList(ofs_url, no_of_objects, object_request, obj_name_list, FALSE);
        }
        else
        {
            status = ERR_OFS_INVALID_SCHEME;
        }
    }

    return (status);
}


/****************************************************************************************
 *
 *  Function Name : APIOfsPrefetchObjects
 *  Description   : Schedules the modules for the object list provided
 *
 *  Parameters    : no_of_objects  input : no of objects requested
 *
 *                  obj_name_list   input :list of object names
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *                                  STATUS_MORE_DATA_AVAILABLE
 *****************************************************************************************/

STATUS APIOfsPrefetchObjects(OBJ_NAME_LIST *obj_name_list,
                             USHORT no_of_objects)
{
    STATUS status = ILLEGAL_PARAMETER;
#ifdef DSMCC_USED

    if((obj_name_list != NULL)
         && (no_of_objects != 0))
    {
		status = OfsDSMCCScheduleObjectModules(obj_name_list,no_of_objects);
	}

#endif /* DSMCC_USED */

    return (status);
}

/****************************************************************************
 *
 *  Function Name : APIOfsGetNoOfObjects
 *  Description   : Gets the number of objects in the given path.The search
 *                  is based on the ofs_url which is concatenation of schema type
 *                  and an id (Carousel id in case of DSMCC)
 *
 *  Parameters    : ofs_url   input: string describing the schema type & the id
 *                                 based on which search is to be performed
 *                  obj_path  input:  path in which to search the objects,
 *                                    if null  gives the total no of objects
 *                  no_of_objects output:   no of objects present
 *
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/

STATUS APIOfsGetNoOfObjects(UBYTE *ofs_url,
                            UBYTE *obj_path,
                            USHORT *no_of_objects)
{
    STATUS status = ILLEGAL_PARAMETER;
    UBYTE scheme;
    UBYTE scheme_len;
    OBJECT_REQUEST object_request;

    if((no_of_objects != NULL) && (ofs_url != NULL))
    {
        OfsFindSchemeType(ofs_url, &scheme, &scheme_len);

        if(DSMCC_SCHEME == scheme)
        {
            object_request.obj_path = obj_path;
            status = OfsGetDSMCCObjNameList(ofs_url, no_of_objects, &object_request, NULL, TRUE);
        }
        else
        {
            status = ERR_OFS_INVALID_SCHEME;
        }
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : APIOfsPostDataEx
 *  Description   : Post data to an object (currently supported only for HTTP
 *                  objects).  If the operation completes successfully then
 *                  either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                  event will be posted on the application event queue.
 *
 *  Parameters    : object_name     The name of the object and its path
 *                  post_data_size  The size of the data to be posted
 *                  post_data       Pointer to the data to be posted
 *                  object_tag      object_tag
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS          if OK, final STATUS will be posted as event
 *                                         EV_OFS_OBJECT_ACQUIRED or
 *                                         EV_OFS_OBJECT_NOT_ACQUIRED
 *
 ******************************************************************************/
STATUS APIOfsPostDataEx(const UBYTE *object_name,
                        ULONG post_data_size,
                        const UBYTE *post_data,
                        OBJ_TAG object_tag,
                        OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#ifdef HTTPC_USED

    status = OFSPostEx(object_name, post_data_size, post_data, object_tag, OFSSendClientEvent);

#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsPostDataEx",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsObjectCloseEx
 *  Description   : API interface to release an object.
 *
 *  Parameters    : object_tag - Reference to the object.
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectCloseEx (OBJ_TAG object_tag, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;
    OFSSendClientEvent = OFSSendClientEvent; /* PCLINT 715*/
    status = OFSClose(object_tag);

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsObjectCloseEx",
                  "ERROR - status = %d ", status));
    }

    return (status);
}
/****************************************************************************
 *
 *  Function Name : APIOfsSuspendDownload
 *  Description   : This api allows the client to pause the current HTTP download .
 *
 *  Parameters    : object_tag - Reference to the object.
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSuspendDownload(OBJ_TAG object_tag, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = NOT_OK;
    OFSSendClientEvent = OFSSendClientEvent; /* PCLINT 715*/
    status = OFSSuspend(object_tag);

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsSuspendDownload",
                  "ERROR - status = %d ", status));
    }
    return (status);
}
/*******************************************************************************
 *
 *  Function Name : APIOfsCreateObjectTag
 *  Description   : This fn calls OFSCreateObjectTag() which validates the
 *                  client and creates object tag
 *
 *  Parameters    : OBJ_TAG *p_object_tag,
 *                  OFSFNCLBK OFSSendClientEvent
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsCreateObjectTag (OBJ_TAG *p_object_tag, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ERROR;

    if ((p_object_tag != NULL) &&
        (OFSSendClientEvent != NULL))
    {
        status = OFSCreateObjectTag(p_object_tag, OFSSendClientEvent);
    }

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "APIOfsObjectCloseEx",
                  "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsSetObjectProperty
 *  Description   : This fn calls OFSSetObjectProperty() which sets
 *                  object specific properties as passed by client.
 *
 *  Parameters    :OBJ_TAG object_tag,
 *                 OFS_OBJ_PROPERTY *obj_property
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS  status = ERROR;

    if (obj_property != NULL)
    {
        status = OFSSetObjectProperty(object_tag, obj_property);
    }

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsSetObjectProperty",
                  "ERROR - status = %d ", status));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APIOfsSetObjectPropertyAsync
 *  Description   : This fn calls OFSSetObjectProperty() which sets
 *                  object specific properties as passed by client.
 *                  This is an ASYNC API which returns immediately.
 *                  At present, error notification in case of an OFS error
 *                  is not returned from this, the subsequent call to OpenObject
 *                  is expected to produce and report the error.
 *
 *  Parameters    :OBJ_TAG object_tag,
 *                 OFS_OBJ_PROPERTY *obj_property
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetObjectPropertyAsync(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS  status = ILLEGAL_PARAMETER;

    if (obj_property != NULL)
    {
        status = OFSSetObjectPropertyAsync(object_tag, obj_property);
    }

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsSetObjectProperty",
                  "ERROR - status = %d ", status));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APIOfsGetObjectProperty
 *  Description   : This api calls OFSGetObjectProperty() which gets
 *                  object specific properties as requested by client.
 *
 *  Parameters    : OBJ_TAG object_tag
 *                  OFS_OBJ_PROPERTY *obj_property
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetObjectProperty(OBJ_TAG object_tag,
                               OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERROR;

    if (obj_property != NULL)
    {
        status = OFSGetObjectProperty(object_tag, obj_property);
    }

   if(status != OK)
   {
       OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "APIOfsGetObjectProperty",
                 "ERROR - status = %d ", status));
   }

   return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsSetClientProperty
 *  Description   : This api calls OFSSetClientProperty() which sets
 *                  client specific properties as requested by client.
 *
 *  Parameters    : OFS_CLIENT_PROPERTY *client_property
 *                  OFSFNCLBK OFSSendClientEvent
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetClientProperty(OFS_CLIENT_PROPERTY *client_property,
                               OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ERROR;

    if ((client_property != NULL) &&
        (OFSSendClientEvent != NULL))
    {
        status = OFSSetClientProperty(client_property, OFSSendClientEvent);
    }

    if(status != OK)
       {
       OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "APIOfsSetClientProperty",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsReadObject
 *  Description   : This api calls OFSReadObject() which posts event
 *                  to http stack or calls OfsReadUsbfsObject for USBFS
 *                  for reading data into the buffer.
 *
 *  Parameters    : OBJ_TAG object_tag
 *                  UBYTE  *buf
 *                  ULONG length
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsReadObject(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    ULONG bytes_read = 0;
    BOOLEAN sync_flag = FALSE;

    if ((buffer != NULL) && (bytes_to_read > 0))
    {
        status = OFSReadObject(object_tag, buffer, bytes_to_read, &bytes_read, sync_flag);

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsReadObject",
                 "object_tag = 0x%lX , status = %d ",object_tag,status));
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsReadObject",
                  "OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER len=%d",bytes_to_read));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsObjectReadData
 *  Description   : This API is for reading file data. Obtains a file specified by
 *                  the object_tag parameter, reads an array of bytes_to_read
 *                  (ULONG * bytes_to_read) elements and stores them in the block
 *                  of memory specified by buffer.
 *                  In case of BFS:// or OFS:// schema the total bytes read successfully
 *                  is returned as bytes_read (ULONG * bytes_read).
 *                  If the sync_flag is true the synchronous read is done else it
 *                  will be asynchronous.
 *
 *                  Note    As of current implementation based on schema sync read is
 *                  supported for BFS:// and FFS:// only; for schemas FILE://, DSMCC://,
 *                  HTTP://, HTTPS:// async read is supported.
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG object_tag: TAG of the file to be read
 *                  OUT:
 *                      UBYTE  *buffer:     buffer to be filled with data read
 *                      ULONG length:       num of bytes to be read; will be updated
 *                                          with sucessfully read nums in return.
 *
 *  Changes       :
 *  Returns       : STATUS and length
 *
 ******************************************************************************/
STATUS APIOfsObjectReadData(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read,
                        BOOLEAN sync_flag,
                        ULONG *bytes_read)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;

    if ((buffer != NULL) && (bytes_to_read > 0) && (bytes_read != NULL))
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsObjectReadData",
                 "object_tag = 0x%lX ",object_tag));

        status = OFSReadObject(object_tag, buffer, bytes_to_read, bytes_read, sync_flag);
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsObjectReadData",
                  "OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER len=%d",bytes_to_read));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsDirectoryAction
 *  Description   : This api is used to perform the following directory operations
 *                  depending on the type of 'action' given as input.
 *
 *  Parameters    : INPUT: OFS_DIRECTORY_ACTION action: can be one of the following:
 *                                CREATE_DIRECTORY
 *                                REMOVE_DIRECTORY
 *                                RENAME_DIRECTORY
 *                                CHANGE_DIRECTORY
 *
 *                : OFS_DIRECTORY_PARAMS dir_params : Parameters for the
 *                  directory given as input that aid in performing the
 *                  action
 *
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsDirectoryAction(OFS_DIRECTORY_ACTION action, OFS_DIRECTORY_PARAMS dir_params)
{

    STATUS status = NOT_OK;

    switch (action)
    {
        case CREATE_DIRECTORY:
            status = OfsCreateDirectory(dir_params.create_dir.pdir_create_path);
            break;

        case REMOVE_DIRECTORY:
            status = OfsRemoveDirectory(dir_params.remove_dir.pdir_delete_path);
            break;

        case RENAME_DIRECTORY:
            status = OfsRenameDirectory(dir_params.rename_dir.pdir_src_path,
                                dir_params.rename_dir.pdir_dest_path);
            break;

        case CHANGE_DIRECTORY_MODE:
            status = OfsChangeDirectoryMode(dir_params.chmod_dir.pdirpath,
            dir_params.chmod_dir.dir_mode_action);
            break;

        default:
            status = ERR_OFS_INVALID_PARAMETER;
            break;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsDirectoryAction",
                 "action = %d, status = %d ",action,status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Ofs_DeleteDirectory
 *  Description   : This api is used to remove directory.
 *  Parameters    : INPUT:  Absolute directory path
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS Ofs_DeleteDirectory(UBYTE *pdirpath)
{
    STATUS status = NOT_OK;

    if (pdirpath != NULL)
    {
        status = OfsRemoveDirectory(pdirpath);
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "Ofs_DeleteDirectory",
                            "status = %d ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsGetCWD
 *  Description   : This API will return the path of the current working
 *                    directory on the USB mass storage device
 *
 *  Parameters    : OUTPUT:
 *                      UBYTE *pwd   : Absolute directory path of the CWD
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetCWD(UBYTE *pPwd)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    if (NULL != pPwd)
    {
        status = OfsGetCWD(pPwd);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetCWD",
                 "status = %d ", status));

#else
    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APIOfsSetCWD
 *  Description   : This sets the directory path given in input as the current
 *                    working directory of the USB mass storage device.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath   : Absolute directory path to be set as CWD
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetCWD(UBYTE *pPath)
{
    STATUS status = NOT_OK;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    if (NULL != pPath)
    {
        status = OfsSetCWD(pPath);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsSetCWD",
                 "status = %d ", status));
#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*******************************************************************************
 *  Function Name : APIOfsGetDirAttributes
 *  Description   : This API will be used by the Engine to get the properties of
 *                    the drive or a directory like the number of files, sub-dir
 *                    etc in the given directory. In case of a drive, total capacity
 *                    of the drive storage and free space available in the drive is
 *                    given as an additional info
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath   : Absolute path of the directory. A drive
 *                                         can also be given as input
 *
 *                    OUTPUT:
 *                         OFS_DIR_ATTRIBUTES *pdir_attributes
 *                                        :An allocated pointer of type
 *                                         OFS_DIR_ATTRIBUTES, whose member variables
 *                                         will be populated upon returning from the
 *                                         API
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS APIOfsGetDirAttributes(UBYTE *pPath, OFS_DIR_ATTRIBUTES *pdir_attributes)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    if((pPath != NULL) && (pdir_attributes != NULL))
    {
        status = OfsGetDirAttributes(pPath, pdir_attributes);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetDirAttributes",
                 "status = %d ", status));
#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;

}
/*******************************************************************************
 *
 *  Function Name : APIOfsIsFileOrDirectory
 *  Description   : This function will check whether the input path is a directory
 *                    or not.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath   : Absolute directory/file path
 *                        BOOLEAN *pstatus :
 *                                        TRUE : indicates it is a DIRECTORY
  *                                        FALsE: indicates it is a FILE
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIOfsIsFileOrDirectory (UBYTE *pPath, BOOLEAN *pstatus)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    if((pPath != NULL) && (pstatus != NULL))
    {
        status = OfsIsFileOrDirectory(pPath, pstatus);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsIsFileOrDirectory",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *
 *  Function Name : APIOfsGetNrOfItemsInDirectory
 *  Description   : This function will count the number of items in a specified dir
 *                    (or root) that match a given pattern
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath             : Refers to the directory/drive path
 *                                                (absolute path)
 *                        ULONG match_flags     : ORed flags of OFS Object Format
 *                                                mentioning whether to get files or
 *                                                directory or hidden files
 *                        UBYTE *pmatch_pattern : Standard wildcard pattern for matching
 *
 *                    OUTPUT:
 *                        ULONG *pnr_of_items   : Allocated pointer of type ULONG as input.
 *                                                It is updated with the number of items
 *                                                available in the directory path that matches
 *                                                 with the requested flag and pattern
 *  Returns       : STATUS
 *
 *************************************************************************************/

STATUS APIOfsGetNrOfItemsInDirectory (UBYTE *pPath, ULONG match_flags, UBYTE *pmatch_pattern,ULONG *pnr_of_items)
{
    STATUS status = NOT_OK;


#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    if((pPath != NULL) && (pmatch_pattern != NULL) && (pnr_of_items != NULL))
    {
        status = OfsGetNrOfItemsInDirectory(pPath,match_flags,pmatch_pattern,pnr_of_items);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetNrOfItemsInDirectory",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *  Function Name : APIOfsGetFirstItem
 *  Description   : This API will get the first item of type provided by match_flags
 *                    that matches a pattern provided as input.
 *
 *                    NOTE:This API shall be called only after APIOfsGetNrOfItemsInDirectory
 *                    has been called.
 *
 *  Parameters    :
 *
 *                    OUTPUT:
 *                    OFS_ITEM_INFO *pitem_info  : Information pertaining to the first
 *                                                 item in the directory
 *  Returns       : STATUS
 *************************************************************************************/
STATUS APIOfsGetFirstItem(OFS_ITEM_INFO *pitem_info)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    if (pitem_info != NULL)
    {
        status = OfsGetItem(pitem_info , GET_FIRST);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetFirstItem",
                 "status = %d ", status));
#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *  Function Name : APIOfsGetNextItem
 *  Description   : This API will get the next item of type provided by match_flags
 *                    that matches a pattern provided as input.
 *
 *                    NOTE:This API shall be called only after APIOfsGetFirstItem
 *                    has been called.
 *
 *  Parameters    :
 *
 *                    OUTPUT:
 *                    OFS_ITEM_INFO *pitem_info  : Information pertaining to the next
 *                                                 item in the directory
 *  Returns       : STATUS
 *************************************************************************************/
STATUS APIOfsGetNextItem(OFS_ITEM_INFO *pitem_info)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    if (pitem_info != NULL)
    {
        status = OfsGetItem(pitem_info , GET_NEXT);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetNextItem",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *  Function Name : APIOfsEndItemListing
 *  Description   : This API should be called after items info has been collected
 *                    by APIOfsGetFirstItem and/or subsequent calls to
 *                    APIOfsGetNextItem.
 *
 *                    NOTE:This API shall be called only after APIOfsGetFirstItem
 *                    (and APIOfsGetNextItem) has been called.
 *
 *  Parameters    : --
 *
 *  Returns       : STATUS
 *************************************************************************************/
STATUS APIOfsEndItemListing(void)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    status = OfsEndItemListing();

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsEndItemListing",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsGetObjectAttributes
 *  Description   : This API is used to get the attributes of a file that is
 *                  stored in the file-system.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *object_name   : Absolute path of the file
 *
 *                  OUTPUT:
 *                       OFS_OBJECT_ATTRIBUTES *pobjectattr
 *                                            :pointer to object that will be
 *                                             populated with the properties of
 *                                             the file
 *
 *  Returns       : STATUS object_name
 *
 ******************************************************************************/
STATUS APIOfsGetObjectAttributes (UBYTE *object_name, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    STATUS      status = NOT_OK;
    UBYTE       scheme = NO_SCHEME;
    UBYTE       *filename = NULL;
    ULONG       len = 0;
    FFS_ERROR   ffs_err;
    ULONG       file_id;
#ifdef SAM_USED
    LONG        sam_client_id = 0U;
    USHORT      skip_client_id = 0U;
#endif /* SAM_USED */

    /* find the length of the name string */
    len = (int)strlen ((char*)object_name);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(object_name,
                                   &filename,
                                   &scheme);
        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsCreateDirectory",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
#ifdef LINUX_FS_ENABLE
                case LINUX_FS_SCHEME:
                {
                    if ((filename != NULL) && (pobjectattr != NULL))
                    {
                        status = OfsGetLinuxObjectAttributes(filename, pobjectattr);
                    }
                    else
                    {
                        status = ILLEGAL_PARAMETER;
                    }

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "APIOfsGetObjectAttributes",
                                 "status = %d ", status));
                }
                break;
#endif /* LINUX_FS_ENABLE */

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                case USBFS_SCHEME:
                {
                    if ((object_name != NULL) && (pobjectattr != NULL))
                    {
                        status = OfsGetObjectAttributes(object_name, pobjectattr);
                    }
                    else
                    {
                        status = ILLEGAL_PARAMETER;
                    }

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "APIOfsGetObjectAttributes",
                                 "status = %d ", status));
                }
                break;
#endif /* LINUX_FS_ENABLE || FAT_SUPPORT */

                case FFS_SCHEME:
                    ffs_err = COREFFS_GetFileInfo(filename, &file_id, &(pobjectattr->object_size.data[0]));
                    status = Ofs_ConvertFFStoOFSErr(ffs_err);
                break;
#ifdef BFS_USED /*CQ 987869 */
                case BFS_SCHEME:
                    status = BFS_API_GetFileSize((char *)filename, (unsigned int *)&(pobjectattr->object_size.data[0]));
                    if(OK != status)    /*CQ 1109865 */
                    {
                        status = ERR_OFS_OBJECT_NOT_FOUND;
                    }
                break;
#endif
#ifdef SAM_USED
                case HDD_SCHEME:
                    sam_client_id = OfsGetSAMClientID(filename, &skip_client_id);

                    if(sam_client_id)
                    {
                        /* Skip the 'client_id' in filename before calling OfsGetSAMObjectAttributes */
                        status = OfsGetSAMObjectAttributes((filename+skip_client_id),sam_client_id, pobjectattr);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u filename:%s",sam_client_id, filename));
                        status = ERR_OFS_SAM_INVALID_CLIENT;
                    }
                break;
#endif
                case FILE_SCHEME:
                    status = OfsConvertFileStatus(FMGetFileSize(filename, &(pobjectattr->object_size.data[0])));
                break;
                default:
                    status = ERR_OFS_INVALID_SCHEME;
                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != filename)
            {
                APIPseudoFree(filename);
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetSAMObjectAttributes
 *  Description   : This function gets the file size for the given file present
 *                  in harddisk.
 *
 *  Parameters    : INPUT:
 *                  *filename: Source Filename including the absolute file path
 *                  sam_client_id: client id of particular SAM feature
 *
 *  Parameters    :[OUT]
 *                  *pobjectattr: file size to be returned.
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
#ifdef SAM_USED
static STATUS OfsGetSAMObjectAttributes(
                        UBYTE                 *filename,
                        LONG                   sam_client_id,
                        OFS_OBJECT_ATTRIBUTES *pobjectattr )
{
    SAM_STATUS         hdd_err = SAM_ERROR;
    XLONG              high_data;
    XULONG             low_data;
    SAMXTVFSFileStatus fileStat;
    STATUS             status;

    hdd_err = SAM_Stat(sam_client_id,(XCHAR *)filename,&fileStat);
    status = Ofs_ConvertHDDtoOFSErr((LONG)hdd_err);

    if(OK == status)
    {
        XI64GetLong(&fileStat.st_size,&high_data,&low_data);
        pobjectattr->object_size.data[0] = low_data;

        high_data = high_data; /* For PC Lint Purpose */
    }

    return status;
}
#endif

/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *  Function Name : OfsGetSAMAvailableQuota
 *  Description   :  This function gets the allocated quota for the client through SAM.
 *
 *  Parameters    : INPUT:
 *                  sam_client_id: client id of particular SAM feature
 *
 *  Parameters    :  [OUT] quota_size
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS OfsGetQuotaObject(LONG sam_client_id , MW_LONG64 *quota_size)
{
    STATUS      status  = ERR_OFS_FEATURE_NOT_SUPPORTED;
#ifdef SAM_USED
    SAM_STATUS  hdd_err = SAM_ERROR;


    hdd_err = SAM_GetQuota(sam_client_id, (XI64 *)quota_size);

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "OfsGetSAMAvailableQuota",
                  "OfsGetSAMAvailableQuota quota_size1  %d",hdd_err));

    status  = Ofs_ConvertHDDtoOFSErr(hdd_err);

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "OfsGetSAMAvailableQuota",
                  "OfsGetSAMAvailableQuota Failed = %d ",status));
    }
#endif

    return status;
}

/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *  Function Name : OfsGetSAMQuotaUsedSize
 *
 *  Description   : This function gets the used size for the client ID from SAM
 *                  with respect to the allocated quota.
 *
 *  Parameters    : INPUT:
 *                  sam_client_id: client id of particular SAM feature
 *
 *  Parameters    :  [OUT] quota_size
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS OfsGetQuotaUsedSizeObject(LONG sam_client_id, MW_LONG64 *quota_size)
{
    STATUS      status  = ERR_OFS_FEATURE_NOT_SUPPORTED;
#ifdef SAM_USED
    SAM_STATUS  hdd_err = SAM_ERROR;

    hdd_err = SAM_GetUsedSize(sam_client_id, (XI64 *)quota_size);
    status  = Ofs_ConvertHDDtoOFSErr(hdd_err);

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "OfsGetSAMQuotaUsedSize",
                  "OfsGetSAMQuotaUsedSize Failed = %d ",status));
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIOfsCopyObject
 *  Description   : This API is used to a file from source directory and copy to
 *                  the destination directory.
 *
 *  Parameters    : INPUT:
 *                  *psrcpath: Source Filename including the absolute file path
 *                  *pdestpath: Absolute path of the Destination directory where
 *                              the file needs to be copied to
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsCopyObject(UBYTE *psrcpath, UBYTE *pdestpath)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    if ((psrcpath != NULL) && (pdestpath != NULL))
    {
        status = OfsCopyObject(psrcpath, pdestpath);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsCopyObject",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}


/*******************************************************************************
 *
 *  Function Name : APIOfsRenameObject
 *  Description   : This API is used to rename the file specified by "psrcpath"
 *                    to the name specified by "pdestfilename"
 *
 *  Parameters    : INPUT:
 *                      UBYTE *psrcpath   : Source filename including the absolute
 *                                            file path
 *
 *                        UBYTE *pdestfilename : Filename to which the source file's
 *                                               name is changed
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS APIOfsRenameObject(UBYTE *psrcpath, UBYTE *pdestfilename)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    if( (psrcpath != NULL) &&(pdestfilename != NULL))
    {
        status = OfsRenameObject(psrcpath, pdestfilename);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsRenameObject",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}
/*******************************************************************************
 *
 *  Function Name : APIOfsObjectSeek
 *  Description   : This API will reposition the read/write offset of the
 *                    open file associated with the file tag "objtag" to the argument
 *                    "poffset" according to the directive "whence". "poffset" can
 *                    denote either a positive or a negative value. The new offset
 *                    reached is returned in "poffset"
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag   : File referenced by the object tag
 *
 *                        OFS_SEEK_MODE whence : Origin from where the file position
 *                                               has to be set
 *                    IN/OUT:
 *                      MW_LONG64 *poffset  :Allocated pointer with the offset that
 *                                          needs to be set is given as input. Returned
 *                                          with the new offset position reached in
 *                                           the file
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectSeek (OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    STATUS status = NOT_OK;

    if(poffset != NULL)
    {
        status = OfsSeekfsObject(objtag, whence, poffset);
    }
    else
    {
        status = ERR_OFS_INVALID_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsObjectSeek",
                 "status = %d ", status));

    return status;
}


/*************************************************************************************
 *
 *  Function Name : APIOfsObjectSync
 *  Description   : This API makes sures all changes done on a file are
 *                  committed to the final file-system. Currently this is
 *                  supported for HDD scheme using SAM interfaces.
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag           : obj tag of the file
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS APIOfsObjectSync (OBJ_TAG objtag)
{
    STATUS status = NOT_OK;

    status = OfsObjectSync(objtag);

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsObjectSync",
                 "status = %d ", status));

    return status;
}


/*************************************************************************************
 *
 *  Function Name : APIOfsObjectWrite
 *  Description   : This API will read 'pnumbytes' of bytes from a USBFS file and
 *                  write it into the buffer
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag           : obj tag of the file to be read from
 *                      UBYTE *pbuffer           : pointer to buffer to write data to.
 *                      ULONG numbytes           : number of bytes to write to buffer
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/

STATUS APIOfsObjectWrite (OBJ_TAG objtag, const UBYTE *pbuffer,ULONG numbytes)
{
    STATUS status       = ERR_OFS_INVALID_PARAMETER;
    ULONG bytes_written = 0;
    BOOLEAN sync_flag   = FALSE;

    if ((pbuffer != NULL) && (numbytes > 0))
    {
        status = OFSWrite(objtag, (void*)pbuffer, numbytes, &bytes_written, sync_flag);

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsObjectWrite",
                 "status = %d ", status));
    }

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsObjectWrite",
                  "ERROR - status = %d ", status));
    }

    return status;
}

/*************************************************************************************
 *
 *  Function Name : APIOfsObjectWriteData
 *  Description   : This API will read 'pnumbytes' of bytes from a USBFS file and
 *                  write it into the buffer
 *                  In case of FFS:// BFS:// numbytes will be updated with number of
 *                  sucessful bytes written count
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag           : obj tag of the file to be read from
 *                      UBYTE *pbuffer           : pointer to buffer to write data to.
 *                  IN/OUT:
 *                      ULONG *numbytes          : number of bytes to write to buffer
 *                                                 will be updated with the sucessfull
 *                                                 count of byte written.
 *  Returns       : STATUS
 *
 *************************************************************************************/

STATUS APIOfsObjectWriteData (OBJ_TAG objtag,
                            const UBYTE *pbuffer,
                            ULONG bytes_to_write,
                            BOOLEAN sync_flag,
                            ULONG *bytes_written)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;

    if ((pbuffer != NULL) && (bytes_to_write > 0) && (bytes_written != NULL))
    {
        status = OFSWrite(objtag, (void*)pbuffer, bytes_to_write, bytes_written, sync_flag);

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsObjectWriteData",
                 "status = %d ", status));
    }

    if(status != OK)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "APIOfsObjectWriteData",
                  "ERROR - status = %d ", status));
    }

    return status;
}

/*************************************************************************************
 *
 *  Function Name : APIOfsMount
 *  Description   : This fucntion will mount the connected USB device by device
 *                    number and returns the drive associated with the device
 *
 *  Parameters    : INPUT:
 *                      LONG device_no           : Device number to be mounted
 *
 *                    OUTPUT:
 *                        UBYTE *pdrive            : Drive associated with the device.
 *                                                   Drive names can be A:,B:, C: etc.
 *                                                which is incrementally assigned based
 *                                                   on number of devices connected
 *                        UBYTE *pnrofpartitions    : number of partitions on the USB
 *                                                  device.
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/

STATUS APIOfsMount (LONG device_no, UBYTE *pdrive, UBYTE *pnrofpartitions)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    if ((pdrive != NULL) && (pnrofpartitions != NULL))
    {
        status = OfsMountDrive(device_no,(BYTE*)pdrive,pnrofpartitions);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsMount",
                 "status = %d ", status));
#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *
 *  Function Name : APIOfsUnmount
 *  Description   : This fucntion will unmount the connected USB device by device
 *                    number
 *
 *  Parameters    : INPUT:
 *                      LONG device_no           : Device number to be unmounted or
 *                                                  disconnected.  The device number has
 *                                                  to be less than maximum number of
 *                                                  devices
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS APIOfsUnMount (LONG device_no)
{
    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    status = OfsUnmount(device_no);

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsUnMount",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;
}

/*************************************************************************************
 *  Function Name : APIOfsGetUSBDriveInfo
 *  Description   : This function returns the device number and drive of all mounted USB
 *                    devices.
 *  Parameters    : INOUT: OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED]
 *                          : this struct will be filled with the mounted devices' info.
 *
 *  Returns       : STATUS
 *************************************************************************************/

STATUS APIOfsGetUSBDriveInfo(OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED])
{

    STATUS status = NOT_OK;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

    status = OfsGetUSBDriveInfo(drive_info);

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "APIOfsGetUSBDriveInfo",
                 "status = %d ", status));

#else

    status = FEATURE_NOT_SUPPORTED;

#endif

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APIOfsValidateObject
 *  Description   : This api calls OfsValidateObject() which posts event
 *                  to http stack requesting the header information for the object
 *                  provided and notifies it to the client.
 *
 *  Parameters    : const UBYTE *object_name        __IN__ HTTP URL
 *                  OFS_VALIDATION_MODEL model      __IN__  type of validation and download time or Entity Tag.
 *                  OBJ_TAG p_obj_tag               __OUT__ unique object tag for each request used to identify the response.
 *                  OFSFNCLBK OFSSendClientEvent    __IN__  Event notification or callback notification.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsValidateObject(const UBYTE *object_name,
                            OFS_VALIDATION_MODEL model,
                            OBJ_TAG *p_obj_tag,
                            OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ILLEGAL_PARAMETER;

    if(object_name != NULL && p_obj_tag != NULL)
    {
        status = OfsValidateObject(object_name,
                                   model,
                                   p_obj_tag,
                                   OFSSendClientEvent);
    }

    if(status != OK)
    {
       OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "APIOfsValidateObject",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/**************************************************************************************
 *
 *  Function Name : APIOfsCacheClear
 *  Description   : This function is used to flush the unused objects from OFS
 *                    cache for the requested object source.
 *  Parameters    : OBJECT_SOURCE object_source     __IN__    Object source type
 *                  OFSFNCLBK OFSSendClientEvent    __IN__    Client Id
 *
 *  Returns       : OK        when Ofs cache is successfully flushed out
 *                  NOT_OK    When object source supplied is not one among the following
 *                            object source,
 *                                FILE_SOURCE,
 *                                DSMCC_SOURCE,
 *                                 USBFS_SOURCE,
 *                                HTTP_SOURCE
 *
 *                    FEATURE_NOT_SUPPORTED    If feature is not supported
 *
 *    Comments      : OFSFNCLBK OFSSendClientEvent is added for future use.
 *                     If in future, any client wishes to delete only its cached objects,
 *                    can do so by passing its client id. For application, client id will
 *                    be NULL. This feature is not supported now because cached objects,
 *                    does not have a client id associated with it. Currently all objects
 *                    of the particular type will be flushed.
 *                        As of now the API supports only HTTP_SOURCE as a object source
 *                    and NULL as a OFSSendClientEvent.
 *
 **************************************************************************************/
STATUS APIOfsCacheClear(OBJECT_SOURCE object_source, OFSFNCLBK OFSSendClientEvent)
{
    OFS_PL_CACHE_CLEAR payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;
    STATUS status = NOT_OK;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsCacheClear", "object_source %u  OFSSendClientEvent 0x%x", object_source, OFSSendClientEvent));

    payload.object_source = object_source;
    payload.OFSSendClientEvent = OFSSendClientEvent;

    if( OSQEasyPostSync(&payload, sizeof(payload), OFS_EV_QUEUE, OSGetTaskID(),
        OFS_TASK, OFS_EV_CACHE_CLEAR, &return_event, &return_payload,
        sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsCacheClear", "return status %d", status));

    return status;
}


#ifdef SAM_USED
/*CQ 1127800: OFS support for SAM for thumbnail caching into the HDD*/
/****************************************************************************
 *  Function Name    : Ofs_ConvertHDDtoOFSErr
 *  Description         : It will just convert the HDD errors to OFS Error
 *  Arguments In     : hdd_err : err value from HDD call.
 ******************************************************************************/
STATUS Ofs_ConvertHDDtoOFSErr(LONG hdd_err)
{
    STATUS ofs_staus = NOT_OK;

    switch(hdd_err)
    {
        case SAM_OK:
            ofs_staus = OK;
        break;

        case SAM_EOF:
            ofs_staus = ERR_OFS_END_OF_FILE;
        break;

        case SAM_ERROR:
             ofs_staus = ERR_OFS_SAM_UNSPECIFIED;
        break;

        case SAM_NOT_INITIALISED:
        case SAM_INIT_FAILED:
            ofs_staus = ERR_OFS_SAM_INIT_FAILED;
        break;

        case SAM_QUOTA_EXCEEDED:
        case SAM_OPERATION_EXCEEDS_QUOTA:
            ofs_staus = ERR_OFS_SAM_QUOTA_EXCEEDED;
        break;

        case SAM_INVALID_PATH:
            ofs_staus = ERR_OFS_INVALID_PATH;
        break;

        case SAM_NO_FREE_SESSIONS:
            ofs_staus = ERR_OFS_MAX_SESSIONS_EXCEEDED;
        break;

        case SAM_OP_NOT_ALLOWED:
            ofs_staus = ERR_OFS_SAM_OP_NOT_ALLOWED;
        break;

        case SAM_INVALID_CLIENT:
            ofs_staus = ERR_OFS_SAM_INVALID_CLIENT;
        break;

        case SAM_INVALID_MODE:
        case SAM_INVALID_FLAGS:
            ofs_staus = ERR_OFS_OBJECT_OPEN_INVALID_MODE;
        break;

        case SAM_NOT_SUPPORTED:
            ofs_staus = ERR_OFS_FEATURE_NOT_SUPPORTED;
        break;

        case SAM_INVALID_PARAMETERS:
            ofs_staus = ERR_OFS_INVALID_PARAMETER;
        break;

        case SAM_INVALID_HANDLE:
            ofs_staus = ERR_OFS_SAM_INVALID_HANDLE;
        break;

        case SAM_BOF:
            ofs_staus = ERR_OFS_SAM_BOF;
        break;

        case SAM_NOENT:
            ofs_staus = ERR_OFS_OBJECT_NOT_FOUND;
        break;

        case SAM_NO_MEMORY:
            ofs_staus = ERR_OFS_SAM_NO_MEMORY;
        break;

        case SAM_INVALID_ACCESS:
            ofs_staus = ERR_OFS_ACCESS_FORBIDDEN;
        break;

        case SAM_ALREADY_EXIST:
            ofs_staus = ERR_OFS_SAM_ALREADY_EXIST;
        break;

        case SAM_INVALID:
            ofs_staus = ERR_OFS_SAM_INVALID;
        break;

        case SAM_MFILE:
        case SAM_ERROR_SHARE:
            ofs_staus = ERR_OFS_ERR_MAX_OPEN_FILES_REACHED;
        break;

        case SAM_NO_SPACE:
            ofs_staus = ERR_OFS_SAM_NO_SPACE;
        break;

        case SAM_INVALID_DEVICE:
            ofs_staus = ERR_OFS_SAM_INVALID_DEVICE;
        break;

        case SAM_BAD_DIR:
            ofs_staus = ERR_OFS_SAM_BAD_DIR;
        break;

        case SAM_HW_ERROR:
            ofs_staus = ERR_OFS_SAM_HW_ERROR;
        break;

        case SAM_PARTITION_ERROR:
            ofs_staus = ERR_OFS_SAM_PARTITION_ERROR;
        break;

        case SAM_DATA_LOST:
            ofs_staus = ERR_OFS_SAM_DATA_LOST;
        break;

        case SAM_DISK_FORMATTED:
            ofs_staus = ERR_OFS_SAM_DISK_FORMATTED;
        break;

        case SAM_INSUFFICIENT_POWER:
            ofs_staus = ERR_OFS_SAM_INSUFFICIENT_POWER;
        break;

        default:
        break;
    }
    return ofs_staus;
}

/******************************************************************************
 *
 *  Function Name : OfsGetSAMClientID
 *  Description   : This api will retrun sam client id from given file name
 *                  and skip count based on client id and file name should be
 *                  prefixed with client id always if schema is hdd://
 *
 *  Input Params  : filename -> it is like client_id//directory\\file_name
 *
 *  In/Out Params : skip_client_id -> Caller of this api must use this skip count
 *                                    to get the exact file name. Because SMA required
 *                                    exact file location(directory\\file_name)
 *                                    to get this exact location, caller must add the
 *                                    skip_client_id on filename.
 *
 *  Returns       : Sam client id
 *
 ******************************************************************************/
LONG OfsGetSAMClientID(UBYTE * filename, USHORT *skip_client_id)
{
    LONG    sam_client_id = 0U;

    /* this api will get file name like client_id//directory\\file_name */
    if(filename && skip_client_id)
    {
        /* assign as 2 as we need to skip \\ character */
        (*skip_client_id) = 2;
        /* client id should be numeric */
        while( (*filename >= '0' && *filename <='9'))
        {
            sam_client_id = sam_client_id * 10 + ( *filename - '0');
            ++filename;
            /* increase the count based on client id size. because client id Could be more than single digit as well */
            ++(*skip_client_id);
        }
    }

    /* ULive02247948 */
    /* caller may not give client id some times. In such a case, Default SAM client ( 7)
     * should be given for backward compatibility. */

    /* Some time file name will be like hdd://123.jpg. In such a case, we should not
     * extract 123 as client id because that is file name. To avoid that, we are comparing
     * last character as soon we quit from while loop and reset accordingly */
    if( (0U == sam_client_id) ||
        ( ( filename != NULL ) && (*filename != '/' )))
    {
        sam_client_id       = OFS_SAM_CLIENT_ID;
        (*skip_client_id)   = 0U;
    }

    return(sam_client_id);
}
#endif

/****************************************************************************
 *  Function Name    : Ofs_ConvertFFStoOFSErr
 *  Description      : It will just convert the FFS Erros to OFS Error.
 *  Arguments In     : err : err value from FFS call.
 ******************************************************************************/
STATUS Ofs_ConvertFFStoOFSErr(FFS_ERROR ffs_err)
{
    STATUS ofs_staus = NOT_OK;
    switch(ffs_err)
    {
        case FFS_ERR_OK:                    /*!< Successful */
            ofs_staus = OK;
        break;

        case FFS_ERR_END_OF_FILE:               /*!< Attempt to write beyond end of file */
            ofs_staus = ERR_OFS_END_OF_FILE;
        break;

        case FFS_ERR_FILE:                      /*!< Corrupt file */
            ofs_staus = ERR_OFS_OBJECT_OPEN_ERROR;
        break;

        case FFS_ERR_OUT_OF_SPACE:              /*!< Out of storage space - write operation failed*/
        case FFS_ERR_FLASH_FAILED:              /*!<  Flash erase or program failure */
            ofs_staus = ERR_OFS_ERR_FLASH_FAILED;
        break;

        case FFS_ERR_FILE_NOT_FOUND:            /*!< File not found in volume */
            ofs_staus = ERR_OFS_OBJECT_NOT_FOUND;
        break;

        case FFS_ERR_PARAMETER:                 /*!< Invalid parameter passed to function */
            ofs_staus = ERR_OFS_INVALID_PARAMETER;
        break;

        case FFS_ERR_FILE_EXISTS:               /*!<  File already exists - on file creation */
            ofs_staus = ERR_OFS_OBJECT_IN_USE;
        break;

        case FFS_ERR_NOT_REQUIRED:              /*!< Requested consolidation process is not required*/
            ofs_staus = ERR_OFS_ACTION_NOT_REQ;
        break;

        case FFS_ERR_OPEN_MODE:                 /*!< wrong open mode */
            ofs_staus = ERR_OFS_OBJECT_OPEN_INVALID_MODE;
        break;

        case FFS_ERR_NOT_SUPPORTED:             /*!< FFS is not supported */
            ofs_staus = ERR_OFS_SCHEME_NOT_AVAILABLE;
        break;

        case FFS_ERR_MAX_OPEN_FILES_REACHED:    /*!< Many files are opened */
            ofs_staus = ERR_OFS_ERR_MAX_OPEN_FILES_REACHED;
        break;

        case FFS_ERR_FILE_ALLREADY_OPENED:      /*!< File is allready opened */
            ofs_staus = ERR_OFS_OBJECT_IN_USE;
        break;

        default:
        break;

    }

    return ofs_staus;
}

#ifdef BFS_USED
/*******************************************************************************
 *
 *    Function Name : Ofs_GetLastBFSErrStatus
 *    Description   : Convert the BFS err to OFS err
 *    Parameters    :
 *    Changes       :
 *    Returns       :
 *
 ******************************************************************************/
/*CQ 987869 */
STATUS Ofs_GetLastBFSErrStatus(UBYTE* file_name)
{
    STATUS              ofs_staus           = NOT_OK;
    BFS_STATUS          bfs_status          = BFS_NOT_INITIALISED;
    BFS_PARTITION_TYPE  bfs_partition_type  = BFS_PARTITION_INVALID;

    bfs_partition_type = BFS_Identify_Partition((const char *)file_name);

    BFS_API_GetLastError(bfs_partition_type, &bfs_status);

    switch(bfs_status)
    {
        case BFS_FILE_OP_SUCCESS:                    /*!< Successful */
            ofs_staus = OK;
        break;

        case BFS_NO_MEMORY_AVAILABLE:
            ofs_staus = ERR_OFS_ERR_FLASH_FAILED;
        break;

        case BFS_ILLEGAL_PARAMETERS:
            ofs_staus = ERR_OFS_INVALID_PARAMETER;
        break;

        case BFS_ILLEGAL_FILE_OP_MODE:
            ofs_staus = ERR_OFS_OBJECT_OPEN_INVALID_MODE;
        break;

        case BFS_FEATURE_NOT_SUPPORTED:
            ofs_staus = ERR_OFS_FEATURE_NOT_SUPPORTED;
        break;

        case BFS_MAX_FILES_SUPPORTED_ALREADY:
            ofs_staus = ERR_OFS_ERR_MAX_OPEN_FILES_REACHED;
        break;

        case BFS_MULTIPLE_OPENS_NOT_SUPPORTED:
            ofs_staus = ERR_OFS_OBJECT_IN_USE;
        break;

        case BFS_EOF_REACHED:
            ofs_staus = ERR_OFS_END_OF_FILE;
        break;

        default:
        break;

    }

    return ofs_staus;

}

#endif /*#ifdef BFS_USED*/


#ifndef ENABLE_IP_MPF_SUPPORT
/*******************************************************************************
 *
 *  Function Name : APIOfsGetApplicationReturnPathStatus
 *  Description   : API function to return current return path status, either
 *                  APP_RETURN_PATH_ACTIVE or APP_RETURN_PATH_INACTIVE depending
 *                  on whether IP interface is either up or down for Application
                    client.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetApplicationReturnPathStatus(APP_RETURN_PATH_STATUS *return_path_status)
{
    STATUS status;

#ifdef HTTPC_USED
    OPER_STATUS ip_if_status;

    if ((status = OFSGetReturnPathStatus(OfsApplCallbackFn /* application client */,
        &ip_if_status)) == OK)
    {
        *return_path_status = (
            ip_if_status == IP_IF_UP ? APP_RETURN_PATH_ACTIVE : APP_RETURN_PATH_INACTIVE
        );
    }
#else    /* not HTTPC_USED */
    status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif   /* HTTPC_USED */

    return status;
}

/* ULive01480904 */
/****************************************************************************
 *
 *  Function Name : APIDeviceManageOpenRG
 *  Description   : API interface to activate or deactivate openRG
 *
 *  Parameters   : timeout - Timeout in secs set by the client, within which it expects the result
 *  Changes       :
 *  Returns       : STATUS OK if successful
 *
 ******************************************************************************/
STATUS APIDeviceManageOpenRG (BOOLEAN enable_open_rg)
{
    STATUS status = ERR_OFS_FEATURE_NOT_SUPPORTED;

#ifdef OPEN_RG_SUPPORTED

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "APIDeviceManageOpenRG",
            "Entry - activate=%d",enable_open_rg));

    if(FALSE == enable_open_rg)
    {
        /*Handle deactivation of openRG*/
        status = OfsDeactivateOpenRG();
    }
    else
    {
        /*In the future, handle openRG activation part, when
                the requirement is clear for openRG ACTIVATE, for now API will return feature not supported*/
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "APIDeviceManageOpenRG",
            "Exit status = %d",status));

#endif

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsGetCommLinkState
 *  Description   : API to allow to query for a communication link state
 *                  Specifes, if connected or not connected
 *
 *  Parameters    : COMM_LINK_IF_TYPE comm_link_type
 *                  UBYTE if_device_no
 *                  COMM_LINK_STATE * comm_link_state
 *
 *  Returns       : NOT_OK - Cant give the state
 *                  OK - State of communication link returned
 *
 ******************************************************************************/
STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             UBYTE if_device_no,
                             COMM_LINK_STATE * comm_link_state)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if_device_no = if_device_no; /*To remove PCLint warning 715*/

    if(NULL != comm_link_state)
    {
        switch(comm_link_type)
        {
            case COMM_LINK_IF_ETHERNET:
            {
#ifdef TRECK_USED
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
		/* either wifi or ethernet presence, is enough for application to assume of the presence of network*/
		if(!(GetEthernetInterfaceStatus(IP_IF_ETHERNET) || GetEthernetInterfaceStatus(IP_IF_WIFI) ))
#else
                if(0 == GetEthernetInterfaceStatus())
#endif
                {
                    *comm_link_state = COMM_LINK_NOT_CONNECTED;
                    ret_status = OK;
                }
                else
                {
                    *comm_link_state = COMM_LINK_CONNECTED;
                    ret_status = OK;
                }
#else
                ret_status = ILLEGAL_FEATURE;
#endif
            }
            break;

            case COMM_LINK_IF_RS232:
            case COMM_LINK_IF_CABLE:
            {
                ret_status = STATUS_NOT_HANDLED;
            }
            break;

            case COMM_LINK_IF_EXT_PSTN:
            case COMM_LINK_IF_INT_PSTN:
            {
#ifdef CDI
                LINE_STATUSES line_status;

                *comm_link_state = COMM_LINK_CONNECTED;

                (void)HDIGetLineStatus(&line_status);

                if ( line_status == LINE_NOT_CONNECTED_TO_MODEM )
                {
                    *comm_link_state = COMM_LINK_NOT_CONNECTED;
                }
                ret_status = OK;
#endif /* CDI */
            }
            break;

            default:
                ret_status = NOT_OK;
                break;
        }
    }

    return ret_status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsConfigReturnPath
 *  Description   : API interface to set the return path configuration
 *
 *  Parameters    : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsConfigReturnPath(IP_NETWK_IFACE *netwk_if_config)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_CONFIG_RETURN_PATH payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    payload.if_config = netwk_if_config;
    payload.OFSSendClientEvent = NULL; /* NOT USED */

    if (OSQEasyPostSync(&payload, sizeof(payload), OFS_EV_QUEUE,
                        OSGetTaskID(),
                        OFS_TASK,
                        OFS_API_EV_CONFIG_RETURN_PATH,
                        &return_event,
                        &return_payload,
                        sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "APIOfsConfigReturnPath",
                 "ERROR - status = %d ", status));
    }

    return status;
}


/* added to enable CQ9452 - Simple dial up API's */
/****************************************************************************
 *
 *  Function Name : APIOfsSetRemoteLoginDetails
 *  Description   :     API interface to set the return path user name and password if supported
 *              See document STA-8028
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteLoginDetails(UBYTE* user_name, UBYTE* password)
{
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#ifdef HTTPC_USED
    OFS_PL_SET_REMOTE_LOGIN_DETAILS payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    status = ERROR;

    /* check inputs */
    if ((user_name != NULL) && (strlen((char*)user_name) <= (PAP_USER_NAME_MAXSIZE -1)))
    {
        /* password can be NULL (for NDS CHAP mode), but if it's not NULL then check length */
        if ((password != NULL) && (strlen((char*)password) > (PAP_USER_PASSWORD_MAXSIZE -1)))
        {
            return (status);
        }

        /* pointer assignment! Data will be properly copied later in HTTPConfigReturnPath() */
        payload.user_name = user_name;
        payload.password = password;

        if ( OSQEasyPostSync(&payload, sizeof(payload), OFS_EV_QUEUE,
                OSGetTaskID(), OFS_TASK, OFS_API_EV_SET_REMOTE_LOGIN_DETAILS,
                &return_event, &return_payload, sizeof(return_payload)) == OK )
        {
            status = return_payload.status;
        }
    }
#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsSetRemoteLoginDetails",
                 "ERROR - status = %d ", status));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsSetRemoteDialNumber
 *  Description   :     API interface to set the return dial phone number if supported
 *              See document STA-8028
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteDialNumber(UBYTE* phone_number)
{
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#ifdef HTTPC_USED
    OFS_PL_SET_REMOTE_PHONE_NUMBER payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    status = ERROR;

    /* check inputs */
    if ((phone_number != NULL) &&
    (strlen((char*)phone_number) <= (PSTN_MODEM_DIAL_STRING_MAXSIZE -1)))
    {
        /* pointer assignment! Data will be properly copied later in HTTPConfigReturnPath() */
        payload.phone_number = phone_number;

        if ( OSQEasyPostSync(&payload, sizeof(payload), OFS_EV_QUEUE,
                OSGetTaskID(), OFS_TASK, OFS_API_EV_SET_REMOTE_PHONE_NUMBER,
                &return_event, &return_payload, sizeof(return_payload)) == OK )
        {
            status = return_payload.status;
        }
    }
#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsSetRemoteDialNumber",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsEstablishConnection
 *  Description   : API interface to make an alternative network connection
 *
 *  Parameters    : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsEstablishConnection (void)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;

    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    if (OSQEasyPostSync(NULL, 0, OFS_EV_QUEUE,
        OSGetTaskID(), OFS_TASK, OFS_API_EV_MAKE_CONNECTION, &return_event, &return_payload,
        sizeof(return_payload)) == OK)
    {
        status = return_payload.status;
    }
#else  /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsEstablishConnection",
                 "ERROR - status = %d ", status));
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : APIOfsCloseConnection
 *  Description   : API interface to close an alternative network connection
 *
 *  Parameters    : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsCloseConnection(void)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;
    OFSFNCLBK client_id = OfsApplCallbackFn;

    if (OSQEasyPostSync(&client_id, sizeof(client_id), OFS_EV_QUEUE,
        OSGetTaskID(), OFS_TASK, OFS_API_EV_CLOSE_CONNECTION, &return_event, &return_payload,
        sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }
#else  /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif /*HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsCloseConnection",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsConfigReturnPathEx
 *  Description   : API interface to set the return path configuration
 *
 *  Parameters    : IP_NETWK_IFACE *netwk_if_config,
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsConfigReturnPathEx (IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent)
{

#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;

    status = OFSConfigReturnPath(netwk_if_config, OFSSendClientEvent);
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "APIOfsConfigReturnPathEx",
                 "ERROR - status = %d ", status));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : APIOfsSetConnectionType
 *  Description   :
 *
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIOfsSetConnectionType (IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent)
{

#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;
    status = OFSSetConnectionType(if_type, OFSSendClientEvent);
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsSetConnectionType",
                 "ERROR - status = %d ", status));
    }

    return status;

}

/****************************************************************************
 *
 *  Function Name : APIOfsEstablishConnection
 *  Description   : API interface to make an alternative network connection
 *
 *  Parameters    : nil
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsEstablishConnectionEx (IP_IF_TYPE  if_type)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_ESTABLISH_CONNECTION_EX  conn;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    conn.if_type            = if_type;

    if (OSQEasyPostSync(&conn,
                        sizeof(conn),
                        OFS_EV_QUEUE,
                        OSGetTaskID(),
                        OFS_TASK,
                        OFS_API_EV_MAKE_CONNECTION_EX,
                        &return_event,
                        &return_payload,
                        sizeof(return_payload)) == OK)
    {
        status = return_payload.status;
    }
#else  /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif /* HTTPC_USED */

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsRegisterNetworkStatus
 *  Description      : This API allows a client to register with the OFS for
 *                         network connectivity status change.
 *
 *  Parameters      : IP_IF_TYPE ifType
 *                         OFSFNCLBK OFSSendClientEvent
 *  Changes          :
 *  Returns           : STATUS           OK if successful
 *
 ******************************************************************************/
/* Refer CR 898856 */
STATUS APIOfsRegisterNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status;

#ifdef HTTPC_USED
    status = ERR_OFS_UNSPECIFIED;
    status = OfsRegisterNetworkCallback(ifType, OFSSendClientEvent);
#else
    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
#endif
    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "APIOfsRegisterNetworkStatus",
                "status = %d ", status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsMakeConnectionEx
 *  Description   : This API provides the same fucntionality of
 *                  APIOfsEstablishConnectionEx() except that the events are
 *                  notified to the callback function specified by OFSSendClientEvent
 *                  instead of the application event queue.
 *
 *  Parameters    : IP_IF_TYPE ifType
 *                  OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsMakeConnectionEx (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_ESTABLISH_CONNECTION_EX  conn;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    if (NULL == OFSSendClientEvent)
    {
        conn.if_type = ifType;
        if (OSQEasyPostSync(&conn,
                            sizeof(conn),
                            OFS_EV_QUEUE,
                            OSGetTaskID(),
                            OFS_TASK,
                            OFS_API_EV_MAKE_CONNECTION_EX,
                            &return_event,
                            &return_payload,
                            sizeof(return_payload)) == OK)
        {
            status = return_payload.status;
        }
    }
    else
    {
        status = OFSMakeConnectionEx(ifType, OFSSendClientEvent);
    }
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "APIOfsMakeConnectionEx",
                "ERROR - status = %d ", status));
    }

    return status;

}

/****************************************************************************
 *
 *  Function Name : APIOfsGetInterfaceAvailability
 *  Description   : API interface to close an alternative network connection
 *
 *  Parameters    : OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetInterfaceAvailability(
                IP_IF_TYPE  if_type,
                BOOLEAN     *available,
                ULONG       *accessible)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

#ifdef HTTPC_USED
    status = OFSGetInterfaceAvailability(
                    if_type,
                    OfsApplCallbackFn,
                    available,
                    accessible);
#else  /* not HTTPC_USED */

    status = ERR_OFS_SCHEME_NOT_AVAILABLE;

#endif /* HTTPC_USED */

    return status;
}

/****************************************************************************
 *
 *  Function Name : APIOfsCloseConnectionEx
 *  Description   : API interface to close an alternative network connection
 *
 *  Parameters    : OFSFNCLBK OFSSendClientEvent
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIOfsCloseConnectionEx (OFSFNCLBK OFSSendClientEvent)
{
#ifdef HTTPC_USED
    STATUS status = ERR_OFS_UNSPECIFIED;

    status = OFSCloseConnection(OFSSendClientEvent);
#else   /* not HTTPC_USED */
    STATUS status = ERR_OFS_SCHEME_NOT_AVAILABLE;
#endif  /* HTTPC_USED */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "APIOfsCloseConnectionEx",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/*************************************************************************************
 *
 *  Function Name : APIOfsSelectNwDevAndPort
 *  Description   : This API provides Application the facility of choosing the network
 *                  device and the port to be used for this device.
 *
 *  Parameters    : INPUT:
 *                      NW_DEV_TYPE dev_type : Device type to be used for return path.
 *                      USHORT port_index    : Port number of the above interface type to
 *                                             be used for return path.
 *
 *  Returns       : OK                  - On success
 *                  ILLEGAL_PARAMETER   - On receive of out of bound parameters
 *                  NOT_OK              - On Failure
 *                  ILLEGAL_FEATURE     - If not supported by box/project
 *
 *************************************************************************************/
STATUS APIOfsSelectNwDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
    STATUS status = ILLEGAL_FEATURE;

    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIOfsSelectNwDevAndPort", "dev_type %d  port_index %d", dev_type, port_index));

/*
 * As part of US6606 the functionality of this Api is not required.
 * So just returning ILLEGAL_FEATURE if ENABLE_DYNAMIC_RETURNPATH is enabled.
 */
#ifndef ENABLE_DYNAMIC_RETURNPATH
#ifdef SELECT_NETWORK_DEVICE
    do
    {
        if((dev_type < ETHERNET_DEV) || (dev_type > USB_DEV))
        {
            status = ILLEGAL_PARAMETER;
            break;
        }

        status = SetNetworkDevAndPort(dev_type, port_index);
    }while(FALSE);
#endif
#endif
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
        status = WiFiSetNetworkDevAndPort(dev_type,port_index);
        status = OSQEasyPost(&dev_type,
                            sizeof(NW_DEV_TYPE),
                            HMC_NWMGR_EV_QUEUE,
                            OSGetTaskID(),
                            HMC_NWMGR_TASK,
                            HMC_NWMGR_MSG_SET_PREF_INTERFACE);

        return status;
#endif

#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
          status = OSQEasyPost(&dev_type,
                              sizeof(NW_DEV_TYPE),
                              IP_EV_QUEUE,
                              OSGetTaskID(),
                              IP_TASK,
                             IP_EV_CHANGE_IFACE_PRIORITY);
          if(OK != status)
          {
               WIFI_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetInterfacePriority", "OSQEasyPost Failed status : %d",status));
          }
#endif
    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIOfsSelectNwDevAndPort", "return status %d", status));

    return status;
}

#if  defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
#ifdef IFACE_CONFIGURATION_DETAILS
/* ULive01481062 */
/*************************************************************************************
 *
 *  Function Name : SetNetworkDevAndPort
 *  Description   : This function will set network device and the port to be
 *                  used for this device.
 *
 *  Parameters    : INPUT:
 *                      NW_DEV_TYPE dev_type : Device type to be used for return path.
 *                      USHORT port_index    : Port number of the above interface type to
 *                                             be used for return path.
 *
 *  Returns       :  OK                  - On success
 *                      NOT_OK           - On Failure
 *
 *************************************************************************************/
STATUS SetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    STATUS status = NOT_OK;
    OSW_STATUS osw_stat = OSW_NOT_OK;

    do
    {

#ifdef ENABLE_WIFI_SUPPORT
        if(WIFI_DEV == dev_type)
        {
#ifndef ENABLE_DYNAMIC_RETURNPATH
            /* Set the wifi device selection status TRUE */
            status = WifiSetDeviceSelection(TRUE);
            if(OK != status)
            {
                OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                          "WifiSetDeviceSelection is failed = %d",status));
                break;
            }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

            /* Get device name */
            status = WifiGetActiveWiFiDeviceName(iface_name);
            if(OK == status)
            {
                port_index = WIFI_INDEX; /* When configuring wifi interface, port_index passed is 0. But wifi interface in defines.mk is identified by index 2, hence setting
                                                                            port_index to WIFI_INDEX(2) here which will be used by  SetCurrentIfaceIndex */
            }
            else if(ERR_WIFI_DEVICE_NOT_AVAILABLE == status)
            {
                OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                          "Wifi device is not available"));
                /* If the device is not available, we cannot consider device name as valid.
                 * Once device is available, device name will be configured
                 */
                status = OK;
                break;
            }
            else if(OK != status)
            {
                OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                          "WifiGetActiveWiFiDeviceName is failed = %d",status));
                break;
            }
        }
        else
        {
#ifndef ENABLE_DYNAMIC_RETURNPATH
            /* Set the wifi device selection status FALSE */
            status = WifiSetDeviceSelection(FALSE);
            if(OK != status)
            {
                OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                          "WifiSetDeviceSelection is failed = %d",status));
                break;
            }
#endif /* ENABLE_DYNAMIC_RETURNPATH */
            GetIfaceName(port_index, &iface_name);
        }
#else
        GetIfaceName(port_index, &iface_name);
#endif /* ENABLE_WIFI_SUPPORT */


        if((MAX_IFACE_NAME_LENGTH-1) < strlen((const BYTE *)iface_name))
        {
            OFS_MSG((CORE_SEVERITY_ENTRY,
                            INS_FILE_LINE,
                            "SetNetworkDevAndPort",
                            "Interface name length exceeded MAX_IFACE_NAME_LENGTH(6)"));
            break;
        }

        /* String termination if it did not happen at SHIM level */
        iface_name[MAX_IFACE_NAME_LENGTH-1] = '\0';

        SetCurrentIfaceIndex(port_index);

        status = SetDefaultIfaceName(iface_name);

        if(OK == status)
        {
            SetDiagInterfaceConfig(iface_name);
        }
    }while(FALSE);
 /*ULive01745543*/
#ifdef IP_CMDC_SI_CLIENT
    PostDefaultInterfaceEventToCal();
#endif
    OFS_MSG((CORE_SEVERITY_EXIT,
                    INS_FILE_LINE,
                    "SetNetworkDevAndPort",
                    "interface_name = %s  -- status = %d",
                    iface_name, status));

    return status;
}
#else
/*************************************************************************************
 *
 *  Function Name : SetNetworkDevAndPort
 *  Description   : This function will set network device and the port to be
 *                  used for this device.
 *
 *  Parameters    : INPUT:
 *                      NW_DEV_TYPE dev_type : Device type to be used for return path.
 *                      USHORT port_index    : Port number of the above interface type to
 *                                             be used for return path.
 *
 *  Returns       :  OK                  - On success
 *                      NOT_OK           - On Failure
 *
 *************************************************************************************/
STATUS SetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
    STATUS status = NOT_OK;
    OSW_STATUS osw_stat = OSW_NOT_OK;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};

    OFS_MSG((CORE_SEVERITY_ENTRY,
                    INS_FILE_LINE,
                    "SetNetworkDevAndPort",
                    "dev_type %d  port_index %d",
                    dev_type, port_index));
    do
    {
/* CQ899404: If port_index is CABLE_MODEM_INDEX and CABLE_MODEM_IFACE_NAME is defined then copy the interface
     name from CABLE_MODEM_IFACE_NAME, else get the interface name from SHIM
*/
#if defined(CABLE_MODEM_IFACE_NAME)
        if( CABLE_MODEM_INDEX == port_index )
        {
            strncpy((char*)iface_name, (const char*)CABLE_MODEM_IFACE_NAME, MAX_IFACE_NAME_LENGTH);
            osw_stat = OSW_OK;
        }
        else
#endif
        {
#ifdef ENABLE_WIFI_SUPPORT
            if(WIFI_DEV == dev_type)
            {
#ifndef ENABLE_DYNAMIC_RETURNPATH
                /* Set the wifi device selection status TRUE */
                status = WifiSetDeviceSelection(TRUE);
                if(OK != status)
                {
                    OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                              "WifiSetDeviceSelection is failed = %d",status));
                    break;
                }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

                /* Get device name */
                status = WifiGetActiveWiFiDeviceName(iface_name);
                if(ERR_WIFI_DEVICE_NOT_AVAILABLE == status)
                {
                    OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                              "Wifi device is not available"));
                    /* If the device is not available, we cannot consider device name as valid.
                     * Once device is available, device name will be configured
                     */
                    status = OK;
                    break;
                }
                else if(OK != status)
                {
                    OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                              "WifiGetActiveWiFiDeviceName is failed = %d",status));
                    break;
                }
            }
            else
            {
#ifndef ENABLE_DYNAMIC_RETURNPATH
                /* Set the wifi device selection status FALSE */
                status = WifiSetDeviceSelection(FALSE);
                if(OK != status)
                {
                    OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                              "WifiSetDeviceSelection is failed = %d",status));
                    break;
                }
#endif /* ENABLE_DYNAMIC_RETURNPATH */
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                if (dev_type ==  BRIDGE_DEV)
                {
                    HMC_NWMGR_GetNwInterface(BRIDGE_DEV,iface_name);
                    status = OK;
                }
                else
#endif

                {
                    osw_stat = (OSW_STATUS)OSWGetNetworkIfaceName((OSW_NETWORK_DEV_TYPE)dev_type, port_index, (char *)iface_name);
                    if(OSW_OK != osw_stat)
                    {
                        OFS_MSG((CORE_SEVERITY_ENTRY,
                                        INS_FILE_LINE,
                                        "SetNetworkDevAndPort",
                                        "osw_stat =  %d",
                                        osw_stat));
                        break;
                    }
                }
            }
#else
#ifdef ENABLE_BRIDGE_SUPPORT
            if (dev_type ==  BRIDGE_DEV)
            {
                status = BridgeHandlerGetInterfaceName(dev_type, port_index, iface_name);
                if(OK != status)
                {
                    OFS_MSG((CORE_SEVERITY_ENTRY,
                                    INS_FILE_LINE,
                                    "SetNetworkDevAndPort",
                                     "BridgeHandlerGetInterfaceName status =  %d",
                                     status));
                    break;
                }
            }
            else
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
            /*
             * Assuming that ENABLE_BRIDGE_SUPPORT & FEATURE_HMC_NWMGR_SUPPORTED
             * are not enabled together with current design
             */
            iface_name = NETWORK_BRIDGE_NAME;
#endif

#ifdef ENABLE_MOCA_SUPPORT
            if (dev_type ==  MOCA_DEV)
            {
                status = MocaHandlerGetInterfaceName(dev_type, iface_name);
                if(OK != status)
                {
                    OFS_MSG((CORE_SEVERITY_ENTRY,
                                    INS_FILE_LINE,
                                    "SetNetworkDevAndPort",
                                    "MocaHandlerGetInterfaceName status =  %d",
                                    status));
                    break;
                }
            }
            else
#endif
            {
                osw_stat = (OSW_STATUS)OSWGetNetworkIfaceName((OSW_NETWORK_DEV_TYPE)dev_type, port_index, (char *)iface_name);
                if(OSW_OK != osw_stat)
                {
                    OFS_MSG((CORE_SEVERITY_ENTRY,
                                    INS_FILE_LINE,
                                    "SetNetworkDevAndPort",
                                    "OSWGetNetworkIfaceName osw_stat =  %d",
                                    osw_stat));
                    break;
                }
            }
#endif /* ENABLE_WIFI_SUPPORT */
        }

        if((MAX_IFACE_NAME_LENGTH-1) < strlen((const BYTE *)iface_name))
        {
            OFS_MSG((CORE_SEVERITY_ENTRY,
                            INS_FILE_LINE,
                            "SetNetworkDevAndPort",
                            "Interface name length exceeded MAX_IFACE_NAME_LENGTH(6)"));
            break;

        }

        /* String termination if it did not happen at SHIM level */
        iface_name[MAX_IFACE_NAME_LENGTH-1] = '\0';

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        status = SetIfaceNameByDevType(iface_name,dev_type);
#else
        status = SetDefaultIfaceName(iface_name);
#endif

        if(OK == status)
        {
            SetDiagInterfaceConfig(iface_name);
        }

    }while(FALSE);

    OFS_MSG((CORE_SEVERITY_EXIT,
                    INS_FILE_LINE,
                    "SetNetworkDevAndPort",
                    "interface_name = %s  -- status = %d",
                    iface_name, status));
/*ULive01745543*/
#ifdef IP_CMDC_SI_CLIENT
    PostDefaultInterfaceEventToCal();
#endif
    return status;
}
#ifdef FEATURE_HMC_NWMGR_SUPPORTED
/*************************************************************************************
 *
 *  Function Name : SetNetworkDevAndPort
 *  Description   : This function will set network device and the port to be
 *                  used for this device.
 *
 *  Parameters    : INPUT:
 *                      NW_DEV_TYPE dev_type : Device type to be used for return path.
 *                      USHORT port_index    : Port number of the above interface type to
 *                                             be used for return path.
 *
 *  Returns       :  OK                  - On success
 *                      NOT_OK           - On Failure
 *
 *************************************************************************************/
 STATUS WiFiSetNetworkDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index)
{
        STATUS status = NOT_OK;
        OSW_STATUS osw_stat = OSW_NOT_OK;
        UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};

        OFS_MSG((CORE_SEVERITY_ENTRY,
                        INS_FILE_LINE,
                        "SetNetworkDevAndPort",
                        "dev_type %d  port_index %d",
                        dev_type, port_index));
        do
        {
            {
#ifdef ENABLE_WIFI_SUPPORT
                if(WIFI_DEV == dev_type)
                {
#ifndef ENABLE_DYNAMIC_RETURNPATH
                    /* Set the wifi device selection status TRUE */
                    status = WifiSetDeviceSelection(TRUE);
                    if(OK != status)
                    {
                        OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                                  "WifiSetDeviceSelection is failed = %d",status));
                        break;
                    }
#endif /* ENABLE_DYNAMIC_RETURNPATH */

                    /* Get device name */
                    status = WifiGetActiveWiFiDeviceName(iface_name);
                    if(ERR_WIFI_DEVICE_NOT_AVAILABLE == status)
                    {
                        OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                                  "Wifi device is not available"));
                        /* If the device is not available, we cannot consider device name as valid.
                         * Once device is available, device name will be configured
                         */
                        status = OK;
                        break;
                    }
                    else if(OK != status)
                    {
                        OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                                  "WifiGetActiveWiFiDeviceName is failed = %d",status));
                        break;
                    }
                }
                else
                {
#ifndef ENABLE_DYNAMIC_RETURNPATH
                    /* Set the wifi device selection status FALSE */
                    status = WifiSetDeviceSelection(FALSE);
                    if(OK != status)
                    {
                        OFS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetNetworkDevAndPort",
                                  "WifiSetDeviceSelection is failed = %d",status));
                        break;
                    }
#endif /* ENABLE_DYNAMIC_RETURNPATH */
                    osw_stat = (OSW_STATUS)OSWGetNetworkIfaceName((OSW_NETWORK_DEV_TYPE)dev_type, port_index, (char *)iface_name);
                    if(OSW_OK != osw_stat)
                    {
                        OFS_MSG((CORE_SEVERITY_ENTRY,
                                        INS_FILE_LINE,
                                        "SetNetworkDevAndPort",
                                        "osw_stat =  %d",
                                        osw_stat));
                        break;
                    }
                }
#else
                {
                    osw_stat = (OSW_STATUS)OSWGetNetworkIfaceName((OSW_NETWORK_DEV_TYPE)dev_type, port_index, (char *)iface_name);
                    if(OSW_OK != osw_stat)
                    {
                        OFS_MSG((CORE_SEVERITY_ENTRY,
                                        INS_FILE_LINE,
                                        "SetNetworkDevAndPort",
                                        "OSWGetNetworkIfaceName osw_stat =  %d",
                                        osw_stat));
                        break;
                    }
                }
#endif /* ENABLE_WIFI_SUPPORT */
            }

            if((MAX_IFACE_NAME_LENGTH-1) < strlen((const BYTE *)iface_name))
            {
                OFS_MSG((CORE_SEVERITY_ENTRY,
                                INS_FILE_LINE,
                                "SetNetworkDevAndPort",
                                "Interface name length exceeded MAX_IFACE_NAME_LENGTH(6)"));
                break;

            }

            /* String termination if it did not happen at SHIM level */
            iface_name[MAX_IFACE_NAME_LENGTH-1] = '\0';

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
            status = SetIfaceNameByDevType(iface_name,dev_type);
#endif

            if(OK == status)
            {
                SetDiagInterfaceConfig(iface_name);
            }

        }while(FALSE);

        OFS_MSG((CORE_SEVERITY_EXIT,
                        INS_FILE_LINE,
                        "SetNetworkDevAndPort",
                        "interface_name = %s  -- status = %d",
                        iface_name, status));
    /*ULive01745543*/
#ifdef IP_CMDC_SI_CLIENT
        PostDefaultInterfaceEventToCal();
#endif
        return status;
}
#endif/*end of FEATURE_HMC_NWMGR_SUPPORTED*/
#endif
#endif

/******************************************************************************
 *
 *  Function Name : CORE_GetEthernetInterfaceStatus
 *  Description   : To pass the ethernet status to other components like CASM, etc.,
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : ETH_STATUS
 *
 ******************************************************************************/
ETH_STATUS CORE_GetEthernetInterfaceStatus(void)
{
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    return ETH_NOT_CONNECTED ; /* function called only for EXTENDED_RETURN_PATH which is not used now
                                    so returning ETH_NOT_CONNECTED*/
#else
#ifdef TRECK_USED
    return ((ETH_STATUS)GetEthernetInterfaceStatus());
#else
    return NOT_OK;
#endif /* TRECK_USED */
#endif /*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/
}

/******************************************************************************
 *
 *  Function Name : CORE_EthernetConnect
 *  Description   : To connect through Ethernet using OFS layer
 *
 *  Input Params  : char *username
 *                  char *password
 *                  UBYTE *phone_no
 *
 *  Output Params : STATUS *modem_link_status
 *  Changes       :
 *  Returns       : USHORT return_code
 *
 ******************************************************************************/
USHORT CORE_EthernetConnect(BYTE *username, BYTE *password, UBYTE *phone_no,  USHORT *modem_link_status)
{
#ifndef CDI
#ifdef TRECK_USED
    IP_NETWK_IFACE cb_int_pstn_iface;
    INT_PSTN_IF_CFG  cb_i_pstn_cfg;
    PPP_IF_CFG cb_ppp_cfg;
    STATUS return_code = OK;
    UBYTE err;

    /* Initialize the modem link params */
    *modem_link_status = NOT_OK;

    /* Copy all the necessary parameters */
    cb_int_pstn_iface.ifType = IP_IF_INT_PSTN;
    strcpy((char *)cb_ppp_cfg.user_name, (char *)username);
    strcpy((char *)cb_ppp_cfg.user_password, (char *)password);
    cb_i_pstn_cfg.ppp = cb_ppp_cfg;
    strcpy((char *)cb_i_pstn_cfg.remote_dial_num, (char *)phone_no);
    cb_i_pstn_cfg.retries = INT_PSTN_RETRIES;
    cb_i_pstn_cfg.retry_delay = INT_PSTN_RETRY_DELAY;
    cb_int_pstn_iface.un_cfg.i_pstn = cb_i_pstn_cfg;

    if(OK == OFSConfigReturnPath(&cb_int_pstn_iface, OfsIntPstnCB))
    {

        /* Wait for EV_OFS_RTNPATH_CONFIG_STATUS event in the CB function */
        OSSemPend(cb_sync_sem, 0, &err);

        if(cb_rtnpath_cfg_status == RTNPATH_CONFIGURED)
        {
            if(OK == OFSMakeConnectionEx(IP_IF_ETHERNET, OfsIntPstnCB))
            {
                OSSemPend(cb_sync_sem, 0, &err);
                if(cb_comm_link_status == MODEM_IS_CONNECTED)
                {
                     *modem_link_status = OK;
                }
                else
                {
                     /* Modem is not connected */
                     return_code = NOT_OK;
                }
            }
            else
            {
                /*Use GetExtendedError() to get error value*/
                /*Set the error codes accordingly */
                return_code = NOT_OK;
            }
        }
        else
        {
            /* RTNPATH Configuration problem */
            cb_comm_link_status == MODEM_NOT_CONNECTED;
            return_code = NOT_OK;
        }

        /* Wait for EV_OFS_COMM_LINK_STATUS with payload MODEM_CONNECTED or error */

    }
    else
    {
        /* If OFSConfigReturnPath() fails */
        return_code = NOT_OK;
    }
#else
    return NOT_OK;
#endif /* TRECK_USED */
#else
    /* For CDI, this has not been implemented */
    return NOT_OK;
#endif
}

/******************************************************************************
 *
 *  Function Name : CORE_EthernetDisconnect
 *  Description   : To disconnect Ethernet
 *
 *  Input Params  : none
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : USHORT return_code
 *
 ******************************************************************************/
USHORT CORE_EthernetDisconnect(void)
{
#ifndef CDI
#ifdef TRECK_USED
    USHORT return_code = NOT_OK;

    if(RTNPATH_CONFIGURED == cb_rtnpath_cfg_status)
    {
        OFSCloseConnection(OfsIntPstnCB);
        cb_rtnpath_cfg_status = RTNPATH_NOT_CONFIGURED;
        cb_comm_link_status = MODEM_NOT_CONNECTED;
        return_code = OK;
    }

    return return_code;

#else
    /* For CDI, this has not been implemented */
    return NOT_OK;
#endif
#else
    /* For CDI, this has not been implemented */
    return NOT_OK;
#endif /* !CDI */
}

/******************************************************************************
 *
 *  Function Name : OfsIntPstnCB
 *  Description   : callback for OFS Make/Close connection
 *
 *  Params        : ULONG event
 *                  void *payload
 *                  UBYTE payload_size
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
#ifndef CDI
#ifdef TRECK_USED
static void OfsIntPstnCB(ULONG event, void *payload, UBYTE payload_size)
{
    switch(event)
    {
        case EV_OFS_RTNPATH_CONFIG_STATUS:
            cb_rtnpath_cfg_status = ((PL_OFS_RTNPATH_CONFIG_STATUS * )payload)->rtnpath_status;
            OSSemPost(cb_sync_sem);
            break;

        case EV_OFS_COMM_LINK_STATUS:
            /* Check whether we are configured and half way through communication */
            if((cb_rtnpath_cfg_status == RTNPATH_CONFIGURED) && (MODEM_NOT_CONNECTED == cb_comm_link_status))
            {
                /* Post the semaphore only if we are pending for COMM_LINK_STATUS */
                cb_comm_link_status = ((PL_OFS_COMM_LINK_STATUS *)payload)->conx_state;
                OSSemPost(cb_sync_sem);
            }
            break;
    }
}
#endif /* TRECK_USED */
#endif /* !CDI */

#endif /* ENABLE_IP_MPF_SUPPORT */

#ifdef ENABLE_DYNAMIC_RETURNPATH
/******************************************************************************
 *
 *  Function Name : APIGetActiveIfaceAndNWDevType
 *  Description   : This api is used to get the active interface and network
 *                  device type.
 *
 *  Params        : [out]IP_IF_TYPE *interface_type
 *                  [out]NW_DEV_TYPE * nw_device_type
 *
 *  Changes       : none
 *  Returns       : STATUS - OK/ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIGetActiveIfaceAndNWDevType(IP_IF_TYPE *interface_type, NW_DEV_TYPE * nw_device_type)
{
    STATUS status = ILLEGAL_FEATURE;
    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetActiveIfaceAndNWDevType", "entry"));
#ifdef ENABLE_DYNAMIC_RETURNPATH
    status = GetActiveNwDevType(nw_device_type);
    /* In future fill the *interface_type also */
#endif /* ENABLE_DYNAMIC_RETURNPATH */
    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetActiveIfaceAndNWDevType",
             "nw_device_type %d status = %d", *nw_device_type, status));

    return status;
}
#endif /* ENABLE_DYNAMIC_RETURNPATH */

/******************************************************************************
 *  Function Name : APIMountStoragePartition
 *  Description   : This api is used to mount the storage partition
 *
 *  Params        : [in]UBYTE *mount_path
 *                      [in]STORAGE_PARTITIONS_INFO *partition_info
 *                      [in]ULONG mount_flag
 *                      [in]FS_MOUNT_OPTIONS_INFO *mount_data
 *
 *  Changes       : none
 *  Returns       : STATUS - OK/NOT_OK
 *
 ******************************************************************************/
STATUS APIMountStoragePartition(UBYTE *mount_path,
                                      STORAGE_PARTITIONS_INFO *partition_info,
                                      ULONG mount_flag,
                                      FS_MOUNT_OPTIONS_INFO *mount_data)
{
    STATUS ret_status = NOT_OK;
#ifdef LINUX_FS_ENABLE
    OSW_STORAGE_PARTITION_INFO storage_partition_info = {0};

    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIMountStoragePartition", "Entry"));

    if((NULL != mount_path) && (NULL != mount_data))
    {
        memset(&storage_partition_info, 0, sizeof(OSW_STORAGE_PARTITION_INFO));

        storage_partition_info.type              = partition_info->fs_type;
        storage_partition_info.deviceName.name   = (char *)partition_info->dev_name_info.device_name;
        storage_partition_info.deviceName.length = partition_info->dev_name_info.dev_name_len;
        storage_partition_info.features          = partition_info->features;
        storage_partition_info.numSectors        = partition_info->sector_count;
        storage_partition_info.startSector       = partition_info->start_sector;

        ret_status = (STATUS)OSW_StoreMountFileSystem((char *)mount_path,
                                    &storage_partition_info,
                                    mount_flag,
                                    (void * const)mount_data);
    }

    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIMountStoragePartition",
             "Status = %d", ret_status));
#else

    ret_status = FEATURE_NOT_SUPPORTED;

#endif /* LINUX_FS_ENABLE */

    return ret_status;
}

 /******************************************************************************
 * Function: APIOfsEnableWifiDevice
 ******************************************************************************/
 /*!
 *
 * \brief         This api is used to enable or disable wifi device when
 *                multiple wifi devices are available.
 *
 * \param[in]     UBYTE device_number - number of wifi device
 *
 * \param[in]     BOOLEAN select_flag - TRUE -> Enable, FALSE -> disable
 *
 * \return        STATUS - OK/NOT_OK/STATUS_NOT_HANDLED
 *
 ******************************************************************************/
STATUS APIOfsEnableWifiDevice(UBYTE device_number, BOOLEAN select_flag)
{
    STATUS status = STATUS_NOT_HANDLED;
#ifdef ENABLE_WIFI_SUPPORT
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    UBYTE device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;
    IP_PL_PNP_DEVICE_INFO payload;

    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIOfsEnableWifiDevice",
             "device_number = %d, select_flag = %d", device_number, select_flag));

    do
    {
        memset(&payload, 0, sizeof(IP_PL_PNP_DEVICE_INFO));

        /* Enable wifi device */
        if(TRUE == select_flag)
        {
            memset(&wifi_name, 0, MAX_IFACE_NAME_LENGTH);
            status = WiFiGetDeviceName(device_number, wifi_name);

            if(OK != status)
            {
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDevice",
                         "WiFiGetDeviceName status = %d", status));
                break;
            }

            device_state = WIFI_DEV_STATE_DEV_AVAILABLE;

            memcpy(payload.device_name, wifi_name, MAX_IFACE_NAME_LENGTH);
            payload.pnp_event = PNP_NW_DEV_PLUGGED;
        }
        /* Disable wifi device */
        else if(FALSE == select_flag)
        {
            status = WifiGetActiveWiFiDeviceName(wifi_name);
            if(OK != status)
            {
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDevice",
                             "WifiGetActiveWiFiDeviceName status = %d", status));
                break;
            }

            device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;

            memcpy(payload.device_name, wifi_name, MAX_IFACE_NAME_LENGTH);
            payload.pnp_event = PNP_NW_DEV_UNPLUGGED;


        }

        status = WifiSetDeviceState(wifi_name, device_state);

        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDevice",
                     "WifiSetDeviceState status = %d", status));
            break;
        }

        payload.sub_device_type = PNP_SUB_DEV_TYPE_WIFI;
        payload.device_type     = PNP_DEV_TYPE_USB;

#ifdef ENABLE_DYNAMIC_RETURNPATH
        status = (STATUS)OSQEasyPost(&payload,
                                     sizeof(IP_PL_PNP_DEVICE_INFO),
                                     IP_EV_QUEUE,
                                     OSGetTaskID(),
                                     IP_TASK,
                                     IP_EV_WIFI_DEVICE_UPDATE);

        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDevice",
                     "OSQEasyPost status = %d", status));
        }
#endif
    }while(FALSE);

#endif /* ENABLE_WIFI_SUPPORT */
    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIOfsEnableWifiDevice", "status = %d", status));

    return status;
}


#ifdef FEATURE_WIFI_AP_SUPPORT

 /******************************************************************************
 * Function: APIOfsEnableWifiDeviceAsAccessPoint
 ******************************************************************************/
 /*!
 *
 * \brief         This api is used to enable or disable wifi device when
 *                multiple wifi devices are available.
 *
 * \param[in]     UBYTE device_number - number of wifi device
 *
 * \param[in]     BOOLEAN select_flag - TRUE -> Enable, FALSE -> disable
 *
 * \return        STATUS - OK/NOT_OK/STATUS_NOT_HANDLED
 *
 ******************************************************************************/
STATUS APIOfsEnableWifiDeviceAsAccessPoint(UBYTE device_number, BOOLEAN select_flag)
{
    STATUS status = STATUS_NOT_HANDLED;
#ifdef ENABLE_WIFI_SUPPORT
    UBYTE wifi_name[MAX_IFACE_NAME_LENGTH];
    UBYTE device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;
    IP_PL_PNP_DEVICE_INFO payload;

    OFS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIOfsEnableWifiDeviceAsAccessPoint",
             "device_number = %d, select_flag = %d", device_number, select_flag));

    do
    {
        memset(&payload, 0, sizeof(IP_PL_PNP_DEVICE_INFO));

        memset(&wifi_name, 0, MAX_IFACE_NAME_LENGTH);
        status = WiFiGetDeviceName(device_number, wifi_name);

        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDeviceAsAccessPoint",
                     "WiFiGetDeviceName status = %d", status));
            break;
        }

        /* Enable wifi device */
        if(TRUE == select_flag)
        {

            device_state = WIFI_DEV_STATE_DEV_AVAILABLE;
            memcpy(payload.device_name, wifi_name, MAX_IFACE_NAME_LENGTH);
            payload.pnp_event = PNP_NW_DEV_PLUGGED;
        }
        /* Disable wifi device */
        else if(FALSE == select_flag)
        {
            device_state = WIFI_DEV_STATE_DEV_NOT_AVAILABLE;

            memcpy(payload.device_name, wifi_name, MAX_IFACE_NAME_LENGTH);
            payload.pnp_event = PNP_NW_DEV_UNPLUGGED;
        }

        status = WifiSetDeviceStateforAccessPoint(wifi_name, device_state);

        if(OK != status)
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIOfsEnableWifiDeviceAsAccessPoint",
                     "WifiSetDeviceStateforAccessPoint status = %d", status));
            break;
        }
    }while(FALSE);

#endif /* ENABLE_WIFI_SUPPORT */
    OFS_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "WifiSetDeviceStateforAccessPoint", "status = %d", status));

    return status;
}

#endif
NW_DEV_TYPE APIGetNWDevType(void)
{
    NW_DEV_TYPE dev_type = INVALID_DEV;
#ifdef TRECK_USED
    dev_type = GetNWDevType();
#endif /*TRECK_USED*/
    return dev_type;
}

/****************************************************************************
 *
 *  Function Name : APIOfsRetriggerIPAcquisition
 *  Description   : API to retrigger IP aquisition on preffered network interface
 *
 *
 *  Parameters    :
 *
 *  Returns       : FEATURE_NOT_SUPPORTED - if TRECK_USED not defined
 *                  OK - After retriggering IP acquisition
 *
 ******************************************************************************/
STATUS APIOfsRetriggerIPAcquisition()
{
#if (defined(CDI) && defined(TRECK_USED))
    HandleRetriggerIPAcquisition();
    return OK;
#else
    return FEATURE_NOT_SUPPORTED;
#endif
}
