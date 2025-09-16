/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 24/09/03 14:36 $    $Modtime: 24/09/03 14:36 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#ifdef _MSC_VER 
#include "windows.h"
#endif

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("SetSize0StreamTest.c", XFS)

/*---------------------------------------------------------------------------*/
/**
 @brief  Test simple calls to XTVFS_GetSize & XTVFS_SetSize after write to a
 		stream file.  This is a simpler version of SetSizeStreamTest().
 @return  Always 1
 @ingroup General_Tests
*/
int SetSize0StreamTest(void)
/* The testing procedure :
   1. Open new stream file 
   2. Allocate 2 clusters.
   3. Set Size not multiple of sector
   3. Close the handle to file. 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	int				numbytes;
	XI64			size, xnumbytes, size10;
	XTVFSFileStatus info;
	LBA				lba;
	int             *buf;                  
	unsigned long	i, j;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = 4 * info.st_blksize;
	buf = XtvfsUnitGetSectorAllignedBuffer();
	stat = XTVFS_Write (handle,(char *) buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	
	XI64SetLong(&size, 0, numbytes);
	XI64SetLong(&size10, 0, 10);
	assert(XI64Equal(&size, &xnumbytes));
	stat = XTVFS_Close(handle);
	assert(!stat);

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	assert(XI64Equal(&size, &xnumbytes));
	stat = XTVFS_SetSize(handle, &size10);
	assert(!stat);
	stat = XTVFS_stat(name, &info);
	assert(XI64Equal(&size10, &info.st_size));
	
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_stat(name, &info);
	assert(XI64Equal(&size10, &info.st_size));
	
	return 1;
}


