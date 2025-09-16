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
XDEBUG_DEFINE_FILE("LegacyTruncateSimpleTest.c", XFS)

#define OVERHEAD	2

#define LOOPS_COUNT (MAX_EXTENTS_COUNT + OVERHEAD)
#define FILES_COUNT  2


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

/*===========================================================================*/
/**
 @brief  Test what happens when you truncate a file with SetMaxOffset.
 		Old test, was failing before 3TB project started.
 		
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
 int LegacyTruncateSimpleTest(void)
/*
  \Description: TruncateTest : Testing the Truncate action.
   The testing procedure :
   1. Allocate 4 clusters for the file
   2. Write specific value at beginning of the each cluster
   3. Truncate 1 cluster
   4. Append 4K to the file with different value
   5. Read and check file content for offsets before and at 3 cluster size. 
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LegacyTruncateSimpleTest)
	XTVFSSTATUS		stat;
	long			i, j, m;
	char			name[16] = "STR.STR";
	int				ret = 0;
/*	XI64			size;*/
	unsigned long	s_StreamAllocationUnit =0;
	int              buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	xtvfsFile		handle;
	XI64			numbytes;
	XTVFSFileStatus info;
	LBA				lba;

    XDEBUG_LOW_REPORT_0(0U, " : LegacyTruncateSimpleTest started ");
/*alignment*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	memset(buf, 0, 4096);
	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	/* initial write */
	/* Allocate 4 clusters for the file */
	XI64SetLong(&numbytes, 0, info.st_blksize * 4);
	stat = XTVFS_GetFreeContiguousBlocks (handle, &numbytes , &lba, 0);
	XDEBUG_ASSERT(!stat);
	/* Write specific value at beginning of the each cluster */
	for(m = 0; m < 4; m++){
		buf[0] = m + 1;
		stat = XHddLowWrite(0, lba, buf, 1);
		lba += s_StreamAllocationUnit;
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	/* Truncate 1 cluster */
	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&numbytes, 0, info.st_blksize * 3);
	stat = XTVFS_SetMaxOffset (handle, &numbytes);	
	assert(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	/* Append 4K to the file with different value */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&numbytes, 0, info.st_blksize * 2);
	buf[0] = 6;
	stat = XTVFS_Write(handle, (char *) buf , 4096, 0);
	XDEBUG_ASSERT(4096 == stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	/* Read and check file content for offsets before and at 3 cluster size */
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	XDEBUG_ASSERT(!stat);
	buf[0] = buf[1] = buf[2] = -1;
	XI64SetLong(&numbytes, 0, info.st_blksize * 2);
	stat = XTVFS_Seek (handle, &numbytes, XFS_SEEK_MODE_SET, 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read (handle,(char *) buf, 4096); /* result is not defined. check only no exception */
	assert(buf[0] == 3);
	XI64SetLong(&numbytes, 0, info.st_blksize * 3);
	stat = XTVFS_Seek (handle, &numbytes, XFS_SEEK_MODE_SET, 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read (handle,(char *) buf, 4096); /* result is not defined. check only no exception */
	assert((stat == 4096) && (buf[0] == 6));
	stat = XTVFS_Close(handle);
	XDEBUG_LOW_REPORT_0(0U, " LegacyTruncateSimpleTest finished ");

	return 1;
}

