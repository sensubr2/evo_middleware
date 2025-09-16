/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "TestXtvfs.h"


/*===========================================================================*/
	static char buffer[5096];

/**

	@brief 	Test that when you open an existing stream file with TRUNCATE mode,
			the new size of the file is zero.
	@return  Always 1
	@ingroup General_Tests
*/
int OpenTruncateCloseTest(void)
{ 
	XTVFSSTATUS		stat;
	xtvfsFile handle;
	XI64 size, etalon;
	XTVFSFileStatus info;
	int ret;
	char* buf = (char*)(( (int)buffer / 512) * 512);
	stat = XTVFS_Open("A.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	ret = XTVFS_Write(handle,buf,4096,0);
	XDEBUG_ASSERT(ret == 4096);
	stat = XTVFS_GetSize(handle, &size);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&etalon,0,4096);
	XDEBUG_ASSERT(XI64Equal(&etalon, &size));
	XTVFS_Close(handle);

	XTVFS_stat("A.STR", &info);
	XDEBUG_ASSERT(XI64Equal(&etalon, &info.st_size));

	stat = XTVFS_Open("A.STR", XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	ret = XTVFS_Write(handle,buf,4096,0);
	stat = XTVFS_Open("A.STR", XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_GetSize(handle, &size);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&etalon,0,0);
	XDEBUG_ASSERT(XI64Equal(&etalon, &size));
	XTVFS_Close(handle);

	XTVFS_stat("A.STR", &info);
	XDEBUG_ASSERT(XI64Equal(&etalon, &info.st_size));
	
	return 1; 	
}
