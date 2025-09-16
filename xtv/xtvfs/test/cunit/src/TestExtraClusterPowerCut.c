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
#include "xtvdisk.h"
#include "test_auxiliaries.h"

/*===========================================================================*/
/**
 @brief Test Extra Cluster Power Cut.  For PC/MOR. 
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
/*	step 1: create a file name POWCA.STR
	step 2: write 1024 bytes to POWCA.STR
	step 3: create a file name POWCB.STR
	step 4: write 1024 bytes to POWCB.STR
	step 5: Unmount partition as if disk was extracted
	step 6: mount partition
	step 7: close zombie files
	step 8: check XTVFS_stat on POWCA.STR
	step 9: write two clusters to POWCB.STR, and check size of POWCB.STR
*/
int TestExtraClusterPowerCut(void)
{
	int i, num; 
	char buffer[5000]; 	
	char * buf;
	int handle_one;
	int handle_two ; 
	XTVFSFileStatus f_info; 
	XTVFSSTATUS status ; 
	int bytesWritten; 
	XI64 size_after_operation; 
	TSTAUX_STREAM_FILE_SIZE_INFO size_info ; 
	num = (((long)buffer + 511)/512)*512;
	buf = (char*)num;

	status = XTVFS_Open("POWCA.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &handle_one); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_WriteEx(handle_one,buf, 1024 ,&bytesWritten ); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Open("POWCB.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &handle_two); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_WriteEx(handle_two,buf, 1024 ,&bytesWritten ); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_UnMount("A:", 1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Mount("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Close(handle_one); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Close(handle_two); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_stat("POWCA.STR",&f_info); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	XI64SetLong(&size_after_operation,0,1024); 
	CU_ASSERT(XI64Equal(&size_after_operation, &f_info.st_size)); 

	status = XTVFS_Open("POWCB.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_APPEND, NULL, &handle_one); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	for (i = 0 ; i < 752; ++i ) {
		status = XTVFS_WriteEx(handle_one, buf, 1024 * 4 ,&bytesWritten ); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_BLOCKS,6018,0,0,&size_info);
	CU_ASSERT(TSTAUX_VerifyStreamFileSizeInformation(handle_one,"POWCB.STR",&size_info,0)); 

	status = XTVFS_Close(handle_one); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	XTVFS_Delete("POWCA.STR");
	XTVFS_Delete("POWCB.STR");

	return 1 ; 
}
/**
 @brief Test File Size bigger than FAT chain after powerCut.  For PC/MOR. 
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
/*  step 1: create a file name POWCD.STR
	step 2: write 1024 bytes to POWCD.STR
	step 3: Set file size to be very big
	step 4: Unmount partition as if disk was extracted
	step 5: mount partition
	step 6: close zombie file
	step 7: check XTVFS_stat on POWCD.STR, see that file size is 2 clusters
	step 8: write two clusters to POWCD.STR, and check size of POWCD.STR
*/
int TestFileSizeBiggerThanFatChain(void) 
{
	DROBJ * pobj ; 
	int i, num; 
	char buffer[5000]; 
	char * buf;
	int handle;
	XTVFSFileStatus f_info; 
	XTVFSSTATUS status ; 
	int bytesWritten; 
	unsigned long size ; 
	XI64 size_after_operation; 
	XI64 size_to_fake ; 
	TSTAUX_STREAM_FILE_SIZE_INFO size_info ; 
	num = (((long)buffer + 511)/512)*512;
	buf = (char*)num;

	status = XTVFS_Open("POWCD.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_WriteEx(handle,buf, 1024 ,&bytesWritten ); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	pobj = pc_fd2file(handle,0)->pobj;
	XI64SetLong(&size_to_fake, 0 , 2*3008*512 + 10);
	XI64Set(&pobj->finode->fsize,&size_to_fake); 
	pc_update_inode(pobj, 0, 0) ; 

	status = XTVFS_UnMount("A:", 1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_Mount("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_stat("POWCD.STR",&f_info); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	XI64SetLong(&size_after_operation,0,2*3008*512); 
	CU_ASSERT(XI64Equal(&size_after_operation, &f_info.st_size)); 
	
	status = XTVFS_Open("POWCD.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	for (i = 0 ; i < 752; ++i ) {
		status = XTVFS_WriteEx(handle,buf, 1024*4 ,&bytesWritten ); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	
	TSTAUX_SetStreamFileSizeInfo(E_SIZE_UNIT_CLUSTERS,4,0,0,&size_info);
	CU_ASSERT(TSTAUX_VerifyStreamFileSizeInformation(handle,"POWCD.STR",&size_info,0)); 
	
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	
	return 1 ; 


}
