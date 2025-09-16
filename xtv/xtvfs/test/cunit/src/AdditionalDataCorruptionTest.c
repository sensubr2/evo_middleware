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
#include "format_auxiliaries.h"
#include "xtvfs_test_support.h"
#include "xtvfs_internal_test_support.h"
#include "msd_high.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20  
#define ADDITIONAL_DATA_MAGIC_NUMBER    (0x58465341)  /* "XFSA" */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char*			s_drive_letter = "A:";
static MSD_DEVICE_ID	s_deviceId = -1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void testAndCheck(LBA *additional_data, int corrupt1, int corrupt2, int corrupt3);

static void corruptLba(LBA lba, int val);

static void compare(LBA *additional_data, int is_valid_magic);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Test what happens when one or more of the sectors where Additional Data 
  		is stored is corrupt.  Make sure we recover appropriately.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
/*	AdditionalDataCorruptionTest:
	
	on format:
	additional data is written to the disk
	correct magic number indicate more information in other fields of AdditionalData sector.
	if no additional data, then write 0 to magic number (invalid). This will aviod reading additional 
	data from the disk. See mount below.

	on mount:
	if valid magic number found  - additional data will be taken form the disk .
	if not - default additional data will be taken form the software.

	the test check recovery in case of inconsistency of additional data sector and it backups:

	1. corrupt one of the sectors and  check recovery
	2. corrupt two of the sectors  (with equal values) and check recovery
	3. corrupt two of the sectors (with diff values) and check recovery
	4. corrupt all the sectors (with diff values) and check consistency
	5. corrupt all the sectors (with equal values) and check consistency

	Always returns 1.

*/
int AdditionalDataCorruptionTest(void)
{
	char 			DeviceName[DEVICE_NAME_BUFFER_SIZE];
	XSTATUS 		xstatus;
	int				pPartInfoBagHandle = -1;
	LBA 			additional_data[3];

	/*
	    format the disk with 4k layout so additional data will be set in the disk with vaid magic number
	*/
	MSD_HIGH_GetInternalDeviceName(DeviceName, DEVICE_NAME_BUFFER_SIZE); 
	xstatus =TSTAUX_Rebind_format_by_config(WITH_FORMAT);

	/* get location of:
		[0] - additional data
		[1] - backup 
		[2] - 4k_backup  
	*/
	xstatus = MSD_HIGH_GetIdFromString(DeviceName, &s_deviceId);
	CU_ASSERT_FATAL(xstatus == XSTATUS_OK);
	additional_data[0] = XITS_GetStart(s_drive_letter, XTVFS_DISK_REGION_ADDITIONAL);
	additional_data[1] = additional_data[0] + 1;
	additional_data[2] = additional_data[0] + XTVFS_4K_LAYOUT_BACKUP_OFFSET;
	
	/* 1. corrupt one of the sectors and check recovery */
	testAndCheck(additional_data, 1, 0, 0);
	testAndCheck(additional_data, 0, 1, 0);
	testAndCheck(additional_data, 0, 0, 1);
	/* 2. corrupt two of the sectors  (with equal values) and check recovery */
	testAndCheck(additional_data, 1, 1, 0);
	testAndCheck(additional_data, 0, 1, 1);	
	testAndCheck(additional_data, 1, 0, 1);
	/* 3. corrupt two of the sectors (with diff values) and check recovery */
	testAndCheck(additional_data, 1, 2, 0);
	testAndCheck(additional_data, 0, 1, 2);
	testAndCheck(additional_data, 1, 0, 2);
	
	/* 4. corrupt all the sectors (with equal values) and check consistency */
	testAndCheck(additional_data, 1, 1, 1);
	/* 5. corrupt all the sectors (with diff values) and check consistency */
	testAndCheck(additional_data, 1, 2, 3);

	/* cleanup */
	xstatus =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(xstatus == XTVFS_SUCCEED); 

	return 1 ; 
}

/*	
	additional_data - array of the sectors to corrupt and check
	corrupt1/2/3 	 - the values for the sectors corruption (respectively)
				    if the value is zero - don't corrupt
*/
static void testAndCheck(LBA *additional_data, int corrupt1, int corrupt2, int corrupt3){
	XSTATUS 		xstatus;
	int				check_magic;

	if (corrupt1){
		corruptLba(additional_data[0], corrupt1);
	}
	if (corrupt2){
		corruptLba(additional_data[1], corrupt2);
	}
	if (corrupt3){
		corruptLba(additional_data[2], corrupt3);
	}

	xstatus = XTVFS_UnMount(s_drive_letter,0); 
	CU_ASSERT(xstatus == XTVFS_SUCCEED); 
	xstatus = XTVFS_Mount(s_drive_letter);
	CU_ASSERT(xstatus == XTVFS_SUCCEED); 
	/* if all are corrupted - no valid magic number to check */
	check_magic = !(corrupt1 && corrupt2 && corrupt3);
	compare(additional_data, check_magic);
}

/* write val to lba */
static void corruptLba(LBA lba, int val){
	
	XSTATUS xstatus = XSTATUS_OK;
	char	buff[1024];
	char* aligned_buff;
		
	aligned_buff = (char*)(((((int)buff) + 511)/512)*512);
	memset(aligned_buff,1,val);
	xstatus = MSD_HIGH_Write(s_deviceId ,lba, aligned_buff, 1);

	
	CU_ASSERT(XSTATUS_OK == xstatus);
}

/* compare additional_data secotrs and check magic number */
static void compare(LBA *additional_data, int is_valid_magic){
	
	XSTATUS xstatus = XSTATUS_OK;
	char	buff1[1024];
	char* aligned_buff1;
	char	buff2[1024];
	char* aligned_buff2;
	char	buff3[1024];
	char* aligned_buff3;
	int i;
	
	/* init buffers with zeros */
	aligned_buff1 = (char*)(((((int)buff1) + 511)/512)*512);
	memset(aligned_buff1,0,512);
	aligned_buff2 = (char*)(((((int)buff2) + 511)/512)*512);
	memset(aligned_buff2,0,512);
	aligned_buff3 = (char*)(((((int)buff3) + 511)/512)*512);
	memset(aligned_buff3,0,512);
	
	/*read sectors */
	xstatus = MSD_HIGH_Read(s_deviceId ,additional_data[0], aligned_buff1, 1);
	CU_ASSERT(XSTATUS_OK == xstatus); 

	xstatus = MSD_HIGH_Read(s_deviceId ,additional_data[1], aligned_buff2, 1);
	CU_ASSERT(XSTATUS_OK == xstatus); 
	
	xstatus = MSD_HIGH_Read(s_deviceId ,additional_data[2], aligned_buff3, 1);
	CU_ASSERT(XSTATUS_OK == xstatus); 
	
	printf ("\n magic number = %d \n", is_valid_magic);
	

	CU_ASSERT(memcmp(aligned_buff1, aligned_buff2, 512) == 0);
	CU_ASSERT(memcmp(aligned_buff1, aligned_buff3, 512) == 0);

	/* check valid magic number */
	if (is_valid_magic){
		/* if all 3 blocks do not have magic number then it is legacy mode which is OK -> do not check*/
		if ((to_DWORD(aligned_buff1) == ADDITIONAL_DATA_MAGIC_NUMBER) || (to_DWORD(aligned_buff2) == ADDITIONAL_DATA_MAGIC_NUMBER) || (to_DWORD(aligned_buff3) == ADDITIONAL_DATA_MAGIC_NUMBER))
		{
			CU_ASSERT_FATAL(to_DWORD(aligned_buff1) == ADDITIONAL_DATA_MAGIC_NUMBER); 
		}
	}
}

