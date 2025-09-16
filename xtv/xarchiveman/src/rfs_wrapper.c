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
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "rfs_wrapper.h"
#include "RemoteFS.h"				/* RFS API */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XARC)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XARCMAN_DeleteOldDirectoryFromXsb(_in_ XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(DeleteOldDirectoryFromXsb)
	RFS_DIR				*dirp;
	struct rfs_dirent	entry;
	struct rfs_dirent	*result = NULL;
	XSTATUS				rfs_stat;
	XSTATUS				status = XSTATUS_OK;

	XDEBUG_LOW_REPORT_1(0u, "Start: file_name = %s", file_name);

	/* Open the Directory */
	rfs_stat = RFS_Opendir(file_name, &dirp);
	XERR_GO_P(rfs_stat, RFS_STATUS_OK);

	/* Start delete loop */
	rfs_stat = RFS_Readdir_r(dirp, &entry, &result);
	XERR_GO_P(rfs_stat, RFS_STATUS_OK);
	while (result!=NULL) 
	{
		XDEBUG_LOW_REPORT_3(0u, "delete entry %d - [type:%d] %s", entry.d_ino, entry.d_type, entry.d_name);
		rfs_stat = RFS_Unlink(entry.d_name);
		XERR_GO_P(rfs_stat, RFS_STATUS_OK);

		rfs_stat = RFS_Readdir_r(dirp, &entry, &result);
		XERR_GO_P(rfs_stat, RFS_STATUS_OK);
	}

	/* Close the Directory */
	rfs_stat = RFS_Closedir(dirp);
	XERR_GO_P(rfs_stat, RFS_STATUS_OK);

	/* delete the directory */
	XDEBUG_LOW_REPORT_1(0u, "Delete the directory %s", file_name);
	rfs_stat = RFS_RmDir(file_name);
	XERR_GO_P(rfs_stat, RFS_STATUS_OK);

	XDEBUG_EXIT_POINT;
	if (rfs_stat != RFS_STATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Filer: RDS status = %d", rfs_stat);
		status = XSTATUS_ERROR;
	}
	return(status);
}



