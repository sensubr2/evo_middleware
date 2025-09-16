/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 24/09/03 14:36 $    $Modtime: 24/09/03 14:36 $
  
\*****************************************************************************/

/*!
 feature Xtvfs_tests
 testtopic BadSectorTest
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"
#include "CUnit.h"
#include "LowLevelSupport.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("BadSector.c", XFS)

#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDBG_Printf("\nXTVFS_TestApp : +++ %s suceeded \n", #name); else {XDBG_Printf(" \nXTVFS_TestApp : --- %s failed !!! \n", #name); return 0;}

#define ROOT_FIRST_SECTOR 62873
#define COPY_FIRST_SECTOR 125466

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern int s_bInitialized;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*!
  @brief Checking the creation of root directory, where the bad
		 sector is after the root directory
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int bad_Sector_root_dir (void)
{
    XTVFSSTATUS		stat;
	LPARTITION		*plpart = 0;
    char			PpartPath[] = "A:";

	/*
	-testcase - step 0
	Description: Create bad sector on the third sector of root dir - 
				After the entries.
	*/
	plpart = pc_prtno2prt(0,DATA_PARTITION,TRUE); 
	add_bad_sector(ROOT_FIRST_SECTOR+2);

	/*
	-testcase - step 1
	Description: Delete the copy of root dir
	-trigger RootDirCpyDelete
	-result none
	*/
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	RootDirCpyDelete(plpart);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));

	/*
	-testcase - step 2
	Description: shutdown the FS
	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	s_bInitialized = XFALSE; 

	/*
	-testcase - step 3
	Description: Initial the File system
	-trigger XTVFS_Init
	-result Status OK
	*/
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);

	return (1);
}

/*!
  @brief Check that copy of root directory used as expected.  Delete copy, then remount.
         make bad sector in root directory, remount, check that FS recovers.
         This case: root dir is 3 sectors, but only 1 holds valid entries.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int root_bigger_then_sector()
{
    XTVFSSTATUS		stat;
	int				idx =0;
	char			dir_name[5];
	LPARTITION		*plpart = 0;
    char			PpartPath[] = "A:";
	int				b_dir;


	/*
	-testcase - Precondition 
	Description: Create entries in size of 3 sectors, then delete the entries in 
	the first 2	sectors
	*/
	plpart = pc_prtno2prt(0,DATA_PARTITION,TRUE); 
	for (idx=0;idx<=44;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_MkDir(dir_name);
	}
	for (idx=0;idx<=30;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_RmDir(dir_name);
	}

	/*
	-testcase - step 0
	Description: Delete the root copy
	-trigger RootDirCpyDelete
	-result none
	*/
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	RootDirCpyDelete(plpart);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));

	/*
	-testcase - step 1
	Description: shutdown the FS
	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	/*
	-testcase - step 2
	Description: reinitial the fs - root dir copy should be created 
	-trigger XTVFS_Init
	-result Status OK
	*/
	s_bInitialized = XFALSE; 
	stat = XTVFS_Init();

	/*
	-testcase - step 3
	Description: shutdown the FS
	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_UnBind(PpartPath);

	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	-testcase - step 4
	Description: Creat bad sector in root. the root should be restored from copy
	-trigger XTVFS_Init
	-trigger 
	*/
	s_bInitialized = XFALSE; 
	add_bad_sector(ROOT_FIRST_SECTOR);
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	/*
	-testcase - step 5
	Description: Check that last entry can be read
	*/
	idx=35;
	sprintf(dir_name, "%d",idx);
	stat = XFS_IsDir(dir_name, &b_dir);

	return 1 ; 
}
/*!
  @brief Check that copy of root directory used as expected.  Delete copy, then remount.
         make bad sector in root directory, remount, check that FS recovers.
         This case: root directory size is greater than one cluster.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int root_bigger_then_cluster()
{
    XTVFSSTATUS		stat;
	int				idx =0;
	char			dir_name[5];
	LPARTITION		*plpart = 0;
    char			PpartPath[] = "A:";
	int				b_dir;
	
	/* xxPrecondition: create 1035 entries in root dir (in cluster there is 1024 entries)
	and delete the last 435.
	*/
	plpart = pc_prtno2prt(0,DATA_PARTITION,TRUE); 
	for (idx=0;idx<=1035;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_MkDir(dir_name);
	}
	for (idx=600;idx<=1035;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_RmDir(dir_name);
	}
	
	/* Step 1: Delete the copy */
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	RootDirCpyDelete(plpart);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));

	/* Step 2: Close the fs	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* Step 3: Initial the Fs. copy is created */
	s_bInitialized = XFALSE; 
	stat = XTVFS_Init();

	/* Step 4: Close the fs */
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* Step 5: Create a bad sector in root and initial ths FS. root dir will reproduce */
	s_bInitialized = XFALSE; 
	add_bad_sector(ROOT_FIRST_SECTOR);
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	/* Step 6: Check that entry is valid */
	idx=535;
	sprintf(dir_name, "%d",idx);
	stat = XFS_IsDir(dir_name, &b_dir);
	return 1; 
}
/*!
  @brief Delete copy of root directory and make bad sector in part of root directory where no valid 
  		 entry is there any more.  Close & Reopen the File System.  Check that FS recovers.
         This case: Create entries in size of 3 sectors and delete the entries in the last one.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int root_bad_sector_deleted_entries()
{
    XTVFSSTATUS		stat;
	int				idx =0;
	char			dir_name[5];
	LPARTITION		*plpart = 0;
    char			PpartPath[] = "A:";
	int				b_dir;
	
	/*
	-testcase - Precondition 
	Description: create entries in size of 3 sectors and delete the entries in the last one
	*/
	plpart = pc_prtno2prt(0,DATA_PARTITION,TRUE); 
	for (idx=0;idx<=44;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_MkDir(dir_name);
	}
	for (idx=25;idx<=44;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_RmDir(dir_name);
	}
	
	/*
	-testcase - step 0
	Description: delete the copy
	*/
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	RootDirCpyDelete(plpart);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));

	/*
	-testcase - step 1
	Description: Close the fs
	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	-testcase - step 2
	Description: creat bad sector in the delted entries zone. and initial XTVFS
	-trigger XTVFS_Init
	-result XTVFS_SUCCEED
	*/
	s_bInitialized = XFALSE; 
	add_bad_sector(ROOT_FIRST_SECTOR+2);
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1; 
}
/*!
  @brief Check that file systems initalizes successfully after damaging third sector of the 
  	root directory, when previously used only first two sectors of the root directory.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int root_bad_sector()
{
    XTVFSSTATUS		stat;
	int				idx =0;
	char			dir_name[5];
	LPARTITION		*plpart = 0;
    char			PpartPath[] = "A:";
	int				b_dir;
	
	/*
	-testcase - Precondition 
	Description: Create entries in 2 setors exactly
	*/
	plpart = pc_prtno2prt(0,DATA_PARTITION,TRUE); 
	for (idx=0;idx<=30;idx++)
	{
		sprintf(dir_name, "%d",idx);
		stat = XTVFS_MkDir(dir_name);
	}
	
	/*
	-testcase - step 0
	Description: Close fs
	*/
	stat = UnmountInternalDisc (PpartPath,1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind(PpartPath);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	-testcase - step 1
	Description: Create bad sector in the third sector of root and initial
	-trigger XTVFS_Init
	-result XTVFS_SUCCEED root dir will reproduce
	*/
	s_bInitialized = XFALSE; 
	add_bad_sector(ROOT_FIRST_SECTOR+2);
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);
	return 1 ; 
}
/*!
  @brief Checking the capabilities of creation of bad sectors.
  @param [in] enable_real_bs_creation - TURE if use of real-bad-sector-creation enabled
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int bad_Sector_low_level (int enable_real_bs_creation)
{
    XTVFSSTATUS		stat;
	LBA lba;
	int handle;
	unsigned long number_of_allocated_blocks;

	/*
	-testcase - step 0
	Description: Run XTVFS_Init so that all XTVFS variables will be initilaized. 
	*/
	stat = XTVFS_Init();
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	-testcase - step 1
	Description: Print Identify information
	Need to check manually that printout for corrrect Identify data:
	Model, serial number and FW version strings
	Basic capabilities
	Stream options if relevant
	SCT options if relevant
	*/
	stat = XTVFS_Print_Ident(0);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	In the following steps the bad sector function will be called 
	without enable. Tester just need to check that correct LBA are being called
	-testcase - step 2
	Description: Emulate the making bad sector at lba 5000 
	*/
	stat = XHddTools_ECC_Create(0, 5000);
	if (enable_real_bs_creation) {
		/* This function returns bad status if bad sector creation is not enabled */
		CU_ASSERT(stat == XTVFS_SUCCEED);
	}

	/*
	-testcase - step 3
	Description: Emulate the making bad sector in rigion
	Compare locations of bad sectors with xdat-pc report
	*/
	stat = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_DFAT_ONE, 0, 5, 100);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_DFAT_TWO, 1, 10, 50);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_VFAT_ONE, 2, 1, 1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_VFAT_TWO, 100, 1, 1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XHddTools_ECC_CreateInRegion(0, XTVFS_DISK_REGION_ROOTDIR, 100, 1, 1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*
	-testcase - step 4
	Description: Emulate the making bad sector in file regular and stream
	Compare locations of bad sectors with xdat-pc report
	*/
	stat = XHddTools_ECC_CreateInFile(0, "ROOT_DIR.CP0", 20, 3, 10);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_Delete ("A:\\TEST.STR");
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XFS_Open ("A:\\TEST.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, 1004, 1,	
							&lba, &number_of_allocated_blocks);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, 1006, 1,	
							&lba, &number_of_allocated_blocks);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, 1008, 1,	
							&lba, &number_of_allocated_blocks);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, 1015, 1,	
							&lba, &number_of_allocated_blocks);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, 1018, 1,	
							&lba, &number_of_allocated_blocks);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	XTVFS_Close(handle);
	XTVFS_FinalizeDiskFragmentation("a:");
	/* The result on a 160 GB disk is:
	TEST.STR, size is 6160384,      
	chunk at cluster=1004, len=1, sector = 9226607:9229614
	chunk at cluster=1006, len=1, sector = 9232623:9235630
	chunk at cluster=1008, len=1, sector = 9238639:9241646
	chunk at cluster=1015, len=1, sector = 9259695:9262702    
	chunk at cluster=1018, len=1, sector = 9268719:9271726      */

	/* Next test should result witrh two calls to bad sector routine: 
		1st with address in the first cluster with count of 498
		2nd with address in the scond cluster with count of 502  */
	stat = XHddTools_ECC_CreateInFile(0, "TEST.STR", 20, 1000, 6);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* Next test should result witrh two calls to bad sector routine: 
		1st with address in the first cluster with count of 1 and offset of 10
		2nd, 3rd with address in the scond cluster with count of 2  with offset of 2 and 3002 
		4th with address in the scond cluster with count of 1  with offset of 2994 
		5th with address in the scond cluster with count of 1  with offset of 2986 
		*/
	stat = XHddTools_ECC_CreateInFile(0, "TEST.STR", 10, 5, 3000);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/* The result on a 160 GB disk should be:
		= 9226617
		= 9232625, 9235625
		= 9241633
		= 9262681 */

	/* Next test should result witrh two calls to bad sector routine: 
		1st with address in the first cluster with count of 1 and offset of 2990
		2nd with address in the scond cluster with count of 2  with offset of 2997 
		3rd with address in the scond cluster with count of 1  with offset of 3004 
		4th with address in the scond cluster with count of 1  with offset of 3 in fifth cluster
		*/
	stat = XHddTools_ECC_CreateInFile(0, "TEST.STR", 2990, 5, 3015);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	/* The result on a 160 GB disk should be:
		= 9229597
		= 9235620
		= 9241643
		= 9268722      */
	/*
	Now repeat some of the functions with bad sector creation enabled.
	Need to check theat bad sector is created.
	Need to check both Seagte and WD drives to make sure both bad sectors alogoroyhms works.
	-testcase - step 5
	Description: Really make bad sector if caller ask to
	*/
	if (enable_real_bs_creation) {
		XHddTools_ECC_Enable(1);
		stat = XHddTools_ECC_Create(0, 5000);
		CU_ASSERT(stat == XTVFS_SUCCEED);
	}

	return (1);
}
