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
#include "nds_ATA_Wrapper.h"
#include "xtvfs_test_support.h"
#include "xtvfs_internal_test_support.h"
#include "format_auxiliaries.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20  
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static char base_dir_name[] = "A:\\dir";
static char base_file_name[] = "A:\\file";
static const int s_num_of_dirs_and_files = 10;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int CorruptSector(MSD_DEVICE_ID deviceId, XSECTOR corrupted_sector_location);

static void FillRootDir(void);
static void UnmountUnbind(char* drive_letter);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
	FormatAfterInitFail
	testing the scenario of format after xtvfs init operation fails in mount phase.

	xtvfs_init includes two parts: 
	1. xtvfs initialization  by  XTVFS_InitOnly()  
	2. bind and mount by BindAndMountInternalDisk()
	xtvfs_format includes call to XTVFS_InitOnly() in case it wasn't called yet.
	XTVFS_InitOnly() should be called only once!!!

	we want to check that if xtvfs_init fails in mount operation,
	xtvfs_format will succeed and won't call XTVFS_InitOnly again.
	the test alose check the new API XTVFS_IsMounted.

	in order to reproduce this scenario, we divided the test for two.
	This tests will run in two separate running (has to be manual):

	FormatAfterInitFail_part1 -corrupt the disk :
	
		a. format the disk  (by init_tests)
		b. do corruption in the root dir (so mount will fail)
	<<<<<<<< run in suite with init_tests >>>>>>>>>>>>>>
	<<<<<<<< do corruption and doesn't clean after >>>>>>

	FormatAfterInitFail_part2 -run the scenario : 
	
		a. call XTVFS_Init  --> failure cause mount fails
		b. format the disk  --> success
	<<<<<<<< run in suite alone without init_tests >>>>>>>>
	<<<<<<<< run only after part1 and reboot >>>>>>>>>>>

	see MSCQ718921: format fails in case xtvfs_init falis on mount-fixing CQ:704297

	doesn't run in fusion.
*/


/*
	FormatAfterInitFail_part1 -corrupt the disk :
	
		a. format the disk  (by init_tests)
		b. do corruption in the root dir (so mount will fail)
	<<<<<<<< run in suite with init_tests >>>>>>>>>>>>>>
	<<<<<<<< do corruption and doesn't clean after >>>>>>

*/
/**
 @brief  Testing the scenario of format after xtvfs init operation fails in mount phase.
 		 Manual test- this is part1.  Not for Fusion.  Does not cleanup.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int FormatAfterInitFail_part1(void)
{
	XSTATUS 		stat;
	int 			res;
	char* 			drive_letter = "A:";
	MSD_DEVICE_ID 	deviceId = -1;
	XSECTOR		 	rootdir_start;
	xtvfsFile 		handle_2_close;
	char 			DeviceName[DEVICE_NAME_BUFFER_SIZE];
	int 			pIsMounted = -1;

	/* check XTVFS_IsMounted API */
	stat = XTVFS_IsMounted(NULL,&pIsMounted);
	CU_ASSERT(pIsMounted == 1);
	stat = XTVFS_IsMounted("A:",&pIsMounted);
	CU_ASSERT(pIsMounted == 1);
	stat = XTVFS_IsMounted("B:",&pIsMounted);
	CU_ASSERT(stat != XTVFS_SUCCEED);
	
	MSD_HIGH_GetInternalDeviceName(DeviceName, DEVICE_NAME_BUFFER_SIZE); 
	stat = MSD_HIGH_GetIdFromString(DeviceName, &deviceId);
	CU_ASSERT_FATAL(stat == XSTATUS_OK);

	/* Create some directories and files under root */
	FillRootDir();

	rootdir_start = XITS_GetStart(drive_letter, XTVFS_DISK_REGION_ROOTDIR);

	/* Corrupt the root in the first sector */
	res = CorruptSector(deviceId, rootdir_start);
	CU_ASSERT(res == XSTATUS_OK);

	return 1 ; 
}

/*
	FormatAfterInitFail_part2 -run the scenario : 
	
		a. call XTVFS_Init  --> failure cause mount fails
		b. format the disk  --> success
	<<<<<<<< run in suite alone without init_tests >>>>>>>>
	<<<<<<<< run only after part1 and reboot >>>>>>>>>>>

*/
/**
 @brief  Testing the scenario of format after xtvfs init operation fails in mount phase.
 		 Manual test- this is part2.  Not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int FormatAfterInitFail_part2(void)
{
	XSTATUS 		stat;
	int 			res;
	char* 			drive_letter = "A:";
	int 			pIsMounted = -1;

#ifdef MOR_TEST 
	OSInit();
#endif

	/* assert remount failure */
	res = XTVFS_Init();
	CU_ASSERT(res != XTVFS_SUCCEED);
	/* check XTVFS_IsMounted API */
	res = XTVFS_IsMounted(NULL,&pIsMounted);
	CU_ASSERT(pIsMounted == 0);
	res = XTVFS_IsMounted("A:",&pIsMounted);
	CU_ASSERT(pIsMounted == 0);
	
	/* assert format succeed */
	res = XTVFS_Format(drive_letter);
	CU_ASSERT(res == XTVFS_SUCCEED);

	/* check XTVFS_IsMounted API */
	res = XTVFS_IsMounted(NULL,&pIsMounted);
	CU_ASSERT(pIsMounted == 1);
	res = XTVFS_IsMounted("A:",&pIsMounted);
	CU_ASSERT(pIsMounted == 1);

	return 1 ; 
}



/* 
     InitErrorCodeForFormatTest
     check XTVFS_Init (BindAndMountInternalDisk) error code in case format is needed.
     in this case, we expect:
     1. XTVFS_E_PARTITION error code 
     2. the format operation should succeed 

     the test:
     	1. format is needed due to corruption 
     		a. corrupt boot sector 
     		b. bind and mount  --> XTVFS_E_PARTITION
     		c. format -->  XTVFS_SUCCEED
     	2. format is needed due to bad sector 
     		a. create bad sector in root dir and copy
     		b. bind and mount  --> XTVFS_E_PARTITION
     		c. format -->  XTVFS_SUCCEED

	see CQ1072894
*/
/**
 @brief  Test case of XTVFS_Init returns error code and should do a format operation.
 		 This happens whene you have a corrupt boot sector, or bad sector.
 		 Not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int InitErrorCodeForFormatTest(void)
{
	XTVFSSTATUS 		status;
	XSTATUS				res;
	MSD_DEVICE_ID 	msd_dev_id = -1;

	char* 			drive_letter = "A:";
	char 			device_name[DEVICE_NAME_BUFFER_SIZE];

	/* init device name */
	MSD_HIGH_GetInternalDeviceName(device_name, DEVICE_NAME_BUFFER_SIZE); 

	/* 1. format is needed due to corruption  **/
	res = MSD_HIGH_GetIdFromString(device_name, &msd_dev_id);
	CU_ASSERT(res == XSTATUS_OK);
	
	/* a. corrupt boot sector */
	CorruptSector(msd_dev_id, XITS_GetStart(drive_letter, XTVFS_DISK_REGION_BOOT_SECTOR));
	/* b. bind and mount  --> XTVFS_E_PARTITION */
	
	status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
	CU_ASSERT(status == XTVFS_E_PARTITION);
	/* c. format -->  XTVFS_SUCCEED */
	status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(status == XTVFS_SUCCEED);


	/* 2. format is needed due to bad sector  **/
	res = MSD_HIGH_GetIdFromString(device_name, &msd_dev_id);
	CU_ASSERT(res == XSTATUS_OK);
	
	/* a. create bad sector in root dir and copy & check that bad sectors were created */
	
	status=XITS_CreateBadSector(msd_dev_id,XITS_GetStart(drive_letter, XTVFS_DISK_REGION_ROOTDIR));
	CU_ASSERT(res == XSTATUS_OK);
	
	status=XITS_CreateBadSector(msd_dev_id,XITS_GetStart(drive_letter, XTVFS_DISK_REGION_ROOTDIR_CPY));
	CU_ASSERT(res == XSTATUS_OK);
	
	/* b. bind and mount  --> XTVFS_E_PARTITION */

	status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
	CU_ASSERT(status == XTVFS_E_PARTITION);
	

	/* c. format -->  XTVFS_SUCCEED */

	status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(status == XTVFS_SUCCEED);

	return 1 ; 
}


/**  @brief corrupt a sector by writing garbage to it
	
  @param[in] deviceId The corresponding device ID
  @param[in] corrupted_sector_location where to make the 
             corrupted sector. The address is absolute.
  @return int - the write status
*/
static int CorruptSector(MSD_DEVICE_ID deviceId, XSECTOR corrupted_sector_location)
{
	int res;
	char buf[] = 
		"ÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿ";

	res = MSD_HIGH_Write(deviceId,corrupted_sector_location, buf,1);
	CU_ASSERT_FATAL(res == XSTATUS_OK);

	return res;
}

/*
	This function create 10 directories and 10 files under root.
	Each root ector contain 16 entries, so here
	we have 2 sectors in the root (20 entries).
*/
static void FillRootDir(void) 
{
	XTVFSSTATUS stat;
	xtvfsFile 	handle; 
	int			i;
	char        dir_name[30], stream_name[30];
	char 		*buf, buf2[1024];
	int 		bytesWritten;
	
	buf = (char*)(((((int)buf2) + 511)/512)*512);	/*Aligned the buffer */
	
	/*Create dirs and files in a loop under the root*/
	for (i=0; i<s_num_of_dirs_and_files; i++) {
		sprintf(dir_name,"%s%d",base_dir_name,i);
		sprintf(stream_name,"%s%d.str",base_file_name,i);

		stat = XTVFS_MkDir(dir_name);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
		
		stat = XTVFS_Open(stream_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle); 
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
		/* Write something*/
		stat = XTVFS_WriteEx  (handle, buf, 512, &bytesWritten)  ;
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
		/* close the file */
		stat = XTVFS_Close(handle) ;
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	}
}

static void UnmountUnbind(char* drive_letter){

	XTVFSSTATUS 		status;

	status = XTVFS_UnMount(drive_letter, 0);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_UnBind(drive_letter);
	CU_ASSERT(status == XTVFS_SUCCEED);

}


