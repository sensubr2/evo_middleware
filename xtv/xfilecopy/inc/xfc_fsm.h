/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#ifndef _XFILECOPY_FSM_H_
#define _XFILECOPY_FSM_H_

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Possible XFC FSM inputs */
typedef enum XFC_INPUT_ {
    E_XFC_INPUT_NONE = 0,
	E_XFC_CREATE_FOLDER_COPY_SESSION, // request to allocate resources: handle and data in the session buffer
	E_XFC_START_COPY_REQUEST, // will be sent only if all the parameters set, will open folders in src and dest
	E_XFC_START_COPY_FILES, // request to loop over uncopied files
	E_XFC_START_COPY_FILE, // request to start copy single file
	E_XFC_COPY_BUFFER, // copy next buffer from the current file
	E_XFC_COPY_BUFFER_SUCCESS, // copied buffer successfully
	E_XFC_COPY_BUFFER_FAILED, // error occured in copying of buffer
	E_XFC_FILE_COPY_SUCCESS, // single file copy success
	E_XFC_FILE_COPY_FAILED, // single file copy failed
    E_XFC_FOLDER_COPY_SUCCESS, // no more uncopied files left, folders successfully closed
	E_XFC_FOLDER_COPY_FAILED, // open/close folder failed
	E_XFC_STOP_COPY_SESSION, // request to close opened files and folders
	E_XFC_RELEASE_FOLDER_COPY_SESSION, // request to release resources
	E_XFC_INPUT_LAST

} XFC_INPUT;

/* Possible XFC FSM states (internal) */
typedef enum XFC_INT_ST_
{
	/* Idle state */
	E_XFC_INT_ST_NONE = 0,
	E_XFC_INT_ST_WAIT_SET_PARAMETERS,	
	E_XFC_INT_ST_WAIT_START_COPY_FOLDER,	
	E_XFC_INT_ST_COPY_FOLDER,	
	E_XFC_INT_ST_COPY_FILE,	
	E_XFC_INT_ST_COPY_BUFFER,
	E_XFC_INT_ST_WAIT_RELEASE,	
	E_XFC_INT_ST_LAST
} XFC_INT_ST;

typedef struct XFC_FSM_DATA_ {
	FSM_INIT	fsm_init; /* FSM initialization structure */
	XBOOL is_fsm_initialized; /* Whether this FSM instance was initialized */
	XHANDLE XfcFsm; /* handle for this fsm instance */
	//void* XfcFsmSem; /* semaphore for protecting XINIT FSM access */
	//void* XfcDataSem; /* semaphore for protecting XINIT data access this semaphore must NOT lock the FSM semaphore!!!*/
	XUCHAR name [8];
} XFC_FSM_DATA;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/


#endif  /* _XFILECOPY_FSM_H_ */
