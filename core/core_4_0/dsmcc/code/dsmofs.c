/*****************************************************************************
*  Copyright (c) 1995-2001  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC 
*  File Name           :    dsmofs.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    DSMCC to OFS Interface File
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.6  $$Author:   DuplockP  $$Date:   Nov 22 2002 10:24:00  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "apiofs.h"
#include "ucos.h"
#include "coretask.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsm_err.h"
#include "dsmevent.h"
#include "dsmtreg.h"
#include "dsm_ofs.h"


 /*******************************************************************************
 *
 *  Function Name : DSMRequestDsmccObject
 *  Description   : OFS request for DSMCC object
 *
 *  Parameters      object_name - name of object to be acquired
 *                  object_name_len - length of the name
 *                  object_tag      - unique object identifier
 *  Changes       : 
 *  Returns       : DSM_STATUS 
 *    
 ******************************************************************************/
DSM_STATUS DSMRequestDsmccObject(OBJ_TAG object_tag, UBYTE *object_name, UBYTE object_name_len)
{
  DSM_STATUS status = DSM_UNSPECIFIED;
  DSM_PL_ACQUIRE_OBJECT payload;
  MEMORY_TAG object_name_tag;
  UBYTE* object_name_copy; 

  if(object_name_len != 0)
  {
    /*'object_name_tag' freed on receipt by ActionDsmccAcquireObjectRequest()*/
    if(CMIMemoryRequest(&object_name_tag, 0, object_name_len) ==OK)
    {
      if(CMIMemoryLock(object_name_tag, (void**)&object_name_copy) == OK)
      {
        memcpy(object_name_copy, object_name, object_name_len);

        CMIMemoryUnlock(object_name_tag);
    
        payload.object_tag = object_tag;
        payload.object_name_tag = object_name_tag;
        payload.object_name_len = object_name_len;
  
        if(OSQEasyPost (&payload, 
                        sizeof(DSM_PL_ACQUIRE_OBJECT), 
                        DSM_EV_QUEUE, 
                        OSGetTaskID(), 
                        DSM_TASK, 
                        DSM_EV_ACQUIRE_OBJECT) == OK)
        {
          status = DSM_OK;
        }
      }
    }
  }

  if(status != DSM_OK)
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_REQUEST_ERROR);
  }
  
  return (status);
}

/****************************************************************************
 *
 *  Function Name : DSMGetObjectNameList
 *  Description   : Posts an event to DSM task to get the list of object names 
 *                  and/or the no of objects depending on count_only_flag is FALSE 
 *                  or TRUE
 *  Parameters    : tag     input: string describing the schema type & the id 
 *                                 based on which search is to be performed
 *                  no_of_objects  i/o : no of objects requested & gets updated 
 *                                       with no of objects returned              
 *                  object_request   input : request structure
 *                  obj_name_list    output : response structure
 *                  count_only_flag  input : specifies whether only count is needed for the 
 *                                           objects or both count & the object name list               
 *  Changes       :
 *  Returns       :  DSM_STATUS  
 *
 ******************************************************************************/

DSM_STATUS DSMGetObjectNameList(UBYTE *carousel_id_tag,
                                USHORT *no_of_objects,
                                OBJECT_REQUEST *object_request,
                                OBJ_NAME_LIST *obj_name_list,
                                BOOLEAN count_only_flag)
{
    DSM_STATUS status = DSM_UNSPECIFIED;
    DSM_PL_GET_OBJECT_NAME_LIST payload;
    DSM_PL_RETURN_GET_OBJECT_NAME_LIST ret_payload;
    ULONG ret_ev;
    UBYTE task_id;
  
    /*The enquiry must be performed by the DSM task so as to protect dsmcc internal data, this function 
      may be called by a number of DSMCC clients.*/
    /*Consequently we post details of enquiry to DSM task and then pend on semaphore. Once the 
      enquiry is complete, the DSM task posts the semaphore which allows this function call to then return*/
       
    task_id = OSGetTaskID();
  
    payload.carousel_id_tag = carousel_id_tag;
  
    payload.no_of_objects = no_of_objects;
  
    payload.object_request = object_request;
    payload.count_only_flag = count_only_flag;
  
    payload.obj_name_list = obj_name_list;
    payload.enquirers_task_id = task_id;
    
	/* ULive01106238 - APP STORE is not working in Bharti */
	/* For app store (bharti) if dsmcc task is not able to process this event 
	   within 1 sec, then we are returning error, because of which app store
	   is not able download the application. 
	   To fix this replaced OSQEasyPostSync with OSQEasyPostSyncTimeout */
    /* At this point the enquiry will now be complete and its status in ret_payload.read_status*/
    if(OSQEasyPostSyncTimeout(&payload, 
                               sizeof(DSM_PL_GET_OBJECT_NAME_LIST), 
                               DSM_EV_QUEUE , 
                               task_id, 
                               DSM_TASK, 
                               DSM_EV_GET_OBJECT_NAME_LIST, 
                               &ret_ev, 
                               &ret_payload, 
                               sizeof(DSM_PL_RETURN_GET_OBJECT_NAME_LIST),
					           OS_NO_TIMEOUT) == OK)
    {
        status = ret_payload.get_object_name_list_status;
    }
    else
    {
        status = DSM_INTERNAL_ERROR;
        DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_ENQ_OBJ_VER_ERROR);
    }
  
    return(status);
}


/****************************************************************************
 *
 *  Function Name : DSMScheduleObjectModules
 *  Description   : Posts an event to DSM task to schedule object modules   
 
 *  Parameters    : obj_name_list    output : response structure
 *                  no_of_objects  input : no of objects requested
 *  Changes       :
 *  Returns       :  DSM_STATUS  
 *
 ******************************************************************************/

DSM_STATUS DSMScheduleObjectModules(OBJ_NAME_LIST *obj_name_list,
                                    USHORT no_of_objects)
{
    DSM_STATUS status = DSM_UNSPECIFIED;
    DSM_PL_SCHEDULE_OBJECT_MODULES payload;
    DSM_PL_RETURN_SCHEDULE_OBJECT_MODULES ret_payload;
    ULONG ret_ev;
    UBYTE task_id;
  
    /*The enquiry must be performed by the DSM task so as to protect dsmcc internal data, this function 
      may be called by a number of DSMCC clients.*/
    /*Consequently we post details of enquiry to DSM task and then pend on semaphore. Once the 
      enquiry is complete, the DSM task posts the semaphore which allows this function call to then return*/
       
    task_id = OSGetTaskID();
  
    payload.no_of_objects = no_of_objects;
    payload.obj_name_list = obj_name_list;
    payload.enquirers_task_id = task_id;
    
    if(OSQEasyPostSyncTimeout(&payload, 
                               sizeof(DSM_PL_SCHEDULE_OBJECT_MODULES), 
                               DSM_EV_QUEUE , 
                               task_id, 
                               DSM_TASK, 
                               DSM_EV_SCHEDULE_OBJECT_MODULES, 
                               &ret_ev, 
                               &ret_payload, 
                               sizeof(DSM_PL_RETURN_SCHEDULE_OBJECT_MODULES),
					           OS_NO_TIMEOUT) == OK)
    {
        status = ret_payload.schedule_object_modules_status;
    }
    else
    {
        status = DSM_INTERNAL_ERROR;
        DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_ENQ_OBJ_VER_ERROR);
    }
  
    return(status);
}


 /*******************************************************************************
 *
 *  Function Name : DSMCancelDsmccObjectAcquisition
 *  Description   : OFS request for cancellation of object acquisition
 *
 *  Parameters      object_tag - unique object identifier
 *  Changes       : 
 *  Returns       : OK, OS error
 *    
 ******************************************************************************/
DSM_STATUS DSMCancelDsmccObjectAcquisition(OBJ_TAG object_tag)
{
  DSM_STATUS status = DSM_OK;
  DSM_PL_DELETE_OBJECT payload;

  payload.object_tag = object_tag;

  if(OSQEasyPost (&payload, 
                  sizeof(DSM_PL_DELETE_OBJECT), 
                  DSM_EV_QUEUE, 
                  OSGetTaskID(), 
                  DSM_TASK, 
                  DSM_EV_DELETE_OBJECT) != OK)
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_DELETE_ERROR);
    status = DSM_UNSPECIFIED;
  }
                        
  return (status);
}


 /*******************************************************************************
 *
 *  Function Name : DSMReadDsmccObject
 *  Description   : OFS request for DSMCC object
 *
 *  Parameters      buffer          - ptr to beginning of object buffer
 *                  buffer_size     - size of the buffer
 *                  object_tag      - unique object identifier
 *
 *  Changes       : 
 *  Returns       : DSM_STATUS
 *    
 ******************************************************************************/
DSM_STATUS DSMReadDsmccObject(OBJ_TAG object_tag, UBYTE *buffer, ULONG buffer_size)
{
  DSM_STATUS status = DSM_UNSPECIFIED;
  DSM_PL_READ_OBJECT payload;
  DSM_PL_RETURN_READ_COMPLETE ret_payload;
  ULONG ret_ev;
  UBYTE task_id;

  /*The read must be performed by the DSM task so as to protect dsmcc internal data, this function 
    may be called by a number of DSMCC clients.*/
  /*Consequently we post details of read to DSM task and then pend on semaphore. Once the 
    read is complete, the DSM task posts the semaphore which allows this function call to then return*/
  /*NOTE: Read status passed back in return payload.*/  
     
  task_id = OSGetTaskID();
  payload.object_tag = object_tag;
  payload.buffer = buffer;
  payload.buffer_size = buffer_size;  
  payload.readers_task_id = task_id;

  /* At this point the read will now be complete and its status in ret_payload.read_status*/
  if(OSQEasyPostSync(&payload, 
                     sizeof(DSM_PL_READ_OBJECT), 
                     DSM_EV_QUEUE , 
                     task_id, 
                     DSM_TASK, 
                     DSM_EV_READ_OBJECT, 
                     &ret_ev, 
                     &ret_payload, 
                     sizeof(DSM_PL_RETURN_READ_COMPLETE)) == OK)
  {
    status = ret_payload.read_status;
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_READ_ERROR);
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : DSMEnquireDsmccObjectVersion
 *  Description   : OFS enquiry for object version
 *
 *  Parameters      object_name     name of object
 *                  p_version       version to be set
 *
 *  Changes       : 
 *  Returns       : DSM_STATUS
 *    
 ******************************************************************************/
DSM_STATUS DSMEnquireDsmccObjectVersion(UBYTE *object_name, UBYTE object_name_len, UBYTE *p_version)
{
  DSM_STATUS status = DSM_UNSPECIFIED;
  DSM_PL_ENQUIRE_OBJECT_VERSION payload;
  DSM_PL_RETURN_ENQUIRE_OBJECT_VERSION ret_payload;
  ULONG ret_ev;
  UBYTE task_id;

  /*The enquiry must be performed by the DSM task so as to protect dsmcc internal data, this function 
    may be called by a number of DSMCC clients.*/
  /*Consequently we post details of enquiry to DSM task and then pend on semaphore. Once the 
    enquiry is complete, the DSM task posts the semaphore which allows this function call to then return*/
     
  task_id = OSGetTaskID();
  payload.object_name = object_name;
  payload.object_name_len = object_name_len;
  payload.p_version = p_version;
  payload.enquirers_task_id = task_id;
  
  /* At this point the enquiry will now be complete and its status in ret_payload.read_status*/
  if(OSQEasyPostSync(&payload, 
                     sizeof(DSM_PL_ENQUIRE_OBJECT_VERSION), 
                     DSM_EV_QUEUE , 
                     task_id, 
                     DSM_TASK, 
                     DSM_EV_ENQUIRE_OBJECT_VERSION, 
                     &ret_ev, 
                     &ret_payload, 
                     sizeof(DSM_PL_RETURN_ENQUIRE_OBJECT_VERSION)) == OK)
  {
    status = ret_payload.enquire_status;
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_ENQ_OBJ_VER_ERROR);
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : DSMReadDsmccStartUrl
 *  Description   : OFS enquiry to read from 
 *
 *  Parameters    : ULONG carsouel_id     Carousel id
 *                : UBYTE *ptr            Where to copy URL
 *                : UBYTE ptr_len         length of buffer at ptr
 *
 *  Returns       : DSM_STATUS
 *    
 ******************************************************************************/
DSM_STATUS DSMReadDsmccStartUrl(ULONG carousel_id, UBYTE *ptr, UBYTE ptr_len)
{
  DSM_STATUS status = DSM_UNSPECIFIED;
  DSM_PL_READ_START_URL payload;
  DSM_PL_RETURN_READ_START_URL ret_payload;
  ULONG ret_ev;
  UBYTE task_id;

  /*The enquiry must be performed by the DSM task so as to protect dsmcc internal data, this function 
    may be called by a number of DSMCC clients.*/
  /*Consequently we post details of enquiry to DSM task and then pend on semaphore. Once the 
    enquiry is complete, the DSM task posts the semaphore which allows this function call to then return*/
     
  task_id = OSGetTaskID();
  payload.carousel_id = carousel_id;
  payload.ptr = ptr;
  payload.ptr_len = ptr_len;
  
  /* At this point the enquiry will now be complete and its status in ret_payload.read_status*/
  if(OSQEasyPostSync(&payload, 
                     sizeof(DSM_PL_READ_START_URL), 
                     DSM_EV_QUEUE , 
                     task_id, 
                     DSM_TASK, 
                     DSM_EV_READ_START_URL, 
                     &ret_ev, 
                     &ret_payload, 
                     sizeof(DSM_PL_RETURN_READ_START_URL)) == OK)
  {
    status = ret_payload.read_status;
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_READ_START_URL);
  }
  
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : DSMReadDsmccAtvefTriggerPayload
 *  Description   : OFS enquiry for trigger payload
 *
 *  Parameters    : TAG tag
 *                : UBYTE *pld
 *                : UBYTE ptr_len
 *
 *  Changes       : 
 *  Returns       : DSM_STATUS
 *    
 ******************************************************************************/
DSM_STATUS DSMReadDsmccAtvefTriggerPayload(TAG tag, UBYTE *pld, UBYTE ptr_len)
{
    DSM_STATUS status = DSM_UNABLE_TO_ACCESS_DATA;

    if(TRGReadAtvefTriggerPayload((ULONG)tag, pld, ptr_len) == OK)
    {
        status = DSM_OK;
    }

    return(status);
}



