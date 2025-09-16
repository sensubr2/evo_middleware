/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Contains API to FileCopy component.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xfc_version.h"
#include "xdebug_ng.h"
//#include "xtvfsapi.h"
#include "fsm.h"
#include "xfc_fsm.h"
#include "xfc_api.h"
#include "xfc_common.h"
#include "xporting.h"
#include "xfc_xtvfs_wl.h"
#include "xfc_rfs_wl.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XFC)

#define XFC_FSM_NAME(findex, fname) {o_strcpy(fname,"XFC_");  fname[3] += findex;}

/* This srtuct is use only for debug purposes */
typedef struct {
  short  string_id;
  char  *pszText;
} STRING_LIST_ITEM;

#define STRING_LIST_ENTRY(x)  { x, #x }  
#define STRING_LIST_LAST_ENTRY  { 0, "" }  

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

//PRVFUNC XFC_STATUS XfcFsmLock (void* XfcFsmSem);
//PRVFUNC XFC_STATUS XfcFsmUnlock (void* XfcFsmSem);
PRVFUNC void XfcCreateSessionEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcWaitStartCopyFolderEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcFreeSessionEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcCopyFolderEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcWaitReleaseEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcCopyFileEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcReleaseAndFreeSessionEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcCopyBufferEntryAction(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC void XfcSortFilesList(FILE_DATA *file_list, int file_count);
PKGFUNC const char* XfcFsmInputToString (XFC_INPUT input);
PKGFUNC const char* XfcFsmStateToString(XFC_INT_ST state);
PRVFUNC void XfcFsmCallback(void *data, FSM_ENTRY  *entry);
PRVFUNC XFC_STATUS XfcCloseFolders(_in_out_ XFC_SESSION *xfc_session);
PRVFUNC XFC_STATUS XfcCloseFiles(_in_out_ XFC_SESSION *xfc_session);


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static FSM_ENTRY XfcEntries[] =
{
	E(  E_XFC_INT_ST_NONE,						/* state */
		E_XFC_CREATE_FOLDER_COPY_SESSION,							/* input */
		E_XFC_INT_ST_WAIT_SET_PARAMETERS,			/* new state */
		(FSM_ACTION)XfcCreateSessionEntryAction ),/* action */
		
	E(  E_XFC_INT_ST_WAIT_SET_PARAMETERS,	/* state */
		E_XFC_START_COPY_REQUEST,					/* input */
		E_XFC_INT_ST_WAIT_START_COPY_FOLDER,				/* new state */
		(FSM_ACTION)XfcWaitStartCopyFolderEntryAction ),	/* action */
			
	E(  FSM_ALL_STATES,	/* state */
		E_XFC_RELEASE_FOLDER_COPY_SESSION,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION) XfcReleaseAndFreeSessionEntryAction),	/* action */

	E(  E_XFC_INT_ST_WAIT_SET_PARAMETERS,	/* state */
		E_XFC_RELEASE_FOLDER_COPY_SESSION,					/* input */
		E_XFC_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XfcFreeSessionEntryAction ),	/* action */

	E(  E_XFC_INT_ST_WAIT_START_COPY_FOLDER,	/* state */
		E_XFC_START_COPY_FILES,					/* input */
		E_XFC_INT_ST_COPY_FOLDER,				/* new state */
		(FSM_ACTION)XfcCopyFolderEntryAction),	/* action */

	E(  E_XFC_INT_ST_WAIT_START_COPY_FOLDER,	/* state */
		E_XFC_FOLDER_COPY_FAILED,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction),	/* action */

	E(  E_XFC_INT_ST_WAIT_START_COPY_FOLDER,	/* state */
		E_XFC_RELEASE_FOLDER_COPY_SESSION,					/* input */
		E_XFC_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XfcReleaseAndFreeSessionEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_FOLDER,	/* state */
		E_XFC_START_COPY_FILE,					/* input */
		E_XFC_INT_ST_COPY_FILE,				/* new state */
		(FSM_ACTION)XfcCopyFileEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_FOLDER,	/* state */
		E_XFC_FOLDER_COPY_SUCCESS,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_FOLDER,	/* state */
		E_XFC_FOLDER_COPY_FAILED,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_FILE,	/* state */
		E_XFC_FILE_COPY_SUCCESS,					/* input */
		E_XFC_INT_ST_COPY_FOLDER,				/* new state */
		(FSM_ACTION)XfcCopyFolderEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_FILE,	/* state */
		E_XFC_FILE_COPY_FAILED,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction ),	/* action */


	E(  E_XFC_INT_ST_COPY_FILE,	/* state */
		E_XFC_COPY_BUFFER,					/* input */
		E_XFC_INT_ST_COPY_BUFFER,				/* new state */
		(FSM_ACTION)XfcCopyBufferEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_BUFFER,	/* state */
		E_XFC_COPY_BUFFER_SUCCESS,					/* input */
		E_XFC_INT_ST_COPY_FILE,				/* new state */
		(FSM_ACTION)XfcCopyFileEntryAction ),	/* action */

	E(  E_XFC_INT_ST_COPY_BUFFER,	/* state */
		E_XFC_COPY_BUFFER_FAILED,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction ),	/* action */


	E(  E_XFC_INT_ST_WAIT_RELEASE,	/* state */
		E_XFC_RELEASE_FOLDER_COPY_SESSION,					/* input */
		E_XFC_INT_ST_NONE,				/* new state */
		(FSM_ACTION)XfcFreeSessionEntryAction ),	/* action */

	E(  FSM_ALL_STATES,	/* state */
		E_XFC_STOP_COPY_SESSION,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)XfcWaitReleaseEntryAction ),	/* action */

	E(  E_XFC_INT_ST_WAIT_SET_PARAMETERS,	/* state */
		E_XFC_STOP_COPY_SESSION,					/* input */
		E_XFC_INT_ST_WAIT_SET_PARAMETERS,				/* new state */
		(FSM_ACTION)NULL ),	/* action */

	E(  E_XFC_INT_ST_WAIT_RELEASE,	/* state */
		E_XFC_STOP_COPY_SESSION,					/* input */
		E_XFC_INT_ST_WAIT_RELEASE,				/* new state */
		(FSM_ACTION)NULL ),	/* action */
		
	E(  E_XFC_INT_ST_NONE,	/* state */
		E_XFC_STOP_COPY_SESSION,					/* input */
		E_XFC_INT_ST_NONE,				/* new state */
		(FSM_ACTION)NULL ),	/* action */

};

/*****************************************************************************\
  \Functions
\*****************************************************************************/

PUBFUNC void XfcInitFSM(XFC_FSM_DATA *thisFSM, int index)
{
	XDEBUG_DEFINE_FUNC(XfcInitFSM)
	//int stat=0;

	/* create the finite state machine */
  	memset( &(thisFSM->fsm_init), 0, sizeof(FSM_INIT) );

  	thisFSM->fsm_init.num_entries  = XELEMENTS(XfcEntries);
  	thisFSM->fsm_init.entries      = XfcEntries;
  	thisFSM->fsm_init.data		  = (void *)(XfcGetXFCSession(index));
	thisFSM->fsm_init.callback = XfcFsmCallback;

	/* name for TRACE. max 8 chars! see init.name declaration */
	XFC_FSM_NAME(index, ((char *)thisFSM->fsm_init.name));
	
	thisFSM->XfcFsm = FSM_Init(&(thisFSM->fsm_init));
	
	if (thisFSM->XfcFsm == 0) {
		XERR_OK_GO(XFC_STATUS_ERROR);
	}
    
	//stat = X_NDS_OS_CreateSemaphore ( &(thisFSM->XfcFsmSem), 1 );
	//XERR_OK_GO (stat);
    //stat = X_NDS_OS_CreateSemaphore ( &(thisFSM->XfcDataSem), 1 );
	//XERR_OK_GO (stat);
	
	
	XDEBUG_EXIT_POINT;

}

/*!<
\Description: Called every iteration of the state machine
\Parameters: 
\- data : 
\- entry : The state machine entry
\Returns: None
\*---------------------------------------------------------------------------*/
PRVFUNC void XfcFsmCallback(void *data, FSM_ENTRY  *entry)
{
	XDEBUG_DEFINE_FUNC(FSM)
	
	XFC_SESSION *xfc_session = (XFC_SESSION *)data;
	if (!xfc_session)
		return;
	
	switch((XFC_INPUT)(entry->input)) {
	case E_XFC_START_COPY_REQUEST:
		xfc_session->xfc_data.session_status = XFC_SESSION_ACTIVE;
		break;
	case E_XFC_COPY_BUFFER_FAILED:
	case E_XFC_FILE_COPY_FAILED:
	case E_XFC_FOLDER_COPY_FAILED:
		xfc_session->xfc_data.session_status = XFC_SESSION_FAILED;
		XfcCloseFolders(xfc_session);
		XfcCloseFiles(xfc_session);
		break;
	case E_XFC_FOLDER_COPY_SUCCESS:
		xfc_session->xfc_data.session_status = XFC_SESSION_COMPLETED;
		break;
	case E_XFC_STOP_COPY_SESSION:
		// if it is failed, idle or completed, the status wouldn't change
		if (xfc_session->xfc_data.session_status == XFC_SESSION_ACTIVE) {
			xfc_session->xfc_data.session_status = XFC_SESSION_INTERRUPTED;
		}
		XfcCloseFolders(xfc_session);
		XfcCloseFiles(xfc_session);
		break;
	case E_XFC_RELEASE_FOLDER_COPY_SESSION:
		if (xfc_session->xfc_data.session_status == XFC_SESSION_ACTIVE) {
			xfc_session->xfc_data.session_status = XFC_SESSION_INTERRUPTED;
		}
		break;
	default:
		break;
	}

  XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"----------------- [%s] ------------------", xfc_session->fsm_data.name);
  XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"%s", XfcFsmStateToString((XFC_INT_ST)(entry->state)));
  XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"%s", XfcFsmInputToString((XFC_INPUT)(entry->input)));
  XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"%s", XfcFsmStateToString((XFC_INT_ST)(entry->new_state)));
  
}

PUBFUNC XSTATUS XFC_FSMInput(_in_ XFC_SESSION *fc_session, _in_ XFC_INPUT input)
{
  XDEBUG_DEFINE_FUNC(XFC_FSMInput)
  
  XMSG    msg;
  XFC_STATUS status = XFC_STATUS_OK;

  XDEBUG_LOW_REPORT_2(XDEBUG_LEVEL_LOW_REPORT, "[%s] Input is: %s", fc_session->fsm_data.name, XfcFsmInputToString(input));
  
  if (input == E_XFC_INPUT_NONE)   // If this is NULL input then ignore it
	  return XFC_STATUS_OK;
 
  msg.msg_class   = XFC_MSG_CLASS_FSM;
  msg.type        = E_XFC_MSG_FSM_INTERNAL;
  msg.info.l[0]   = fc_session->handle;
  msg.info.l[1]   = input;
  
 // if (this_trec->num_messages++ > 20)
 // {
 //   OCP_LOG_SERIOUS_WARNING_2("[%s] Message Overflow Detected. Number of TREC waiting messages is %d",
 //     this_trec->pipeName_,
 //     this_trec->num_messages);
 // }
  
  status = XFC_SendMessage (&msg); /* Post to xfc task */
  XDEBUG_ASSERT(status == XFC_STATUS_OK);
  
  XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"[%s] Message was sent successfully", fc_session->fsm_data.name);
  
  return (status);

}

PRVFUNC void XfcCreateSessionEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcCreateSessionEntryAction)
		XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Stub.");
	// none
}

PRVFUNC void XfcWaitStartCopyFolderEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcWaitStartCopyFolderEntryAction)

	XFC_STATUS stat;
		
	// open src folder for reading and get list of files
	if (xfc_session->src_folder.folder_type == XTVFS_FOLDER) 
	{
		stat = XFC_XTVFSGetFilesList(xfc_session->src_folder.folder_name.xtvfs_folder, xfc_session->filelist, &(xfc_session->xfc_data.total_data_size), &(xfc_session->file_count));
		XERR_OK_GO(stat);
	}
	else{
		stat = XFC_RFSOpenFolder(xfc_session->src_folder.folder_name.rfs_folder, XFC_READ, xfc_session->rfs_dirp);
		XERR_OK_GO(stat);
		
		stat = XFC_RFSGetFilesList(xfc_session->rfs_dirp, xfc_session->filelist, &(xfc_session->xfc_data.total_data_size),&(xfc_session->file_count));
		XERR_OK_GO(stat);
	}
	
	// sort the file list
	// go through all the files in the list and put first metadata and then stream files
	XfcSortFilesList(xfc_session->filelist, xfc_session->file_count);

	// open destination folder for writing
	if (xfc_session->dest_folder.folder_type == RFS_FOLDER) 
	{
		stat = XFC_RFSOpenFolder(xfc_session->dest_folder.folder_name.rfs_folder, XFC_WRITE, xfc_session->rfs_dirp);
	}
	XERR_OK_GO(stat);
	
	// send E_XFC_FOLDER_COPY_FAILED or E_XFC_START_COPY_FILES
	XFC_FSMInput(xfc_session, E_XFC_START_COPY_FILES);
	return;

	XDEBUG_EXIT_POINT;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Failed to open folders. Reason=%d", stat);
	XFC_FSMInput(xfc_session, E_XFC_FOLDER_COPY_FAILED);
	return;
}

PRVFUNC void XfcCopyFolderEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcCopyFolderEntryAction)
	
	int i;
	
	// go through files, if there is any uncopied, call XFC_FSMInput(E_XFC_START_COPY_FILE)
	for(i=0; i < xfc_session->file_count; i++)
	{
		if(xfc_session->filelist[i].is_copy_completed == XFALSE)
		{
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"Found uncopied file=%s", xfc_session->filelist[i].file_name);
			xfc_session->active_file_index = i;
			XFC_FSMInput(xfc_session, E_XFC_START_COPY_FILE);
			return;
		}
	}
	
	// if no more uncopied files found, send E_XFC_FOLDER_COPY_SUCCESS
	xfc_session->active_file_index = XFC_ILLEGAL_FILE;
	XFC_FSMInput(xfc_session, E_XFC_FOLDER_COPY_SUCCESS);

}


PRVFUNC void XfcCopyFileEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcCopyFileEntryAction)

	XFC_STATUS stat = XFC_STATUS_OK;
	FILE_OPEN_MODE xtvfs_mode;
	FILE_OPEN_MODE rfs_mode;

	if(xfc_session->active_file_index!=XFC_ILLEGAL_FILE)
	{
		//open src and dest files
		if(xfc_session->filelist[xfc_session->active_file_index].is_file_open == XFALSE)
		{
			if (xfc_session->src_folder.folder_type == XTVFS_FOLDER) 
			{
				xtvfs_mode = XFC_READ;
				rfs_mode = XFC_CREATE;
			}
			else
			{
				xtvfs_mode = XFC_CREATE;
				rfs_mode = XFC_READ;
			}
			stat = XFC_XTVFSOpenFile(xfc_session->filelist[xfc_session->active_file_index].file_name, xtvfs_mode, &(xfc_session->filelist[xfc_session->active_file_index].xtvfs_file_handle));
			XERR_OK_GO(stat);

			stat = XFC_RFSOpenFile(xfc_session->filelist[xfc_session->active_file_index].file_name, rfs_mode, &(xfc_session->filelist[xfc_session->active_file_index].rfs_file_handle));
			XERR_OK_GO(stat);

		}
		
		if(xfc_session->filelist[xfc_session->active_file_index].is_copy_completed)
		{
			// close src and dest files
			stat = XfcCloseFiles(xfc_session);
			XERR_OK_GO(stat);

			// send E_XFC_FILE_COPY_SUCCESS
			XFC_FSMInput(xfc_session, E_XFC_FILE_COPY_SUCCESS);
			return;
		}
		
		XFC_FSMInput(xfc_session, E_XFC_COPY_BUFFER);
		return;
	}
	else // illegal active file
	{
		// error
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"No active files found.");
		XFC_FSMInput(xfc_session, E_XFC_FILE_COPY_FAILED);
		return;
	}
	
	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"open/close of file failed %s", xfc_session->filelist[xfc_session->active_file_index].file_name);
	XFC_FSMInput(xfc_session, E_XFC_FILE_COPY_FAILED);

}

PRVFUNC void XfcCopyBufferEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcCopyBufferEntryAction)
	int bytes_read, bytes_written;
	XI64 copied_bytes;
	XFC_STATUS stat = XFC_STATUS_OK;

	// read next buffer
	if(xfc_session->src_folder.folder_type==XTVFS_FOLDER){
		
		stat = XFC_XTVFSReadBuffer(xfc_session->filelist[xfc_session->active_file_index].xtvfs_file_handle,
			xfc_session->bufPointer, XFC_BUFFER_SIZE, &bytes_read);
	}
	else
	{
		stat = XFC_RFSReadBuffer(xfc_session->filelist[xfc_session->active_file_index].rfs_file_handle,
			xfc_session->bufPointer, XFC_BUFFER_SIZE, &bytes_read);
	}
	XERR_OK_GO(stat);

	// if eof, set xfc_session->filelist[i].is_copy_completed=XTRUE
	if (bytes_read==0) 
	{
		xfc_session->filelist[xfc_session->active_file_index].is_copy_completed=XTRUE;
	}
	else{
		// write next buffer
		if(xfc_session->dest_folder.folder_type==XTVFS_FOLDER){
			stat = XFC_XTVFSWriteBuffer(xfc_session->filelist[xfc_session->active_file_index].xtvfs_file_handle, 
				xfc_session->bufPointer, bytes_read, &bytes_written);
		}
		else
		{
			stat = XFC_RFSWriteBuffer(xfc_session->filelist[xfc_session->active_file_index].rfs_file_handle, 
				xfc_session->bufPointer, bytes_read, &bytes_written);
		}
		XERR_OK_GO(stat);
	}
	
	// update copied_data_size and send E_XFC_COPY_BUFFER_SUCCESS
	XI64SetLong(&copied_bytes, 0, &(bytes_written));
	XI64Add(&(xfc_session->xfc_data.copied_data_size), &(xfc_session->xfc_data.copied_data_size), &(copied_bytes));
	
	XFC_FSMInput(xfc_session, E_XFC_COPY_BUFFER_SUCCESS);
	return;
	
	XDEBUG_EXIT_POINT;

	// send E_XFC_COPY_BUFFER_FAILED
	XFC_FSMInput(xfc_session, E_XFC_COPY_BUFFER_FAILED);
	return;

}

PRVFUNC void XfcWaitReleaseEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcWaitReleaseEntryAction)
	// close opened folders
	XfcCloseFolders(xfc_session);
	// close opened files
	XfcCloseFiles(xfc_session);

	// send notification to the client
	if (xfc_session->callback_function != NULL) 
	{
		xfc_session->callback_function(xfc_session->handle, &(xfc_session->xfc_data), xfc_session->callback_private_data);
	}

}

PRVFUNC void XfcFreeSessionEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcFreeSessionEntryAction)
	// reset SessionBuffer
	XfcResetSessionData(xfc_session);
	
}

PRVFUNC void XfcReleaseAndFreeSessionEntryAction(_in_out_ XFC_SESSION *xfc_session)
{
	XDEBUG_DEFINE_FUNC(XfcReleaseAndFreeSessionEntryAction)
	// close opened folders
	XfcCloseFolders(xfc_session);
	// close opened files
	XfcCloseFiles(xfc_session);
	
	// send notification to the client
	if (xfc_session->callback_function != NULL) 
	{
		xfc_session->callback_function(xfc_session->handle, &(xfc_session->xfc_data), xfc_session->callback_private_data);
	}
	// reset SessionBuffer
	XfcResetSessionData(xfc_session);
}

PRVFUNC XFC_STATUS XfcCloseFolders(_in_out_ XFC_SESSION *xfc_session)
{
	// close opened folders (XTVFS folders don't have to be closed
	if ((xfc_session->src_folder.folder_type==RFS_FOLDER && xfc_session->is_src_folder_open) || 
		(xfc_session->dest_folder.folder_type==RFS_FOLDER && xfc_session->is_dest_folder_open)) 
	{
		
		return XFC_RFSCloseFolder(xfc_session->rfs_dirp);
		
	}
	
}

PRVFUNC XFC_STATUS XfcCloseFiles(_in_out_ XFC_SESSION *xfc_session)
{
	XFC_STATUS stat = XFC_STATUS_OK;
	if (xfc_session->active_file_index!=XFC_ILLEGAL_FILE && xfc_session->filelist[xfc_session->active_file_index].is_file_open==XTRUE) 
	{
		stat = XFC_XTVFSCloseFile(xfc_session->filelist[xfc_session->active_file_index].xtvfs_file_handle);
		stat |= XFC_RFSCloseFile(xfc_session->filelist[xfc_session->active_file_index].rfs_file_handle);
		xfc_session->filelist[xfc_session->active_file_index].is_file_open = XFALSE;
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC const char* XfcFsmInputToString (XFC_INPUT input)
/*!<
\Description: Translate the FSM input value to its name 
\Parameters: 
\- input : The FSM input (numeric value).
\Returns: The const name (String)
\*---------------------------------------------------------------------------*/
{
	static STRING_LIST_ITEM inputNames[] =   {
		STRING_LIST_ENTRY (E_XFC_INPUT_NONE), 
			STRING_LIST_ENTRY  (E_XFC_CREATE_FOLDER_COPY_SESSION),
			STRING_LIST_ENTRY  (E_XFC_START_COPY_REQUEST),
			STRING_LIST_ENTRY  (E_XFC_START_COPY_FILES),
			STRING_LIST_ENTRY  (E_XFC_START_COPY_FILE),
			STRING_LIST_ENTRY  (E_XFC_FILE_COPY_SUCCESS),
			STRING_LIST_ENTRY  (E_XFC_FILE_COPY_FAILED),
			STRING_LIST_ENTRY  (E_XFC_FOLDER_COPY_SUCCESS),
			STRING_LIST_ENTRY  (E_XFC_FOLDER_COPY_FAILED),
			STRING_LIST_ENTRY  (E_XFC_STOP_COPY_SESSION),
			STRING_LIST_ENTRY  (E_XFC_RELEASE_FOLDER_COPY_SESSION),
			STRING_LIST_LAST_ENTRY};
		
		XDEBUG_ASSERT(input >= 0 && input <= E_XFC_RELEASE_FOLDER_COPY_SESSION && inputNames[input].string_id == input);
		
		return inputNames[input].pszText;

} /* XfcFsmInputToString */

PKGFUNC const char* XfcFsmStateToString(XFC_INT_ST state)
{
	static STRING_LIST_ITEM stateNames[] =   {
		STRING_LIST_ENTRY  (E_XFC_INT_ST_NONE),
			STRING_LIST_ENTRY  (E_XFC_INT_ST_WAIT_SET_PARAMETERS),
			STRING_LIST_ENTRY  (E_XFC_INT_ST_WAIT_START_COPY_FOLDER),
			STRING_LIST_ENTRY  (E_XFC_INT_ST_COPY_FOLDER),
			STRING_LIST_ENTRY  (E_XFC_INT_ST_COPY_FILE),
			STRING_LIST_ENTRY  (E_XFC_INT_ST_WAIT_RELEASE),
			STRING_LIST_LAST_ENTRY};
		
		XDEBUG_ASSERT(state >= 0 && state <= E_XFC_INT_ST_WAIT_RELEASE &&  stateNames[state].string_id == state);
		
		return stateNames[state].pszText;

}

PRVFUNC void XfcSortFilesList(FILE_DATA *file_list, int file_count)
{
	FILE_DATA tempList[XFC_MAX_FILE_NUM];
	int i, count=0;
	int len;

	for(i=0; i<file_count; i++)
	{
		len = o_strlen(file_list[i].file_name);
		if(len<=4 || (len>4 && (o_strncmp((char *)((file_list[i].file_name)[len-4]), ".STR", 4)!=0)))
		{
			// put the meta_data file
			o_memcpy((char *)(&(tempList[count])), (char *)(&(file_list[i])), sizeof(FILE_DATA));
			count++;
		}
	}
	for(i=0; i<file_count; i++)
	{
		len = o_strlen(file_list[i].file_name);
		if(len>4 && (o_strncmp((char *)((file_list[i].file_name)[len-4]), ".STR", 4)==0))
		{
			// put the stream file
			o_memcpy((char *)(&(tempList[count])), (char *)(&(file_list[i])), sizeof(FILE_DATA));
			count++;
		}
	}
	o_memcpy(file_list, tempList, sizeof(tempList));

}

PRVFUNC XFC_STATUS XfcFsmLock (void* XfcFsmSem)
{
	XDEBUG_DEFINE_FUNC(XfcFsmLock)
	int		stat = XFC_STATUS_OK;
	
    stat = X_NDS_OS_RequestSemaphore(XfcFsmSem);
	
	return stat;
}

PRVFUNC XFC_STATUS XfcFsmUnlock (void* XfcFsmSem)
{
	XDEBUG_DEFINE_FUNC(XfcFsmUnlock)
	int		stat = XFC_STATUS_OK;
	
    stat = X_NDS_OS_RequestSemaphore(XfcFsmSem);
	
	return stat;
}
