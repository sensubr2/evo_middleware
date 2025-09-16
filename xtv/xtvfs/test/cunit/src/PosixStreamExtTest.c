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
XDEBUG_DEFINE_FILE("PosixStreamExtTest.c", XFS)

#define MAX_STREAM_NUM 3
#define outerCount  800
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
int RbCutTest(void);
int StreamExtTest(void);
int StreamExtTest2(void);
int StreamExtStepWrite(int i);
int StreamExtStepCut(int i, int j);
void OpenFiles(void);
void WriteFiles(int n);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Testing the extent file functionality, by do many times actions
    of allocate new cluster to a file, and cut a cluster from the head of the file, and checking that
	all the actions succeeded and that the file offset save in the extent file after cut or divide
	actions is valid.  Suitable for all environments.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamExtTest(void)
/* The testing procedure :
   1. Get disk free space (for later refference).
   2. Open <innerCount> number of new (truncated) stream files in write mode and read-only mode.
	   Also get cluster size to s_StreamAllocationUnit (done by internal routine OpenFiles).
   3. Allocate 20 new clusters to all of the opened stream files (done by internal routine WriteFiles).
   4. Get disk free space, and validate it (relatively to the disk free space refference).
   5. Repeat this step <outerCount> number of times :
       a. Validate the 0.STR stream file size (in 2 ways : through XTVFS_Stat and XTVFS_GetSize).
	      Be aware that the XTVFS_GetSize returns the real size of the file (the disk usage size),
		  but the XTVFS_Stat returns the real size of the file plus the file parts that were cut
		  or divide
	   b. Allocate additional cluster to all the stream files.
	   c. Validate again the 0.STR file size, and also compare it to the file size that measured
	      in step a.
	   d. Validate lba : validate that the lba of the file are consecutive.
	   e. CutFromHead 1 cluster from 0.STR file. Validate the file size before and after the cut.
   6. Close and delete all the files.
   7. Validate that disk space is back to its value before the test.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StreamExtTest)
	XTVFSSTATUS		  stat;
	int			      i, j, k, res = 1;
	char		      fileName[80];
	XTVFSSpaceInfo    diskInfo;
	XTVFSFileStatus   info;
	XI64		      size, size0, fullsize, offset, numbytes;
	LBA			      lba, lba_old = 0;
	XI64              s_diskfreespace, s_diskfreespace0;
	XI64              x_delta;
	long               high;
	XULONG             delta;

    XDEBUG_LOW_REPORT_0(0U, " StreamExtTest started ");

/*alignment*/
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	for(i = 0; i < MAX_STREAM_NUM; i++)
	  s_control[i] = 0;
	/* Get free disk space */
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(
			"a:",
			&diskInfo
			);
	XDEBUG_ASSERT(!stat);
	XI64Set(&s_diskfreespace0, &diskInfo.diskfreespace);
/*	XDEBUG_LOW_REPORT_0(0U, ": StreamExtTest : Free at the beginning: %s ", XI64ToChar(&diskInfo.diskfreespace));*/

	/* Open <innerCount> number of new (truncated) stream files in write mode and read-only mode.
	   Also get cluster size to s_StreamAllocationUnit */
	OpenFiles();
    /* Allocate 20 new clusters to all of the opened stream files */
	WriteFiles(20);
    /* Get disk free space and validate in value  */
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(
			"a:",
			&diskInfo
			);
	XDEBUG_ASSERT(!stat);
	XI64Set(&s_diskfreespace, &diskInfo.diskfreespace);
	XI64Sub(&x_delta, &s_diskfreespace0, &s_diskfreespace);
	XI64GetLong (&x_delta, &high, &delta);
	if(delta != (20*innerCount*(s_StreamAllocationUnit<<9))){
		XDBG_Printf ("StreamExtTest : delta=%lu != (20*innerCount*(s_StreamAllocationUnit<<9))=%ld \n", 
			delta, (20*innerCount*(s_StreamAllocationUnit<<9)));
		XDEBUG_ASSERT(delta == (20*innerCount*(s_StreamAllocationUnit<<9)));
	}
/*	XDEBUG_LOW_REPORT_0(0U, ": StreamExtTest : Free at the big loop beginning: %s ", XI64ToChar(&diskInfo.diskfreespace));*/

	for(k = 0; k <= outerCount; k++){
	    /* Get the size of 0.STR file.
		   Do it in 2 ways, and check that we get the same size */
		XTVFS_stat("0.STR", &info);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, " StreamExtTest : File Size before: %s ", XI64ToChar(&info.st_size));*/
		stat = XTVFS_GetSize(swhandle[0], &size0);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, ": StreamExtTest : File Size from XTVFS_GetSize: %s ", XI64ToChar(&size));*/
        /* Calculate the full size of the file (include the cut and divide parts) */
        XI64SetLong(&offset, 0, s_StreamAllocationUnit*k);
		XI64ShiftL(&offset, &offset, 9);
		XI64Add (&fullsize, &size0, &offset);
		XDEBUG_ASSERT(XI64Equal (&info.st_size, &fullsize));
		i = 0;
/*		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());*/
		/* loop on all the stream files */
		for (; i < innerCount; i++){
			/* Allocate additional cluster to the i'th file */
			stat = StreamExtStepWrite(i);
			XDEBUG_ASSERT(stat);
		}
		/* Check again the file size, and compare it to the size before (the difference should be 1 cluster size) */
		stat = XTVFS_stat("0.STR", &info);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, " StreamExtTest : File Size after write: %s ", XI64ToChar(&info.st_size));*/
		stat = XTVFS_GetSize(swhandle[0], &size);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, ": StreamExtTest : File Size from XTVFS_GetSize: %s ", XI64ToChar(&size));*/
		/* Calculate the full size of the file (include the cut and divide parts) */
        XI64SetLong(&offset, 0, s_StreamAllocationUnit*k);
		XI64ShiftL(&offset, &offset, 9);
		XI64Add (&fullsize, &size, &offset);
		XDEBUG_ASSERT(XI64Equal (&info.st_size, &fullsize));
        XI64Sub(&x_delta, &size, &size0);
	    XI64GetLong (&x_delta, &high, &delta);
        XDEBUG_ASSERT(delta == (s_StreamAllocationUnit<<9));

		XI64SetLong(&offset, 0, s_StreamAllocationUnit * (k));
		XI64ShiftL(&offset, &offset, 9);
		XI64SetLong(&numbytes, 0, 512);
		stat = XTVFS_Seek(srohandle[0], &offset, XFS_SEEK_MODE_SET, &x_delta);
		XDEBUG_ASSERT(XI64Equal( &offset, &x_delta)  && !stat);
		buf[0] = 3141592;
		stat = XTVFS_Read(srohandle[0], (char*)buf, 1024);
/*		stat = XTVFS_Read(srohandle[0], buf, 512);*/
/*		XDEBUG_ERR2_1("StreamExtTest : buf[0] =: %d ", buf[0]);*/
/*		XDEBUG_ASSERT(( buf[0] == k)  && (stat == 512));*/
		XDEBUG_ASSERT(( buf[0] == k)  && (stat == 1024));
		stat = XTVFS_Seek(srohandle[0], 0, XFS_SEEK_MODE_END, 0);
		if(k)
		{
			lba_old = lba;
		}

		i = 0;
        /* Check cut from head.
		Get size of the file before the cut, perform cut from head to the (k+1)'th cluster,
		and check the file size after the cut.
		Pay attention : the XTVFS_Stat returns the size of the real file plus the size
		of the cut or divide parts. In the opposite, XTVFS_GetSize returns the real size */
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Open(fileName, XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &srhandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_GetSize(srhandle[0], &size0);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, ": StreamExtTest : File Size from XTVFS_GetSize before cut: %s ", XI64ToChar(&size));*/
		/* Cut the i'th file from head to offset of (k+1)'th clusters. */
		stat = StreamExtStepCut(i, k+1);
		XDEBUG_ASSERT(stat);
        stat = XTVFS_stat(fileName, &info);
		XDEBUG_ASSERT(!stat);
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, " StreamExtTest : File Size after: %s ", XI64ToChar(&info.st_size));*/
		stat = XTVFS_GetSize(srhandle[0], &size);
		XDEBUG_ASSERT(!stat);
        /* Calculate the full size of the file (include the cut and divide parts) */
        XI64SetLong(&offset, 0, s_StreamAllocationUnit*(k+1));
		XI64ShiftL(&offset, &offset, 9);
		XI64Add (&fullsize, &size, &offset);
		XDEBUG_ASSERT(XI64Equal (&info.st_size, &fullsize));
        XI64Sub(&x_delta, &size0, &size);
	    XI64GetLong (&x_delta, &high, &delta);
        XDEBUG_ASSERT(delta == (s_StreamAllocationUnit<<9));
/*		XDEBUG_LOW_REPORT_0(0U, 0U, 0U, ": StreamExtTest : File Size from XTVFS_GetSize after cut: %s ", XI64ToChar(&size));*/
		stat = XTVFS_Close(srhandle[i]);
		XDEBUG_ASSERT(!stat);

		if(!(k & 63))
		  WaitFreeSpaceTaskEnd("A:");
	} /* End of K loop*/

	/* Close the handles to the files */
	for (i=0 ; i < innerCount; i++)
	{
		stat = XTVFS_Close(srohandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(swhandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	/* Delete the files */
	for (i=0 ; i < innerCount; i++)
	{
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Delete(fileName);
		XDEBUG_ASSERT(!stat);
	}

    /* Give time to XTVFS Task to delete the files (in Phase 3, the deletion action is
	   being done by background task) */
    i = WaitFreeSpaceTaskEnd("A:");
	XDEBUG_ASSERT(i);

	/* Get free disk space, and validate that the free sapce is the same as it was before the test */
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(
			"a:",
			&diskInfo
			);
	XDEBUG_ASSERT(!stat);
	XI64Set(&s_diskfreespace, &diskInfo.diskfreespace);
	XDEBUG_ASSERT(XI64Equal (&s_diskfreespace0, &s_diskfreespace));

	XDEBUG_LOW_REPORT_0(0U, "StreamExtTest finished ");
	return res;
}

/*===========================================================================*/
/**
 @brief  Testing the extent file functionality, by open new stream files,
   allocate "outerCount" number of clusters. The test validates the file size. Then we cut the first
   cluster of the file, and check file size. In the next step, the test assumes that we didn't use
   all the allocated clusters, so we set the correct size of the file, and validate it.  Suitable for all environments.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamExtTest2(void)
/*
  \Description: StreamExtTest2 : Testing the extent file functionality, by open new stream files,
   allocate <outerCount> number of clusters. The test validates the file size. Then we cut the first
   cluster of the file, and check file size. In the next step, the test assumes that we didn't use
   all the allocated clusters, so we set the correct size of the file, and validate it.

   The testing procedure :
   1. Open <innerCount> number of stream files.
   2. Allocate <outerCount> of clusters to all of the <innerCount> files
   3. Get the size of 0.STR. Save it for later refferences, and also check that it is equal to
      the <outerCount> of clusters that were allocated to the file .
   4. Cut the first cluster from file 0.STR
   5. Validate the file size after cut.
   6. Close the file.
   7. Validate that the file size returned by XTVFS_Stat is equal to the size before the cut
   8. Open the file again, get its size and validate it
   9. Suppose that we didn't use all of the allocated blocks, and a 0.5 cluster was left. We want
	   to set the actual size of the file. Remember that the XTVFS_SetSize works with file size
	   that include all the parts that were cut or divided from the file
   10. Get the file size, and check that it is equal to the new size.
   11. Close the files handles
   12. Validate the size of all the files, and then delete them
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StreamExtTest2)
	XTVFSSTATUS		stat;
	int				i, j;
	char			fileName[80];
	XI64			size, size1, size2, size3, size0;
	XULONG			low;
	long			high;
	XTVFSFileStatus info;

    XDEBUG_LOW_REPORT_0(0U, "StreamExtTest2 started ");

/*alignment*/
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	/* Open <innerCount> number of stream files */
	for (i = 0; i < innerCount; i++){
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &swhandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	/* Allocate <outerCount> of clusters to all of the <innerCount> files */
	for(j = 0; j < outerCount; j++){
		i = 0;
		for (; i < innerCount; i++)
		{
			/* Allocate the j'th cluster to the i'th file */
			stat = StreamExtStepWrite(i);
			XDEBUG_ASSERT(stat);
		}
	}
    /* Open file 0.STR in read only mode */
	i = 0;
	sprintf(fileName, "%d.STR",i);
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &srhandle[i]);
	XDEBUG_ASSERT(!stat);
	/* Get the size of 0.STR.
	   Save it for later refferences, and also check that it is equal to the <outerCount> of
	   clusters that were allocated to the file */
	stat = XTVFS_GetSize(srhandle[0], &size0);
	XDEBUG_ASSERT(!stat);
	/* Translate the file size from bytes to sectors */
	XI64ShiftR(&size, &size0, 9);
	XI64GetLong(&size, &high, &low);
	/* Validate  */
	if(low != outerCount * s_StreamAllocationUnit){
	    printf("low = %u != outerCount = %d * s_StreamAllocationUnit = %lu !!!!!", low, outerCount, s_StreamAllocationUnit);
	    XDEBUG_ASSERT(low == outerCount * s_StreamAllocationUnit);
	}
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(XI64Equal(&size0, &info.st_size));

    /* Cut the i'th file from head in offset 1 cluster */
	stat = StreamExtStepCut(i, 1);
	XDEBUG_ASSERT(stat);
	/* Validate the file size after cut */
	stat = XTVFS_GetSize(srhandle[0], &size1);
	XDEBUG_ASSERT(!stat);
	XI64ShiftR(&size1, &size1, 9);
	XI64GetLong(&size1, &high, &low);
	XDEBUG_ASSERT(low == (outerCount - 1) * s_StreamAllocationUnit);
    /* Close the handle to the file */
	stat = XTVFS_Close(srhandle[i]);
	XDEBUG_ASSERT(!stat);
    /* Validate that the file size returned by XTVFS_Stat is equal to the size before the cut */
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(XI64Equal(&size0, &info.st_size));
    /* Open the file again, get its size and validate it */
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR |  XFS_MODE_VFS , 0, &srhandle[i]);
	XDEBUG_ASSERT(!stat);
	for (i = 0; i < innerCount; i++)
	{
		stat = XTVFS_Close(swhandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	stat = XTVFS_GetSize(srhandle[0], &size2);
	XDEBUG_ASSERT(!stat);
	XI64ShiftR(&size2, &size2, 9);
	XDEBUG_ASSERT(XI64Equal(&size1, &size2));
    /* Suppose that we didn't use all of the allocated blocks, and a 0.5 cluster was left. We want
	   to set the actual size of the file. Remember that the XTVFS_SetSize works with file size
	   that include all the parts that were cut or divided from the file */
    XI64GetLong(&size, &high, &low);
	XI64SetLong(&size2, 0, (low - s_StreamAllocationUnit /2));
	XI64ShiftL(&size2, &size2, 9);
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(XI64Equal(&size0, &info.st_size));
	stat = XTVFS_SetSize(srhandle[0], &size2);
	XDEBUG_ASSERT(!stat);
    /* Get the file size, and check that it is equal to the new size. */
	/* Get the file size, include the size of cut or divided parts */
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(XI64Equal(&size2, &info.st_size));
	/* Get the real file size (disk usage size) */
	stat = XTVFS_GetSize(srhandle[0], &size3);
	XDEBUG_ASSERT(!stat);
	XI64ShiftR(&size3, &size3, 9);
	XI64GetLong(&size3, &high, &low);
	/* The real file size is equal to the <outerCouter> number of allocated clusters, minus the
	   1 cut cluster, minus the spare half cluster */
	XDEBUG_ASSERT(low == (outerCount - 1) * s_StreamAllocationUnit - s_StreamAllocationUnit /2);
    /* close the file and check validate again its size */
	stat = XTVFS_Close(srhandle[i]);
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(XI64Equal(&size2, &info.st_size));
	XDEBUG_ASSERT(!stat);
	/* Close the files handles */
	stat = XTVFS_Close(srhandle[0]);
    /* Validate the size of all the files, and then delete them */
	for (i = 0; i < innerCount; i++)
	{
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_stat(fileName, &info);
		if(i){
			XDEBUG_ASSERT(XI64Equal(&size0, &info.st_size));
		}else{
			XDEBUG_ASSERT(XI64Equal(&size2, &info.st_size));
		}
		stat = XTVFS_Delete(fileName);
		XDEBUG_ASSERT(!stat);
	}

	XDEBUG_LOW_REPORT_0(0U, "StreamExtTest2 finished ");
	return !stat;
}

/*===========================================================================*/
/**
 @brief  Test review buffer cut action.  Allocated clusters, cut clusters, allocate
 		more clusters.  Then inquire about the lba of new clusters, check you get
 		the expected answer.  Not for Fusion.
 @return  Always 1
 @ingroup General_Tests
*/
int RbCutTest(void)
/*
  \Description: RbCutTest : Testing the review buffer cut action. The test open new <innerCount>
    number of new (truncated) stream files, and allocate to all of them (64*70) clusters.
	The test continue with one stream file
   The testing procedure :
   1.  Open <innerCount> number of stream files (by internal routine OpenFiles).
   2.  Allocate to all of the files (64*70) clusters (by internal routine WriteFiles).
   3.  Inquire lba of the start of the file. Check that the inquiring doesn't fail.
   4.  Calculate the offset to the 64*n cluster in the file, and get this cluster's lba. Check that
       the lba inquiring doesn't fail.
   5.  Cut from head 32*n clusters.
   6.  Inqire lba of the start of the 64*n cluster in 0.STR file. Check that the inquiring doesn't fail.
   7.  Cut from head 64*n clusters (Actually it will cut additional 32*n from the file, becuase
	   32*n already was cut)
   8.  Allocate additional (64*10) new clusters to all of the opened stream files (by internal routine WriteFiles).
   9.  Inqire lba of the start of the 64*n cluster in 0.STR file. Check that the inquiring doesn't fail.
   10. Close and delete the files.

\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RbCutTest)
	XTVFSSTATUS	stat;
	XI64		offset, numbytes, x_delta;
/*	LBA			lba, lba_old = 0; */
	int			n = 68;
	int         i, j;
	char        fileName[80];

    XDEBUG_LOW_REPORT_0(0U, " RbCutTest started ");
/*alignment*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	for(i = 0; i < MAX_STREAM_NUM; i++)
	  s_control[i] = 0;
	/* Open <innerCount> number of new (truncated) stream files in write mode and read-only mode.
	   Also get cluster size to s_StreamAllocationUnit */
	OpenFiles();
    /* Allocate 64*70 new clusters to all of the opened stream files */
	WriteFiles(64 * 70);
	XI64SetLong(&offset, 0, 0);
	/* Calculate 1 cluster size (bytes) */
	XI64SetLong(&numbytes, 0, s_StreamAllocationUnit * 512);
	/* Inqire lba of the start of the 0.STR file */
	stat = XTVFS_Seek(srohandle[0], &offset, XFS_SEEK_MODE_SET, &x_delta);
	XDEBUG_ASSERT(XI64Equal( &offset, &x_delta)  && !stat);
	stat = XTVFS_Read(srohandle[0],(char*) buf, 512);
	XDEBUG_ASSERT(( buf[0] == 0)  && (stat == 512));
	/* Calculate the offset to the 64*n cluster in the file, and get this cluster's lba */
	XI64SetLong(&offset, 0, s_StreamAllocationUnit * 64 * n);
	XI64ShiftL(&offset, &offset, 9);
	stat = XTVFS_Seek(srohandle[0], &offset, XFS_SEEK_MODE_SET, &x_delta);
	XDEBUG_ASSERT(XI64Equal( &offset, &x_delta)  && !stat);
	stat = XTVFS_Read(srohandle[0], (char*)buf, 512);
	XDEBUG_ASSERT(( buf[0] == 64*n)  && (stat == 512));
	/* Calculate the offset to the 64*n cluster in the file, and get this cluster's lba */
	/* Cut from head 32*n clusters */
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &srhandle[0]);
	XDEBUG_ASSERT(!stat);
	StreamExtStepCut(0, n * 32);
	stat = XTVFS_Seek(srohandle[0], &offset, XFS_SEEK_MODE_SET, &x_delta);
	XDEBUG_ASSERT(XI64Equal( &offset, &x_delta)  && !stat);
	stat = XTVFS_Read(srohandle[0], (char*)buf, 512);
	XDEBUG_ASSERT(( buf[0] == 64*n)  && (stat == 512));

/*XDEBUG_ASSERT(lba - lba_old == 64 * n * 2 * s_StreamAllocationUnit);*/
	/* Cut from head 64*n clusters (Actually it will cut additional 32*n from the file, becuase
	   32*n already was cut) */
	StreamExtStepCut(0, n * 64);
	/* Allocate additional 64*10 new clusters to all of the opened stream files */
	WriteFiles(64 * 10);
	n++;
	XI64SetLong(&offset, 0, s_StreamAllocationUnit * 64 * n);
	XI64ShiftL(&offset, &offset, 9);
	stat = XTVFS_Seek(srohandle[0], &offset, XFS_SEEK_MODE_SET, &x_delta);
	XDEBUG_ASSERT(XI64Equal( &offset, &x_delta)  && !stat);
	stat = XTVFS_Read(srohandle[0], (char*)buf, 512);
	XDEBUG_ASSERT(( buf[0] == 64*n)  && (stat == 512));

/*	XDEBUG_ASSERT(lba - lba_old == 64 * n * 2 * s_StreamAllocationUnit);*/

	/* Close and delete the files */
	stat = XTVFS_Close (srhandle[0]);
	XDEBUG_ASSERT(!stat);
	for (i = 0; i < innerCount; i++){
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Close(swhandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(srohandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Delete (fileName);
		XDEBUG_ASSERT(!stat);
	}

	XDEBUG_LOW_REPORT_0(0U, " RbCutTest finished ");
	return 1;
}

/*---------------------------------------------------------------------------*/
void OpenFiles(void)
/*
  \Description: OpenFiles : Create <innerCount> number of new stream files for the tests.
   The testing procedure :
   1. Open <innerCount> of new (truncated) stream files, named 0.STR, 1.STR .. <innerCount-1>.STR.
      Save the file handle in the swhandle array.
   2. Open the files again in read-only mode. Save the file handle in the srohandle array.
   3. Get cluster size (in sectors), save it in s_StreamAllocationUnit.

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
		stat = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &srohandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	/* Get cluster size (in sectors) */
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
}

/*---------------------------------------------------------------------------*/
void WriteFiles(int n)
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
			XDEBUG_ASSERT(stat);
		}
	}
}

/*---------------------------------------------------------------------------*/
int StreamExtStepWrite(int i)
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
/*	unsigned long	lba; */
	int          k = 0;

	/* Calculate cluster size (bytes) */
	XI64SetLong(&size, 0, s_StreamAllocationUnit);
	XI64ShiftL(&size, &size, 9);
	k = 512 * s_StreamAllocationUnit / BUFFER_SIZE;
	/* Allocate new 1 cluster size to the i'th file */
/*	stat = XTVFS_GetFreeContiguousBlocks (swhandle[i], &size, &lba, 0);*/
	buf[0] = s_control[i]++;
	buf[1] = i;
	for(; k > 0; k--){
	  stat = XTVFS_Write (swhandle[i],(char *) buf, BUFFER_SIZE, 0); 
	  XDEBUG_ASSERT(stat == BUFFER_SIZE);
	}
	return stat == BUFFER_SIZE;
}

/*---------------------------------------------------------------------------*/
int StreamExtStepCut(int i, int j)
/*
  \Description: StreamExtStepCut : Cut the i'th file from head in offset j'th clusters.

  \Parameters: _in_ i : Index to the i'th file.
               _in_ j : Index to the j'th cluster, which is the offset to cut from head.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	stat;
	XULONG		size;

	size = s_StreamAllocationUnit * j;
	stat = XTVFS_CutFromHead(				/* Remove beginning of the file */
				srhandle[i],			/* in, The file handle */
				size					/* in, number of sectors to remove */
				);
	XDEBUG_ASSERT(!stat);
	return 1;
}




