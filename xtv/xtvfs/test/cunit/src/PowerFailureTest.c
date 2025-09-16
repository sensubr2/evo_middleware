/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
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
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "errsim.h"
#include "test_auxiliaries.h"
#include "PFR_auxiliaries.h"
#include "format_auxiliaries.h"


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	EXTENT_FILE_BASE s_extentTypeBase,s_WriteBase, s_CheckBase;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int UnmountAndMount(void);
static XTVFSSTATUS DeleteFile(char* fileName, int deleteAlsoFragmentedFile);
static int PowerFailureSanityCheck(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureSanityCheckFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureUnSyncExtFile(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureUnSyncExtFileFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureUnSyncExtFile2(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureUnSyncExtFile2Fast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureDifferentFSizeFiles(int prepareFiles, int unmountAndMount,
											int checkFiles, int shortFiles);
static int PowerFailureDifferentFSizeFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureDifferentFATFiles(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureDifferentFATFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureDifferentExtFiles(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureDifferentExtFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles);
static int PowerFailureTestEx(int short_files);
void AccelerateDeletionTaskTillTheEnd(void);
static int PowerFailureTestEx1(int short_files);
int PowerFailureBaseChangeTest(void);
int PowerFailureBaseLongChangeTest(void);
static int PowerFailureBaseChangeTestEx(int short_files);

int PowerFailureTest_ShortFiles(void);
int PowerFailureTest_LongFiles(void);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*
The tests in this file should run for MOR and WIN.
It shouldn't run for Fusion.
*/
/**
 @brief  Same as PowerFailureTest_ShortFiles, but with
 	various combinations of the three extent file configurations (disk-based,
 	partition-based, cluster-based).
 	Test on MOR/PC, not for Fusion.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureBaseChangeTest(void)
{
	return PowerFailureBaseChangeTestEx(1);
}
/**
 @brief   Same as PowerFailureBaseChangeTest but with longer files.  
 			Test on MOR/PC, not for Fusion.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureBaseLongChangeTest(void)
{
	return PowerFailureBaseChangeTestEx(0);
}


static int PowerFailureBaseChangeTestEx(int short_files)
{
	EXTENT_FILE_BASE start_base = EXTENT_FILE_BASED_PARTITION;
//	start_base = EXTENT_FILE_BASED_CLUSTER;
	for (s_WriteBase = start_base; s_WriteBase < EXTENT_FILE_BASES_COUNT; s_WriteBase++){
		for (s_CheckBase = start_base; s_CheckBase < EXTENT_FILE_BASES_COUNT; s_CheckBase++){ 
			printf("\n PowerFailureBaseChangeTest: s_WriteBase = %d, s_CheckBase = %d",
					s_WriteBase, s_CheckBase);
			PowerFailureTestEx1(short_files);
		}
	}
	return 1 ; 
}

/**
 @brief   This function handles many Power Failure Recovery (PFR) cases:
		1. Sanity checks, for ensure PFR did not harm non corrupted files
		2. File which its extent file is not synchronised (fsize of extent file modified but extents were not modified and vice versa)
		3. File which its fsize, FAT and extent file are not synchronized.
	Each internal function here represents one or 2 cases.  Each case includes 4 or 5 examples
	- files with 2 extents, 6 extents, 4098 extents (which is start of the second extents table) 
	and 4102 extents (2 extents table).
  	Test on MOR/PC, not for Fusion.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureTest_ShortFiles(void)
{
	int short_files=1;
	PFRAUX_SetExtentTypeName(TSTAUX_extent_type_by_config());


	PowerFailureTestEx(short_files);

	return 1 ; 
}
/**
 @brief   Same as PowerFailureTest_ShortFiles but with longer files.  
 			Test on MOR/PC, not for Fusion.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureTest_LongFiles(void)
{
	int short_files=0;
	PFRAUX_SetExtentTypeName(TSTAUX_extent_type_by_config());


	PowerFailureTestEx(short_files);

	return 1 ; 
}


/*
This function handles many Power Failure Recovery (PFR) cases:
1. Sunity checks, for ensure PFR did not harm non corrupted files
2. File which its extent file is not synchronised (fsize of extent file modified but extents were not modified and vice versa)
3. File which its fsize, FAT and extent file are not synchronized.
The function can run for short files or long files and can simulates MOR (disk based) or Fusion (partition based).

Each internal function here represents one or 2 cases (and signed whith a number: 1, 2, 3, ...)
Each case includes 4 or 5 examples - files with 2 extents, 6 extents, 4098 extents (which is start of the second extents table) 
and 4102 extents (2 extents table).
The examples signed with a letters (A, B, C, D).
*/
static int PowerFailureTestEx(int short_files)
{
	s_WriteBase = s_CheckBase = TSTAUX_extent_type_by_config();
	return PowerFailureTestEx1(short_files);
}

static int PowerFailureTestEx1(int short_files)
{
	int prepare_files=1, unmount_and_mount=1, check_files=1;
	XTVFSSTATUS status;

	status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
	
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	PowerFailureSanityCheck(prepare_files, unmount_and_mount, check_files, short_files);
	PowerFailureUnSyncExtFile(prepare_files, unmount_and_mount, check_files, short_files);
	PowerFailureUnSyncExtFile2(prepare_files, unmount_and_mount, check_files, short_files);
	PowerFailureDifferentFSizeFiles(prepare_files, unmount_and_mount, check_files, short_files);
	PowerFailureDifferentFATFiles(prepare_files, unmount_and_mount, check_files, short_files);	
	PowerFailureDifferentExtFiles(prepare_files, unmount_and_mount, check_files, short_files);


	/* cleanup: 
	     After running this test, we clean it by formatting according to test_init config configuration.
	*/
	status=TSTAUX_Rebind_format_by_config(WITH_FORMAT);

	return status ; 
}



/*  Accelerate the deletion task, UnmountAndMount */
static int UnmountAndMount(void)
{
	XTVFSSTATUS status;

	AccelerateDeletionTaskTillTheEnd();
	status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
    XTVFS_SetFastMount(XFALSE);

	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	return 1;
}


/*  Accelerate the deletion task, UnmountAndMount */
static int UnmountAndMountFast(void)
{
	XTVFSSTATUS status;

	AccelerateDeletionTaskTillTheEnd();
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

    XTVFS_SetFastMount(XTRUE);

	status = XTVFS_Mount("A:"); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	return 1;
}



/* Delete file and also the its fragmented file (if deleteAlsoFragmentedFile)*/
static XTVFSSTATUS DeleteFile(char* fileName, int deleteAlsoFragmentedFile)
{
	XTVFSSTATUS status1=XTVFS_SUCCEED, status2=XTVFS_SUCCEED;
	char fragmentedFileName[16] = {0};

	status1 = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status1); 
	
	if (deleteAlsoFragmentedFile) {
		PFRAUX_BuildFragmentedFileName(fileName, fragmentedFileName);
		status2 = XTVFS_Delete(fragmentedFileName); 
		CU_ASSERT(XTVFS_SUCCEED == status2); 
	}

	return (status1 | status2);
}

/* 
PowerFailureSanityCheck
@brief Sanity check for PFR
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function should unmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureSanityCheck(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"sntyA.STR","sntyB.STR","sntyC.STR","sntyD.STR","sntyE.STR"};
	char cur_file_name[16] = {0};

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			1 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			1 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			1 E
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: GC end 
			Test algorithm: Free the last 5 clusters - 15 sectors 
					(just an example for free end of used range, the used size and the free range are not aligned to clusters) 
			Size after GC: ((10*3008)-10)-(3*3008)
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 			
			status = PFRAUX_FreeRangeInFile(cur_file_name ,(5*3008)+5, (5*3008)-15);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/* Wait for deletion task to finish free range */
			AccelerateDeletionTaskTillTheEnd();
		}

		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 

			/* 1 A  - No change in size */
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			
			/* 1 B  - No change in size */
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 	

			/* 1 E  -   
			The original file size was ((10*3008)-10) sectors. The gc range is [(5*3008)+5,(10*3008)-10]' (i.e. (5*3008)-15 sctors to free). 
			The range that been actually freed is [6*3008,9*3009], i.e 3 clusters been freed.
			So the file size after GC is ((10*3008)-10)-(3*3008)
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 E ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, ((10*3008))-10-(3*3008)); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 	

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			1 C
			File size: 8192 clusters minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			1 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
				
			/* 1 C	- No change in size */
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 1 D - No change in size */
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
	}
	return 1 ; 
}

/* 
PowerFailureSanityCheckFast
@brief Sanity check for PFR
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function should unmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureSanityCheckFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"sntyA.STR","sntyB.STR","sntyC.STR","sntyD.STR","sntyE.STR"};
	char cur_file_name[16] = {0};

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			1 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			1 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			1 E
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: GC end 
			Test algorithm: Free the last 5 clusters - 15 sectors 
					(just an example for free end of used range, the used size and the free range are not aligned to clusters) 
			Size after GC: ((10*3008)-10)-(3*3008)
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 			
			status = PFRAUX_FreeRangeInFile(cur_file_name ,(5*3008)+5, (5*3008)-15);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/* Wait for deletion task to finish free range */
			AccelerateDeletionTaskTillTheEnd();
		}

		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 

			/* 1 A  - No change in size */
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			
			/* 1 B  - No change in size */
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 	

			/* 1 E  -   
			The original file size was ((10*3008)-10) sectors. The gc range is [(5*3008)+5,(10*3008)-10]' (i.e. (5*3008)-15 sctors to free). 
			The range that been actually freed is [6*3008,9*3009], i.e 3 clusters been freed.
			So the file size after GC is ((10*3008)-10)-(3*3008)
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 E ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, ((10*3008))-10-(3*3008)); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 	

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			1 C
			File size: 8192 clusters minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			1 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureSanityCheck(), prepare the file %s, case 1 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
				
			/* 1 C	- No change in size */
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 1 D - No change in size */
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureSanityCheck(), check the file %s after recover, case 1 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
	}
	return 1 ; 
}


/* 
PowerFailureUnSyncExtFile
@brief check PFR for unsynchronized extetns files
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureUnSyncExtFile(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"sExtA.STR","sExtB.STR","sExtC.STR","sExtD.STR","sExtE.STR","sExtF.STR","sExtG.STR","sExtH.STR","sExtI.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			2 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.
							In this case there are already 2 extents and writing the 3rd extent failed.
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (3) is truncated and the second extent from the 3 last readen extents (2) become EOF.
						 So the size is equal to the origin size.
			*/

			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			2 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (7) is truncated and the second extent from the 3 last readen extents (6) become EOF.
						 So the size is equal to the origin size.
			*/

			
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
							In this case there are already 2 extents and writing the 3rd extent failed.							
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (2) from the 2 last readen extent become EOF.
						 So the size is smaller then the origin allocated size in 1 cluster (since the offset of the last extent been reduced with 1 cluster).
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (6) is truncated and the second extent from the 3 last readen extents (5) become EOF.
						 So the size is smaller then the origin allocated size in 2 clusters.
			*/
			
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			2 A 
			After recover, the addition last extent (3) is truncated and the second extent from the 3 last readen extents (2) become EOF.
			The size is equal to the origin size.
			*/

			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			2 B 
			After recover, the addition last extent (7) is truncated and the second extent from the 3 last readen extents (6) become EOF.
			The size is equal to the origin size.
			*/
			
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			3 A 
			After recover, the last extent (2) from the 2 last readen extent become EOF.
			The size is smaller then the origin allocated size in 1 cluster (since the offset of the last extent been reduced with 1 cluster).
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 9*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			
			/* 
			3 B 
			After recover, the last extent (6) is truncated and the second extent from the 3 last readen extents (5) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/

			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			2 C
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents table.)
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified (and points to the second extent in the new extents table).
			Test algorithm: Add another 2 extents after the last extent which are not represent the EOF. The 2 new extents are in new extent table.
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition 2 last extents (4097-4098) are truncated and the second extent from the 4 last readen extents (4096) become EOF.
						 (actually it's already EOF). So the size is equal to the origin size (before the last writing, which failed).
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			2 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.			
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (4103) is truncated and the second extent from the 3 last readen extent (4102) become EOF.
						 So the size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 C1
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents tables.)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (4096) from the 3 last readen extents is truncated and the second extent from the 3 last 
						 readen extent (4095) become EOF. So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			3 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The 2 last extents (4097-4098) from the 4 last readen extents are truncated and the second extent from the 4 last 
						 readen extent (4096) become EOF. So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			3 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (4102) is truncated and the second extent from the 3 last readen extent (4101) become EOF.
						 So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
				
			/* 
			2 C 
			After recover, the addition 2 last extents (4097-4098) are truncated and the second extent from the 4 last readen extents (4096) become EOF.
			(actually it's already EOF).
			The size is equal to the origin size (before the last writing, which failed).
			*/
			strcpy(cur_file_name, file_names[4]); 	
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			2 D 
			After recover, the addition last extent (4103) is truncated and the second extent from the 3 last readen extent (4102) become EOF.
			The size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[5]);	
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			3 C1 
			After recover, the last extent (4096) from the 3 last readen extents is truncated and the second extent from the 3 last 
			readen extent (4095) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8188*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			3 C2 
			After recover, the 2 last extents (4097-4098) from the 4 last readen extents are truncated and the second extent from the 4 last 
			readen extent (4096) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
						
			/* 
			3 D 
			After recover, the last extent (4102) is truncated and the second extent from the 3 last readen extent (4101) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

	return 1 ; 
}

/* 
PowerFailureUnSyncExtFileFast
@brief check PFR for unsynchronized extetns files
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureUnSyncExtFileFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"sExtA.STR","sExtB.STR","sExtC.STR","sExtD.STR","sExtE.STR","sExtF.STR","sExtG.STR","sExtH.STR","sExtI.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			2 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.
							In this case there are already 2 extents and writing the 3rd extent failed.
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (3) is truncated and the second extent from the 3 last readen extents (2) become EOF.
						 So the size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			2 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (7) is truncated and the second extent from the 3 last readen extents (6) become EOF.
						 So the size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
							In this case there are already 2 extents and writing the 3rd extent failed.							
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (2) from the 2 last readen extent become EOF.
						 So the size is smaller then the origin allocated size in 1 cluster (since the offset of the last extent been reduced with 1 cluster).
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (6) is truncated and the second extent from the 3 last readen extents (5) become EOF.
						 So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			2 A 
			After recover, the addition last extent (3) is truncated and the second extent from the 3 last readen extents (2) become EOF.
			The size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			2 B 
			After recover, the addition last extent (7) is truncated and the second extent from the 3 last readen extents (6) become EOF.
			The size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			3 A 
			After recover, the last extent (2) from the 2 last readen extent become EOF.
			The size is smaller then the origin allocated size in 1 cluster (since the offset of the last extent been reduced with 1 cluster).
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 9*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			
			/* 
			3 B 
			After recover, the last extent (6) is truncated and the second extent from the 3 last readen extents (5) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			2 C
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents table.)
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified (and points to the second extent in the new extents table).
			Test algorithm: Add another 2 extents after the last extent which are not represent the EOF. The 2 new extents are in new extent table.
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition 2 last extents (4097-4098) are truncated and the second extent from the 4 last readen extents (4096) become EOF.
						 (actually it's already EOF). So the size is equal to the origin size (before the last writing, which failed).
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			2 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							extents weren't modified, only fsize of extent file was modified.			
			Test algorithm: Add another extent after the last extent which is not represent the EOF
			After Extent file synchronization: Ext==FAT==fsize
			After recover: The addition last extent (4103) is truncated and the second extent from the 3 last readen extent (4102) become EOF.
						 So the size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 2 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFileByAppend(cur_file_name);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			3 C1
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents tables.)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (4096) from the 3 last readen extents is truncated and the second extent from the 3 last 
						 readen extent (4095) become EOF. So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			3 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The 2 last extents (4097-4098) from the 4 last readen extents are truncated and the second extent from the 4 last 
						 readen extent (4096) become EOF. So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			3 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT and fsize weren't modified, 
							fsize of extent file wasn't modified, only extents were modified.
			Test algorithm: Change the last extent by removing 1 cluster from the offset and adding 1 cluster to the lba. 
					 The result is no EOF extent.
			After Extent file synchronization: Ext<FAT==fsize
			After recover: The last extent (4102) is truncated and the second extent from the 3 last readen extent (4101) become EOF.
						 So the size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureUnSyncExtFile(), prepare the file %s, case 3 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 1, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
				
			/* 
			2 C 
			After recover, the addition 2 last extents (4097-4098) are truncated and the second extent from the 4 last readen extents (4096) become EOF.
			(actually it's already EOF).
			The size is equal to the origin size (before the last writing, which failed).
			*/
			strcpy(cur_file_name, file_names[4]); 	
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			2 D 
			After recover, the addition last extent (4103) is truncated and the second extent from the 3 last readen extent (4102) become EOF.
			The size is equal to the origin size.
			*/
			strcpy(cur_file_name, file_names[5]);	
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 2 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			3 C1 
			After recover, the last extent (4096) from the 3 last readen extents is truncated and the second extent from the 3 last 
			readen extent (4095) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8188*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			3 C2 
			After recover, the 2 last extents (4097-4098) from the 4 last readen extents are truncated and the second extent from the 4 last 
			readen extent (4096) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
						
			/* 
			3 D 
			After recover, the last extent (4102) is truncated and the second extent from the 3 last readen extent (4101) become EOF.
			The size is smaller then the origin allocated size in 2 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureUnSyncExtFile(), check the file %s after recover, case 3 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

	return 1 ; 
}


/* 
PowerFailureUnSyncExtFile2
@brief check PFR for unsynchronized extetns files
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureUnSyncExtFile2(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"nExtA.STR","nExtB.STR","nExtC.STR","nExtD.STR","nExtE.STR","nExtF.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	XI64 two_clusters_in_bytes, zero, two_clusters_to_reduce_in_bytes;
	 	
	 XI64SetLong(&two_clusters_in_bytes,0, 512*3008*2);	/* 2 clusters, in bytes */
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&two_clusters_to_reduce_in_bytes, &zero, &two_clusters_in_bytes);

	 if (shortFiles) {		 
		 if (prepareFiles) {
	 
			 AccelerateDeletionTaskTillTheEnd();
			 
			 /*
			 4 A
			 File size: 4 clusters minus 5 sectors, fragmented, 3 extents
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (3) was truncated in the corruption, extent 2 was not EOF so it was set to EOF in the recover proccess.
						  So the size is 2 clusters (1 extent truncated).
			 */
			 strcpy(cur_file_name, file_names[0]);		 
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 A ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 4, 5); 
			 CU_ASSERT(XTVFS_SUCCEED == status);		 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
			 
			 /*
			 4 B1
			 File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (6) was truncated in the corruption, extent 5 is not EOF so it was trucated in the recover process and the 
						 extent 4 was set to EOF in the recover proccess. So the size is 6 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[1]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 B1 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;

			 /*
			 4 B2
			 File size: 126 clusters minus 14 sectors, fragmented, 65 extents (which is sector boundary, 
			 		 i.e. 64 extents are written in 1 sector and the 65th extent is written in the next sector).
			 Simulate scenario: FAT was modified, fsize wasn't modified,
							 extents were modified, but fsize of extent file wasn't modified.
			 Test algorithm: 1.  Reduce 2 clusters from fsize of the stream
			 		   2. Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext(122cl)<fsize(124cl)<FAT(126cl)
			 After recover: The last extent (65) was truncated in the corruption, extent 64 is not EOF so it was trucated in the recover process and the 
						 extent 63 was set to EOF in the recover proccess. So the size is 122 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[2]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 B2 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 126, 14); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_ChangeFsize(cur_file_name, &two_clusters_to_reduce_in_bytes);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 corrupted_files++;
			 
			 /*
				 If the following line is failed, we created too many files (i.e. more then the size of the
				 list of "files to recover") and the redundant files won't be recovered
			 */
			 CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		 }
		 
		 if (unmountAndMount) {
			 /* Triger the recovery proccess */
				 UnmountAndMount();
			 }
	 
		 if (checkFiles) { /* check the file after recover */ 
	 		 
			 /*
			 4 A 
			 After recover, the last extent (3) was truncated in the corruption, extent 2 was not EOF so it was set to EOF in the recover proccess.
			 The size is 2 clusters (1 extent truncated).
			 */
			 strcpy(cur_file_name, file_names[0]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 A ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 2*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 
			 
			 /* 
			 4 B1 
			 After recover, the last extent (6) was truncated in the corruption, extent 5 is not EOF so it was trucated in the recover process and the 
						 extent 4 was set to EOF in the recover proccess.
			 The size is 6 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[1]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 B1 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 6*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 

			 
			 /* 
			 4 B2
			 After recover, the last extent (65) was truncated in the corruption, extent 64 is not EOF so it was trucated in the recover process and the 
						 extent 63 was set to EOF in the recover proccess.
			 The size is 122 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[2]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 B2 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 122*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
	 
		 }
	 }
	 else { /* long files */
		 if (prepareFiles) {
				 
			 AccelerateDeletionTaskTillTheEnd();
			 
			 /*
			 4 C1
			 File size: 8194 clusters  minus 12 sectors, fragmented, 4099 extents (2 extents tables. 3 extents in the second table)
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (4099) was truncated in the corruption, extent 4098 does not represent EOF and thus extents  
			 			  4098 and 4097 truncated in the recover proccess and extent 4096 become EOF (i.e. we have only 1 extent table now).
			 			  So the size is 8190 clusters (3 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[3]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 C1 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8194, 12); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
			 
			 /*
			 4 C2
			 File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			 Simulate scenario: FAT was modified, fsize was not modified, 
							 extents were modified, fsize of extent file wasn't modified.
			 Test algorithm:     1. Reduce 2 clusters from the stream fsize 
			 			2. Truncate the 2 last extents (i.e all the extents in the second extent table). 
			 			   The previous extent (the last extent in the first table) does not represent the EOF
			 After Extent file synchronization: Ext(8188cl)<fsize(8190cl)<FAT(8192cl)
			 After recover: The last 2 extents (4097-4098) were truncated in the corruption, extent 4096 does not represent EOF and thus extents  
			 			  4096 truncated in the recover proccess and extent 4095 become EOF (i.e. we have only 1 extent table now).
			 			  So the size is 8188 clusters (2 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[4]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 C2 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_ChangeFsize(cur_file_name, &two_clusters_to_reduce_in_bytes);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;

			 /*
			 4 D
			 File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (4102) was truncated in the corruption, extent 4101 does not represent EOF and thus extent 4100
			 			  become EOF. So the size is 8196 clusters (2 extents truncated == 4 clusters).
			 */
			 strcpy(cur_file_name, file_names[5]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 D ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
		 
			 /*
				 If the following line is failed, we created too many files (i.e. more then the size of the
				 list of "files to recover") and the redundant files won't be recovered
			 */
			 CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		 }
			 
		 if (unmountAndMount) {
			 /* Triger the recovery proccess */
				 UnmountAndMount();
			 }
		 
		 if (checkFiles) { /* check the file after recover */ 
		 			 
			 /* 
			 4 C1 
			 After recover, the last extent (4099) was truncated in the corruption, extent 4098 does not represent EOF and thus extents  
			 4098 and 4097 truncated in the recover proccess and extent 4096 become EOF (i.e. we have only 1 extent table now).
			 The size is 8190 clusters (3 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[3]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 C1 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status);

			 
			 /* 
			 4 C2
			 After recover, the last 2 extents (4097-4098) were truncated in the corruption, extent 4096 does not represent EOF and thus extents  
			 4096 truncated in the recover proccess and extent 4095 become EOF (i.e. we have only 1 extent table now).
			 The size is 8188 clusters (2 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[4]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 C2 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8188*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 
			 /* 
			 4 D 
			 After recover, the last extent (4102) was truncated in the corruption, extent 4101 does not represent EOF and thus extent 4100
			  become EOF.
			 The size is 8196 clusters (2 extents truncated == 4 clusters).
			 */
			 strcpy(cur_file_name, file_names[5]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 D ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8196*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
	 
		 }
	 }
	 
	 return 1 ; 

}

/* 
PowerFailureUnSyncExtFile2Fast
@brief check PFR for unsynchronized extetns files
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureUnSyncExtFile2Fast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"nExtA.STR","nExtB.STR","nExtC.STR","nExtD.STR","nExtE.STR","nExtF.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	XI64 two_clusters_in_bytes, zero, two_clusters_to_reduce_in_bytes;
	 	
	 XI64SetLong(&two_clusters_in_bytes,0, 512*3008*2);	/* 2 clusters, in bytes */
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&two_clusters_to_reduce_in_bytes, &zero, &two_clusters_in_bytes);

	 if (shortFiles) {		 
		 if (prepareFiles) {
	 
			 AccelerateDeletionTaskTillTheEnd();
			 
			 /*
			 4 A
			 File size: 4 clusters minus 5 sectors, fragmented, 3 extents
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (3) was truncated in the corruption, extent 2 was not EOF so it was set to EOF in the recover proccess.
						  So the size is 2 clusters (1 extent truncated).
			 */
			 strcpy(cur_file_name, file_names[0]);		 
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 A ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 4, 5); 
			 CU_ASSERT(XTVFS_SUCCEED == status);		 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
			 
			 /*
			 4 B1
			 File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (6) was truncated in the corruption, extent 5 is not EOF so it was trucated in the recover process and the 
						 extent 4 was set to EOF in the recover proccess. So the size is 6 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[1]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 B1 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;

			 /*
			 4 B2
			 File size: 126 clusters minus 14 sectors, fragmented, 65 extents (which is sector boundary, 
			 		 i.e. 64 extents are written in 1 sector and the 65th extent is written in the next sector).
			 Simulate scenario: FAT was modified, fsize wasn't modified,
							 extents were modified, but fsize of extent file wasn't modified.
			 Test algorithm: 1.  Reduce 2 clusters from fsize of the stream
			 		   2. Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext(122cl)<fsize(124cl)<FAT(126cl)
			 After recover: The last extent (65) was truncated in the corruption, extent 64 is not EOF so it was trucated in the recover process and the 
						 extent 63 was set to EOF in the recover proccess. So the size is 122 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[2]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 B2 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 126, 14); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_ChangeFsize(cur_file_name, &two_clusters_to_reduce_in_bytes);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 corrupted_files++;
			 
			 /*
				 If the following line is failed, we created too many files (i.e. more then the size of the
				 list of "files to recover") and the redundant files won't be recovered
			 */
			 CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		 }
		 
		 if (unmountAndMount) {
			 /* Triger the recovery proccess */
				 UnmountAndMount();
			 }
	 
		 if (checkFiles) { /* check the file after recover */ 
	 		 
			 /*
			 4 A 
			 After recover, the last extent (3) was truncated in the corruption, extent 2 was not EOF so it was set to EOF in the recover proccess.
			 The size is 2 clusters (1 extent truncated).
			 */
			 strcpy(cur_file_name, file_names[0]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 A ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 2*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 
			 
			 /* 
			 4 B1 
			 After recover, the last extent (6) was truncated in the corruption, extent 5 is not EOF so it was trucated in the recover process and the 
						 extent 4 was set to EOF in the recover proccess.
			 The size is 6 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[1]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 B1 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 6*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 

			 
			 /* 
			 4 B2
			 After recover, the last extent (65) was truncated in the corruption, extent 64 is not EOF so it was trucated in the recover process and the 
						 extent 63 was set to EOF in the recover proccess.
			 The size is 122 clusters (2 extents truncated).
			 */
			 strcpy(cur_file_name, file_names[2]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 B2 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 122*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
	 
		 }
	 }
	 else { /* long files */
		 if (prepareFiles) {
				 
			 AccelerateDeletionTaskTillTheEnd();
			 
			 /*
			 4 C1
			 File size: 8194 clusters  minus 12 sectors, fragmented, 4099 extents (2 extents tables. 3 extents in the second table)
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (4099) was truncated in the corruption, extent 4098 does not represent EOF and thus extents  
			 			  4098 and 4097 truncated in the recover proccess and extent 4096 become EOF (i.e. we have only 1 extent table now).
			 			  So the size is 8190 clusters (3 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[3]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 C1 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8194, 12); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
			 
			 /*
			 4 C2
			 File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			 Simulate scenario: FAT was modified, fsize was not modified, 
							 extents were modified, fsize of extent file wasn't modified.
			 Test algorithm:     1. Reduce 2 clusters from the stream fsize 
			 			2. Truncate the 2 last extents (i.e all the extents in the second extent table). 
			 			   The previous extent (the last extent in the first table) does not represent the EOF
			 After Extent file synchronization: Ext(8188cl)<fsize(8190cl)<FAT(8192cl)
			 After recover: The last 2 extents (4097-4098) were truncated in the corruption, extent 4096 does not represent EOF and thus extents  
			 			  4096 truncated in the recover proccess and extent 4095 become EOF (i.e. we have only 1 extent table now).
			 			  So the size is 8188 clusters (2 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[4]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 C2 ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_ChangeFsize(cur_file_name, &two_clusters_to_reduce_in_bytes);
			 CU_ASSERT(XTVFS_SUCCEED == status); 			 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;

			 /*
			 4 D
			 File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			 Simulate scenario: FAT and fsize were modified, 
							 extents were modified, only fsize of extent file wasn't modified.
			 Test algorithm: Truncate the last extent. The previous extent does not represent the EOF
			 After Extent file synchronization: Ext<FAT==fsize
			 After recover: The last extent (4102) was truncated in the corruption, extent 4101 does not represent EOF and thus extent 4100
			 			  become EOF. So the size is 8196 clusters (2 extents truncated == 4 clusters).
			 */
			 strcpy(cur_file_name, file_names[5]);
			 printf("**** PowerFailureUnSyncExtFile2(), prepare the file %s, case 4 D ****\n", cur_file_name);
			 status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = PFRAUX_TruncateExtentFile(cur_file_name);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 corrupted_files++;
		 
			 /*
				 If the following line is failed, we created too many files (i.e. more then the size of the
				 list of "files to recover") and the redundant files won't be recovered
			 */
			 CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		 }
			 
		 if (unmountAndMount) {
			 /* Triger the recovery proccess */
				 UnmountAndMount();
			 }
		 
		 if (checkFiles) { /* check the file after recover */ 
		 			 
			 /* 
			 4 C1 
			 After recover, the last extent (4099) was truncated in the corruption, extent 4098 does not represent EOF and thus extents  
			 4098 and 4097 truncated in the recover proccess and extent 4096 become EOF (i.e. we have only 1 extent table now).
			 The size is 8190 clusters (3 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[3]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 C1 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status);

			 
			 /* 
			 4 C2
			 After recover, the last 2 extents (4097-4098) were truncated in the corruption, extent 4096 does not represent EOF and thus extents  
			 4096 truncated in the recover proccess and extent 4095 become EOF (i.e. we have only 1 extent table now).
			 The size is 8188 clusters (2 extents truncated == 4 clusers).
			 */
			 strcpy(cur_file_name, file_names[4]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 C2 ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8188*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 
			 /* 
			 4 D 
			 After recover, the last extent (4102) was truncated in the corruption, extent 4101 does not represent EOF and thus extent 4100
			  become EOF.
			 The size is 8196 clusters (2 extents truncated == 4 clusters).
			 */
			 strcpy(cur_file_name, file_names[5]);
			 printf("**** PowerFailureUnSyncExtFile2(), check the file %s after recover, case 4 D ****\n", cur_file_name);
			 status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8196*3008); 
			 CU_ASSERT(XTVFS_SUCCEED == status); 
			 status = DeleteFile(cur_file_name, 1);
			 CU_ASSERT(XTVFS_SUCCEED == status); 
	 
		 }
	 }
	 
	 return 1 ; 

}


/* 
PowerFailureDifferentFSizeFiles
@brief check PFR when fsize is different (smaller then FAT and EXT file or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentFSizeFiles(int prepareFiles, int unmountAndMount,
				int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dFszA.STR","dFszB.STR","dFszC.STR","dFszD.STR","dFszE.STR","dFszF.STR","dFszG.STR","dFszH.STR","dFszI.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*7000);	/* 7000 sectors are more then 2 clusters and used to simulate new allocation */
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*  Check no fixing of old files (= Orchid files, i.e. files whith last extent offset aligned to sector) while PFR.
				Do it by creating X old files, which X is more then the size of the list of "files to recover".
				Then create new file that should be recovered (case 5 A) and ensure that the list is not full with the
				old files (that sholdn't be recovered) and that the new file (5 A) is recovered.
			*/
			if((s_WriteBase!= EXTENT_FILE_BASED_CLUSTER) &&(s_CheckBase!= EXTENT_FILE_BASED_CLUSTER)){
			PFRAUX_CreateOrchidFiles();
			}
			
			/*
			5 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			5 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			
			strcpy(cur_file_name, file_names[1]);					
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			6 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		  			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 10 clusters.
			*/	
			strcpy(cur_file_name, file_names[2]);			
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 

			/* Delete the old files we created */
			if((s_WriteBase!= EXTENT_FILE_BASED_CLUSTER) &&(s_CheckBase!= EXTENT_FILE_BASED_CLUSTER)){
			PFRAUX_DeleteOrchidFiles();
			}
			
			/*
			5 A 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			5 B 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			6 A 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 10*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			6 B 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);	
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 10*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {

			/*
			5 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
					  In this case, fsize point to the first extent table now.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			5 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[5]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 C1
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents tables.)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
		 			  the updated fsize points to the second extents table.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			6 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8192 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8200 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
			
			/* 
			5 C 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[4]); 	
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			5 D 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[5]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			6 C1 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			6 C2
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8192 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8192*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			
			/* 
			6 D 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8200 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8200*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

 	return 1 ; 
}

/* 
PowerFailureDifferentFSizeFilesFast
@brief check PFR when fsize is different (smaller then FAT and EXT file or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentFSizeFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dFszA.STR","dFszB.STR","dFszC.STR","dFszD.STR","dFszE.STR","dFszF.STR","dFszG.STR","dFszH.STR","dFszI.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*7000);	/* 7000 sectors are more then 2 clusters and used to simulate new allocation */
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*  Check no fixing of old files (= Orchid files, i.e. files whith last extent offset aligned to sector) while PFR.
				Do it by creating X old files, which X is more then the size of the list of "files to recover".
				Then create new file that should be recovered (case 5 A) and ensure that the list is not full with the
				old files (that sholdn't be recovered) and that the new file (5 A) is recovered.
			*/
			PFRAUX_CreateOrchidFiles();
			
			/*
			5 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			5 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			
			strcpy(cur_file_name, file_names[1]);					
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			6 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		  			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 10 clusters.
			*/	
			strcpy(cur_file_name, file_names[2]);			
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 B
			File size: 10 clusters	minus 10 sectors, fragmented, 6 extents
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 

			/* Delete the old files we created */
			PFRAUX_DeleteOrchidFiles();
			
			/*
			5 A 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			5 B 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			6 A 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 10*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			6 B 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 10 clusters.
			*/
			strcpy(cur_file_name, file_names[3]);	
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 10*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {

			/*
			5 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
					  In this case, fsize point to the first extent table now.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			5 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: fsize < FAT == Ext
							Ext file and FAT were modified, fsize wasn't modified.
			Test algorithm: Change the Fsize of the stream: reduce 7000 sectors which is more then 2 clusters and represent new allocation.
					  Fsize is not updated with the new allocation.
			After recover: 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
						So the size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[5]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 5 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 C1
			File size: 8190 clusters  minus 12 sectors, fragmented, 4096 extents (1 full extents tables.)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
		 			  the updated fsize points to the second extents table.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			6 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8192 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			6 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: fsize > FAT == Ext
							Ext file and FAT weren't modified, only fsize was modified.
			Test algorithm: Change the Fsize of the stream: add 7000 sectors which is more then 2 clusters and represent new allocation.
		 			  FAT and extents file are not updated with the new allocation.
			After recover: fsize is truncate to fit the FAT and the Ext.
						So the size is 8200 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentFSizeFiles(), prepare the file %s, case 6 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
			
			/* 
			5 C 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[4]); 	
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			5 D 
			After recover, 2 clusters were cut from the Ext file and the FAT in order to fit FSize.
			The size is equal to the origin size minus 7000 sectors.
			*/
			strcpy(cur_file_name, file_names[5]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 5 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17-7000); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/*
			6 C1 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			6 C2
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8192 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8192*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			
			/* 
			6 D 
			After recover, fsize is truncate to fit the FAT and the Ext.
			The size is 8200 clusters.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentFSizeFiles(), check the file %s after recover, case 6 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8200*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

 	return 1 ; 
}


/* 
PowerFailureDifferentFATFiles
@brief check PFR when FAT is different (smaller then fsize and EXT file or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentFATFiles(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dFatA.STR","dFatB.STR","dFatC.STR","dFatD.STR","dFatE.STR","dFatF.STR","dFatG.STR","dFatH.STR","dFatI.STR","dFatJ.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*3008*2);
	 
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			7 A1
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the 8th index
			After recover: The 8th cluster in the chain is become EOF.
						So the size is only 8 cluster (EOF).
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 A2
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the 8th index  
			After recover: The 8th cluster in the chain is become EOF.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			7 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the 8th index  
			After recover: The 8th cluster in the chain is stay EOF.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			8 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also reduce 2 clusters from last extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SpoilExtentFile(cur_file_name, 2, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			8 B
			File size: 10 clusters  minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			7 A1
			After recover, The 8th cluster in the chain is become EOF.
			The size is only 8 cluster (EOF).
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/*
			7 A2
			After recover, The 8th cluster in the chain is become EOF.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 A2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");
		
			/* 
			7 B 
			After recover, The 8th cluster in the chain is stay EOF.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/*
			8 A 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");
			
			/* 
			8 B 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8 clusters minus 10 sectors.
			*/
			
			strcpy(cur_file_name, file_names[4]);					
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		WaitFreeSpaceTaskEnd("A:");

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			7 C1
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the index number 8190
			After recover: The cluster index 8190 in the chain is stay EOF.
						So the size is 8190 clusters.
			*/			
			strcpy(cur_file_name, file_names[5]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8190);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the index number 8190
			After recover: The cluster index 8190 in the chain is become EOF.
						So the size is 8190 clusters.
			*/			
			strcpy(cur_file_name, file_names[6]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8190);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the index number 8198
			After recover: The cluster index 8198 in the chain is become EOF.
						So the size is 8198 clusters.
			*/		
			strcpy(cur_file_name, file_names[7]);					
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8198);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			8 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the 2 last extents (which represent 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8190 clusters minus 12 sectors.
			*/		
			strcpy(cur_file_name, file_names[8]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
			8 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8198 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
			/* 
			7 C1 
			After recover, The cluster index 8190 in the chain is stay EOF.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/* 
			7 C2 
			After recover, The cluster index 8190 in the chain is become EOF.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/* 
			7 D 
			After recover, The cluster index 8198 in the chain is become EOF.
			The size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/*
			8 C 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8190 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");

			/*
			8 D 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8198 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8198*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			WaitFreeSpaceTaskEnd("A:");
		}
	}

	return 1 ; 
}

/* 
PowerFailureDifferentFATFilesFast
@brief check PFR when FAT is different (smaller then fsize and EXT file or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentFATFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dFatA.STR","dFatB.STR","dFatC.STR","dFatD.STR","dFatE.STR","dFatF.STR","dFatG.STR","dFatH.STR","dFatI.STR","dFatJ.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*3008*2);
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			7 A1
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the 8th index
			After recover: The 8th cluster in the chain is become EOF.
						So the size is only 8 cluster (EOF).
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 A2
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the 8th index  
			After recover: The 8th cluster in the chain is become EOF.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			7 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the 8th index  
			After recover: The 8th cluster in the chain is stay EOF.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			8 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also reduce 2 clusters from last extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, (-3008)*2, (-3008)*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			8 B
			File size: 10 clusters  minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			7 A1
			After recover, The 8th cluster in the chain is become EOF.
			The size is only 8 cluster (EOF).
			*/
			strcpy(cur_file_name, file_names[0]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 A1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			7 A2
			After recover, The 8th cluster in the chain is become EOF.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 A2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		
			/* 
			7 B 
			After recover, The 8th cluster in the chain is stay EOF.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			8 A 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			8 B 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8 clusters minus 10 sectors.
			*/
			
			strcpy(cur_file_name, file_names[4]);					
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			7 C1
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set EOF in the FAT chain in the index number 8190
			After recover: The cluster index 8190 in the chain is stay EOF.
						So the size is 8190 clusters.
			*/			
			strcpy(cur_file_name, file_names[5]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_SetEOFInFatCluster(cur_file_name, 8190);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 C2
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the index number 8190
			After recover: The cluster index 8190 in the chain is become EOF.
						So the size is 8190 clusters.
			*/			
			strcpy(cur_file_name, file_names[6]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8190);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			7 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT < fsize == Ext
							Ext file and Fsize were modified, FAT wasn't modified.
			Test algorithm: Set zero in the FAT chain in the index number 8198
			After recover: The cluster index 8198 in the chain is become EOF.
						So the size is 8198 clusters.
			*/		
			strcpy(cur_file_name, file_names[7]);					
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 7 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ZeroFatCluster(cur_file_name, 8198);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;

			/*
			8 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the 2 last extents (which represent 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8190 clusters minus 12 sectors.
			*/		
			strcpy(cur_file_name, file_names[8]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
			8 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT > fsize == Ext
							Ext file and Fsize weren't modified, only FAT was modified.
			Test algorithm: decrease fsize with 2 clusters and also trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent
			After recover: FAT is truncated to fit fsize and the Ext.
						So the size is 8198 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);			
			printf("**** PowerFailureDifferentFATFiles(), prepare the file %s, case 8 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeFsize(cur_file_name, &delta_to_reduce_in_bytes);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
			/* 
			7 C1 
			After recover, The cluster index 8190 in the chain is stay EOF.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/* 
			7 C2 
			After recover, The cluster index 8190 in the chain is become EOF.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/* 
			7 D 
			After recover, The cluster index 8198 in the chain is become EOF.
			The size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 7 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			8 C 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8190 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

			/*
			8 D 
			After recover, FAT is truncated to fit fsize and the Ext.
			The size is 8198 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);
			printf("**** PowerFailureDifferentFATFiles(), check the file %s after recover, case 8 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8198*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
	}

	return 1 ; 
}



/* 
PowerFailureDifferentExtFiles
@brief check PFR when Ext file is different (smaller then fsize and FAT or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentExtFiles(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dExtA.STR","dExtB.STR","dExtC.STR","dExtD.STR","dExtE.STR","dExtF.STR","dExtG.STR","dExtH.STR","dExtI.STR","dExtJ.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*3008*2);
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			9 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: reduce 2 clusters from last extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8 clusters.
			*/
			
			strcpy(cur_file_name, file_names[0]);			
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_SpoilExtentFile(cur_file_name, 2, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			9 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
			10 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 B1
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.		
			Test algorithm: Add 2 clusters to last extent.
					 	  The new allocation is in sequence to the last 2 clusters (i.e. last extent is modified, no new extent).
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 B1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 B2
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add new extent of 2 clusters and set it as EOF  
					 	  The new extent's lba is 2 clusters after the previous one, i.e. we assumes the file is fragmeneted each 2 clusters.
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 B2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			PFRAUX_AddExtentAndSetItEOF(cur_file_name, 2, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			9 A
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			9 B 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 A 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 B1 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 B1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 B2 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 B2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			9 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last 2 extents (which represents 2 clusters) and set the EOF in the previous extent	
					  which is the last extent in the first extents table.
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			9 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);	
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 C1
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  	
		 			 	  The new allocation is in sequence to the last 2 clusters (i.e. last extent is modified, no new extent).
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8192 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 C2
			File size: 8190 clusters  minus 15 sectors, fragmented, 4096 extents (1 full extent table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 new extents (one of them is copy of the previous last extent) of 2 clusters and set it as EOF	
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8190 clusters minus 15 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 15); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			PFRAUX_AddExtentAndSetItEOF(cur_file_name, 2, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8200 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
		
			/* 
			9 C 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]); 	
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			9 D 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 C1 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8192 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 C2 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8190 clusters minus 15 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-15); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 D 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8200 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

	return 1 ; 
}

/* 
PowerFailureDifferentExtFilesFast
@brief check PFR when Ext file is different (smaller then fsize and FAT or bigger)
	This function can be used for create the files and / or check the files after unmount + mount
	Stages:
	  Create corrupted files
	  Unmount + mount
	  Check the files are valid, by append 10 cluster to the files and check it size
	  Delete the files
	@param[in] prepareFiles 1 if this function should create the corrupted files 
	@param[in] checkFiles 1  if this function should check the files
	@param[in] unmountAndMount 1  if this function shouldunmount + mount
	@param[in] shortFiles 1  if this function should create / check short files, 0 for big files
	
	@return int 
*/
static int PowerFailureDifferentExtFilesFast(int prepareFiles, int unmountAndMount, int checkFiles, int shortFiles)
{
	XTVFSSTATUS status;
	char* file_names[] = {"dExtA.STR","dExtB.STR","dExtC.STR","dExtD.STR","dExtE.STR","dExtF.STR","dExtG.STR","dExtH.STR","dExtI.STR","dExtJ.STR"};
	char cur_file_name[16] = {0};
	int corrupted_files=0;				/* This for ensure we don't corrupt more files then the size 
										     of the list of "files to recover" (the redundant files won't be recovered) */
	 XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;
											  
	 XI64SetLong(&delta_in_bytes,0, 512*3008*2);
	 XI64SetLong(&zero,0, 0);
	 XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);

	if (shortFiles) {		
		if (prepareFiles) {

			AccelerateDeletionTaskTillTheEnd();
			
			/*
			9 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: reduce 2 clusters from last extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8 clusters.
			*/
			
			strcpy(cur_file_name, file_names[0]);			
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeLastExtent(cur_file_name, (-3008)*2, (-3008)*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			9 B
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 B ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			/*
			10 A
			File size: 10 clusters in sequence minus 5 sectors, 2 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[2]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 A ****\n", cur_file_name);
			status = PFRAUX_CreateSequenceFile(cur_file_name, 10, 5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 		
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 B1
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.		
			Test algorithm: Add 2 clusters to last extent.
					 	  The new allocation is in sequence to the last 2 clusters (i.e. last extent is modified, no new extent).
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 B1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 B2
			File size: 10 clusters minus 10 sectors, fragmented, 6 extents
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add new extent of 2 clusters and set it as EOF  
					 	  The new extent's lba is 2 clusters after the previous one, i.e. we assumes the file is fragmeneted each 2 clusters.
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 B2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			PFRAUX_AddExtentAndSetItEOF(cur_file_name, 2, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
		
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}

		if (checkFiles) { /* check the file after recover */ 
		
			/*
			9 A
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[0]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			9 B 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8 clusters.
			*/
			strcpy(cur_file_name, file_names[1]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 B ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 A 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 5 sectors.
			*/
			strcpy(cur_file_name, file_names[2]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 A ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-5); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 0);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 B1 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[3]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 B1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 B2 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 10 clusters minus 10 sectors.
			*/
			strcpy(cur_file_name, file_names[4]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 B2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (10*3008)-10); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}
	else { /* long files */
		if (prepareFiles) {
				
			AccelerateDeletionTaskTillTheEnd();
			
			/*
			9 C
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last 2 extents (which represents 2 clusters) and set the EOF in the previous extent	
					  which is the last extent in the first extents table.
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 C ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			9 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT == fsize > Ext
							FAT and Fsize were modified, Ext file wasn't modified.
			Test algorithm: trucate the last extent (which represents 2 clusters) and set the EOF in the previous extent  
			After recover: FAT and fsize are truncated to fit the Ext.
						So the size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);	
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 9 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_TruncateExtentFileAndSetEOF(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 C1
			File size: 8192 clusters  minus 12 sectors, fragmented, 4098 extents (2 extents tables. 2 extents in the second table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  	
		 			 	  The new allocation is in sequence to the last 2 clusters (i.e. last extent is modified, no new extent).
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8192 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[7]);
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 C1 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8192, 12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 C2
			File size: 8190 clusters  minus 15 sectors, fragmented, 4096 extents (1 full extent table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 new extents (one of them is copy of the previous last extent) of 2 clusters and set it as EOF	
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8190 clusters minus 15 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 C2 ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8190, 15); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			PFRAUX_AddExtentAndSetItEOF(cur_file_name, 2, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
			10 D
			File size: 8200 clusters minus 17 sectors, fragmented, 4102 extents (2 extents tables. 6 extents in the second table)
			Simulate scenario: FAT == fsize < Ext
							FAT and Fsize weren't modified, only Ext file was modified.
			Test algorithm: Add 2 clusters to last extent  
			After recover: Ext file is truncated to fit fsize and FAT.
						So the size is 8200 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);		
			printf("**** PowerFailureDifferentExtFiles(), prepare the file %s, case 10 D ****\n", cur_file_name);
			status = PFRAUX_CreateFragmentedFile(cur_file_name, 8200, 17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = PFRAUX_ChangeLastExtent(cur_file_name, 3008*2, 3008*2);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			corrupted_files++;
			
			/*
				If the following line is failed, we created too many files (i.e. more then the size of the
				list of "files to recover") and the redundant files won't be recovered
			*/
			CU_ASSERT(corrupted_files <= CHKDSK_GetMaxNumberOfFilesToRecover()); 
		}
			
		if (unmountAndMount) {
			/* Triger the recovery proccess */
				UnmountAndMount();
			}
		
		if (checkFiles) { /* check the file after recover */ 
		
			/* 
			9 C 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8190 clusters.
			*/
			strcpy(cur_file_name, file_names[5]); 	
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 C ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8190*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			9 D 
			After recover, FAT and fsize are truncated to fit the Ext.
			The size is 8198 clusters.
			*/
			strcpy(cur_file_name, file_names[6]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 9 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, 8198*3008); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 C1 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8192 clusters minus 12 sectors.
			*/
			strcpy(cur_file_name, file_names[7]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 C1 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8192*3008)-12); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/*
			10 C2 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8190 clusters minus 15 sectors.
			*/
			strcpy(cur_file_name, file_names[8]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 C2 ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8190*3008)-15); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			
			/* 
			10 D 
			After recover, Ext file is truncated to fit fsize and FAT.
			The size is 8200 clusters minus 17 sectors.
			*/
			strcpy(cur_file_name, file_names[9]);		
			printf("**** PowerFailureDifferentExtFiles(), check the file %s after recover, case 10 D ****\n", cur_file_name);
			status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (8200*3008)-17); 
			CU_ASSERT(XTVFS_SUCCEED == status); 
			status = DeleteFile(cur_file_name, 1);
			CU_ASSERT(XTVFS_SUCCEED == status); 

		}
	}

	return 1 ; 
}

/**
 @brief  Check extent file corruption by zero out two last extents 
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureTest0(void)
{
	char cur_file_name[16] = "A.STR";
	XTVFSSTATUS status = XTVFS_ERROR;
	status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 0); 
	CU_ASSERT(XTVFS_SUCCEED == status); 		
	status = PFRAUX_LastExtent0(cur_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	UnmountAndMount();
	status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (6*3008)); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = DeleteFile(cur_file_name, 1);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return 1 ; 
}
/**
 @brief  Same as PowerFailureTest0.  I would guess that you could
 		replace the call to UnmountAndMount() with UnmountAndMountFast()
 		and then this test would run a bit faster.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int PowerFailureTest0Fast(void)
{
	char cur_file_name[16] = "A.STR";
	XTVFSSTATUS status = XTVFS_ERROR;
	status = PFRAUX_CreateFragmentedFile(cur_file_name, 10, 0); 
	CU_ASSERT(XTVFS_SUCCEED == status); 		
	status = PFRAUX_LastExtent0(cur_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	UnmountAndMount();
	status = PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(cur_file_name, (6*3008)); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = DeleteFile(cur_file_name, 1);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return 1 ; 
}

void AccelerateDeletionTaskTillTheEnd()
{
	XTVFSSTATUS status = XTVFS_ERROR;

	while (status != XTVFS_SUCCEED){
		status = PFRAUX_AccelerateDeletionTaskTillTheEnd();
	}
}
