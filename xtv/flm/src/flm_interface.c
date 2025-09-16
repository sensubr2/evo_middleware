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
*  Task/Module Name     :    FLM
*  File Name                 :    flm_interface.c
*  Author                     :    Srikanta Agrawala
*  Originated                :
*
*  Description               :    This file contains all the interface details that FLM supports.
                                      These interfaces will be called by client (Like Media Streamer) to 
                                      perform HTTP object aquisition operation.  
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

extern ULONG TaskFlmStack[MAX_FLM_STACK_SIZE / 4];
extern void *flm_queue[FLM_Q_SIZE];
extern UBYTE f_num_active_flm_sessions ;
extern FLM_SESSION flm_sessions[MAX_NUM_FLM_SESSIONS];
extern OS_EVENT *FLM_EV_QUEUE;




static FLM_CALLBACK_HANDLER f_FLM_CALLBACK_HANDLER[] = 
{
       {EV_OFS_REQUEST_ACK_NO_REPLY     ,Process_EV_OFS_REQUEST_ACK_NO_REPLY},
       {EV_OFS_OBJECT_ACQUIRED          ,Process_EV_OFS_OBJECT_ACQUIRED},
       {EV_OFS_OBJECT_NOT_ACQUIRED      ,Process_EV_OFS_OBJECT_NOT_ACQUIRED},
       {EV_OFS_OBJECT_CLOSE_SUCCESS     ,Process_EV_OFS_OBJECT_CLOSE_SUCCESS},       
       {EV_OFS_OBJ_HEADER_ACQUIRED      ,Process_EV_OFS_OBJ_HEADER_ACQUIRED},
       {EV_OFS_OBJ_RESPONSE_RECEIVED    ,Process_EV_OFS_OBJ_RESPONSE_RECEIVED},
       {EV_OFS_CHUNK_ACQUIRED           ,Process_EV_OFS_CHUNK_ACQUIRED},
       {EV_OFS_ACQUISITION_STOPPED      ,Process_EV_OFS_ACQUISITION_STOPPED},
       {EV_OFS_OBJECT_DOWNLOAD_SUSPEND  ,Process_EV_OFS_OBJECT_DOWNLOAD_SUSPEND},
       {EV_OFS_REQUEST_ACK_NO_REPLY     ,Process_EV_OFS_DEFAULT},
       {EV_NONE                         ,NULL},

};

static OFS_ERROR_TO_EXTENDED_ERROR error_conversion_table[] =
{
    {ERR_OFS_INVALID_SCHEME,                XSTATUS_IP_ERR_INVALID_URL},
    {ERR_OFS_INVALID_OBJECT_TAG,            XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_NO_CACHE_AVAILABLE,            XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_SCHEME_NOT_AVAILABLE,          XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_UNSPECIFIED,                   XSTATUS_IP_ERR_UNSPECIFIED},
    {ERR_OFS_OBJ_IN_USE,                    XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_OBJ_NOT_FOUND,                 XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_INVALID_REQ,                   XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_NO_INTERNAL_RESOURCE,          XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_SOCKET_CONNECTION_ERROR,       XSTATUS_IP_ERR_CONNECTION_ERROR},
    {ERR_OFS_IP_NETWORK_DOWN,               XSTATUS_IP_ERR_IP_NETWORK_DOWN},
    {ERR_OFS_OBJECT_MOVED,                  XSTATUS_IP_ERR_OBJECT_REDIRECTED},
    {ERR_OFS_OBJECT_REDIRECTED,             XSTATUS_IP_ERR_OBJECT_REDIRECTED},
    {ERR_OFS_INVALID_TRIGGER_TAG,           XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_INVALID_MONITORED_OBJ_TAG,     XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_INVALID_SESSION,               XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_BAD_REQUEST,                   XSTATUS_IP_ERR_BAD_REQUEST},
    {ERR_OFS_ACCESS_FORBIDDEN,              XSTATUS_IP_ERR_ACCESS_FORBIDDEN},
    {ERR_OFS_CONTENT_NOT_FOUND,             XSTATUS_IP_ERR_CONTENT_NOT_FOUND},
    {ERR_OFS_CONTENT_GONE,                  XSTATUS_IP_ERR_CONTENT_GONE},
    {ERR_OFS_SERVER_ERROR,                  XSTATUS_IP_ERR_SERVER_ERROR},
    {ERR_OFS_NO_HTTP_CONTENT_TYPE,          XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_MAX_SESSIONS_EXCEEDED,         XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_INVALID_CLIENT_ID,             XSTATUS_IP_ERR_INTERNAL},
    {ERR_OFS_UNAUTHORISED_REQUEST,          XSTATUS_IP_ERR_ACCESS_FORBIDDEN},
    {ERR_OFS_DNS_NAME_RESOLVE_ERROR,        XSTATUS_IP_ERR_NAME_LOOKUP_FAILED},
    {ERR_OFS_REQUESTED_RANGE_NOT_SUPPORTED, XSTATUS_IP_ERR_REQUEST_OUT_OF_RANGE}

};



/*******************************************************************************
*  Description   : Initializes the FLM component: opens queue, creates task,
*
*
*  @param[in]   priority    task priority
*  @param[in]   stackSize   task stack size
*
*  @return      status
 ******************************************************************************/
FLM_STATUS FLM_Run(int priority, unsigned long stackSize)
{
    FLM_STATUS flm_status = E_FLM_OK;
    STATUS status = NOT_OK;

    /* Create ControlTask Message Queue */
    FLM_EV_QUEUE = OSQCreate(flm_queue, FLM_Q_SIZE);    

    /* Create the VOD Client Task which implements RTSP */
    status = OSAddTask(FlmTask, priority, TaskFlmStack, stackSize);


    if((status != OK) || (NULL == FLM_EV_QUEUE))
    {
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
                 "ERROR !!! Failed to initialise ftm task...\n"));
                 
        status = NOT_OK;
        flm_status = E_FLM_ERROR;
    }

    return flm_status;
}


/****************************************************************************************
*  Description  : Initializes the FLM component.
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
    ************************************************************************************/
/* srikant : nonts will do init,will clear flm_session , fix this */
FLM_STATUS FLM_Init()
{
    FLM_Handle  free_flm_handle = 0;
    ULONG i;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"FLM VERSION: %s ",Flm_GetVersion()));

    for(i = 0; i < MAX_NUM_FLM_SESSIONS; i++)
    {
        free_flm_handle = (FLM_Handle)&flm_sessions[i];
        InitialiseFlmSession(free_flm_handle);
    }
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Initialization of FLM completed "));
    return E_FLM_OK;
}


/************************************************************************************************
*  Name         : FLM_Open()
*  Description  : Open the new instance of FLM object.
*                   The interface is asynchronous. The FLM_NFY_Open callback is called on the
*                   operation completion.
*
*  @param[in]   cb  A new instance of the callback object has to be provided to the call.
*                   The handle value should be set to INVALID VALUE (-1). The reference
*                   to the cb object is stored by the manager and used to identify callback
*                   context. If the client is not interested in implementing some callback(s),
*                   the NULL value should be provided. Thus it can be release only after the
*                   notification on the close transfer call is received.
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
**********************************************************************************************/
FLM_STATUS FLM_Open(FLM_CallbackObject* cb)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_OPEN open_pld;    

    if(f_num_active_flm_sessions < MAX_NUM_FLM_SESSIONS)
    {
        PRINT_ON_CONDITION(cb == NULL);        
        
        if (cb != NULL)
        {
            PRINT_ON_CONDITION(cb->handle != FLM_UNVALID_HANDLE);

            if(cb->handle == FLM_UNVALID_HANDLE) 
            {
                PRINT_ON_CONDITION(cb->vft.nfyOpen == NULL);

                if (cb->vft.nfyOpen != NULL)
                {        
                    open_pld.cb_ptr = cb;
                    open_pld.generic_event_handler = Process_Ev_OPEN;                    
                    flm_status = Post_To_FLM_Task(&open_pld,sizeof(open_pld),EV_FLM_OPEN);   


                }
            }
        }
        
    }
    else
    {
        flm_status = E_FLM_OBJ_POOL_IS_FULL;
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - Max FLM sessions already opened !!! \n"));
    }

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}


/****************************************************************************************
*  Description  : Set trasnfer option for the FLM object. The option list can be released
*                   only after the notification is received.
*                   The interface is asynchronous.
*
*  @param[in]   handle  handle to the FLM object
*  @param[in]   optList list od option-value pairs
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
*******************************************************************************************/
FLM_STATUS FLM_SetOpt(FLM_Handle handle, FLM_OPTION_VALUE_LIST* optList)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_SET_OPTIONS flm_options;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;

    if(TRUE == IsValidFlmSession(handle))
    {
        PRINT_ON_CONDITION(optList == NULL);
        
        if (optList != NULL)
        {
            PRINT_ON_CONDITION(optList->optValues == NULL);
            
            if (optList->optValues != NULL)
            {
                PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfySetOpt == NULL);

                if(flm_session_handle->flm_callback_obj->vft.nfySetOpt != NULL)
                {
                    flm_options.handle = handle;
                    flm_options.flm_optlist = optList;
                    flm_options.generic_event_handler = Process_Ev_SET_OPT;
                    flm_status = Post_To_FLM_Task(&flm_options,sizeof(flm_options),EV_FLM_SET_OPT);                 
                }
            }
        }                      
        
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR,
                 INS_FILE_LINE,
                 __func__,
                 "ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}

/*************************************************************************************************
*  @brief  : Request internal information from the FLM object. The values are ready only after the
*                   operation notification is received. The info list can be released
*                   only after the notification is received.
*                   The interface is asynchronous. The FLM_NFY_GetInfo callback is called on the
*                   operation completion.
*
*  @param[in]   handle  handle to the FLM object
*  @param[in]   infoList list of info-value pairs
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
***************************************************************************************************/
FLM_STATUS FLM_GetInfo(FLM_Handle handle, FLM_INFO_VALUE_LIST* infoList)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_GET_OPTIONS pl_get_opts;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;

    if(TRUE == IsValidFlmSession(handle))
    {
        PRINT_ON_CONDITION(infoList == NULL);
        
        if(infoList != NULL)
        {
            PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfyGetInfo == NULL);
            
            if (flm_session_handle->flm_callback_obj->vft.nfyGetInfo != NULL)
            {
                pl_get_opts.handle = handle;
                pl_get_opts.flm_infolist = infoList;
                pl_get_opts.generic_event_handler = Process_Ev_GET_OPT;
                flm_status = Post_To_FLM_Task(&pl_get_opts,sizeof(pl_get_opts),EV_FLM_GET_OPT);                       
            }
        }
    }    
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR,
                 INS_FILE_LINE,
                 __func__,
                 "ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}

/*********************************************************************************
*  Description  : Request for reading the  header section.
*                   The interface is asynchronous.
*
*  @param[in]   handle  handle to the FLM object
*  @param[in]   buf     buffer to receive the header
*  @param[in]   length  buffer's length
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
    *****************************************************************************/
FLM_STATUS FLM_ReadHeader(FLM_Handle handle, char* buf, FLM_size_t length)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_READ_HEADER pl_read_header;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;
   
    if(TRUE == IsValidFlmSession(handle))
    {
        PRINT_ON_CONDITION(buf == NULL);

        if (buf != NULL)
        {
            PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfyReadHeader == NULL);
            
            if(flm_session_handle->flm_callback_obj->vft.nfyReadHeader != NULL)            
            {
                pl_read_header.handle = handle;
                pl_read_header.buf = buf;
                pl_read_header.length = length;
                pl_read_header.generic_event_handler = Process_Ev_READ_HEADER;
                flm_status = Post_To_FLM_Task(&pl_read_header,sizeof(pl_read_header),EV_FLM_READ_HEADER);      
            }
        }        
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR,
                 INS_FILE_LINE,
                 __func__,
                 "ERROR - Flm handle is invalid !!! "));
    }

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));
    
    return flm_status;
}

/*******************************************************************************
*  Description  : Request for reading  the data .
*                   The interface is asynchronous.
*
*  @param[in]   handle  handle to the FLM object
*  @param[in]   buf     buffer to receive the data
*  @param[in]   length  buffer's length
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
****************************************************************************************/
FLM_STATUS FLM_ReadData(FLM_Handle handle, char* buf, FLM_size_t length)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_READ_DATA pl_read_data;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;

    FLM_MSG((FLM_LEVEL_INFO,
             INS_FILE_LINE,
             __func__,
             "Called for Handle [0x%x] and for Length [%lu] !!! ",
             handle,length));

    if(TRUE == IsValidFlmSession(handle))
    {
        PRINT_ON_CONDITION(buf == NULL);

        if (buf != NULL)
        {       
            PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfyReadData == NULL);
            
            if(flm_session_handle->flm_callback_obj->vft.nfyReadData != NULL)
            {
                pl_read_data.handle = handle;
                pl_read_data.buf = buf;
                pl_read_data.length = length;
                pl_read_data.generic_event_handler = Process_Ev_READ_DATA;
                flm_status = Post_To_FLM_Task(&pl_read_data,sizeof(pl_read_data),EV_FLM_READ_DATA);            
            }
        }        
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;

        FLM_MSG((FLM_LEVEL_ERR,
                 INS_FILE_LINE,
                 __func__,
                 "ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}

/*******************************************************************************
*  Description  : Request for suspending the read .
*                   The interface is asynchronous.
*
*  @param[in]   handle  handle to the FLM object
*  @param[in]   buf     buffer to receive the data
*  @param[in]   length  buffer's length
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
****************************************************************************************/
FLM_STATUS FLM_Suspend(FLM_Handle handle)
{

    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_SUSPEND_SESSION pl_flm_suspend_sess;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;
 
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Called for Handle [0x%x] ",handle));
 
    if(TRUE == IsValidFlmSession(handle))
    {    
        PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfySuspend == NULL);
        
        if (flm_session_handle->flm_callback_obj->vft.nfySuspend != NULL)
        {
            pl_flm_suspend_sess.handle = (FLM_Handle)flm_session_handle;
            pl_flm_suspend_sess.generic_event_handler = Process_Ev_SUSPEND;
            flm_status = Post_To_FLM_Task(&pl_flm_suspend_sess,sizeof(pl_flm_suspend_sess),EV_FLM_SUSPEND); 
        }        
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));
 
    return flm_status;

}


/**********************************************************************
*  Description  : Request for aborting the object acquisition.
*                 FLM will notify with nfyAbort.
*                 The client can get any possible notfications from FLM
*                 before FLM notifies nfyAbort.
*                 Once the client gets nfyAbort, it should call
*                 FLM_Close().
*
*  @param[in]   handle  handle to the FLM object
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
******************************************************************************/
FLM_STATUS FLM_Abort(FLM_Handle handle)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_ABORT_SESSION pl_flm_abort_sess;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Called for Handle [0x%x] ",handle));

    if(TRUE == IsValidFlmSession(handle))
    {    
        PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfyAbort == NULL);
        
        if (flm_session_handle->flm_callback_obj->vft.nfyAbort != NULL)
        {
            pl_flm_abort_sess.handle = (FLM_Handle)flm_session_handle;
            pl_flm_abort_sess.generic_event_handler = Process_Ev_ABORT;
            flm_status = Post_To_FLM_Task(&pl_flm_abort_sess,sizeof(pl_flm_abort_sess),EV_FLM_ABORT); 
        }        
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}

/**********************************************************************
*  Description  : Terminates the transfer process and destroys the object.
*                   The interface is asynchronous. The FLM_NFY_Close callback is called on the
*                   operation completion.
*
*  @param[in]   handle  handle to the FLM object
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
******************************************************************************/
FLM_STATUS FLM_Close (FLM_Handle handle)
{
    FLM_STATUS flm_status = E_FLM_ERROR;
    PL_FLM_CLOSE_SESSION pl_close_sess;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Called for Handle [0x%x] ",handle));

    if(TRUE == IsValidFlmSession(handle))
    {
        PRINT_ON_CONDITION(flm_session_handle->flm_callback_obj->vft.nfyClose == NULL);
        
        if (flm_session_handle->flm_callback_obj->vft.nfyClose != NULL)
        {
            pl_close_sess.handle = (FLM_Handle)flm_session_handle;            
            pl_close_sess.generic_event_handler = Process_Ev_CLOSE;
            flm_status = Post_To_FLM_Task(&pl_close_sess,sizeof(pl_close_sess),EV_FLM_CLOSE);                      
        }
    }
    else
    {
        flm_status = E_FLM_HANDLE_NOT_FOUND;
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - Flm handle is invalid !!! \n"));
    }
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s",
             flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));
    
    return flm_status;
}

/**********************************************************************************
*  @brief  :   Gives the extended error code.Client can query this fn for any error
*              reported by FLM. If FLM has a valid error code, it will return that,
*              in all other cases, client will get XSTATUS_IP_ERR_INTERNAL.
*
*  @param[in]   handle  handle to the FLM object,
*               XSTATUS *extended_err - ptr where extended error code will be copied.
*               Client should provide a valid (non NULL)ptr.
*
*  @return     FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
***********************************************************************************/
FLM_STATUS FLM_GetExtendedErrorCode(FLM_Handle handle, XSTATUS *extended_err)
{
    FLM_STATUS flm_status = E_FLM_OK;
    FLM_SESSION  *flm_session_handle = (FLM_SESSION  *)handle;
    UBYTE count = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"Entering \n"));

    if (extended_err != NULL)
    {
        *extended_err = XSTATUS_IP_ERR_INTERNAL;

        if(TRUE == IsValidFlmSession(handle))
        {
            if (FLM_ABORTED == flm_session_handle->flm_current_state)
            {
                *extended_err = XSTATUS_IP_USER_ABORT;
            }
            else if (flm_session_handle->error_value != XSTATUS_IP_ERR_INTERNAL)
            {
                /* If it is an OFS/HTTP error, by default it will not be treated as */
                /* XSTATUS_IP_ERR_INTERNAL till it gets mapped by error_conversion_table */
                *extended_err = XSTATUS_IP_ERR_UNSPECIFIED;
                for (; count < ( sizeof(error_conversion_table)/sizeof(error_conversion_table[0]) ); count++)
                {
                    if (error_conversion_table[count].ofs_error == flm_session_handle->error_value)
                    {
                        *extended_err = (USHORT)error_conversion_table[count].extended_error;
                        break;
                    }
                }
            }
        }
        else
        {
            flm_status = E_FLM_HANDLE_NOT_FOUND;
            FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - Flm handle is invalid !!! \n"));
        }
        
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 " extended error = %d ",*extended_err));
                 
    }
    else
    {
         flm_status = E_FLM_ERROR;
         FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - extended_err param is NULL !!! \n"));
    }
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             " %s",flm_status == E_FLM_OK ?"Called Successfully":"Call Failed"));

    return flm_status;
}



/* If FLM_ReadHeader is not called by client. */
void FLM_Callback(ULONG event, void *payload, UBYTE payload_size)
{
    FLM_CALLBACK_HANDLER *callback_handler;

    callback_handler = f_FLM_CALLBACK_HANDLER;

    while(callback_handler->Handler)
    {
        if (event == callback_handler->event)  /* found handler */
        {
            (*callback_handler->Handler)(payload,payload_size);
            break; /* from while loop */
        }
        callback_handler++; /* try next handler */
    }
}


/****************************************************************************************
*  Description   : Performs clean up of the FLM component
*
*  @return      FLM_STATUS - returns FLM_OK if the operation completed successfully,
*               otherwise error reason.
*****************************************************************************************/
FLM_STATUS FLM_Shutdown()
{
    return E_FLM_OK;
}


