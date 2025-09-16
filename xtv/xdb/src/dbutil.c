/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "xdb_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XDB)
#define DBUTIL_MAX_SEMS 3

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

// semaphores for general use

static void	*DBUTIL_Sems[DBUTIL_MAX_SEMS] = { NULL, NULL };

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

// int DBUTIL_assert(XBOOL val, XCHAR *str, XBOOL to_abort)
// {
// 	XDEBUG_DEFINE_FUNC(DBUTIL_assert)
// 
// 	if (!val) {
// 		XDEBUG_LOW_REPORT_2(0u, "\n\n%s [%s]\n\n", str, to_abort ? "ASSERT FAILED" : "WARNING: UNEXPECTED");
// 		if( to_abort )
// 		{
//             XDEBUG_ASSERT_ZERO( str );
// 		}
// 		else
// 		{
// 			XDEBUG_WARNING_1(0u, "\n%s [WARNING: UNEXPECTED]\n", str );
// 		}
// 	}
// 
// 	return (!val);
// }

XSTATUS DBUTIL_Init()
{
	XSTATUS status=X_OK;
	XUSHORT	i;

	if (!DBUTIL_Sems[0]) {
		for (i=0; i<DBUTIL_MAX_SEMS && !status; i++) {
#ifndef SEM_DEBUG
	status = X_NDS_OS_CreateSemaphore(DBUTIL_Sems+i, 1);
#else
	status = X_NDS_OS_CreateSemaphore(DBUTIL_Sems+i, 1,"DBUTIL_Init");
#endif
		}
	}

	return (status);
}

XSTATUS DBUTIL_Term()
{
	XSTATUS status=X_OK;

	return (status);
}

XSTATUS DBUTIL_GetSem(XUSHORT sem)
{
	XDEBUG_DEFINE_FUNC(DBUTIL_GetSem)

	XSTATUS status;

	XDEBUG_ASSERT (DBUTIL_Sems[sem]);

	status = X_NDS_OS_RequestSemaphore (DBUTIL_Sems[sem]);
	return (status);
}

XSTATUS DBUTIL_ReleaseSem(XUSHORT sem)
{
	XDEBUG_DEFINE_FUNC(DBUTIL_GetSem)

	XSTATUS status;

	XDEBUG_ASSERT (DBUTIL_Sems[sem]);

	status = X_NDS_OS_ReleaseSemaphore (DBUTIL_Sems[sem]);
	return (status);
}

