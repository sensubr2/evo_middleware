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

/* project include files */
#include "test_auxiliaries.h"
#include "CUnit.h"


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*
Note: File Size Attributes are represented as [total written bytes, deleted clusters, min offset]

1. Create a stream file with R/W, truncate, and looping
2. Allocate 10 clusters to the file
3. Cut 4 clusters from head
4. Truncate again (using SetMaxOffset). This time to 8 clusters less 20 sectors.
5. Close file
6. Reopen file in append mode (with looping)
7. Request another 2 clusters 
8. Truncate again (using SetMaxOffset). This time to 6 clusters less 20 sectors.
9. Close file
10. Allocate 500 clusters for a file (jobim.str)
11. file divide 251 cluster from the start of the file (jobim.str)
12. cut from the head of the file 265 clusters (jobim.str)
13. close the file (jobim.str)

Expected:
after 1 - attributes should be [0,0,0]
after 2 - attributes should be [10,0,0]
after 3 - attributes should be [10,4,4]
after 4 - attributes should be [8 clusters - 20 blocks,4,4]
after 5 - attributes should be [8 clusters - 20 blocks,4,4]
after 6 - attributes should be [8 clusters - 20 blocks,4,4]
after 7 - attributes should be [8,4,4]. Also the allocated should be 20 blocks.
after 8 - attributes should be [6 clusters - 20,4,4]. Also the allocated should be 20 blocks.
after 10 - attributes should be [500,0,0]
after 11 - attributes should be [500,251,251]
after 12 - attributes should be [500,265,265]

*/
/**
 @brief   Check file size attributes (total written bytes, deleted clusters, min offset) 
 		in various scenarions.  This test did not work pre-3TB project.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamFileSizeTests(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "TEST1.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	numBlocksInStreamCluster;
	unsigned long	size_out;
		
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	numBlocksInStreamCluster = TSTAUX_GetNumSectorsInStreamCluster();

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BYTES, 0, 0, 0, &fileSizeInfo);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_GetFreeBlocksUL(handle, 10, E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT(!stat);
	CU_ASSERT(size_out == 10 * numBlocksInStreamCluster);

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 10, 0, 0, &fileSizeInfo);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_CutFromHeadUL(handle, 4, E_SIZE_UNIT_CLUSTERS);
	CU_ASSERT(!stat);

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 10, 4, 4, &fileSizeInfo);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);


	stat = TSTAUX_SetSizeUL(handle, (8 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);


	TSTAUX_SetStreamFileSizeInfo(	E_SIZE_UNIT_BLOCKS, 
						(8 * numBlocksInStreamCluster) - 20, /* Total */
						4, /* Deleted */
						(4 * numBlocksInStreamCluster), /* min offset*/
						&fileSizeInfo);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);


	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_APPEND | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_GetFreeBlocksUL(handle, (2 * numBlocksInStreamCluster), E_SIZE_UNIT_BLOCKS, &lba, &size_out );
	CU_ASSERT(!stat);
	CU_ASSERT(size_out == 20); /* in blocks - completion to whole cluster after we set size to 10 clusters less 20 blocks */


	TSTAUX_SetStreamFileSizeInfo(	E_SIZE_UNIT_CLUSTERS, 
		8, /* Total */
		4, /* Deleted */
		4, /* min offset*/
		&fileSizeInfo);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_SetSizeUL(handle, (6 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);

	TSTAUX_SetStreamFileSizeInfo(	E_SIZE_UNIT_BLOCKS, 
		(6 * numBlocksInStreamCluster) - 20, /* Total */
		4, /* Deleted */
		(4 * numBlocksInStreamCluster), /* min offset*/
		&fileSizeInfo);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);

	stat = XTVFS_Open("JOBIM.STR",  XFS_MODE_RDWR+XFS_MODE_VFS + XFS_MODE_APPEND+ XFS_MODE_CREATE + XFS_MODE_LOOPING, 0,&handle) ;
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 

	stat = TSTAUX_GetFreeBlocksUL(handle, (500), E_SIZE_UNIT_CLUSTERS, &lba, &size_out );
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_FileDivide(handle, 755008, "53.STR") ;
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 500, 251, 251, &fileSizeInfo);

	res = TSTAUX_VerifyStreamFileSizeInformation(handle, "JOBIM.STR", &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_CutFromHeadUL(handle, 265, E_SIZE_UNIT_CLUSTERS) ; 
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 500, 265, 265, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, "JOBIM.STR", &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = XTVFS_Close(handle); 
	CU_ASSERT (XTVFS_SUCCEED == stat) ; 


	return 1;
}