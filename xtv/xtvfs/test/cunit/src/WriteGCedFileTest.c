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
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("WriteGCedFileTest.c", XFS)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	char            buf1[3081216];                  

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 @brief  Check write after call to XTVFS_FreeRange.
 @return  Always 1
 @ingroup Garabge_Collection_Tests
*/
int WriteGCedFileTest(void)
/* The testing procedure :
   1. create file
   2. Open it for read
   3. write 2sectorrs. 
   4. Set MaxOffset to 1 sector
   5. write 2 clusters
   6. close the handle.
   7. delete the file
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle, handler;
	char			name[] = "WGCFT.STR";
	int				numbytes;
	XI64			size, xnumbytes;
	XTVFSFileStatus info;
	char            *buf;                  
	XI64			curOffset;
	XI64			curNumbytes;
	XI64			totalOffset;
	XI64			totalNumbytes;
	
	buf = (char*)(((int)buf1 + 511)/512*512);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY|  XFS_MODE_VFS, 0, &handler);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = (3 * info.st_blksize) + 1024;
	stat = XTVFS_Write (handle, buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR |  XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XI64SetLong(&curNumbytes, 0, info.st_blksize);
	XI64SetLong(&curOffset, 0, 0);
	totalOffset = curOffset;
	totalNumbytes =	curNumbytes;
	XI64SetLong(&size, 0, 2 * info.st_blksize + 512);
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	assert(!stat);
	stat = XTVFS_SetMaxOffset(handle, &size);
	assert(!stat);	
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &handle);
	assert(!stat);
	numbytes = 2 * info.st_blksize;
	stat = XTVFS_Write (handle, buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Delete(name);
	return 1;
}






