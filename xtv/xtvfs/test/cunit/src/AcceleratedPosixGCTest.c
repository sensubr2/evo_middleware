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

/*!
 feature Xtvfs_tests
 testtopic Garbage_Collection
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>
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
XDEBUG_DEFINE_FILE("AcceleratedPosixGCTest.c", XFS)

#define LOOPS_COUNT 30
#define FILES_COUNT  2

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    size;
static unsigned long	s_StreamAllocationUnit =0;
static int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static xtvfsFile		handle[FILES_COUNT], rhandle[FILES_COUNT];
static 	XTVFSFileStatus info;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int AcceleratedGCTest(void);
static int GCTestInit(void);
void PosixRoundHole(
			   unsigned long secpalloc, 
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes,
			   XI64*		roundedEnd,
			   int			offsetRoundDirection,
			   int			endRoundDirection
	);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
static int GCTestInit(void)
/*!<
  \Description: GCTestInit : Initialize the test :
   1. Open (FILES_COUNT-1) new (truncated) stream files (named 0.STR, 1.STR, .. (FILES_COUNT-2).STR).
   2. For each file allocate (LOOPS_COUNT+1) clusters, and save the lba of start of each cluster
      of the file (in the lba array, lba[x][y], x - file index, y - cluster index).
   3. Close the files.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	unsigned long	i, j, k;
	char			name[16];
	int				write_size;

	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	XTVFS_stat(name, &info);
	write_size = info.st_blksize * 4;
	s_StreamAllocationUnit = info.st_blksize >> 9;
	XI64SetLong(&size, 0, info.st_blksize);
	buf = XtvfsUnitGetSectorAllignedBuffer();
	for(j = 0; j < (LOOPS_COUNT + 1); j++){
		buf[1] = j;
		for(k = 0; k < FILES_COUNT; k++){
			buf[0] = k;
				/* write 4 clusters */
			stat = XTVFS_Write (handle[k],(char *) buf, write_size, 0);
			assert(stat == write_size);
		}
	}
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
	}
	return 1;
}
static int CheckWrongParameters(void)
{
	XI64			cur_offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;
	XTVFSSTATUS		stat;

	/* negative offset */
	XI64SetLong(&cur_offset, 0, 0);	
	XI64SetLong(&cur_numbytes, 0,	s_StreamAllocationUnit << 9);
	XI64Sub(&cur_offset, &cur_offset, &cur_numbytes);
	total_offset	= cur_offset;
	total_numbytes	= cur_numbytes;
	stat = XTVFS_FreeRange(handle[0], &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(stat == XTVFS_E_BOF); /* should fail */
	/* after EOF */
	XI64SetLong(&cur_offset, 0, (s_StreamAllocationUnit << 9) * (LOOPS_COUNT + 1));	
	stat = XTVFS_FreeRange(handle[0], &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(stat == XTVFS_E_EOF); /* should fail */
	return stat;
}


static int MakeCheckHole1(
				int		k,
				XI64*	curOffset,	
				XI64*	curNumbytes,
				XI64*	totalOffset,
				XI64*	totalNumbytes,
				XI64*	xdeltaOffset
				)
{
	XTVFSSTATUS		stat;
	XI64			xoffset, xdelta_size;
	int				buf1ExpectedValue;
	long			high;
	unsigned long	low;
	XI64			rounded_offset,	rounded_numbytes, rounded_total_offset, rounded_total_numbytes;
	XI64			fsize, max_offset, old_size, old_max_offset, size2be;
	XI64			total_end, cur_end;

	XI64SetLong(&xdelta_size, 0, 0);
	XI64Add(curNumbytes, curNumbytes, &xdelta_size);
	XI64Add(totalNumbytes, totalNumbytes, &xdelta_size);
	if(!XI64Equal0(curOffset)){
		XI64Sub(curOffset, curOffset, xdeltaOffset);
	} else{
		XI64Sub(curNumbytes, curNumbytes, xdeltaOffset);
	}
	if(!XI64Equal0(totalOffset)){
		XI64Sub(totalOffset, totalOffset, xdeltaOffset);
	}else{
		XI64Sub(totalNumbytes, totalNumbytes, xdeltaOffset);
	}
	/* GC */
	stat = XTVFS_GetSize(handle[k], &old_size);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_GetMaxOffset(handle[k], &old_max_offset);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_FreeRange(handle[k], curOffset, curNumbytes, totalOffset, totalNumbytes);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_GetSize(handle[k], &fsize);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_GetMaxOffset(handle[k], &max_offset);
	XDEBUG_ASSERT(!stat);
	PosixRoundHole(s_StreamAllocationUnit, totalOffset, totalNumbytes, &rounded_total_offset, 
					&rounded_total_numbytes, &total_end, 1, 0);
	XI64Add(&cur_end, curOffset, curNumbytes);
	PosixRoundHole(s_StreamAllocationUnit, curOffset, curNumbytes, &rounded_offset,	&rounded_numbytes, 
					&cur_end, XI64GE(&rounded_total_offset, curOffset), XI64GE(&total_end, &cur_end));
	XI64Sub(&size2be, &old_size, &rounded_numbytes);
	if(!XI64Equal(&size2be, &fsize)){
		XDBG_Printf("\n read from hole: size2be = %s", XI64ToChar(&size2be));
		XDBG_Printf("\n != fsize = %s !!!!!", XI64ToChar(&fsize));
		XDEBUG_ASSERT(XI64Equal(&size2be, &fsize));
	}
	if(!XI64Equal(&max_offset, &old_max_offset)){
		XDBG_Printf("\n read from hole: size2be = %s", XI64ToChar(&max_offset));
		XDBG_Printf("\n != old_max_offset = %s !!!!!", XI64ToChar(&old_max_offset));
		XDEBUG_ASSERT(XI64Equal(&max_offset, &old_max_offset));
	}
	/* read in hole */
	/* make parameters cluster boundary aligned back */
	XI64Sub(curNumbytes, curNumbytes, &xdelta_size);
	XI64Sub(totalNumbytes, totalNumbytes, &xdelta_size);
	if(!XI64Equal0(curOffset)){
		XI64Add(curOffset, curOffset, xdeltaOffset);
	} else {
		XI64Add(curNumbytes, curNumbytes, xdeltaOffset);
	}
	if(!XI64Equal0(totalOffset)){
		XI64Add(totalOffset, totalOffset, xdeltaOffset);
	}else {
		XI64Add(totalNumbytes, totalNumbytes, xdeltaOffset);
	}
	stat = XTVFS_Seek (rhandle[k], curOffset, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
	XDBG_Printf("\n read from hole: stat = 0x%x", stat);

	/* read after hole */
	XI64Add(&xoffset, totalNumbytes, totalOffset);
	XI64GetLong(&xoffset, &high, &low);
	buf1ExpectedValue = low / info.st_blksize;
	XI64SetLong(&xoffset, high, buf1ExpectedValue * info.st_blksize);
	buf1ExpectedValue /= 4;
	stat = XTVFS_Seek (rhandle[k], &xoffset, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); 
	if(!((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue)))
	{
		XDBG_Printf("stat = %d != 4096 || buf[0] = %d != k = %d || buf[1] = %d != buf1ExpectedValue = %d xoffset = %s",
			  stat, buf[0], k, buf[1], buf1ExpectedValue, XI64ToChar(&xoffset));
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue));
		return 0;
	}
	return 1;
}


static int MakeCheck2Holes(
				int				baseFileNumber,
				unsigned long	curOffset,	/* CLUSTERS */
				unsigned long	curNumClusters,
				unsigned long	totalOffset,
				unsigned long	totalNumClusters,
				int				aligned
				)
{
	XI64	cur_offset;		/*  offset of the current Range */
	XI64	cur_numbytes;	/*  number of bytes to delete */
	XI64	total_offset;	/*  offset of the known so far (including current)Range to delete */
	XI64	total_numbytes;	/*  known so far (including current)number of bytes to delete  */
	XI64	xdelta_offset;
	int		ret;

	XI64SetLong(&cur_offset, 0,		curOffset	* s_StreamAllocationUnit << 11);	
	XI64SetLong(&cur_numbytes, 0,	curNumClusters * s_StreamAllocationUnit << 11);
	XI64SetLong(&total_offset, 0,	totalOffset * s_StreamAllocationUnit << 11);
	XI64SetLong(&total_numbytes, 0, totalNumClusters * s_StreamAllocationUnit << 11);

	/* aligned */
	if (aligned)
	{
		XI64SetLong(&xdelta_offset, 0, 0);	
		ret = MakeCheckHole1(baseFileNumber, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes, &xdelta_offset);
	}
	else	/* not aligned */
	{
		XI64SetLong(&xdelta_offset, 0, 5);
		ret = MakeCheckHole1(baseFileNumber, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes, &xdelta_offset);
	}
	return ret;
}


static int MakeCheck8Holes(
				int				baseFileNumber,
				unsigned long	globalOffset,
				int				aligned
				)
{
	unsigned long	uoffset, uoffset2, uoffset4, uoffset5;
	int				ret;
	/* GC 1 cluster from the beginning */
	uoffset = 1;
	ret = MakeCheck2Holes(baseFileNumber,  globalOffset, uoffset, globalOffset, uoffset, aligned);
	if(!ret) {return ret;}
	/* GC 2 clusters from the beginning */
	uoffset2 = uoffset << 1;
	ret = MakeCheck2Holes(baseFileNumber,  globalOffset + uoffset, uoffset, globalOffset, uoffset2, aligned);
	if(!ret) {return ret;}
	/* GC 4 clusters from the beginning */
	uoffset4 = uoffset2 << 1;
	ret = MakeCheck2Holes(baseFileNumber,  globalOffset + uoffset2, uoffset2, globalOffset, uoffset4, aligned);
	if(!ret) {return ret;}
	/* GC 5 clusters from the beginning */
	uoffset5 = uoffset4 + uoffset;
	ret = MakeCheck2Holes(baseFileNumber,  globalOffset + uoffset4, uoffset, globalOffset, uoffset5, aligned);
	return ret;
}

static int MakeCheckReversed8Holes(
				int				baseFileNumber,
				unsigned long	globalOffset,
				int				aligned
				)
{
	unsigned long	uoffset, uoffset2, uoffset3, uoffset4, uoffset5;
	int				ret;

	uoffset = 1;
	uoffset2 = uoffset << 1;
	uoffset3 = uoffset2 + uoffset;
	uoffset4 = uoffset2 << 1;
	uoffset5 = uoffset4 + uoffset;
	/* GC 1 cluster from the end */
	ret = MakeCheck2Holes(baseFileNumber, globalOffset + uoffset4, uoffset, globalOffset + uoffset4, uoffset, aligned);
	if(!ret) {return ret;}
	/* GC 2 clusters from the end */
	ret = MakeCheck2Holes(baseFileNumber, globalOffset + uoffset3, uoffset, globalOffset + uoffset3, uoffset2, aligned);
	if(!ret) {return ret;}
	/* GC 4 clusters from the end */
	ret = MakeCheck2Holes(baseFileNumber, globalOffset + uoffset, uoffset2, globalOffset + uoffset, uoffset4, aligned);
	if(!ret) {return ret;}
	/* GC 5 clusters from the beginning */
	ret = MakeCheck2Holes(baseFileNumber, globalOffset, uoffset, globalOffset, uoffset5, aligned);
	return ret;
}

static int MakeCheck16Holes(
				unsigned long	globalOffset,
				int				aligned
				)
{
	int ret;

	ret = MakeCheck8Holes( 0, globalOffset, aligned);	
	if(!ret) {return ret;}
	ret = MakeCheckReversed8Holes( 1, globalOffset, aligned);
	return ret;
}


/*===========================================================================*/
/**
 @brief  Testing the Garbage Collection being done several times on several files.
 @return  0 - if test initialization fails,
 		  1 - otherwise
 @ingroup Garbage_Collection_Tests
*/
int AcceleratedGCTest(void)
{
	XDEBUG_DEFINE_FUNC(AcceleratedGCTest)
		XTVFSSTATUS		stat;
	long			k, i;
	unsigned long	file_clusters_count;
	char			name[16];
	int				ret, aligned = 1;


	XDEBUG_LOW_REPORT_0(0U, " : GCTest started ");
	/*test all twice, once with aligned cluster alignment, once not aligned*/

	for (i=0; i<2; i++)
	{

		/*! Step 1: Prepare 2 new (truncated) stream files, write 31 (LOOPS_COUNT+1) * 2 clusters.
		*/
		stat = GCTestInit();
		if(!stat){
			return 0;
		}
		/*! Step 2: Open all the files in loop mode. */
		for(k = 0; k < FILES_COUNT; k++){
			sprintf(name, "%d.STR", k);
			stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_CREATE, 0, &handle[k]);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle[k]);
			XDEBUG_ASSERT(!stat);
		}

		/*! Step 3: On all the files :
		a. GC each time number of clusters.  
		b. C heck the GC action : Read and compare */
		file_clusters_count =  (LOOPS_COUNT + 1);
		/* file begin */
		ret = MakeCheck16Holes(0, aligned);
		/* file meaddle */
		ret = MakeCheck16Holes(file_clusters_count / 2, aligned);
		/* file end */
		ret = MakeCheck16Holes(file_clusters_count - 6, aligned);


		/*! Step 4: Close and delete the files. */
		for(k = 0; k < FILES_COUNT; k++){
			stat = XTVFS_Close(handle[k]);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_Close(rhandle[k]);
			XDEBUG_ASSERT(!stat);
			sprintf(name, "%d.STR", k);
			stat = XTVFS_Delete (name);
			XDEBUG_ASSERT(!stat);
		}
		/*! Step 5: Repeat again, with buffer not aligned */
		aligned = !aligned;
	}
	XDEBUG_LOW_REPORT_0(0U, " MutliDivideTest finished ");

	return 1;
}

