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
XDEBUG_DEFINE_FILE("LegacyTruncateTest.c", XFS)

#define OVERHEAD	2

#define LOOPS_COUNT (MAX_EXTENTS_COUNT + OVERHEAD)
#define FILES_COUNT  2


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
static XI64				numbytes;
static XTVFSFileStatus info;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int LegacyTruncateTest(void);
static int TruncateTestInit(void);
int ChainExtentCheck(xtvfsFile handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
static int TruncateTestInit(void)
/*
  \Description: TruncateTestInit : Initialize the test :
   1. Open (FILES_COUNT-1) new (truncated) stream files (named 0.STR, 1.STR, .. (FILES_COUNT-2).STR).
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
	LBA				lba;
/*	long			high;*/

/*alignment*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	XI64SetLong(&numbytes, 0, info.st_blksize * 2);
	for(j = 0; j < (LOOPS_COUNT + 1); j++){
		buf[1] = j;
		for(k = 0; k < FILES_COUNT; k++){
			buf[0] = k;
			{			/* write 2 clusters */
				stat = XTVFS_GetFreeContiguousBlocks (handle[k], &numbytes , &lba, 0);
				for(m = 0; m < 2; m++){
					buf[2] = 2*j + m;
					stat = XHddLowWrite(0, lba, buf, 1);
					lba += s_StreamAllocationUnit;
				}
			}
		}
	}
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	return 1;
}

static int TruncateCheckClose(void)
{
	XTVFSSTATUS			stat;
	int					k;
	XI64				max_offset, result;
	XI64				offset;
	XI64				disk_free_space, expected_free_space_delta;
	int					buf1ExpectedValue, buf2ExpectedValue;
	XTVFSSpaceInfo		diskInfo;

	XI64SetLong(&max_offset, 0, (MAX_EXTENTS_COUNT - OVERHEAD) );
	XI64SetLong(&result, 0, 2 * info.st_blksize);
	XI64Mul(&max_offset, &max_offset, &result);
	XI64SetLong(&offset, 0, (MAX_EXTENTS_COUNT - OVERHEAD - 1) );
	XI64Mul(&offset, &offset, &result);
	XI64SetLong(&expected_free_space_delta, 0, 1 + (OVERHEAD * 2) );
	XI64Mul(&expected_free_space_delta, &expected_free_space_delta, &result);

	for(k = 0; k < FILES_COUNT; k++){
		buf1ExpectedValue = MAX_EXTENTS_COUNT - OVERHEAD - 1;
		buf2ExpectedValue = 2 * buf1ExpectedValue;
		stat = XTVFS_Seek (rhandle[k], &offset, XFS_SEEK_MODE_SET, 0);
		stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[2] == buf2ExpectedValue));
		stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A", &diskInfo);		
		assert(!stat);
		disk_free_space = diskInfo.diskfreespace;
		stat = XTVFS_SetMaxOffset (handle[k], &max_offset);	
		stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A", &diskInfo);		
		assert(!stat);
		XI64Sub(&result, &diskInfo.diskfreespace, &disk_free_space);
		assert(!stat && XI64Equal(&expected_free_space_delta, &result));
		stat = XTVFS_GetMaxOffset (handle[k], &result);	
		assert(!stat);
		assert(XI64Equal(&max_offset, &result));	
		stat = XTVFS_GetSize (handle[k], &result);	
		assert(!stat);
		assert(XI64Equal(&max_offset, &result));	
		stat = XTVFS_Seek(rhandle[k], &result, XFS_SEEK_MODE_SET, 0);					 
		if(!stat){
			stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); 
			if(!stat){
				stat = XTVFS_ERROR ; 
			}
		}
		assert(XTVFS_E_EOF == stat);
		stat = XTVFS_Seek (rhandle[k], &offset, XFS_SEEK_MODE_SET, 0);
		stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[2] == buf2ExpectedValue));
	}
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
	}
	stat = XTVFS_Close(rhandle[0]);
	return 1;
}

static int AppendCheck(void)
{
	XTVFSSTATUS		stat;
	unsigned long	i, j, k, m, s_stream_allocation_unit2;
	char			name[16];
	XI64			offset, result;
	int				buf1ExpectedValue, buf2ExpectedValue;

	j = (LOOPS_COUNT + 1);
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	s_stream_allocation_unit2 = s_StreamAllocationUnit / 2;
	for(k = 0; k < FILES_COUNT; k++){
		buf[0] = k;
		buf[1] = j;
		for(i = 0; i <  s_StreamAllocationUnit; i+=4){			/* write 2 clusters */
			buf[2] = 2*j + (i >= s_stream_allocation_unit2) ;
			stat = XTVFS_Write (handle[k],(char *) buf, 4096, 0);
		}	
	}
	strcpy(name, "0.STR");
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle[0]);
	XDEBUG_ASSERT(!stat);
	buf[0] = buf[1] = buf[2] = -1;
	for(k = 0; k < FILES_COUNT; k++){
		XI64SetLong(&offset, 0, (MAX_EXTENTS_COUNT - OVERHEAD - 1) );
		XI64SetLong(&result, 0, 2 * info.st_blksize);
		XI64Mul(&offset, &offset, &result);
		buf1ExpectedValue = MAX_EXTENTS_COUNT - OVERHEAD - 1;
		buf2ExpectedValue = 2 * buf1ExpectedValue;
		stat = XTVFS_Seek (rhandle[k], &offset, XFS_SEEK_MODE_SET, 0);
		stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[2] == buf2ExpectedValue));
		XI64Add(&offset, &offset, &result);
		buf1ExpectedValue = LOOPS_COUNT + 1 ;
		buf2ExpectedValue = 2 * buf1ExpectedValue;
		stat = XTVFS_Seek (rhandle[k], &offset, XFS_SEEK_MODE_SET, 0);
		stat = XTVFS_Read (rhandle[k],(char *) buf, 4096); /* result is not defined. check only no exception */
		XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == buf1ExpectedValue) && (buf[2] == buf2ExpectedValue));
	}
	return 1;
}

/*===========================================================================*/
/**
 @brief  Testing the Truncate action being done several times on several files.
   			using XTVFS_SetMaxOffset.  Was failing before 3TB project.
 @return  Always 1
 @ingroup General_Tests
*/
 int LegacyTruncateTest(void)
/*
  \Description: TruncateTest : Testing the Truncate action being done several times on several files.
   The testing procedure :
   1. Initiate the test (by internal routine TruncateTestInit) : prepare 2
      new (truncated) stream files, so that extent file be bigger the cluster.
   2. Open all the files in loop mode.
   3. On all the files :
       a. Truncate files so that extent files be less then cluster.  
	   b. Check the Truncate action : 
	   c  Close the files.
	   d. Append the files.
	   e. Check append.
   4. Close and delete of files.
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LegacyTruncateTest)
	XTVFSSTATUS		stat;
	long			k;
	char			name[16];
	int				ret = 0;


    XDEBUG_LOW_REPORT_0(0U, " : LegacyTruncateTest started ");

	stat = TruncateTestInit();
	/* Open all the files */
	for(k = 0; k < FILES_COUNT; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_CREATE, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle[k]);
		XDEBUG_ASSERT(!stat);
	}

	ret = TruncateCheckClose();
	if(ret){
		ret = AppendCheck();
	}

	/* Close and delete the files */
	for(k = 0; k < FILES_COUNT; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Close(rhandle[k]);
		XDEBUG_ASSERT(!stat);
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Delete (name);
		XDEBUG_ASSERT(!stat);
	}
	XDEBUG_LOW_REPORT_0(0U, " LegacyTruncateTest finished ");

	return 1;
}



