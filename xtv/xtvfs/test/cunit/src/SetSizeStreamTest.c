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

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("SetSizeStreamTest.c", XFS)

#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDBG_Printf("\nXTVFS_TestApp : +++ %s suceeded \n", #name); else {XDBG_Printf(" \nXTVFS_TestApp : --- %s failed !!! \n", #name); return 0;}

/*---------------------------------------------------------------------------*/
/**
 @brief  Test calls to XTVFS_GetSize & XTVFS_SetSize & XTVFS_stat after write to a
 		stream file.  Test set file size to zero.
 @return  Always 1
 @ingroup General_Tests
*/
int SetSizeStreamTest(void)
/* The testing procedure :
   1. Open new stream file 
   2. Write 2 clusters.
   3. Set Size not multiple of sector
   4. Check size
   5  close file
   6  Stat and check size
   7  Open file
   8. Check size
   9  Set size to 0
  10  close file
  11  Stat and check size
  12  Open file
  13. Check size
  14. Write 2 clusters.
  15. Check size
  16. Close the handle to file. 
  17. Delete file
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	XI64			 size, file_size;
	XTVFSFileStatus info;
	int             numbytes, *buf;

	/* 1. Open new stream file  */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);

	/* 2. Write 2 clusters. */
	XTVFS_stat(name, &info);
	numbytes = 2 * info.st_blksize;
	buf = XtvfsUnitGetSectorAllignedBuffer();
	stat = XTVFS_Write (handle,(char *) buf, numbytes, 0);
	assert(stat == numbytes);
	/* 3. Set Size not multiple of sector */
	XI64SetLong(&size, 0, numbytes - 200);
	stat = XTVFS_SetSize(handle, &size);
	assert(!stat);
	/*    4. Check size */
	stat = XTVFS_GetSize(handle, &file_size);
	assert(!stat);
	assert(XI64Equal(&size, &file_size));
	/* 5  close file */
	stat = XTVFS_Close(handle);
	assert(!stat);
	/*6  Stat and check size */
	stat = XTVFS_stat(name, &info); 
	assert(!stat);
	assert(XI64Equal(&size, &info.st_size));
	/* 7  Open file */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	/* 8. Check size */
	stat = XTVFS_GetSize(handle, &file_size);
	assert(!stat);
	assert(XI64Equal(&size, &file_size));
	XI64SetLong(&size, 0, 0);
	/* 9  Set size to 0 */
	stat = XTVFS_SetSize(handle, &size);
	assert(!stat);
	stat = XTVFS_GetSize(handle, &file_size);
	assert(!stat);
	assert(XI64Equal(&size, &file_size));
	/* 10  close file */
	stat = XTVFS_Close(handle);
	assert(!stat);
	/* 11  Stat and check size */
	stat = XTVFS_stat(name, &info); 
	assert(!stat);
	assert(XI64Equal0(&info.st_size));
	/* 12  Open file */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	/* 13. Check size */
	stat = XTVFS_GetSize(handle, &file_size);
	assert(!stat);
	assert(XI64Equal0(&file_size));
	/* 14. Write 2 clusters. */
	stat = XTVFS_Write (handle,(char *) buf, numbytes, 0);
	assert(stat == numbytes);
	/* 15. Check size */
	stat = XTVFS_GetSize(handle, &file_size);
	assert(!stat);
	XI64SetLong(&size, 0, numbytes);
	assert(XI64Equal(&size, &file_size));
	/* 16. Close the handle to file. */
	stat = XTVFS_Close(handle);
	assert(!stat);
	/* 17. Delete file */
	stat = XTVFS_Delete(name);
	assert(!stat);
	
	return 1;
}






