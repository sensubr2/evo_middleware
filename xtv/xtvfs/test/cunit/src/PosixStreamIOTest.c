/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamIOTest.c $    $Revision: 13 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:27 $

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
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xporting.h"
/*#include "Porting.h"*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixStreamIOTest.c", XFS)

#define MAX_STREAM_NUM 3

#define outerCount  5
#define INNER_COUNT  3

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static xtvfsFile     srhandle[MAX_STREAM_NUM];  /*Array to save the read-only files' handles*/
static xtvfsFile     swhandle[MAX_STREAM_NUM];  /*Array to save the write files' handles*/
static int           buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int           *buf;                       /*page aligned*/
static XI64          s_diskfreespace, s_diskfreespace0;
static unsigned long s_StreamAllocationUnit =0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int MultipleStreamIOTest(void);
int StreamIOTest1StepWrite(int i, int j);
int StreamIOTest1StepRead(int i, int j);
static int GeneralStreamIOTest(int innerCount);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
\testscenario MultipleStreamIOTest
Description:  Testing a multiple IO actions in multiple stream files.
   The concept of this test is to create <innerCount> number of files, and to allocate for each
   file <outerCount> number of clusters. For each cluster number between 0 to <outerCount>, the
   test allocates 1 cluster, write dynamic data to it, and then validate the data that was written
   to all the clusters from the beginning of the file to the last allocated cluster (j'th cluster)
   by reading the data and compare it to the data that was written.

   We use a dynamic data ensure that each cluster will have its unique data (a simple function of
   i and j), so the test will be very reliable.

   We also check that the disk free space at the beginning of the test is identical to the disk
   free space in the end of the test (after we delete the files).
*/
/**
 @brief  Do open, write, read, close functions on mulitple files.  Check data written correctly.
 @return  Always 1
 @ingroup General_Tests
*/
int MultipleStreamIOTest(void)
{
	return GeneralStreamIOTest(INNER_COUNT);
}
/**
 @brief  Do simple open, write, read, close functions.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamIOTest(void)
{
	return GeneralStreamIOTest(1);
}
static int GeneralStreamIOTest(int innerCount)
/*
   The testing procedure :
   1. Open <innerCount> number of new (truncated) stream files.
      Open the files again in read-only mode.
   2. Get and save the disk free space.
   3. Do nested loops :
      Outer loop is the cluster index j, inner loop is the file index i
	     a. Allocate the j'th cluster in the i'th file, and write data to it (done by an internal
		    routine StreamIOTest1StepWrite).
		 b. Read the data that was written to clusters 0 to j in the i'th file, and validate
		    that the data is identical to the data that was written (done by an internal routine
            StreamIOTest1StepRead).
   4. Close the 2 handles for each of the files.
   5. Delete all the files.
   6. Check disk free space and validate that its value is identical to the disk free space that
      was measured at the beginning of the test.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MultipleStreamIOTest)
	XTVFSSTATUS			stat;
	int			i, j, k, res = 1;
	char		fileName[80];
	XTVFSSpaceInfo	diskInfo;
	XTVFSFileStatus info;

	XDEBUG_LOW_REPORT_0(0U, "MultipleStreamIOTest started ");

	/* Precondition : alignment	*/
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;

	/* Step 0: Open innerCount number of new (truncated) stream files. Open the files again in read-only mode*/
	for (i = 0; i < innerCount; i++){
		sprintf(fileName, "%d.STR",i,i);
		stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &swhandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Open(fileName, XFS_MODE_READ | XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &srhandle[i]);
		XDEBUG_ASSERT(!stat);
	}

	/* Step 1: Get Stream Cluster size (sectors)	*/
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 8;
	WaitFreeSpaceTaskEnd("A:");

	/*Step 2: Calculates the amount of free disk space and save it	*/
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(				
				"a:",			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				&diskInfo		/* out, free disk space information */
				);
	/* Save disk free space */
	XI64Set(&s_diskfreespace, &diskInfo.diskfreespace);
	XI64Set(&s_diskfreespace0, &diskInfo.diskfreespace);


	/*Step 3: Do 2 level nested loops : the inner loop index i is an index to the i'th file, and the outer
	   loop index j is an index to the j'th cluster in the i'th file */
	for(j = 0; j < outerCount; j++){
		for (i = 0; res && (i < innerCount); i++){

			/* Step 4: Allocate the j'th cluster in the i'th file, and write data to it 
			and check that the free space is equal to the previuse free space + alocated write	*/
			stat = StreamIOTest1StepWrite(i, j);
			XDEBUG_ASSERT(stat);
		}
		WaitFreeSpaceTaskEnd("A:");

		/* Step 5: Read the data that was written to clusters (0 to j) in the i'th file,
		   and validate that the data is identical to the data that was written and check
		   that the read is what was writen 	*/
		for(k = 0; k <= j; k++){
			for (i = 0; res && (i < innerCount); i++){
				stat = StreamIOTest1StepRead(i, k);
				XDEBUG_ASSERT(stat);
			}
		}
		WaitFreeSpaceTaskEnd("A:");
	}
	WaitFreeSpaceTaskEnd("A:");

	/* Step 6: Close the 2 handles for each of the files */
	for (i = 0; i < innerCount; i++){
		stat = XTVFS_Close(swhandle[i]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(srhandle[i]);
		XDEBUG_ASSERT(!stat);
	}

	/* step 7: Claculate the amount of free disk space	*/
	WaitFreeSpaceTaskEnd("A:");
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(				
				"a:",			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				&diskInfo		/* out, free disk space information */
				);

	/* Step 8:  Delete all the files	*/
	for (i = 0; i < innerCount; i++){
		sprintf(fileName, "%d.STR",i,i);
		stat = XTVFS_Delete(fileName);
		XDEBUG_ASSERT(!stat);
	}

	/* Step 9: Validate that after the deletion of the files, the disk free space is returned to the
	    disk free space that was measured at the begining of the test */
	WaitFreeSpaceTaskEnd("A:");
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(				/* Calculates the amount of free disk space */
				"a:",			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				&diskInfo		/* out, free disk space information */
				);
	if(!XI64Equal(&s_diskfreespace0, &diskInfo.diskfreespace)){
	    XDEBUG_ERROR_1(0U, " MultipleStreamIOTest: finished s_diskfreespace0 = %s !=", XI64ToChar(&s_diskfreespace0));
	    XDEBUG_ERROR_1(0U, " MultipleStreamIOTest: finished  &diskInfo.diskfreespace = %s ", XI64ToChar( &diskInfo.diskfreespace));
	    XDEBUG_ASSERT(XI64Equal(&s_diskfreespace0, &diskInfo.diskfreespace));
	}
	XDEBUG_ERROR_1(0U, " MultipleStreamIOTest[%d] finished ", j);
	return res;
}


/*---------------------------------------------------------------------------*/
int StreamIOTest1StepWrite(int i, int j)
/*
  \Description: StreamIOTest1StepWrite : Allocate 2 cluster of disk space to the i'th file, and
    write data to it :
   1. Prepare data to write to the file. The data is dynamic, and depents on i & j.
   2. Allocate additional 1 cluster to the i'th file.
   3. Write the buffer to the new cluster.
   4. Check disk free space, and validate that the decrease in disk free space is equal to the
	   1 new cluster that we allocated.

  \Parameters: _in_ i : inner loop index, actually index to the i'th file
               _in_ j : outer loop index, actually is an index to the next allocated cluster.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	XI64				size, delta;
	int k = 0;
	XTVFSSpaceInfo	diskInfo;

    /* Prepare dynamic data to write to file */
	while(k < 128){
		buf[k++] = i;
		buf[k++] = j;
	}
	/* Calculate 1 stream cluster size (bytes) */
	XI64SetLong(&size, 0, 2 * s_StreamAllocationUnit);
	XI64ShiftL(&size, &size,9);
    /* Allocate 1 additional free cluster to the i'th file */
	/* Write the buffer data (1 time) to the new cluster */
	for(k = 0; k < s_StreamAllocationUnit; k+=4){
	  stat = XTVFS_Write (swhandle[i],(char *) buf, 4096, 0);
	  XDEBUG_ASSERT(stat == 4096);
	}
	/* Check disk free space, and validate that the decrease in disk free space is equal to the
	   1 new cluster that we allocated to the i'th file */
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace(				/* Calculates the amount of free disk space */
				"a:",			/* in, The name of the drive to be checked for free disk space, i.e "A:" */
				&diskInfo		/* out, free disk space information */
				);
	XDEBUG_ASSERT(!stat);
	XI64Sub(&delta, &s_diskfreespace, &diskInfo.diskfreespace);
	XDEBUG_ASSERT(XI64Equal(&delta, &size));         
	XI64Set(&s_diskfreespace, &diskInfo.diskfreespace);
	return !stat;
}

/*---------------------------------------------------------------------------*/
int StreamIOTest1StepRead(int i, int j)
/*
  \Description: StreamIOTest1StepRead : Read data from the 2j'th and 2j+1 cluster in the i'th file, and
    validate that it is the data that was written.
   1. Calculate the offset (in bytes) of the j'th cluster from the begining of the file.
   2. Use the offset to get the lba start address of the j'th cluster in the file.
   3. Use the lba to read the first sector of the j'th cluster from the i'th file.
   4. Validate the data which was read (to the known data that was written).

  \Parameters: _in_ i : inner loop index, actually index to the i'th file
               _in_ j : outer loop index, actually is an index to the j'th cluster in the file.
  \Returns: 1 on succes.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StreamIOTest1StepRead)
	XTVFSSTATUS			stat;
	XI64				size, offset;
	int k = 0;

	/* Calculate the offset (in bytes) of the j'th cluster from the begining of the file.
	   Use this offset in XTVFS_GetContiguousAllocatedBlocks to get the lba start address of
	   the j'th cluster in the file */
	XI64SetLong(&offset, 0, s_StreamAllocationUnit * j * 2);
	XI64ShiftL(&offset, &offset, 9);
	XI64SetLong(&size, 0, s_StreamAllocationUnit * 2);
	XI64ShiftL(&size, &size, 9);
	stat = XTVFS_Seek (srhandle[i],&offset, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (srhandle[i],(char *) buf, 4096);

	if(stat != 4096){
	  XDEBUG_ASSERT((!stat) || ((stat == XTVFS_E_EOF) ));
	  return 0;
	}
	/* Validate the data is exactly the same data that was written */
	for(;k < 128; k += 2){
	  if((buf[k] != i) || (buf[k+1] != j)){
			XDEBUG_ERROR_6(0U, " StreamIOTest1StepRead: (buf[%d] = %d != %d) || (buf[%d] = %d != %d)",
				k, buf[k], i, k+1, buf[k+1], j);
		XDEBUG_ASSERT((buf[k] == i) && (buf[k+1] == j));
		return 0;
	  }
	}
	return 1;
}


