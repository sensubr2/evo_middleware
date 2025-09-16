/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamExtTest.c $    $Revision: 15 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LegacyHugeGcTest.c", XFS)

#define MAX_STREAM_NUM 3
#define outerCount  40000
/*#define outerCount  5*/
#define innerCount  2
#define BUFFER_SIZE  (32 * 1024)
#define BUFFER_COUNT (BUFFER_SIZE / 4)
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static xtvfsFile     srohandle[MAX_STREAM_NUM];
static xtvfsFile     srhandle[MAX_STREAM_NUM];
static xtvfsFile     swhandle[MAX_STREAM_NUM];
static int           s_control[MAX_STREAM_NUM];
static unsigned long s_StreamAllocationUnit =0;
static int              buf1[BUFFER_COUNT + 1024];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int StreamExtStepWrite(int i);
static void OpenFiles(void);
static void WriteFiles(int n);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Test the extent file functionality. Allocate huge amount of new clusters to a file,  
 		cut clusters from the middle of the file, check that all the actions succeeded.
 		This test requires disk with at least 700GB of free space.  Not for Fusion.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int LegacyHugeGcTest(void)
/*
      The testing procedure :
   1. Get disk free space (for later refference).
   2. Open 2 new (truncated) stream files in write mode.
	   Also get cluster size to s_StreamAllocationUnit (done by internal routine OpenFiles).
   3. Repeat this step 3 times :
   	a. Allocate 40000 new clusters to all of the opened stream 
   	b. get file 0.STR size
   	c. Allocate 40000 new clusters to all of the opened stream 
   	d. get file 0.STR size
   	e. Allocate one new clusters to all of the opened streams 
   	f. call FreeRange to 0.STR file (GC in the middle)
   4. Allocate 40000 new clusters to all of the opened stream 
   5. close and delete files

   !!!!!!! the test requires disk with at least 700GB free space !!!!!!!
   should run in FileHuge1TB suite. 
   can run on file disk (the test doesn't use write call)
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LegacyHugeGcTest)
	XTVFSSTATUS		  stat;
	int			      i, j, k, res = 1;
	char		      fileName[80];
	XTVFSSpaceInfo    diskInfo;
	XTVFSFileStatus   info;
	XI64		      size, size0, fullsize, offset, numbytes;
	XI64              s_diskfreespace, s_diskfreespace0;
	XI64              x_delta;
	long               high;
	XULONG             delta;
	XI64				curOffset, curNumbytes, totalOffset, totalNumbytes, one;
	xtvfsFile     		handle;
    XDEBUG_LOW_REPORT_0(0U, " StreamExtTest started ");

/*alignment*/
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	for(i = 0; i < MAX_STREAM_NUM; i++)
	  s_control[i] = 0;
	/* Get free disk space */
	stat = XTVFS_DiskFreeSpace(
			"a:",
			&diskInfo
			);
	XDEBUG_ASSERT(!stat);
	XI64Set(&s_diskfreespace0, &diskInfo.diskfreespace);
/*	XDEBUG_LOW_REPORT_0(0U, ": StreamExtTest : Free at the beginning: %s ", XI64ToChar(&diskInfo.diskfreespace));*/

	/* Open 2 new (truncated) stream files in write mode.
	   Also get cluster size to s_StreamAllocationUnit */
	OpenFiles();
    /* Allocate 20 new clusters to all of the opened stream files */
	for(i = 0; i < 3; i++){
		WriteFiles(outerCount);
		stat = XTVFS_GetSize(swhandle[0], &curOffset);
		totalOffset = curOffset;
		WriteFiles(outerCount);
		stat = XTVFS_GetSize(swhandle[0], &totalNumbytes);
		XI64Sub(&curNumbytes, &totalNumbytes, &totalOffset);
		XI64SetLong(&one, 0, 1);
		XI64Sub(&curNumbytes, &curNumbytes, &one);
		totalNumbytes = curNumbytes;
		WriteFiles(1);
		stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(handle);
		XDEBUG_ASSERT(!stat);
	}
	WriteFiles(outerCount);
	/* Close the handles to the files */
	for (i=0 ; i < innerCount; i++)
	{
		stat = XTVFS_Close(swhandle[i]);
		XDEBUG_ASSERT(!stat);
		
		sprintf(fileName, "%d.STR",i);
		XTVFS_Delete(fileName);
	}
	return 1;
	
	
	
	
}


/*---------------------------------------------------------------------------*/
static void OpenFiles(void)
/*
  \Description: OpenFiles : Create <innerCount> number of new stream files for the tests.
   The testing procedure :
   1. Open <innerCount> of new (truncated) stream files, named 0.STR, 1.STR .. <innerCount-1>.STR.
      Save the file handle in the swhandle array.
   2. Get cluster size (in sectors), save it in s_StreamAllocationUnit.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	int             i;
	char            fileName[80];
	XTVFSSTATUS	    stat;
	XTVFSFileStatus info;

	/* Open <innerCount> of new (truncated) stream files, named 0.STR, 1.STR .. <inner_count-1>.STR .
	   Open the files again in read-only mode also */
	for (i = 0; i < innerCount; i++){
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &swhandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	/* Get cluster size (in sectors) */
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
}

/*---------------------------------------------------------------------------*/
static void WriteFiles(int n)
/*
  \Description: WriteFiles : Allocate n number of new clusters to all of the opened stream files.
   1. Nested loops : the outer loop in the cluster number to allocate (Allocate
      the j'th cluster to all the stream files. )
   2. The inner loop is index to the i'th files (each time we allocate the j'th cluster to the
      i'th file, by internal routine StreamExtStepWrite ).

  \Parameters: _in_ n : The wanted size of the files (clusters).
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	 stat;
	int          i;   /* Loop index to the i'th file (out of <innerCount> number of files)*/
	int          j;   /* Loop index to the j'th cluster.*/

	for(j = 0; j < n; j++){
		for (i = 0; i < innerCount; i++){
			/* Allocate the j'th new cluster to the i'th stream file */
			stat = StreamExtStepWrite(i);
			XDEBUG_ASSERT(!stat);
		}
	}
}

/*---------------------------------------------------------------------------*/
static int StreamExtStepWrite(int i)
/*
  \Description: StreamExtStepWrite : Allocate new cluster to the i'th stream file.
   1. Calculate the size of a stream cluster (bytes).
   2. Allocate a new cluster to the i'th file.

  \Parameters: _in_ i : Index to the i'th file.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
  int            stat;
	XI64         size;
	unsigned long	lba; 

	/* Calculate cluster size (bytes) */
	XI64SetLong(&size, 0, s_StreamAllocationUnit);
	XI64ShiftL(&size, &size, 9);
	/* Allocate new 1 cluster size to the i'th file */
	stat = XTVFS_GetFreeContiguousBlocks (swhandle[i], &size, &lba, 0);
	return stat;
}

