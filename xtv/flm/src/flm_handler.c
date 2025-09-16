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
*  Project Name               :    Progressive Download
*  Task/Module Name       :    FLM
*  File Name                    :    flm_handler.c
*  Author                        :    Srikanta Agrawala
*  Originated          :
*
*  Description         :   This file caontains all the handler function details.
                                These functions are executed in FLM context.
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   srikantaa  $$Date:   Aug 09 2012 13:42:42  $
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



static UBYTE *state_name[]=
{
    (UBYTE *)"FLM_IDLE",
    (UBYTE *)"FLM_IN_USE",
    (UBYTE *)"FLM_SETOPT_DONE",
    (UBYTE *)"FLM_OPEN_DONE_AWAITING_HEADER",
    (UBYTE *)"FLM_READ_HEADER_DONE",
    (UBYTE *)"FLM_OPEN_DONE_AWAITING_DATA",
    (UBYTE *)"FLM_AWAITING_DATA_FROM_OFS",    
    (UBYTE *)"FLM_SUSPENDING_DOWNLOAD",
    (UBYTE *)"FLM_SUSPENDED",        
    (UBYTE *)"FLM_READ_DATA_DONE",
    (UBYTE *)"FLM_ERROR_OCCURED",                         
    (UBYTE *)"FLM_ABORTING_READ_HEADER_IN_PROGRESS",      
    (UBYTE *)"FLM_ABORTING_READ_DATA_IN_PROGRESS",        
    (UBYTE *)"FLM_ABORTED",                               
    (UBYTE *)"FLM_READ_DATA_TIMED_OUT",                   
    (UBYTE *)"FLM_READ_HEADER_TIMED_OUT",                 
    (UBYTE *)"FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR", 
    (UBYTE *)"FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS",
};

UBYTE *StateName(FLM_STATE state)
{
    return state_name[state];     
}

typedef STATUS (*flm_get_options)(FLM_SESSION  *flm_session_handle,void *value);

static flm_get_options f_get_opt_handlers[] = 
{
       GetDummy,                /* E_FLM_INFO_UNDEF */ 
       GetResponseCode,         /* E_FLM_INFO_RESPONSE_CODE */
       GetDummy,                /* E_FLM_INFO_FILETIME */
       GetDummy,                /* E_FLM_INFO_TOTAL_TIME */
       GetDummy,                /* E_FLM_INFO_SIZE_UPLOAD */
       GetDummy,                /* E_FLM_INFO_SIZE_DOWNLOAD */
       GetDummy,                /* E_FLM_INFO_HEADER_SIZE */
       GetDummy,                /* E_FLM_INFO_REQUEST_SIZE */
       GetContentLength,        /* E_FLM_INFO_CONTENT_LENGTH_DOWNLOAD */
       GetDummy,                /* E_FLM_INFO_CONTENT_LENGTH_UPLOAD */
       GetDummy,                /* E_FLM_INFO_CONTENT_TYPE */
       GetRedirectedURL,        /* E_FLM_INFO_REDIRECTED_URL */
       GetDummy,                /* E_FLM_INFO_LAST*/

};


typedef STATUS (*flm_set_optional_options)(FLM_SESSION  *flm_session_handle,void *value);

static flm_set_optional_options f_set_optional_options[] = 
{
    SetOptionalOption_HttpURL,                     /* E_FLM_OPT_URL*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_PROXY,*/    
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_USERPWD,*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_PUT,*/            
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_POST,*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_FTPPORT,*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_FTP_USE_EPSV,*/
    SetOptionalOption_HttpRangeHdr,                /* E_FLM_OPT_RANGE,*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_RESUME_FROM,*/
    SetOptionalOption_IdleTimeOut,                 /* E_FLM_OPT_TIMEOUT,*/
    SetOptionalOption_Dummy,                       /* E_FLM_OPT_CONNECTTIMEOUT,*/
    SetOptionalOption_AddlnHttpHdr,                /* E_FLM_OPT_ADDLN_HTTP_HDR,*/
    SetOptionalOption_ChunkReqdDuringError,        /* E_FLM_OPT_CHUNK_REQD_DURING_ERROR,*/     
    SetOptionalOption_ReadOperationTimeout,        /* E_FLM_OPT_OBJ_ACQ_TIMEOUT,      */
    SetOptionalOption_HttpHeadRequest,             /* E_FLM_OPT_HEAD,*/    
    SetOptionalOption_HttpAutoRedirection,         /* E_FLM_OPT_AUTO_REDIRECTION */ 
    SetOptionalOption_DownloadPriority             /* E_FLM_SESSION_TYPE */
 };

 
 
 typedef void (*SetMandatoryOptions_handler)(FLM_SESSION *flm_session_handle );
 
 SetMandatoryOptions_handler f_SetMandatoryOptions_handler[]=
 {
     SetMandatoryOption_AcquireInClientMemory,
     SetMandatoryOption_IdleTimeOut,
     SetMandatoryOption_ResponseHeaderRequired,
     SetMandatoryOption_CloseNotificationRequired,
     SetMandatoryOption_StreamingDataAquisition,
     NULL
 };


typedef STATUS (*flm_set_opt_handlers)(PL_FLM_SET_OPTIONS *pld_flm_opt ,
                                           FLM_SESSION* flm_session_handle);

static flm_set_opt_handlers f_set_opt_handlers[] = 
{
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_IDLE*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_IN_USE*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_SETOPT_DONE*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_SET_OPT_On_St_READ_HEADER_DONE,      /*FLM_READ_HEADER_DONE*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_SUSPENDED*/     
    Process_Ev_SET_OPT_On_St_READ_HEADER_DONE,      /*FLM_READ_DATA_DONE*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_ERROR_OCCURED*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_ABORTED*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_SET_OPT_On_St_DEFAULT,               /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_SET_OPT_On_St_DEFAULT                /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };


typedef STATUS (*flm_read_header_handlers)(PL_FLM_READ_HEADER* pld_flm_read_header ,
                                                  FLM_SESSION* flm_session_handle );

static flm_read_header_handlers f_read_header_handlers[] = 
{
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_IDLE*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_IN_USE*/
    Process_Ev_READ_HEADER_On_St_SETOPT_DONE,                   /*FLM_SETOPT_DONE*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_READ_HEADER_DONE*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_SUSPENDED*/     
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_READ_DATA_DONE*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_ERROR_OCCURED*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_ABORTED*/
    Process_Ev_READ_HEADER_On_St_DUMMY,                         /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT,              /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_ERROR,   /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS  /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_read_data_handlers)(PL_FLM_READ_DATA* pld_flm_read_data  ,
                                                  FLM_SESSION* flm_session_handle );

static flm_read_data_handlers f_read_data_handlers[] = 
{
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_IDLE*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_IN_USE*/
    Process_Ev_READ_DATA_On_St_SETOPT_DONE,                   /*FLM_SETOPT_DONE*/
    Process_Ev_READ_DATA_On_St_READ_HEADER_DONE,              /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_READ_DATA_On_St_READ_HEADER_DONE,              /*FLM_READ_HEADER_DONE*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_READ_DATA_On_St_READ_HEADER_DONE,              /*FLM_SUSPENDED*/     
    Process_Ev_READ_DATA_On_St_READ_HEADER_DONE,              /*FLM_READ_DATA_DONE*/
    Process_Ev_READ_DATA_On_St_ERROR_OCCURED,                 /*FLM_ERROR_OCCURED*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_ABORTED*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_READ_DATA_On_St_DUMMY,                         /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_READ_DATA_On_St_DUMMY                          /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };


typedef STATUS (*flm_suspend_handlers)(FLM_SESSION* flm_session_handle );

static flm_suspend_handlers f_suspend_handlers[] = 
{
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_IDLE*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_IN_USE*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_SETOPT_DONE*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_READ_HEADER_DONE*/
    Process_Ev_SUSPEND_On_St_OPEN_DONE_AWAITING_DATA,       /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_SUSPEND_On_St_OPEN_DONE_AWAITING_DATA,       /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_SUSPENDED*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_READ_DATA_DONE*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_ERROR_OCCURED*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_ABORTED*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_SUSPEND_On_St_DUMMY,                         /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_SUSPEND_On_St_DUMMY                          /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_abort_handlers)(FLM_SESSION* flm_session_handle );

static flm_abort_handlers f_abort_handlers[] = 
{
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_IDLE*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_IN_USE*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_SETOPT_DONE*/
    Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_HEADER,       /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_ABORT_On_St_READ_HEADER_DONE,                /*FLM_READ_HEADER_DONE*/
    Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA,         /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA,         /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_SUSPENDED*/     
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_READ_DATA_DONE*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_ERROR_OCCURED*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_ABORT_On_St_DEFAULT,                         /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_ABORT_On_St_DUMMY,                           /*FLM_ABORTED*/
    Process_Ev_ABORT_On_St_READ_DATA_TIMED_OUT,             /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_ABORT_On_St_HEADER_TIMED_OUT,                /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_ABORT_On_St_READ_HEADER_DONE,                /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_ABORT_On_St_READ_HEADER_DONE                 /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };


typedef STATUS (*flm_close_handlers)(FLM_SESSION* flm_session_handle );

static flm_close_handlers f_close_handlers[] = 
{
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_IDLE*/
    Process_Ev_CLOSE_On_St_ABORTED,                             /*FLM_IN_USE*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_SETOPT_DONE*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_READ_HEADER_DONE*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_SUSPENDED*/     
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_READ_DATA_DONE*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_ERROR_OCCURED*/
    Process_Ev_CLOSE_On_St_ABORTING_READ_HEADER_IN_PROGRESS,    /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_CLOSE_On_St_ABORTING_READ_DATA_IN_PROGRESS,      /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_CLOSE_On_St_ABORTED,                             /*FLM_ABORTED*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_CLOSE_On_St_DEFAULT,                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_CLOSE_On_St_DEFAULT                              /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };




typedef STATUS (*flm_req_ack_no_reply_handlers)(FLM_SESSION* flm_session_handle );

static flm_req_ack_no_reply_handlers f_req_ack_no_reply_handlers[] = 
{
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_IDLE*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_IN_USE*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_SETOPT_DONE*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_HEADER,        /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_READ_DATA_DONE,                   /*FLM_READ_HEADER_DONE*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_DATA,          /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_DATA,          /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_SUSPENDED*/     
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_READ_DATA_DONE,                   /*FLM_READ_DATA_DONE*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_ERROR_OCCURED*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_HEADER_IN_PROGRESS, /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_DATA_IN_PROGRESS,   /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_ABORTED*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_HEADER_TIMED_OUT,                 /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY,                            /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };


typedef STATUS (*flm_chunk_aquired_handlers)(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                                   FLM_SESSION* flm_session_handle);

static flm_chunk_aquired_handlers f_chunk_aquired_handlers[] = 
{
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_IDLE*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_IN_USE*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_SETOPT_DONE*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_READ_HEADER_DONE*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_SUSPENDED*/     
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_READ_DATA_DONE*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DUMMY,                              /*FLM_ERROR_OCCURED*/
    Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS,   /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS,     /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DUMMY,                              /*FLM_ABORTED*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DATA_TIMED_OUT,                     /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT,                            /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_acquisition_stopped_handlers)(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                                           FLM_SESSION* flm_session_handle);

static flm_acquisition_stopped_handlers f_acquisition_stopped_handlers[] = 
{
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_IDLE*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_IN_USE*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_SETOPT_DONE*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_READ_HEADER_DONE*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_SUSPENDED*/     
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_READ_DATA_DONE*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DUMMY,                             /*FLM_ERROR_OCCURED*/
    Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_HEADER_IN_PROGRESS,  /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_DATA_IN_PROGRESS,    /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DUMMY,                             /*FLM_ABORTED*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT,                           /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT                            /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_object_not_acquired_handlers)(PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired,
                                                           FLM_SESSION* flm_session_handle );

static flm_object_not_acquired_handlers f_object_not_acquired_handlers[] = 
{
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_IDLE*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_IN_USE*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_SETOPT_DONE*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER,         /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_READ_DATA_DONE,                    /*FLM_READ_HEADER_DONE*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_AWAITING_DATA_FROM_OFS,            /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_AWAITING_DATA_FROM_OFS,            /*FLM_AWAITING_DATA_FROM_OFS*/    
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_SUSPENDED*/     
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_READ_DATA_DONE,                    /*FLM_READ_DATA_DONE*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_ERROR_OCCURED*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS,  /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS,    /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_ABORTED*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DATA_TIMED_OUT,                    /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_HEADER_TIMED_OUT,                  /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY,                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY                              /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_object_close_success_handlers)(FLM_SESSION* flm_session_handle );

static flm_object_close_success_handlers f_object_close_success_handlers[] = 
{
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_IDLE*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_IN_USE*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_SETOPT_DONE*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_READ_HEADER_DONE*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_SUSPENDED*/     
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_READ_DATA_DONE*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_ERROR_OCCURED*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_HEADER_IN_PROGRESS, /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_DATA_IN_PROGRESS,   /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_ABORTED*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY,                            /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };



typedef STATUS (*flm_object_header_acquired_handlers)(PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_not_acquired,
                                                               FLM_SESSION* flm_session_handle );

static flm_object_header_acquired_handlers f_object_header_acquired_handlers[] = 
{
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_IDLE*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_IN_USE*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_SETOPT_DONE*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER,      /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_READ_HEADER_DONE*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_SUSPENDED*/     
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_READ_DATA_DONE*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_ERROR_OCCURED*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_ABORTED*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_HEADER_TIMED_OUT,               /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY,                          /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY                           /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };

typedef STATUS (*flm_object_response_received_handlers)(PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_not_acquired,
                                                           FLM_SESSION* flm_session_handle );

static flm_object_response_received_handlers f_object_response_received_handlers[] = 
{
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_IDLE*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_IN_USE*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_SETOPT_DONE*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_HEADER,    /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_READ_HEADER_DONE*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_DATA,      /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_SUSPENDED*/     
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_READ_DATA_DONE*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_ERROR_OCCURED*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_ABORTED*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_HEADER_TIMED_OUT,             /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY,                        /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY                         /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };

typedef STATUS (*flm_download_suspended_handlers)(PL_OFS_DOWNLOAD_SUSPEND* pl_obj_not_acquired ,
                                                           FLM_SESSION* flm_session_handle );

static flm_download_suspended_handlers f_download_suspended_handlers[] = 
{
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_IDLE*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_IN_USE*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_SETOPT_DONE*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_READ_HEADER_DONE*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_SUSPENDING_DOWNLOAD,              /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_SUSPENDED*/    
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_READ_DATA_DONE*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_ERROR_OCCURED*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_ABORTED*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DATA_TIMED_OUT,                   /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY,                            /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY                             /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };

typedef STATUS (*flm_read_header_abs_timeout_handlers)(PL_FLM_TIMEOUT* pl_obj_not_acquired ,
                                                           FLM_SESSION* flm_session_handle );

static flm_read_header_abs_timeout_handlers f_read_header_abs_timeout_handlers[] = 
{
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_IDLE*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_IN_USE*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_SETOPT_DONE*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_OPEN_DONE_AWAITING_HEADER,    /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_READ_HEADER_DONE*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_SUSPENDED*/ 
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_READ_DATA_DONE*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_ERROR_OCCURED*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_ABORTED*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY,                        /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY                         /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };

typedef STATUS (*flm_read_data_abs_timeout_handlers)(PL_FLM_TIMEOUT* pl_obj_not_acquired ,
                                                            FLM_SESSION* flm_session_handle );

static flm_read_data_abs_timeout_handlers f_read_data_abs_timeout_handlers[] = 
{
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_IDLE*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_IN_USE*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_SETOPT_DONE*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_OPEN_DONE_AWAITING_HEADER*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_READ_HEADER_DONE*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_OPEN_DONE_AWAITING_DATA*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_AWAITING_DATA_FROM_OFS,         /*FLM_AWAITING_DATA_FROM_OFS*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_SUSPENDING_DOWNLOAD*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_SUSPENDED*/  
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_READ_DATA_DONE*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_ERROR_OCCURED*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_ABORTING_READ_HEADER_IN_PROGRESS*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_ABORTING_READ_DATA_IN_PROGRESS*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_ABORTED*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_READ_DATA_TIMED_OUT*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_READ_HEADER_TIMED_OUT*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY,                          /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR*/
    Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY                           /*FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS*/
 };

/************************************************************************************************
*  Name         : SetupFlmOptionsAndOpenOfsObject()
*  Description  : Sets up the FLM options and Opens OFS object accordingly.
*
*
*  @return      : void
    **********************************************************************************************/
/*RC: please do chain of responsibility here*/
STATUS SetupFlmOptionsAndOpenOfsObject(FLM_SESSION  * flm_session_handle,
                                                   FLM_OPTION_VALUE_LIST *list)
{
   
    STATUS      status = NOT_OK;
    FLM_STATUS  notify_status = E_FLM_INTERNAL_ERROR; 

    status = SetMandatoryOptions(flm_session_handle,list);

    if (OK == status)
    {
        status = SetOptionalOptions(flm_session_handle,list);        
    }

    if(OK == status)
    {
        if(flm_session_handle->flm_current_state  < FLM_SETOPT_DONE)
        {
            flm_session_handle->flm_current_state = FLM_SETOPT_DONE;
        }    
            
        notify_status = E_FLM_OK;        
    }   
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "nfySetOpt with status [%d] !!! ",notify_status));
                                           
    flm_session_handle->flm_callback_obj->vft.nfySetOpt(flm_session_handle->flm_callback_obj,notify_status);

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SetMandatoryOptions
 *  Description   :    Set all Mandatory OFS Options
 *
 *  Parameters    : FLM_Handle  flm_handle.list
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/    
STATUS SetMandatoryOptions(FLM_SESSION  * flm_session_handle, FLM_OPTION_VALUE_LIST *list)
{

    STATUS              status = NOT_OK;
    ULONG               count = 0;
    
    /* CQ ULive00899681 - FLM changes to support ABR library */
    if (0 == flm_session_handle->object_opts.obj_tag )
    {
        /* If object tag is not yet created for the session, create a new object tag */
        status = APIOfsCreateObjectTag(&(flm_session_handle->object_opts.obj_tag), FLM_Callback);
       
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 "APIOfsCreateObjectTag(): Tag created is [0x%x] status[%d]",
                 flm_session_handle->object_opts.obj_tag,status));

        while(f_SetMandatoryOptions_handler[count] != NULL)
        {
            f_SetMandatoryOptions_handler[count](flm_session_handle);
            count++;
        }        
    }
    else
    {
        /* CQ ULive00899681 - FLM changes to support ABR library */
        /* If a valid object tag is present and the current flm state is either FLM_IN_USE or FLM_SETOPT_DONE
                 then the status needs to be set to ok for further processing */
        if ( flm_session_handle->flm_current_state >=  FLM_IN_USE)
        {
            status = OK;
        }
    }
    
    return status;

}

 /*lint -e550*/
void SetMandatoryOption_AcquireInClientMemory(FLM_SESSION *flm_session_handle )
{
    OFS_OBJ_PROPERTY    obj_property;   
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
    
    obj_property.type = OFS_OBJECT_EXTRA_INFO;
    obj_property.property.obj_extra_info.client_provides_memory = TRUE;
    obj_property.property.obj_extra_info.obj_acq_priority = 1;

    flm_session_handle->flm_current_state = FLM_IN_USE;
    
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,
                                     &obj_property);

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,    
             "%s Set to acuire object in client memory",
             status == OK ?"Succesfully":"Failed to"));

}
void SetMandatoryOption_IdleTimeOut(FLM_SESSION *flm_session_handle )
{
    OFS_OBJ_PROPERTY    obj_property;   
    STATUS              status = NOT_OK;
    
    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_OBJECT_TIMEOUT;
    obj_property.property.obj_timeout.timeout = flm_session_handle->network_opts.obj_timeout;

    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,
                                     &obj_property);
                                 
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
              " %s Set HTTP Idle Timeout to [%d] ",
              status == OK ?"Succesfully":"Failed to",
              obj_property.property.obj_timeout.timeout));


}

void SetMandatoryOption_ResponseHeaderRequired(FLM_SESSION *flm_session_handle )
{
    OFS_OBJ_PROPERTY    obj_property; 
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
    
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,
                                     &obj_property);
                                 
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "%s Set HTTP_RESPONSE_HEADER_REQUIRED ",
             status == OK ?"Succesfully":"Failed to"));



}

/* CQ 975685 : Box reboots while stop key is pressed during fast forward. */
void SetMandatoryOption_CloseNotificationRequired(FLM_SESSION *flm_session_handle )

{
    OFS_OBJ_PROPERTY    obj_property; 
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,
                                     &obj_property);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "%s Set CLOSE_NOTIFICATION_REQUIRED ",
             status == OK ?"Succesfully":"Failed to"));

}
void SetMandatoryOption_StreamingDataAquisition(FLM_SESSION *flm_session_handle )

{
    OFS_OBJ_PROPERTY    obj_property; 
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_SOCKET_PARAMS;
    obj_property.property.ofs_http_socket_params.is_streaming_data = TRUE;

    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,
                                     &obj_property);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,      
             "%s Set Aqusition type as streaming ",
             status == OK ?"Succesfully":"Failed to"));
                                           
}
/*lint +e550*/

STATUS SetOptionalOptions(FLM_SESSION  *flm_session_handle,FLM_OPTION_VALUE_LIST *list)
{
    STATUS      status = OK;
    USHORT      count = 0;
    
    for (count = 0; count < (list->count); count++)
    {
        status |= f_set_optional_options[list->optValues[count].opt](flm_session_handle,
                                                                    (char *)list->optValues[count].value);                        
    }
    return status;
}

STATUS SetOptionalOption_HttpRangeHdr(FLM_SESSION  *flm_session_handle,void *value)
{
    
    
    UBYTE   range_str[] = "Range";
    UBYTE   value_str[] = "bytes=%s";
    UBYTE   range_string[50] = {0};
    ULONG   value_len = 0;
    STATUS  status = NOT_OK;
    OFS_OBJ_PROPERTY   obj_property;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_HEADER_ENTRY;
    obj_property.property.one_header_entry.entry = range_str;
    obj_property.property.one_header_entry.entry_length = strlen((char *)range_str);

    (void)sprintf((char *)range_string, (char *)value_str, (char *)value);
    
    obj_property.property.one_header_entry.value = range_string;
    value_len = strlen((char *)range_string);
    obj_property.property.one_header_entry.value_length = &value_len;
    
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag, &obj_property);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s Set Range to [%s]",
             status== OK ?"Succesfully":"Failed to",
            ((char *)obj_property.property.one_header_entry.value == NULL ? 
            "NULL" : (char *)obj_property.property.one_header_entry.value)));
            
    return status;


}


STATUS SetOptionalOption_HttpAutoRedirection(FLM_SESSION *flm_session_handle,void *value)
{
    OFS_OBJ_PROPERTY   obj_property;  
    STATUS             status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
    
    obj_property.type = OFS_HTTP_AUTO_REDIRECTION_SUPPORT;
    obj_property.property.ofs_http_redirection_prop.num_redirects = (ULONG)(((ULONG*)(value)));
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,&obj_property);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s Set HTTP redirection to [%d] ",
             status== OK ?"Succesfully":"Failed to",
             obj_property.property.ofs_http_redirection_prop.num_redirects));
             
    return status;
}


STATUS SetOptionalOption_HttpURL(FLM_SESSION  *flm_session_handle,void *value)
{

    STATUS             status = OK;                
    
    strncpy((char *)flm_session_handle->network_opts.url, (char *)value,strlen((char *)value));
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s Set URL to [%s] ",
             status== OK ?"Succesfully":"Failed to",
            ((char *)flm_session_handle->network_opts.url == NULL ?
             "NULL" : (char *)flm_session_handle->network_opts.url)));
    return status;            
}

STATUS SetOptionalOption_DownloadPriority(FLM_SESSION  *flm_session_handle,void *value)
{                   
    OFS_OBJ_PROPERTY   obj_property;
    STATUS             status = NOT_OK;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    STATUS             bind_status = NOT_OK;
#endif

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    /*Set the Download Priority of the object*/
    obj_property.type = OFS_OBJECT_DOWNLOAD_PRIORITY;
    obj_property.property.obj_download_priority.download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_HIGH;
    
    switch(*(FLM_SESSION_TYPE*)(value))
    {
        case FLM_SESSION_TYPE_PDL:
            obj_property.property.obj_download_priority.download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_MEDIUM;
            break;
            
        case FLM_SESSION_TYPE_ABR_RECORD: 
        case FLM_SESSION_TYPE_ABR_PLAY:
        case FLM_SESSION_TYPE_ABR_PLAY_RECORD:
        case FLM_SESSION_TYPE_TS_STREAMING:
        case FLM_SESSION_TYPE_NON_TS_SREAMING:
            obj_property.property.obj_download_priority.download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_HIGH;
            break;
            
        case FLM_SESSION_TYPE_INVALID: /*lint warning. Handle the case in future. Refer CQ 1142771 */
            break;
            
        default:
            break;
    }
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,&obj_property);

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "%s Set Download Priority to [%d] for session type [%d]",
                status== OK ?"Succesfully":"Failed to",
                obj_property.property.obj_download_priority.download_priority,*(FLM_SESSION_TYPE*)(value),status));

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    /*Set the Network interface Binding Preference of the object*/

    if (*(FLM_SESSION_TYPE*)(value) == FLM_SESSION_TYPE_PDL)
    {
        /*In case of co-existing network interfaces, set the preferred network interface to which PDL content download 
        will be bound to.
        [For Viasat, pref1 = Wifi, pref2 =Ethernet]*/
        obj_property.type = OFS_SOCKET_BINDING_PREFERENCE;
        obj_property.property.ofs_http_interface_preference.nw_pref[0] = WIFI_DEV;
        obj_property.property.ofs_http_interface_preference.nw_pref[1] = ETHERNET_DEV;

        bind_status  = APIOfsSetObjectProperty(
                                            flm_session_handle->object_opts.obj_tag,
                                            &obj_property);

        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "%s Set Binding Preference for session type [%d]",
                bind_status== OK ?"Succesfully":"Failed to",
                *(FLM_SESSION_TYPE*)(value)));

        status |= bind_status;
    }


    if (*(FLM_SESSION_TYPE*)(value) == FLM_SESSION_TYPE_ABR_PLAY)
    {
        /*In case of co-existing network interfaces, set the network interface to which OTT
        will be bound to.
        [For Viasat, OTT traffic will be bound and restricted to Wi-Fi with no fall-back option to Ethernet]*/

        obj_property.type = OFS_SOCKET_BINDING_PREFERENCE;
        obj_property.property.ofs_http_interface_preference.nw_pref[0] = WIFI_DEV;
        obj_property.property.ofs_http_interface_preference.nw_pref[1] = INVALID_DEV;

        bind_status  = APIOfsSetObjectProperty(
                                            flm_session_handle->object_opts.obj_tag,
                                            &obj_property);

        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "%s Set Binding Preference for session type [%d]",
                bind_status== OK ?"Succesfully":"Failed to",
                *(FLM_SESSION_TYPE*)(value)));

        status |= bind_status;
    }
#endif

    return status;

}


STATUS SetOptionalOption_AddlnHttpHdr(FLM_SESSION  *flm_session_handle,void *value)
{
                    
    UBYTE               value_str[80] = {0};
    OFS_OBJ_PROPERTY    obj_property;
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_HEADER_ENTRY_EX;
    strncpy( (char *)value_str, (char *)value, strlen((char *)value) );
    obj_property.property.one_header_entry.entry = value_str;
    obj_property.property.one_header_entry.entry_length = strlen((char *)value_str);


    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag, &obj_property);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "%s set Additional Header to [%s]",
             status== OK ?"Succesfully":"Failed to",
            ((char *)obj_property.property.one_header_entry.entry == NULL ?  
             "NULL" : (char *)obj_property.property.one_header_entry.entry)));
             
    return status;

}

STATUS SetOptionalOption_ChunkReqdDuringError(FLM_SESSION  *flm_session_handle,void *value)
{
    OFS_OBJ_PROPERTY    obj_property;                 
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));


    obj_property.type = OFS_HTTP_RESPONSE_INFO;

    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag, &obj_property);

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "%s set Last chunk of data required during socket error",
             status== OK ?"Succesfully":"Failed to"));
            
    return status;

}


STATUS SetOptionalOption_IdleTimeOut(FLM_SESSION  *flm_session_handle,void *value)
{
    OFS_OBJ_PROPERTY   obj_property;  
    STATUS              status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
    
    flm_session_handle->network_opts.obj_timeout = (ULONG)(((ULONG*)(value)));
    obj_property.type = OFS_OBJECT_TIMEOUT;
    obj_property.property.obj_timeout.timeout = (ULONG)(((ULONG*)(value)));
    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,&obj_property);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,"%s Set HTTP Timeout to [%d] ",
             status== OK ?"Succesfully":"Failed to",
             obj_property.property.obj_timeout.timeout));
             
    return status;

}

/*******************************************************************************
 *
 *  Function Name : SetOptionalOption_ReadOperationTimeout
 *  Description   : Sets the absolute timeout value in the flm session
 *
 *  Parameters    : timeout  :- Absolute timeout in milli seconds
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS SetOptionalOption_ReadOperationTimeout(FLM_SESSION  *flm_session_handle,void *value)
{
    STATUS   status = OK;

    if(((ULONG)(((ULONG*)(value)))) > 0)
    {
        flm_session_handle->object_opts.absolute_time = (ULONG)(((ULONG*)(value)));
        FLM_MSG((FLM_LEVEL_INFO,INS_FILE_LINE,__func__,
                 "Read Operation Timeout value [%u] ",flm_session_handle->object_opts.absolute_time));       
    }

    return status;

}

STATUS SetOptionalOption_HttpHeadRequest(FLM_SESSION  *flm_session_handle,void *value)
{             
    OFS_OBJ_PROPERTY   obj_property;  
    STATUS             status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_HEAD_REQUEST;

    status = APIOfsSetObjectProperty(flm_session_handle->object_opts.obj_tag,&obj_property);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             " %s set HTTP head request support required",
             status== OK ?"Succesfully":"Failed to"));

    return status;
}

STATUS SetOptionalOption_Dummy(FLM_SESSION  *flm_session_handle,void *value)
{
    STATUS status = OK;

    return status;
}



STATUS GetRedirectedURL(FLM_SESSION  *flm_session_handle , void *value)
{
    STATUS status = NOT_OK;

    strcpy((char *)value,(const char *)flm_session_handle->info_opts.redirected_url);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
              " Redirected URL is %s ",
              ((char *)value == NULL ? "NULL" : (char *)value)));
              
    status = OK;

    return status;

}

STATUS GetContentLength(FLM_SESSION  *flm_session_handle , void *value)
{
    OFS_OBJ_PROPERTY  obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};    /*The content length is ULONG ULONG max value 2^64
                                                                                                                  *which can have max 20 char*/
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;     /* Length of content length */
    STATUS status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    /* CQ ULive00899681 - FLM changes to support ABR library */
    obj_property.type = OFS_HTTP_HEADER_ENTRY;
    obj_property.property.one_header_entry.entry = content_len_hdr;
    obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
    obj_property.property.one_header_entry.value_length = &content_str_len;
    obj_property.property.one_header_entry.value = content_len_str;

    status = APIOfsGetObjectProperty(flm_session_handle->object_opts.obj_tag, &obj_property);
    if (status == OK)
    {
        *((ULONG *)(value)) = atoi((const char *)content_len_str);
    }
    else
    {
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
                                              "Error return APIOfsGetObjectProperty "));
    }
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Content Length is [%d] ",value));


    return status;
    
}

STATUS GetResponseCode(FLM_SESSION  *flm_session_handle , void *p_value)
{
    OFS_OBJ_PROPERTY  obj_property;
    ULONG response_code = 0;
    STATUS status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_RESPONSE_CODE;
    obj_property.property.response_code.response_code = response_code;

    status = APIOfsGetObjectProperty(flm_session_handle->object_opts.obj_tag, &obj_property);
    if (status == OK)
    {
        *((ULONG *)(p_value)) = obj_property.property.response_code.response_code;
    }
    else
    {
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
                                              "Error return APIOfsGetObjectProperty "));
    }
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "response_code is [%d] response_code=%ld ",p_value,obj_property.property.response_code.response_code));

    return status; 
}

STATUS GetDummy(FLM_SESSION  *flm_session_handle,void *value)
{
    STATUS status = NOT_OK;

    return status;
}

STATUS Register_FLM_Callback(void)
{
    STATUS          status = OK;    
    static BOOLEAN  rp_configured_flag = FALSE;

#ifndef ENABLE_IP_MPF_SUPPORT
    IP_NETWK_IFACE ethernet_ntwkif_config;
    ethernet_ntwkif_config.ifType = IP_IF_ETHERNET;
#endif /* ENABLE_IP_MPF_SUPPORT */

    if(FALSE == rp_configured_flag)
    {
#ifndef ENABLE_IP_MPF_SUPPORT
        //status = APIOfsRegisterClient(FLM_Callback); 
        status = APIOfsConfigReturnPathEx(&ethernet_ntwkif_config, FLM_Callback);
#else
        //TODO: Use NCM interface to configure return path.
        status = OK;
#endif /* ENABLE_IP_MPF_SUPPORT */

        if (OK == status)
        {
            rp_configured_flag = TRUE;
#ifdef APP_FFEXTRACT
            APIOfsConfigUserAgentEx("CISCO",FLM_Callback);
#endif
        }

        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
                 " %s ",(OK == status)?"Successful":"Failed"));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_OPEN
 *  Description   : Processes OPEN event 
 *
 *  Parameters    : payload
 *  Returns       :STATUS :- OK/NOT depending on success/failure
 *
 ******************************************************************************/
 /* RC: check whether registering client can move to FLM task init */ 
STATUS Process_Ev_OPEN(void *payload)
{
    STATUS          status = OK;
    FLM_SESSION     *flm_session_handle = NULL;    
    PL_FLM_OPEN     *open_pld = (PL_FLM_OPEN *)payload;
  
    status = Register_FLM_Callback();
    
    if (OK == status)
    {
        flm_session_handle = (FLM_SESSION *)GetFreeFlmSessionHandle();    
    
        if (flm_session_handle != NULL)
        {
            flm_session_handle->flm_callback_obj = open_pld->cb_ptr;
            flm_session_handle->flm_callback_obj->handle = (FLM_Handle)flm_session_handle;
            flm_session_handle->flm_callback_obj->vft.nfyOpen(flm_session_handle->flm_callback_obj, E_FLM_OK);
        }
        else
        {
            status = NOT_OK;       
            open_pld->cb_ptr->vft.nfyOpen(open_pld->cb_ptr, E_FLM_INTERNAL_ERROR);

            FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"ERROR - nfyOpen() Error!!! "));
        }
    }    

    return status;

}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_SET_OPT
 *  Description   : Processes Set Opt  event
 *
 *  Parameters    :  payload
 *                        
 *  Returns       :STATUS :- OK/NOT depending on success/failure
 *
 ******************************************************************************/
STATUS Process_Ev_SET_OPT(void *payload)

{
    STATUS ret_status               = OK;
    PL_FLM_SET_OPTIONS *pld_flm_opt = (PL_FLM_SET_OPTIONS *)payload;
    FLM_SESSION* flm_session_handle = (FLM_SESSION *)pld_flm_opt->handle;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "On State [%s]",StateName(flm_session_handle->flm_current_state)));

    
    ret_status  = f_set_opt_handlers[flm_session_handle->flm_current_state](pld_flm_opt,flm_session_handle);

    return ret_status;

}

STATUS Process_Ev_SET_OPT_On_St_READ_HEADER_DONE(PL_FLM_SET_OPTIONS *pld_flm_opt ,
                                                                        FLM_SESSION* flm_session_handle)
{
   STATUS ret_status = NOT_OK;
   
    /* in case of non ts , avcu will be doing setopt with different range request , hence we need to create a new HTTP Request
                Thus we need to close OFSObject and create a new one */
                
    /* But in case of ABR, entire file will be read in smaller chunks with smaller timeout ,
               this timeout will be reset for every FLM read, so when timeout is set we will not close ofsobject 
               so that previous data resides in OFS and we will continue reading from that point*/
               
    if (IsReadTimeoutSet(pld_flm_opt->flm_optlist) == FALSE)
    {
         ret_status = APIOfsObjectCloseEx(flm_session_handle->object_opts.obj_tag, FLM_Callback);
         
         FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 "Tag [0x%x] closed with status [%d]",
                 flm_session_handle->object_opts.obj_tag, ret_status));
                 
         if(OK == ret_status)
         {
             flm_session_handle->object_opts.obj_tag = 0;
             flm_session_handle->flm_current_state = FLM_SETOPT_DONE;
         }
    }

    ret_status = Process_Ev_SET_OPT_On_St_DEFAULT(pld_flm_opt,flm_session_handle);


    return ret_status;
}

STATUS Process_Ev_SET_OPT_On_St_DEFAULT(PL_FLM_SET_OPTIONS *pld_flm_opt ,
                                                         FLM_SESSION* flm_session_handle)
{
    STATUS          ret_status = NOT_OK;
    
    ret_status = SetupFlmOptionsAndOpenOfsObject(flm_session_handle, pld_flm_opt->flm_optlist);

    return ret_status;

}

/************************************************************************************************
*  Name         : Process_Ev_GET_OPT
*  Description  : Polpulates the FLM INFO options and notifies the client.
*
*
*  @return      : void
    **********************************************************************************************/
STATUS Process_Ev_GET_OPT(void *payload)

{
    USHORT              count = 0;
    STATUS              status = NOT_OK;    
    PL_FLM_GET_OPTIONS  *pld_flm_get_options = (PL_FLM_GET_OPTIONS *)payload;
    FLM_SESSION         *flm_session_handle = (FLM_SESSION  *)pld_flm_get_options->handle;
    FLM_INFO_VALUE_LIST *list = pld_flm_get_options->flm_infolist;  
    FLM_STATUS          notify_status = E_FLM_INTERNAL_ERROR; 

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
               "On State [%s]",StateName(flm_session_handle->flm_current_state)));

    for (count = 0; count < (list->count); count++)
    {
        status = f_get_opt_handlers[list->infoValues[count].info](flm_session_handle,
                                                                 (char *)list->infoValues[count].value);
    }

    if(OK == status)
    {
        notify_status = E_FLM_OK;
    }

    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
              "nfyGetInfo() with status [%d] !!! ",
              notify_status));

    flm_session_handle->flm_callback_obj->vft.nfyGetInfo(flm_session_handle->flm_callback_obj,notify_status);

    return status;
}



/*********************************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER
 *  Description   : Processes READ_HEADER event  
 *
 *  Parameters    :  payload
 *  Returns       :void
 *
 *********************************************************************************************/
STATUS Process_Ev_READ_HEADER(void *payload)
{
    STATUS status = OK;

    PL_FLM_READ_HEADER* pld_flm_read_header = (PL_FLM_READ_HEADER *)payload;
    FLM_SESSION* flm_session_handle  =(FLM_SESSION *)(pld_flm_read_header->handle);

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
               "On State [%s]",StateName(flm_session_handle->flm_current_state)));

    
    f_read_header_handlers[flm_session_handle->flm_current_state](pld_flm_read_header,flm_session_handle);

    return status; 
}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_On_St_SETOPT_DONE
 *  Description   : Processes READ_HEADER event in state SETOPT_DONE
 *
 *  Parameters    : pld_flm_read_header  :- payload
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
 /*RC:write a function update_state*/
STATUS Process_Ev_READ_HEADER_On_St_SETOPT_DONE(PL_FLM_READ_HEADER *pld_flm_read_header,
                                                                      FLM_SESSION *flm_session_handle)

{
    STATUS ret_status;
    UBYTE open_mode[] = "r";

    flm_session_handle->object_opts.client_buffer = pld_flm_read_header->buf;
    flm_session_handle->object_opts.client_buffer_size = pld_flm_read_header->length;
       
    FLMSetAlarm(&(flm_session_handle->object_opts.absolute_timer_id) ,
                  flm_session_handle->object_opts.absolute_time,
                  FLMReadHeaderTimeoutCB);

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "Alarm tag [%d]",flm_session_handle->object_opts.absolute_timer_id));
             
    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "URL [%s]",flm_session_handle->network_opts.url));

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "Tag [0x%x], flm_session_handle [0x%x]",flm_session_handle->object_opts.obj_tag,flm_session_handle));             

    if((ret_status = APIOfsObjectOpenEx(flm_session_handle->network_opts.url,
                                         open_mode,
                                         0,
                                         flm_session_handle->object_opts.obj_tag,
                                         FLM_Callback)) != OK)
    {
       Handle_ReadHeader_Error(flm_session_handle);
    }
    else
    {
        flm_session_handle->flm_current_state = FLM_OPEN_DONE_AWAITING_HEADER;
    }

    FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
             "APIOfsObjectOpenEx call %s !!!",
             ret_status== OK ?"Succesful":"Failed"));

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT
 *  Description   : Processes READ_HEADER event in state HEADER_TIMED_OUT
 *
 *  Parameters    : pld_flm_read_header  :- payload
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT(PL_FLM_READ_HEADER *pld_flm_read_header,
                                                                              FLM_SESSION  *flm_session_handle)
{
    STATUS status = OK;
    /*initialize the client buffer*/
    flm_session_handle->object_opts.client_buffer = pld_flm_read_header->buf;
    flm_session_handle->object_opts.client_buffer_size = pld_flm_read_header->length;

    /*set alarm with core with appropriate delay for flm timeout callback*/
    FLMSetAlarm(&(flm_session_handle->object_opts.absolute_timer_id) ,
                flm_session_handle->object_opts.absolute_time,
                FLMReadHeaderTimeoutCB);
                
    /*Move the state*/
    flm_session_handle->flm_current_state = FLM_OPEN_DONE_AWAITING_HEADER;

    return status;

}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_HTTP_ERROR
 *  Description   : Processes READ_HEADER event in state HEADER_TIMED_OUT_HTTP_ERROR
 *
 *  Parameters    : pl_req_ack_no_reply  :- payload
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_ERROR(
                                                                PL_FLM_READ_HEADER *pld_flm_read_header,
                                                                FLM_SESSION  *flm_session_handle
                                                                )
{
    STATUS status = OK;
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);

    /*Notify error occured to the client*/
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                           0,
                                                           E_FLM_HTTP_ERROR); 

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_HTTP_SUCCESS
 *  Description   : Processes READ_HEADER event in state HEADER_TIMED_OUT_HTTP_SUCCESS
 *
 *  Parameters    : pld_flm_read_header  :- payload
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS(
                                                PL_FLM_READ_HEADER *pld_flm_read_header,
                                                FLM_SESSION  *flm_session_handle)
{
    OFS_OBJ_PROPERTY   obj_property;
    char* header_buf = pld_flm_read_header->buf;
    ULONG  header_buf_len  = pld_flm_read_header->length;
    STATUS status = NOT_OK;
    
    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));


    obj_property.type = OFS_HTTP_HEADER_FULL;
    obj_property.property.full_http_header.header_full = (UBYTE *)header_buf;
    obj_property.property.full_http_header.full_header_length = &header_buf_len;

    status = APIOfsGetObjectProperty( flm_session_handle->object_opts.obj_tag, &obj_property );

    if(status != OK )
    {
        FLM_MSG((FLM_LEVEL_ERR,INS_FILE_LINE,__func__,
                 "ERROR!!! APIOfsGetObjectProperty OFS_HTTP_HEADER_FULL "));
    }
    else
    {
        FLM_MSG((FLM_LEVEL_INFO,INS_FILE_LINE,__func__,
                 "Got Header. State =  FLM_READ_HEADER_DONE"));
        
        flm_session_handle->flm_current_state = FLM_READ_HEADER_DONE;
    }

    return status;
}

STATUS Process_Ev_READ_HEADER_On_St_DUMMY(PL_FLM_READ_HEADER* pld_flm_read_header ,
                                                             FLM_SESSION* flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));                

    return NOT_OK;
}


/*****************************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA
 *  Description   : Processes READ_DATA event  
 *
 *  Parameters    : flm_session_handle :- FLM session
 *              pld_flm_read_data :- payload
 *  Returns       :void
 *
 ******************************************************************************************/
STATUS Process_Ev_READ_DATA(void *payload)
{
    STATUS status = OK;

    PL_FLM_READ_DATA* pld_flm_read_data = (PL_FLM_READ_DATA* )payload;
    FLM_SESSION* flm_session_handle = (FLM_SESSION* )(pld_flm_read_data->handle);
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
        "On State [%s]",StateName(flm_session_handle->flm_current_state)));
        
    (void)f_read_data_handlers[flm_session_handle->flm_current_state](pld_flm_read_data,flm_session_handle);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA_On_St_SETOPT_DONE
 *  Description   : Processes READ_DATA event in state SETOPT_DONE
 *
 *  Parameters    : pld_flm_read_data  :- payload
 *                         flm_session_handle :- FLM Session handle
 *  Returns       :STATUS :- OK/NOT depending on success/failure
 *
 ******************************************************************************/
STATUS Process_Ev_READ_DATA_On_St_SETOPT_DONE(PL_FLM_READ_DATA* pld_flm_read_data ,
                                                                   FLM_SESSION* flm_session_handle )
{
    STATUS status = OK;
    UBYTE open_mode[2] = "r";

    flm_session_handle->object_opts.client_buffer = pld_flm_read_data->buf;
    flm_session_handle->object_opts.client_buffer_size = pld_flm_read_data->length;
    
    /*Set alarm callback with core with the appropriate delay*/
    FLMSetAlarm(&(flm_session_handle->object_opts.absolute_timer_id ), 
                flm_session_handle->object_opts.absolute_time,
                FLMReadDataTimeoutCB);
    
    if((status = APIOfsObjectOpenEx(flm_session_handle->network_opts.url,
                                    open_mode,
                                    0,
                                    flm_session_handle->object_opts.obj_tag,
                                    FLM_Callback)) != OK)
    {                
        flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                              0,
                                                              E_FLM_INTERNAL_ERROR);
    }
    else
    {
        flm_session_handle->flm_current_state = FLM_OPEN_DONE_AWAITING_DATA;
    }
    
    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
            "APIOfsObjectOpenEx call %s ",
            status==OK ?"Successful":"Failed"));


    return status;

}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA_On_St_READ_HEADER_DONE
 *  Description   : Processes READ_DATA event in state READ_HEADER_DONE
 *
 *  Parameters    : pld_flm_read_data  :- payload
 *                         flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_DATA_On_St_READ_HEADER_DONE(PL_FLM_READ_DATA* pld_flm_read_data,
                                                                           FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;  
    
    /*Set alarm callback with core with the appropriate delay*/
    FLMSetAlarm(&(flm_session_handle->object_opts.absolute_timer_id ), 
                flm_session_handle->object_opts.absolute_time,
                FLMReadDataTimeoutCB);

    flm_session_handle->flm_current_state = FLM_AWAITING_DATA_FROM_OFS;
    
    FLM_MSG((FLM_LEVEL_NOISE, INS_FILE_LINE,__func__,
              "Read Data for tag[0x%x]",
               flm_session_handle->object_opts.obj_tag));

    APIOfsReadObject(flm_session_handle->object_opts.obj_tag,
                     (UBYTE *)pld_flm_read_data->buf,
                     pld_flm_read_data->length);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA_On_St_ERROR_OCCURED
 *  Description   : Processes READ_DATA event in state ERROR_OCCURED
 *
 *  Parameters    : 
 *                         flm_session_handle :- FLM Session handle
 *  Returns       : void
 ******************************************************************************/
STATUS  Process_Ev_READ_DATA_On_St_ERROR_OCCURED(PL_FLM_READ_DATA* pld_flm_read_data,
                                                                        FLM_SESSION* flm_session_handle )
{
    STATUS status = OK;
    /* Whether the error occured is an http or other, needs to be decided. */
    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,
            "nfyReadData() FLM_ERROR_OCCURED!!! "));
            
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_INTERNAL_ERROR);
    return status;
}


STATUS Process_Ev_READ_DATA_On_St_DUMMY(PL_FLM_READ_DATA* pld_flm_read_data  ,
                                                               FLM_SESSION* flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));                

    return NOT_OK;
}
/******************************************************************************************
 *
 *  Function Name : Process_Ev_SUSPEND
 *  Description   : Processes SUSPEND event in 
 *
 *  Parameters  :        pl_suspend_sess :- payload
 *  Returns       :void
 *
 *******************************************************************************************/
STATUS Process_Ev_SUSPEND(void *payload)
{
    STATUS status = NOT_OK;

    PL_FLM_SUSPEND_SESSION* pl_suspend_sess = (PL_FLM_SUSPEND_SESSION *)payload;
    FLM_SESSION* flm_session_handle=(FLM_SESSION *)(pl_suspend_sess->handle);

    /* FLM suspend Implementation */
        
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
        "On State [%s]",StateName(flm_session_handle->flm_current_state)));

    f_suspend_handlers[flm_session_handle->flm_current_state](flm_session_handle);

    return status;    
}

/***********************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA
 *  Description   : Processes ABORT event in OPEN_DONE_AWAITING_DATA state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ************************************************************************************************/
STATUS Process_Ev_SUSPEND_On_St_OPEN_DONE_AWAITING_DATA(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    flm_session_handle->flm_current_state = FLM_SUSPENDING_DOWNLOAD;
    
    /*call suspend to pause the download in ofs and http. once read is called, data download will be resumed*/
    status = APIOfsSuspendDownload(flm_session_handle->object_opts.obj_tag, FLM_Callback);

    FLM_MSG((FLM_LEVEL_NOISE, INS_FILE_LINE,__func__,
            "Exit status = %d",status)); 
            
    return status;
}
/***********************************************************************************************
 *
 *  Function Name : Process_Ev_SUSPEND_On_St_DUMMY
 *  Description   : Processes Suspend event in Dummy state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ************************************************************************************************/

STATUS Process_Ev_SUSPEND_On_St_DUMMY(FLM_SESSION* flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));

    return NOT_OK;
}



/******************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT
 *  Description   : Processes ABORT event in 
 *
 *  Parameters  :        pl_abort_sess :- payload
 *  Returns       :void
 *
 *******************************************************************************************/
STATUS Process_Ev_ABORT(void *payload)
{
    STATUS status = OK;

    PL_FLM_ABORT_SESSION* pl_abort_sess = (PL_FLM_ABORT_SESSION *)payload;
    FLM_SESSION* flm_session_handle=(FLM_SESSION *)(pl_abort_sess->handle);

    /* CQ 959940 FLM Abort Implementation for Fast trick mode */
        
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
        "On State [%s]",StateName(flm_session_handle->flm_current_state)));
        
    if(APIOfsObjectCloseEx(flm_session_handle->object_opts.obj_tag, FLM_Callback) != OK)
    {
        flm_session_handle->flm_current_state = FLM_ABORTED;
    
        flm_session_handle->object_opts.obj_tag = 0;
    
        flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 " Calling nfyAbort with E_FLM_OK "));
    }

    f_abort_handlers[flm_session_handle->flm_current_state](flm_session_handle);

    return status;
}
/*******************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_HEADERs
 *  Description   : Processes ABORT event in OPEN_DONE_AWAITING_HEADER state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *******************************************************************************************/
STATUS Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_HEADER(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);
    flm_session_handle->flm_current_state = FLM_ABORTING_READ_HEADER_IN_PROGRESS;
    
    return status;
}
/**********************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_HEADER_TIMED_OUT
 *  Description   : Processes ABORT event in HEADER_TIMED_OUT state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *********************************************************************************************/
STATUS Process_Ev_ABORT_On_St_HEADER_TIMED_OUT(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ABORTING_READ_HEADER_IN_PROGRESS;
    
    return status;
}

/**********************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_READ_DATA_TIMED_OUT
 *  Description   : Processes ABORT event in READ_DATA_TIMED_OUT state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *********************************************************************************************/
STATUS Process_Ev_ABORT_On_St_READ_DATA_TIMED_OUT(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ABORTING_READ_DATA_IN_PROGRESS;
    
    return status;
}


/***********************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA
 *  Description   : Processes ABORT event in OPEN_DONE_AWAITING_DATA state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ************************************************************************************************/
STATUS Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    flm_session_handle->flm_current_state = FLM_ABORTING_READ_DATA_IN_PROGRESS;
    
    return status;
}

STATUS Process_Ev_ABORT_On_St_DEFAULT(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    flm_session_handle->flm_current_state = FLM_ABORTED;

    flm_session_handle->object_opts.obj_tag = 0;

    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             " Calling nfyAbort with E_FLM_OK "));
    
    return status;
}


/************************************************************************************************
 *
 *  Function Name : Process_Ev_ABORT_On_St_READ_HEADER_DONE
 *  Description   : Processes ABORT event in READ_HEADER_DONE state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ************************************************************************************************/
STATUS Process_Ev_ABORT_On_St_READ_HEADER_DONE(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ABORTED;   
    
    flm_session_handle->object_opts.obj_tag = 0;
    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             " Calling nfyAbort with E_FLM_OK "));
    
    return status;
}

STATUS Process_Ev_ABORT_On_St_DUMMY(FLM_SESSION* flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));

    return NOT_OK;
}

/**************************************************************************************************
 *
 *  Function Name : Process_Ev_CLOSE
 *  Description   : Processes CLOSE event 
 *
 *  Parameters    :   payload
 *  Returns       :void
 *
 ****************************************************************************************************/
STATUS Process_Ev_CLOSE(void *payload)
{
    STATUS status = OK;

    PL_FLM_CLOSE_SESSION* pl_close_sess = (PL_FLM_CLOSE_SESSION *)payload;
    FLM_SESSION* flm_session_handle = (FLM_SESSION *)(pl_close_sess->handle);
        
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
        "On State [%s]",StateName(flm_session_handle->flm_current_state)));
    
    f_close_handlers[flm_session_handle->flm_current_state](flm_session_handle);
    
    return status;
}

/****************************************************************************************************
 *
 *  Function Name : Process_Ev_CLOSE_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes CLOSE event in READ_DATA_IN_PROGRESS state
 *
 *  Parameters    :
 *  Returns       :void
 *
 *****************************************************************************************************/
STATUS Process_Ev_CLOSE_On_St_ABORTING_READ_DATA_IN_PROGRESS(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__," Suspicious wrong call"));
    
    return status;
}

/****************************************************************************************************
 *
 *  Function Name : Process_Ev_CLOSE_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes CLOSE event in READ_HEADER_IN_PROGRESS state
 *
 *  Parameters    :
 *  Returns       :void
 *
 *****************************************************************************************************/
STATUS Process_Ev_CLOSE_On_St_ABORTING_READ_HEADER_IN_PROGRESS(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__," Suspicious wrong call"));
    
    return status;
}
/*****************************************************************************************************
 *
 *  Function Name : Process_Ev_CLOSE_On_St_ABORTED
 *  Description   : Processes CLOSE event in ABORTED state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *****************************************************************************************************/
STATUS Process_Ev_CLOSE_On_St_ABORTED(FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    FLM_CallbackObject *flm_callback_obj = flm_session_handle->flm_callback_obj;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Calling nfyClose with E_FLM_OK "));
    
    FreeFlmSessionHandle((FLM_Handle)flm_session_handle);
    flm_callback_obj->vft.nfyClose(flm_callback_obj, E_FLM_OK);
    
    return status;
}

STATUS Process_Ev_CLOSE_On_St_DEFAULT(FLM_SESSION* flm_session_handle )
{
    STATUS status = OK;
    FLM_CallbackObject *flm_callback_obj = flm_session_handle->flm_callback_obj;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Calling nfyClose with E_FLM_OK "));    
    APIOfsObjectCloseEx(flm_session_handle->object_opts.obj_tag, FLM_Callback);
    FreeFlmSessionHandle((FLM_Handle)flm_session_handle);
    flm_callback_obj->vft.nfyClose(flm_callback_obj, E_FLM_OK);
    
    return status;
}

/*****************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY
 *  Description   : Processes REQUEST_ACK_NO_REPLY event 
 *
 *  Parameters    :- payload
 *  Returns       :void
 *
 ******************************************************************************************************/
/*RC:change to Rwesponse_rcvd_with_zero_content_length*/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY(void *payload)
{
    STATUS status = OK;

    PL_FLM_REQUEST_ACK_NO_REPLY* pl_flm_pl = (PL_FLM_REQUEST_ACK_NO_REPLY *)payload;
    PL_OFS_REQUEST_ACK_NO_REPLY* pl_req_ack_no_reply = &pl_flm_pl->http_ofs_payload;
    
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_req_ack_no_reply->object_tag);
   
    
    if ((flm_session_handle != NULL) &&
        (flm_session_handle->flm_current_state != FLM_ABORTED))
    {
        flm_session_handle->error_value = ERR_OFS_UNSPECIFIED;


        /* if an object aquisition is in progress and abort is called then it may happen that
           we will get EV_FLM_REQUEST_ACK_NO_REPLY (as it was already posted by HTTPC/OFS),
           in cases like this we should notify client that read is aborted and we should maintain
           flm state as ERROR. */
       FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "On State [%s]",StateName(flm_session_handle->flm_current_state)));

        (void)f_req_ack_no_reply_handlers[flm_session_handle->flm_current_state](flm_session_handle);

    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_HEADER_TIMED_OUT
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in state HEADER_TIMED_OUT
 *
 *  Parameters    :  flm_session_handle :- FLM Session
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_HEADER_TIMED_OUT(FLM_SESSION  *flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR;
    flm_session_handle->error_value = ERR_OFS_UNSPECIFIED;
    
    return status;
}

/****************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_HEADER
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in OPEN_DONE_AWAITING_HEADER state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *****************************************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_HEADER
                                                                                    (FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    /* Whether the error occured is an http or other, needs to be decided. */
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_HTTP_ERROR);
    return status;
}
/******************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_DATA
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in OPEN_DONE_AWAITING_DATA state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ******************************************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_DATA
                                                                                (FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    /* Whether the error occured is an http or other, needs to be decided. */
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_HTTP_ERROR);
    return status;
}
/******************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in ABORTING_READ_HEADER_IN_PROGRESS state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ******************************************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_HEADER_IN_PROGRESS
                                                                            (FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyReadHeader with E_FLM_READ_ABORTED "));
             
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_READ_ABORTED);
    flm_session_handle->object_opts.obj_tag = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyAbort with E_FLM_OK "));

    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);

    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;

    return status;
}
/******************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in ABORTING_READ_DATA_IN_PROGRESS state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 *******************************************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_DATA_IN_PROGRESS 
                                                                            (FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyReadData with E_FLM_READ_ABORTED "));

    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyAbort with E_FLM_OK "));
     
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_REQUEST_ACK_NO_REPLY_On_St_READ_DATA_DONE
 *  Description   : Processes REQUEST_ACK_NO_REPLY event in READ_DATA_DONE state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *
 ********************************************************************************************************/
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_READ_DATA_DONE(
                                                                    FLM_SESSION * flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}

STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY(FLM_SESSION* flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));                

    return NOT_OK;
}


/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED
 *  Description   : Processes OBJECT_NOT_ACQUIRED event 
 *
 *  Parameters    : payload
 *  Returns       :void
 *
 ********************************************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED(void *payload)
{
    STATUS status = OK;

    PL_FLM_OBJECT_NOT_ACQUIRED* pl_flm_pl = (PL_FLM_OBJECT_NOT_ACQUIRED *)payload;
    PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired = &pl_flm_pl->http_ofs_payload;
       
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_obj_not_acquired->object_tag);  
     
    
    if ((flm_session_handle != NULL) &&
        (flm_session_handle->flm_current_state != FLM_ABORTED))
    {
        flm_session_handle->error_value = pl_obj_not_acquired->status;
    
        if ((ERR_OFS_OBJECT_REDIRECTED == flm_session_handle->error_value) ||
            (ERR_OFS_OBJECT_MOVED == flm_session_handle->error_value))
        {
            PRINT_ON_CONDITION(((strlen((const char *)pl_obj_not_acquired->additional_info)) >
                                (sizeof(flm_session_handle->info_opts.redirected_url))));
                               
            strcpy( (char *)flm_session_handle->info_opts.redirected_url,
                    (const char *)pl_obj_not_acquired->additional_info);
        }

        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                  "On State [%s]",StateName(flm_session_handle->flm_current_state)));
        
        FLM_MSG((FLM_LEVEL_ERR, INS_FILE_LINE,__func__,"INFORMATION !!! EV_OFS_OBJECT_NOT_ACQUIRED ofs error = %d  ", flm_session_handle->error_value));

        f_object_not_acquired_handlers[flm_session_handle->flm_current_state](pl_obj_not_acquired,flm_session_handle);

    }

    return status;

}
/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_READ_DATA_DONE
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in READ_DATA_DONE state
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ********************************************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_READ_DATA_DONE
                                    (PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/********************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in ABORTING_READ_HEADER_IN_PROGRESS state
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 *********************************************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
                                    (PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyReadHeader with E_FLM_READ_ABORTED "));

             
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
         "Calling nfyAbort with E_FLM_OK "));
         
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;

    return status;
}
/********************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in ABORTING_READ_DATA_IN_PROGRESS state
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *********************************************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS
                                    (PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyReadData with E_FLM_READ_ABORTED "));
    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "Calling nfyAbort with E_FLM_OK "));

    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_HEADER_TIMED_OUT
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in state HEADER_TIMED_OUT
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                         FLM_SESSION  *flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_HEADER_TIMED_OUT
                                        (PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                         FLM_SESSION  *flm_session_handle)
{
    STATUS status = OK;

    /* Now move the state to FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR, now if application
           calls readHeader again, we would be giving the error immediately.
       */
       
     flm_session_handle->flm_current_state = FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR;

    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DATA_TIMED_OUT
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in state DATA_TIMED_OUT
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DATA_TIMED_OUT
                                        (PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired,
                                         FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    /* Whether the error occured is an http or other, needs to be decided. */
    
    flm_session_handle->flm_current_state = FLM_READ_DATA_DONE;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "Calling nfyReadData with E_FLM_TIMED_OUT "));

    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_TIMED_OUT);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_AWAITING_DATA_FROM_OFS
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in state AWAITING_DATA_FROM_OFS
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_AWAITING_DATA_FROM_OFS
                                        (PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired,
                                         FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;    
       
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);

    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    /* Whether the error occured is an http or other, needs to be decided. */
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "Calling nfyReadData with E_FLM_HTTP_ERROR "));
            
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                                          0,
                                                                          E_FLM_HTTP_ERROR);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER
 *  Description   : Processes OBJECT_NOT_ACQUIRED event in state OPEN_DONE_AWAITING_HEADER
 *
 *  Parameters    : PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                                     FLM_SESSION  *flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER
                                                    (PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,
                                                     FLM_SESSION  *flm_session_handle)
{
      STATUS status = OK;
      
      FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);

       /*init timer related variables*/
       flm_session_handle->object_opts.absolute_timer_id = API_TIMER_ID_INVALID;
       flm_session_handle->object_opts.absolute_time = 0;

       /*Move the state to error occured.*/
       flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
       
       /* Whether the error occured is an http or other, needs to be decided. */
       
       FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
         "Calling nfyReadHeader with E_FLM_HTTP_ERROR "));

        /*Notify the application*/
       flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                               0,
                                                               E_FLM_HTTP_ERROR);
        
        return status;
}

STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY
                                                    (PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired ,
                                                     FLM_SESSION * flm_session_handle )
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));
    return NOT_OK;
}



/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_CLOSE_SUCCESS
 *  Description   : Processes OBJECT_CLOSE_SUCCESS event 
 *
 *  Parameters     :- payload
 *  Returns       :void
 *
 *******************************************************************************************************/
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS(void *payload)
{
    STATUS status = OK;

    PL_FLM_OBJECT_CLOSE_SUCCESS* pl_flm_pl = (PL_FLM_OBJECT_CLOSE_SUCCESS *)payload;
    PL_OFS_OBJECT_CLOSE_SUCCESS* pl_obj_close_success = &pl_flm_pl->http_ofs_payload;

           
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_obj_close_success->object_tag);          

    PRINT_ON_CONDITION(flm_session_handle == NULL);
    
    if(flm_session_handle != NULL)
    {
        FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);
        
        /* CQ 1142304 - [STR] STB hang seen for scenario "Download an asset with Playback 
           automatic mode when LIVE pause on one service, On" in hyb mode */

        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "On State [%s]",StateName(flm_session_handle->flm_current_state)));          

        f_object_close_success_handlers[flm_session_handle->flm_current_state](flm_session_handle);
       
    }

    return status;
    
}
/******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes OBJECT_CLOSE_SUCCESS event in ABORTING_READ_HEADER_IN_PROGRESS state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *  Returns       :void
 *******************************************************************************************************/
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_HEADER_IN_PROGRESS
                                                            (FLM_SESSION* flm_session_handle)
{   
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
      "Calling nfyReadHeader with E_FLM_READ_ABORTED "));

    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_READ_ABORTED);
    flm_session_handle->flm_current_state = FLM_ABORTED;

    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Called nfyAbort with E_FLM_OK "));
    
    return status;
}
/******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes OBJECT_CLOSE_SUCCESS event in ABORTING_READ_DATA_IN_PROGRESS state
 *
 *  Parameters    : flm_session_handle :- FLM session
 *              
 *  Returns       :void
 *
 *******************************************************************************************************/
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_DATA_IN_PROGRESS
                                                                                (FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
      "Calling nfyReadData with E_FLM_READ_ABORTED "));

    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_READ_ABORTED);
    flm_session_handle->flm_current_state = FLM_ABORTED;

    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," Called nfyAbort with E_FLM_OK "));
    
    return status;
}


STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY(FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));        

    return NOT_OK;
}



/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_HEADER_ACQUIRED
 *  Description   : Processes OBJECT_HEADER_ACQUIRED event 
 *
 *  Parameters   :- payload
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED(void *payload)
{
    STATUS status = OK;

    PL_FLM_OBJ_HEADER_ACQUIRED* pl_flm_pl = (PL_FLM_OBJ_HEADER_ACQUIRED *)payload;
    PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired = &pl_flm_pl->http_ofs_payload;   
               
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_obj_header_acquired->object_tag);                  

    PRINT_ON_CONDITION(flm_session_handle == NULL);
    
    if(flm_session_handle != NULL)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                   "On State [%s]",StateName(flm_session_handle->flm_current_state)));
                   
        f_object_header_acquired_handlers[flm_session_handle->flm_current_state]
                                            (pl_obj_header_acquired,flm_session_handle);
    }
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER
 *  Description   : Processes OBJECT_HEADER_ACQUIRED event in state OPEN_DONE_AWAITING_HEADER
 *
 *  Parameters   PL_OFS_OBJ_HEADER_ACQUIRED *pl_obj_header_acquired,
                                                        FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER(
                                                        PL_OFS_OBJ_HEADER_ACQUIRED *pl_obj_header_acquired,
                                                        FLM_SESSION* flm_session_handle )
{
    STATUS status = OK;
    
    ULONG bytes_to_copy = 0;
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id );

    /*init timer related variables*/
    flm_session_handle->object_opts.absolute_timer_id = API_TIMER_ID_INVALID;
    flm_session_handle->object_opts.absolute_time = 0;

    /* Here we will  only copy header to FLM memory
            after this we will get either Response_Received or Object_not_acquired from OFS 
            And accordingly we will notify MS */
            
    bytes_to_copy = (flm_session_handle->object_opts.client_buffer_size < pl_obj_header_acquired->header_size)?
                     flm_session_handle->object_opts.client_buffer_size:pl_obj_header_acquired->header_size;
                     
    memcpy(flm_session_handle->object_opts.client_buffer, pl_obj_header_acquired->header_ptr, bytes_to_copy);
    flm_session_handle->object_opts.client_buffer_copied_size = bytes_to_copy;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_HEADER_TIMED_OUT
 *  Description   : Processes OBJECT_HEADER_ACQUIRED event in HEADER_TIMED_OUT state
 *
 *  Parameters   PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired ,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_HEADER_TIMED_OUT
                                        (PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired ,
                                         FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    /* Here we will  only cancel the alarm
            after this we will get either Response_Received or Object_not_acquired from OFS 
            And accordingly we will move FLM state machine to new state */

    
    FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);
    
    return status;
}


STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY
                                        (PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired ,
                                         FLM_SESSION* flm_session_handle)
{

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
              "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));              

    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_RESPONSE_RECEIVED
 *  Description   : Processes OBJECT_RESPONSE_RECEIVED event 
 *
 *  Parameters    : payload
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED(void *payload)
{
    STATUS status = OK;
    /*we have already cancelled the timer during header acquired. So not required to cancel.
          we will move this to seperate function later*/

    PL_FLM_OBJ_RESPONSE_RECEIVED* pl_flm_pl = (PL_FLM_OBJ_RESPONSE_RECEIVED *)payload;
    PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received = &pl_flm_pl->http_ofs_payload;    
                   
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_obj_response_received->object_tag);          
  
    PRINT_ON_CONDITION(flm_session_handle == NULL);

    if (flm_session_handle != NULL)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                  "On State [%s]",StateName(flm_session_handle->flm_current_state)));
        
        f_object_response_received_handlers[flm_session_handle->flm_current_state]
                                            (pl_obj_response_received,flm_session_handle);
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_HEADER_TIMED_OUT
 *  Description   : Processes OBJECT_RESPONSE_RECEIVED event in state HEADER_TIMED_OUT
 *
 *  Parameters   PL_OFS_OBJ_RESPONSE_RECEIVED *pl_obj_response_received,
                                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_HEADER_TIMED_OUT
                                                    (PL_OFS_OBJ_RESPONSE_RECEIVED *pl_obj_response_received,
                                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    pl_obj_response_received = pl_obj_response_received; /*Added only for having uniformity of all functions*/

    flm_session_handle->flm_current_state = FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_HEADER
 *  Description   : Processes OBJECT_RESPONSE_RECEIVED event in OPEN_DONE_AWAITING_HEADER state
 *
 *  Parameters  PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,
                                                 FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_HEADER
                                                (PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,
                                                 FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_READ_HEADER_DONE;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "Calling nfyReadHeader with E_FLM_OK "));
             
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                             flm_session_handle->object_opts.client_buffer_copied_size,
                                                             E_FLM_OK);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_DATA
 *  Description   : Processes OBJECT_RESPONSE_RECEIVED event in OPEN_DONE_AWAITING_DATA state
 *
 *  Parameters   PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,
                                                 FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_DATA
                                                (PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,
                                                 FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_AWAITING_DATA_FROM_OFS;
    APIOfsReadObject(flm_session_handle->object_opts.obj_tag, (UBYTE *)flm_session_handle->object_opts.client_buffer, flm_session_handle->object_opts.client_buffer_size);
    
    return status;
}


STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY
                                                (PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,
                                                 FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
              "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));
    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_CHUNK_ACQUIRED
 *  Description   : Processes CHUNK_ACQUIRED event 
 *
 *  Parameters  : payload
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_CHUNK_ACQUIRED(void *payload)
{
    STATUS status = OK;

    PL_FLM_CHUNK_ACQUIRED* pl_flm_pl = (PL_FLM_CHUNK_ACQUIRED *)payload;
    PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired = &pl_flm_pl->http_ofs_payload;    
                     
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_chunk_acquired->object_tag);

    PRINT_ON_CONDITION(flm_session_handle == NULL);
    
    if(flm_session_handle != NULL)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 "On State [%s]",StateName(flm_session_handle->flm_current_state)));
                 
        FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);

        f_chunk_aquired_handlers[flm_session_handle->flm_current_state](pl_chunk_acquired,flm_session_handle);
    }
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes CHUNK_ACQUIRED event in ABORTING_READ_HEADER_IN_PROGRESS state
 *
 *  Parameters   PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
                                                    (PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "calling nfyReadHeader with E_FLM_READ_ABORTED "));

    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "calling nfyAbort with E_FLM_OK "));

    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes CHUNK_ACQUIRED event in ABORTING_READ_DATA_IN_PROGRESS state
 *
 *  Parameters   PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS
                                        (PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                         FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "calling nfyReadData with E_FLM_READ_ABORTED "));

    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "calling nfyAbort with E_FLM_OK "));

    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj, E_FLM_OK);
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_CHUNK_ACQUIRED_On_St_DATA_TIMED_OUT
 *  Description   : Processes CHUNK_ACQUIRED event in DATA_TIMED_OUT state
 *
 *  Parameters    PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DATA_TIMED_OUT
                                    (PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "OFS_CHUNK_ARRIVED state = FLM_READ_DATA_TIMED_OUT!!! chunk_size = %d",
             pl_chunk_acquired->chunk_size));

    Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT(pl_chunk_acquired,flm_session_handle);    

    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT
 *  Description   : Processes CHUNK_ACQUIRED event in default state
 *
 *  Parameters    PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                                         FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT
                            (PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,
                             FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_READ_DATA_DONE;
    
    if (OFS_CHUNK_ARRIVED == pl_chunk_acquired->flag)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "calling nfyReadData with E_FLM_OK "));
                
        flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                              pl_chunk_acquired->chunk_size, E_FLM_OK);    

    }
    else if (OFS_FINAL_CHUNK_ARRIVED == pl_chunk_acquired->flag)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                "calling nfyReadData with E_FLM_EOF "));

        flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                              pl_chunk_acquired->chunk_size, E_FLM_EOF);    

    }
    
    return status;
}

STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DUMMY
                                    (PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired ,
                                     FLM_SESSION* flm_session_handle)
{

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));                 

    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_ACQUISITION_STOPPED
 *  Description   : Processes ACQUISITION_STOPPED event
 *
 *  Parameters    : payload
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_ACQUISITION_STOPPED(void *payload)
{
    STATUS status = OK;

    PL_FLM_CHUNK_ACQUIRED* pl_flm_pl = (PL_FLM_CHUNK_ACQUIRED *)payload;
    PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired = &pl_flm_pl->http_ofs_payload; 
                         
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_chunk_acquired->object_tag);
                 
    PRINT_ON_CONDITION(flm_session_handle == NULL);   
    
    if(flm_session_handle != NULL)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "On State [%s]",StateName(flm_session_handle->flm_current_state)));
    
        FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);
        f_acquisition_stopped_handlers[flm_session_handle->flm_current_state](pl_chunk_acquired,flm_session_handle);

    }   
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
 *  Description   : Processes ACQUISITION_STOPPED event in ABORTING_READ_HEADER_IN_PROGRESS state
 *
 *  Parameters   PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                             FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_HEADER_IN_PROGRESS
                                            (PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                             FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "calling nfyReadHeader with E_FLM_READ_ABORTED "));

    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "calling nfyAbort with E_FLM_OK "));

    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_DATA_IN_PROGRESS
 *  Description   : Processes ACQUISITION_STOPPED event in ABORTING_READ_DATA_IN_PROGRESS state
 *
 *  Parameters   PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                             FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_DATA_IN_PROGRESS
                                            (PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                             FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "calling nfyReadData with E_FLM_READ_ABORTED "));

    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          0,
                                                          E_FLM_READ_ABORTED);
    
    flm_session_handle->object_opts.obj_tag = 0;

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "calling nfyAbort with E_FLM_OK "));

    
    flm_session_handle->flm_callback_obj->vft.nfyAbort(flm_session_handle->flm_callback_obj,
                                                       E_FLM_OK);
    
    flm_session_handle->flm_current_state = FLM_ERROR_OCCURED;
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT
 *  Description   : Processes ACQUISITION_STOPPED event in default state
 *
 *  Parameters   PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                             FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT
                                                (PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                                 FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    
    flm_session_handle->flm_current_state = FLM_READ_DATA_DONE;
    
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          pl_chunk_acquired->chunk_size, E_FLM_RST);
    
    return status;
}


STATUS Process_Ev_ACQUISITION_STOPPED_On_St_DUMMY
                                                (PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,
                                                 FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));               

    return NOT_OK;
}



/*******************************************************************************
 *
 *  Function Name : Process_Ev_DOWNLOAD_SUSPEND
 *  Description   : Processes DOWNLOAD_SUSPEND event
 *
 *  Parameters     :- payload
 *                        
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_DOWNLOAD_SUSPEND(void *payload)
{
    STATUS status = OK;

    PL_FLM_DOWNLOAD_SUSPEND* pl_flm_pl = (PL_FLM_DOWNLOAD_SUSPEND *)payload;
    PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended  = &pl_flm_pl->http_ofs_payload;                            

    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetSessionDetailsFromObjTag(pl_download_suspended->object_tag);    

    PRINT_ON_CONDITION(flm_session_handle == NULL); 

    if(flm_session_handle != NULL)
    {
         FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                  "On State [%s]",StateName(flm_session_handle->flm_current_state)));
        
        FLMCancelAlarm(flm_session_handle->object_opts.absolute_timer_id);

        f_download_suspended_handlers[flm_session_handle->flm_current_state](pl_download_suspended,flm_session_handle);
    }
    
    return status;
}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_DOWNLOAD_SUSPEND_On_St_SUSPENDING_DOWNLOAD
 *  Description   : Process_Ev_DOWNLOAD_SUSPEND_On_St_SUSPENDING_DOWNLOAD
 *
 *  Parameters    PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                        FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_SUSPENDING_DOWNLOAD(
                                        PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                        FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    /*handle event from HTTP containing residual bytes. get the residual bytes*/
    ULONG flm_residual_bytes = pl_download_suspended->object_size;

    FLM_MSG((FLM_LEVEL_NOISE, INS_FILE_LINE,__func__,
             "flm_residual_bytes = %d",flm_residual_bytes));   

    flm_session_handle->flm_current_state = FLM_SUSPENDED;

    /*post notification to MS with E_FLM_OK*/
    flm_session_handle->flm_callback_obj->vft.nfySuspend(flm_session_handle->flm_callback_obj,
                                                         flm_residual_bytes,
                                                         E_FLM_OK);
    
    return status;
}



/*******************************************************************************
 *
 *  Function Name : Process_Ev_DOWNLOAD_SUSPEND_On_St_DATA_TIMED_OUT
 *  Description   : Processes DOWNLOAD_SUSPEND event in state DATA_TIMED_OUT
 *
 *  Parameters    PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                        FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_DATA_TIMED_OUT(
                                        PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                        FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;

    /*handle event from HTTP containing residual bytes. get the residual bytes*/
    ULONG flm_residual_bytes = pl_download_suspended->object_size;

    FLM_MSG((FLM_LEVEL_NOISE, INS_FILE_LINE,__func__,
             "flm_residual_bytes = %d",flm_residual_bytes));   

    flm_session_handle->flm_current_state = FLM_READ_DATA_DONE;

    /*post notification to MS with E_FLM_TIMEOUT*/
    flm_session_handle->flm_callback_obj->vft.nfyReadData(flm_session_handle->flm_callback_obj,
                                                          flm_residual_bytes,
                                                          E_FLM_TIMED_OUT);
    
    return status;
}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY
 *  Description   : Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY
 *
 *  Parameters    PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                        FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/

STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY(
                                            PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,
                                            FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));               

    return NOT_OK;
}


/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_ABSOLUTE_TIMEOUT
 *  Description   : Processes READ_DATA_ABSOLUTE_TIMEOUT event
 *
 *  Parameters    : payload
 *                       
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_HEADER_TIMEOUT(void *payload)
{
    STATUS status = OK;
    /*Handle FLM timeout here*/

    PL_FLM_TIMEOUT* timeout_payload= (PL_FLM_TIMEOUT *)payload;
                               
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetFLMSessionByTimerId(timeout_payload->TimerId);            
    
    if(flm_session_handle != NULL)
    {
        FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                 "On State [%s]",StateName(flm_session_handle->flm_current_state)));

        f_read_header_abs_timeout_handlers[flm_session_handle->flm_current_state](timeout_payload,flm_session_handle);   
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_HEADER_ABSOLUTE_TIMEOUT_On_St_OPEN_DONE_AWAITING_HEADER
 *  Description   : Processes READ_HEADER_ABSOLUTE_TIMEOUT event in state OPEN_DONE_AWAITING_HEADER
 *
 *  Parameters    PL_FLM_TIMEOUT* timeout_payload,
                                                            FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_HEADER_TIMEOUT_On_St_OPEN_DONE_AWAITING_HEADER(
                                                            PL_FLM_TIMEOUT* timeout_payload,
                                                            FLM_SESSION* flm_session_handle)
{
    STATUS status = OK;
    /*init timer related variables*/
    flm_session_handle->object_opts.absolute_timer_id = API_TIMER_ID_INVALID;
    flm_session_handle->object_opts.absolute_time = 0;

    /*Now move to Header_timeout_state*/
    flm_session_handle->flm_current_state = FLM_READ_HEADER_TIMED_OUT;

    /*Init Ms buffer related variables*/
     flm_session_handle->object_opts.client_buffer = NULL;
    flm_session_handle->object_opts.client_buffer_size = 0;

    /*post notification to client with E_FLM_TIMEOUT status*/
    flm_session_handle->flm_callback_obj->vft.nfyReadHeader(flm_session_handle->flm_callback_obj,
                                                            0,
                                                            E_FLM_TIMED_OUT);

    return status;
}

STATUS Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY(PL_FLM_TIMEOUT* timeout_payload,
                                                                          FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));                 

    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA_ABSOLUTE_TIMEOUT
 *  Description   : Processes READ_DATA_ABSOLUTE_TIMEOUT event
 *
 *  Parameters    : payload
 *             
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_DATA_TIMEOUT(void *payload)
{
    /*Handle FLM timeout here*/         
    STATUS status = NOT_OK;   
    
    PL_FLM_TIMEOUT* timeout_payload= (PL_FLM_TIMEOUT *)payload;
                                   
    FLM_SESSION* flm_session_handle =(FLM_SESSION*)GetFLMSessionByTimerId(timeout_payload->TimerId);
                 
    
    if(flm_session_handle != NULL)
    {
          FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
                    "On State [%s]",StateName(flm_session_handle->flm_current_state)));

    
        f_read_data_abs_timeout_handlers[flm_session_handle->flm_current_state](timeout_payload,flm_session_handle);
    }
    
    return status;
}
/*******************************************************************************
 *
 *  Function Name : Process_Ev_READ_DATA_ABSOLUTE_TIMEOUT_On_St_AWAITING_DATA_FROM_OFS
 *  Description   : Processes READ_DATA_ABSOLUTE_TIMEOUT event in state AWAITING_DATA_FROM_OFS
 *
 *  Parameters    PL_FLM_TIMEOUT* timeout_payload,
                                                     FLM_SESSION* flm_session_handle
 *  Returns       :void
 *
 ******************************************************************************/
STATUS Process_Ev_READ_DATA_TIMEOUT_On_St_AWAITING_DATA_FROM_OFS
                                                    (PL_FLM_TIMEOUT* timeout_payload,
                                                     FLM_SESSION* flm_session_handle)
{
    STATUS status = NOT_OK;
   
    /*Reset the timer id To invalid for the flm session*/
    flm_session_handle->object_opts.absolute_timer_id = API_TIMER_ID_INVALID;
    flm_session_handle->object_opts.absolute_time = 0;

    /*change state to FLM_TIMEDOUT state*/
    flm_session_handle->flm_current_state = FLM_READ_DATA_TIMED_OUT;

    /*call suspend to pause the download in ofs and http. once read is called, data download will be resumed*/
    status = APIOfsSuspendDownload(flm_session_handle->object_opts.obj_tag, FLM_Callback);

    FLM_MSG((FLM_LEVEL_NOISE, INS_FILE_LINE,__func__,
            "Exit status = %d",status)); 

    return status;
}


STATUS Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY
                                            (PL_FLM_TIMEOUT* timeout_payload,
                                             FLM_SESSION* flm_session_handle)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "No handling On State [%s]",StateName(flm_session_handle->flm_current_state)));
             
    return NOT_OK;
}

/***********************************************************************************
*******************************  OFS event handler **************************************
************************************* ***********************************************/

void Process_EV_OFS_REQUEST_ACK_NO_REPLY(void *payload,UBYTE payload_size)
{
    PL_FLM_REQUEST_ACK_NO_REPLY pload = {0};
    pload.generic_event_handler = Process_Ev_REQUEST_ACK_NO_REPLY;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_REQUEST_ACK_NO_REPLY);

}

void Process_EV_OFS_OBJECT_ACQUIRED(void *payload,UBYTE payload_size)
{

    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
            "No need to do any further processing"));

}
void Process_EV_OFS_OBJECT_NOT_ACQUIRED(void *payload,UBYTE payload_size)
{

    PL_FLM_OBJECT_NOT_ACQUIRED pload = {0};
    pload.generic_event_handler = Process_Ev_OBJECT_NOT_ACQUIRED;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_OBJECT_NOT_ACQUIRED); 


}

void Process_EV_OFS_OBJECT_CLOSE_SUCCESS(void *payload,UBYTE payload_size)
{
    PL_FLM_OBJECT_CLOSE_SUCCESS pload = {0};
    pload.generic_event_handler = Process_Ev_OBJECT_CLOSE_SUCCESS;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_OBJECT_CLOSE_SUCCESS); 
}



void Process_EV_OFS_OBJ_HEADER_ACQUIRED(void *payload,UBYTE payload_size)
{
    PL_FLM_OBJ_HEADER_ACQUIRED pload = {0};
    pload.generic_event_handler = Process_Ev_OBJECT_HEADER_ACQUIRED;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void) Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_OBJECT_HEADER_ACQUIRED); 

}
void Process_EV_OFS_OBJ_RESPONSE_RECEIVED(void *payload,UBYTE payload_size)
{
    PL_FLM_OBJ_RESPONSE_RECEIVED pload = {0};
    pload.generic_event_handler = Process_Ev_OBJECT_RESPONSE_RECEIVED;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_OBJECT_RESPONSE_RECEIVED); 

}


void Process_EV_OFS_CHUNK_ACQUIRED(void *payload,UBYTE payload_size)
{
    PL_FLM_CHUNK_ACQUIRED pload = {0};
    pload.generic_event_handler = Process_Ev_CHUNK_ACQUIRED;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_CHUNK_ACQUIRED); 

}

void Process_EV_OFS_ACQUISITION_STOPPED(void *payload,UBYTE payload_size)
{
   PL_FLM_CHUNK_ACQUIRED pload = {0};
   pload.generic_event_handler = Process_Ev_ACQUISITION_STOPPED;
   memcpy(&pload.http_ofs_payload,payload,payload_size);
   (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_ACQUISITION_STOPPED); 

}


void Process_EV_OFS_OBJECT_DOWNLOAD_SUSPEND(void *payload,UBYTE payload_size)
{
    PL_FLM_DOWNLOAD_SUSPEND pload = {0};
    pload.generic_event_handler = Process_Ev_DOWNLOAD_SUSPEND;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    (void)Post_To_FLM_Task(&pload,sizeof(pload),EV_FLM_DOWNLOAD_SUSPEND); 


}
void Process_EV_OFS_DEFAULT(void *payload,UBYTE payload_size)
{
    FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__,
             "invalid ofs event"));
}


/* End of File */

