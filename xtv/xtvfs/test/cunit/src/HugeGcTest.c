/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: HugeGcTest.c
  Author: szak
  Date: Jan 2004
  Description: 
   We are testing the Garbage Collection System - that helps us to delete 
   files or parts of files.  These tests write very large files, as big as 12GB.
   Parts of the file are deleted with the function XTVFS_FreeRange.
   Then we check if the size of the file/extent file is as expected.

  Includes the following tests:

  HugeGcTest - looks at DiskFreeSpace to make sure reports accurately
  HugeGcTest2 - like above but covers extent 1 to 6.

	HugeGcTableTest(originalSize, truncateSize) - does false reclaim.  This 
	 checks the size of the Extent table instead of the file size.
 
  Gc3Test 			- HugeGcTableTest(3, 1);
  HugeGcTableTest2  - HugeGcTableTest(4096, 4090);
  HugeGcTableTest3  - HugeGcTableTest(8192, 4090);
  HugeGcTableTest31 - HugeGcTableTest(8192, 8180);

  	HugeCutTest(originalSize, cutSize) - make file, cut some part, check extent file size
	also looks at size of the Extent Table.  Uses XTVFS_FreeRange.

  Cut2test 		- HugeCutTest(3, 1); & then does open, Free_Range, close, delete
  HugeCutTest2  - HugeCutTest(4098, 4096);
  HugeCutTest3  - HugeCutTest(8196, 4096);
  HugeCutTest31 - HugeCutTest(8196, 8193);
  
  HugeCutCheckTest - write to file, cut some, write some more, make sure can read it

  False reclaim means I free a set of clusters that was already freed before.

  !!!!Can someone please write better comments to explain these tests !!!!
   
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
#include "msd_internal.h"
#include "UnitTestUtil.h"

#ifdef FUSION
#include <unistd.h>
#else
#include "xtvfstask.h"
#endif

#undef DECLARE_TEST
#define DECLARE_TEST(a) int a(void);
#include "xtvfs_tests_all.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("HugeGcTest.c", XFS)

#define MAX_STREAM_NUM 3
#define outerCount  4090
#define BUFFER_SIZE  (2048)
#define BUFFER_COUNT (BUFFER_SIZE / 4)
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

static const int s_CheckPoint = 4089;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static xtvfsFile     swhandle[MAX_STREAM_NUM], srhandle;
static unsigned long s_StreamAllocationUnit =0;
static int              buf1[BUFFER_COUNT * 2];                  
static int              *buf;                  
static int			s_cluster2offset[2] = {0};
static XI64			s_CurNumbytes, s_CutBytes;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int StreamExtStepWrite(int i);
static void OpenFiles(void);
static void WriteFiles(int n);
static void PrepareFiles(int n);
static void StepCheck(int cluster2Offset, int shouldBe);
static int CheckExtentFileSizeGC(int originalSize, int truncateSize);
static int CheckExtentFileSizeTruncate(int truncateSize);
static int CheckExtentFileSizeCut(int originalSize, int cutSize);
static void DeleteFiles(void);
static int HugeGcTableTest(int originalSize, int truncateSize);
static void CutBytes(XI64 *pcutButes);
static void Cut(int cutSize);
static void CloseFiles(void);
static int HugeCutTest(int originalSize, int cutSize);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/**
 @brief   Testing the GC starting at the end of one extent table while recording
 		  is at the beginning of the other extent table. Check file size
 		  and disk free amount.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*===========================================================================*/
int HugeGcTest(void)
/* The testing procedure :
   1. Open 2 new (truncated) stream files in write mode.
	   Also get cluster size to s_StreamAllocationUnit 
	   (done by internal routine OpenFiles).
   2. Allocate outerCount = 4090 x 2 new clusters to all of the opened
   	stream files so that almost fill the first extent table(done by 
   	internal routine WriteFiles).
   3. Repeaet this step 2 times :
       a. allocate 2 x 2 clusters more
	   b. allocate 2 clusters more.
	   c. GC 2 x 2 clusters allocated in step a.
   4. Close and delete all the files.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HugeGcTest)
	XTVFSSTATUS		  stat;
	int			    i, j;
	XI64			curOffset, curNumbytes, totalOffset, size_before, size_after,
					totalNumbytes, start_total_offset, max_offset, free_space, delta;
	xtvfsFile     		handle;
	
	XTVFSSpaceInfo 	part_info;
    XDEBUG_LOW_REPORT_0(0U, " StreamExtTest started ");

	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;

	DeleteFiles();
#ifndef FUSION
	XTVFS_TASK_AccelerateDeletionTask();
#endif
	/* 
    	1. Allocate outerCount = 4090 x 2 new clusters to both opened
   			stream files so that almost fill the first extent table 
   	*/
	PrepareFiles(outerCount);
	CloseFiles();

	/* 
		2. Open 2 new (truncated) stream files in write mode.
			Also get cluster size to s_StreamAllocationUnit 
	*/
	OpenFiles();
	/* we are going to GC starting from current file size. Save it */
	stat = XTVFS_GetSize(swhandle[0], &totalOffset);
	start_total_offset = totalOffset;
	for(i = 0; i < 2; i++){
		/* we are going to GC starting from current file size. Save it */
		stat = XTVFS_GetMaxOffset(swhandle[0], &curOffset);
		/* 
			a. allocate 2 x 2 clusters more 
		*/
		WriteFiles(2);
		/* Save the current file size as GC end */
		stat = XTVFS_GetMaxOffset(swhandle[0], &max_offset);
		XI64Sub(&totalNumbytes, &max_offset, &totalOffset);
		if(!i){	/* for the first GC */
			curNumbytes = totalNumbytes;
		}
		/* 
			b. allocate 2 clusters more 
		*/ 
		WriteFiles(1);
		/* 
			GC 2 x 2 clusters allocated in step a.
		*/
	}

	/* repeated GC */
	stat = XTVFS_DiskFreeSpace("A:", &part_info);
	XDEBUG_ASSERT(!stat);
	free_space = part_info.diskfreespace;
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |	XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_before);
	XI64SetLong(&curNumbytes,0,0);  /* repeated GC indicator. Real value should be calculated by XTVFs */
	XI64Sub(&totalNumbytes, &max_offset, &start_total_offset);
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &start_total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_after);
	XI64Sub(&delta, &size_before, &size_after);
	printf(" \n size_before = %s", XI64ToChar(&size_before));
	printf(" size_after = %s", XI64ToChar(&size_after));
	printf(" delta = %s", XI64ToChar(&delta));
	printf(" totalNumbytes = %s", XI64ToChar(&totalNumbytes));
	XDEBUG_ASSERT(XI64Equal(&delta, &totalNumbytes));
	XTVFS_Close(handle);
	stat = XTVFS_DiskFreeSpace("A:", &part_info);
	XDEBUG_ASSERT(!stat);
	XI64Sub(&delta, &part_info.diskfreespace, &free_space);
	XDEBUG_ASSERT(XI64Equal(&delta, &totalNumbytes));
	/* Close the handles and delete the files */
	CloseFiles();
   	DeleteFiles();
	return 1;
}


/*---------------------------------------------------------------------------*/
static void OpenFiles(void)
/*
  \Description: OpenFiles : Create 2 new stream files for the tests.
   The testing procedure :
   1. Open 2 new (truncated) stream files, named 0.STR, 1.STR 
      Save the file handle in the swhandle array.
   2. Get cluster size (in sectors), save it in s_StreamAllocationUnit.

  \Parameters: None.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	int             i;
	char            fileName[16];
	XTVFSSTATUS	    stat;
	XTVFSFileStatus info;

	/* Open 2 new (truncated) stream files, named 0.STR, 1.STR */
	for (i = 0; i < 2; i++){
		sprintf(fileName, "%d.STR",i);
		stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS , 0, &swhandle[i]);
		XDEBUG_ASSERT(!stat);
	}
	stat = XTVFS_Open("0.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &srhandle);
	XDEBUG_ASSERT(!stat);
	/* Get cluster size (in sectors) */
	XTVFS_stat(fileName, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
}

static void CloseFiles(void)
{
	XTVFS_Close(swhandle[0]);
	XTVFS_Close(swhandle[1]);
	XTVFS_Close(srhandle);		
}

static void DeleteFiles(void)
{
	XTVFS_Delete("0.STR");
	XTVFS_Delete("1.STR");
}

/*---------------------------------------------------------------------------*/
static void WriteFiles(int n)
/*
  \Description: WriteFiles : Allocate n x 2 new clusters to all of the opened stream files.
   1. Nested loops : the outer loop in the cluster number pair to allocate 
   2. The inner loop is index to the i'th files .

  \Parameters: _in_ n : The wanted size of the files (pairs of clusters).
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	 stat;
	int          i;   /* Loop index to the i'th file (out of 2 files)*/
	int          j;   /* Loop index to the j'th cluster pair.*/
	XI64		zero, offset;

	for(j = 0; j < n; j++){
		for (i = 0; i < 2; i++){
			/* Allocate the j'th new cluster pair to the i'th stream file */
			stat = StreamExtStepWrite(i);
			XDEBUG_ASSERT(!stat);
		}
	}
	
	XI64SetLong(&zero, 0, 0);
	XI64SetLong(&offset, 0, 1024);
	XI64Sub(&offset, &zero, &offset);
	stat = XTVFS_Seek(srhandle, &offset,XFS_SEEK_MODE_END, 0);	
	XDEBUG_ASSERT(!stat);
	XTVFS_Read(srhandle, (char*)buf, 512);
	
}

/*---------------------------------------------------------------------------*/

static void PrepareFileBytes(XI64 		*pnumBytes)
{
	int         numclusters;   
	XI64 		numsectors, maxOffset;
	XLONG 		high;
	XULONG 		low;
	OpenFiles();
	printf("\n PrepareFiles: numbytes = %s", XI64ToChar(pnumBytes));
	XTVFS_GetMaxOffset(swhandle[0], &maxOffset);
	printf("\n PrepareFiles:  maxOffset = %s", XI64ToChar(&maxOffset));
	if(XI64GR(&maxOffset, pnumBytes)){
		printf("\n PrepareFiles:setting  maxOffset to = %s", XI64ToChar(pnumBytes));
		XTVFS_SetMaxOffset(swhandle[0], pnumBytes);
	} else if(XI64GR(pnumBytes, &maxOffset)){
		XI64Sub(&maxOffset,pnumBytes,&maxOffset);
		XI64ShiftR(&numsectors, &maxOffset, 9);
		XI64GetLong(&numsectors, &high, &low);
		numclusters = low / 6016;
		printf("\n PrepareFiles: writing additional %d clusters", numclusters);
		WriteFiles(numclusters);
	}
}


static void PrepareFiles(int n)
/*
  \Description:  Allocate n x 2 new clusters to all of the opened stream files.
   1. Nested loops : the outer loop in the cluster number pair to allocate 
   2. The inner loop is index to the i'th files .

  \Parameters: _in_ n : The wanted size of the files (clusters).
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XI64 		numbytes, numsectors;

	/* 
		1. Open 2 new (truncated) stream files in write mode.
			Also get cluster size to s_StreamAllocationUnit 
	*/
	XI64SetLong(&numsectors,0, n * 6016);
	XI64ShiftL(&numbytes, &numsectors, 9);
	PrepareFileBytes(&numbytes);
}

/*---------------------------------------------------------------------------*/
static int StreamExtStepWrite(int i)
/*
  \Description: StreamExtStepWrite : Allocate new cluster pair to the i'th stream file.

  \Parameters: _in_ i : Index to the i'th file.
  \Returns: 0 on success, other on failure.
\*---------------------------------------------------------------------------*/
{
	int            	stat;
	XI64	       	size, offset;

	*buf = s_cluster2offset[i]++;
	/*seek on 2 clusters - 2 sectors after EOF and write 2 sectors */	
	XI64SetLong(&size, 0, (s_StreamAllocationUnit - 1) * 1024);
	stat = XTVFS_Seek(swhandle[i], &size,XFS_SEEK_MODE_END , &offset);
	stat = XTVFS_Write (swhandle[i],(char *) buf, 1024, 0); 
	XDEBUG_ASSERT(stat == 1024);
	XTVFS_Flush(swhandle[i]);

	return (stat != 1024);
}


/*---------------------------------------------------------------------------*/
static int StepRead(int cluster2Offset)
/*
  \Description: StepRead : check cluster pair.

  \Parameters: _in_ cluster2Offset : The read offset in pairs of cluster.
  \Returns: the first integer read.
\*---------------------------------------------------------------------------*/
{
  	int            	stat;
	XI64	       	offset;

	XI64SetLong(&offset, 0, ((cluster2Offset + 1)*s_StreamAllocationUnit - 1) );
	XI64ShiftL(&offset, &offset, 10);
	printf ("\n cluster2Offset = %d, offset = %s \n ", cluster2Offset, XI64ToChar(&offset));
	stat = XTVFS_Seek(srhandle, &offset,XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read(srhandle,(char *) buf, 512); 
	XDEBUG_ASSERT(stat == 512);
	return buf[0];
}

/*---------------------------------------------------------------------------*/
static void StepCheck(int cluster2Offset, int shouldBe)
/*
  \Description: StepRead : read cluster pair.

  \Parameters: _in_ cluster2Offset : The read offset in pairs of cluster.
  \Returns: the first integer read.
\*---------------------------------------------------------------------------*/
{
	int res;
	res = StepRead(cluster2Offset);
	if(res != shouldBe){
		printf("\n res=%d != shouldBe=%d \n", res, shouldBe);
		XDEBUG_ASSERT(res == shouldBe);
	}
}

/*===========================================================================*/
static int HugeGcTableTest(int originalSize, int truncateSize)
/*
  \Description: HugeGcTest : Testing the GC starting at the end of one extent
  	table while recording is at the beginning of the other extent table
   The testing procedure :
   1. fill the first extent table and the beginning of the second(2 extents)(done by 
   	internal routine WriteFiles).
   2.	GC region [truncateSize x 2 clusters, EOF] 
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HugeGcTest)
	int 			check_point = truncateSize - 1;
	XTVFSSTATUS		  stat;
	XI64			curOffset, curNumbytes, size_before,
					totalNumbytes, start_total_offset, min_offset, delta;
	xtvfsFile     		handle;
	
    XDEBUG_LOW_REPORT_2(0U, " HugeGcTableTest started originalSize = %d, truncateSize = %d",
						originalSize, truncateSize);

/* Fusion needs aligned write buffer */
	buf = (int*)XtvfsUnitGetSectorAllignedBuffer();

    /*    
    	1. fill the first extent table and the beginning of the second(2 extents)
    		(done by internal routine WriteFiles).
   	*/
   	DeleteFiles();
	PrepareFiles(originalSize);
	CloseFiles();

	printf("\n	2.	 GC region [truncateSize x 2 clusters, EOF] ");
	
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |	XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_before);
	XI64SetLong(&curOffset,0,truncateSize * s_StreamAllocationUnit);
	XI64ShiftL(&curOffset,&curOffset,10);
	start_total_offset = curOffset;
	XI64Sub(&totalNumbytes, &size_before, &start_total_offset);
	XI64SetLong(&delta, 0,s_StreamAllocationUnit * 1024);
	curNumbytes = totalNumbytes;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &start_total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	CheckExtentFileSizeGC(originalSize, truncateSize);

	/* false reclaim */
	XI64SetLong(&curNumbytes,0,0);
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &start_total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);

	printf("\n  3. Truncate till truncateSize x 2 clusters ");
	stat = XTVFS_SetMaxOffset(handle, &curOffset);
	CheckExtentFileSizeTruncate(truncateSize);

	/* false reclaim */
	XI64SetLong(&curNumbytes,0,0);
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &start_total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);

	
	printf("\n  Append 12 clusters ");
	PrepareFiles(originalSize);

	XDEBUG_ASSERT(!stat);
	stat =XTVFS_GetMinOffset(srhandle, &min_offset);
	printf("\n min_offset = %s", XI64ToChar(&min_offset));
	XDEBUG_ASSERT(XI64Equal0(&min_offset));
	StepCheck(0, 0);
	StepCheck(check_point, check_point); /* last before truncate */
	StepCheck(truncateSize, originalSize);				/* first append */	
	StepCheck(originalSize - 1, 2 * originalSize - truncateSize - 1);				/* the last */
	CloseFiles();
   	DeleteFiles();
	return 1;
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeGcTableTest(4096, 4090).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeGcTableTest2(void)
/* The testing procedure :
   1. fill the first extent table and the beginning of the second(2 extents)(done by 
   	internal routine WriteFiles).
   2.	GC region [4090 x 2 clusters, EOF] 
\*---------------------------------------------------------------------------*/
{
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	return HugeGcTableTest(4096, 4090);
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeGcTableTest(8192, 4090).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeGcTableTest3(void)
/*!<
  \Description: HugeGcTest : Testing the GC starting at the end of one extent
  	table while recording is at the beginning of the other extent table
   The testing procedure :
   1. fill the first 2 extent tables and the beginning of the third(2 extents)(done by 
   	internal routine WriteFiles).
   2.	GC region [4090 x 2 clusters, EOF] 
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	return HugeGcTableTest(8192, 4090);
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeGcTableTest(8192, 8180).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeGcTableTest31(void)
/*---------------------------------------------------------------------------*/
{
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	return HugeGcTableTest(8192, 8180);
}

static void Check(int cutSize)
{
	XTVFSSTATUS	stat;
	XI64 		min_offset;
	xtvfsFile   rhandle;
	stat = XTVFS_Open("0.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
	XDEBUG_ASSERT(!stat);
	stat =XTVFS_GetMinOffset(rhandle, &min_offset);
	printf("\n min_offset = %s", XI64ToChar(&min_offset));
	printf("\n s_CurNumbytes = %s", XI64ToChar(&s_CurNumbytes));
	XDEBUG_ASSERT(XI64Equal(&min_offset, &s_CurNumbytes));
	StepCheck(cutSize, cutSize);
	StepCheck(cutSize + 1, cutSize + 1);
	stat = XTVFS_Close(rhandle);		
}

static void CutBytes(XI64 *pcutButes)
{
	XDEBUG_DEFINE_FUNC(CutBytes)
	XTVFSSTATUS		  stat;
	XI64			curOffset, size_before,
					totalNumbytes, total_offset;
	xtvfsFile     		handle;
	
    XDEBUG_LOW_REPORT_1(0U, " started *pcutButes=%s", 
						XI64ToChar(pcutButes));
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |	XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_before);
	curOffset = s_CutBytes;
	totalNumbytes = *pcutButes;
	XI64SetLong(&total_offset, 0, 0);
	XI64Sub(&s_CurNumbytes, pcutButes, &s_CutBytes); 
	stat = XTVFS_FreeRange(handle, &curOffset, &s_CurNumbytes, &total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
	s_CutBytes  = *pcutButes;
	WaitFreeSpaceTaskEnd("A:");
}

/* Cut cutSize clusters */
static void Cut(int cutSize)
{
	XDEBUG_DEFINE_FUNC(Cut)
	
    XDEBUG_LOW_REPORT_1(0U, " started  cutSize=%d", cutSize);
	XI64SetLong(&s_CurNumbytes,0, cutSize * s_StreamAllocationUnit);
	XI64ShiftL(&s_CurNumbytes, &s_CurNumbytes,9);
	CutBytes(&s_CurNumbytes);
}

/*===========================================================================*/
static int HugeCutTest(int originalSize, int cutSize)
/*
  \Description: HugeGcTest : Testing the GC starting at the end of one extent
  	table while recording is at the beginning of the other extent table
   The testing procedure :
   1. fill the first extent table and the beginning of the second(6 extents)(done by 
   	internal routine WriteFiles).
   2.	Cut 4096 x 2 clusters 
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HugeCutTest)
    XDEBUG_LOW_REPORT_2(0U, " HugeCutTest started originalSize=%d, cutSize=%d", 
						originalSize, cutSize);

/* Fusion needs aligned write buffer */
	buf = (int*)XtvfsUnitGetSectorAllignedBuffer();
	XI64SetLong(&s_CutBytes, 0, 0);

    /*    
    	1. fill the first extent table and the beginning of the second(6 extents)
    		(done by internal routine WriteFiles).
   	*/
   	DeleteFiles();
	PrepareFiles(originalSize);
	/*
		2.	 Cut cutSize clusters 
	*/
	Cut(2 * cutSize);
	CheckExtentFileSizeCut(originalSize, cutSize);
	Check(cutSize);
	CloseFiles();
	return 1;
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeCutTest(4098, 4096).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeCutTest2(void)
/*
  \Description: HugeGcTest : Testing the GC starting at the end of one extent
  	table while recording is at the beginning of the other extent table
   The testing procedure :
   1. fill the first extent table and the beginning of the second(6 extents)(done by 
   	internal routine WriteFiles).
   2.	Cut 4096 x 2 clusters 
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	int ret;
		s_cluster2offset[0] = s_cluster2offset[1] = 0;
	ret =  HugeCutTest(4098, 4096);	
   	DeleteFiles();
	return ret;
}

/*===========================================================================*/
/**
 @brief   write to file, cut some, write some more, make sure can read it
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeCutCheckTest(void)
/* The testing procedure :
   1.  Open write and read file
   2.  "Write" 42069888 sectors, moving read pointer to EOF
   3.  GC 13394778536 byte
   4.  Write till 68143232 sectors offset, moving read pointer to EOF
   5.  GC till 26747267412 byte
   6.  Write till 65606621696 bytes, moving read pointer to EOF
   7.  Read with offset 39545478144 bytes
   8.  GC till 32200094236 byte
 \*---------------------------------------------------------------------------*/
{
	int ret = 1;
	XI64 write_size1, cut_size1, cut_size3, offset;
	int cluster_pairs2write;
	XTVFSSTATUS		  stat;
	
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	XI64SetLong(&s_CutBytes,0, 0);
/* Fusion needs aligned write buffer */
	buf = (int*)XtvfsUnitGetSectorAllignedBuffer();
	/* 
	1.	Open write and read file
	2.	"Write" 42069888 sectors, moving read pointer to EOF
	*/
	DeleteFiles();
	WaitFreeSpaceTaskEnd("A:");
	XI64SetLong(&write_size1, 0, 42069888);
	XI64ShiftL(&write_size1, &write_size1, 9);
	PrepareFileBytes(&write_size1);
	
	printf("\n	2.	 Cut 13394778536 = 0x31E6419A8 byte ");
	XI64SetLong(&cut_size1, 0x3, 0x1E6419A8);
	CutBytes(&cut_size1);
	
	printf("\n 4.	Write till 68143232 sectors offset, moving read pointer to EOF ");
	cluster_pairs2write = (68143232/6016) - (42069888/6016) ;
	WriteFiles(cluster_pairs2write);
	
	printf("\n 5.	Write till 65606621696 bytes, moving read pointer to EOF");
	cluster_pairs2write = (65606621696/(512 * 6016)) - (68143232/6016);
	WriteFiles(cluster_pairs2write);

	printf("\n 6.	Read with offset 4349 *2 clusters = 13395755008 = 0x31E730000 bytes");
	StepCheck(4349, 4349);
	printf("\n 6.5	Read with offset 4348 *2 clusters = 13392674816 = 0x31E440000 bytes");
	StepCheck(4348, 4348);
	printf("\n 7.	Read with offset 39545478144 = 0x935181C00 bytes");
	XI64SetLong(&offset, 0x9,  0x35181C00);
	stat = XTVFS_Seek(srhandle, &offset,XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read(srhandle,(char *) buf, 512); 
	XDEBUG_ASSERT(stat == 512);

	printf("\n 8. GC till 32200094236 = 0x77F46721C byte");
	XI64SetLong(&cut_size3, 0x7, 0x7F46721C);
	CutBytes(&cut_size3);

	CloseFiles();	
	DeleteFiles();
	return ret;
}


/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeCutTest(8196, 4096).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeCutTest3(void)
/*---------------------------------------------------------------------------*/
{
	int ret;
		s_cluster2offset[0] = s_cluster2offset[1] = 0;
	ret = HugeCutTest(8196, 4096);
   	DeleteFiles();
	return ret;
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeCutTest(8196, 8193).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeCutTest31(void)
/*---------------------------------------------------------------------------*/
{
	int ret;
		s_cluster2offset[0] = s_cluster2offset[1] = 0;
	ret = HugeCutTest(8196, 8193);
   	DeleteFiles();
	return ret;
}
/**
 @brief   Testing the GC starting at the end of first extent
  	table while recording is at the beginning of the third extent table 
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int HugeGcTest2(void)
/* The testing procedure :
	  1. fill the 2 first extent tables and the beginning of the 3rd(6 extents)(done by 
	   internal routine WriteFiles).
	  2.   Cut 4094 x 2 clusters starting from the cluster 2 
	 \Parameters: None.
	 \Returns: Always 1.
   \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(HugeCutTest)
	int 			originalSize = 8196, gc_start = 4090, gc_end = 8194;	
	XTVFSSTATUS		 stat;
	XI64 		   curOffset, curNumbytes, size_before,
				   totalNumbytes, total_offset, min_offset;
	xtvfsFile		   handle, rhandle;

	XDEBUG_LOW_REPORT_0(0U, " HugeGcTest2 started");

	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	/* Fusion needs aligned write buffer */
	buf = (int*)XtvfsUnitGetSectorAllignedBuffer();

	/*	 
	   1. fill the first extent table and the beginning of the second(6 extents)
		   (done by internal routine WriteFiles).
	*/
	DeleteFiles();
	PrepareFiles(originalSize);
	/*
	   2.	Cut 4096 x 2 clusters 
	*/
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_before);
	XI64SetLong(&curOffset,0, gc_start * s_StreamAllocationUnit);
	XI64ShiftL(&curOffset, &curOffset,10);
	XI64SetLong(&curNumbytes,0, (gc_end - gc_start) * s_StreamAllocationUnit);
	XI64ShiftL(&curNumbytes, &curNumbytes,10);
	totalNumbytes = curNumbytes;
	total_offset = curOffset;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);


	stat = XTVFS_Open("0.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
	XDEBUG_ASSERT(!stat);
	stat =XTVFS_GetMinOffset(rhandle, &min_offset);
	printf("\n min_offset = %s", XI64ToChar(&min_offset));
	XDEBUG_ASSERT(XI64Equal0(&min_offset));
	StepCheck(gc_start - 1, gc_start - 1);
	StepCheck(gc_end , gc_end );
	CloseFiles();
	stat = XTVFS_Close(rhandle);	   
	return 1;
}
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeCutTest(3, 1).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/

/*===========================================================================*/
int Cut2Test(void)
/*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		  stat;
	XI64			curOffset, curNumbytes, size_before,
					totalNumbytes, total_offset;
	xtvfsFile     		handle;
	
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	HugeCutTest(3, 1);
	
	stat = XTVFS_Open("0.STR", XFS_MODE_RDWR |	XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_GetSize(handle, &size_before);
	XI64SetLong(&curOffset,0,0);
	XI64SetLong(&curNumbytes,0,  0);
	XI64SetLong(&totalNumbytes, 0, s_StreamAllocationUnit * 1024);
	total_offset = curOffset;
	stat = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &total_offset, &totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
   	DeleteFiles();
	return 1;
}

/*===========================================================================*/
/**
 @brief   Check the extent table size after garbage collection, calls 
 			HugeGcTableTest(3, 1).
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
int Gc3Test(void)
/*
  \Description: HugeGcTest : Testing the GC starting at the end of one extent
  	table while recording is at the beginning of the other extent table
   The testing procedure :
   1. fill the 2 first extent tables and the beginning of the 3rd(6 extents)(done by 
   	internal routine WriteFiles).
   2.	Cut 4096 x 2 clusters 
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	s_cluster2offset[0] = s_cluster2offset[1] = 0;
	HugeGcTableTest(3, 1);
	return 1;
}

static int CheckExtentFileSize(int sizeShouldBe)
{
	XTVFSFileStatus info;
	int ret;
	long high;
	unsigned long low;
	
	XTVFS_stat("0.EXN", &info);
	XI64GetLong(&info.st_size, &high, &low);
	ret = ( low == sizeShouldBe );
	return 1;
}
#define TABLE_SIZE1 4095
#define TABLE_SIZE 	4096

static int CheckExtentFileSizeGC(int originalSize, int truncateSize)
{
	int size_should_be, size2truncate, original_tables, truncated_tables;
	original_tables = (originalSize + TABLE_SIZE1 - 1) / TABLE_SIZE1;
	truncated_tables = (truncateSize + TABLE_SIZE1 - 1)/ TABLE_SIZE1;
	size2truncate = (original_tables - truncated_tables);
	if(size2truncate > 0)size2truncate--;
	size_should_be = (originalSize + original_tables) * EXTENT_SIZE - size2truncate * TABLE_SIZE;
	return CheckExtentFileSize(size_should_be);
}

static int CheckExtentFileSizeTruncate(int truncateSize)
{
	int size_should_be, truncated_tables;
	truncated_tables = (truncateSize + TABLE_SIZE1 - 1)/ TABLE_SIZE1;
	size_should_be = (truncateSize + truncated_tables) * EXTENT_SIZE;
	return CheckExtentFileSize(size_should_be);
}

static int CheckExtentFileSizeCut(int originalSize, int cutSize)
{
	int size_should_be, original_tables, cuted_tables;
	original_tables = (originalSize + TABLE_SIZE1 - 1) / TABLE_SIZE1;
	cuted_tables = cutSize / TABLE_SIZE1;
	size_should_be = (originalSize + original_tables) * EXTENT_SIZE - cuted_tables * TABLE_SIZE;
	return CheckExtentFileSize(size_should_be);
}



