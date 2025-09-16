/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ============================================================================
  \Implementation details: File System Server module implementation.
                           The HandleSem semaphore can be removed if
                           event manager is a single thread.

  ============================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
#include <stdio.h>          /* for 'sprintf' function use */
#endif
#include <string.h>	  	/*!< @brief for memset */

/* project include files */
#include "ms_xdebug.h"         /* for debug messages */

#include "fs_server.h"

#include "event_mgr.hpp"      /* calls the notify function from its context */
#include "ms_port.h"        /* for pipe use */
#include "xporting.h"       /* for threads use */
#include "watchdog.hpp" /* for watchdog */
#include "initerm.hpp"
#include "ms_utils.hpp"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* maximum number of FS server background threads */
#ifdef ENABLE_PVR
#define MAX_THREADS_NUMBER 2
#else
#define MAX_THREADS_NUMBER 1 /* non pvr, using only one thread (for PDL) */
#endif /* ENABLE_PVR */

/*
  definition of EVENTMGR_CallNfyFunc
  function constant parameter
*/
#define NO_USER_DATA 0

/*
  this definition depends on the MAX_THREADS_NUMBER definition
  and on the format chosen to describe the threads in the thread
  creation in the FS_SERVER_Init function
*/
#define THREAD_ABBREVIATION_LENGTH 20

typedef struct _FSSERVER_REQUEST_EXTENDED_READ_PARAMS
{
    /*
      see detailed explanation of this struct attributes at the
      FS_SERVER_ExtendedRead function explanation
    */
    FSSERVER_FILE_INFO *p_fs_handle;
    XI64 *p_offset;
    MS_SEEK_MODE origin;
    char *p_dest_buf;
    int nbytes;
    char *p_dest_aux_buf;
    int nbytes_aux;
    XBOOL is_boundaries_required;
} FSSERVER_REQUEST_EXTENDED_READ_PARAMS;

typedef struct _FSSERVER_REQUEST_EXTENDED_WRITE_PARAMS
{
    /*
      see detailed explanation of this struct attributes at the
      FS_SERVER_ExtendedWrite function explanation
    */
    FSSERVER_FILE_HANDLE handle;
    XI64 *p_offset;
    MS_SEEK_MODE origin;
    char *p_src_buf;
    int nbytes;
    char *p_src_aux_buf;
    int nbytes_aux;
    XBOOL is_last_quantum;
} FSSERVER_REQUEST_EXTENDED_WRITE_PARAMS;


typedef struct _FSSERVER_REQUEST_TRUNCATE_PARAMS
{
    /*
      the file name of the file to truncate
    */
    const char *p_filename;
    XI64        new_file_size;
} FSSERVER_REQUEST_TRUNCATE_PARAMS;

typedef struct _FSSERVER_REQUEST_OPEN_PARAMS
{
    /*
      see detailed explanation of this struct attributes at the
      FS_SERVER_Open function explanation
    */
    const char *p_filename;
    /*
      Pointer to the file identifier of the opened file to be used for
      FS_SERVER_ExtendedRead, FS_SERVER_ExtendedWrite and
      FS_SERVER_Close. On success the struct will be filled with valid info
    */
    FSSERVER_FILE_INFO *p_fs_handle;

    xtvfsMode mode;
} FSSERVER_REQUEST_OPEN_PARAMS;

typedef struct _FSSERVER_REQUEST_CLOSE_PARAMS
{
    /*
      see detailed explanation of this struct attributes at the
      FS_SERVER_Close function explanation
    */
    FSSERVER_FILE_INFO *p_fs_handle;
} FSSERVER_REQUEST_CLOSE_PARAMS;

typedef struct _FSSERVER_REQUEST_GET_SIZE_PARAMS
{
    const char *p_file_name;
}FSSERVER_REQUEST_GET_SIZE_PARAMS;

typedef struct _FSSERVER_REQUEST_REPORT_END_PARAMS
{
    /*
        see detailed explanation of this struct attributes at the
        FS_SERVER_ReportEndRecord function explanation
    */
    FSSERVER_FILE_INFO *p_fs_handle;
    XI64                last_recorded_byte;
    XI64                last_recorded_time;
} FSSERVER_REQUEST_REPORT_END_PARAMS;

typedef struct _FSSERVER_REQUEST_REPORT_VFS_SEGMENTED_DOWNLOAD_END_PARAMS
{
    FSSERVER_FILE_INFO *p_fs_handle;
    XBOOL               is_start;
} FSSERVER_REQUEST_REPORT_VFS_SEGMENTED_DOWNLOAD_END_PARAMS ;

/*
  FS server request,
  delivered by FS server (using the requests pipe)
  to background threads execution
*/
typedef struct _FSSERVER_REQUEST
{
    FSSERVER_REQUEST_TYPE type;

    /*
      Pointer to GIGO data passed by FS server client
      (like FS server client name, etc.)
    */
    void *p_user_data;

    /* notify function (to be called in event_mgr context) */
    FSSRequestDoneNfyFunc nfy_func;

    union
    {
        FSSERVER_REQUEST_EXTENDED_READ_PARAMS 	                   request_ext_read_params;
        FSSERVER_REQUEST_EXTENDED_WRITE_PARAMS 	                   request_ext_write_params;
        FSSERVER_REQUEST_TRUNCATE_PARAMS	                   request_truncate_params;
	FSSERVER_REQUEST_OPEN_PARAMS 		                   request_open_params;
        FSSERVER_REQUEST_CLOSE_PARAMS 		                   request_close_params;
	FSSERVER_REQUEST_GET_SIZE_PARAMS 	                   request_get_size_params;
	FSSERVER_REQUEST_REPORT_END_PARAMS                         request_report_end_params;
	FSSERVER_REQUEST_REPORT_VFS_SEGMENTED_DOWNLOAD_END_PARAMS  request_raw_report_end_params;
    }params;
} FSSERVER_REQUEST;

/*
  FS server response,
  delivered by FS server's background threads
  (using the EVENTMGR_CallNfyFunc) to FS server event manager
  handler
*/
typedef struct _FSSERVER_RESPONSE_TO_EVENT_MGR
{
    FSSERVER_CLIENT_RESPONSE client_response;

    /* notify function (to be called in event_mgr context) */
    FSSRequestDoneNfyFunc nfy_func;
} FSSERVER_RESPONSE_TO_EVENT_MGR;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FS_SERVER_FILE_ID, "FS_SERVER");


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*
  requests pipe read and write file descriptors;
  this pipe is used to send requests to the
  FS server background threads
*/
static int RequestsPipeReadFd = -1;
static int RequestsPipeWriteFd = -1;

/*
  semaphore used to synchronize the read from the
  requests pipe by the FS server's threads
*/
static void *RequestsPipeReadSem = XNULL;

/*
  current active FS server threads number;
  used for server termination by FS_SERVER_Term
*/
static int ActiveBgThreadsNumber;

#ifdef XTVSER_FEATURE_SAM
#define SAM_CLIENT_ID (1)
#endif




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*
  a FS server's background thread main function.
  each thread reads request from the FS server's requests pipe
  and performs the requested FS calls using the XTVFS API.
  when processing is done, the thread calls EVENTMGR_CallNfyFunc
  with the response.
*/
PRVFUNC void *FsServerThread(_out_ void *p_arg);

/*
  notify function called by the event manager whenever EVENTMGR_CallNfyFunc
  is called.
  this function will call the callback function that the FS server client
  registered.
*/
PRVFUNC void RequestDoneEventHandler(_in_ EVENTMGR_NFY_DATA data);

/*
  FS_SERVER_Term request initiates a sequence of termination calls transfered
  between the FS server threads, using the requests pipe and updating the
  ActiveBgThreadsNumber counter value in such a way that the last active thread
  will deallocate all common resources; this function (IssueTerminationRequest) is
  the teminate function which is sent from the current deactivated thread to the
  following thread need to be terminated
*/
PRVFUNC void IssueTerminationRequest(void);

/*
  at the end of a FS server temination calls sequence,
  the last active thread, after self deactivation, use this function in order
  to deallocate all common resources (terminate the FS server: close the
  requests pipe)
*/
PRVFUNC void DeallocateCommonResources(void);

/* handles a FS server termination request */
PRVFUNC void HandleServerTermination(void);

/* handles FS server seek (part of extended read) request */
PRVFUNC void PerformSeek(_in_  FSSERVER_FILE_HANDLE 	    handle,
			 _in_ XI64 		*p_offset,
			 _in_  MS_SEEK_MODE 	    origin,
			 _out_ FSSERVER_STATUS     *p_seek_status,
			 _out_ XI64                *p_new_offset);

/* handles virtual FS get boundaries of stream file */
PRVFUNC void PerformGetAndLockBoundaries(
	    _in_  MS_VFS_SESSION_HANDLE vfs_session_handle,
	    _in_  XI64 requested_boundary_start,
	    _in_  XI64 requested_boundary_end,
	    _out_ XI64 *p_vfile_start_byte,
	    _out_ XI64 *p_vfile_end_byte,
	    _out_ FSSERVER_STATUS *p_get_boundaries_stat);

/* sends request to BG threads, via pipe */
PRVFUNC void SendRequestToBgThreads(_in_ const FSSERVER_REQUEST *p_request);

/* sends the response back to the FS server client on the event manager's thread */
PRVFUNC void SendResponse(_in_ FSSERVER_RESPONSE_TO_EVENT_MGR *p_response);

/* handles a FS server extended read request */
PRVFUNC void HandleExtendedRead(
    _in_ FSSERVER_REQUEST_EXTENDED_READ_PARAMS *p_ext_read_params,
    _out_ FSSERVER_RESPONSE_EXTENDED_READ *p_response_ext_read);

/* handles a FS server extended write request */
PRVFUNC void HandleExtendedWrite(
    _in_ FSSERVER_REQUEST_EXTENDED_WRITE_PARAMS *p_ext_write_params,
    _out_ FSSERVER_RESPONSE_EXTENDED_WRITE *p_response_ext_write);

/* handles a FS server open request */
PRVFUNC void HandleOpen(
    _in_ FSSERVER_REQUEST_OPEN_PARAMS *p_open_params,
    _out_ FSSERVER_RESPONSE_OPEN *p_response_open);

PRVFUNC void OpenVfsSession(
    _in_  const char           *p_vfs_filename,
    _out_ char                 *p_physical_filename,
    _out_ MS_VFS_SESSION_HANDLE *p_vfs_session_handle,
    _out_ XI64                  *p_file_size,
    _out_ FSSERVER_STATUS       *p_open_stat);


PRVFUNC void OpenFile(
    _in_  XCHAR           *p_physical_filename,
    _in_  xtvfsMode        mode,
    _out_ FSSERVER_FILE_HANDLE       *p_file_handle,
    _out_ XULONG          *p_file_required_alignment,
    _out_ XULONG          *p_file_sector_size,
    _out_ XI64            *p_file_size,
    _out_ FSSERVER_STATUS *p_open_stat);

/* handles a FS server close request */
PRVFUNC void HandleClose(
    _in_ const FSSERVER_REQUEST_CLOSE_PARAMS *p_close_params,
    _out_ FSSERVER_RESPONSE_CLOSE *p_response_close);

PRVFUNC FSSERVER_STATUS CloseVfsSession(
    _in_ MS_VFS_SESSION_HANDLE vfs_session_handle);

PRVFUNC FSSERVER_STATUS CloseFile(
    _in_ FSSERVER_FILE_HANDLE file_hanele);

/* handle report end record file request */
PRVFUNC void HandleReportEndRecord(
    _in_  const FSSERVER_REQUEST_REPORT_END_PARAMS *p_report_end_params,
    _out_ FSSERVER_RESPONSE_REPORT_END       *p_response_report_end);

/* handle segmneted download report end record file request */
PRVFUNC void HandleReportVfsSegmentedDownloadState(
    _in_  const FSSERVER_REQUEST_REPORT_VFS_SEGMENTED_DOWNLOAD_END_PARAMS *p_report_segmented_download_state_params,
    _out_ FSSERVER_RESPONSE_REPORT_END                                    *p_response_report_segmented_download_end);

/* hanldes a FS server get size request */
PRVFUNC void HandleGetSize(_in_ const char        *p_file_name ,
			   _out_ XI64             *p_size,
			   _out_ FSSERVER_STATUS  *p_status);

PRVFUNC void HandleTruncateByDiskAlignment(
    _in_ FSSERVER_REQUEST_TRUNCATE_PARAMS *p_truncate_params,
    _out_ FSSERVER_RESPONSE_TRUNCATE *p_response_truncate);

PRVFUNC void HandleGetSafeOffset(_in_ const char       *p_file_name,
				 _out_ XI64            *p_size,
				 _out_ FSSERVER_STATUS *p_status);
/* performs XTVFS_WriteEx and checks returned values */
PRVFUNC void PerformWrite(_in_ FSSERVER_FILE_HANDLE handle,
			  _in_ char *p_buffer,
			  _in_ int nbytes,
			  _out_ int *p_written_nbytes,
			  _out_ FSSERVER_STATUS *p_write_stat);

/* performs XTVFS_ReadEx and checks returned values */
PRVFUNC void PerformRead(
    _in_ FSSERVER_FILE_HANDLE handle,
    _in_ int nbytes,
    _out_ char *p_buffer,
    _out_ int *p_read_nbytes,
    _out_ FSSERVER_STATUS *p_read_stat);

/* gets the required alignment and sector size from XTVFS */
PRVFUNC FSSERVER_STATUS GetAlignment(_out_ XULONG *p_required_alignment,
				     _out_ XULONG *p_sector_size);

/* gets  file size */
PRVFUNC FSSERVER_STATUS GetFileSize(_in_ const char    *p_file_name,
				    _out_ XI64        	*p_file_size);

PRVFUNC void ConvertVfsStatusToFsServerStatus(
    _in_  MS_PORT_VFS_STATUS ms_vfs_status,
    _out_ FSSERVER_STATUS    *fsserver_status);

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
const char *FSServerStatusToStrings(_in_ FSSERVER_STATUS fsserver_status);

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

PRVFUNC const char *FSServerRequestTypeToString(
    _in_ FSSERVER_REQUEST_TYPE fsserver_request_type);


#ifdef XTVSER_FEATURE_SAM
PRVFUNC SAM_SEEK_MODE ConvertMsSeekModeToFsSeekMode(_in_  MS_SEEK_MODE ms_seek_mode);
#else
PRVFUNC XFS_SEEK_MODE ConvertMsSeekModeToFsSeekMode(_in_  MS_SEEK_MODE ms_seek_mode);
#endif

PRVFUNC FSSERVER_STATUS ConvertFsStatusToFsServerStatus(_in_  XSTATUS fs_status, char *error_prefix);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS FS_SERVER_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_Init");

    unsigned char i = 0;  /* iteration variable */

    /*
      parameter for the CreateThread function
      (used for FS server background threads creation)
    */
    char thread_abbreviation[THREAD_ABBREVIATION_LENGTH + 1];

    /*
      In non posix env, using message queue instead of pipe.
      Using this semaphore to makes sure the PipeReadFd and PipeWriteFd are
      already set to the right value (i.e. - the thread_handle) before they
      will be used
    */
    MS_PORT_CreateSemaphore(&RequestsPipeReadSem, 0); /* created locked */

    /* create the FS server background threads */
    for(i = 0; i < MAX_THREADS_NUMBER; i++)
    {
        snprintf (
            thread_abbreviation,
	    THREAD_ABBREVIATION_LENGTH + 1,
            "FS_WT_THREAD%d",
            i);

	/* create thread */
        MS_PORT_CreateThread(
	    thread_abbreviation,
	    FsServerThread,
	    E_MS_PORT_THREAD_TYPE_FS_WT,
	    XFALSE, /* do not create msg_q.
		       NOTE: flag IGNORED when using X_NDS_OS porting layer */
	    XNULL);

	/* this call will block until thread is up */
	INITERM_ThreadCreated(thread_abbreviation);
    }

    ActiveBgThreadsNumber = MAX_THREADS_NUMBER;

    /*
      Create the requests pipes.
      NOTE: Pipes are created AFTER thread creation in order to support non
      posix porting that is using the thread's message queue as the pipes
    */
    MS_PORT_PipeCreate(&RequestsPipeReadFd, &RequestsPipeWriteFd);

    /* releasing this semaphore unblocks the threads, now the pipes
       can be used.
    */
    MS_PORT_ReleaseSemaphore(RequestsPipeReadSem);

    XDEBUG_TRACE3_2("FS Server initiated (pipes: %d, %d)\n",
		    RequestsPipeReadFd, RequestsPipeWriteFd);

    return MS_STATUS_OK;
}


/*===========================================================================*/
PUBFUNC void FS_SERVER_ExtendedRead(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    _in_ FSSERVER_FILE_INFO *p_handle,
    _in_ XI64 *p_offset,
    _in_ MS_SEEK_MODE origin,
    _out_ char *p_dest_buf,
    _in_ int nbytes,
    _out_ char *p_dest_aux_buf,
    _in_ int nbytes_aux,
    _in_ XBOOL is_boundaries_required)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_ExtendedRead");

    FSSERVER_REQUEST request;

    /* create an extended read FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_EXTENDED_READ;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_ext_read_params.p_fs_handle = p_handle;

    request.params.request_ext_read_params.p_offset = p_offset;
    request.params.request_ext_read_params.origin = origin;
    request.params.request_ext_read_params.p_dest_buf = p_dest_buf;
    request.params.request_ext_read_params.nbytes = nbytes;
    request.params.request_ext_read_params.p_dest_aux_buf = p_dest_aux_buf;
    request.params.request_ext_read_params.nbytes_aux = nbytes_aux;

    request.params.request_ext_read_params.is_boundaries_required =
	is_boundaries_required;

    XDEBUG_TRACE3_3("ExtendedRead params before pipe: "
		    "offset = %#x:%#x, origin = %d\n",
		    XI64Hi(request.params.request_ext_read_params.p_offset),
		    XI64Low(request.params.request_ext_read_params.p_offset),
		    request.params.request_ext_read_params.origin);

    SendRequestToBgThreads(&request);
    return;
}

/*===========================================================================*/
PUBFUNC void FS_SERVER_ExtendedWrite(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    _in_ const FSSERVER_FILE_INFO *p_handle,
    _in_ XI64 *p_offset,
    _in_ MS_SEEK_MODE origin,
    _in_ char *p_src_buf,
    _in_ int nbytes,
    _in_ char *p_src_aux_buf,
    _in_ int nbytes_aux,
    _in_ XBOOL is_last_quantum)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_ExtendedWrite");
    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_5("handle = %d, p_src_buf = %p, nbytes = %d, "
		    "p_src_aux_buf = %p, nbytes_aux = %d",
		    p_handle, p_src_buf, nbytes, p_src_aux_buf, nbytes_aux);

    /* create an extended write FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_EXTENDED_WRITE;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_ext_write_params.handle = p_handle->file_handle;

    request.params.request_ext_write_params.p_offset = p_offset;
    request.params.request_ext_write_params.origin = origin;

    request.params.request_ext_write_params.p_src_buf = p_src_buf;
    request.params.request_ext_write_params.nbytes = nbytes;
    request.params.request_ext_write_params.p_src_aux_buf = p_src_aux_buf;
    request.params.request_ext_write_params.nbytes_aux = nbytes_aux;

    request.params.request_ext_write_params.is_last_quantum = is_last_quantum;

    SendRequestToBgThreads(&request);
    return;
}

/*===========================================================================*/
PUBFUNC void FS_SERVER_TruncateByDiskAlignment(
    _in_ FSSRequestDoneNfyFunc 	 nfy_func,
    _in_ void 			*p_user_data,
    _in_ const char 		*p_filename,
    _in_ XI64                    file_size_on_disk)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_TruncateByDiskAlignment");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE1_1("filename = %s", p_filename);


    /* create a truncate FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_TRUNCATE_BY_DISK_ALIGNMENT;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_truncate_params.p_filename    = p_filename;
    request.params.request_truncate_params.new_file_size = file_size_on_disk;

    SendRequestToBgThreads(&request);
}


/*===========================================================================*/
PUBFUNC void FS_SERVER_Open(
    _in_ FSSRequestDoneNfyFunc 	 nfy_func,
    _in_ void 			*p_user_data,
    _in_ const char 		*p_filename,
    _in_ FSSERVER_FILE_INFO 	*p_fs_handle,
    _in_ xtvfsMode 		 mode)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_Open");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("filename = %s", p_filename);


    /* create an open FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_OPEN;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_open_params.p_filename = p_filename;
    request.params.request_open_params.p_fs_handle = p_fs_handle;
    request.params.request_open_params.mode = mode;

    SendRequestToBgThreads(&request);
    return;
}

/*===========================================================================*/
PUBFUNC void FS_SERVER_Close(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    FSSERVER_FILE_INFO *p_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_Close");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("handle = 0x%x", p_handle);

    /* create a close FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_CLOSE;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_close_params.p_fs_handle = p_handle;

    SendRequestToBgThreads(&request);
    return;
}

/*===========================================================================*/
PUBFUNC void FS_SERVER_ReportVfsSegmentedDownloadState(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void                 *p_user_data,
    _in_ FSSERVER_FILE_INFO   *p_handle,
    _in_ XBOOL                 is_start)
{

    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_ReportVfsSegmentedDownloadState");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("handle = 0x%x", p_handle);

    /* create a set size FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_REPORT_SEGMENTED_DOWNLOAD_STATE;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_raw_report_end_params.p_fs_handle = p_handle;

    request.params.request_raw_report_end_params.is_start = is_start;

    SendRequestToBgThreads(&request);

    return;

}


/*===========================================================================*/
PUBFUNC void FS_SERVER_ReportEndRecord(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void  *p_user_data,
    _in_ FSSERVER_FILE_INFO *p_handle,
    _in_ XI64                  last_recorded_byte,
    _in_ XI64                  last_recorded_time)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_ReportEndRecord");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("handle = 0x%x", p_handle);

    /* create a set size FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_REPORT_END_RECORD;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_report_end_params.p_fs_handle = p_handle;

    XI64Set(&(request.params.request_report_end_params.last_recorded_byte),
	    &last_recorded_byte);
    XI64Set(&(request.params.request_report_end_params.last_recorded_time),
	    &last_recorded_time);

    SendRequestToBgThreads(&request);

    return;
}

/*===========================================================================*/
PUBFUNC void FS_SERVER_GetSafeOffset(_in_ FSSRequestDoneNfyFunc nfy_func,
				     _in_ const char           *p_file_name,
				     _in_ void                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_GetSafeOffset");
    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("filename = %s", p_file_name);

    /* create an  get file size FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_GET_SAFE_OFFSET;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_get_size_params.p_file_name = p_file_name;

    SendRequestToBgThreads(&request);
}


/*===========================================================================*/
PUBFUNC void FS_SERVER_GetSize(_in_ FSSRequestDoneNfyFunc nfy_func,
			       _in_ const char           *p_file_name,
			       _in_ void                 *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_GetSize");
    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_1("filename = %s", p_file_name);

    /* create an  get file size FS server request */
    request.type = E_FSSERVER_REQUEST_TYPE_GET_FILE_SIZE;
    request.p_user_data = p_user_data;
    request.nfy_func = nfy_func;

    request.params.request_get_size_params.p_file_name = p_file_name;

    SendRequestToBgThreads(&request);
}

PUBFUNC FSSERVER_STATUS FS_SERVER_GetSizeImmediate(_in_  const char    *p_file_name_in_locator,
                                                   _out_ XI64          *p_file_size)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_GetSizeImmediate");
    char               file_name[MS_MAX_FILE_NAME];
    MS_PORT_VFS_STATUS ms_vfs_status;
    FSSERVER_STATUS    fs_status = E_FSSERVER_STATUS_ERROR;

    ms_vfs_status = MS_PORT_VFS_GetPhysicalStreamFileName((XCHAR*) p_file_name_in_locator,
							  (XCHAR*) file_name);
    XERR_GO( E_MS_PORT_VFS_STATUS_SUCCESS == ms_vfs_status );

    fs_status = GetFileSize(file_name, p_file_size);
XDEBUG_EXIT_POINT:
    return fs_status;
}


/*===========================================================================*/
PUBFUNC void FS_SERVER_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("FS_SERVER_Term");

    FSSERVER_REQUEST request;

    XDEBUG_TRACE3_0("");

    /*
      create a FS server termination request and send it to the
      background threads.
      this request will initiate a sequence of termination calls transfered
      between the FS server threads, using the requests pipe and
      updating the ActiveBgThreadsNumber counter value, such that the last
      active thread will deallocate all common resources; the pipe can not be
      terminated since the background threads may be using it
    */
    request.type = E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER;

    SendRequestToBgThreads(&request);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendRequestToBgThreads(_in_ const FSSERVER_REQUEST *p_request)
/*!<
  \Description: Writes the request into a pipe,
  which will be read by one of the worker threads.
  \Parameters:
  \- p_request : The request to be sent.
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    /* write to pipe */
    MS_PORT_PipeWrite(RequestsPipeWriteFd,
		      (const char *)p_request,
		      sizeof(*p_request));
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void *FsServerThread(_out_ void *p_arg)
/*!<
  \Description: a FS server's background thread main function.
  each thread reads requests from the FS server's
  requests pipe and performs the requested FS calls using
  the XTVFS API.
  when processing is done, the thread writes a response to
  the responses pipe.
  \Parameters:
  \- p_arg : this parameter is not used
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FsServerThread");
    FSSERVER_REQUEST 			current_request;
    FSSERVER_RESPONSE_TO_EVENT_MGR 	current_response;
    XBOOL 				is_running = XTRUE;
    XBOOL 				send_response;
    int 				watchdog_handle;

    XDEBUG_TRACE1_2("FS Server thread started pid=%d thread id=%d",
		    MS_PORT_GetProcessID(),
		    MS_PORT_GetThreadID());

    /* register the new thread with the watchdog, this needs to be called
       before calling INITERM_ThreadIsUp, because we are relying on the
       INITERM semaphore to synchronize the calls to WATCHDOG_Register */
    watchdog_handle = WATCHDOG_RegisterThread(
	E_MS_PORT_THREAD_TYPE_FS_WT,
	WATCHDOG_WARN_TIME_FOR_FS_SERVER_OP,
	WATCHDOG_ASSERT_TIME_FOR_FS_SERVER_OP);

    /* This call will release the INITERM semaphore and allow the next thread
       to be created */
    INITERM_ThreadIsUp("fs_server_thread", E_MS_PORT_THREAD_TYPE_FS_WT);

    /*
      start running the FS server thread
      until a server termination request is received
    */
    while(is_running)
    {
	/* usually we want to send a response */
	send_response = XTRUE;

        /*
	  use this semaphore to synchronize the read from the
	  requests pipe by the FS server's threads
        */
	MS_PORT_AcquireSemaphore(RequestsPipeReadSem);

        /*
	  block until a request is received in the
	  FS server's request pipe
        */
        MS_PORT_PipeRead(RequestsPipeReadFd,
			 (char *)&current_request,
			 sizeof(current_request));

	MS_PORT_ReleaseSemaphore(RequestsPipeReadSem);

        XDEBUG_TRACE3_1("FS Server Request type is %s\n",
			FSServerRequestTypeToString(current_request.type));

	/* notify watchdog that operation is starting */
	WATCHDOG_BeginOp(watchdog_handle,
			 FSServerRequestTypeToString(current_request.type));

        /*
	  copy attributes (that are common to all responses)
	  from current request to current response
        */
        current_response.client_response.p_user_data =
	    current_request.p_user_data;
        current_response.nfy_func = current_request.nfy_func;
        current_response.client_response.request_type =
	    current_request.type;

	MS_ASSERT((current_request.type > E_FSSERVER_REQUEST_TYPE_INVALID) &&
		  (current_request.type < E_FSSERVER_REQUEST_TYPE_LAST));

        /* handle current request and send response */
        switch(current_request.type)
        {
	    case E_FSSERVER_REQUEST_TYPE_INVALID:
	    case E_FSSERVER_REQUEST_TYPE_LAST:
		MS_ASSERT_ZERO("Unhandled request\n");
		send_response = XFALSE;
		/* do nothing */
		break;

            case E_FSSERVER_REQUEST_TYPE_EXTENDED_READ:
                HandleExtendedRead(
		    &current_request.params.request_ext_read_params,
		    &current_response.client_response.response.
		    response_ext_read);
                break;

            case E_FSSERVER_REQUEST_TYPE_EXTENDED_WRITE:
		HandleExtendedWrite(
		    &current_request.params.request_ext_write_params,
		    &current_response.client_response.response.
		    response_ext_write);
                break;
	    case E_FSSERVER_REQUEST_TYPE_TRUNCATE_BY_DISK_ALIGNMENT:
		HandleTruncateByDiskAlignment(&current_request.params.request_truncate_params,
					      &current_response.client_response.response.response_truncate);
		break ;
            case E_FSSERVER_REQUEST_TYPE_OPEN:
                HandleOpen(
		    &current_request.params.request_open_params,
		    &current_response.client_response.response.response_open);
                break;

            case E_FSSERVER_REQUEST_TYPE_CLOSE:
                HandleClose(
		    &current_request.params.request_close_params,
		    &current_response.client_response.response.response_close);
                break;

	    case E_FSSERVER_REQUEST_TYPE_GET_FILE_SIZE:
		/*We use the same p_filename as it's allocated by disksrc and valid for the whole operation
		  there is no need to fear for memory corruption*/
		HandleGetSize(
		    current_request.params.request_get_size_params.p_file_name ,
		    &current_response.client_response.response.response_get_size.size,
		    &current_response.client_response.response.response_get_size.size_stat);
		break;
	    case E_FSSERVER_REQUEST_TYPE_GET_SAFE_OFFSET:
		HandleGetSafeOffset(
		    current_request.params.request_get_size_params.p_file_name,
		    &current_response.client_response.response.response_get_size.size,
		    &current_response.client_response.response.response_get_size.size_stat);
		break;
	    case E_FSSERVER_REQUEST_TYPE_REPORT_END_RECORD:
		HandleReportEndRecord(
		    &current_request.params.request_report_end_params,
		    &current_response.client_response.response.
                    response_report_end);
		break;
	    case E_FSSERVER_REQUEST_TYPE_REPORT_SEGMENTED_DOWNLOAD_STATE:
		HandleReportVfsSegmentedDownloadState(
		    &current_request.params.request_raw_report_end_params,
		    &current_response.client_response.response.response_report_end);
		break ;

        case E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER:
		/* time to stop the loop, and exit this thread */
		is_running = XFALSE;
		/* will either send a message to the next thread to terminate
		   itself, or send response to the client if this is already
		   the last thread
		*/
                HandleServerTermination();
		send_response = XFALSE;
                break;
        }/* switch */

	/* notify watchdog that operation has ended*/
	WATCHDOG_EndOp(watchdog_handle);

	if (send_response && current_response.nfy_func)
	{
	    SendResponse(&current_response);
	}
    }/* while */
    return NULL;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RequestDoneEventHandler(_in_ EVENTMGR_NFY_DATA data)
/*!<
  \Description: notify function called by the event manager whenever
  EVENTMGR_CallNfyFunc is called; this function will call
  the callback function that the FS server client registered.
  \Parameters:
  \- data : event manager's notify requested data
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestDoneEventHandler");

    FSSERVER_RESPONSE_TO_EVENT_MGR response;

    MS_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    /* read the response from the event manager's notify requested data */
    response = *(FSSERVER_RESPONSE_TO_EVENT_MGR *)
	data.data.nfy_requested_data.p_arg;

    MS_ASSERT(data.data.nfy_requested_data.arg_size == sizeof(response));
    XDEBUG_TRACE3_1("Event manager received response with type %s\n",
		    FSServerRequestTypeToString(
			response.client_response.request_type));

    MS_ASSERT((response.client_response.request_type >
	       E_FSSERVER_REQUEST_TYPE_INVALID)
	      &&
	      (response.client_response.request_type <
	       E_FSSERVER_REQUEST_TYPE_LAST));

    /* call the callback */
    if(response.client_response.request_type !=
       E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER)
    {
	response.nfy_func(&(response.client_response));
    }
    else
    {
	MS_ASSERT_ZERO("type of response in FS Server is TERMINATE_SERVER ");
    }
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void IssueTerminationRequest(void)
/*!<
  \Description: FS_SERVER_Term request initiates a sequence of termination
  calls transfered between the FS server threads, using
  the requests pipe and updating the ActiveBgThreadsNumber
  counter value in such a way that the last active thread will
  deallocate all common resources; this function
  (IssueTerminationRequest) is the teminate function which is
  sent from the current deactivated thread to the following
  thread need to be terminated
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    FSSERVER_REQUEST request;
    /*
      create a FS server termination request by the current
      deactivated FS server background thread and send it to
      the other activated threads
    */
    request.type = E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER;

    SendRequestToBgThreads(&request);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DeallocateCommonResources(void)
/*!<
  \Description: at the end of a FS server temination calls sequence,
  the last active thread, after self deactivation, use this function
  in order to deallocate all common resources (terminate the FS
  server: close the requests pipe)
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DeallocateCommonResources");

    XDEBUG_TRACE3_0("FS Server closes RequestsPipeWriteFd\n");
    MS_PORT_PipeClose(RequestsPipeWriteFd);
    RequestsPipeWriteFd = -1;

    XDEBUG_TRACE3_0("FS Server closes RequestsPipeReadFd\n");
    MS_PORT_PipeClose(RequestsPipeReadFd);
    RequestsPipeReadFd = -1;

    XDEBUG_TRACE3_0("FS Server closes RequestsPipeReadSem\n");
    MS_PORT_DestroySemaphore(RequestsPipeReadSem);
    RequestsPipeReadSem = XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleServerTermination(void)
/*!<
  \Description: handles a FS server termination request
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleServerTermination");

    /* decrement number of threads left */
    ActiveBgThreadsNumber--;

    /*
      active FS server background threads still exist,
      therefore another termination request is sent to the next
      active thread and common resources can not be deallocated
      yet
    */
    if(ActiveBgThreadsNumber > 0)
    {
	/* don't send client response, since there are more threads */
        IssueTerminationRequest();
	INITERM_ThreadIsDown("fs_server");
    }
    else  /* ActiveBgThreadsNumber == 0 */
    {
	/*
	  no more active FS server background threads exist,
	  i.e. this is the last thread and it already deactivated itself
	  and therefore it could deallocate all the common resources
	  (terminate the FS server: close the requests pipe, destroy semaphore)
	*/
        DeallocateCommonResources();
	INITERM_ThreadIsDown("fs_server");
	XDEBUG_TRACE3_0("FS Server background threads exiting\n");
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendResponse(_in_ FSSERVER_RESPONSE_TO_EVENT_MGR *p_response)
/*!<
  \Description: sends the response back to the FS server client on the event
  manager's thread using EVENTMGR_CallNfyFunc
  \Parameters:
  \- p_response : pointer to the response to send in the event manager's
  notify requested data
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    /* response is sent only if the client provided a callback function */
    EVENTMGR_CallNfyFunc(
	RequestDoneEventHandler,
	NO_USER_DATA,
	p_response,
	sizeof(*p_response));
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleExtendedRead(
    _in_ FSSERVER_REQUEST_EXTENDED_READ_PARAMS 	*p_ext_read_params,
    _out_ FSSERVER_RESPONSE_EXTENDED_READ 	*p_response_ext_read)
/*!<
  \Description: handles a FS server extended read request
  \Parameters:
  \- p_ext_read_params : pointer to extended read request parameters
  \- p_response_ext_read : pointer to extended read response
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleExtendedRead");

    XI64            range_end_byte;
    XI64            nbytes64;

    XDEBUG_TRACE3_3(
	"ExtendedRead params after pipe:"
	", offset = %#x:%#x, origin = %d\n",
	XI64Hi(p_ext_read_params->p_offset),
	XI64Low(p_ext_read_params->p_offset),
	p_ext_read_params->origin);

    /* Assert if we got aux bytes to read without a normal bytes
       to read! */
    MS_ASSERT(!((p_ext_read_params->nbytes_aux != 0) &&
		(p_ext_read_params->nbytes == 0)));

    /*
       Check the boundaries of virtual file.
       This required also if read fails or was not requested at all, and
       should be before seek, since:
       1. Need to request and lock the range in VFS layer, in order to
       prevent other components from "touching" this range.

       2. In any case - Need to re-request a new range in order to
       "release" the previous range requested.

       3. Give the client an option to get the boundaries without reading
       from this range (currently not used).
    */
    if (p_ext_read_params->is_boundaries_required)
    {
        XDEBUG_TRACE3_0("get virtual file boundaries issued\n");

	/*
	   calculate the end of read boundary:
	   range_end = offset + nbytes + nbytes_aux
	   Notes:
	   1. if nbytes == 0, the end offset is equal to start offset.
	   2. This calculation relays on the given p_offset as an
	   ABSOLUTE OFFSET OF THE FILE.
	   The calculation will not work for relative offsets.
	*/
	XI64SetLong(&nbytes64, 0, p_ext_read_params->nbytes);
	XI64Add(&range_end_byte, p_ext_read_params->p_offset, &nbytes64);

	XI64SetLong(&nbytes64, 0, p_ext_read_params->nbytes_aux);
	XI64Add(&range_end_byte, &range_end_byte, &nbytes64);

	PerformGetAndLockBoundaries(
	    p_ext_read_params->p_fs_handle->vfs_session_handle,
	    *(p_ext_read_params->p_offset),
	    range_end_byte,
	    &(p_response_ext_read->vfile_start_byte),
	    &(p_response_ext_read->vfile_end_byte),
	    &(p_response_ext_read->get_boundaries_stat));
    }
    else /* boundaries are not required */
    {
	XI64Set(&(p_response_ext_read->vfile_start_byte), &ms_zero64);
	XI64Set(&(p_response_ext_read->vfile_end_byte), &ms_zero64);

        p_response_ext_read->get_boundaries_stat = E_FSSERVER_STATUS_SUCCESS;
    }

    /* first, make sure that we can read from the file,
       i.e. the read file handle is opened */
    if (p_ext_read_params->p_fs_handle->file_handle == -1)
    {
	p_response_ext_read->seek_stat =
	    E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;
	p_response_ext_read->read_stat =
	    E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;
	p_response_ext_read->read_aux_stat =
	    E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;

	MS_ASSERT_ZERO("Failed to get file handle");
	XERR_GO(p_ext_read_params->p_fs_handle->file_handle != -1); /* will always jump */
    }

    /* if the seek is requested */
    if(p_ext_read_params->p_offset)
    {
	/* seek */
	PerformSeek(p_ext_read_params->p_fs_handle->file_handle,
		    p_ext_read_params->p_offset,
		    p_ext_read_params->origin,
		    &p_response_ext_read->seek_stat,
		    &p_response_ext_read->new_offset);

	/* if seek did not success, exit without reading anything */
	if ((p_response_ext_read->seek_stat != E_FSSERVER_STATUS_SUCCESS) &&
	    (p_response_ext_read->seek_stat != E_FSSERVER_STATUS_EOF) &&
	    (p_response_ext_read->seek_stat != E_FSSERVER_STATUS_BOF))
	{
	    p_response_ext_read->read_nbytes = 0;
	    p_response_ext_read->read_nbytes_aux = 0;

	    MS_ASSERT_ZERO("FS Seek failed!");
	    XERR_GO(p_response_ext_read->seek_stat ==
		    E_FSSERVER_STATUS_SUCCESS); /* will always jump */
	}
    }
    else /* seek is NOT requested */
    {
        XI64Set(&(p_response_ext_read->new_offset),
		&ms_zero64);

        p_response_ext_read->seek_stat = E_FSSERVER_STATUS_SUCCESS;
    }

    /* if the 1st read is requested */
    if(p_ext_read_params->nbytes)
    {
        XDEBUG_TRACE3_0("XTVFS_ReadEx issued\n");
        PerformRead(
	    p_ext_read_params->p_fs_handle->file_handle,
	    p_ext_read_params->nbytes,
	    p_ext_read_params->p_dest_buf,
	    &p_response_ext_read->read_nbytes,
	    &p_response_ext_read->read_stat);
    }
    else /* 1st read is NOT requested */
    {
        p_response_ext_read->read_nbytes = 0;
        p_response_ext_read->read_stat = E_FSSERVER_STATUS_SUCCESS;
    }

    /* if the 2nd read (into auxiliary buffer) is requested,
       read only if the first read succeeded to read all the required
       bytes. Otherwise, we may read the aux bytes into the wrong place! */
    if (p_ext_read_params->nbytes_aux == 0)
    {
	/* aux read is not requested */
        p_response_ext_read->read_nbytes_aux = 0;
        p_response_ext_read->read_aux_stat = E_FSSERVER_STATUS_SUCCESS;
    }
    else if ((p_ext_read_params->nbytes == 0) ||
	     (p_ext_read_params->nbytes != p_response_ext_read->read_nbytes))
    {
	/* there are aux bytes to read, but the nbytes were zero, or failed to
	   read the nbytes ==> do not read the aux bytes, and report the same stat
	   as the nbytes read returned -
	   If real error - need to return real error from aux bytes as well
	   If EOF/BOF - need to return the same
	   If status SUCCESS - return success. */
	XDEBUG_WARN1_3("Aux bytes could not be read! nbytes_aux=%lu, nbytes=%lu, "
		       "read_nbytes=%lu.",
		       p_ext_read_params->nbytes_aux,
		       p_ext_read_params->nbytes,
		       p_response_ext_read->read_nbytes);

        p_response_ext_read->read_nbytes_aux = 0;
        p_response_ext_read->read_aux_stat = p_response_ext_read->read_stat;
    }
    else /* valid case - aux exist */
    {
        XDEBUG_TRACE3_0("XTVFS_ReadEx (into auxiliary buffer) issued\n");
        PerformRead(
	    p_ext_read_params->p_fs_handle->file_handle,
	    p_ext_read_params->nbytes_aux,
	    p_ext_read_params->p_dest_aux_buf,
	    &(p_response_ext_read->read_nbytes_aux),
	    &(p_response_ext_read->read_aux_stat));
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PerformSeek(_in_ FSSERVER_FILE_HANDLE 		 handle,
			 _in_ XI64 		*p_offset,
			 _in_ MS_SEEK_MODE 	 origin,
			 _out_ FSSERVER_STATUS     *p_seek_status,
			 _out_ XI64                *p_new_offset)
/*!<
  \Description: Seek to the requested position, and
  \Parameters:
  \- handle: xtvfs file handle
  \- p_offset: pointer to offset, relative to origin
  \- origin: the origin from which to repostion
  \- seek_status: the xtvfs return status
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PerformSeek");
    XSTATUS seek_status;

    XDEBUG_TRACE3_4("IN: handle = %d, offset = %#x:%#x, origin = %d", handle, XI64Hi(p_offset), XI64Low(p_offset), origin);

#ifdef XTVSER_FEATURE_SAM
    seek_status = SAM_Seek(SAM_CLIENT_ID, handle, p_offset, ConvertMsSeekModeToFsSeekMode(origin), p_new_offset);
#else
    seek_status = XTVFS_Seek(handle, p_offset, ConvertMsSeekModeToFsSeekMode(origin), p_new_offset);
#endif

    *p_seek_status = ConvertFsStatusToFsServerStatus(seek_status, "PerformSeek");
}

/**
 * @brief get boundaries in bytes of virtual file
 * @pre vfs session is opened
 *
 * @param vfs_session_handle handle to vfs session
 * @param requested_boundary_start start of baundary requested
 * @param requested_boundary_end end of baundary requested
 * @param p_vfile_start_byte pointer to returned start byte
 * @param p_vfile_end_byte pointer to returned end byte
 * @param p_get_boundaries_stat status returned
 *
 * @temporal synchronous, immediate
 */
PRVFUNC void PerformGetAndLockBoundaries(
	    _in_  MS_VFS_SESSION_HANDLE vfs_session_handle,
	    _in_  XI64 requested_boundary_start,
	    _in_  XI64 requested_boundary_end,
	    _out_ XI64 *p_vfile_start_byte,
	    _out_ XI64 *p_vfile_end_byte,
	    _out_ FSSERVER_STATUS *p_get_boundaries_stat)
{
    XDEBUG_DEFINE_FUNC_INFO("PerformGetAndLockBoundaries");

    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;

    XDEBUG_TRACE3_0("IN");

    ms_vfs_status = MS_PORT_VFS_GetAndLockBoundaries(
	vfs_session_handle,
	requested_boundary_start,
	requested_boundary_end,
	p_vfile_start_byte,
	p_vfile_end_byte);

    ConvertVfsStatusToFsServerStatus(ms_vfs_status, p_get_boundaries_stat);

    MS_ASSERT((*p_get_boundaries_stat == E_FSSERVER_STATUS_SUCCESS) ||
	      (*p_get_boundaries_stat == E_FSSERVER_STATUS_EOF) ||
	      (*p_get_boundaries_stat == E_FSSERVER_STATUS_BOF));

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleExtendedWrite(
    _in_ FSSERVER_REQUEST_EXTENDED_WRITE_PARAMS *p_ext_write_params,
    _out_ FSSERVER_RESPONSE_EXTENDED_WRITE *p_response_ext_write)
/*!<
  \Description: handles a FS server extended write request
  \Parameters:
  \- p_ext_write_params : pointer to extended write request parameters
  \- p_response_ext_write : pointer to extended write response
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleExtendedWrite");

    XBOOL           is_perform_write = XTRUE;

    /* if this is the last quantum, check if need to
       write it to the disk at all.
       The last quantum is not aligned to LCM and includes null
       bytes padding */
    if (p_ext_write_params->is_last_quantum)
    {
	MS_PORT_VFS_IsWriteLastQuantum(&is_perform_write);
	XDEBUG_TRACE1_1("Last Quantum: is_perform_write=%s.",
			XBOOL_TO_STRING(is_perform_write));
    }

    /* seek to given offset, if required */
    if ((is_perform_write == XTRUE) && (p_ext_write_params->p_offset) &&
		((!XI64Equal0(p_ext_write_params->p_offset)) ||
	    ((XI64Equal0(p_ext_write_params->p_offset))  && (p_ext_write_params->origin != MS_SEEK_MODE_CUR))))
    /* Additional conditions in order to avoide pointless seeks (in BDL) */
    {
	/* seek */
	PerformSeek(p_ext_write_params->handle,
		    p_ext_write_params->p_offset,
		    p_ext_write_params->origin,
		    &p_response_ext_write->seek_stat,
		    &p_response_ext_write->new_offset);

	/* if seek did not success, exit without reading anything */
	if ((p_response_ext_write->seek_stat != E_FSSERVER_STATUS_SUCCESS) &&
	    (p_response_ext_write->seek_stat != E_FSSERVER_STATUS_EOF) &&
	    (p_response_ext_write->seek_stat != E_FSSERVER_STATUS_BOF))
	{
	    p_response_ext_write->write_nbytes = 0;
	    p_response_ext_write->write_nbytes_aux = 0;

	    MS_ASSERT_ZERO("FS Seek failed!");
	    XERR_GO(p_response_ext_write->seek_stat ==
		    E_FSSERVER_STATUS_SUCCESS); /* will always jump */
	}
    }
    else /* seek is NOT requested, or write should be discarded */
    {
        XI64Set(&(p_response_ext_write->new_offset), &ms_zero64);
        p_response_ext_write->seek_stat = E_FSSERVER_STATUS_SUCCESS;
    }

    /* write first buffer always */
    if (is_perform_write == XTRUE)
    {
	XDEBUG_TRACE3_0("XTVFS_WriteEx issued\n");
	PerformWrite(p_ext_write_params->handle,
		     p_ext_write_params->p_src_buf,
		     p_ext_write_params->nbytes,
		     &(p_response_ext_write->write_nbytes),
		     &(p_response_ext_write->write_stat));
    }
    else /* write should be discarded */
    {
        p_response_ext_write->write_nbytes = 0;
        p_response_ext_write->write_stat = E_FSSERVER_STATUS_SUCCESS;
    }

    /* Assert if we got aux bytes to write without first bytes! */
    MS_ASSERT((p_ext_write_params->nbytes_aux == 0) ||
	      (p_ext_write_params->nbytes != 0));

    /* if the 2nd write (from auxiliary buffer) is requested,
       and only if the first write succeeded */
    if ((is_perform_write == XTRUE) &&
	(p_ext_write_params->nbytes_aux) &&
	(p_ext_write_params->nbytes == p_response_ext_write->write_nbytes))
    {
        XDEBUG_TRACE3_0("XTVFS_WriteEx (from auxiliary buffer) issued\n");
	PerformWrite(p_ext_write_params->handle,
		     p_ext_write_params->p_src_aux_buf,
		     p_ext_write_params->nbytes_aux,
		     &(p_response_ext_write->write_nbytes_aux),
		     &(p_response_ext_write->write_aux_stat));
    }
    else /* 2nd write is NOT requested, or all write should be discarded */
    {
        p_response_ext_write->write_nbytes_aux = 0;
        p_response_ext_write->write_aux_stat = E_FSSERVER_STATUS_SUCCESS;
    }

XDEBUG_EXIT_POINT:
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTruncateByDiskAlignment(
    _in_ FSSERVER_REQUEST_TRUNCATE_PARAMS *p_truncate_params,
    _out_ FSSERVER_RESPONSE_TRUNCATE *p_response_truncate)
/*!<
  \Description: handles a FS server truncate request
  \Parameters:
  \- p_open_params : pointer to truncate request parameters
  \- p_response_open : pointer to truncate response
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTruncateByDiskAlignment");
    MS_STATUS       ms_status = MS_STATUS_FILE_ERROR;
    XTVFSSTATUS     xtvfs_status = XTVFS_SUCCEED;
    FSSERVER_STATUS fs_server_status = E_FSSERVER_STATUS_ERROR;
    xtvfsFile       file_handle;
    XBOOL           file_opened = XFALSE;
    const char*     file_name_in_locator = p_truncate_params->p_filename ;
    char            file_name[MS_MAX_FILE_NAME];
    XI64            rounded_up_new_file_size;
    XULONG          required_alignment;
    XULONG          sector_size;
    XI64            alignment_unit_xi64;

    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_INVALID;

    ms_vfs_status = MS_PORT_VFS_GetPhysicalStreamFileName((XCHAR*)file_name_in_locator,
							  (XCHAR*)file_name);

    XERR_GO( E_MS_PORT_VFS_STATUS_SUCCESS == ms_vfs_status );

#ifdef SAM_API_SUPPORT
	xtvfs_status = SAM_Open(SAM_CLIENT_ID,(char*)file_name,
				(unsigned)XFS_MODE_VFS | (unsigned)XFS_MODE_RDWR,
				NULL, 
                &file_handle);
#else
    xtvfs_status = XTVFS_Open((char*)file_name,
			      (unsigned)XFS_MODE_VFS | (unsigned)XFS_MODE_RDWR,
			      NULL, /* pfilesize - for future use (set to 0) */
			      &file_handle);
#endif

    XDEBUG_TRACE1_3("file hande=%d was opened. file_name=%s, stat=%d.",
		    file_handle, file_name, xtvfs_status);
    XERR_GO(XTVFS_SUCCEED == xtvfs_status);

    file_opened = XTRUE; /* mark file was opened. will need to be closed */

    fs_server_status = GetAlignment(&required_alignment, &sector_size);
    XERR_GO(E_FSSERVER_STATUS_SUCCESS == fs_server_status);
    XI64SetLong(&alignment_unit_xi64,0,required_alignment);

    MSUTILS_RoundUp64(&p_truncate_params->new_file_size,&alignment_unit_xi64 , &rounded_up_new_file_size);

#ifndef XTVSER_DISABLE_XTVFS
    xtvfs_status = XTVFS_SetMaxOffset(file_handle, &rounded_up_new_file_size);
#else
    XDEBUG_ERR1_0("XTVFS not supported");
    xtvfs_status = XTVFS_ERROR;
#endif
    XERR_GO(XTVFS_SUCCEED == xtvfs_status);

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    if (file_opened == XTRUE)    /* if file was opened - close it */
    {
#ifdef SAM_API_SUPPORT
        if(SAM_Close(SAM_CLIENT_ID,file_handle) != SAM_OK)
#else
    	if(XTVFS_Close(file_handle) != XTVFS_SUCCEED)
#endif
    	{
    	    XDEBUG_ERR1_1("XTVFS_Close failed. file_handle=%d.", file_handle);
    	    MS_ASSERT_ZERO("XTVFS_Close failed");
    	    ms_status = MS_STATUS_FILE_ERROR;
    	}
    }
    p_response_truncate->trucnate_stat = ConvertFsStatusToFsServerStatus(xtvfs_status, "Truncate");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleOpen(
    _in_ FSSERVER_REQUEST_OPEN_PARAMS *p_open_params,
    _out_ FSSERVER_RESPONSE_OPEN *p_response_open)
/*!<
  \Description: handles a FS server open request
  \Parameters:
  \- p_open_params : pointer to open request parameters
  \- p_response_open : pointer to open response
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOpen");

    XI64       xtvfs_file_size;

    p_response_open->open_stat = E_FSSERVER_STATUS_INVALID;

    /* initialize the returned fs_handle */
    p_open_params->p_fs_handle->file_handle = -1;
    p_open_params->p_fs_handle->vfs_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;
    memset(p_open_params->p_fs_handle->file_name, 0, MS_VFS_MAX_PATH_SIZE);

    /* first, open session to MS_VFS */
    OpenVfsSession((char *)p_open_params->p_filename,
		   (char *)p_open_params->p_fs_handle->file_name,
		   &(p_open_params->p_fs_handle->vfs_session_handle),
		   &(p_response_open->file_size),
		   &(p_response_open->open_stat));

    /* if open MS_VFS session succeeded,
       open the physical file in XTVFS */
    if (p_response_open->open_stat == E_FSSERVER_STATUS_SUCCESS)
    {
	OpenFile((XCHAR *)p_open_params->p_fs_handle->file_name,
		 p_open_params->mode,
		 &(p_open_params->p_fs_handle->file_handle),
		 &(p_response_open->disk_required_alignment),
		 &(p_response_open->disk_sector_size),
		 &xtvfs_file_size,
		 &(p_response_open->open_stat));

	/* if open file failed, need to close the vfs
	   session before returning */
	if (p_response_open->open_stat != E_FSSERVER_STATUS_SUCCESS)
	{
	    p_open_params->p_fs_handle->file_handle = -1;
	    CloseVfsSession(p_open_params->p_fs_handle->vfs_session_handle);

	    MS_ASSERT_ZERO("Failed to open xtvfs file");
	}

	XDEBUG_TRACE1_7("file=%d, VFS session=%d, file path=%s "
			"VFS file_size=[%d, %d], XTVFS file_size=[%d, %d].",
			p_open_params->p_fs_handle->file_handle,
			p_open_params->p_fs_handle->vfs_session_handle,
			p_open_params->p_fs_handle->file_name,
			XI64Hi(&(p_response_open->file_size)),
			XI64Low(&(p_response_open->file_size)),
			XI64Hi(&xtvfs_file_size),
			XI64Low(&xtvfs_file_size));

	/* If the VFS file size is infinite (not updated, or using VFS stubs),
	   put the XTVFS file size */
	if (XI64Equal(&(p_response_open->file_size), &ms_max64))
	{
	    XI64Set(&(p_response_open->file_size), &xtvfs_file_size);
	}

	/* If VFS file size is not infinite, i.e. there is a legal size,
	   Verify that the VFS file size is smaller or
	   equal to xtvfs file size */
	MS_ASSERT(XI64GE(&xtvfs_file_size, &(p_response_open->file_size)));
    }
    else /* open vfs session failed */
    {
	MS_ASSERT_ZERO("Failed to open VFS session");
    }

    return;
}

/**
 * @brief open a session to Virtual File System.
 *        update the response status and session handle.
 *
 * @param p_vfs_filename the vfs file name (vfile or real file)
 * @param p_physical_filename return the xtvfs file name
 *
 * @temporal synchronous, long
 * @sa CloseVfsSession
 */
PRVFUNC void OpenVfsSession(
    _in_  const char            *p_vfs_filename,
    _out_ char                  *p_physical_filename,
    _out_ MS_VFS_SESSION_HANDLE *p_vfs_session_handle,
    _out_ XI64                  *p_file_size,
    _out_ FSSERVER_STATUS       *p_open_stat)
{
    XDEBUG_DEFINE_FUNC_INFO("OpenVfsSession");

    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_INVALID;

    XDEBUG_TRACE3_0("IN");

    /*
       Open the VFS session and get the file size:
       get the end content byte from VFS.
       NOTE: we're later relaying on this offset as an ABSOLUTE
       position in the file, for XTVFS Seek
    */
    ms_vfs_status = MS_PORT_VFS_OpenSession(
	p_vfs_filename,
	p_vfs_session_handle,
	p_file_size,
	p_physical_filename);

    ConvertVfsStatusToFsServerStatus(ms_vfs_status,
				     p_open_stat);

    XDEBUG_TRACE1_5("MFS session=%d, file_size=[%d, %d], "
		    "mfs_stat=%d, ms stat=%d",
		    *p_vfs_session_handle,
		    XI64Hi(p_file_size),
		    XI64Low(p_file_size),
		    ms_vfs_status,
		    *p_open_stat);

    MS_XERR_AB(*p_open_stat == E_FSSERVER_STATUS_SUCCESS);

XDEBUG_EXIT_POINT:
    if (*p_open_stat != E_FSSERVER_STATUS_SUCCESS)
    {
	/* if failed to open the file, set the size to invalid */
	XI64Set(p_file_size, &ms_max64);
    }

    return;
}

/**
 * @brief open XTVFS physical file on the disk,
 *        and update the response status, file handle,
 *        alignment, sector size and file size.
 *
 * @param p_physical_filename the file name to open
 * @param mode the xtvfs mode to open
 *
 * @temporal synchronous, long
 * @sa CloseFile
 */
PRVFUNC void OpenFile(
    _in_  XCHAR           *p_physical_filename,
    _in_  xtvfsMode       mode,
    _out_ FSSERVER_FILE_HANDLE       *p_file_handle,
    _out_ XULONG          *p_file_required_alignment,
    _out_ XULONG          *p_file_sector_size,
    _out_ XI64            *p_file_size,
    _out_ FSSERVER_STATUS *p_open_stat)
{
    XDEBUG_DEFINE_FUNC_INFO("OpenFile");

    XSTATUS fs_open_status;
#ifdef ENABLE_LP64_SUPPORT
	XLONG sam_handle;
#endif

    XDEBUG_TRACE1_2("IN: Calling open: %s with mode : %x", p_physical_filename, mode);

#ifdef XTVSER_FEATURE_SAM
#ifdef ENABLE_LP64_SUPPORT
	fs_open_status = SAM_Open(SAM_CLIENT_ID,(char*)p_physical_filename,
				mode,
				0, &sam_handle);
	*p_file_handle = (FSSERVER_FILE_HANDLE)sam_handle;
#else
    fs_open_status = SAM_Open(SAM_CLIENT_ID,(char*)p_physical_filename,
				 mode,
				 0, p_file_handle);
#endif
#else
    fs_open_status = XTVFS_Open((char*)p_physical_filename, mode,
		   0, /* XI64* pfilesize - for future use (set to 0) */
		   p_file_handle);
#endif

    XDEBUG_TRACE1_2("XTVFS_Open returned: %d, file handle=%d ", fs_open_status, *p_file_handle);

    *p_open_stat = ConvertFsStatusToFsServerStatus(fs_open_status, "OpenFile");

    if( E_FSSERVER_STATUS_SUCCESS == *p_open_stat )
    {
	if ((p_file_required_alignment != NULL) && (p_file_sector_size != NULL))
	{
	    /* get alignment */
	    *p_open_stat =
		GetAlignment(p_file_required_alignment,
			     p_file_sector_size);
	}

	/* if alignment succeeded, get file size */
	if ((*p_open_stat == E_FSSERVER_STATUS_SUCCESS) &&
	    (p_file_size != NULL))
	{
	    *p_open_stat =
		GetFileSize((char*)p_physical_filename,
			    p_file_size);
	}

	/* if failed to get alignment or file size, close the file */
	if (*p_open_stat != E_FSSERVER_STATUS_SUCCESS)
	{
	    /* don't return the close error status.
	       Need to keep the original error status */
	    CloseFile(*p_file_handle);
	}
    }

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC FSSERVER_STATUS GetAlignment(_out_ XULONG *p_required_alignment,
				     _out_ XULONG *p_sector_size)
/*!<
  \Description: Gets file alignment and sector size
  \Parameters:
  \- p_required_alignment : alignment size in bytes
  \- p_sector_size : sector size in bytes
  \Temporal Properties: Synchronous, Long
  \Returns: E_FSSERVER_STATUS_SUCCESS if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetAlignment");
    FSSERVER_STATUS ms_status = E_FSSERVER_STATUS_SUCCESS;

    if(MS_PORT_VFS_GetDiskProperties(p_required_alignment, p_sector_size) ==
       E_MS_PORT_VFS_STATUS_SUCCESS)
    {
	XDEBUG_TRACE1_2("MS_PORT_VFS_GetDiskProperties: alignment = %d, sector_size = %d",
			*p_required_alignment, *p_sector_size);
    }
    else
    {
	ms_status = E_FSSERVER_STATUS_ERROR;
	XDEBUG_ERR1_0("MS_PORT_VFS_GetDiskProperties failed\n");
    }
    return ms_status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC FSSERVER_STATUS GetFileSize(_in_  const char    *p_file_name,
				    _out_ XI64        	*p_file_size)
/*!<
  \Description: Gets file size
  \Parameters:
  \- p_file_name : Name of file
  \- p_file_size : Will hold file size
  \Temporal Properties: Synchronous, Long
  \Returns: E_FSSERVER_STATUS_SUCCESS if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetFileSize");

    FSSERVER_STATUS   ms_status = E_FSSERVER_STATUS_ERROR ;

#ifdef XTVSER_FEATURE_SAM
    SAM_STATUS           fs_stat_status        =       SAM_OK;
    SAMXTVFSFileStatus   file_info;

    fs_stat_status = SAM_Stat(SAM_CLIENT_ID, (char*)p_file_name, &file_info);
    if ( fs_stat_status == SAM_OK)
    {
        XI64Set(p_file_size, &(file_info.st_size));
	ms_status = E_FSSERVER_STATUS_SUCCESS;
    }
#else
    XTVFSSTATUS       fs_stat_status = XTVFS_SUCCEED;
    XTVFSFileStatus   file_info;

    fs_stat_status = XTVFS_stat((char*)p_file_name, &file_info);
    if (fs_stat_status == XTVFS_SUCCEED)
    {
        XI64Set(p_file_size, &(file_info.st_size));
        ms_status = E_FSSERVER_STATUS_SUCCESS;
    }
#endif

    if (ms_status == E_FSSERVER_STATUS_SUCCESS)
    {
	XDEBUG_TRACE3_2("size = (%ld, %lu)", XI64Hi(p_file_size), XI64Low(p_file_size));
    }
    else
    {
	XDEBUG_ERR1_1("calling stat on file %s,  failed\n", p_file_name);
    }

    return ms_status;

}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleClose(
    _in_ const FSSERVER_REQUEST_CLOSE_PARAMS *p_close_params,
    _out_ FSSERVER_RESPONSE_CLOSE *p_response_close)
/*!<
  \Description: handles a FS server close request
  \Parameters:
  \- p_close_params : pointer to close request parameters
  \- p_response_close : pointer to close response
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleClose");
    FSSERVER_STATUS vfs_close_status = E_FSSERVER_STATUS_INVALID;

    /* close xtvfs file handle */
    p_response_close->close_stat =
	CloseFile(p_close_params->p_fs_handle->file_handle);

    vfs_close_status =
	CloseVfsSession(p_close_params->p_fs_handle->vfs_session_handle);

    if ((vfs_close_status != E_FSSERVER_STATUS_SUCCESS) &&
	(p_response_close->close_stat == E_FSSERVER_STATUS_SUCCESS))
    {
	p_response_close->close_stat = vfs_close_status;
    }

    MS_ASSERT(p_response_close->close_stat == E_FSSERVER_STATUS_SUCCESS);

    return;
}

/**
 * @brief Close a Virtual File system session
 * @pre The physical file on disk should be closed.
 *
 * @param vfs_session_handle the session handle to close
 *
 * @return E_FSSERVER_STATUS_SUCCESS if closed correctly,
 *         otherwise, an error code.
 *
 * @temporal synchronous, long
 * @sa OpenVfsSession, CloseFile
 */
PRVFUNC FSSERVER_STATUS CloseVfsSession(
    _in_ MS_VFS_SESSION_HANDLE vfs_session_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseVfsSession");

    FSSERVER_STATUS    fsserver_close_status = E_FSSERVER_STATUS_INVALID;
    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;

    XDEBUG_TRACE3_0("IN");

    ms_vfs_status = MS_PORT_VFS_CloseSession(vfs_session_handle);

    ConvertVfsStatusToFsServerStatus(ms_vfs_status,
				     &fsserver_close_status);

    MS_ASSERT(fsserver_close_status == E_FSSERVER_STATUS_SUCCESS);

    return fsserver_close_status;
}

/**
 * @brief Close a physical file on the disk
 * @pre the file should be opened
 *
 * @param p_fsserver_file_hanele handle to XTVFS file
 *
 * @return E_FSSERVER_STATUS_SUCCESS if closed correctly,
 *         otherwise, an error code.
 *
 * @temporal synchronous, long
 * @sa OpenFile
 */
PRVFUNC FSSERVER_STATUS CloseFile(
    _in_ FSSERVER_FILE_HANDLE file_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("CloseFile");
    XDEBUG_TRACE3_0("in");
    XSTATUS     fs_close_status;

#ifdef XTVSER_FEATURE_SAM
    fs_close_status = SAM_Close(SAM_CLIENT_ID,file_handle);
#else
    fs_close_status = XTVFS_Close(file_handle);
#endif

    return ConvertFsStatusToFsServerStatus(fs_close_status, "CloseFile");

}

/**
 * @brief handle report end byte to VFS
 *
 * @param p_report_end_params pointer to client params
 * @param p_response_report_end pointer to response
 *
 * @temporal synchronous, immediate
 */
PRVFUNC void HandleReportEndRecord(
    _in_ const FSSERVER_REQUEST_REPORT_END_PARAMS *p_report_end_params,
    _out_ FSSERVER_RESPONSE_REPORT_END *p_response_report_end)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReportEndRecord");

    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;

    ms_vfs_status = MS_PORT_VFS_ReportEndByte(
	    p_report_end_params->p_fs_handle->vfs_session_handle,
	    p_report_end_params->last_recorded_byte,
	    p_report_end_params->last_recorded_time);

    ConvertVfsStatusToFsServerStatus(ms_vfs_status,
				     &(p_response_report_end->report_end_stat));

    MS_ASSERT(p_response_report_end->report_end_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    return;
}

PRVFUNC void HandleReportVfsSegmentedDownloadState(
    _in_  const FSSERVER_REQUEST_REPORT_VFS_SEGMENTED_DOWNLOAD_END_PARAMS *p_report_segmented_download_state_params,
    _out_ FSSERVER_RESPONSE_REPORT_END                                    *p_response_report_segmented_download_end)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReportVfsSegmentedDownloadState");

    MS_PORT_VFS_STATUS ms_vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;

    ms_vfs_status = MS_PORT_VFS_ReportSegmentedDownloadState(
	p_report_segmented_download_state_params->p_fs_handle->vfs_session_handle,
	p_report_segmented_download_state_params->is_start);

    ConvertVfsStatusToFsServerStatus(ms_vfs_status,
				     &(p_response_report_segmented_download_end->report_end_stat));

    MS_ASSERT(p_response_report_segmented_download_end->report_end_stat ==
	      E_FSSERVER_STATUS_SUCCESS);

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handles a FS server set size request
 * @param[in]  p_file_name - file name
 * @param[out] p_status  - operation status
 * @param[out] p_size - the file size
 *
 * @temporal synchronous ,long
 */
PRVFUNC void HandleGetSize(_in_ const char       *p_file_name_in_locator ,
			   _out_ XI64            *p_size,
			   _out_ FSSERVER_STATUS *p_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetSize");
    char               file_name[MS_MAX_FILE_NAME];
    MS_PORT_VFS_STATUS ms_vfs_status;
    FSSERVER_STATUS    fs_status = E_FSSERVER_STATUS_ERROR;

    ms_vfs_status = MS_PORT_VFS_GetPhysicalStreamFileName((XCHAR*) p_file_name_in_locator,
							  (XCHAR*)file_name);
    XERR_GO( E_MS_PORT_VFS_STATUS_SUCCESS == ms_vfs_status );

    fs_status = GetFileSize(file_name,
			    p_size);
XDEBUG_EXIT_POINT:
    *p_status = fs_status;
    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief handles a FS server get safe offset
 * @param[in]  p_file_name - file name
 * @param[out] p_status  - operation status
 * @param[out] p_size - the file size
 *
 * @temporal synchronous ,long
 */
PRVFUNC void HandleGetSafeOffset(_in_ const char       *p_file_name_in_locator,
				 _out_ XI64            *p_size,
				 _out_ FSSERVER_STATUS *p_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleGetSafeOffset");

    XI64             xtvfs_safe_offset;
    FSSERVER_STATUS  ms_status = E_FSSERVER_STATUS_ERROR ;
    XTVFSSTATUS      fs_stat_status = XTVFS_SUCCEED;
    char             file_name[MS_MAX_FILE_NAME];
    MS_PORT_VFS_STATUS ms_vfs_status;

    ms_vfs_status = MS_PORT_VFS_GetPhysicalStreamFileName((XCHAR*) p_file_name_in_locator,
							  (XCHAR*) file_name);

    XERR_GO( E_MS_PORT_VFS_STATUS_SUCCESS == ms_vfs_status );

#ifndef XTVSER_DISABLE_XTVFS
    fs_stat_status = XTVFS_GetSafeOffset((char*)file_name, &xtvfs_safe_offset);
#else
    XDEBUG_ERR1_0("XTVFS not supported");
    fs_stat_status = XTVFS_ERROR;
#endif
    ms_status =  ConvertFsStatusToFsServerStatus(fs_stat_status,"GetSafeOffset");

    if (XTVFS_E_NOENT == fs_stat_status)
    {
        XI64SetLong(&xtvfs_safe_offset,0,0);
    }
    XDEBUG_TRACE1_2("safe offset=(%ld, %lu)",
		    XI64Hi(&xtvfs_safe_offset),
		    XI64Low(&xtvfs_safe_offset));

    XI64Set(p_size, &xtvfs_safe_offset);
XDEBUG_EXIT_POINT:
    *p_status = ms_status ;
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PerformWrite(_in_ FSSERVER_FILE_HANDLE handle,
			  _in_ char *p_buffer,
			  _in_ int nbytes,
			  _out_ int *p_written_nbytes,
			  _out_ FSSERVER_STATUS *p_write_stat)
/*!<
  \Description: performs XTVFS_WriteEx and checks returned values
  \Parameters:
  \- handle : the file identifier
  \- p_buffer : write data source buffer
  \- nbytes : number of bytes to write from p_buffer to file
  \- p_written_nbytes : the actual number of bytes written if succeeded
  or (-1) if failed
  \- p_write_stat : type of status returned
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PerformWrite");

    XTVFSSTATUS fs_write_status;

    XDEBUG_TRACE3_0("IN");
#ifdef XTVSER_FEATURE_SAM
    fs_write_status = SAM_Write(SAM_CLIENT_ID,handle,p_buffer,nbytes,p_written_nbytes);
#else
    fs_write_status = XTVFS_WriteEx(handle, p_buffer, nbytes, p_written_nbytes);
#endif

    *p_write_stat = ConvertFsStatusToFsServerStatus(fs_write_status, "PerformWrite");

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PerformRead(
    _in_ FSSERVER_FILE_HANDLE handle,
    _in_ int nbytes,
    _out_ char *p_buffer,
    _out_ int *p_read_nbytes,
    _out_ FSSERVER_STATUS *p_read_stat)
/*!<
  \Description: performs XTVFS_ReadEx and  returned values
  \Parameters:
  \- handle : the file identifier
  \- nbytes : number of bytes to read from file into p_buffer
  \- p_buffer : read data destination buffer
  \- p_read_nbytes : the actual number of bytes read if succeeded
  or (-1) if failed
  \- p_read_stat : type of status returned
  \Temporal Properties: Synchronous, Long
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PerformRead");

    XTVFSSTATUS xtvfs_read_status = XTVFS_SUCCEED;

    XDEBUG_TRACE3_3("XTVFS_ReadEx issued with:handle = %d, p_buffer = %p,"
		    " nbytes = %d",
		    handle, p_buffer, nbytes);

#ifdef XTVSER_FEATURE_SAM
  xtvfs_read_status = SAM_Read(SAM_CLIENT_ID,handle,p_buffer,nbytes,p_read_nbytes);
#else
    xtvfs_read_status = XTVFS_ReadEx(handle,p_buffer, nbytes,p_read_nbytes);
#endif


    XDEBUG_TRACE3_2("XTVFS_ReadEx returned with: read nbytes = %d, xtvfs_status = %d",
		    *p_read_nbytes, xtvfs_read_status);


    *p_read_stat = ConvertFsStatusToFsServerStatus(xtvfs_read_status, "PerformRead");


    return;
}

/**
 * @brief convert vfs status to fs server status
 *
 * @param ms_vfs_status given vfs status to convert
 * @param fsserver_status returned fs server status
 *
 * @temporal synchronous, immediate
 */
PRVFUNC void ConvertVfsStatusToFsServerStatus(
    _in_  MS_PORT_VFS_STATUS ms_vfs_status,
    _out_ FSSERVER_STATUS    *fsserver_status)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertVfsStatusToFsServerStatus");

    switch(ms_vfs_status)
    {
	case E_MS_PORT_VFS_STATUS_SUCCESS:
	    *fsserver_status = E_FSSERVER_STATUS_SUCCESS;
	    break;

	case E_MS_PORT_VFS_STATUS_EOF:
	    *fsserver_status = E_FSSERVER_STATUS_EOF;
	    break;

	case E_MS_PORT_VFS_STATUS_BOF:
	    *fsserver_status = E_FSSERVER_STATUS_BOF;
	    break;

	case E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT:
	    *fsserver_status = E_FSSERVER_STATUS_INVALID_ARGUMENT;
	    break;

	case E_MS_PORT_VFS_STATUS_ALREADY_OPEN:
	    *fsserver_status = E_FSSERVER_STATUS_FILE_ALREADY_OPENED;
	    break;

	case E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR:
	    *fsserver_status = E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;
	    break;

	case E_MS_PORT_VFS_STATUS_ERROR:
	    *fsserver_status = E_FSSERVER_STATUS_ERROR;
	    break;

	case E_MS_PORT_VFS_STATUS_INVALID:
	case E_MS_PORT_VFS_STATUS_LAST:
	    *fsserver_status = E_FSSERVER_STATUS_ERROR;
	    MS_ASSERT_ZERO("Invalid MS Port VFS error");
	    break;
    } /* switch vfs status */

    return;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *FSServerStatusToStrings(_in_ FSSERVER_STATUS fsserver_status)
/*!<
  \Description: returns a string representation of a FSSERVER_STATUS
  \Parameters:
  \- fsserver_status : a FSSERVER_STATUS
  \Returns: a string matching the fsserver_status
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("Fsserver_Status");
    switch(fsserver_status)
    {
        case E_FSSERVER_STATUS_INVALID:
            return "E_FSSERVER_STATUS_INVALID";
        case E_FSSERVER_STATUS_SUCCESS:
            return "E_FSSERVER_STATUS_SUCCESS";
        case E_FSSERVER_STATUS_EOF:
            return "E_FSSERVER_STATUS_EOF";
        case E_FSSERVER_STATUS_BOF:
            return "E_FSSERVER_STATUS_BOF";
        case E_FSSERVER_STATUS_ERROR:
            return "E_FSSERVER_STATUS_ERROR";
        case E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR:
            return "E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR";
        case E_FSSERVER_STATUS_FILE_IO_ERROR:
            return "E_FSSERVER_STATUS_FILE_IO_ERROR";
        case E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR:
            return "E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR";
        case E_FSSERVER_STATUS_INVALID_ALIGNMENT:
            return "E_FSSERVER_STATUS_INVALID_ALIGNMENT";
        case E_FSSERVER_STATUS_NEGATIVE_FILE_PTR:
            return "E_FSSERVER_STATUS_NEGATIVE_FILE_PTR";
        case E_FSSERVER_STATUS_INVALID_ARGUMENT:
            return "E_FSSERVER_STATUS_INVALID_ARGUMENT";
        case E_FSSERVER_STATUS_PERMISSION_DENIED:
            return "E_FSSERVER_STATUS_PERMISSION_DENIED";
	case E_FSSERVER_STATUS_NO_SPACE:
	    return "E_FSSERVER_STATUS_NO_SPACE";
	case E_FSSERVER_STATUS_FILE_ALREADY_OPENED:
	    return "E_FSSERVER_STATUS_FILE_ALREADY_OPENED";
	case E_FSSERVER_STATUS_SERVER_ACCESS_DENIED:
	    return "E_FSSERVER_STATUS_SERVER_ACCESS_DENIED";
	case E_FSSERVER_STATUS_SERVER_BUSY:
	    return "E_FSSERVER_STATUS_SERVER_BUSY";
	case E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE:
	    return "E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE";
	case E_FSSERVER_STATUS_IP_LOST_CONNECTION:
	    return "E_FSSERVER_STATUS_IP_LOST_CONNECTION";
	case E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT:
	    return "E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT";
	case E_FSSERVER_STATUS_IP_CONNECTION_FAILED:
	    return "E_FSSERVER_STATUS_IP_CONNECTION_FAILED";
        case E_FSSERVER_STATUS_LAST:
            return "E_FSSERVER_STATUS_LAST";
    }


    MS_ASSERT_ZERO("Invalid FSSERVER_STATUS to print");
    return "Illegal FSSERVER_STATUS";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*---------------------------------------------------------------------------*/
PRVFUNC const char *FSServerRequestTypeToString(
    _in_ FSSERVER_REQUEST_TYPE fsserver_request_type)
/*!<
  \Description: returns a string representation of a FSSERVER_REQUEST_TYPE
  \Parameters:
  \- fsserver_request_type : a FSSERVER_REQUEST_TYPE
  \Returns: a string matching the fsserver_request_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("FSServerRequestTypeToString");
    switch(fsserver_request_type)
    {
        case E_FSSERVER_REQUEST_TYPE_INVALID:
            return "E_FSSERVER_REQUEST_TYPE_INVALID";
        case E_FSSERVER_REQUEST_TYPE_EXTENDED_READ:
            return "E_FSSERVER_REQUEST_TYPE_EXTENDED_READ";
        case E_FSSERVER_REQUEST_TYPE_EXTENDED_WRITE:
            return "E_FSSERVER_REQUEST_TYPE_EXTENDED_WRITE";
        case E_FSSERVER_REQUEST_TYPE_OPEN:
            return "E_FSSERVER_REQUEST_TYPE_OPEN";
        case E_FSSERVER_REQUEST_TYPE_CLOSE:
            return "E_FSSERVER_REQUEST_TYPE_CLOSE";
	case E_FSSERVER_REQUEST_TYPE_GET_FILE_SIZE:
	    return "E_FSSERVER_REQUEST_TYPE_GET_FILE_SIZE";
        case E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER:
            return "E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER";
	case E_FSSERVER_REQUEST_TYPE_REPORT_END_RECORD:
	    return "E_FSSERVER_REQUEST_TYPE_REPORT_END_RECORD";
        case E_FSSERVER_REQUEST_TYPE_REPORT_SEGMENTED_DOWNLOAD_STATE:
            return "E_FSSERVER_REQUEST_TYPE_REPORT_SEGMENTED_DOWNLOAD_STATE";
	case E_FSSERVER_REQUEST_TYPE_TRUNCATE_BY_DISK_ALIGNMENT:
	    return "E_FSSERVER_REQUEST_TYPE_TRUNCATE_BY_DISK_ALIGNMENT";
	case E_FSSERVER_REQUEST_TYPE_GET_SAFE_OFFSET:
	    return "E_FSSERVER_REQUEST_TYPE_GET_SAFE_OFFSET";

        case E_FSSERVER_REQUEST_TYPE_LAST:
            return "E_FSSERVER_REQUEST_TYPE_LAST";
    }

    MS_ASSERT_ZERO("Invalid FSSERVER_REQUEST_TYPE to print");
    return XNULL;
}

#ifdef XTVSER_FEATURE_SAM
PRVFUNC SAM_SEEK_MODE ConvertMsSeekModeToFsSeekMode(
    _in_  MS_SEEK_MODE ms_seek_mode)
/*!<
  \Description: returns the SAM seek mode type for the given ms seek mode type
  \Parameters:
  \- ms_seek_mode : MS_SEEK_MODE type
  \Returns: XFS_SEEK_MODE matching to the given MS_SEEK_MODE
  \*---------------------------------------------------------------------------*/
{
    SAM_SEEK_MODE sam_seek_mode= MS_SEEK_MODE_CUR;

    switch(ms_seek_mode)
    {
        case MS_SEEK_MODE_SET:
            sam_seek_mode = SAM_SEEK_MODE_SET;
	    break;
        case MS_SEEK_MODE_CUR:
            sam_seek_mode = SAM_SEEK_MODE_CUR;
	    break;
        case MS_SEEK_MODE_END:
            sam_seek_mode = SAM_SEEK_MODE_END;
	    break;
    }

    return sam_seek_mode;
}

PRVFUNC FSSERVER_STATUS ConvertFsStatusToFsServerStatus(_in_  XSTATUS fs_status, char *error_prefix)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertFsStatusToFsServerStatus");

    FSSERVER_STATUS fs_server_stat;

    switch(fs_status){
	case SAM_OK:
	    fs_server_stat = E_FSSERVER_STATUS_SUCCESS;
	    break;
	case SAM_ERROR:
	    fs_server_stat = E_FSSERVER_STATUS_ERROR;
	    break;
	case SAM_INVALID_HANDLE:
	    fs_server_stat = E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;
	    break;
	case SAM_NOENT:
	    fs_server_stat = E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR;
	    break;
	case SAM_INVALID_ACCESS:
	    fs_server_stat = E_FSSERVER_STATUS_PERMISSION_DENIED;
	    break;
	case SAM_INVALID:
	    fs_server_stat = E_FSSERVER_STATUS_NEGATIVE_FILE_PTR;
	    break;
	case SAM_NO_SPACE:
	    fs_server_stat = E_FSSERVER_STATUS_NO_SPACE;
	    break;
	case SAM_INVALID_PARAMETERS:
	    fs_server_stat = E_FSSERVER_STATUS_INVALID_ARGUMENT;
	    break;
	case SAM_EOF:
	    fs_server_stat = E_FSSERVER_STATUS_EOF;
	    break;
	case SAM_IP_CONNECT_REQ_FAILED:
	    fs_server_stat = E_FSSERVER_STATUS_IP_CONNECTION_FAILED;
	    break;
	case SAM_IP_REQUEST_TIMEOUT:
	    fs_server_stat = E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT;
	    break;
	case SAM_IP_NETWORK_DOWN:
	    fs_server_stat = E_FSSERVER_STATUS_IP_LOST_CONNECTION;
	    break;
	case SAM_SERVER_NOT_AVAILAVBLE:
	    fs_server_stat = E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE;
	    break;
	case SAM_MAX_SESSION_REACHED:
	    fs_server_stat = E_FSSERVER_STATUS_SERVER_BUSY;
	    break;
	case SAM_ACCESS_FORBIDDEN:
	    fs_server_stat = E_FSSERVER_STATUS_SERVER_ACCESS_DENIED;
	    break;
	default:
	    fs_server_stat = E_FSSERVER_STATUS_ERROR;
	    break;
    }

    if (fs_server_stat != E_FSSERVER_STATUS_SUCCESS)
    {
	XDEBUG_ERR1_2("%s: %s", error_prefix, FSServerStatusToStrings(fs_server_stat));
    }

    return fs_server_stat;
}

#else /* not XTVSER_FEATURE_SAM */

PRVFUNC XFS_SEEK_MODE ConvertMsSeekModeToFsSeekMode(
    _in_  MS_SEEK_MODE ms_seek_mode)
	/*!<
  \Description: returns the xtvfs seek mode type for the given ms seek mode type
  \Parameters:
  \- ms_seek_mode : MS_SEEK_MODE type
  \Returns: XFS_SEEK_MODE matching to the given MS_SEEK_MODE
  \*---------------------------------------------------------------------------*/
{
	XFS_SEEK_MODE xfs_seek_mode= MS_SEEK_MODE_CUR;

	switch(ms_seek_mode)
    {
        case MS_SEEK_MODE_SET:
            xfs_seek_mode = XFS_SEEK_MODE_SET;
			break;
        case MS_SEEK_MODE_CUR:
            xfs_seek_mode = XFS_SEEK_MODE_CUR;
			break;
        case MS_SEEK_MODE_END:
            xfs_seek_mode = XFS_SEEK_MODE_END;
			break;
	}

	return xfs_seek_mode;
}

/**
 * @brief Convert XTVFS returned status to FS_SERVER status
 *
 * @param xtvfs_status given XTVFS status
 *
 * @return FS_SERVER status
 *
 */
PRVFUNC FSSERVER_STATUS ConvertFsStatusToFsServerStatus(_in_  XSTATUS fs_status, char *error_prefix)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertFsStatusToFsServerStatus");

    FSSERVER_STATUS fs_server_stat;

    switch(fs_status)
    {
        case XTVFS_SUCCEED:
            fs_server_stat = E_FSSERVER_STATUS_SUCCESS;
	    break;
        case XTVFS_ERROR:
            fs_server_stat = E_FSSERVER_STATUS_ERROR;
	    break;
        case XTVFS_E_HANDLE:
            fs_server_stat = E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR;
	    break;
        case XTVFS_E_NOENT:
            fs_server_stat = E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR;
	    break;
        case XTVFS_E_ACCESS:
            fs_server_stat = E_FSSERVER_STATUS_PERMISSION_DENIED;
	    break;
	case XTVFS_E_INVAL:
            fs_server_stat = E_FSSERVER_STATUS_NEGATIVE_FILE_PTR;
	    break;
        case XTVFS_E_NOSPC:
            fs_server_stat = E_FSSERVER_STATUS_NO_SPACE;
	    break;
        case XTVFS_E_ARGUMENT:
            fs_server_stat = E_FSSERVER_STATUS_INVALID_ARGUMENT;
	    break;
        case XTVFS_E_EOF:
            fs_server_stat = E_FSSERVER_STATUS_EOF;
	    break;
        case XTVFS_E_BOF:
            fs_server_stat = E_FSSERVER_STATUS_BOF;
	    break;
	default:
            fs_server_stat = E_FSSERVER_STATUS_ERROR;
	    break;
    } /* switch */

    if ((E_FSSERVER_STATUS_SUCCESS != fs_server_stat) &&
	 (E_FSSERVER_STATUS_EOF != fs_server_stat) &&
	 (E_FSSERVER_STATUS_BOF != fs_server_stat))
    {
	XDEBUG_ERR1_2("%s: %s", error_prefix, FSServerStatusToStrings(fs_server_stat));
    }

    return fs_server_stat;
}
#endif /* XTVSER_FEATURE_SAM */
