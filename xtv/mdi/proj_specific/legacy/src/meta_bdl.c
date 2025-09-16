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

/*
Define identification string for the Hello message.
*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"$Workfile: meta_bdl.c $"
static const char *helloString		= FILE_NAME;
#endif

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>      /* for string manipulation functions 
and NULL definition */

#include "meta_bdl.h"  
#include "meta_utl.h"    /* for MDI utilities API */
#include "meta_sup.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL    moduleDebug = META_MESSAGE_DEBUG;
#endif

/*****************************************************************************\
\Local Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
META_STATUS MetaBdlOpenSession(XCONNECTION xcon,
							   META_FN_RECORD_START_NOTIFY		fnRecordStartNotify,
							   META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
							   META_FN_ERROR_NOTIFY				fnErrorNotify,
							   META_CONTEXT	 *pContextHandle)
{

	META_STATUS      status;
	XI64		     zero64;


	status = META_SUCCESS;

	XI64SetLong(&zero64, 0, 0);

	META_PRINT_1(moduleDebug,
		"calling MetaBdlOpenSession(xcon=%u)",
		xcon);


	status = MetaSupStartRecord(&xcon,   
		0, /* Dir handle */
		zero64, /* append offset */
		fnRecordStartNotify,   /* start record nfy func. */
		fnRecordStopNotify,   /* stop record nfy func. */
		fnErrorNotify,			/* error nfy func. */
		META_ACTION_TYPE_BDL,
		META_CONTENT_ENCRYPTION_TYPE_CA, /*DRM is not supported for BDL*/
		pContextHandle);

	if (status == META_SUCCESS)
	{
		META_PRINT_1(moduleDebug,
			"MetaBdlOpenSession successful. Returning context %#x",
			*pContextHandle);
	}


	return (status);
}

/*===========================================================================*/

META_STATUS MetaBdlCloseSession(META_CONTEXT    contextHandle)
{
	META_STATUS    status;

	status = META_SUCCESS;
	META_ENSURE_MASTER(contextHandle);

	META_PRINT_1(moduleDebug,
		"calling MetaBdlCloseSession(con=%#x)",
		contextHandle);


	if ((status = MetaSupStopRecord(contextHandle)) == META_SUCCESS)
	{
		META_PRINT_1(moduleDebug, 
			"MetaBdlCloseSession(con=%#x):"
			" was deallocated successfully",
			contextHandle);
	}

	return(status);
}

/* EOF */