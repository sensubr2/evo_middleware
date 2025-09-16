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
*  Project Name               :    FLM
*  Task/Module Name       :     FLM
*  File Name                    :    flmint.h
*  Author                        :    Srikanta Agrawala
*  Originated          :
*
*  Description                  :    The core header file for the FLM
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
* $Revision:   1.0  $$Author:   srikantaa  $$Date:   Aug 09 2012 13:42:42  $
*
******************************************************************************/

#ifndef __FLM_INT_H__
#define __FLM_INT_H__

#ifdef FLM_DBG

#define FLM_MSG(a) FLM_Log a

#define PRINT_COND(a)   (#a)

#define PRINT_ON_CONDITION(a)\
                        do\
                        {\
                            if(a)\
                                FLM_MSG((FLM_LEVEL_INFO, INS_FILE_LINE,__func__," failed [%s]\n",PRINT_COND(a)));\
                        }while(0)\


#else

#define FLM_MSG(a)
#define PRINT_COND(a) 
#define PRINT_ON_CONDITION(a)


#endif /* FLM_DBG */


#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif

/* Length of content length value string which is ULONG ULONG
* max value is 2^64 which is maximum of 20 character*/
#define HTTP_CONTENT_LENGTH_STRING_LEN         (20)

#define MAX_FLM_STACK_SIZE          (2048 * 3)
#define FLM_Q_SIZE                  (100)
#define HTTPC_TEST_REQ_NO_REPLY     (1)
#define FLM_TASK                    (0xC8)
#define MAX_NUM_ERRORS_SUPPORTED    (16)

#ifdef ENABLE_ABR_LIVE_STREAMING
#ifdef ABR_HTTP_CLIENT_ASYNC_SUPPORT
#define MAX_FLM_SESSION_FOR_ABR (3)
#else /* !ABR_HTTP_CLIENT_ASYNC_SUPPORT */
#define MAX_FLM_SESSION_FOR_ABR (1)
#endif 
#else /* !ENABLE_ABR_LIVE_STREMING */
#define MAX_FLM_SESSION_FOR_ABR (0)
#endif /* ENABLE_ABR_LIVE_STREMING */

#ifdef ENABLE_HTTP_NONTS_PLAYBACK
#define MAX_FLM_SESSION_FOR_HTTP_PB (4)
#elif defined ENABLE_HTTP_PLAYER
#define MAX_FLM_SESSION_FOR_HTTP_PB (1)
#else /* !ENABLE_HTTP_PLAYER */
#define MAX_FLM_SESSION_FOR_HTTP_PB (0)
#endif /* ENABLE_HTTP_PLAYER */

#ifdef ENABLE_PDL_SUPPORT
#define MAX_FLM_SESSION_FOR_PDL (1)
#else /* !ENABLE_PDL_SUPPORT */
#define MAX_FLM_SESSION_FOR_PDL (0)
#endif /* ENABLE_PDL_SUPPORT */





/*  MAX_NUM_FLM_SESSIONS :- This depends on all the feature that we support for a particular project.
    for example as of now for DBS Mediashre we support PDL and HTTP playback so MAX_NUM_FLM_SESSIONS will be 2.
    similarly for Viasat OTT we support PDL and ABR streaming so MAX_NUM_FLM_SESSIONS will be 2.
*/

#define MAX_NUM_FLM_SESSIONS (MAX_FLM_SESSION_FOR_ABR + \
                              MAX_FLM_SESSION_FOR_HTTP_PB + \
                              MAX_FLM_SESSION_FOR_PDL)


/* Download event definitions */
#define  FLM_EVENT_BASE                       (0x000FF010UL)  /* temporary value */

#define  EV_FLM_OPEN                          (FLM_EVENT_BASE + 1)
#define  EV_FLM_SET_OPT                       (FLM_EVENT_BASE + 2)
#define  EV_FLM_GET_OPT                       (FLM_EVENT_BASE + 3)
#define  EV_FLM_READ_HEADER                   (FLM_EVENT_BASE + 4)
#define  EV_FLM_READ_DATA                     (FLM_EVENT_BASE + 5)
#define  EV_FLM_SUSPEND                       (FLM_EVENT_BASE + 6)

#define  EV_FLM_ABORT                         (FLM_EVENT_BASE + 7)
#define  EV_FLM_CLOSE                         (FLM_EVENT_BASE + 8)

#define  EV_FLM_REQUEST_ACK_NO_REPLY          (FLM_EVENT_BASE + 9)
#define  EV_FLM_OBJECT_RESPONSE_RECEIVED      (FLM_EVENT_BASE + 10)
#define  EV_FLM_OBJECT_HEADER_ACQUIRED        (FLM_EVENT_BASE + 11)
#define  EV_FLM_CHUNK_ACQUIRED                (FLM_EVENT_BASE + 12)
#define  EV_FLM_OBJECT_ACQUIRED               (FLM_EVENT_BASE + 13)
#define  EV_FLM_OBJECT_NOT_ACQUIRED           (FLM_EVENT_BASE + 14)
#define  EV_FLM_ACQUISITION_STOPPED           (FLM_EVENT_BASE + 15)
#define  EV_FLM_OBJECT_CLOSE_SUCCESS          (FLM_EVENT_BASE + 16)

#define  EV_FLM_READ_DATA_TIMEOUT             (FLM_EVENT_BASE + 17)
#define  EV_FLM_READ_HEADER_TIMEOUT           (FLM_EVENT_BASE + 18)
#define  EV_FLM_DOWNLOAD_SUSPEND              (FLM_EVENT_BASE + 19)
#define  EV_FLM_INVALID_EVENT                 (FLM_EVENT_BASE + 20)


#ifndef FLM_LOG_SEVERITY

#define FLM_LOG_SEVERITY FLM_LEVEL_NOISE

#endif



typedef struct _ofs_error_to_extended_error
{
    ULONG ofs_error;
    ULONG extended_error;
}OFS_ERROR_TO_EXTENDED_ERROR;

typedef enum flm_log_level
{
    FLM_LEVEL_OFF = 0,      /* No debug messages will be printed from FLM  */
    FLM_LEVEL_ERR,          /* All ERROR messages will be printed from FLM  */
    FLM_LEVEL_FATAL,        /* No debug messages will be printed from FLM  */
    FLM_LEVEL_INFO,         /* All debug messages will be printed from FLM, default level */
    FLM_LEVEL_NOISE         /* Read data, chunk acquired messages from task
                               will be printed from FLM  */
} FLM_LOG_LEVEL;

/* states for the srcft state-machine */
typedef enum _FLM_STATE
{
    FLM_IDLE,
    FLM_IN_USE,
    FLM_SETOPT_DONE,
    FLM_OPEN_DONE_AWAITING_HEADER,
    FLM_READ_HEADER_DONE,
    FLM_OPEN_DONE_AWAITING_DATA,
    FLM_AWAITING_DATA_FROM_OFS,
    
    FLM_SUSPENDING_DOWNLOAD,
    FLM_SUSPENDED,
    
    FLM_READ_DATA_DONE,
    FLM_ERROR_OCCURED,                          /* OFS response is an error */
    FLM_ABORTING_READ_HEADER_IN_PROGRESS,       /* Aborting read header*/
    FLM_ABORTING_READ_DATA_IN_PROGRESS,         /* Aborting read data*/
    FLM_ABORTED,                                /* Client aborts the object acquisition, at any stage. */
    FLM_READ_DATA_TIMED_OUT,                    /*when the acquisition of a file times out*/
    FLM_READ_HEADER_TIMED_OUT,                  /*when HEADER Times out, header acquisition timeout*/
    FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_ERROR,  /*when timedout and we got http header from ofs with http error or ofs internal error*/
    FLM_READ_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS /*when timedout and we got http header from ofs with success*/
}FLM_STATE;


typedef STATUS (*GENERIC_HANDLER)(void * generic_payload);

typedef struct generic_pld_tag
{
    GENERIC_HANDLER generic_event_handler;

}GENERIC_PAYLOAD;


typedef struct pl_flm_open
{
    GENERIC_HANDLER generic_event_handler;
    FLM_CallbackObject *cb_ptr;
}PL_FLM_OPEN;


typedef struct pl_flm_set_options
{
    GENERIC_HANDLER generic_event_handler;

    FLM_OPTION_VALUE_LIST *flm_optlist;
    FLM_Handle handle;
}PL_FLM_SET_OPTIONS;


typedef struct pl_flm_get_options
{
    GENERIC_HANDLER generic_event_handler;

    FLM_INFO_VALUE_LIST *flm_infolist;
    FLM_Handle handle;
}PL_FLM_GET_OPTIONS;

typedef struct pl_flm_read_header
{
    GENERIC_HANDLER generic_event_handler;

    FLM_Handle handle;
    char* buf;
    FLM_size_t length;
}PL_FLM_READ_HEADER;

typedef struct pl_flm_read_data
{
    GENERIC_HANDLER generic_event_handler;

    FLM_Handle handle;
    char* buf;
    FLM_size_t length;
}PL_FLM_READ_DATA;

typedef struct pl_flm_suspend_session
{
    GENERIC_HANDLER generic_event_handler;

    FLM_Handle handle;
}PL_FLM_SUSPEND_SESSION;

typedef struct pl_flm_abort_session
{
    GENERIC_HANDLER generic_event_handler;

    FLM_Handle handle;
}PL_FLM_ABORT_SESSION;

typedef struct pl_flm_close_session
{
    GENERIC_HANDLER generic_event_handler;

    FLM_Handle handle;
}PL_FLM_CLOSE_SESSION;

typedef struct pl_flm_timeout
{
    GENERIC_HANDLER generic_event_handler;
    ULONG TimerId;
}PL_FLM_TIMEOUT;


typedef struct pl_flm_object_acquired
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_OBJECT_ACQUIRED http_ofs_payload;
  
}PL_FLM_OBJECT_ACQUIRED;

typedef struct pl_flm_error_response_acquired
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_ERROR_RESPONSE_ACQUIRED http_ofs_payload;

}PL_FLM_ERROR_RESPONSE_ACQUIRED;

typedef struct pl_flm_obj_header_acquired
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_OBJ_HEADER_ACQUIRED http_ofs_payload;

}PL_FLM_OBJ_HEADER_ACQUIRED;

typedef struct pl_flm_obj_response_received
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_OBJ_RESPONSE_RECEIVED http_ofs_payload;

}PL_FLM_OBJ_RESPONSE_RECEIVED;


typedef struct pl_flm_request_ack_no_reply
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_REQUEST_ACK_NO_REPLY http_ofs_payload;

}PL_FLM_REQUEST_ACK_NO_REPLY;


typedef struct pl_flm_object_not_acquired
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_OBJECT_NOT_ACQUIRED http_ofs_payload;

}PL_FLM_OBJECT_NOT_ACQUIRED;


typedef struct pl_flm_object_close_success
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_OBJECT_CLOSE_SUCCESS http_ofs_payload;

}PL_FLM_OBJECT_CLOSE_SUCCESS;

typedef struct pl_flm_chunk_acquired
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_CHUNK_ACQUIRED http_ofs_payload;

}PL_FLM_CHUNK_ACQUIRED;

typedef struct pl_flm_download_suspended
{
    GENERIC_HANDLER generic_event_handler;
    PL_OFS_DOWNLOAD_SUSPEND http_ofs_payload;

}PL_FLM_DOWNLOAD_SUSPEND;

typedef struct _FLM_NETWORK_OPTS_ {
  UBYTE url[IP_DEFS_MAX_HTTP_URL_LEN];
  ULONG obj_timeout;  
} FLM_NETWORK_OPTS;

typedef struct _FLM_NAME_PWD_OPTS_ {
    void *a;
} FLM_NAME_PWD_OPTS;

typedef struct _FLM_HTTP_OPTS_ {
    void *a;
} FLM_HTTP_OPTS;

typedef struct _FLM_FTP_OPTS_ {
    void *a;
} FLM_FTP_OPTS;

typedef struct _FLM_PROTOCOL_OPTS_ {
  ULONG range;
  ULONG resume_from;
} FLM_PROTOCOL_OPTS;

typedef struct _FLM_CONNECTION_OPTS_ {
    void *a;
} FLM_CONNECTION_OPTS;

typedef struct _FLM_OBJECT_OPTS_ {
    OBJ_TAG     obj_tag;
    char        *client_buffer;
    ULONG       client_buffer_size;
    ULONG       client_buffer_copied_size;
    ULONG       absolute_timer_id;          /*This id is used to time the absolute timeout of acquisition of a file*/
    ULONG       absolute_time;              /*This is the actual timeout value that is set to timeout the acuisition of a file*/
} FLM_OBJECT_OPTS;

typedef struct _FLM_INFO_OPTS_ {
    UBYTE redirected_url[IP_DEFS_MAX_HTTP_URL_LEN];
} FLM_INFO_OPTS;


typedef void (*flm_callback)(void *payload,UBYTE payload_size);


typedef struct __flm_callback_hndlr__
{
    ULONG           event;
    flm_callback    Handler;
    
}FLM_CALLBACK_HANDLER;


typedef struct _FLM_SESSION_ {
    FLM_STATE  flm_current_state;
    ULONG      error_value;
    FLM_CallbackObject *flm_callback_obj;
    FLM_NETWORK_OPTS  network_opts;
    FLM_CONNECTION_OPTS connection_opts;
    FLM_INFO_OPTS  info_opts;
    FLM_OBJECT_OPTS object_opts;
} FLM_SESSION;


typedef struct payload_event_to_string
{
    ULONG event;
    UBYTE * event_name;

}PL_EVENT_TO_STRING;


void FLM_Log(FLM_LOG_LEVEL level,const char* Filename, long nLine, const char * fun_name, const char *msg, ...);

extern char * Flm_GetVersion(void);

/***********************************
  Local functions
************************************/   
   
void InitialiseFlmSession(FLM_Handle  flm_handle);
void FreeFlmSessionHandle(FLM_Handle  flm_handle);
void FLM_Callback(ULONG event, void *payload, UBYTE payload_size);
void FlmTask(void *pdata);


FLM_Handle GetFreeFlmSessionHandle(void);
FLM_Handle GetSessionDetailsFromObjTag(OBJ_TAG  obj_tag);


STATUS SetupFlmOptionsAndOpenOfsObject(FLM_SESSION  * flm_session_handle,FLM_OPTION_VALUE_LIST *list);
STATUS Register_FLM_Callback(void);

UBYTE * EventName(ULONG event);
UBYTE * StateName(FLM_STATE state);

BOOLEAN IsValidFlmSession(FLM_Handle  flm_handle);



FLM_STATUS Post_To_FLM_Task(void * pload,ULONG pload_size,ULONG flm_event);


STATUS GetDummy(FLM_SESSION  *flm_session_handle,void *value);
STATUS GetContentLength(FLM_SESSION  *flm_session_handle , void *value);
STATUS GetRedirectedURL(FLM_SESSION  *flm_session_handle , void *value);
STATUS GetResponseCode(FLM_SESSION  *flm_session_handle , void *value);

STATUS SetMandatoryOptions(FLM_SESSION  * flm_session_handle, FLM_OPTION_VALUE_LIST *list);

void SetMandatoryOption_AcquireInClientMemory(FLM_SESSION *flm_session_handle );
void SetMandatoryOption_IdleTimeOut(FLM_SESSION *flm_session_handle );
void SetMandatoryOption_ResponseHeaderRequired(FLM_SESSION *flm_session_handle );
void SetMandatoryOption_CloseNotificationRequired(FLM_SESSION *flm_session_handle );
void SetMandatoryOption_StreamingDataAquisition(FLM_SESSION *flm_session_handle );


STATUS SetOptionalOptions(FLM_SESSION  *flm_session_handle,FLM_OPTION_VALUE_LIST *list);
STATUS SetOptionalOption_HttpURL(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_HttpAutoRedirection(FLM_SESSION *flm_session_handle,void *value);
STATUS SetOptionalOption_Dummy(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_HttpRangeHdr(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_IdleTimeOut(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_AddlnHttpHdr(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_ChunkReqdDuringError(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_ReadOperationTimeout(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_HttpHeadRequest(FLM_SESSION  *flm_session_handle,void *value);
STATUS SetOptionalOption_DownloadPriority(FLM_SESSION  *flm_session_handle,void *value);



FLM_SESSION* GetFLMSessionByTimerId(ULONG TimerId);
void FLMReadDataTimeoutCB (ULONG timer_id, TAG user_data);
void FLMReadHeaderTimeoutCB (ULONG timer_id, TAG user_data);
void FLMSetAlarm(ULONG *timer_id ,ULONG delay, API_TIMER_CALLBACK timer_cb);
void FLMCancelAlarm(ULONG timer_id);
BOOLEAN IsReadTimeoutSet(FLM_OPTION_VALUE_LIST* flm_optlist) ;
void HandleFLMTimeoutProperty(FLM_SESSION* flm_session_handle, ULONG timeout);
void Handle_ReadHeader_Error(FLM_SESSION  *flm_session_handle);
BOOLEAN IsTimerSet(ULONG timer_id);


void Process_EV_OFS_REQUEST_ACK_NO_REPLY(void *payload,UBYTE payload_size);
void Process_EV_OFS_OBJECT_ACQUIRED(void *payload,UBYTE payload_size);
void Process_EV_OFS_OBJECT_NOT_ACQUIRED(void *payload,UBYTE payload_size);
void Process_EV_OFS_OBJECT_CLOSE_SUCCESS(void *payload,UBYTE payload_size);    
void Process_EV_OFS_OBJ_HEADER_ACQUIRED(void *payload,UBYTE payload_size);
void Process_EV_OFS_OBJ_RESPONSE_RECEIVED(void *payload,UBYTE payload_size);
void Process_EV_OFS_CHUNK_ACQUIRED(void *payload,UBYTE payload_size);
void Process_EV_OFS_ACQUISITION_STOPPED(void *payload,UBYTE payload_size);
void Process_EV_OFS_OBJECT_DOWNLOAD_SUSPEND(void *payload,UBYTE payload_size);
void Process_EV_OFS_DEFAULT(void *payload,UBYTE payload_size);


STATUS Process_Ev_OPEN(void *payload);


STATUS Process_Ev_GET_OPT(void *payload);


STATUS Process_Ev_SET_OPT(void *payload);
STATUS Process_Ev_SET_OPT_On_St_DEFAULT(PL_FLM_SET_OPTIONS *pld_flm_opt , FLM_SESSION* flm_session_handle);
STATUS Process_Ev_SET_OPT_On_St_READ_HEADER_DONE(PL_FLM_SET_OPTIONS *pld_flm_opt , FLM_SESSION* flm_session_handle);


STATUS Process_Ev_READ_HEADER(void *payload);
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_SUCCESS(PL_FLM_READ_HEADER *pld_flm_read_header,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT_WITH_HTTP_ERROR(PL_FLM_READ_HEADER *pld_flm_read_header,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_READ_HEADER_On_St_HEADER_TIMED_OUT(PL_FLM_READ_HEADER *pld_flm_read_header,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_READ_HEADER_On_St_SETOPT_DONE(PL_FLM_READ_HEADER *pld_flm_read_header,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_READ_HEADER_On_St_DUMMY(PL_FLM_READ_HEADER* pld_flm_read_header ,FLM_SESSION* flm_session_handle );


                                     
STATUS Process_Ev_READ_DATA(void *payload );
STATUS Process_Ev_READ_DATA_On_St_SETOPT_DONE(PL_FLM_READ_DATA* pld_flm_read_data , FLM_SESSION* flm_session_handle );
STATUS Process_Ev_READ_DATA_On_St_ERROR_OCCURED(PL_FLM_READ_DATA* pld_flm_read_data ,FLM_SESSION* flm_session_handle );
STATUS Process_Ev_READ_DATA_On_St_READ_HEADER_DONE(PL_FLM_READ_DATA* pld_flm_read_data, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_READ_DATA_On_St_DUMMY(PL_FLM_READ_DATA* pld_flm_read_data  ,FLM_SESSION* flm_session_handle );


STATUS Process_Ev_SUSPEND(void *payload);
STATUS Process_Ev_SUSPEND_On_St_OPEN_DONE_AWAITING_DATA(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_SUSPEND_On_St_DUMMY(FLM_SESSION* flm_session_handle );





STATUS Process_Ev_ABORT(void *payload);
STATUS Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_HEADER(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ABORT_On_St_HEADER_TIMED_OUT(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ABORT_On_St_OPEN_DONE_AWAITING_DATA(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ABORT_On_St_READ_DATA_TIMED_OUT(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ABORT_On_St_READ_HEADER_DONE(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ABORT_On_St_DUMMY(FLM_SESSION* flm_session_handle );
STATUS Process_Ev_ABORT_On_St_DEFAULT(FLM_SESSION* flm_session_handle);



STATUS Process_Ev_CLOSE(void *payload);
STATUS Process_Ev_CLOSE_On_St_ABORTING_READ_HEADER_IN_PROGRESS(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CLOSE_On_St_ABORTED(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CLOSE_On_St_DEFAULT(FLM_SESSION* flm_session_handle );
STATUS Process_Ev_CLOSE_On_St_ABORTING_READ_DATA_IN_PROGRESS(FLM_SESSION* flm_session_handle);


STATUS Process_Ev_REQUEST_ACK_NO_REPLY(void *payload);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_HEADER(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_OPEN_DONE_AWAITING_DATA(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_HEADER_IN_PROGRESS(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_ABORTING_READ_DATA_IN_PROGRESS(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_READ_DATA_DONE(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_HEADER_TIMED_OUT(FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_REQUEST_ACK_NO_REPLY_On_St_DUMMY(FLM_SESSION* flm_session_handle );



STATUS Process_Ev_OBJECT_NOT_ACQUIRED(void *payload);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_READ_DATA_DONE(PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS(PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS(PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_HEADER_TIMED_OUT(PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER(PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_AWAITING_DATA_FROM_OFS(PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DATA_TIMED_OUT(PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_NOT_ACQUIRED_On_St_DUMMY(PL_OFS_OBJECT_NOT_ACQUIRED* pl_obj_not_acquired ,FLM_SESSION * flm_session_handle );



STATUS Process_Ev_OBJECT_CLOSE_SUCCESS(void *payload);
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_HEADER_IN_PROGRESS(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_ABORTING_READ_DATA_IN_PROGRESS(FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_CLOSE_SUCCESS_On_St_DUMMY(FLM_SESSION* flm_session_handle);



STATUS Process_Ev_OBJECT_HEADER_ACQUIRED(void *payload);
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_HEADER_TIMED_OUT(PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired ,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_OPEN_DONE_AWAITING_HEADER(PL_OFS_OBJ_HEADER_ACQUIRED *pl_obj_header_acquired,FLM_SESSION* flm_session_handle );
STATUS Process_Ev_OBJECT_HEADER_ACQUIRED_On_St_DUMMY(PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired ,FLM_SESSION* flm_session_handle);



STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED(void *payload);
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_HEADER(PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_OPEN_DONE_AWAITING_DATA(PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_HEADER_TIMED_OUT(PL_OFS_OBJ_RESPONSE_RECEIVED *pl_obj_response_received,FLM_SESSION  *flm_session_handle);
STATUS Process_Ev_OBJECT_RESPONSE_RECEIVED_On_St_DUMMY(PL_OFS_OBJ_RESPONSE_RECEIVED* pl_obj_response_received ,FLM_SESSION* flm_session_handle);                                                            



STATUS Process_Ev_CHUNK_ACQUIRED(void *payload);
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_HEADER_IN_PROGRESS(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired ,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_ABORTING_READ_DATA_IN_PROGRESS(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired ,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DATA_TIMED_OUT(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DEFAULT(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_CHUNK_ACQUIRED_On_St_DUMMY(PL_OFS_CHUNK_ACQUIRED* pl_chunk_acquired ,FLM_SESSION* flm_session_handle);



STATUS Process_Ev_ACQUISITION_STOPPED(void *payload);
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_HEADER_IN_PROGRESS(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_ABORTING_READ_DATA_IN_PROGRESS(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_DEFAULT(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_ACQUISITION_STOPPED_On_St_DUMMY(PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired,FLM_SESSION* flm_session_handle);


STATUS Process_Ev_DOWNLOAD_SUSPEND(void *payload);
STATUS Process_Ev_DOWNLOAD_SUSPENDED(void *payload);
STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_DATA_TIMED_OUT(PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_DUMMY(PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_DOWNLOAD_SUSPENDED_On_St_SUSPENDING_DOWNLOAD(PL_OFS_DOWNLOAD_SUSPEND* pl_download_suspended,FLM_SESSION* flm_session_handle);



STATUS Process_Ev_READ_HEADER_TIMEOUT(void *payload);
STATUS Process_Ev_READ_HEADER_TIMEOUT_On_St_OPEN_DONE_AWAITING_HEADER(PL_FLM_TIMEOUT* timeout_payload,FLM_SESSION* flm_session_handle);
STATUS Process_Ev_READ_HEADER_TIMEOUT_On_St_DUMMY(PL_FLM_TIMEOUT* timeout_payload,FLM_SESSION* flm_session_handle);


STATUS Process_Ev_READ_DATA_TIMEOUT(void *payload);
STATUS Process_Ev_READ_DATA_TIMEOUT_On_St_AWAITING_DATA_FROM_OFS(PL_FLM_TIMEOUT* timeout_payload, FLM_SESSION* flm_session_handle);
STATUS Process_Ev_READ_DATA_TIMEOUT_On_St_DUMMY(PL_FLM_TIMEOUT* timeout_payload,FLM_SESSION* flm_session_handle);


#endif /* __FLM_INT_H__ */

