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
#include "xporting.h"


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
  @brief Test Unmount/Unbind after deleting files with interleaving clusters
  @return Always returns 1
  @ingroup General_Tests
*/
/*!
Description: 
	step 1: create files name POWCA.STR, POWCB.STR
	step 2: allocate interleving  4096 clusters in to files
	step 3: close zombie files
	step 4: Delete the files
	step 5: Unmount and unbind partition as if disk was extracted
	step 6: Wait a second 
Note: Always returns 1
*/
int AccUnbindTest(void)
{

	int i, j; 
	int handle[2]; 
	XTVFSFileStatus f_info; 
	XTVFSSTATUS status ; 
	LBA lba ; 
	XI64 size_after_operation, numbytes; 	
	char name[16] = "POWCB.STR";	

	//step 1: create files name POWCA.STR, POWCB.STR
	status = XTVFS_Open("POWCA.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle[0]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Open("POWCB.STR", XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle[1]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	XTVFS_stat("POWCA.STR", &f_info);

	//step 2: allocate interleving  4096 clusters in to files
	XI64SetLong(&numbytes, 0l, 2 * f_info.st_blksize);
	size_after_operation = numbytes;
	for(i = 0; i < 4096; i += 1){
		for(j = 0; j < 2; j++){
				printf("\n i = %d, j = %d \n", i, j); 
				status = XTVFS_GetFreeContiguousBlocks(handle[j], &numbytes, &lba, 0);
				CU_ASSERT(XTVFS_SUCCEED == status); 
				CU_ASSERT(XI64Equal(&size_after_operation, &numbytes)); 
			}
	}
	
	status = XTVFS_Close(handle[0]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 		
	status = XTVFS_Close(handle[1]); 
	CU_ASSERT(XTVFS_SUCCEED == status); 		

	status = XTVFS_Delete("POWCA.STR");
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Delete("POWCB.STR");
	CU_ASSERT(XTVFS_SUCCEED == status);

	//step 5: Unmount partition as if disk was extracted
	status = UnmountInternalDisc("A:", 1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_UnBind("A:"); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	X_NDS_OS_Time_Delay(5000);
	return 1 ; 
}


