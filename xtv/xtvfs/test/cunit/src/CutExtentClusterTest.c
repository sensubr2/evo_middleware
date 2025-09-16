/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: CutTest.c $    $Revision: 12 $
  VSS last change:    $Author: Obeneliy $    $Date: 3/12/03 17:24 $    $Modtime: 3/12/03 17:23 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
static char FileName[2][10] =  {"FILE1.STR", "FILE2.STR"};

#define LOG_SECTOR_SIZE	(9)
#define FILE_SIZE        2  /* 2 clusters*/
#define CUT_SIZE         1  /* 1 cluster*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*holds the partition we test*/
/*extern char PpartName[];*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int CutTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*!
  @brief Testing the XTVFS_CutFromHead operation including cutting extent table.
  			Not for Fusion.
  @return Always 1
  @ingroup General_Tests
*/
int CutExtentClusterTest(void)
/*
  \Description:  Testing the XTVFS_CutFromHead operation including cutting extent table .
   The testing procedure :
   1.  Open 2 new stream files.
   2.  Allocate 4095 times 2 clusters to each file
   3.  6 times Allocate 2 clusters to each file and save the LBA of each cluster of the first file to array
   4.  Cut 4096*2 - 6 - 4096*2 - 1 clusters from the head of the file..
   5.  Check LBA of the rest file 
   7.  Close the files.
   8. Delete the file(s) from disk.
   
  \Parameters: None.      
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{ 
	XTVFSFileStatus info;
	XI64			offset, size;
	unsigned long   BytesPerCluster, SectorsPerCluster, sector_offset;
	XTVFSSTATUS		stat;
	xtvfsFile		cut_handle, write_handle[2], handle;
	XSECTOR			lba, saved_lba[12];
	long			tmp;
	xtvfsStatusObject	statobj;
	int				i, pair;

	XDBG_Printf("\nCutExtentClusterTest started ");

   /* 1.  Open 2 new stream files. */
	for(i = 0; i < 2; i++){  
		stat = XTVFS_Open(&FileName[i][0], XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &write_handle[i]);
		assert(!stat);

	}
	XTVFS_stat(&FileName[0][0], &info);
	XDBG_Printf("CutExtentClusterTest: st_blksize = %d \n", info.st_blksize);
	/* Calculate requested disk space size (=FILE_SIZE * cluster size) (bytes) */
	BytesPerCluster = info.st_blksize;
	SectorsPerCluster = BytesPerCluster >> LOG_SECTOR_SIZE;
	XI64SetLong(&size, 0, 2 * BytesPerCluster);
	/* 2.  Allocate 4095 times 2 clusters to each file */
	for(pair = 0; pair < 4095; pair++){
		for(i = 0; i < 2; i++){
			stat = XTVFS_GetFreeContiguousBlocks (write_handle[i], &size, &lba, 0);
			assert(!stat);
		}
	}
	/* 3.  6 times Allocate 2 clusters to each file and save the LBA of each cluster of the first file to array */
	for(pair = 0; pair < 6; pair++){
		for(i = 0; i < 2; i++){
			stat = XTVFS_GetFreeContiguousBlocks (write_handle[i], &size, &lba, 0);
			assert(!stat);
			if(!i){
				saved_lba[pair] = lba;
			}
		}
	}
	stat = XTVFS_Close(write_handle[0]);
	stat = XTVFS_Close(write_handle[1]);

	/* 4.  Cut 4096*2 - 6 - 4096*2 - 1 clusters from the head of the file. */
	sector_offset = (4096*2 - 6)*SectorsPerCluster;
	for(i = 0; i < 5; i++){
		/* Open the 1st file again as cyclic file */
		stat = XTVFS_Open(&FileName[0][0], XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &cut_handle);
		assert(!stat);
		stat = XTVFS_CutFromHead(cut_handle, sector_offset); 
		if (stat != XTVFS_SUCCEED){                /* Cut failed*/
			XDBG_Printf("CutExtentClusterTest: XTVFS_CutFromHead failed. i = %d\n", i);
			assert(stat == XTVFS_SUCCEED);
			return 0;
		}
		sector_offset += SectorsPerCluster;
		stat = XTVFS_Close(cut_handle);
	}
	/*    5.  Check LBA of the rest file */
	stat = XTVFS_Open(&FileName[0][0], XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
	assert(!stat);
	XI64SetLong(&size, 0, BytesPerCluster);
	XI64SetLong(&offset, 0, (4095*2));
	XI64Mul(&offset, &offset, &size);
	stat = XTVFS_GetContiguousAllocatedBlocks (handle, &offset, &size, &lba, -1);
	assert(!stat);
	assert(lba == saved_lba[0]);
										
	/* Close the files */
	stat = XTVFS_Close(cut_handle);
	stat = XTVFS_Close(handle);
	
	/* Delete the files from disk */
	XTVFS_Delete(FileName[0]);
	XTVFS_Delete(FileName[1]);
	XDBG_Printf("\nCutExtentClusterTest finished ");
	return 1;
}

/*
1. check that CutExtentClusterTest succeed
2. open file
3. try CutExtentClusterTest
*/
int CutExtentClusterTestWithOpenedHandle(void)
{
	xtvfsFile		 handle;
	XTVFSSTATUS		stat;
	
	CutExtentClusterTest();
	stat = XTVFS_Open(&FileName[0][0], XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	CutExtentClusterTest();	
	stat = XTVFS_Close(handle);
	assert(!stat);
}



