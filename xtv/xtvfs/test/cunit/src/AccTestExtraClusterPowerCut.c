/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: An extra cluster for file power cut test

  ===========================================================================
  VSS file:    $Workfile: TestExtraClusterPowerCur.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*!
  feature Xtvfs_tests
  testtopic General
*/

/*****************************************************************************\
  \Include files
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
#include "test_auxiliaries.h"
#include "xtvdisk.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
  @brief Test Extra Cluster Power Cut
  @return Always returns 1
  @ingroup Power_Failure_Tests
*/
/* Description: 
	step 1: create files name POWCA.STR, POWCB.STR
	step 2: allocate interleving  4096 clusters in to files
	step 3: set Teminate the  4094th cluster in POWCA.STR
	step 4: set Terminate the 4092th cluster in POWCB .
	step 5: Unmount partition as if disk was extracted
	step 6: mount partition
	step 7: close zombie files
	step 8: check XTVFS_stat on both files
	step 9: write two clusters to POWCB.STR both files and check sizes
 */
int AccTestExtraClusterPowerCut(void)
{

	int i, *ibuf, j; 
	char bbuf[1024 + 511]; 
	static char bbig_buf[3080192 + 511] ;
	int handle[2]; 
	XTVFSFileStatus f_info; 
	XTVFSSTATUS status ; 
	int bytesWritten; 
	LBA lba ; 
	unsigned long size ; 
	XI64 size_after_operation, delta, numbytes, file_size[2]; 	
	PC_FILE		*pcfile;
	TSTAUX_STREAM_FILE_SIZE_INFO size_info ; 
	char *buf, big_buf, name[16] = "POWCB.STR";	
	XULONG cluster;
	LPARTITION  *pstream_lpart;

	WaitFreeSpaceTaskEnd("A:");
	buf = (char*)((((int)bbig_buf + 511) /512) *512);
	ibuf = (int*) buf;
	//step 1: create files name POWCA.STR, POWCB.STR
	status = XTVFS_Open("POWCA.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle[0]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	pcfile = pc_fd2file(handle[0], PO_WRONLY|PO_RDWR);
	pstream_lpart = pcfile->pobj->plpart;

	status = XTVFS_Open("POWCB.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle[1]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_stat("POWCA.STR",&f_info); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	//step 2: allocate interleving  4096 clusters in to files
	XI64SetLong(&numbytes, 0l, 2 * f_info.st_blksize);
	size_after_operation = numbytes;
	for(i = 0; i < 4096; i += 1){
		ibuf[0] = i;
		for(j = 0; j < 2; j++){
				ibuf[1] = j;
				printf("\n i = %d, j = %d \n", i, j); 
				status = XTVFS_GetFreeContiguousBlocks(handle[j], &numbytes, &lba, 0);
				CU_ASSERT(XTVFS_SUCCEED == status); 
				CU_ASSERT(XI64Equal(&size_after_operation, &numbytes)); 
			}
	}

	/* check the extent file size bigger then cluster */
	strcpy(name, "POWCA.EXT");
	for(j = 0; j < 2; j++){
		name[4] += j;
		status = XTVFS_stat(name, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XI64SetLong(&size_after_operation, 0l, f_info.st_blksize );
		CU_ASSERT(XI64GE(&f_info.st_size, &size_after_operation)); 
	}
	//step 3: set Teminate the  4094th cluster in POWCA.STR
	//step 4: set Terminate the 4092th cluster in POWCB .
	for(j = 0; j < 2; j++){
		pcfile = pc_fd2file(handle[j], PO_WRONLY|PO_RDWR);
		XI64Sub(&size_after_operation, &pcfile->pobj->finode->fsize, &numbytes);
		XI64Add(&file_size[j], &size_after_operation, &pcfile->pobj->plpart->xbytespcluster);
		status = XTVFS_GetContiguousAllocatedBlocks(handle[j], &size_after_operation, &numbytes, &lba, 0);
		cluster = pc_sec2cluster(pstream_lpart, lba  - LPART_TO_PPART_BASE(pstream_lpart));
		pc_pfaxxterm(pstream_lpart, cluster);
		XI64Add(&numbytes, &numbytes, &numbytes);
		status = XTVFS_Close(handle[j]);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	
	//step 5: Unmount partition as if disk was extracted
	status = XTVFS_UnMount("A:", 1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	//step 6: mount partition
	status = XTVFS_Mount("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 


	//step 8: check extent file size on both files
	strcpy(name, "POWCA.EXT");
	for(j = 0; j < 2; j++){
		name[4] += j;
		status = XTVFS_stat(name, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XI64SetLong(&size_after_operation, 0l, f_info.st_blksize + (16 * (1-j)));
		CU_ASSERT(XI64Equal(&size_after_operation, &f_info.st_size)); 
	}


	//step 8: check stream file size on both files
	strcpy(name, "POWCA.STR");
	for(j = 0; j < 2; j++){
		name[4] += j;
		status = XTVFS_stat(name, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		size_after_operation = file_size[j];
		CU_ASSERT(XI64Equal(&size_after_operation, &f_info.st_size));
	}

	//step 9: write two clusters to POWCB.STR both files and check sizes
	strcpy(name, "POWCA.STR");
	for(j = 0; j < 2; j++){		
		XI64SetLong(&numbytes, 0l, 2 * f_info.st_blksize);
		status = XTVFS_Open(name, XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_APPEND, NULL, &handle[j]); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Write(handle[j], buf, 512, 0);
		CU_ASSERT(512 == status); 
		status = XTVFS_Close(handle[j]); 
		CU_ASSERT(XTVFS_SUCCEED == status); 		
	}

	XTVFS_Delete("POWCA.STR");
	XTVFS_Delete("POWCB.STR");
	return 1 ; 
}


