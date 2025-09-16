/*
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>      /* for string manipulation functions and NULL definition */

#include "meta_transcode.h"
#include "meta_utl.h"
#include "meta_sup.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_transcode.c"
	static const char *helloString		= FILE_NAME;

	static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/

/*****************************************************************************\
\Local Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
META_STATUS MetaStartTranscodeToDisk(	META_FILE_DIR				writeDirectoryHandle,
										XCONNECTION					connectionHandle,
										META_PACKET_NUM				recordAppendOffset,
										META_CONTEXT				*pWriteContextHandle)
{
	META_STATUS      status;

	META_PRINT_2(	moduleDebug, "calling MetaStartTranscodeToDisk (xcon=%u, dir=%s)",
					connectionHandle,
					(char*)writeDirectoryHandle);

	status = MetaSupStartRecord(NULL,	/* ptr to XCONNECTION */
								writeDirectoryHandle,
								recordAppendOffset, /* append offset */
								NULL,	/* start record nfy func. */
								NULL,	/* stop record nfy func. */
								NULL,	/* error nfy func. */
								META_ACTION_TYPE_TRANCODING,
								META_CONTENT_ENCRYPTION_TYPE_DRM, /*Transcode to Disk is always DRM encrypted*/
								pWriteContextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_1(moduleDebug,
			"MetaStartTranscodeToDisk successful. Returning context %#x",
			*pWriteContextHandle);
	}

	return (status);
}

/*===========================================================================*/

META_STATUS MetaStopTranscodeToDisk(META_CONTEXT	writeContextHandle)
{
	META_STATUS    status;

	status = META_SUCCESS;
	META_ENSURE_MASTER(writeContextHandle);

	META_PRINT_1(moduleDebug,
		"calling MetaStopTranscodeToDisk(con=%#x)",
		writeContextHandle);

	status = MetaSupStopRecord(writeContextHandle);
	
	if (status == META_SUCCESS)
	{
		META_PRINT_1(moduleDebug, 
			"MetaStopTranscodeToDisk(con=%#x): was deallocated successfully",
			writeContextHandle);
	}

	return(status);
}

/* EOF */

