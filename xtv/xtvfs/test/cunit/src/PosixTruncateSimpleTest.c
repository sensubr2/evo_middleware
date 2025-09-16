/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: TruncateTest.c $    $Revision: 8 $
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
#include "xtvhd.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixTruncateSimpleTest.c", XFS)

#define OVERHEAD	2

#define LOOPS_COUNT (MAX_EXTENTS_COUNT + OVERHEAD)
#define FILES_COUNT  2



/*===========================================================================*/
/**
 @brief  Testing the Truncate action on a stream file.
 @return  Always 1
 @ingroup General_Tests
*/
 int PosixTruncateSimpleTest(void)
{
	XDEBUG_DEFINE_FUNC(PosixTruncateSimpleTest)
	XTVFSSTATUS		stat;
	long			i, j, m;
	char			name[16] = "STR.STR";
	int				ret = 0;
/*	XI64			size;*/
	unsigned long	s_StreamAllocationUnit =0;
	int              buf1[1024];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	xtvfsFile		handle;
	XI64			numbytes;
	XTVFSFileStatus info;

    XDEBUG_LOW_REPORT_0(0U, " : PosixTruncateSimpleTest started ");
	/* Precondition: Alignment the buffers	*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	memset(buf, 0, 512);

	/* Step 0: Initial write - Write 2 sectors with specific values
	Write specific value at beginning of the each cluster */
	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	for(m = 0; m < 4; m++){
		buf[0] = m + 1;
		stat = XTVFS_Write(handle, (char *)buf, 512, 0);
		XDEBUG_ASSERT(512 == stat);
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/* Step 1: Truncate 1 cluster	*/
	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&numbytes, 0, 512);
	stat = XTVFS_SetMaxOffset (handle, &numbytes);	
	assert(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/* Step 2: Append 1 sector to the file with different value */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&numbytes, 0, info.st_blksize * 2);
	buf[0] = 6;
	stat = XTVFS_Write(handle, (char *) buf , 512, 0);
	XDEBUG_ASSERT(512 == stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/* Step 3: Read and check file content for offsets before and at 3 cluster size	*/
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	XDEBUG_ASSERT(!stat);
	buf[0] = buf[1] = buf[2] = -1;
	stat = XTVFS_Read (handle,(char *) buf, 512); /* result is not defined. check only no exception */
	assert(buf[0] == 1);
	stat = XTVFS_Read (handle,(char *) buf, 512); /* result is not defined. check only no exception */
	assert((stat == 512) && (buf[0] == 6));
	stat = XTVFS_Close(handle);
	XDEBUG_LOW_REPORT_0(0U, " PosixTruncateSimpleTest finished ");

	return 1;
}

