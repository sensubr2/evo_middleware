/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: SAM SESSION

  ===========================================================================

  \*****************************************************************************/

#ifndef _SAM_SESSION_H_
#define _SAM_SESSION_H_

/*************************************"****************************************\
\Include files
\*****************************************************************************/
#include "xtvtypes_new_xi64.h"
#include "xtvfsapi.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define MAX_OPEN_SESSIONS 128
#define SAM_FOLDER_NAME_LEN 9

typedef struct _SAM_OPEN_SESSION{
	XLONG client_id;
	XLONG file_handle;
	XLONG* file_object;
	XI64 filesize;
	XI64 curr_offset;
	XULONG flags;
	XI64 add_offset; /*add_offset is used when file is opened in append mode. add_offset = filesize*/
	XSHORT filetype;
	XI64 Newoffset;
	XI64 fileCurPos;
	XCHAR folderName[SAM_FOLDER_NAME_LEN];
	XSHORT unused[3];
}SAM_OPEN_SESSION;
/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/
SAM_OPEN_SESSION * SamGetSessionHandle (XLONG session_handle);
XLONG SamInitSessions(void);
XLONG SamGetSession(SAM_OPEN_SESSION ** session, XLONG * handle, XLONG client_id);
XLONG SamReleaseSession(XLONG handle);
XLONG SamSetSessionFileSize(XLONG session_handle, XI64 samfilesize);
XLONG SamSetSessionFileHandle(XLONG session_handle, XLONG filehandle,XSHORT filetype);
XLONG SamGetSessionFileHandle(XLONG session_handle,XLONG clientId,XLONG *filehandle,XSHORT *filetype );
XLONG SamSetSessionFolderName (XLONG session_handle, XCHAR *folder_name);
XLONG SamGetSessionFolderName (XLONG session_handle, XCHAR *folder_name);
XLONG* SamGetSessionFileObject(XLONG session_handle );
XLONG SamSetSessionFileObject(XLONG session_handle, XLONG *file_object);
XLONG SamGetSessionFileOffset(XLONG session_handle,XI64 *fileoffset);
XLONG SamSetSessionFileOffset(XLONG session_handle, XI64 Newoffset );
XLONG SamGetSessionFilePosition(XLONG session_handle,XI64 *fileCurPos);
XLONG SamSetSessionFilePosition(XLONG session_handle, XI64 fileCurPos);
XLONG SamUpdateSessionFilePosition(XLONG session_handle,XI64 fileCurPos);









#endif

