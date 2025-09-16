/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "errsim.h"
#include "test_auxiliaries.h"
#include "inout.h"

static char*	s_FileNames[] = { "TERM1.FAT", "TERM2.FAT", "TERM3.FAT" };

/* Set 0 in the FAT chain.
    clusterIndexToZero is the index in the file chain 
*/
static XTVFSSTATUS ZeroFatCluster(char* fileName, int clusterIndexToZero)
{
	xtvfsFile 		file_handle ;
	PC_FILE			*pfile;
	XTVFSSTATUS 	status ; 
	int 			i;
	unsigned long	cluster;
	
	status = XTVFS_Open(fileName, XFS_MODE_RDWR,NULL,&file_handle); 

	if (XTVFS_SUCCEED == status) {
		pfile = pc_fd2file(file_handle,0);
		cluster = pc_finode_cluster(pfile->pobj->plpart, pfile->pobj->finode);
		for(i = 1; i < clusterIndexToZero; i++){
			CU_ASSERT(cluster != 0);
			cluster = pc_clnext(pfile->pobj->plpart, cluster);
		}
		pc_pfaxx(pfile->pobj->plpart, cluster, 0);			
		po_flush_partition(LPART_TO_PPART_NUMBER(pfile->pobj->plpart));
	}	

	return status;
}

/*
	Create data file with fileSizeInClusters clusters and set 0 in the clusterIndexToZero index of the FAT chain
*/
#undef FNAME_
#define FNAME_ "CreateAndSetZeroinFat"
#undef FTIME_
#define FTIME_ CreateAndSetZeroinFat_
static XTVFSSTATUS CreateAndSetZeroinFat(char* fileName, int fileSizeInClusters, int clusterIndexToZero) 
{
	XTVFSSTATUS 	status ; 
	xtvfsFile 		file_handle ;
	XI64 			possibleExtention ; 
	XI64 			bytesToAdd ;
	XTVFSFileStatus info;
	unsigned long 	dataClusterInBytes = 64*512; /* data cluster in bytes*/
	int				ppartno = -1;	
	unsigned long 	FTIME_;

	status = XTVFS_Open(fileName, XFS_MODE_TRUNCATE | XFS_MODE_CREATE| XFS_MODE_RDWR,NULL,&file_handle); 
	GetPpartNumberFromFileHandle(file_handle,ppartno);

	In(ppartno);

	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&bytesToAdd,0, fileSizeInClusters*dataClusterInBytes); 
		status = po_extend_file(file_handle, &bytesToAdd, 0, PC_FIRST_FIT, 0, &possibleExtention);
	}

	if (XTVFS_SUCCEED == status) {
		/* Close the file */
		status = po_close(file_handle);
		po_flush_partition(ppartno);
	}
	status = XTVFS_stat(fileName, &info);
	CU_ASSERT(XTVFS_SUCCEED == status);
	CU_ASSERT(XI64Equal(&info.st_size, &bytesToAdd));

	status = ZeroFatCluster(fileName, clusterIndexToZero);
	Out(ppartno, FNAME_,  FTIME_);

	return status;

}

/*
	Ensure the file size is fileSizeInClusters clusters
*/
static XTVFSSTATUS CheckFileSize(char* fileName, int fileSizeInClusters)
{
	XTVFSSTATUS 	status ; 
	XLONG 			high;
	XULONG 			low;
	XTVFSFileStatus info;
	unsigned long 	dataClusterInBytes = 64*512; /* data cluster in bytes*/
	

	status = XTVFS_stat(fileName, &info);
	CU_ASSERT(XTVFS_SUCCEED == status);
	XI64GetLong(&info.st_size, &high, &low);
	CU_ASSERT(low == fileSizeInClusters*dataClusterInBytes);

	return status;
}
/**
 @brief  Write zero in the FAT, unmount/mount, check that XTVFS recovers properly
 	     Not for Fusion.
 @return  Always 1
 @ingroup General_Tests
*/
/*
1.  Create 4 data files in size of 4 clusters each file.
2.  Set 0 in the 4th, 2ed and 1st cluster respectively.
3.  Unmount + mount for let the PFR code run
4.  Ensure that after unmount+mount the sizes of the files are 4, 2, and 1 clusters respectively.
*/
int FatTerminateTest(void)
{
	XTVFSSTATUS 	status ; 

	/* Create 3 files and corrupt thier FAT chains */	
	status = CreateAndSetZeroinFat(s_FileNames[0], 4, 4);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = CreateAndSetZeroinFat(s_FileNames[1], 4, 2);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = CreateAndSetZeroinFat(s_FileNames[2], 4, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);

	/* run the PFR code*/
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	status = XTVFS_Mount("A:"); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);

	/* Check the file sizes after the recover */
	status = CheckFileSize(s_FileNames[0], 4);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = CheckFileSize(s_FileNames[1], 2);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = CheckFileSize(s_FileNames[2], 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
}



