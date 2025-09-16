/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GCTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixLittleHoleTest.c", XFS)

/*===========================================================================*/
/**	@brief 	Testing the Free range with range less than a cluster on a stream file.
	@return  Always 1
	@ingroup General_Tests
*/
int PosixLittleHoleTest(void)
{
	XDEBUG_DEFINE_FUNC(PosixLittleHoleTest)
	XTVFSSTATUS		stat;
	unsigned long	i, j;
	char			name[16] = "STR.STR"; 
	XTVFSFileStatus info;
	XI64			    size;
	unsigned long	s_StreamAllocationUnit =0;
	int              buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	xtvfsFile		handle;
	XI64			curOffset, curNumbytes, totalOffset, totalNumbytes;


    XDEBUG_LOW_REPORT_0(0U, " : PosixLittleHoleTest started ");
	
	/* Precondition: alignment	*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;

	
	/* Step 0: write to the file (include open and close */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	XI64SetLong(&size, 0, info.st_blksize);
	for(i = 0; i <  s_StreamAllocationUnit; i+=4){			/* write 2 clusters */
		stat = XTVFS_Write (handle,(char *) buf, 4096, 0);
	}
	stat = XTVFS_Close(handle);
	
	/* Step 1: Do garbage collection and truncate */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING , 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&curNumbytes, 0, 512);
	curOffset = curNumbytes;
	totalOffset = curNumbytes;
	totalNumbytes = curNumbytes;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);


	/* Step 2: Open and close the file */
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/* Step 3: delete the file */
	stat = XTVFS_Delete (name);
	XDEBUG_ASSERT(!stat);
	XDEBUG_LOW_REPORT_0(0U, " PosixLittleHoleTest finished ");

	return 1;
}

