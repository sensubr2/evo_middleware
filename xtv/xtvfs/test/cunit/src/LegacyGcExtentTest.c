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
/*#include "xtvhd.h"*/
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LegacyGcExtentTest.c", XFS)

#define LOOPS_COUNT (3 * (MAX_EXTENTS_COUNT - 1))
#define FILES_COUNT  3


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    size;
static unsigned long	s_StreamAllocationUnit =0;
static int              buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static xtvfsFile		handle[FILES_COUNT], rhandle[FILES_COUNT];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int GCTest(void);
static int GCTestInit(void);
int ChainExtentCheck(xtvfsFile handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static int MakeCheckHole(int extentTableNumberToDeleteAndFileNo)
{
	XI64			cur_offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;
	XTVFSSTATUS		stat;
	char			name[16];
	XTVFSFileStatus info;
	unsigned long	size_before, size_after, delta;
	long			high;

	sprintf(name, "%d.EXT", extentTableNumberToDeleteAndFileNo);
	stat = XTVFS_stat(name, &info);
	XI64GetLong(&info.st_size, &high, &size_before);
	XI64SetLong(&cur_numbytes, 0,	s_StreamAllocationUnit << 9);
	XI64SetLong(&cur_offset, 0, extentTableNumberToDeleteAndFileNo * (MAX_EXTENTS_COUNT - 1) * 2);	
	XI64Mul(&cur_offset, &cur_offset, &cur_numbytes);

	XI64SetLong(&total_numbytes, 0, (MAX_EXTENTS_COUNT - 1) * 2);	
	XI64Mul(&cur_numbytes, &total_numbytes, &cur_numbytes);

	total_offset	= cur_offset;
	total_numbytes	= cur_numbytes;
	stat = XTVFS_FreeRange(handle[extentTableNumberToDeleteAndFileNo], &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(!stat);

	stat = XTVFS_stat(name, &info);
	XI64GetLong(&info.st_size, &high, &size_after);
	delta = size_before - size_after;
	assert(MAX_CLUSTER_SIZE == delta);
	return (MAX_CLUSTER_SIZE == delta);
}

/*===========================================================================*/
/**
 @brief  Testing the GC action being done several times on several files.
 		Looks like this is an old test that has been replaced.
 		Was failing before 3TB project started.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
 int LegacyGCExtentTest(void)
/*!<
  \Description: GCTest : Testing the GC action being done several times on several files.
   The testing procedure :
   1. Initiate the test (by internal routine GCTestInit) : prepare 3
      new (truncated) stream files,write MAX_EXTENTS_COUNT * 4 clusterse.
   2. Open all the files in loop mode.
   3. On all the files :
       a. GC number of clusters corresponding to extent table in the 
		1st file - at the beginning
		2nd file - in the muddle
		3rd file - at the end.  
	   b. Check the GC action : Read, compare and check extent table size.
   4. Close and delete of files.
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LegacyGCExtentTest)
	XTVFSSTATUS		stat;
	long			k;
	unsigned long	file_clusters_count;
	char			name[16];
	int				ret;


    XDEBUG_LOW_REPORT_0(0U, " : LegacyGCTest started ");

	stat = GCTestInit();
	/* Open all the files */
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_CREATE, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
/*		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle[k]);*/
/*		XDEBUG_ASSERT(!stat);*/
	}

	file_clusters_count =  (LOOPS_COUNT + 1);
#if 1
/* file begin */
	ret = MakeCheckHole(0);
/* file meaddle */
	ret = MakeCheckHole(1);
#endif
/* file end */
	ret = MakeCheckHole(2);

	/* Close and delete the files */
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
/*		stat = XTVFS_Close(rhandle[k]);*/
/*		XDEBUG_ASSERT(!stat);*/
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Delete (name);
		XDEBUG_ASSERT(!stat);
	}
	XDEBUG_LOW_REPORT_0(0U, " LegacyGCTest finished ");

	return 1;
}

/*---------------------------------------------------------------------------*/
static int GCTestInit(void)
/*
  \Description: GCTestInit : Initialize the test :
   1. Open (FILES_COUNT) new (truncated) stream files (named 0.STR, 1.STR, .. (FILES_COUNT-2).STR).
   2. For each file allocate (LOOPS_COUNT+1) clusters, and save the lba of start of each cluster
      of the file (in the lba array, lba[x][y], x - file index, y - cluster index).
   3. Close the files.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle[FILES_COUNT];
	unsigned long	i, j, k, m;
	char			name[16];
	XTVFSFileStatus info;
	XI64			numbytes;
	LBA				lba;
/*	long			high;*/

/*alignment*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	XI64SetLong(&numbytes, 0, info.st_blksize);
	XI64ShiftL(&numbytes, &numbytes, 1);
	for(j = 0; j < LOOPS_COUNT ; j++){
		buf[1] = j;
		for(k = 0; k < FILES_COUNT; k++){
			buf[0] = k;
			/* write 2 clusters */
			stat = XTVFS_GetFreeContiguousBlocks(handle[k], &numbytes , &lba, 0);
/*			stat = XHddLowWrite(0, lba, buf, 1);*/
		}
	}
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	return 1;
}

