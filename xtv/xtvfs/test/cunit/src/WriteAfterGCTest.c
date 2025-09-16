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
XDEBUG_DEFINE_FILE("WriteAfterGCTest.c", XFS)

/*---------------------------------------------------------------------------*/
/**
 @brief  Check size of file after XTVFS_FreeRange and write to the file.
 @return  Always 1
 @ingroup Garabge_Collection_Tests
*/
int WriteAfterGCTest(void)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WriteAfterGCTest)
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	int				numbytes;
	XI64			size, xnumbytes;
	XTVFSFileStatus info;
	LBA				lba;
	int             *buf;                  
	unsigned long	i, j;
	XI64			curOffset, curNumbytes, totalOffset, totalNumbytes;

	/* Precondition : Get the info.st_blksize of the file	*/
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = 2 * info.st_blksize;

	/* Precondition 1: alignment*/
	buf = XtvfsUnitGetSectorAllignedBuffer();

	/* step 0: Write to the file and check the size of it 	*/
	stat = XTVFS_Write (handle,(char *) buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	XI64SetLong(&size, 0, numbytes);
	assert(XI64Equal(&size, &xnumbytes));
	
	/* step 1: Do garbage collection and truncate */
	XI64SetLong(&curOffset, 0, 0);
	XI64SetLong(&curNumbytes, 0, info.st_blksize);
	totalOffset = curOffset;
	totalNumbytes = curNumbytes;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	assert(!stat);

	/* step 2: write to the file */
	stat = XTVFS_Write (handle,(char *) buf, info.st_blksize, 0);
	if(stat != info.st_blksize){
		XDEBUG_ERROR_2(0U, " WriteAfterGCTest: stat = %d != info.st_blksize = %d ",
			stat, info.st_blksize);
		assert(stat == info.st_blksize);
			return 0;
	}
	/* step 3: Close the file */
	stat = XTVFS_Close(handle);
	assert(!stat);
	
	return 1;
}






