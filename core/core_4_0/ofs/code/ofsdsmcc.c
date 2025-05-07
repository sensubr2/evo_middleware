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
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsDsmcc.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS to Dsmcc Task conversion functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.15  $$Author:   BARNESR  $$Date:   May 19 2003 14:54:16  $
*
******************************************************************************/
/*ANSI includes */
#include <string.h>
#include <stdio.h>

/*General includes */
#include "type.h"
#include "ucos.h"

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
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "dsm_ofs.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "coredbg.h"

#ifdef DW_IW_DEBUG
  extern void debug_error(char *string, int type, long val1, long val2);
#endif

static STATUS MapDsmtoOfsError(DSM_STATUS status);

/*******************************************************************************
 *
 *  Function Name : OfsDsmccAcquireNamedObject
 *  Description   : request a named object from the dsmcc
 *
 *  Parameters    : object_name     a string containing the object name
 *                  object_tag      a reference to the OFS object
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsDsmccAcquireNamedObject (UBYTE *object_name, OBJ_TAG object_tag)
{
  STATUS status = ERR_OFS_UNSPECIFIED;

  if(DSMRequestDsmccObject( object_tag,
                            object_name,
                            (UBYTE)strlen((void*)object_name) ) == DSM_OK)
  {
    status = OK;
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : OfsGetDSMCCObjNameList
 *  Description   : Gets the list of object names or the no of objects depending on 
 *                  count_only_flag is FALSE or TRUE 
 *  Parameters    : tag     input: string describing the schema type & the id 
 *                                 based on which search is to be performed
 *                  no_of_objects  i/o : no of objects requested & gets updated 
 *                                       with no of objects returned              
 *                  object_request   input : request structure
 *                  obj_name_list    output : response structure
 *                  count_only_flag  input : specifies whether only count is needed for the 
 *                                           objects or both count & the object name list               
 *  Changes       :
 *  Returns       : STATUS          OK if successful
 *                                  ILLEGAL_PARAMETER 
 *                                  ERR_OFS_OBJ_NOT_FOUND  
 *                                  ERR_OFS_SRG_NOT_ACQUIRED  
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE  
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE  
 *                                  ERR_OFS_UNSPECIFIED  
 ******************************************************************************/

STATUS OfsGetDSMCCObjNameList(UBYTE *carousel_id_tag,
                              USHORT *no_of_objects,
                              OBJECT_REQUEST *object_request,
                              OBJ_NAME_LIST *obj_name_list,
                              BOOLEAN count_only_flag)
{
    DSM_STATUS status = DSM_UNSPECIFIED;

    status = DSMGetObjectNameList(carousel_id_tag, no_of_objects, object_request, obj_name_list, count_only_flag);

    return(MapDsmtoOfsError(status));

}


/****************************************************************************
 *
 *  Function Name : OfsDSMCCScheduleObjectModules
 *  Description   : Schedule object modules
 *  Parameters    : obj_name_list    output : response structure
 *                  no_of_objects  input  : no of objects requested 
 *  Returns       : STATUS          OK if successful
 *                                  ILLEGAL_PARAMETER 
 *                                  ERR_OFS_OBJ_NOT_FOUND  
 *                                  ERR_OFS_SRG_NOT_ACQUIRED  
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE  
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE  
 *                                  ERR_OFS_UNSPECIFIED  
 ******************************************************************************/

STATUS OfsDSMCCScheduleObjectModules(OBJ_NAME_LIST *obj_name_list,
                                     USHORT no_of_objects)
{
    DSM_STATUS status = DSM_UNSPECIFIED;

    status = DSMScheduleObjectModules(obj_name_list,no_of_objects);

    return(MapDsmtoOfsError(status));

}

/****************************************************************************
 *
 *  Function Name : MapDsmtoOfsError
 *  Description   : Maps DSM status type to OFS status type
 *
 *  Parameters    : status     input: DSM type error
 *
 *  Changes       :
 *  Returns       : STATUS          OFS type status
 *                                    
 ******************************************************************************/

static STATUS MapDsmtoOfsError(DSM_STATUS status)
{
    STATUS return_status;

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "MapDsmtoOfsError",
             " DSM status = %d ", status));

    switch(status)
    {
        case DSM_OK:
            return_status = OK;
            break;
        case DSM_BUFFER_TOO_SMALL:
            return_status = STATUS_MORE_DATA_AVAILABLE;
            break;
        case DSM_UNSPECIFIED:
            return_status = ERR_OFS_UNSPECIFIED;
            break;
        case DSM_UNABLE_TO_ACCESS_DATA:
            return_status = ERR_OFS_UNSPECIFIED;
            break;
        case DSM_SRG_NOT_ACQUIRED:
            return_status = ERR_OFS_SRG_NOT_ACQUIRED;
            break;
        case DSM_CAROUSEL_NOT_AVAILABLE:
            return_status = ERR_OFS_CAROUSEL_NOT_AVAILABLE;
            break;
        case DSM_COMPONENT_NOT_AVAILABLE:
            return_status = ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE;
            break;
        case DSM_INTERNAL_ERROR:
            return_status = ERR_OFS_UNSPECIFIED;
            break;
        default:
            return_status = ERR_OFS_OBJ_NOT_FOUND;
            break;
    }

    return return_status;
}

/****************************************************************************
 *
 *  Function Name : OfsProcessDsmccSRGAcquired
 *  Description   : gets called once SRG is acquired for the current service,  
 *                  Posts an event EV_OFS_SRG_ACQUIRED with schema type & 
 *                  carousel_id as payload to application indicating SRG is acquired.
 *  Parameters    : payload  -   input: carousel id
 *                               
 *  Changes       :
 *  Returns       : None
 *  
 ******************************************************************************/

void OfsProcessDsmccSRGAcquired(OFS_PL_DSMCC_SRG_ACQUIRED *payload)
{
    PL_OFS_SRG_ACQUIRED app_payload = {{(UBYTE)0}};

    OFS_SEND_CLIENT_EVENT send_event;
    STATUS status;

    sprintf((char *)app_payload.ofs_url,"dsmcc:/%08x/",(unsigned int)payload->carousel_id);
    app_payload.component_tag = payload->component_tag;
  
    send_event.send_event_type = EV_QUEUE;
    send_event.send_event.client_ev_queue = APP_EV_QUEUE;
  
    status = OfsSendEventToClient(&send_event, EV_OFS_SRG_ACQUIRED, &app_payload, sizeof(PL_OFS_SRG_ACQUIRED));
  
    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsProcessDsmccSRGAcquired",
                 "ERROR - status = %d ", status));
    }
}

/****************************************************************************
 *
 *  Function Name : OfsProcessDsmccCarouselEnabled
 *  Description   : Send Trigger Event to the application task
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsProcessDsmccCarouselEnabled(OFS_PL_DSMCC_START_URL *payload)
{
  PL_OFS_START_URL_TRIGGER app_payload;
  OFS_SEND_CLIENT_EVENT send_event;

  STATUS status;

  app_payload.service_ref = payload->service_ref;
  app_payload.tag = (TAG)(payload->carousel_id);
  app_payload.payload_len = payload->payload_len;
  send_event.send_event_type = EV_QUEUE;
  send_event.send_event.client_ev_queue = APP_EV_QUEUE;

  status = OfsSendEventToClient(&send_event, EV_OFS_START_URL_TRIGGER, &app_payload, sizeof(PL_OFS_START_URL_TRIGGER));
#ifdef DW_IW_DEBUG
  if(status != OK)
  {
    debug_error("OFSstartURLpost", 0, 0, 0);
  }
#endif
}

/*******************************************************************************
 *
 *  Function Name : OfsProcessDsmccCarouselDisabled
 *  Description   : handle the event EV_OFS_DSMCC_CAROUSEL_DISABLED
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsProcessDsmccCarouselDisabled(void)
{
  USHORT indx;

  /*Go through list of dsmcc objects and send event to client if these objects have
    not yet arrived - i.e. file has not yet been allocated for*/
  for(indx = 0; indx < NO_OF_OBJECT_HANDLES; indx++)
  {
    /*Check the scheme is a dsmcc scheme and flag that tag now vacant*/
    if(g_ofs_data.object_tag_list[indx].scheme == DSMCC_SCHEME)
    {
      /* Notify application of failed acq*/
      OfsOpenFailed(indx, ERR_OFS_SCHEME_NOT_AVAILABLE);
      /*No need to tell DSMCC that this object should be closed - DSMCC already knows!*/
    }
  }

  /*Tell the OfsCache that potentially every DSMCC originated object
  in cache is out of date*/
  OfsCacheNoteDsmccUpdate();
}

/*******************************************************************************
 *
 *  Function Name : OfsProcessDsmccCarouselUpdated
 *  Description   : handle the event EV_OFS_DSMCC_CAROUSEL_UPDATED
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsProcessDsmccCarouselUpdated(void)
{
  /*Tell the OfsCache that potentially every DSMCC originated object
    in cache is out of date*/
  OfsCacheNoteDsmccUpdate();

  OfsDsmccMonitorObjectUpdate();
}

/*******************************************************************************
 *
 *  Function Name : OfsProcessDsmccObjectAcquired
 *  Description   : handle the event EV_OFS_DSMCC_OBJECT_ACQUIRED
 *
 *  Parameters    : payload     The payload of the event
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsProcessDsmccObjectAcquired (OFS_PL_DSMCC_OBJECT_ACQUIRED *payload)
{
  USHORT indx;
  UBYTE *ptr_object;
  STATUS status = ERROR;
  ULONG obj_size;
  USHORT temp_index;
  UBYTE* data = NULL;
    OFS_OBJ_CACHE_REQUEST   obj_cache;


  /* Verify object tag has DSMCC scheme in OFS records */
  if (OfsSchemeObjTagToIndex(DSMCC_SCHEME, payload->object_tag, &indx) == OK)
  {

    obj_cache.validity.dsmcc.version = payload->version;
    obj_cache.validity.dsmcc.status = OFS_CACHE_ENTRY_UP_TO_DATE;

    obj_cache.object_name       = g_ofs_data.object_tag_list[indx].cache_filename;
    obj_cache.object_size       = payload->object_size;
    obj_cache.scheme            = DSMCC_SCHEME;
    obj_cache.cache_priority    = OFS_OBJ_CACHING_PRIORITY_NORMAL;

    /* Create cache file for this object*/
    status = OfsCacheObject(&obj_cache);

    /* Entry remains locked to prevent flushing before OfsClose is called */
    if (status == OK)
    {
        g_ofs_data.object_tag_list[indx].file_tag      = obj_cache.file_handle;
        g_ofs_data.object_tag_list[indx].cache_index   = obj_cache.cache_index;
        ptr_object  = obj_cache.p_obj_data;

      /*Read entire object from Dsmcc engine into this file*/
      if (DSMReadDsmccObject(payload->object_tag, ptr_object, payload->object_size) == DSM_OK)
      {

        /*
            Make sure chained objects have also opened the same file so the
            file has the correct number of locks.  The first has already been opened
            to copy the carousel object into it, however, subsequent requests
            before the object was aquired ALSO have to be opened, otherwise
            the close of the first request will leave the file unlocked and movable
            while the second client/request has the file open.

            I think its safe to assume as we have just cached the object a few microseconds
            ago (as we are still processing the ACQUIRED event) that it is still up to date!)
        */

        temp_index = g_ofs_data.object_tag_list[indx].link;
        while (temp_index != NO_LINK)
        {
            /*
                Lock the cache object and make sure file is open also
                Open it read only for additional requests
            */
            status =  FMOpen(g_ofs_data.object_tag_list[temp_index].cache_filename,
                                (UBYTE*)"r",
                                &obj_size,
                                &g_ofs_data.object_tag_list[temp_index].file_tag,
                                &data);

            status = OfsConvertFileStatus(status);
            if (status != OK)
            {
                /*
                    Send failed event to client for that acquisition ONLY, set item as processed
                    also to prevent OfsOpenSucceeded() processing this with the successful items.
                    However, OfsOpenSucceeded() will be responsible for free'ing the tag, to
                    maintain the integrity of the list.
                */
                OfsOpenChainedFileFailed(temp_index, status);
            }
            else
            {
                /* File opened fine, lock cache entry too */
                OfsCacheLock(g_ofs_data.object_tag_list[temp_index].cache_filename,
                                &g_ofs_data.object_tag_list[temp_index].cache_index);
            }

            temp_index = g_ofs_data.object_tag_list[temp_index].link;
        }

        /* Send the client(s) an event for succeeded opens */
        OfsOpenSucceeded(indx, ptr_object, payload->object_size);
      }
      else
      {
        OfsError(OFS_DSMCC_OBJECT_READ_ERROR);
        status = ERR_OFS_UNSPECIFIED;
      }
    }

    if (status != OK)
    {
      /* Notify application of failed acq*/
      OfsOpenFailed(indx, ERR_OFS_OBJ_NOT_FOUND);
      DSMCancelDsmccObjectAcquisition(OFS_INDEX_TO_TAG(indx));
    }
  }
  else
  {
    /*else DSMCC acquired object we dont care about anymore ignore*/
    DSMCancelDsmccObjectAcquisition(OFS_INDEX_TO_TAG(indx));
  }
}


/*******************************************************************************
 *
 *  Function Name : OfsProcessDsmccObjectNotAcquired
 *  Description   : handle the event EV_OFS_DSMCC_OBJECT_NOT_ACQUIRED
 *
 *  Parameters    : payload     The payload of the event
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsProcessDsmccObjectNotAcquired(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED *payload)
{
  USHORT indx;

  /* check obj tag from dsmcc */
  if(OfsSchemeObjTagToIndex(DSMCC_SCHEME, payload->object_tag, &indx) == OK)
  {
    /* Notify application of failed acq*/
    OfsOpenFailed(indx, ERR_OFS_OBJ_NOT_FOUND);
  }
}

/*******************************************************************************
 *
 *  Function Name : OfsDsmccCloseObject
 *  Description   : Close all OFS resources associated with this object
 *
 *  Parameters    : indx   indx of object in object_tag_list
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsDsmccCloseObject(USHORT indx)
{
  STATUS status = OK; /* Assume it's not being acquired (using cached copy) */

  /* If object is not yet acquired */
  if (g_ofs_data.object_tag_list[indx].file_tag.ram_tag == NULL)
  {
    /* object was never acquired - not in file cache*/
    if(DSMCancelDsmccObjectAcquisition(OFS_INDEX_TO_TAG(indx)) != DSM_OK)
    {
      OfsError(OFS_DSMCC_OBJECT_CANCEL_ACQ_ERROR);
      status = ERR_OFS_UNSPECIFIED;
    }
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsEnquireDsmccObjectVersion
 *  Description   : Enquire the present version number for this object
 *
 *  Parameters    : object_name
 *                  p_object_version
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsEnquireDsmccObjectVersion(UBYTE *object_name, ULONG *p_version)
{
  STATUS status = ERR_OFS_UNSPECIFIED;
  UBYTE version;

  if(DSMEnquireDsmccObjectVersion(object_name, (UBYTE)strlen((char*)object_name), &version) == DSM_OK)
  {
    *p_version = version;
    status = OK;
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsReadDsmccStartUrl
 *  Description   : Read the DSMCC start URL
 *
 *  Parameters    : Tag       for the start URL
 *                  ptr       to where to copy
 *                  ptr_len   size of ptr buffer
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsReadDsmccStartUrl(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
  STATUS status = ERR_OFS_UNSPECIFIED;

  if(DSMReadDsmccStartUrl((ULONG)tag, ptr, ptr_len) == DSM_OK)
  {
    status = OK;
  }

  return (status);
}

