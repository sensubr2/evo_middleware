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
#include "xtvfstest.h"
#include "xporting.h"
#include "xtvdisk.h"

XDEBUG_DEFINE_FILE("GcOpendRdClosedWrFileTest.c", XFS)
static	char            buf1[3081216];                  

/*!
  @brief Tests the Garbage Collection System.
  @return Always 1
  @ingroup Garbage_Collection_Tests
*/

/*---------------------------------------------------------------------------*/
int GcOpendRdClosedWrFileTest(void)
/*!<
  \Description: SetSizeStreamTest : 
   The testing procedure :
   1. create file
   2. Open it for read
   3. write 2+ clusters. (allocates 4 clusters)
   4. close the write handle. 
   5. open file for write
   5. GC clusters 1, 2
   6. Wait end of deletion task
   7. close the read handle.
   8. delete the file
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle, handler;
	char			name[] = "GORCWF.STR";
	int				numbytes;
	XI64			size, xnumbytes;
	XTVFSFileStatus info;
	char            *buf;                  
	unsigned long	i, j;
	XI64			curOffset;
	XI64			curNumbytes;
	XI64			totalOffset;
	XI64			totalNumbytes;
	
#ifdef PAUSE_DEL_TASK
	XtvfsTaskPause();
#endif
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY|  XFS_MODE_VFS, 0, &handler);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = 4 * info.st_blksize + 512;
	buf = (char*)(((int)buf1 + 511)/512*512);
	stat = XTVFS_Write (handle, buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	
	XI64SetLong(&size, 0, numbytes);
	assert(XI64Equal(&size, &xnumbytes));
	stat = XTVFS_Close(handle);
	assert(!stat);

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	assert(XI64Equal(&size, &xnumbytes));
	XI64SetLong(&curNumbytes, 0, 2 * info.st_blksize);
	curOffset =	curNumbytes;
	totalOffset = curOffset;
	totalNumbytes =	curNumbytes;
	curOffset =	curNumbytes;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	assert(!stat);
	stat = XTVFS_Close(handle);
	assert(!stat);
#ifdef PAUSE_DEL_TASK
	XtvfsTaskResume();
#endif
	stat = XTVFS_Close(handler);
	assert(!stat);
	stat = XTVFS_Delete(name);
	return 1;
}






