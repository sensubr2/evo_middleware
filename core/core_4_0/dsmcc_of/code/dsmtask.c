/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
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
*  File Name           :    dsmtask.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    DSMCC event handling
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.14  $$Author:   anuk  $$Date:   Mar 28 2007 19:19:56  $
*
******************************************************************************/
    
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"

/*HDI includes*/
#include "hditype.h"

#include "apiofs.h"
#include "cmi_cmm.h"
#include "ucos.h"
#include "coretask.h"
#include "dsmtask.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "dsm_ofs.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsmccdbm_of.h"
#include "dsm_err.h"
#include "dsmnavi.h"
#include "dsmnvint.h"
#include "dsmtreg.h"
#include "dsmmcm.h"

#ifdef DEBUG_STRINGS_TO_RS232
#include "hditype.h"
#include "hdirs232.h"
#endif /*DEBUG_STRINGS_TO_RS232*/

#include "apirtc.h"
#include "rtc.h"

/*DSMCC event queue*/
OS_EVENT *DSM_EV_QUEUE;

/*Global indicating number of unrecoverable errors per service/update*/
static UBYTE f_recovery_attempts = 0;
static BOOLEAN f_unrecoverable_error = FALSE;


/*ULive01507218*/
#ifdef CONTINUOUS_MONITOR_DSMCC
#define DSMCC_RESCHEDULE_TIME (60 * TIMER_TICKS_PER_SEC) /* 1 min in timer ticks*/

/*to hold the last dsmcc error code*/
static USHORT f_dsmcc_error_code = 0x00; 
static ULONG f_dsmcc_timer_id = INVALID_TIMER_ID;

static BOOLEAN CheckIfDSMCCToBePutInMonitormode(void);
static void StartDSMCCMonitorTimer(void);
static void ActionDSMCCMonitorTimerExpired(void);

#endif

/*Function Prototypes*/
static void ActionEnableDsmcc(DSM_PL_ENABLE_DSMCC_CAROUSEL* payload);
static void ActionNewDsmccMsg(DSM_PL_NEW_DSMCC_MSG* payload);
static void ActionDsmccTimeoutMsg(DSM_PL_DSMCC_TIMEOUT_MSG* payload);
static void ActionDisableDsmcc(void);
static void ActionDsmccAcquireObjectRequest(DSM_PL_ACQUIRE_OBJECT* payload);
static void ActionDsmccDeleteObjectRequest(DSM_PL_DELETE_OBJECT* payload);
static void ActionDsmccReadObject(DSM_PL_READ_OBJECT* payload, OS_EVENT *readers_queue, USHORT mailbox_count);
static void ActionDsmccEnquireObjectVersion(DSM_PL_ENQUIRE_OBJECT_VERSION *payload, OS_EVENT *readers_queue, USHORT mailbox_count);
static void ActionEnableAtvefTriggers(DSM_PL_ENABLE_TRIGGER_HANDLER *payload);
static void ActionDisableAtvefTriggers(void);
static void ActionDsmccStartUrl(DSM_PL_READ_START_URL *payload, OS_EVENT *readers_queue, USHORT mailbox_count);
static void ActionDsmccGetObjectNameList(DSM_PL_GET_OBJECT_NAME_LIST* payload, OS_EVENT *readers_queue, USHORT mailbox_count);
static void ActionLowSectionMemory(void);
static void HandleErrorFlag(void);
static void ActionDSMCCObjectTimerExpired(EV_PL_TIMER_TIMEOUT *payload);
static void ActionDSMCCSRGObjectTimerExpired(EV_PL_TIMER_TIMEOUT *payload);

#ifdef DEBUG_STRINGS_TO_RS232
void SendRs232Info(UBYTE *info_string);
#endif /*DEBUG_STRINGS_TO_RS232*/

/****************************************************************************
 *
 *  Function Name : DsmTask
 *  Description   : 
 *
 *  Input Params  : payload 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void DsmccTask(void *data)
{
  OSMsg *msg;
  UBYTE err;
  ULONG event;
  void *payload;
    
  /*Wait for the task syncronisation semaphore */
  OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

  /*Initiate Message Cache Manager and Navigator*/
  MCMInit(); 
  NAVInit();

  /*Now return the semaphore back to the system */
  OSSemPost(task_sync_sem);

  for(;;)
  {
    /*Wait to extract an event from the dsmcc engine queue */
    msg = OSQPend(DSM_EV_QUEUE, OS_NO_TIMEOUT, &err);

    event = msg->msg_ev;
    payload = msg->msg_pl;
         
    switch (event)
    {
      /*A DSMCC data component found on newly selected service (SVMON)*/
      case DSM_EV_ENABLE_DSMCC_CAROUSEL:
        ActionEnableDsmcc((DSM_PL_ENABLE_DSMCC_CAROUSEL*) payload);
        break;

      /*A Trigger component found on newly selected service (SVMON)*/
      case DSM_EV_ENABLE_TRIGGER_HANDLER:
        ActionEnableAtvefTriggers((DSM_PL_ENABLE_TRIGGER_HANDLER*) payload);
        break;

      /*No DSMCC data component found on newly selected service (SVMON)*/
      case DSM_EV_DISABLE_DSMCC_CAROUSEL:
        ActionDisableDsmcc();
        break;

      /*No Trigger component found on newly selected service (SVMON)*/
      case DSM_EV_DISABLE_TRIGGER_HANDLER:  
        ActionDisableAtvefTriggers();
        break;

      /*A DSMCC Messsage has been acquired (DBMAN)*/        
      case DSM_EV_NEW_DSMCC_MSG:
        ActionNewDsmccMsg((DSM_PL_NEW_DSMCC_MSG*) payload);
        break;

      /*A DSMCC Message timed out before acquisition (DBMAN)*/
      case DSM_EV_DSMCC_TIMEOUT_MSG:
        ActionDsmccTimeoutMsg((DSM_PL_DSMCC_TIMEOUT_MSG*) payload);
        break;

      /*A request for a dsmcc object acquisition has been received (APP/OFS)*/
      case DSM_EV_ACQUIRE_OBJECT:
        ActionDsmccAcquireObjectRequest((DSM_PL_ACQUIRE_OBJECT*) payload);
        break;

      /*A request for a dsmcc object deletion has been received (APP/OFS)*/
      case DSM_EV_DELETE_OBJECT:
        ActionDsmccDeleteObjectRequest((DSM_PL_DELETE_OBJECT*) payload);
        break;

      /*A request for a dsmcc object read has been received (APP/OFS)*/
      case DSM_EV_READ_OBJECT:
        ActionDsmccReadObject((DSM_PL_READ_OBJECT*) payload, msg->mailbox, msg->mb_count);
        break;

      /*An enquiry for a dsmcc object version has been received (APP/OFS)*/
      case DSM_EV_ENQUIRE_OBJECT_VERSION:
        ActionDsmccEnquireObjectVersion((DSM_PL_ENQUIRE_OBJECT_VERSION*) payload, msg->mailbox, msg->mb_count);
        break;

      /*An enquiry for a dsmcc read of the start url has been received (APP/OFS)*/
      case DSM_EV_READ_START_URL:
        ActionDsmccStartUrl((DSM_PL_READ_START_URL*) payload, msg->mailbox, msg->mb_count);
        break;

      /* CQ 1727069 : If section memory is low */
      case DSM_EV_LOW_SECTION_MEMORY:
        ActionLowSectionMemory();
        break;

      case DSM_EV_GET_OBJECT_NAME_LIST:
        ActionDsmccGetObjectNameList((DSM_PL_GET_OBJECT_NAME_LIST*) payload, msg->mailbox, msg->mb_count);
        break;

#ifdef CONTINUOUS_MONITOR_DSMCC        
      case DSM_EV_DSMCC_MONITOR_TIMER_EXPIRED:        
        ActionDSMCCMonitorTimerExpired();
        break;
#endif

      case DSM_EV_DSMCC_OBJECT_TIMER_EXPIRED:
        ActionDSMCCObjectTimerExpired((EV_PL_TIMER_TIMEOUT*)payload);
        break;

      case DSM_EV_DSMCC_SRG_OBJECT_TIMER_EXPIRED:
        ActionDSMCCSRGObjectTimerExpired((EV_PL_TIMER_TIMEOUT*)payload);
        break;
        
      default:
        DSMError(DSM_RECOVERABLE_ERROR | GEN_UNHANDLED_OS_MSG_RECEIVED);
        break;
    }

    /*If we experienced an unrecoverable error while processing then handle now*/
    if(f_unrecoverable_error == TRUE)
    {
      HandleErrorFlag();
      f_unrecoverable_error = FALSE;
    }

    /*Free the OS msg buffer*/
    OSFreeMsgBuffer(msg);
  } 
}


/****************************************************************************
 *
 *  Function Name : ActionLowSectionMemory
 *  Description   : DSMCC module will flush any of the module to collect the 
 *                  new arrived DSMCC request whenever no section memory is occured
 *
 *  Input Params  : void
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/
static void ActionLowSectionMemory(void)
{
#ifdef CORE_DSMCC_OPEN_FILTER
    if(MCMDiscardOldModuleFromCache(0, 0, TRUE) != OK)
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | GEN_LOW_SECTION_MEMORY);
    }
    else
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_LOW_SECTION_MEMORY);
    }
#else
    DSMError(DSM_UNRECOVERABLE_ERROR | GEN_LOW_SECTION_MEMORY);
#endif /* CORE_DSMCC_OPEN_FILTER */
}


/****************************************************************************
 *
 *  Function Name : ActionDsmccGetObjectNameList
 *  Description   : Handle Gets the list of object names and/or the no of objects
 *
 *  Input Params  : payload
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *
 ******************************************************************************/

static void ActionDsmccGetObjectNameList(DSM_PL_GET_OBJECT_NAME_LIST* payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
    DSM_PL_RETURN_GET_OBJECT_NAME_LIST ret_payload;
  
    ret_payload.get_object_name_list_status = NAVGetSRGObjectNameList(payload->carousel_id_tag, 
                                                                      payload->no_of_objects, 
                                                                      payload->object_request, 
                                                                      payload->count_only_flag, 
                                                                      payload->obj_name_list);
  
    /*Once get object list is complete, suspend this the DSM task and resume task
      calling DSMGetObjectNameList(). Also send back status */
  
    if(OSSyncResponse(&ret_payload,
                      sizeof(DSM_PL_RETURN_GET_OBJECT_NAME_LIST),
                      readers_queue,
                      DSM_TASK,
                      payload->enquirers_task_id,
                      DSM_EV_RETURN_GET_OBJECT_NAME_LIST,
                      mailbox_count) != OK )
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_OS_SYNC_READ_ERROR);
    }
  
}

/****************************************************************************
 *
 *  Function Name : ActionEnableDsmcc
 *  Description   : Handle for msg indicating DSMCC component available
 *
 *  Input Params  : payload
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionEnableDsmcc(DSM_PL_ENABLE_DSMCC_CAROUSEL* payload)
{
#ifdef DSM_INFO_DEBUG_STRINGS
    DSMInfo((UBYTE*)"Engine enabled");
#endif

    /*Tell navigatior that DSMCC component found on this service*/
    NAVEnableDsmccEngine(payload);
}


/****************************************************************************
 *
 *  Function Name : ActionDisableDsmcc
 *  Description   : Handle for msg indicating DSMCC component now not available
 *
 *  Input Params  : payload 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDisableDsmcc(void)
{
#ifdef DSM_INFO_DEBUG_STRINGS
    DSMInfo((UBYTE*)"Engine disabled");
#endif

  /*Tell navigator to disable DSMCC engine*/
    NAVDisableDsmccEngine(SEMI_FLUSH); /*maintain module cache*/
}

/****************************************************************************
 *
 *  Function Name : ActionNewDsmccMsg
 *  Description   : Handle for msg indicating requested DSMCC message now 
 *                  acquired
 *
 *  Input Params  : payload 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionNewDsmccMsg(DSM_PL_NEW_DSMCC_MSG* payload)
{
    /*Determine what type of message was acquired*/
    switch(payload->dsmcc_msg_type)
    {
        case DOWNLOAD_CONTROL_MSG:

            /*Inform MCM and then Navigator that a DSI/DII has been acquired*/
            if((payload->identity == DSI_TABLE_ID_EXT_0)||
               (payload->identity == DSI_TABLE_ID_EXT_1)  )
            {   
#ifdef DSM_INFO_DEBUG_STRINGS
                {
                    UBYTE temp[30];
                    sprintf((char*)temp, "DSI %u acquired", payload->identity); 
                    DSMInfo(temp);
                }        
#endif
                if(MCMDsiAcquired(payload)==OK)/*Update cache records*/
                {
                    NAVDsiAcquired(payload);  /*Navigate to next msg required*/
                }
            }
            else
            {
#ifdef DSM_INFO_DEBUG_STRINGS
                {
                    UBYTE temp[30];
                    sprintf((char*)temp, "DII %u acquired", payload->identity); 
                    DSMInfo(temp);
                }        
#endif
                if(MCMDiiAcquired(payload)==OK)  /*Update cache records*/
                {
                    NAVDiiAcquired(payload);  /*Navigate to next msg required*/
                }
            }
        break;

        case DOWNLOAD_DATA_BLOCK_MSG:

#ifdef DSM_INFO_DEBUG_STRINGS
        {
            UBYTE temp[30];
            sprintf((char*)temp, "Module %u acquired", payload->identity); 
            DSMInfo(temp);
        }        
#endif

        /*Inform MCM and then Navigator that a module has been acquired*/
        if(MCMModAcquired(payload)==OK)      /*Update cache records*/
        {
            NAVModAcquired(payload);      /*Navigate to next msg required*/
        }
        break;

        case NDS_TRIGGER_MSG:

#ifdef DSM_INFO_DEBUG_STRINGS
        DSMInfo((UBYTE*)"Trigger Table acquired");
#endif
        /*Inform Trigger Handler that a trigger has been acquired*/
        TRGNdsTriggerTableAcquired(payload);
        break;

        /*Unhandled msg*/
        default:
            DSMError(DSM_RECOVERABLE_ERROR | GEN_UNHANDLED_OS_MSG_RECEIVED);
        break;
    }
}

/****************************************************************************
 *
 *  Function Name : ActionDsmccTimeoutMsg
 *  Description   : Handle for msg indicating DSMCC message acquisistion timed 
 *                  out
 *
 *  Input Params  : payload 
 *  Output Params : nil
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccTimeoutMsg(DSM_PL_DSMCC_TIMEOUT_MSG* payload)
{
    /*Determine what type of message timed out*/
    switch(payload->dsmcc_msg_type)
    {
        case DOWNLOAD_CONTROL_MSG:
        {
            /*Inform MCM and then Navigator that a DSI/DII has timed out*/
            if((payload->identity == DSI_TABLE_ID_EXT_0)||
               (payload->identity == DSI_TABLE_ID_EXT_1)  )
            {   
                MCMDsiTimedOut(payload);  /*Update cache records*/
                NAVDsiTimedOut(payload);  /*Navigate to next msg required*/
            }
            else
            {
                MCMDiiTimedOut(payload);  /*Update cache records*/
                NAVDiiTimedOut(payload);  /*Navigate to next msg required*/
            }
            break;
        }
        case DOWNLOAD_DATA_BLOCK_MSG:
        {
            /*Inform MCM and then Navigator that a module has been acquired*/
            MCMModTimedOut(payload);      /*Update cache records*/
            NAVModTimedOut(payload);      /*Navigate to next msg required*/
            break;
        }

        case NDS_TRIGGER_MSG:
        {
            DSMError(DSM_RECOVERABLE_ERROR | TRG_TIMEOUT);
            break;
        }

        /*Unhandled msg*/
        default:
        {
            DSMError(DSM_RECOVERABLE_ERROR | GEN_UNHANDLED_OS_MSG_RECEIVED);
            break;
        }
    }
}

/****************************************************************************
 *
 *  Function Name : ActionDsmccAcquireObjectRequest
 *  Description   : Handle request for dsmcc object acq from OFS/APP
 *
 *  Input Params  : payload
 *  Output Params : nill
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccAcquireObjectRequest(DSM_PL_ACQUIRE_OBJECT* payload)
{
    DSM_STATUS status = DSM_UNSPECIFIED;
    DSMCC_OBJECT_REF *p_obj_ref = NULL;
    OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED ofs_payload;

    if(payload->object_name_tag != NULL) 
    {
        /*Create an object ref*/
        if(NAVCreateLinkedObjRef(&p_obj_ref)==OK)
        {
            /*Save OBJ_TAG supplied by OFS, object name MEMORY_TAG and length*/ 
            p_obj_ref->object_tag = payload->object_tag;
            p_obj_ref->object_name_tag = payload->object_name_tag;
            p_obj_ref->object_name_len = payload->object_name_len;
            p_obj_ref->resolved_path   = 0;

            status = NAVRequestObject(p_obj_ref);

        }
        else /*Error : Failed to create dynamic object ref*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | NAV_CREATE_OBJECT_REF_FAILURE);
        }
    }

    if(status != DSM_OK)
    {
        /*Delete the object ref if created*/
        if(p_obj_ref != NULL)
        {
            NAVDeleteLinkedObjRef(p_obj_ref); /*Ignore return, we already have a problem!*/
        }

        /*Notify the OFS of the failure*/    
        ofs_payload.object_tag = payload->object_tag;
        ofs_payload.status = status;
        PostMsgToOfs(OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED, &ofs_payload, sizeof(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED));
    }
}

/****************************************************************************
 *
 *  Function Name : ActionDsmccDeleteObjectRequest
 *  Description   : Handle request for dsmcc object deletion from OFS/APP
 *
 *  Input Params  : payload
 *  Output Params : nill
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccDeleteObjectRequest(DSM_PL_DELETE_OBJECT* payload)
{
    NAVCancelObjectAcquisition(payload->object_tag);
}


/****************************************************************************
 *
 *  Function Name : ActionDsmccReadObject
 *  Description   : Handle read of dsmcc object
 *
 *  Input Params  : payload
 *  Output Params : nill
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccReadObject(DSM_PL_READ_OBJECT *payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
    DSM_PL_RETURN_READ_COMPLETE ret_payload;

    ret_payload.read_status = NAVReadDsmccObject(payload->object_tag, 
                                                 payload->buffer, 
                                                 payload->buffer_size);

    /*Once read is complete, suspend this the DSM task and resume task
    calling DSMReadDsmccObject(). Also send back status of read*/

    if(OSSyncResponse(&ret_payload,
                      sizeof(DSM_PL_RETURN_READ_COMPLETE),
                      readers_queue,
                      DSM_TASK,
                      payload->readers_task_id,
                      DSM_EV_RETURN_READ_COMPLETE,
                      mailbox_count) != OK )
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_OS_SYNC_READ_ERROR);
    }
}


/****************************************************************************
 *
 *  Function Name : ActionDsmccEnquireObjectVersion
 *  Description   : Handle enquiry for dsmcc object version
 *
 *  Input Params  : payload
 *  Output Params : nill
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccEnquireObjectVersion(DSM_PL_ENQUIRE_OBJECT_VERSION *payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
    DSM_PL_RETURN_ENQUIRE_OBJECT_VERSION ret_payload;

    ret_payload.enquire_status = NAVEnquireDsmccObjectVersion(payload->object_name, 
                                                              payload->object_name_len, 
                                                              payload->p_version);

    /*Once enquiry is complete, suspend this the DSM task and resume task
    calling DSMEnquireObjectVersion(). Also send back status of enquiry*/

    if(OSSyncResponse(&ret_payload,
                      sizeof(DSM_PL_RETURN_ENQUIRE_OBJECT_VERSION),
                      readers_queue,
                      DSM_TASK,
                      payload->enquirers_task_id,
                      DSM_EV_RET_ENQ_OBJ_VER_COMPLETE,
                      mailbox_count) != OK )
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_OS_SYNC_VER_ENQ_ERROR);
    }
}


/****************************************************************************
 *
 *  Function Name : ActionDsmccStartUrl
 *  Description   : Handle enquiry for request for dsmcc strt url
 *
 *  Input Params  : payload
 *  Output Params : nill
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void ActionDsmccStartUrl(DSM_PL_READ_START_URL *payload, OS_EVENT *readers_queue, USHORT mailbox_count)
{
    DSM_PL_RETURN_READ_START_URL ret_payload;

    ret_payload.read_status = NAVReadStartUrl(payload->carousel_id, 
                                              payload->ptr, 
                                              payload->ptr_len);

    /*Once enquiry is complete, suspend this the DSM task and resume task
    calling DSMReadStartUrl(). Also send back status of enquiry*/

    if(OSSyncResponse(&ret_payload,
                      sizeof(DSM_PL_RETURN_READ_START_URL),
                      readers_queue,
                      DSM_TASK,
                      payload->readers_task_id,
                      DSM_EV_RET_READ_START_URL,
                      mailbox_count) != OK )
    {
        DSMError(DSM_RECOVERABLE_ERROR | GEN_OS_SYNC_START_URL_READ_ERROR);
    }
}


/****************************************************************************
 *
 *  Function Name : ActionEnableAtvefTriggers
 *  Description   : Reset recovery attempts counter.
 *
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
static void ActionEnableAtvefTriggers(DSM_PL_ENABLE_TRIGGER_HANDLER *payload)
{
#ifdef DSM_INFO_DEBUG_STRINGS
    DSMInfo((UBYTE*)"Triggers enabled");
#endif

    TRGEnableAtvefTriggers(payload);
}

/****************************************************************************
 *
 *  Function Name : ActionDisableAtvefTriggers
 *  Description   : Reset recovery attempts counter.
 *
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
static void ActionDisableAtvefTriggers(void)
{
#ifdef DSM_INFO_DEBUG_STRINGS
    DSMInfo((UBYTE*)"Triggers disabled");
#endif

    TRGDisableAtvefTriggers();
}


/****************************************************************************
 *
 *  Function Name : PostMsgToOfs
 *  Description   : Post msg to OFS
 *
 *  Input Params  : event     event to send to OFS
 *                  payload   payload to send to OFS
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void PostMsgToOfs(ULONG msg_ev, void *payload, UBYTE payload_size)
{
    if(OSQEasyPost (payload, payload_size, OFS_EV_QUEUE, DSM_TASK, OFS_TASK, msg_ev) != OK)
    {
        DSMError(DSM_RECOVERABLE_ERROR|GEN_OS_POST_TO_OFS_ERROR);
    }
}

/****************************************************************************
 *
 *  Function Name : ResetRecoveryAttempts
 *  Description   : Reset recovery attempts counter.
 *
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ResetRecoveryAttempts(void)
{
    f_recovery_attempts = 0;
}


/****************************************************************************
 *
 *  Function Name : DSMError
 *  Description   : Handler for all (un)recoverable errors 
 *                  NOTE: we can only UNRECOVERABLE handle errors that are 
 *                  experienced within the DSMCC thread!!
 *
 *  Input Params  :
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void DSMError(USHORT error_code)
{
    UBYTE debug_string[MAX_STRING_LENGTH];
    UBYTE temp[10];

#ifdef CONTINUOUS_MONITOR_DSMCC
    /*Assign the last dsmcc error code to the flag*/
    f_dsmcc_error_code = error_code;
#endif

    /*create an error string*/
    if((error_code & DSM_ERROR_LEVEL_MASK) == DSM_UNRECOVERABLE_ERROR)
    {
        sprintf((void*)debug_string, "DSM Error : Code ");
        sprintf((void*)temp, "%u", (error_code & DSM_ERROR_TYPE_MASK));
        strcat((void*)debug_string, (void*)temp);
    }
    else
    {
        sprintf((void*)debug_string, "DSM Warning : Code ");
        sprintf((void*)temp, "%u", (error_code & DSM_ERROR_TYPE_MASK));
        strcat((void*)debug_string, (void*)temp);
    }

    /*Output error if necessary*/
#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info(debug_string);
#endif 

   /*If error serious, set flag*/
    if((error_code & DSM_ERROR_LEVEL_MASK) == DSM_UNRECOVERABLE_ERROR)
    {
        f_unrecoverable_error = TRUE;
    }
}

/****************************************************************************
 *
 *  Function Name : HandleErrorFlag
 *  Description   : Handler if error flag has been set 
 *
 *  Input Params  :
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static void HandleErrorFlag(void)
{
    f_recovery_attempts++;

#ifdef CONTINUOUS_MONITOR_DSMCC        

    if(CheckIfDSMCCToBePutInMonitormode() == TRUE)
    {
        StartDSMCCMonitorTimer();
    }
    else
#endif    
    {
        if(f_recovery_attempts < MAX_RECOVERY_ATTEMPTS)
        {
            /*Restart navigation on this service*/
            NAVRestartDsmccEngine(FULL_FLUSH); /*clear all module cache*/
        }
        else
        {
            /*for PHASE 2 : Notify APP that no DSMCC can be started up on this service*/
            /*Close down navigation*/
            NAVDisableDsmccEngine(FULL_FLUSH); /*clear all module cache*/
        }
    }
}

/****************************************************************************
 *
 *  Function Name : ActionDSMCCObjectTimerExpired
 *  Description   : 
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : f_dsmcc_timer_id
 *  Returns       : None
 *
 ******************************************************************************/
static void ActionDSMCCObjectTimerExpired(EV_PL_TIMER_TIMEOUT *payload)
{
    MCMObjectTimerExpired(payload->TimerId);
}

/****************************************************************************
 *
 *  Function Name : ActionDSMCCSRGObjectTimerExpired
 *  Description   : 
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : f_dsmcc_timer_id
 *  Returns       : None
 *
 ******************************************************************************/
static void ActionDSMCCSRGObjectTimerExpired(EV_PL_TIMER_TIMEOUT *payload)
{
    MCMSRGObjectAcqTimerExpired(payload->TimerId);
}


#ifdef CONTINUOUS_MONITOR_DSMCC        
/****************************************************************************
 *
 *  Function Name : ActionDSMCCMonitorTimerExpired
 *  Description   : This fucntion perfroms the action when the DSMCC monitor timer expires.
 *              Action requires restarting the DSMCC engine adn checking if the DSMCC
 *              data is availabe on the air.
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : f_dsmcc_timer_id
 *  Returns       : None
 *    
 ******************************************************************************/
static void ActionDSMCCMonitorTimerExpired(void)
{
    /*on continious DSMCC monitering restart the DSMCC engine after a timeout of 1 min */  
    f_dsmcc_timer_id = INVALID_TIMER_ID;
    NAVRestartDsmccEngine(FULL_FLUSH); /*clear all module cache*/
}

/****************************************************************************
 *
 *  Function Name : CheckIfDSMCCToBePutInMonitormode
 *  Description   : This fucntion checks if DSMCC table is now to be put in monitor mode.
 *              Monitor mode of DSMCC means that DSMCC data uis checked for availability 
 *              on air. if availabe, normal DSMCC state machine will start., otherwise, check 
 *              will be amde again after DSMCC_RESCHEDULE_TIME.
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : None
 *  Returns       : TRUE: if DSMCC is to be monitored, FALSE otehrwise.
 *    
 ******************************************************************************/
static BOOLEAN CheckIfDSMCCToBePutInMonitormode(void)
{
    BOOLEAN monitor_dsmcc = FALSE;

    /*to be put in monitor mode only for the case of DSI timeout*/
    if((f_recovery_attempts >= MAX_RECOVERY_ATTEMPTS) 
        && ((f_dsmcc_error_code & DSM_ERROR_TYPE_MASK) == NAV_DSI_TIMEOUT))
    {
        monitor_dsmcc = TRUE;
    }

    return monitor_dsmcc;
}

/****************************************************************************
 *
 *  Function Name : StartDSMCCMonitorTimer
 *  Description   : This function starts the DSMCC timer for monitoring the DSMCC data on
 *                      timer expiry.
 *  Input Params  : None
 *  Output Params : None
 *  Changes       : None
 *  Returns       : None.
 *    
 ******************************************************************************/
static void StartDSMCCMonitorTimer(void)
{
    UBYTE taskId;
    
    taskId = OSGetTaskID();

    /*Start monitor only if monitor is not already in progress*/
    if (f_dsmcc_timer_id == INVALID_TIMER_ID)
    {
        TimerSetTimerEx(
          &f_dsmcc_timer_id, 
          DSMCC_RESCHEDULE_TIME, 
          DSM_EV_QUEUE, 
          DSM_TASK, 
          taskId, 
          DSM_EV_DSMCC_MONITOR_TIMER_EXPIRED);
    }
}

#endif

/****************************************************************************
 *
 *  Function Name : DSMInfo
 *  Description   : Info string output
 *
 *  Input Params  :
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
#ifdef DSM_INFO_DEBUG_STRINGS
void DSMInfo(UBYTE *info_string)
{
    UBYTE debug_string[MAX_STRING_LENGTH];

    sprintf((void*)debug_string, "DSM Info : ");
    if(strlen((void*)info_string) < (MAX_STRING_LENGTH - 13))
        strcat((void*)debug_string, (void*)info_string);

#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info(debug_string);
#endif

}
#endif /*DSM_INFO_DEBUG_STRINGS*/

