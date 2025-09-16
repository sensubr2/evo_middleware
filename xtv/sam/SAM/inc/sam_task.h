/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: SAM TASK Header

  ===========================================================================

  \*****************************************************************************/

#ifndef _SAM_TASK_H_
#define _SAM_TASK_H_
/*****************************************************************************\
\Include files
\*****************************************************************************/

#include "sam.h"
#include "xtvfsapi.h"
#include "xtvtypes.h"
/*****************************************************************************\
\Definitions
\*****************************************************************************/
typedef enum _SAM_BOOL {
	SAM_TRUE = 0,
	SAM_FALSE
}SAM_BOOL;

typedef enum SAM_TASK_EVENT {
	SAM_TASK_EVENT_UNDEF = 0,
	SAM_TASK_EVENT_INIT,
	SAM_TASK_EVENT_TERM,
	SAM_TASK_EVENT_LAST
}SAM_TASK_EVENT;

typedef enum _SAM_TASK_STATE {
	SAM_TASK_STATE_UNINITIALIZED,
	SAM_TASK_STATE_ACTIVE
} _SAM_TASK_STATE;

typedef enum _SAM_TASK_REQUEST_TYPE {
	SAM_TASK_REQUEST_OPEN = 0, /*use new req types for sync and async*/
	SAM_TASK_REQUEST_WRITE,
	SAM_TASK_REQUEST_WRITE_ASYNC,
	SAM_TASK_REQUEST_READ,
	SAM_TASK_REQUEST_READ_ASYNC,
	SAM_TASK_REQUEST_CLOSE,
	SAM_TASK_REQUEST_RENAME,
	SAM_TASK_REQUEST_MKDIR,
	SAM_TASK_REQUEST_RMDIR,
	SAM_TASK_REQUEST_RMDIR_ASYNC,
	SAM_TASK_REQUEST_ISDIR,
	SAM_TASK_REQUEST_GETSIZE,
	SAM_TASK_REQUEST_SEEK,
	SAM_TASK_REQUEST_PSEEK,
	SAM_TASK_REQUEST_TELL,
	SAM_TASK_REQUEST_TRUNCATE,
	SAM_TASK_REQUEST_DELETE,	
	SAM_TASK_REQUEST_DELETEALL,
	SAM_TASK_REQUEST_STAT,
	SAM_TASK_REQUEST_SETSIZE,
	SAM_TASK_REQUEST_FILEDIVIDE,
	SAM_TASK_REQUEST_FILEFLUSH,
	SAM_TASK_REQUEST_ONLY_RMDIR,
	SAM_TASK_REQUEST_INTERNAL /*UNUSED*/
}SAM_TASK_REQUEST_TYPE;

typedef struct SAM_OPEN_DATA{
	XCHAR * samname;
	XLONG flags;
	XLONG * sam_handle;
	SAM_STATUS * status;
} SAM_OPEN_DATA;


typedef struct SAM_CLOSE_DATA{
	XLONG  sam_handle;
	SAM_STATUS * status;
} SAM_CLOSE_DATA;

typedef struct SAM_WRITE_DATA{
	XLONG sam_handle;
	XCHAR *  writebuffer;
	XLONG length_bytes;
	union 
	{
		XLONG * bytes_written;
		psamwritecb  writecb;
	};
	SAM_STATUS * status;
} SAM_WRITE_DATA;

typedef struct SAM_READ_DATA{
	XLONG sam_handle;
	XCHAR *  readbuffer;
	XLONG length_bytes;
	union 
	{
		XLONG * bytes_read;
		psamreadcb readcb;
	};
	SAM_STATUS * status;
} SAM_READ_DATA;

typedef struct SAM_RENAME_DATA{
	XCHAR * old_samname;
	XCHAR * new_samname;
	SAM_STATUS * status;
} SAM_RENAME_DATA;

typedef struct SAM_MKDIR_DATA{
	XCHAR * dirname;
	SAM_STATUS * status;
} SAM_MKDIR_DATA;

typedef struct SAM_RMDIR_DATA{
	XCHAR * dirname;
	SAM_STATUS * status;
} SAM_RMDIR_DATA;

typedef struct SAM_RMDIR_ASYNC_DATA{
	XCHAR 			dirname[230];
	SAM_STATUS 		*status;
	Sam_RmDirCb		callback;
	SAMRmDirPL*		payload;
} SAM_RMDIR_ASYNC_DATA;

typedef struct SAM_ISDIR_DATA{
	XCHAR * dirname;
	XBOOL * isdir;
	/*SAM_XBOOL*/
	SAM_STATUS * status;
} SAM_ISDIR_DATA;


typedef struct SAM_GETSIZE_DATA{
	XLONG sam_handle;
	XI64 * sam_size;
	SAM_STATUS * status;
} SAM_GETSIZE_DATA;

typedef struct _SAM_SEEK_DATA{
	XLONG sam_handle;
	XI64 * offset;
	XLONG seek_mode;
	XI64 * new_offset;
	SAM_STATUS * status;
} SAM_SEEK_DATA;
typedef struct _SAM_TELL_DATA{
	XLONG sam_handle;
	XI64 * new_offset;
	SAM_STATUS * status;
} SAM_TELL_DATA;
typedef struct _SAM_TRUNCATE_DATA{
	XLONG sam_handle;
	XI64 * new_size;
	SAM_STATUS * status;
} SAM_TRUNCATE_DATA;

typedef struct _SAM_STAT_DATA{
	XCHAR * samname;
	SAM_STATUS * status;
	SAMXTVFSFileStatus * fileStat;

} SAM_STAT_DATA;

typedef struct _SAM_DELETE_DATA{
	XCHAR * samname;
	SAM_STATUS * status;
} SAM_DELETE_DATA;

typedef struct _SAM_DELETE_ALL_DATA{
	SAM_STATUS * status;
} SAM_DELETE_ALL_DATA;

typedef struct _SAM_SET_SIZE{
	XLONG sam_handle;
	XI64 * new_size;
	SAM_STATUS * status;
} SAM_SET_SIZE;

typedef struct _SAM_FILE_DIVIDE{
	XLONG sam_handle;
	XULONG  size;
	XCHAR  *fileName;
	SAM_STATUS * status;
} SAM_FILE_DIVIDE;

typedef struct _SAM_FILE_FLUSH{
	XLONG sam_handle;
	SAM_STATUS * status;
} SAM_FILE_FLUSH;


typedef struct _SAM_TASK_MESSAGE {
	SAM_TASK_REQUEST_TYPE type;
	XLONG client_id;
	union {
		 SAM_OPEN_DATA opendata;
		 SAM_WRITE_DATA writedata;
		 SAM_READ_DATA readdata;
		 SAM_CLOSE_DATA closedata;
		 SAM_RENAME_DATA renamedata;
		 SAM_MKDIR_DATA mkdirdata;
		 SAM_RMDIR_DATA rmdirdata;
		 SAM_RMDIR_ASYNC_DATA rmdirasyncdata; 
		 SAM_ISDIR_DATA isdirdata;
		 SAM_GETSIZE_DATA getsizedata;
		 SAM_SEEK_DATA seekdata;
		 SAM_TELL_DATA telldata;
		 SAM_DELETE_DATA deletedata;
		 SAM_DELETE_ALL_DATA deletealldata;
		 SAM_TRUNCATE_DATA truncdata;
		 SAM_STAT_DATA statdata;
		 SAM_SET_SIZE  setsize;
 		 SAM_FILE_DIVIDE filedivide;
 		 SAM_FILE_FLUSH fileflush;
	};
} SAM_TASK_MESSAGE;

/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/

XSTATUS SamInternalCallTask(SAM_TASK_MESSAGE message);
XLONG SamHandleReq(SAM_TASK_MESSAGE * message);
XLONG getsizeinclusters (XLONG size);
XLONG IsInitialised_Sam(void);
SAM_STATUS SAMTaskTerminate(void);
XLONG SamTaskInit(void); 
SAM_STATUS SamQuotaOnlyInit(void);
SAM_STATUS SamTaskSpecificInit(void);

void IntegertoChar(XULONG value, XUCHAR *result);
XLONG InitialiseSam(void);
XLONG UnInitialiseSam(void);
XSTATUS RegisterSamDevman (void);
XULONG GetSamDevmanHandle (void);
XSTATUS SetDevPowerState(XULONG samdevmanhandle,XBOOL powerstate );
SAM_STATUS SamQuotaOnlyExit(void);
SAM_STATUS SamTaskLimitedInit(void);
XSTATUS SamGetDeviceInfo(char *partpath,SAM_QUOTA_PARTITION quotatype,XDEVMAN_LOGICAL_DEVICE_HANDLE *hDevman);
void GetMaxQuotaSize(void);



#endif

