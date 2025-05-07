/*****************************************************************************
*  Copyright (c) 2001  : NDS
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
*  File Name           :    OfsUpDte.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    Object Auto-Updating
*                      :    This file implements a doubly linked list using
*                      :    the Compacting Memory Manager
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.2  $$Author:   DuplockP  $$Date:   Nov 22 2002 09:52:56  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apievent.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "file.h"
#include "rtc.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif

/* Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"

/* Linked list manipulation functions */
static void MonitorDeleteUnlinkedObjRef(MEMORY_TAG *obj_tag);
static STATUS MonitorCreateObjRef(UBYTE *object_name, MEMORY_TAG *new_tag);
static void MonitorDeleteLinkedObjRef(MEMORY_TAG this_tag);
static STATUS MonitorVerifyObjRefLink(MEMORY_TAG this_tag);
static STATUS MonitorAddObjRefToLinkedList(MEMORY_TAG new_tag);

static MEMORY_TAG *f_first_monitor_obj = NULL; /* first monitored object memory tag of the linked list */
static MEMORY_TAG *f_last_monitor_obj = NULL;

/****************************************************************************
 *
 *  Function Name : OFSRequestStartMonitoringObject
 *  Description   : This is a core interface function called by the API.
 *
 *  Parameters    : const UBYTE *object_name
 *                : TAG *tag
 *                  OS_EVENT *client_ev_queue
 *
 *  Changes       : TAG *tag
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSRequestStartMonitoringObject(const UBYTE *object_name, TAG *tag, OS_EVENT *client_ev_queue)
{
  OFS_PL_ADD_MONITOR_OBJ payload;
  OFS_PL_RETURN_ADD_MONITOR_OBJ_COMPLETE ret_payload;
  STATUS status;
  ULONG ret_ev;

  /* The addition must be performed by the OFS task so as to protect OFS internal data */
  /* Consequently we post details of request to OFS task and then pend on semaphore. Once the
     read is complete, the OFS task posts the semaphore which allows this function call to then return */
  /* NOTE: Read status passed back in return payload */

  payload.object_name = (UBYTE *)object_name;
  payload.tag = tag;
  payload.client_ev_queue = client_ev_queue;

  /* At this point the read will now be complete and its status in ret_payload.read_status*/
  status = OSQEasyPostSync(&payload,
                           sizeof(OFS_PL_ADD_MONITOR_OBJ),
                           OFS_EV_QUEUE,
                           DUMMY_TASK,
                           OFS_TASK,
                           OFS_EV_ADD_MONITOR_OBJ,
                           &ret_ev,
                           &ret_payload,
                           sizeof(OFS_PL_RETURN_ADD_MONITOR_OBJ_COMPLETE));
  if(status == OK)
  {
    status = ret_payload.status;
  }
  else
  {
    status = ERR_OFS_UNSPECIFIED;
  }
  return(status);
}

/****************************************************************************
 *
 *  Function Name : OfsRquestStopMonitoringObject
 *  Description   : This is a core interface function called by the API.
 *
 *  Parameters    : TAG tag
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSRequestStopMonitoringObject(TAG tag)
{
  OFS_PL_REMOVE_MONITOR_OBJ payload;
  STATUS status = OK;

  payload.tag = tag;

  /* post the request down to the OFS */
  if(OSQEasyPost(&payload,
                       sizeof(OFS_PL_REMOVE_MONITOR_OBJ),
                       OFS_EV_QUEUE,
                       APP_TASK,
                       OFS_TASK,
                       OFS_EV_REMOVE_MONITOR_OBJ) != OK)
  {
    status = ERR_OFS_UNSPECIFIED;
  }

  return(status);
 }

/****************************************************************************
 *
 *  Function Name : OfsStartMonitoringObject
 *  Description   : This function adds object_name to the list of monitored
 *                : objects
 *
 *  Parameters    : void *payload
 *                : OS_EVENT *mailbox
 *                : USHORT mailbox_count
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsStartMonitoringObject(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
  OFS_PL_RETURN_ADD_MONITOR_OBJ_COMPLETE ret_payload;
  OFS_PL_ADD_MONITOR_OBJ *object_data = (OFS_PL_ADD_MONITOR_OBJ *)payload;
  OFS_MONITOR_OBJECT *monitored_object;
  ULONG obj_ver;
  UBYTE *obj_name;
  UBYTE scheme;
  UBYTE scheme_len;

  /* initialise the return status */
  ret_payload.status = ERR_OFS_NO_INTERNAL_RESOURCE;

  /* determine the scheme type and assign it to the object */
  OfsFindSchemeType(object_data->object_name,
                    &scheme,
                    &scheme_len);

  /* remove the scheme from the front of the object name */
  object_data->object_name = &(object_data->object_name[scheme_len + 1]);

  /* create a monitored object which is
     not yet attached to the linked list */
  if(MonitorCreateObjRef(object_data->object_name, object_data->tag) == OK)
  {
    /* lock the list element just made */
    if(CMIMemoryLock(*object_data->tag, (void **)&monitored_object) == OK)
    {
      /* try to lock the object name of the element just made */
      if(CMIMemoryLock(monitored_object->object_name_tag,
                       (void **)&obj_name) == OK)
      {
        /* copy the name URL to the structure */
        strcpy((char *)obj_name,
               (char *)object_data->object_name);

        /* now we can unlock the name memory */
        CMIMemoryUnlock(monitored_object->object_name_tag);

        /* copy other universal schemes data */
        monitored_object->client_ev_queue = object_data->client_ev_queue;

        /* assign the object scheme */
        monitored_object->scheme = scheme;

        /* now switch to get scjheme specific data */
        switch(monitored_object->scheme)
        {
          case FILE_SCHEME:
            ret_payload.status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
          case DSMCC_SCHEME:
            /* The object name length is indirectly checked by this function */
            ret_payload.status = OfsEnquireDsmccObjectVersion(obj_name, &obj_ver);
            monitored_object->version = obj_ver;
            break;
          case HTTP_SCHEME:
            ret_payload.status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
          case ARCHIVE_SCHEME:
            /*No monitoring for archive. Download the source obj again*/
            ret_payload.status = ERR_OFS_SCHEME_NOT_AVAILABLE; 
            break;
          default:
            ret_payload.status = ERR_OFS_INVALID_SCHEME;
        }

        /* unlock the object memory */
        CMIMemoryUnlock(*object_data->tag);

        if(ret_payload.status == OK)
        {
          /* Now add the object to the monitored object linked list */
          ret_payload.status = MonitorAddObjRefToLinkedList(*object_data->tag);
        }

        if(ret_payload.status != OK)
        {
          /* delete the object just created because something has gone
             wrong. This is not deleting it from the linked list, as it
             has not been attached to it yet. */
          MonitorDeleteUnlinkedObjRef(object_data->tag);
          OfsError(OFS_MONITORED_OBJECT_ERROR);
          ret_payload.status = ERR_OFS_UNSPECIFIED;
        }
      }
      else
      {
        /* we could not lock the object name memory, so the function
           has failed, free the reserved memory for the object */
        CMIMemoryRelease(&monitored_object->object_name_tag);
        CMIMemoryRelease(object_data->tag);
        OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
      }
    }
    else
    {
      /* cannot lock the object mem_tag, the function has
         failed so free the memory we reserved */
      CMIMemoryRelease(object_data->tag);
      OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
    }
  }
  else
  {
    /* we could not reserve memory for the
       object, the function has failed */
    OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
  }

  if(OSSyncResponse(&ret_payload,
                    sizeof(OFS_PL_RETURN_ADD_MONITOR_OBJ_COMPLETE),
                    mailbox,
                    OFS_TASK,
                    DUMMY_TASK,
                    DSM_EV_RETURN_READ_COMPLETE,
                    mailbox_count) != OK )
  {
    OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
  }
}

/****************************************************************************
 *
 *  Function Name : OfsStopMonitoringObject
 *  Description   : This function removes *object_name from the list of
 *                : objects being monitored.
 *
 *  Parameters    : void *payload
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsStopMonitoringObject(void *payload)
{
  OFS_PL_REMOVE_MONITOR_OBJ *object_data = (OFS_PL_REMOVE_MONITOR_OBJ *)payload;

  MonitorDeleteLinkedObjRef(object_data->tag);
}

/****************************************************************************
 *
 *  Function Name : MonitorCreateObjRef
 *  Description   : This function allocates new memory for the monitored object
 *                : It DOES NOT attach the item to the linked list.
 *
 *  Parameters    : UBYTE *object_name
 *                : MEMORY_TAG *new_tag
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS MonitorCreateObjRef(UBYTE *object_name, MEMORY_TAG *new_tag)
{
  OFS_MONITOR_OBJECT *new_obj;
  STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;

  if(CMIMemoryRequest(new_tag,
                      0,
                      sizeof(OFS_MONITOR_OBJECT)) == OK)
  {
    /* lock the new object memory */
    if(CMIMemoryLock(*new_tag,
                     (void **)&new_obj) == OK)
    {
      /* NULL the tag's links to speed up addition to the liked
         list incase it is the first object to be monitored */
      new_obj->next_tag = NULL;
      new_obj->previous_tag = NULL;

      /* request memory for the object_name string */
      if(CMIMemoryRequest((void **)&(new_obj->object_name_tag),
                          0,
                          (strlen((char *)object_name) + 1)) == OK)
      {
        status = OK;
      }
      CMIMemoryUnlock(*new_tag);
    }

    if(status != OK)
    {
      /* the memory allocation has failed
         somewhere, so release the memory */
      CMIMemoryRelease(new_tag);
    }
  }
  return(status);
}

/****************************************************************************
 *
 *  Function Name : MonitorDeleteLinkedObjRef
 *  Description   : This function deletes an element from the linked list
 *
 *  Parameters    : MEMORY_TAG this_tag
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void MonitorDeleteLinkedObjRef(MEMORY_TAG this_tag)
{
  OFS_MONITOR_OBJECT *prev_obj = NULL;
  OFS_MONITOR_OBJECT *this_obj = NULL;
  OFS_MONITOR_OBJECT *next_obj = NULL;

  /* if the reference is OK lock it and the surounding 2 */
  if(MonitorVerifyObjRefLink(this_tag) == OK)
  {
    if(CMIMemoryLock(this_tag, (void **)&this_obj) == OK)
    {
      /* as everything is done in the OFS thread
         it is automatically thread safe */
      if(this_obj->next_tag != NULL)
      {
        if(CMIMemoryLock(this_obj->next_tag, (void **)&next_obj) == OK)
        {
        	next_obj->previous_tag = this_obj->previous_tag;
        }
		else
		{
			OfsError(OFS_INVALID_OBJ_TAG);
		}
        
      }
      else
      {
        /* As this_obj->next_tag == NULL this must be the last
           object in the linked list, so update the last object
           pointer to point to the this_obvj->previous_tag */
        f_last_monitor_obj = this_obj->previous_tag;
      }

      if(this_obj->previous_tag != NULL)
      {
        if(CMIMemoryLock(this_obj->previous_tag, (void **)&prev_obj) == OK)
       	{
	        prev_obj->next_tag = this_obj->next_tag;
       	}
		else
		{
			OfsError(OFS_INVALID_OBJ_TAG);
		}
       	
      }
      else
      {
        /* this must be the first object in the list */
        f_first_monitor_obj = this_obj->next_tag;
      }

      /* Object removed, now we unlock the two
         objects that were connected to it */
      if(this_obj->previous_tag != NULL)
        CMIMemoryUnlock(this_obj->previous_tag);

      if(this_obj->next_tag != NULL)
        CMIMemoryUnlock(this_obj->next_tag);

      /* Object is now detached from the linked
         list, so it is safe to release the memory */
      CMIMemoryUnlock(this_tag);
      MonitorDeleteUnlinkedObjRef(&this_tag);
    }
  }
  else
  {
    OfsError(OFS_INVALID_OBJ_TAG);
  }
}

/****************************************************************************
 *
 *  Function Name : MonitorVerifyObjRefLink
 *  Description   : This function verifies the links of an object in the
 *                : linked list
 *
 *  Parameters    : MEMORY_TAG this_tag
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS MonitorVerifyObjRefLink(MEMORY_TAG this_tag)
{
  OFS_MONITOR_OBJECT *this_obj = NULL;
  OFS_MONITOR_OBJECT *check_obj = NULL;
  STATUS status = OK;

  /* Lock the main object */
  if(CMIMemoryLock(this_tag, (void **)&this_obj) == OK)
  {
    /* check the next object links */
    if(this_obj->next_tag != NULL)
    {
      status = ERR_OFS_INVALID_MONITORED_OBJ_TAG;
      if(CMIMemoryLock(this_obj->next_tag, (void **)&check_obj) == OK)
      {
        if(check_obj->previous_tag == this_tag)
        {
          status = OK;
          check_obj = NULL;
        }
        CMIMemoryUnlock(this_obj->next_tag);
      }
    }
     /* check the previous object links */
    if((this_obj->previous_tag != NULL) && (status == OK))
    {
      status = ERR_OFS_INVALID_MONITORED_OBJ_TAG;
      if(CMIMemoryLock(this_obj->previous_tag, (void **)&check_obj) == OK)
      {
        if(check_obj->next_tag == this_tag)
        {
          status = OK;
        }
        CMIMemoryUnlock(this_obj->previous_tag);
      }
    }
     /* now unlock the object under test */
    CMIMemoryUnlock(this_tag);
  }
  else
  {
    status = ERR_OFS_INVALID_MONITORED_OBJ_TAG;
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : MonitorAddObjRefToLinkedList
 *  Description   : This function adds an object to the linked list
 *
 *  Parameters    : MEMORY_TAG new_tag
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS MonitorAddObjRefToLinkedList(MEMORY_TAG new_tag)
{
  OFS_MONITOR_OBJECT *current_obj = NULL;
  OFS_MONITOR_OBJECT *new_obj = NULL;
  STATUS status = OK;

  /* lock the new object to be added */
  if(CMIMemoryLock(new_tag, (void **)&new_obj) == OK)
  {
    /* get to the end of the list if it exists */
    if(f_last_monitor_obj != NULL)
    {
      /* lock the last monitored object in the list */
      if(CMIMemoryLock(f_last_monitor_obj, (void **)&current_obj) == OK)
      {
        /* assign the previous link */
        new_obj->previous_tag = f_last_monitor_obj;
        /* Add the new link into the list */
        current_obj->next_tag = new_tag;
      }
      else
      {
        status = ERR_OFS_UNSPECIFIED;
      }
    }
    else
    {
      /* this must be the first object to
         be put in to the monitor list */
      f_first_monitor_obj = new_tag;
    }

    /* unlock the objects */
    CMIMemoryUnlock(new_tag);
    if(current_obj != NULL)
    {
      CMIMemoryUnlock(f_last_monitor_obj);
    }

    if(status == OK)
    {
      f_last_monitor_obj = new_tag;
    }
  }
  return(status);
}

/****************************************************************************
 *
 *  Function Name : MonitorDeleteUnlinkedObjRef
 *  Description   : This function will delete an unlinked monitored object,
 *                : by freeing all associated memory.
 *
 *  Parameters    : MEMORY_TAG *obj_tag
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void MonitorDeleteUnlinkedObjRef(MEMORY_TAG *obj_tag)
{
  OFS_MONITOR_OBJECT *obj;

  if(CMIMemoryLock(*obj_tag, (void **)&obj) == OK)
  {
  	CMIMemoryRelease(&obj->object_name_tag);
    CMIMemoryRelease(obj_tag);
  }
  else
  {
    OfsError(OFS_INVALID_OBJ_TAG);
  }
  
}

/*******************************************************************************
 *
 *  Function Name : OfsDsmccMonitorObjectUpdate
 *  Description   : This functiuon will monitor DSM-CC objects for new versions
 *                : in an updated carousel.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void OfsDsmccMonitorObjectUpdate(void)
{
  PL_OFS_MONITORED_OBJECT_UPDATED app_payload;
  OFS_MONITOR_OBJECT *current_obj = NULL;
  MEMORY_TAG current_tag = NULL;
  MEMORY_TAG last_tag = NULL;
  STATUS status;
  UBYTE *obj_name;
  ULONG new_version = 0;
  OFS_SEND_CLIENT_EVENT send_event;

  /* are there any monitored objects? */
  if(f_first_monitor_obj != NULL)
  {
    /* lock the first global MEMORY_TAG of the linked list */
    current_tag = f_first_monitor_obj;
    if(CMIMemoryLock(current_tag, (void **)&current_obj) == OK)
    {
      /* loop throught the entire list */
      while(current_obj != NULL)
      {
        /* get the current object information */
        if(current_obj->scheme == DSMCC_SCHEME)
        {
          app_payload.tag = (TAG)current_tag;
          /* lock the object_name */
          if(CMIMemoryLock(current_obj->object_name_tag, (void **)&obj_name) == OK)
          {
            status = OfsEnquireDsmccObjectVersion(obj_name,
                                                  &new_version);

            /* is this a new version of the object? */
            if(status == OK)
            {
              if(current_obj->version != new_version)
              {
                /* The object has been found in the carousel, and it's module
                   version number has changed so we better tell the application */
                current_obj->version = new_version;

                /* set status != OK to force a send */
                status = NOT_OK;
              }
            }

            /* Send event to the client */
            if(status != OK)
            {
              send_event.send_event_type = EV_QUEUE;
              send_event.send_event.client_ev_queue = current_obj->client_ev_queue;
              OfsSendEventToClient(&send_event,
                                   EV_OFS_MONITORED_OBJECT_UPDATED,
                                   &app_payload,
                                   sizeof(PL_OFS_MONITORED_OBJECT_UPDATED));
            }

            /* unlock the object name memory */
            CMIMemoryUnlock(current_obj->object_name_tag);
          }
          else
          {
            /* we could not lock the name, but this is not fatal,
               so we will go on with the rest of the list */
            OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
          }
        }

        /* Get to the next object in the list */
        if(current_obj->next_tag != NULL)
        {
          /* save this MEMORY_TAG and get the next object in the list */
          last_tag = current_tag;
          current_tag = current_obj->next_tag;

          /* Unlock the last object */
          if(CMIMemoryUnlock(last_tag) != OK)
          {
            OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
            current_obj = NULL;
          }
          if(current_obj != NULL)
          {
            if(CMIMemoryLock(current_tag, (void **)&current_obj) != OK)
            {
              OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
              current_obj = NULL;
            }
          }
        }
        else
        {
          /* we have reached the end of the linked list, force a break */
          current_obj = NULL;
        }
      }
      /* finished the list unlock the last object */
      CMIMemoryUnlock(current_tag);
    }
    else
    {
      /* locking of f_first_monitor_obj failed */
      OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
      f_first_monitor_obj = NULL;
    }
  }
}
