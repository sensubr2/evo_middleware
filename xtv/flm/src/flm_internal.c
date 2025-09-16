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
*  Project Name            :    Progressive Download
*  Task/Module Name     :   FLM
*  File Name                 :    flm_internal.c
*  Author                     :    Srikanta Agrawala
*  Originated          :
*
*  Description         :    This file contains all the internal function of FLM.
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
* $Revision:   1.0  $$Author:   srikantaa  $$Date:   Aug 09 2012 13:42:42  $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "FLM.h"
#include "ip_defs.h"
#include "apirtc.h"
#include "flmint.h"
#include "apixdbg.h"

ULONG TaskFlmStack[MAX_FLM_STACK_SIZE / 4];
void *flm_queue[FLM_Q_SIZE];
OS_EVENT *FLM_EV_QUEUE;
FLM_SESSION flm_sessions[MAX_NUM_FLM_SESSIONS];
ULONG f_num_active_flm_sessions = 0;


#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif


static UBYTE *event_name[]=
{
    (UBYTE *)"FLM_EVENT_BASE"                    ,     
    (UBYTE *)"EV_FLM_OPEN"                       ,     
    (UBYTE *)"EV_FLM_SET_OPT"                    ,
    (UBYTE *)"EV_FLM_GET_OPT"                    ,
    (UBYTE *)"EV_FLM_READ_HEADER"                ,
    (UBYTE *)"EV_FLM_READ_DATA"                  ,
    (UBYTE *)"EV_FLM_SUSPEND"                    ,
    (UBYTE *)"EV_FLM_ABORT"                      ,
    (UBYTE *)"EV_FLM_CLOSE"                      ,
    (UBYTE *)"EV_FLM_REQUEST_ACK_NO_REPLY"       ,
    (UBYTE *)"EV_FLM_OBJECT_RESPONSE_RECEIVED"   ,
    (UBYTE *)"EV_FLM_OBJECT_HEADER_ACQUIRED"     ,
    (UBYTE *)"EV_FLM_CHUNK_ACQUIRED"             ,
    (UBYTE *)"EV_FLM_OBJECT_ACQUIRED"            ,
    (UBYTE *)"EV_FLM_OBJECT_NOT_ACQUIRED"        ,
    (UBYTE *)"EV_FLM_ACQUISITION_STOPPED"        ,
    (UBYTE *)"EV_FLM_OBJECT_CLOSE_SUCCESS"       ,
    (UBYTE *)"EV_FLM_READ_DATA_TIMEOUT"          ,
    (UBYTE *)"EV_FLM_READ_HEADER_TIMEOUT"        ,
    (UBYTE *)"EV_FLM_DOWNLOAD_SUSPEND"           ,    
    (UBYTE *)"EV_FLM_INVALID_EVENT"              ,              
};


UBYTE *EventName(ULONG event)
{
    return event_name[event-FLM_EVENT_BASE];     
}

/******************************************************************************************
*  Name         : HandleFLMOFSOpenError_readHeader()
*  Description  : Handles OFS Open error in Read header event in FLM task
*

*******************************************************************************************/
void Handle_ReadHeader_Error(FLM_SESSION  *flm_session_handle)
{
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                                                  0,
                                                                                  E_FLM_INTERNAL_ERROR);
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);
}
/********************************************************************************************
*  Name         : FlmTask()
*  Description  : Initializes the FLM component.
*

*********************************************************************************************/

void FlmTask(void *pdata)
{
  OSMsg *msg;
  UBYTE err;
  GENERIC_PAYLOAD *payload;

  /* to avoid compiler warnings */
  pdata = pdata;

  /* Wait for the task synchronisation semaphore */
  OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

  FLM_Init();

  /* Now return the semaphore back to the system */
  (void)OSSemPost(task_sync_sem);

  for(;;)
  {
    msg = OSQPend(FLM_EV_QUEUE, OS_NO_TIMEOUT, &err);

    payload = (GENERIC_PAYLOAD *)msg->msg_pl;

    payload->generic_event_handler((void *)payload);

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Got FLM event [%s] ",EventName(msg->msg_ev)));

    /*Free the OS msg buffer*/
    OSFreeMsgBuffer(msg);
  }
}


FLM_STATUS Post_To_FLM_Task(void * pload,ULONG pload_size,ULONG flm_event)
{
    FLM_STATUS flm_status = E_FLM_OK;
    
    if(OSQEasyPost(pload,
                    pload_size,
                    FLM_EV_QUEUE,
                    OSGetTaskID(),
                    FLM_TASK,
                    flm_event) != OS_NO_ERR)
                {
                    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
                             "ERROR - OSQEasyPost failed !!! "));
                             
                    flm_status = E_FLM_INTERNAL_ERROR;
                }
 
    return flm_status;

}


/*******************************************************************************
 *
 *  Function Name : InitialiseFlmSession
 *  Description   : Initialise the FLM_SESSION structure.
 *
 *  Parameters    : FLM_Handle  flm_handle.
 *
 *  Returns       :
 *
 ******************************************************************************/
void InitialiseFlmSession(FLM_Handle  flm_handle)
{
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)flm_handle;

    memset((void *)flm_handle, 0, sizeof(FLM_SESSION));
    flm_session_handle->network_opts.obj_timeout = 5000;
    flm_session_handle->object_opts.absolute_timer_id = API_TIMER_ID_INVALID;
}

/*******************************************************************************
 *
 *  Function Name : GetFreeFlmSessionHandle
 *  Description   : Returns an unallocated flm session handle from the handle
 *                  pool.
 *
 *  Parameters    : void.
 *
 *  Returns       : HANDLE
 *
 ******************************************************************************/
FLM_Handle GetFreeFlmSessionHandle(void)
{
    FLM_Handle  free_flm_handle = 0;
    ULONG i;

    for(i = 0; i < MAX_NUM_FLM_SESSIONS; i++)
    {
        if(FLM_IDLE == flm_sessions[i].flm_current_state)
        {
            free_flm_handle = (FLM_Handle)&flm_sessions[i];
            InitialiseFlmSession(free_flm_handle);
            flm_sessions[i].flm_current_state = FLM_IN_USE;
            flm_sessions[i].error_value = XSTATUS_IP_ERR_INTERNAL;
            f_num_active_flm_sessions++;
            break;
        }
    }

    if (0 == free_flm_handle)
    {
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"No free sessions available, returned NULL"));
    }
    else
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Handle [0x%x] returned ", free_flm_handle));
    }

    return free_flm_handle;
}

FLM_Handle GetSessionDetailsFromObjTag(OBJ_TAG  obj_tag)
{
    ULONG i = 0;
    FLM_Handle  flm_handle = 0;


    for(i = 0; i < MAX_NUM_FLM_SESSIONS; i++)
    {
        if(flm_sessions[i].flm_current_state != FLM_IDLE)
        {
            if(flm_sessions[i].object_opts.obj_tag == obj_tag)
            {
                flm_handle = (FLM_Handle)&flm_sessions[i];
                break;
            }
        }
    }

    if (0 == flm_handle)
    {
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR Handle not found, returned NULL "));
    }
    else
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Handle is [0x%x] for tag [0x%x]", flm_handle,obj_tag));
    }

    return flm_handle;
}

/*******************************************************************************
 *
 *  Function Name : IsValidFlmSession
 *  Description   : Checks if the supplied session handle is valid..
 *
 *  Parameters    : FLM_Handle  flm_handle.
 *
 *  Returns       : TRUE/FALSE - valid/invalid
 *
 ******************************************************************************/
BOOLEAN IsValidFlmSession(FLM_Handle  flm_handle)
{
    BOOLEAN valid = FALSE;
    ULONG i = 0;

    if(flm_handle != 0)
    {
        for(i = 0; i < MAX_NUM_FLM_SESSIONS; i++)
        {
            if(flm_handle == (ULONG)&flm_sessions[i])
            {
                  if(flm_sessions[i].flm_current_state != FLM_IDLE)
                    valid = TRUE;
            }
        }
    }
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Handle [0x%x] is %s ", flm_handle,
             valid == TRUE ?"Valid":"Invalid"));

    return valid;
}

/*******************************************************************************
 *
 *  Function Name : FreeFlmSessionHandle
 *  Description   : Free the supplied session handle and add it to the list of
 *                  free available handles.
 *
 *  Parameters    : FLM_Handle  flm_handle.
 *
 *  Returns       : VOID
 *
 ******************************************************************************/
void FreeFlmSessionHandle(FLM_Handle  flm_handle)
{
    ((FLM_SESSION *)flm_handle)->flm_current_state = FLM_IDLE;

    f_num_active_flm_sessions--;
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Handle given is [0x%x] and the number of active sessions are [%d]", 
             flm_handle, f_num_active_flm_sessions));
}





/*******************************************************************************
 *
 *  Function Name : GetFLMSessionByTimerId
 *  Description   : Get the flm session corresponding to the absolute timer id
 *
 *  Parameters    : USHORT TimerId  abosolute timer id.
 *
 *  Returns       : FLM_SESSION* :- valid point on success or NULL on failure
 *
 ******************************************************************************/
FLM_SESSION* GetFLMSessionByTimerId(ULONG TimerId)
{
    FLM_SESSION* flm_session = NULL;
    ULONG i = 0;
   
    if(TimerId != API_TIMER_ID_INVALID) /*do we need to increment number of timers in rtc.h ?*/
    {
        for(i = 0; i < MAX_NUM_FLM_SESSIONS; i++)
        {
            if(TimerId == flm_sessions[i].object_opts.absolute_timer_id)         
            {
                flm_session = &flm_sessions[i];
                break;
            }
        }
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"TimerId [%d] flm_session = 0X%x ", flm_session));

    return flm_session;

}
 /*******************************************************************************
 *
 *  Function Name : FLMReadDataTimeoutCB
 *  Description   : Timer callback for data acquisition
 *
 *  Parameters    : handle  :- timer handle
 *
 *  Returns     :void
 *
 ******************************************************************************/
 void FLMReadDataTimeoutCB (ULONG timer_id, TAG user_data)
 {
    PL_FLM_TIMEOUT pl_flm_timeout;

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "Called for Handle [%d]",timer_id));
             
    pl_flm_timeout.generic_event_handler    = Process_Ev_READ_DATA_TIMEOUT;
    pl_flm_timeout.TimerId                  = timer_id;
    
    /*post hanle to FLM task*/
    (void)Post_To_FLM_Task(&pl_flm_timeout,sizeof(pl_flm_timeout),EV_FLM_READ_DATA_TIMEOUT);          
 }
 /*******************************************************************************
 *
 *  Function Name : FLMReadHeaderTimeoutCB
 *  Description   : Timer callback for header
 *
 *  Parameters    : handle  :- timer handle
 *
 *  Returns     :void
 *
 ******************************************************************************/
 void FLMReadHeaderTimeoutCB (ULONG timer_id, TAG user_data)
 {
    PL_FLM_TIMEOUT pl_flm_timeout;

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "Alarm set with tag [%lu] expired",timer_id));

    pl_flm_timeout.generic_event_handler    = Process_Ev_READ_HEADER_TIMEOUT;            
    pl_flm_timeout.TimerId                  = timer_id;
    
    /*post hanle to FLM task*/
    (void)Post_To_FLM_Task(&pl_flm_timeout,sizeof(pl_flm_timeout),EV_FLM_READ_HEADER_TIMEOUT); 
    
 }
/*******************************************************************************
*
*  Function Name : IsTimerSet
*  Description   : checks if the timer ID a valid timer ID
*
*  Parameters    : timer_id  :- timer handle
*
*  Returns     :void
*
******************************************************************************/
BOOLEAN IsTimerSet(ULONG timer_id)
{
    if(timer_id == API_TIMER_ID_INVALID)
        return FALSE;
    else
        return TRUE;
}
/*******************************************************************************
 *
 *  Function Name : FLMSetAlarm
 *  Description   : Used to set the flm sessions absolute timer t
 *
 *  Parameters    : timer_id  :- timer handle
 *                        delay :- delay ticks 
 *                        alarm_cb :- Alarm callback when timer expires
 *  Returns       :void
 *
 ******************************************************************************/
void FLMSetAlarm(ULONG *timer_id ,ULONG delay, API_TIMER_CALLBACK timer_cb)
{
    if( (FALSE == IsTimerSet(*timer_id)) && (delay > 0) )
    {
        (void)APISetTimerCallback(delay,NULL,timer_cb,timer_id);    
    }

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "FLMSetAlarm timer_id [%lu] , delay [%lu] ",*timer_id,delay));    
}
/*******************************************************************************
 *
 *  Function Name : FLMCancelAlarm
 *  Description   : Used to cancel the flm sessions absolute timer that is set
 *
 *  Parameters    : timer_id  :- timer handle
 *  Returns       :void
 *
 ******************************************************************************/
void FLMCancelAlarm(ULONG timer_id)
{
    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "Timer_id [%lu] ",timer_id));        
    
    if(timer_id != API_TIMER_ID_INVALID)
    {
        (void)APIClearTimerCallback(timer_id);
    }
}
/*******************************************************************************
 *
 *  Function Name : IsReadTimeoutSet
 *  Description   : Checks if the timeout is already set for the FLM session
 *
 *  Parameters    : flm_optlist  :- FLM option list given by client
 *  Returns       :void
 *
 ******************************************************************************/
BOOLEAN IsReadTimeoutSet(FLM_OPTION_VALUE_LIST* flm_optlist) 
{
    BOOLEAN ret = FALSE;
    UBYTE counter = 0;
    
    for (counter = 0; counter < (flm_optlist->count); counter++)
    {
        if (E_FLM_OPT_OBJ_ACQ_TIMEOUT == flm_optlist->optValues[counter].opt)
        {
            ret = TRUE;
            break;
        }
    }

    return ret;
}

/*******************************************************************************
*  Description  : prints the log in the given format, according to it's severity
*
*  @param[in]   level       severity of the FLM log.
*  @param[in]   Filename    file name of the log.
*  @param[in]   nLine       line number in the file
*  @param[in]   fun_name    function name
*  @param[in]   msg         actual debug message.
*
*  @return      None.
****************************************************************************************/
void FLM_Log(FLM_LOG_LEVEL level,const char* Filename, long nLine, const char * fun_name, const char *msg, ...)
{
    /* The function MWServicesDebug takes a variable number of arguments but since we are
       doing a nested function call we build the arguments here */

    va_list argptr;
    char message[MW_SERVICES_LOG_BUFFER_LENGTH];    

    va_start(argptr, msg);

    /* here we truncate the message if it is greater than MW_SERVICES_LOG_BUFFER_LENGTH */
    vsnprintf(message, MW_SERVICES_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    if(level <= FLM_LOG_SEVERITY)
    {
        MWServicesDebug(MW_SERVICES_FLM, Filename, nLine, fun_name, message);
    }
}


