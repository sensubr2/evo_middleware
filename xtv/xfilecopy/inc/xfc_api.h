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

#ifndef _XFILECOPY_API_H_
#define _XFILECOPY_API_H_

#include "xtvtypes.h"
#include "xtvser_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XFC_MAX_FOLDER_NAME 32  //TBD
#define XFC_MAX_NUM_SESSIONS 2
#define XFC_ILLEGAL_HANDLE 0
#define XFC_SESSION_INDEX_ILLEGAL -1
#define MAX_XFCHANDLE_NUMBUR  (0x7FFFFFFF)//The max size of the XFC_HANDLE number(31 bit)

typedef XUSHORT XFC_HANDLE;

typedef int XFC_SESSION_INDEX;

typedef enum _XFC_STATUS{
    XFC_STATUS_OK = 0, /*successful completion */
    XFC_STATUS_ASYNC, /* asynchronous call, callback will be sent on completion */
	XFC_STATUS_PARAM_ERROR, /* illegal given parameter */
    XFC_STATUS_FOLDER_ERROR, /* error occurred for creating/deleting folder */
    XFC_STATUS_FOLDER_EXISTS, /* requested folder already exists */
    XFC_STATUS_XSB_ERROR, /* error occurred during copy to/from XSB */
    XFC_STATUS_XFS_ERROR, /* error occurred during copy to/from XTVFS */
    XFC_STATUS_ERROR,  /* general error */
    XFC_STATUS_INTERRUPTED, /* an interrupt was sent to XFC in the middle of the copy process (stop playback) */
	XFC_STATUS_BUFFER_OVERFLOW /* try to allocate number of sessions > XFC_MAX_NUM_SESSIONS */
}XFC_STATUS;


typedef enum _XFC_SESSION_STATE{
    XFC_SESSION_IDLE = 0, /* the actual copy process didn't start (didn't call XFC_StartFolderCopy or XFC_StartFolderCopy failed) */
	XFC_SESSION_ACTIVE, /* the copy is processing */
	XFC_SESSION_INTERRUPTED, /* the copy was interrupted by calling XFC_StopFolderCopy before it was completed */
	XFC_SESSION_FAILED, /* the copy process failed from some reason */
	XFC_SESSION_COMPLETED /* the copy process was completed successfully */		
}XFC_SESSION_STATE;

typedef struct _XFC_DATA{
    XI64 copied_data_size;
    XI64 total_data_size;
	XFC_SESSION_STATE session_status;
}XFC_DATA;

typedef enum _FOLDER_TYPE{
    XTVFS_FOLDER = 0,
	RFS_FOLDER
}FOLDER_TYPE;

typedef struct XFC_FOLDER_LOCATOR_ {
    FOLDER_TYPE folder_type;
    
	union XFC_FOLDER_NAME {
		XUCHAR xtvfs_folder[XFC_MAX_FOLDER_NAME]; /* XTVFS_FOLDER  */
		XUCHAR rfs_folder[XFC_MAX_FOLDER_NAME]; /* RFS_FOLDER */
    } folder_name;
	
}XFC_FOLDER_LOCATOR;

typedef XSTATUS (* XFC_COPY_STATUS_NOTIFY_FUNC) (XFC_HANDLE fc_handle, XFC_DATA *fc_data, void *priv_data);

// range of messages

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XFC_STATUS XFC_Init(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_Term(void);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_ReceiveMessage(_in_ XMSG *msg);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SendMessage(_in_ XMSG *msg);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_CreateFolderCopySession(_out_ XFC_HANDLE *fc_handle, _in_ XFC_COPY_STATUS_NOTIFY_FUNC func, _in_ void *priv_data);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SetSrcFolder(_in_ XFC_HANDLE fc_handle, _in_ XFC_FOLDER_LOCATOR *src);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_SetDestFolder(_in_ XFC_HANDLE fc_handle, _in_ XFC_FOLDER_LOCATOR *dest);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_StartFolderCopy(_in_ XFC_HANDLE fc_handle);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_GetCopyDataInfo(_in_ XFC_HANDLE fc_handle, _out_ XFC_DATA *fc_data) ;
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_StopFolderCopy(_in_ XFC_HANDLE fc_handle);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

PUBFUNC XFC_STATUS XFC_ReleaseFolderCopySession(_in_ XFC_HANDLE fc_handle);
/*!<
  \Description: 
  \Parameters: 
  \Returns:  
\*===========================================================================*/

#endif  /* _XFILECOPY_API_H_ */
