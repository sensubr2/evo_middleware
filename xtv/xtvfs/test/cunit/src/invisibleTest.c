/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: invisibletest.c
  Module: XTVFS testing
  Author: S Kamintz
  Description: tests the feature: if the customer takes the hard disk out of his Set-Top-Box
    and attached it to his PC, the files created by XTVFS should not be visible to him.
    This feature is available only for disk-based systems (not Fusion, not partition or cluster-based
    systems).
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
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvfs_test_support.h"
#include "nds_ATA_Wrapper.h"
#include "xtvfs_test_support.h"
#include "test_auxiliaries.h"
#include "xtvfs_internal_test_support.h"
#include "format_auxiliaries.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MBR_COPY_LBA 32 
XDEBUG_DEFINE_FILE("invisibleTest.c",XFS)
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




static int checkIsInvisible(int isInvisible)
{
	/*if isInvisible = 1 check that boot signature = 0x2727 and partition type = 0x27*/

	XDEBUG_DEFINE_FUNC(checkIsInvisible)

	PTABLE			ptable;
	XTVFSSTATUS 	status = XTVFS_ERROR;
	BLKBUFF			*pbuf;
	byte 			*BootSector;
	int 			ppartno, res = 0;
	BLKBUFF 		*BootSectorBuffer;

	printf("enter checkIsInvisible");
	if (NULL == pc_parseppart(&ppartno,"A:",ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	pc_scratch_blk(&BootSectorBuffer);
	BootSector = (BootSectorBuffer->data);
	if (devio_read(ppartno, 0 , BootSector, 1, FALSE)){
	/*use in devio_read, for read from the disk and not from the cache*/	
		res = ( isInvisible ==  (to_WORD(&BootSector[BOOT_SECTOR_SIGNATURE_OFFSET]) == INVISIBLE_BOOT_SECTOR_SIGNATURE) );
	}
	status = GetPtable(0, &pbuf, &ptable, 0, isInvisible);
	CU_ASSERT(!status);
	if (res){
		return ((isInvisible == ((ptable.ents[0].p_typ == INVISIBLE_PARTITION_TYPE))) && (isInvisible == ((ptable.signature == INVISIBLE_MBR_SIGNATURE))));			 
	}
	else {
		return 0;
	}
}
/**
 @brief  Test the feature that the partition should be invisible. not for Fusion.
 @return  Always 1
 @ingroup General_Tests
*/
/* Description: check 5 senarios in invisible disk:
1. formatEx with isInvisible = 1 and mount.
2. bad sector in Ptable, formatEx with isInvisible = 1 and mount.
3. bad sector in boot sector, formatEx with isInvisible = 1 and mount.
4. bad sector in Ptable and in boot sector, formatEx with isInvisible = 1 and mount.
5. format utility with parameter 'invis'.

Note: 

1. pass only if xtvfs_format exist.
2. in this test we do unmount after create bad sector because we want use in the value of partition. it is possible because  
we don't doing other operations. 

*/
int invisibleTest(void)
{
	XDEBUG_DEFINE_FUNC(invisibleTest)
	XTVFSSTATUS 	status = XTVFS_ERROR; 
	int 			handle, isInvisible = 1; 
	int 			bag_created = FALSE; 
	char 			*PpartPath = "A:";
	char 			device_name[20];
	MSD_DEVICE_ID 	msd_dev_id = -1;
	XSTATUS res;
	char        	DeviceName1[] = "/dev/sda";

	/*Sets the status of O_DIRECT FORCING, for all read/write operations to be from disk and not from cache*/
	XITS_Set_force_O_DIRECT( "A:", TRUE); 
	
	/* init device name */
	MSD_HIGH_GetInternalDeviceName(device_name, 20); 

	/*Init XTVFS if needed */
	if ( !XtvFsInitialised() ) {
			status = XTVFS_InitOnly();
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_INIT); 
			status = BindAndMountInternalDisk(FALSE); 
			XERR_GO(XTVFS_SUCCEED == status);
	} else {
			if(MAX_NUM_PHYS_PARTS == FindLetterInPpartMap(*PpartPath)){
				status = BindAndMountInternalDisk(FALSE); 
				XERR_GO(XTVFS_SUCCEED == status);
				}
	}

	status = XTVFS_CreatePpartInfoBag(PpartPath,&handle);
	XERR_GO_P(XTVFS_SUCCEED,status); 
	bag_created = TRUE ; 

	status = XTVFS_SetPpartInfoInvisible(handle, 1);
	XERR_GO(XTVFS_SUCCEED == status); 

	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);
	XERR_GO_P(XTVFS_SUCCEED,status);
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisible(1);
	CU_ASSERT (isInvisible);


	/* a. create bad sector in partition table*/
	res = MSD_HIGH_GetIdFromString(device_name, &msd_dev_id);
	CU_ASSERT(res == XSTATUS_OK);
	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(0));
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisible(1);
	CU_ASSERT (isInvisible);
	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);	

	/* b. create bad sector in partition table backup*/
	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(MBR_COPY_LBA));	
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisible(1);
	CU_ASSERT (isInvisible);
	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);	

	/* c. create bad sector in partition table and his backup*/
	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(0));
	CU_ASSERT(XTVFS_SUCCEED == status);

	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(MBR_COPY_LBA));
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	CU_ASSERT(XTVFS_SUCCEED == status);

	isInvisible = checkIsInvisible(1);
	/*the mount succeed, but the values recalculate by default and not like invisible status*/
	CU_ASSERT (!isInvisible);

	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);	
	

	/* d. create bad sector in boot sector */
	status=XITS_CreateBadSector(msd_dev_id,(XSECTOR)(XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR)));
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisible(1);
	printf("isInvisible = %d", isInvisible);
	CU_ASSERT (isInvisible);
	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);

	/* e. create bad sector in boot sector and boot sector copy*/
	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR)));
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status=XITS_CreateBadSector(msd_dev_id, (XSECTOR)(XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR_BACKUP)));
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	/* check if it is 4K drive. */
	if (TSTAUX_get_physical_sector_size_from_disk(device_name) == 4096 ){
		/* In 4K drive bad sector in the two boot sectors also make AdditionalInfo sectors to be bad since 
		   all copies are part of the 8 sectors of 4k physical sector. 
		   So mount will fail because ReadAdditionalDataSectors return error and fail mount
		*/
		CU_ASSERT(XTVFS_SUCCEED != status);
	}
	else {
		CU_ASSERT(XTVFS_SUCCEED == status);
		isInvisible = checkIsInvisible(1);
		/*the mount succeed, but the values recalculate by default and not like invisible status*/
		CU_ASSERT (isInvisible);
	}
	status = XTVFS_SetPpartInfoInvisible(handle, 0);
	XERR_GO(XTVFS_SUCCEED == status);

	status = XTVFS_FormatEx(PpartPath,handle);
	CU_ASSERT(!status);
	isInvisible = checkIsInvisible(0);
	CU_ASSERT (isInvisible);

#ifndef _MSC_VER	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	if (system("xtvfs_format /dev/sda d invis")){
		printf("fails to run xtvfs_format /dev/sda d invis");
		printf(">>>>>>>>>>>>>> Please copy xtvfs_format to test folder <<<<<<<<<<<<<<<");
		CU_ASSERT (0);
	}
	else {
		printf("xtvfs_format /dev/sda d invis succeed");
		/*do mount for read from disk*/
		status = XTVFS_Mount(PpartPath);
		CU_ASSERT(XTVFS_SUCCEED == status);
		isInvisible = checkIsInvisible(1);
		CU_ASSERT (isInvisible);
	}
#endif


	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == bag_created) {
		XTVFS_DestroyPpartInfoBag(handle); 
	}
	/* now restore system to same state as test start */
	status =TSTAUX_bind_format_by_config(0);
	CU_ASSERT(status == XTVFS_SUCCEED);
	return 1; 	
}
