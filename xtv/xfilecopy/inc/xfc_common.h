/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XFC component common header.

\*****************************************************************************/

#ifndef _XFC_COMMON_H
#define _XFC_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvfsapi.h"
#include "RemoteFS.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XFC_COMPONENT_STR "XFileCopy"


///// XDEBUG data /////

/* XDEBUG group id - for filtering of debug output for this component */
#define _GROUP_ID_	XDEBUG_G_XFC

///// XFC task data /////

/* stack size of xfc task */
#define XFC_TASK_STACK_SIZE (10240) /* 10 KB */
/* queue size of xfc task */
#define XFC_TASK_QUEUE_SIZE (20)

////// Files data /////////
/* maximal length of a filename */
#define XFC_MAX_FILE_NAME 256 //32  //TBD by the meantime made it same as in RFS
/* maximal number of files in folder */
#define XFC_MAX_FILE_NUM 20  //TBD

/* optimal size for interaction with RFS and also for using DMA in XTVFS */
#define XFC_BUFFER_SIZE 63*1024 // will be 256KB in future, now like in RFS
/* if this alignment won't appear too big (in terms of RAM), it will cover all the platform algns */
#define XFC_MAXIMAL_ALIGNMENT 512 // 512B

/* alignment mask */
#define XFC_ALIGNMENT_MASK (~((unsigned)((XFC_MAXIMAL_ALIGNMENT)-1u)))

#define XFC_ILLEGAL_FILE -1

/* internal task notifications */
typedef enum XFC_TASK_MSG_TYPE_
{
	E_XFC_TASK_MSG_UNDEF = 0, /* Dummy value */
	E_XFC_MSG_FSM_INTERNAL,
	E_XFC_TASK_MSG_LAST
} XFC_TASK_MSG_TYPE;

typedef enum XFC_MSG_CLASS_
{
    XFC_MSG_CLASS_FSM = 1,
	XFC_MSG_CLASS_OTHER
} XFC_MSG_CLASS;

typedef enum FILE_OPEN_MODE_
{
	XFC_CREATE = 0,
	XFC_READ,
	XFC_WRITE
}FILE_OPEN_MODE;

///// Internal XFC sessions data /////

typedef int rfsFile;

typedef struct FILE_DATA_{
	XBOOL is_file_open;
	XBOOL is_copy_completed;
	XI64 file_size;
	char file_name[XFC_MAX_FILE_NAME];
	xtvfsFile	xtvfs_file_handle;
	rfsFile rfs_file_handle;
}FILE_DATA;

typedef struct _XFC_SESSION{
	XFC_COPY_STATUS_NOTIFY_FUNC callback_function;
	void *callback_private_data;
	XFC_FOLDER_LOCATOR src_folder;
	XBOOL is_src_set;
	XBOOL is_src_folder_open;
	XFC_FOLDER_LOCATOR dest_folder;
	XBOOL is_dest_set;
	XBOOL is_dest_folder_open;
	XFC_DATA xfc_data;
    XFC_HANDLE handle;
	XFC_FSM_DATA fsm_data;
	FILE_DATA filelist[XFC_MAX_FILE_NUM];
	int file_count;
	int active_file_index;
	char data_buffer[XFC_BUFFER_SIZE + XFC_MAXIMAL_ALIGNMENT];
	char *bufPointer;
	RFS_DIR *rfs_dirp; // pointer to a folder descriptor on rfs

}XFC_SESSION;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC void XfcInitFSM(XFC_FSM_DATA *thisFSM, int index);
PUBFUNC void XfcInitAPI(void);
PUBFUNC XSTATUS XFC_FSMInput(_in_ XFC_SESSION *fc_session, _in_ XFC_INPUT input);
PKGFUNC XFC_SESSION *XfcGetXFCSession (_in_  XFC_HANDLE handle);
PKGFUNC void XfcResetSessionData (XFC_SESSION *xfc_session);

#endif /*_XINIT_COMMON_H*/
