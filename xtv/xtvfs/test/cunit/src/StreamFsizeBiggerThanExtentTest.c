/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Stream append test whith open read handle and no SetSize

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
#include "extent.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("StreamFsizeBiggerThanExtentTest.c", XFS)
#define SECTORS_IN_CLUSTER 	3008
#define SECTOR_SIZE			512					
#define NUM_BYTES (2 * SECTORS_IN_CLUSTER * SECTOR_SIZE)	// 2 clusters 

/*===========================================================================*/
/**
 @brief  Fix of CQ1582631: Failure to open file with file size bigger than the extent size.
 		Defined for MOR/PC only.
 @return  Always 1
 @ingroup General_Tests
*/
/*  Description:  Stream append test whith open read handle and no SetSize.
	1. Open file for write
	2. Allocate NUM_BYTES
	3. Decrease the extent size by 512 bytes
	4. Close the write handle
	5. Open file for read (failed before fix of CQ1582631: Failure to open file with fsize bigger than the extent size.)
	6. Unmount/mount
	7. Compare Extent File With FAT
*/
int StreamFsizeBiggerThanExtentTest(void)
{
	XTVFSSTATUS	stat;
	int			ExtFileMemHandle;
	char		fileName[] = "STREAM.STR";
    xtvfsFile   writeHandle = (xtvfsFile) -1;
    xtvfsFile   readHandle  = (xtvfsFile) -1;
	XI64		size;
	LBA  		lba;
	unsigned long usize, usize1;
	printf("StreamFsizeBiggerThanExtentTest started ");


    stat = XTVFS_Open(fileName, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &writeHandle);
    CU_ASSERT_FATAL(!stat);
	XI64SetLong(&size, 0, NUM_BYTES);
	stat = XTVFS_GetFreeContiguousBlocks(writeHandle, &size, &lba,0);
    CU_ASSERT_FATAL(!stat);
	XI64SetLong(&size, 0, NUM_BYTES);

//	3. Decrease Size in extent table
	GetExtHandle(writeHandle, &ExtFileMemHandle);
	usize = (NUM_BYTES/512) - SECTORS_IN_CLUSTER;
	usize1 = ExtentSetSize(ExtFileMemHandle, usize);
	CU_ASSERT_FATAL(usize == usize1);

//	4. Close the write handle
	stat = XTVFS_Close(writeHandle);

//	5. Open file for read (failed before fix of CQ1582631: Failure to open file with fsize bigger than the extent size.)
    stat = XTVFS_Open(fileName, XFS_MODE_READ | XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &readHandle);
    CU_ASSERT_FATAL(!stat);
	stat = XTVFS_Close(readHandle);
	CU_ASSERT_FATAL(!stat);
	stat = XTVFS_UnMount("A:", 0);
	CU_ASSERT_FATAL(!stat);

	stat = XTVFS_Mount("A:");
	CU_ASSERT_FATAL(!stat);
	
 	stat = CompareExtFileWithFAT ("A:",fileName,  -1);
	CU_ASSERT_FATAL(!stat);
	return 1;
}


