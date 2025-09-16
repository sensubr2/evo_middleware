/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTV Media Accees Init 
  ===========================================================================
  VSS file:    $Workfile: XTVMA_Init.c $    $Revision: 17 $
  VSS last change:    $Author: Obeneliy $    $Date: 31/08/04 7:10p $    $Modtime: 31/08/04 7:10p $
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>

/* project include files */
#include "xtvma_common.h"
#include "xtvmaapi.h"
#include "xtvfsapi.h"
#include "meta_def.h"
#include "xtvfs.h"
/* #include "xt_t048.h" */ /* for XMW_Printf */


#ifndef NEW_DEBUG
#include "newdebugstub.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MESSAGE_SIZE   250

/* XDEBUG_DEFINE_FILE_INFO(1,"XTVMA_INIT"); */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern const char *xtvmaVersion_str;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS  XTVMA_Init (void)
{
	/* Definitions for debug printouts - Function name */
	/* XDEBUG_DEFINE_FUNC_INFO("XTVMA_Init"); */

	XTVFSSTATUS  ret;
	META_STATUS  metaStatus;
	char         messageBuffer[MESSAGE_SIZE];
	int          metaMessageLevel = META_MESSAGE_NONE;

	/* Determine XTV Metadata debug output level */
#ifdef DEBUG
	metaMessageLevel =	META_MESSAGE_DEBUG;
#else
	metaMessageLevel = META_MESSAGE_REQUIRED;
#endif

	sprintf (messageBuffer, "NDS : XTVMA_Init Started, version = %s\n",xtvmaVersion_str);
	XDEBUG_ERR2_0 (messageBuffer);

	/* Initialize XTVFS */
	XDEBUG_ERR2_0 ("NDS : XTVMA_Init : Initializing XTVFS\n");
	ret = XTVFS_Init();
	if (XTVFS_SUCCEED !=ret) {
		sprintf(messageBuffer, "NDS : XTVMA_Init : XTVFS_Init failed, error = %d !!!!!\n",ret);
		XDEBUG_ERR2_0 (messageBuffer);
		return X_ERROR;
	}
	/* Initialize Metadata */
	sprintf (messageBuffer,"NDS : XTVMA_Init : Initializing XTV Metadata, metaMessageLevel = %d\n",metaMessageLevel);
	XDEBUG_ERR2_0 (messageBuffer);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	metaStatus = MetaInit (metaMessageLevel);
	if (metaStatus != META_SUCCESS) {
		sprintf (messageBuffer, "NDS : XTVMA_Init : MetaInit failed, metaMessageLevel = %d, metaStatus = %d !!!!!\n",
			metaMessageLevel, metaStatus);
		XDEBUG_ERR2_0 (messageBuffer);
		return X_ERROR;
	}
#endif
	XDEBUG_ERR2_0 ("NDS : XTVMA_Init : Finished\n");

	return X_OK;
}
/*===========================================================================*/


