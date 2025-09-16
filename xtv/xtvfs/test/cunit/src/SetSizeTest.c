/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: SetSizeTest.c $    $Revision: 13 $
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
  \Definitions
\*****************************************************************************/
#define NUM_BLOCKS (1000)


/*****************************************************************************\
  \Variables
\*****************************************************************************/

char write_buf[2*512*3008 + 512 /* for alignment*/]; /* 2 clusters*/
static char 			*alignedBuffer;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*
1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	SetSize 4 Clusters – 20 Blocks
5.	Close
6.	Check size
*/
int SetSize1(void);
/*
1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	SetMaxOffset 4 Clusters – 20 Blocks
5.	Close
6.	Check size
*/
int SetMaxOffset1(void);
/*1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	SetSize 5 Clusters – 20 Blocks
5.	Close
6.	Check size
*/
int SetSize2(void);
/*
1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	SetMaxOffset 5 Clusters – 20 Blocks
5.	Close
6.	Check size
*/
int SetMaxOffset2(void);
/*
1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	FreeRange cluster #4
5.	Check deleted cluster = 1
6.	Setsize to 3 clusters – 20 blocks
7.	Close
8.	Check size & num of deleted clusters (=0) 

*/
int SetSize3(void);
/*
1.	Write 2 Clusters
2.	Write 2 Clusters
3.	Write 1 Cluster
4.	FreeRange cluster #4
5.	Check deleted cluster = 1
6.	SetMaxOffset to 3 clusters – 20 blocks
7.	Close
8.	Check size & num of deleted clusters (=0) 

*/
int SetMaxOffset3(void);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/**
 @brief  Test file size after various write/FreeRange/SetMaxOffset operations.  
 		 Also checks number of deleted clusters.  Defined for MOR/PC.
 @return  Always 1
 @ingroup General_Tests
*/
int SetSizeTest(void)
{
	int				iAllignedBuffer;

	iAllignedBuffer = (int)(write_buf + 511);
	iAllignedBuffer = (iAllignedBuffer / 512) * 512;
	alignedBuffer = (char *)iAllignedBuffer;


	SetSize1();
	SetMaxOffset1();
	SetSize2();
	SetMaxOffset2();
	SetMaxOffset3();
	SetSize3(); 

	return 1;
}

int SetSize1(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "SET1.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	numBlocksInStreamCluster;
	unsigned long	size_out;
	
	XTVFSFileStatus	info;

	stat = XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	numBlocksInStreamCluster = TSTAUX_GetNumSectorsInStreamCluster();

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = TSTAUX_SetSizeUL(handle, (4 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 4*3008 - 20, 0, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}

int SetMaxOffset1(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "MAX1.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	numBlocksInStreamCluster;
	unsigned long	size_out;
	
	XTVFSFileStatus	info;
		
	stat = XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	numBlocksInStreamCluster = TSTAUX_GetNumSectorsInStreamCluster();

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = TSTAUX_SetMaxOffsetUL(handle, (4 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 4*3008 - 20, 0, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}

int SetSize2(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "SET2.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	numBlocksInStreamCluster;
	unsigned long	size_out;
	
	XTVFSFileStatus	info;
		
	stat = XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	numBlocksInStreamCluster = TSTAUX_GetNumSectorsInStreamCluster();

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = TSTAUX_SetSizeUL(handle, (5 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 5*3008 - 20, 0, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}

int SetMaxOffset2(void)
{	
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "MAX2.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	numBlocksInStreamCluster;
	unsigned long	size_out;
	
	XTVFSFileStatus	info;
		
	stat = XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	numBlocksInStreamCluster = TSTAUX_GetNumSectorsInStreamCluster();

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = TSTAUX_SetMaxOffsetUL(handle, (5 * numBlocksInStreamCluster) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 5*3008 - 20, 0, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}
int SetSize3(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "SET3.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	size_out;
	XI64			offset, holesize;
	
	XTVFSFileStatus	info;
		
	XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	XI64SetLong(&offset, 0, 3008*512*3);
	XI64SetLong(&holesize, 0, 3008*512);
	stat = XTVFS_FreeRange(handle, &offset, &holesize, &offset, &holesize);
	CU_ASSERT(!stat);

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 5, 1, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	
	XI64SetLong(&offset, 0, 3008*512);
	stat = XTVFS_FreeRange(handle, &offset, &holesize, &offset, &holesize);
	CU_ASSERT(!stat);


	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 5, 2, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_SetSizeUL(handle, (3 * 3008) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 3*3008 - 20, 1, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}

int SetMaxOffset3(void)
{	
	XTVFSSTATUS		stat;
	xtvfsFile		handle;  
	LBA				lba;
	char			fileName[80] = "MAX3.STR";
	TSTAUX_STREAM_FILE_SIZE_INFO	fileSizeInfo;
	int				res;
	unsigned long	size_out;
	XI64			offset, holesize;
	
	XTVFSFileStatus	info;
		
	stat = XTVFS_Delete(fileName);
	stat = XTVFS_Open(fileName, XFS_MODE_CREATE | XFS_MODE_WRITE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);

	stat = XTVFS_WriteEx(handle, alignedBuffer, 2*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	stat = XTVFS_WriteEx(handle, alignedBuffer, 1*(512*3008), &size_out);
	CU_ASSERT(!stat);
	
	XI64SetLong(&offset, 0, 3008*512*3);
	XI64SetLong(&holesize, 0, 3008*512);
	stat = XTVFS_FreeRange(handle, &offset, &holesize, &offset, &holesize);
	CU_ASSERT(!stat);

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 5, 1, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	
	XI64SetLong(&offset, 0, 3008*512);
	stat = XTVFS_FreeRange(handle, &offset, &holesize, &offset, &holesize);
	CU_ASSERT(!stat);


	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS, 5, 2, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);

	stat = TSTAUX_SetMaxOffsetUL(handle, (3 * 3008) - 20, E_SIZE_UNIT_BLOCKS);
	CU_ASSERT(!stat);
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS, 3*3008 - 20, 1, 0, &fileSizeInfo);
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 0);
	CU_ASSERT(res == 1);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(!stat);
	
	res = TSTAUX_VerifyStreamFileSizeInformation(handle, fileName, &fileSizeInfo, 1);
	CU_ASSERT(res == 1);

	return 1;
}
