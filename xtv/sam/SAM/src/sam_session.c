/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\*****************************************************************************\
\Include files
\*****************************************************************************/

#include "xdebug_ng.h"
#include "sam.h"

#include "xtvfsapi.h"

#include "sam_config.h"
#include "sam_session.h"

#include <string.h>
#include <fcntl.h>
#include <stdio.h>

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("sam_session.c",SAM)

/*****************************************************************************\
\Constants
\*****************************************************************************/
SAM_OPEN_SESSION Open_Session[MAX_OPEN_SESSIONS];


/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

XLONG SamSetSessionFileSize(XLONG session_handle, XI64 samfilesize)
{
	XDEBUG_DEFINE_FUNC(SamSetSessionFileSize)


	XI64Set(&Open_Session[session_handle].filesize,&samfilesize);
	return 0;
}
/*=========================================================================*/

XLONG SamSetSessionFileHandle(XLONG session_handle, XLONG filehandle,XSHORT filetype)
{
	XDEBUG_DEFINE_FUNC(SamSetSessionFileHandle)

	Open_Session[session_handle].file_handle = filehandle;
	Open_Session[session_handle].filetype = filetype;
	return 0;
}

/*=========================================================================*/

XLONG SamGetSessionFileHandle(XLONG session_handle,XLONG clientId, XLONG *filehandle,XSHORT *filetype )
{
	XDEBUG_DEFINE_FUNC(SamGetSessionFileHandle)

		if(Open_Session[session_handle].client_id != clientId)
		{
			XDEBUG_LOW_REPORT_2(0u,"SAM handle and client Id do not match handle = %d, client id = %d", session_handle, clientId);
			return SAM_ERROR;
		}
	*filehandle = Open_Session[session_handle].file_handle;

	if (filetype)
		*filetype = Open_Session[session_handle].filetype;


	return 0;
}
/*=========================================================================*/
XLONG SamGetSessionFileOffset(XLONG session_handle,XI64 *fileoffset)
{
	XDEBUG_DEFINE_FUNC(SamGetSessionFileHandle)

	if(session_handle < 0 || session_handle >= MAX_OPEN_SESSIONS){
		XDEBUG_LOW_REPORT_1(0u,"Invalid session handle = %d ",session_handle);
		return SAM_ERROR;
	}

	if(fileoffset)
		XI64Set(fileoffset,&Open_Session[session_handle].Newoffset);

	XDEBUG_LOW_REPORT_2(0u,"SamGetSessionFileOffset fileoffset:%s store:%s", XI64ToChar(&Open_Session[session_handle].Newoffset), XI64ToChar(fileoffset));

	return 0;
}

/*=========================================================================*/

XLONG SamSetSessionFileOffset(XLONG session_handle, XI64 Newoffset )
{
	XDEBUG_DEFINE_FUNC(SamSetSessionFileObject)

	if(session_handle < 0 || session_handle >= MAX_OPEN_SESSIONS){
		XDEBUG_LOW_REPORT_1(0u,"Invalid session handle = %d ",session_handle);
		return SAM_ERROR;
	}

	XI64Set(&Open_Session[session_handle].Newoffset,&Newoffset);

	XDEBUG_LOW_REPORT_2(0u,"SamSetSessionFileOffset fileoffset:%s Newoffset:%s", XI64ToChar(&Open_Session[session_handle].Newoffset), XI64ToChar(&Newoffset));

	return 0;
}


/*=========================================================================*/

XLONG SamSetSessionFileObject(XLONG session_handle, XLONG *file_object)
{
	XDEBUG_DEFINE_FUNC(SamSetSessionFileObject)


	Open_Session[session_handle].file_object = file_object;
	return 0;
}

/*=========================================================================*/

XLONG* SamGetSessionFileObject(XLONG session_handle )
{
	XDEBUG_DEFINE_FUNC(SamGetSessionFileObject)

	return Open_Session[session_handle].file_object;
}


/*=========================================================================*/

XLONG SamInitSessions(void)
{
	XDEBUG_DEFINE_FUNC(SamInitSessions)

	XLONG counter;
	XDEBUG_APIENTER_1(0u,"MAX_OPEN_SESSIONS = %d",MAX_OPEN_SESSIONS);
	for (counter = 0; counter<MAX_OPEN_SESSIONS;counter++)
		{
			 Open_Session[counter].client_id = -1;
		}
	return 0;
}
/*=========================================================================*/

SAM_OPEN_SESSION * SamGetSessionHandle(XLONG session_handle)
{
	XDEBUG_DEFINE_FUNC(SamGetSessionHandle)
	/*check bounds of session_handle*/

	return &Open_Session[session_handle];
}
/*=========================================================================*/

XLONG SamGetSession(SAM_OPEN_SESSION ** session, XLONG * handle, XLONG client_id)
{
	XDEBUG_DEFINE_FUNC(SamGetSession)
	XLONG counter;

	for(counter = 0; counter < MAX_OPEN_SESSIONS;counter++)
		{
			if (Open_Session[counter].client_id == -1)
				{
					*session = &Open_Session[counter] ;
					*handle = counter;
					Open_Session[counter].client_id = client_id;
					XDEBUG_LOW_REPORT_2(0u,"Session handle = %d, Session_addr = %0xd",*handle, session);
					return 0;
				}
		}
	XDEBUG_LOW_REPORT_0(0u,"No Sessions free to be allocated");
	return 1;
}
/*=========================================================================*/

XLONG SamReleaseSession(XLONG handle)
{
    XDEBUG_DEFINE_FUNC(SamReleaseSession)

    Open_Session[handle].client_id = -1;
    Open_Session[handle]. file_object= NULL;
    Open_Session[handle].file_handle= -1;
    memset(Open_Session[handle]. folderName,0,SAM_FOLDER_NAME_LEN);
    return 0;
}
/*=========================================================================*/


XLONG SamGetSessionFilePosition(XLONG session_handle,XI64 *fileCurPos)
{
	XDEBUG_DEFINE_FUNC(SamGetSessionFilePosition)

	if(session_handle < 0 || session_handle >= MAX_OPEN_SESSIONS){
		XDEBUG_LOW_REPORT_1(0u,"Invalid session handle = %d ",session_handle);
		return SAM_ERROR;
	}

	if(fileCurPos)
		XI64Set(fileCurPos,&Open_Session[session_handle].fileCurPos);

	XDEBUG_LOW_REPORT_2(0u,"SamGetSessionFilePosition fileoffset:%s store:%s", XI64ToChar(&Open_Session[session_handle].fileCurPos), XI64ToChar(fileCurPos));

	return 0;
}

/*=========================================================================*/

XLONG SamSetSessionFilePosition(XLONG session_handle, XI64 fileCurPos)
{
	XDEBUG_DEFINE_FUNC(SamSetSessionFilePosition)

	if(session_handle < 0 || session_handle >= MAX_OPEN_SESSIONS){
		XDEBUG_LOW_REPORT_1(0u,"Invalid session handle = %d ",session_handle);
		return SAM_ERROR;
	}

	XI64Set(&Open_Session[session_handle].fileCurPos,&fileCurPos);

	XDEBUG_LOW_REPORT_2(0u,"SamSetSessionFilePosition fileoffset:%s Newoffset:%s", XI64ToChar(&Open_Session[session_handle].fileCurPos), XI64ToChar(&fileCurPos));

	return 0;
}

/*=========================================================================*/

XLONG SamUpdateSessionFilePosition(XLONG session_handle,XI64 fileCurPos)
{
	XDEBUG_DEFINE_FUNC(SamUpdateSessionFilePosition)

	if(session_handle < 0 || session_handle >= MAX_OPEN_SESSIONS){
		XDEBUG_LOW_REPORT_1(0u,"Invalid session handle = %d ",session_handle);
		return SAM_ERROR;
	}

	XI64Add(&Open_Session[session_handle].fileCurPos,&Open_Session[session_handle].fileCurPos,&fileCurPos);

	XDEBUG_LOW_REPORT_2(0u,"SamUpdateSessionFilePosition fileoffset:%s store:%s", XI64ToChar(&Open_Session[session_handle].fileCurPos), XI64ToChar(&fileCurPos));

	return 0;
}


XLONG SamSetSessionFolderName (XLONG session_handle, XCHAR *folder_name)
{
    XDEBUG_DEFINE_FUNC(SamSetSessionFolderName)
    XLONG status = SAM_ERROR;

    if(SAM_OK != (strcpy_s(Open_Session[session_handle].folderName, SAM_TEMP_STRING_LENGTH_16B,
                (const char *)folder_name)))
    {
        XDEBUG_LOW_REPORT_0(0u,"string copy failed \n");
    }
    else
    {
        status = SAM_OK;
    }
    return status;
}

XLONG SamGetSessionFolderName (XLONG session_handle, XCHAR *folder_name)
{
    XDEBUG_DEFINE_FUNC(SamGetSessionFolderName)
    XLONG status = SAM_ERROR;
    if(SAM_OK != (strcpy_s(folder_name, SAM_TEMP_STRING_LENGTH_16B,
                (const char *)Open_Session[session_handle].folderName)))
    {
        XDEBUG_LOW_REPORT_0(0u,"string copy failed \n");
    }
    else
    {
        status = SAM_OK;
    }
    return status;
}
