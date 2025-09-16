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
#include "xtvfstest.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LegacyGCTest.c", XFS)


#define LOOPS_COUNT 25
#define FILES_COUNT  4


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

}


static int MakeCheckHole1(
				int		k,
				XI64*	curOffset,	
				XI64*	curNumbytes,
				XI64*	totalOffset,
				XI64*	totalNumbytes,
				XI64*	xdeltaOffset,
				int		b_make
				)
{
	XTVFSSTATUS		stat;
	XI64			xoffset, xdelta_size;
	int				buf1ExpectedValue, buf2ExpectedValue;
	long			high;
	unsigned long	low;
	XI64			rounded_offset,	rounded_numbytes;
	XI64			size, max_offset, old_size, old_max_offset, size2be;
	/* make parameters not cluster boundary aligned */
	XI64SetLong(xdeltaOffset, 0, 5);
	XI64ShiftL(&xdelta_size, xdeltaOffset, 1);
	XI64Add(curNumbytes, curNumbytes, &xdelta_size);
	XI64Add(totalNumbytes, totalNumbytes, &xdelta_size);
	if(!XI64Equal0(curOffset)){
		XI64Sub(curOffset, curOffset, xdeltaOffset);
	}
	if(!XI64Equal0(totalOffset)){
		XI64Sub(totalOffset, totalOffset, xdeltaOffset);
	}
	/* GC */
	if(b_make){
		stat = XTVFS_GetSize(handle[k], &old_size);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_GetMaxOffset(handle[k], &old_max_offset);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_FreeRange(handle[k], curOffset, curNumbytes, totalOffset, totalNumbytes);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_GetSize(handle[k], &size);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_GetMaxOffset(handle[k], &max_offset);
		XDEBUG_ASSERT(!stat);
		XTVFS_RoundHole(curOffset, curNumbytes, &rounded_offset,	&rounded_numbytes);
		XI64Sub(&size2be, &old_size, &rounded_numbytes);
		XDEBUG_ASSERT(XI64Equal(&size2be, &size));
		XDEBUG_ASSERT(XI64Equal(&max_offset, &old_max_offset));

	}
	/* read in hole */
	/* make parameters cluster boundary aligned back */
	XI64Sub(curNumbytes, curNumbytes, &xdelta_size);
	XI64Sub(totalNumbytes, totalNumbytes, &xdelta_size);
	if(!XI64Equal0(curOffset)){
		XI64Add(curOffset, curOffset, xdeltaOffset);
	}
	if(!XI64Equal0(totalOffset)){
		XI64Add(totalOffset, totalOffset, xdeltaOffset);
	}
	stat = XTVFS_Seek (rhandle[k], curOffset, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
	XDBG_Printf("\n read from hole: stat = 0x%x", stat);
	/* read after hole */
	XI64Add(&xoffset, curNumbytes, curOffset);
	stat = XTVFS_Seek (rhandle[k], &xoffset, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); 
	XI64GetLong(&xoffset, &high, &low);
	buf2ExpectedValue = low / (s_StreamAllocationUnit * 512);
	buf1ExpectedValue = buf2ExpectedValue / 4;
	if(!((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[1] == buf1ExpectedValue)))
	{
		XDBG_Printf("stat = %d != 4096 || buf[0] = %d != k = %d || buf[1] = %d != buf1ExpectedValue = %d"
					"|| buf[2] = %d != buf2ExpectedValue = %d xoffset = %s",
			  stat, buf[0], k, buf[1], buf1ExpectedValue, buf[2], buf2ExpectedValue, XI64ToChar(&xoffset));
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[2] == buf2ExpectedValue));
		return 0;
	}
	return 1;
}

static int CheckHole(
			 char			fileName[16],
			 XI64			curNumBytes,
			 unsigned long	curNumClusters, 
			 long			sizeInSectors,
			 XI64			*pdiskFreeSpace
			 )
{
	long				size_in_sectors, delta;
	XTVFSFileStatus	info;
	XTVFSSpaceInfo		diskInfo;
	XI64				xdelta, cur_num_bytes_m2, cur_num_bytes2;
	XTVFSSTATUS			stat;

	stat = XTVFS_stat(fileName, &info);
	size_in_sectors = info.st_blocks;
	delta = (sizeInSectors - size_in_sectors);
	if(delta !=  curNumClusters * s_StreamAllocationUnit){
		XDBG_Printf("MakeCheck2HolesExactAndNot: delta = %ld !=  curNumClusters  * s_StreamAllocationUnit= %lu",
						delta,  curNumClusters * s_StreamAllocationUnit);
		assert(delta ==  curNumClusters * s_StreamAllocationUnit);
		return 0;
	}
	XI64SetLong(&cur_num_bytes2, 0, s_StreamAllocationUnit << 10);
	XI64Sub(&cur_num_bytes_m2, &curNumBytes, &cur_num_bytes2);
	XI64Add(&cur_num_bytes2, &cur_num_bytes2, &curNumBytes);
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A", &diskInfo);		
	XI64Sub(&xdelta, &diskInfo.diskfreespace, pdiskFreeSpace);
	if(curNumClusters == 1){ 
		if(!(XI64GE(&cur_num_bytes2, &xdelta))){
			XDBG_Printf("\n MakeCheck2HolesExactAndNot: xdelta = %s", XI64ToChar(&xdelta)); 
			XDBG_Printf(" < cur_num_bytes2 = %s", XI64ToChar(&cur_num_bytes2));
			assert(XI64GE(&cur_num_bytes2, &xdelta));
			return 0;
		}
	} else if(!(XI64Equal(&xdelta, &curNumBytes) ||XI64GE(&xdelta, &cur_num_bytes_m2) || 
				XI64GE(&cur_num_bytes2, &xdelta))){
		XDBG_Printf("\n MakeCheck2HolesExactAndNot: xdelta = %s", XI64ToChar(&xdelta)); 
		XDBG_Printf(" != curNumBytes = %s", XI64ToChar(&curNumBytes));
		XDBG_Printf(" < cur_num_bytes_m2 = %s || ", XI64ToChar(&cur_num_bytes_m2));
		XDBG_Printf(" > cur_num_bytes2 = %s", XI64ToChar(&cur_num_bytes2));
		assert(XI64Equal(&xdelta, &curNumBytes) || XI64GE(&xdelta, &cur_num_bytes_m2) || 
				XI64GE(&cur_num_bytes2, &xdelta));
		return 0;
	}
	*pdiskFreeSpace = diskInfo.diskfreespace;
	return 1;
}


static int MakeCheck2HolesExactAndNot(
				int				baseFileNumber,
				unsigned long	curOffset,	/* CLUSTERS */
				unsigned long	curNumClusters,
				unsigned long	totalOffset,
				unsigned long	totalNumClusters,
				int				b_make
				)
{
	XI64				cur_offset;		/*  offset of the current Range */
	XI64				cur_numbytes;	/*  number of bytes to delete */
	XI64				total_offset;	/*  offset of the known so far (including current)Range to delete */
	XI64				total_numbytes;	/*  known so far (including current)number of bytes to delete  */
	XI64				xdelta_offset;
	int					ret;
	XTVFSSTATUS			stat;
	char				filename[16];
	XTVFSFileStatus		info;
	long				size_in_sectors;
	XTVFSSpaceInfo		diskInfo;
	XI64				disk_free_space;

	XI64SetLong(&xdelta_offset, 0, 0);	
	XI64SetLong(&cur_offset, 0,		curOffset * s_StreamAllocationUnit << 9);	
	XI64SetLong(&cur_numbytes, 0,	curNumClusters * s_StreamAllocationUnit << 9);
	XI64SetLong(&total_offset, 0,	totalOffset * s_StreamAllocationUnit << 9);
	XI64SetLong(&total_numbytes, 0, totalNumClusters * s_StreamAllocationUnit << 9);
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A", &diskInfo);		
	disk_free_space = diskInfo.diskfreespace;
	sprintf(filename, "%d.str", baseFileNumber);
	stat = XTVFS_stat(filename, &info);
	size_in_sectors = info.st_blocks;
	/* exact */
	ret = MakeCheckHole1(baseFileNumber, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes, 
							&xdelta_offset, b_make);
	if(!ret){return 0;}
	ret = CheckHole(filename, cur_numbytes, curNumClusters, size_in_sectors, &disk_free_space);
	if(!ret){return 0;}
	/* not exact */
	XI64SetLong(&xdelta_offset, 0, 5);
	ret = MakeCheckHole1(baseFileNumber + 1, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes, 
							&xdelta_offset, b_make);
	filename[0] += 1;
	if(!ret){return 0;}
	ret = CheckHole(filename, cur_numbytes, curNumClusters, size_in_sectors, &disk_free_space);
	return ret;
}


static int MakeCheck8HolesExactAndNot(
				int				baseFileNumber,
				unsigned long	globalOffset,	
				int				b_make
				)
{
	unsigned long	uoffset, uoffset2, uoffset4, uoffset5;
	int				ret;
	/* GC 1 cluster from the beginning */
	uoffset = 1;
	ret = MakeCheck2HolesExactAndNot(baseFileNumber,  globalOffset, uoffset, globalOffset, uoffset, b_make);
	if(!ret) {return ret;}
	/* GC 2 clusters from the beginning */
	uoffset2 = uoffset << 1;
	ret = MakeCheck2HolesExactAndNot(baseFileNumber,  globalOffset + uoffset, uoffset, globalOffset, uoffset2, b_make);
	if(!ret) {return ret;}
	/* GC 4 clusters from the beginning */
	uoffset4 = uoffset2 << 1;
	ret = MakeCheck2HolesExactAndNot(baseFileNumber,  globalOffset + uoffset2, uoffset2, globalOffset, uoffset4, b_make);
	if(!ret) {return ret;}
	/* GC 5 clusters from the beginning */
	uoffset5 = uoffset4 + uoffset;
	ret = MakeCheck2HolesExactAndNot(baseFileNumber,  globalOffset + uoffset4, uoffset, globalOffset, uoffset5, b_make);
	return ret;
}

static int MakeCheckReversed8HolesExactAndNot(
				int				baseFileNumber,
				unsigned long	globalOffset,	
				int				b_make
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
	ret = MakeCheck2HolesExactAndNot(baseFileNumber, globalOffset + uoffset4, uoffset, globalOffset + uoffset4, 
										uoffset, b_make);
	if(!ret) {return ret;}
	/* GC 2 clusters from the end */
	ret = MakeCheck2HolesExactAndNot(baseFileNumber, globalOffset + uoffset3, uoffset, globalOffset + uoffset3, 
										uoffset2, b_make);
	if(!ret) {return ret;}
	/* GC 4 clusters from the end */
	ret = MakeCheck2HolesExactAndNot(baseFileNumber, globalOffset + uoffset, uoffset2, globalOffset + uoffset, 
										uoffset4, b_make);
	if(!ret) {return ret;}
	/* GC 5 clusters from the beginning */
	ret = MakeCheck2HolesExactAndNot(baseFileNumber, globalOffset, uoffset, globalOffset, uoffset5, b_make);
	return ret;
}

static int MakeCheck16HolesExactAndNot(
				unsigned long	globalOffset	
				)
{
	int ret;

	ret = MakeCheck8HolesExactAndNot( 0, globalOffset, 1);	
	if(!ret) {return ret;}
	ret = MakeCheckReversed8HolesExactAndNot( 2, globalOffset, 1);
	return ret;
}

/**
 @brief  Testing the GC action being done several times on several files.
 		Looks like this is an old test that has been replaced.  
 		Was failing before 3TB project started.
 		
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*===========================================================================*/
 int LegacyGCTest(void)
/*
  \Description: GCTest : Testing the GC action being done several times on several files.
   The testing procedure :
   1. Initiate the test (by internal routine GCTestInit) : prepare 4
      new (truncated) stream files,write (LOOPS_COUNT+1) * 4 clusterse.
   2. Open all the files in loop mode.
   3. On all the files :
       a. GC each time number of clusters.  
	   b. Check the GC action : Read and compare
   4. Close and delete of files.
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LegacyGCTest)
	XTVFSSTATUS		stat;
	long			k;
	unsigned long	file_clusters_count;
	char			name[16];
	int				ret;


    XDEBUG_LOW_REPORT_0(0U, " : LegacyGCTest started ");

	stat = GCTestInit();
	/* Open all the files */
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.str", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_CREATE, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle[k]);
		XDEBUG_ASSERT(!stat);
	}

	file_clusters_count =  (LOOPS_COUNT + 1);
/* file begin */
	ret = MakeCheck16HolesExactAndNot(0);
/* file meaddle */
	ret = MakeCheck16HolesExactAndNot(file_clusters_count / 2);
/* file end */
	ret = MakeCheck16HolesExactAndNot(file_clusters_count - 6);

	/* Close and delete the files */
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(rhandle[k]);
		XDEBUG_ASSERT(!stat);
		sprintf(name, "%d.str", k);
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
   1. Open (FILES_COUNT-1) new (truncated) stream files (named 0.str, 1.str, .. (FILES_COUNT-2).str).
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
		sprintf(name, "%d.str", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	XI64SetLong(&numbytes, 0, info.st_blksize);
	XI64ShiftL(&numbytes, &numbytes, 2);
	for(j = 0; j < (LOOPS_COUNT + 1); j++){
		buf[1] = j;
		for(k = 0; k < FILES_COUNT; k++){
			buf[0] = k;
			{			/* write 4 clusters */
				stat = XTVFS_GetFreeContiguousBlocks (handle[k], &numbytes , &lba, 0);
				for(m = 0; m < 4; m++){
					buf[2] = 4*j + m;
					stat = XHddLowWrite(0, lba, buf, 1);
					lba += s_StreamAllocationUnit;
				}
			}
		}
	}
	for(k = 0; k < FILES_COUNT; k++){
		m = ChainExtentCheck(handle[k]);
		assert(m == 1);
		stat = XTVFS_Close(handle[k]);
	}
	return 1;
}

