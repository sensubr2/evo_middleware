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
XDEBUG_DEFINE_FILE("LegacyGCTruncateTest.c", XFS)

#define DELTA			1024
#define TOTAL_CLASTERS	10



/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	int				buf1[2048];            
static	int				*buf;                  
static	char			name[16] = "STR.STR";
static	XTVFSFileStatus info;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


static int Free(unsigned long freeClusterNumber )
{
	xtvfsFile		handle;
	XI64			cur_offset, cur_numbytes, total_offset, total_numbytes;
	XTVFSSTATUS		stat;
	XI64			numbytes;

	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&cur_offset, 0, info.st_blksize * freeClusterNumber - DELTA);
	total_offset	= cur_offset;
	numbytes	= cur_offset;
	XI64SetLong(&cur_numbytes, 0, info.st_blksize + (2 * DELTA));
	total_numbytes = cur_numbytes;
	/* GC */
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	return stat;
}


static int GCTruncateAppend(unsigned long truncateClusterNumber, XI64 *totalNumbytes )
{
	xtvfsFile		handle;
	XI64			cur_offset, cur_numbytes, total_offset, total_numbytes;
	XTVFSSTATUS		stat;
	XI64			numbytes;

	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&cur_offset, 0, info.st_blksize * truncateClusterNumber - DELTA);
	total_offset	= cur_offset;
	numbytes	= cur_offset;
	XI64SetLong(&cur_numbytes, 0, info.st_blksize + (2 * DELTA));
	total_numbytes = totalNumbytes? *totalNumbytes : cur_numbytes;
	/* GC */
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(!stat);
	/* Truncate 1 cluster */
	stat = XTVFS_SetMaxOffset (handle, &numbytes);	
	assert(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	/* Append 4K to the file with different value */
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	buf[0] = truncateClusterNumber * 2;
	buf[128] = buf[256] = buf[384] = buf[0];
	stat = XTVFS_Write(handle, (char *) buf , 4096, 0);
	XDEBUG_ASSERT(4096 == stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	return stat;
}

	/* Read and check file content for offsets before and at truncateClusterNumber cluster size */
static int ReadCheck(unsigned long truncateClusterNumber )
{
	xtvfsFile		handle;
	XTVFSSTATUS		stat;
	XI64			numbytes;

	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	XDEBUG_ASSERT(!stat);
	buf[0] = buf[1] = buf[2] = -1;
	XI64SetLong(&numbytes, 0, info.st_blksize * (truncateClusterNumber - 1));
	stat = XTVFS_Seek (handle, &numbytes, XFS_SEEK_MODE_SET, 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read (handle,(char *) buf, 4096); 
	assert(buf[0] == truncateClusterNumber);
	XI64SetLong(&numbytes, 0, info.st_blksize * truncateClusterNumber);
	stat = XTVFS_Seek (handle, &numbytes, XFS_SEEK_MODE_SET, 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read (handle,(char *) buf, 512); 
	assert((stat == 512) && (buf[0] == 2 * truncateClusterNumber));
	stat = XTVFS_Close(handle);
	return stat;
}

/*===========================================================================*/
/**
 @brief  Testing the Truncate action being done several times on several files.
 		Old test, was failing before 3TB project started.
 		
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
 int LegacyGCTruncateTest(void)
/*
  \Description: TruncateTest : Testing the Truncate action being done several times on several files.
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
	int				ret = 0;
/*	XI64			size;*/
	unsigned long	s_StreamAllocationUnit =0;
	xtvfsFile		handle;
	XI64			numbytes;
	LBA				lba;
	XI64			cur_offset,	cur_numbytes, total_offset, total_numbytes;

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
	XI64SetLong(&numbytes, 0, info.st_blksize * TOTAL_CLASTERS);
	stat = XTVFS_GetFreeContiguousBlocks (handle, &numbytes, &lba, 0);
	XDEBUG_ASSERT(!stat);
	/* try to set max offset bigger - should fail */
	XI64SetLong(&cur_numbytes, 0, info.st_blksize);
	XI64Add(&numbytes, &numbytes, &cur_numbytes);
	stat = XTVFS_SetMaxOffset (handle, &numbytes);	
	assert(stat);
	/* Write specific value at beginning of the each cluster */
	for(m = 0; m < TOTAL_CLASTERS; m++){
		buf[0] = m + 1;
		stat = XHddLowWrite(0, lba, buf, 1);
		lba += s_StreamAllocationUnit;
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	stat = GCTruncateAppend(TOTAL_CLASTERS - 2, 0);
	XDEBUG_ASSERT(!stat);

	/* Read and check file content for offsets before and at 3 cluster size */
	stat = ReadCheck(TOTAL_CLASTERS - 2);
	XDEBUG_ASSERT(!stat);

	/* free in the meedle, truncate and append */ 
	stat = GCTruncateAppend(TOTAL_CLASTERS - 3, 0);
	XDEBUG_ASSERT(!stat);
	stat = ReadCheck(TOTAL_CLASTERS - 3);
	XDEBUG_ASSERT(!stat);


	/* free at the end and in the middle, truncate and append */
	stat = Free(TOTAL_CLASTERS - 4);
	XI64Add(&numbytes, &cur_numbytes, &cur_numbytes);
	stat = GCTruncateAppend(TOTAL_CLASTERS - 5, &numbytes);
	XDEBUG_ASSERT(!stat);
	stat = ReadCheck(TOTAL_CLASTERS - 5);
	XDEBUG_ASSERT(!stat);

	stat = Free(TOTAL_CLASTERS - 6);
	stat = GCTruncateAppend(TOTAL_CLASTERS - 8, 0);
	XDEBUG_ASSERT(!stat);
	stat = ReadCheck(TOTAL_CLASTERS - 8);
	XDEBUG_ASSERT(!stat);

	XDEBUG_LOW_REPORT_0(0U, " LegacyGCTruncateTest finished ");
	return 1;
}

