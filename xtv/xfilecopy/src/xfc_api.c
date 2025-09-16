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

/* project include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"
#include "fsm.h"
#include "xfc_fsm.h"
#include "xfc_api.h"
#include "xfc_common.h"
#include "xporting.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* file name for debug prints */

#define CHECK_IF_ALL_PARAMETERS_SET(index) ( (XSessionsBuffer[index].is_src_set == XTRUE && XSessionsBuffer[index].is_dest_set == XTRUE) ? XTRUE : XFALSE)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XFC)

/* array of current xfc sessions */
XFC_SESSION XSessionsBuffer[XFC_MAX_NUM_SESSIONS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XfcAllocateNewXFCHandle(_out_  XFC_HANDLE *new_handle);
PRVFUNC XFC_STATUS XfcGetFreeXFCSessionIndex (_out_ XFC_SESSION_INDEX *index);
PRVFUNC XFC_STATUS XfcGetXFCSessionIndex (_in_  XFC_HANDLE handle, _out_ XFC_SESSION_INDEX *index);

PRVFUNC XFC_STATUS XfcCreateFolder(XFC_SESSION_INDEX index);

/*****************************************************************************\
  \Functions
\*****************************************************************************/

PUBFUNC void XfcInitAPI(void){
	
	static XBOOL is_api_initialized = XFALSE; /* Whether API module was initialized */
	int i;
	
	if (is_api_initialized == XFALSE) {
		is_api_initialized = XTRUE;
	} else {
		return;
	}
	
	// initialize buffer of sessions
	o_memset(&(XSessionsBuffer[0]),0,sizeof(XFC_SESSION)*XFC_MAX_NUM_SESSIONS);
	
	for(i=0; i<XFC_MAX_NUM_SESSIONS; i++)
	{
		XfcResetSessionData(&(XSessionsBuffer[i]));
		// allign the buffer for this session
		XSessionsBuffer[i].bufPointer =	(char*)(((XULONG)(XSessionsBuffer[i].data_buffer + XFC_MAXIMAL_ALIGNMENT)) & XFC_ALIGNMENT_MASK);
		// initialize FSM's
		XfcInitFSM(&(XSessionsBuffer[i].fsm_data), i);
	}
	
}

/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_CreateFolderCopySession(_out_ XFC_HANDLE *fc_handle, _in_ XFC_COPY_STATUS_NOTIFY_FUNC func, void *priv_data){
	XDEBUG_DEFINE_FUNC(XFC_CreateFolderCopySession)
		
	XFC_SESSION_INDEX buffer_index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	if (XfcGetFreeXFCSessionIndex(&buffer_index) != XFC_STATUS_OK){
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR, "ERROR: xfilecopy sessions buffer overflow!");
		return XFC_STATUS_ERROR;
	}

	XfcAllocateNewXFCHandle(&(XSessionsBuffer[buffer_index].handle));
	XSessionsBuffer[buffer_index].callback_function = func;
	XSessionsBuffer[buffer_index].callback_private_data = priv_data;

	XFC_FSMInput(&(XSessionsBuffer[buffer_index]), E_XFC_CREATE_FOLDER_COPY_SESSION);

	(*fc_handle) = XSessionsBuffer[buffer_index].handle;

	return XFC_STATUS_OK;
	
}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SetSrcFolder(_in_ XFC_HANDLE fc_handle, _in_ XFC_FOLDER_LOCATOR *src){
	XDEBUG_DEFINE_FUNC(XFC_SetSrcFolder)

	XFC_STATUS stat = XFC_STATUS_OK;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "Illegal session handle=%d", fc_handle);
		return stat;
	}

	if (src->folder_type == XTVFS_FOLDER) 
	{
		o_memcpy(XSessionsBuffer[index].src_folder.folder_name.xtvfs_folder, src->folder_name.xtvfs_folder, XFC_MAX_FOLDER_NAME);
	}else if (src->folder_type == RFS_FOLDER) 
	{
		o_memcpy(XSessionsBuffer[index].src_folder.folder_name.rfs_folder, src->folder_name.rfs_folder, XFC_MAX_FOLDER_NAME);
	}else
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal folder type: %d", src->folder_type);
		return XFC_STATUS_PARAM_ERROR;
	}

	XSessionsBuffer[index].is_src_set = XTRUE;

	return XFC_STATUS_OK;

}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SetDestFolder(_in_ XFC_HANDLE fc_handle, _in_ XFC_FOLDER_LOCATOR *dest){
	XDEBUG_DEFINE_FUNC(XFC_SetDestFolder)

	XFC_STATUS stat;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "Illegal session handle=%d", fc_handle);
		return stat;
	}

	if (dest->folder_type == XTVFS_FOLDER) 
	{
		o_memcpy(XSessionsBuffer[index].dest_folder.folder_name.xtvfs_folder, dest->folder_name.xtvfs_folder, XFC_MAX_FOLDER_NAME);
	}else if (dest->folder_type == RFS_FOLDER) 
	{
		o_memcpy(XSessionsBuffer[index].dest_folder.folder_name.rfs_folder, dest->folder_name.rfs_folder, XFC_MAX_FOLDER_NAME);
	}else
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal folder type: %d", dest->folder_type);
		return XFC_STATUS_PARAM_ERROR;
	}

	XSessionsBuffer[index].is_dest_set = XTRUE;

	return XFC_STATUS_OK;

}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_StartFolderCopy(_in_ XFC_HANDLE fc_handle){
	XDEBUG_DEFINE_FUNC(XFC_StartFolderCopy)

	XFC_STATUS stat;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "Illegal session handle=%d", fc_handle);
		return stat;
	}

	if (!CHECK_IF_ALL_PARAMETERS_SET(index)) 
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "Not all parameters set for fc_handle=%d", fc_handle);
		return XFC_STATUS_PARAM_ERROR;
	}

	stat = XfcCreateFolder(index);
	if (stat==XFC_STATUS_OK) 
	{
		XFC_FSMInput(&(XSessionsBuffer[index]), E_XFC_START_COPY_REQUEST);
	}
	else //XFC_STATUS_FOLDER_ERROR or XFC_STATUS_FOLDER_EXISTS
	{
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR, "CreateFolder(%s) on destination failed with reason=%d", stat);
		return stat;
	}

	return XFC_STATUS_OK;

}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_GetCopyDataInfo(_in_ XFC_HANDLE fc_handle, _out_ XFC_DATA *fc_data){
	XDEBUG_DEFINE_FUNC(XFC_GetCopyDataInfo)

	XFC_STATUS stat = XFC_STATUS_OK;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal session handle=%d", fc_handle);
		return stat;
	}

	o_memcpy(fc_data, &(XSessionsBuffer[index].xfc_data), sizeof(XFC_DATA));

	return XFC_STATUS_OK;
}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_StopFolderCopy(_in_ XFC_HANDLE fc_handle){
	XDEBUG_DEFINE_FUNC(XFC_StopFolderCopy)

	XFC_STATUS stat = XFC_STATUS_OK;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");

	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal session handle=%d", fc_handle);
		return stat;
	}

	XFC_FSMInput(&(XSessionsBuffer[index]), E_XFC_STOP_COPY_SESSION);

	return XFC_STATUS_OK;

}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_ReleaseFolderCopySession(_in_ XFC_HANDLE fc_handle){
	XDEBUG_DEFINE_FUNC(XFC_ReleaseFolderCopySession)
	
	XFC_STATUS stat = XFC_STATUS_OK;
	XFC_SESSION_INDEX index;

	XDEBUG_LOW_REPORT_0( XDEBUG_LEVEL_LOW_REPORT,"Start.");
	
	stat = XfcGetXFCSessionIndex (fc_handle, &index);
	if (stat != XFC_STATUS_OK) {
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal session handle=%d", fc_handle);
		return stat;
	}
	
	XFC_FSMInput(&(XSessionsBuffer[index]), E_XFC_RELEASE_FOLDER_COPY_SESSION);

	return XFC_STATUS_OK;

}
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/


/*---------------------------------------------------------------------------*/
PRVFUNC void XfcAllocateNewXFCHandle(_out_  XFC_HANDLE *new_handle)
/*!<
\Description: Allocate a new XFC_HANDLE handle.
\Parameters:
\- new_xconn : The new XFC_HANDLE handle.
\Returns: XFC_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
  static XFC_HANDLE  xfc_handle_number = 1; /* The XFC_HANDLE Counter */
  
  *new_handle = xfc_handle_number;
  
  xfc_handle_number++;             /* increment the XFC_HANDLE counter */
  if (xfc_handle_number >= MAX_XFCHANDLE_NUMBUR)
    xfc_handle_number = 1;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XFC_STATUS XfcGetFreeXFCSessionIndex (_out_ XFC_SESSION_INDEX *index)
/*!<
\Description: Find the first free cell in the XSessionsBuffer buffer
\Parameters:
\- i : The index of the first free in the XSessionsBuffer buffer (out paramater).
\Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	int i;

	*index = XFC_SESSION_INDEX_ILLEGAL;
	for (i = 0; i<XFC_MAX_NUM_SESSIONS; i++)
	{
		if(XSessionsBuffer[i].handle == XFC_ILLEGAL_HANDLE)
		{
			*index = i;
			return XFC_STATUS_OK;
		}
	}
	
	return XFC_STATUS_BUFFER_OVERFLOW;
	
}

PRVFUNC XFC_STATUS XfcGetXFCSessionIndex (_in_  XFC_HANDLE handle,
                                         _out_ XFC_SESSION_INDEX *index)
/*!<
\Description: Get the XFC session from the XSessionsBuffer by handle
\Parameters:
\- handle : The XFC_HANDLE (in paramater).
\- index  : The index of the XFC session in the XSessionsBuffer buffer (out paramater).
\Returns:  XFC_STATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XfcGetXFCSessionIndex)

	int i;
    
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. handle %d",handle);
	
	if (handle==XFC_ILLEGAL_HANDLE){
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"handle is INVALID");
		return XFC_STATUS_PARAM_ERROR;
	}
	
	*index = XFC_SESSION_INDEX_ILLEGAL;
	for (i=0; i<XFC_MAX_NUM_SESSIONS; i++)
	{
		if (XSessionsBuffer[i].handle == handle)
		{
			*index = i;
			XDEBUG_LOW_REPORT_2(XDEBUG_LEVEL_LOW_REPORT,"xfc_handle=%d, index=%d", handle, *index);
			return XFC_STATUS_OK;
		}
	}
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"xfc_handle=%d not found", handle);
	return XFC_STATUS_PARAM_ERROR;
	
}


PKGFUNC XFC_SESSION *XfcGetXFCSession (_in_  XFC_HANDLE handle)
/*!<
\Description: Get the XFC session from the XSessionsBuffer by handle
\Parameters:
\- handle : The XFC_HANDLE (in paramater).
\Returns:  XFC_SESSION* if ok, NULL if session not found
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XfcGetXFCSession)

	int i;
    
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. handle %d",handle);
	
	if (handle==XFC_ILLEGAL_HANDLE){
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"handle is INVALID");
		return NULL;
	}
	
	for (i=0; i<XFC_MAX_NUM_SESSIONS; i++)
	{
		if (XSessionsBuffer[i].handle == handle)
		{
			XDEBUG_LOW_REPORT_2(XDEBUG_LEVEL_LOW_REPORT,"xfc_handle=%d, index=%d", handle, i);
			return &(XSessionsBuffer[i]);
		}
	}
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"xfc_handle=%d not found", handle);
	
	return NULL;
	
}


PKGFUNC void XfcResetSessionData (XFC_SESSION *xfc_session)
{
	xfc_session->callback_function = NULL;
	xfc_session->callback_private_data = NULL;
	o_memset(&(xfc_session->src_folder), 0, sizeof(XFC_FOLDER_LOCATOR));
	xfc_session->is_src_set = XFALSE;
	xfc_session->is_src_folder_open = XFALSE;
	o_memset(&(xfc_session->dest_folder), 0, sizeof(XFC_FOLDER_LOCATOR));
	xfc_session->is_dest_set = XFALSE;
	xfc_session->is_dest_folder_open = XFALSE;
	xfc_session->handle = XFC_ILLEGAL_HANDLE;
	o_memset(&(xfc_session->xfc_data), 0, sizeof(XFC_DATA));
	xfc_session->xfc_data.session_status = XFC_SESSION_IDLE;
	o_memset(xfc_session->filelist, 0, sizeof(xfc_session->filelist));
	xfc_session->file_count = 0;
	xfc_session->active_file_index = XFC_ILLEGAL_FILE;
	o_memset(xfc_session->data_buffer, 0, XFC_BUFFER_SIZE + XFC_MAXIMAL_ALIGNMENT);
}

PRVFUNC XFC_STATUS XfcCreateFolder(XFC_SESSION_INDEX index)
{
	XFC_STATUS stat;

	if (XSessionsBuffer[index].dest_folder.folder_type == XTVFS_FOLDER) 
	{
		stat = XFC_XTVFSCreateFolder(XSessionsBuffer[index].dest_folder.folder_name.xtvfs_folder);
	}
	else{
		stat = XFC_RFSCreateFolder(XSessionsBuffer[index].src_folder.folder_name.rfs_folder);
	} 
	return stat;
}
