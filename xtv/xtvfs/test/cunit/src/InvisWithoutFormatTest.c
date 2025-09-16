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
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvfs_test_support.h"
#include "nds_ATA_Wrapper.h"
#include "test_auxiliaries.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MBR_COPY_LBA 32 
static int *s_buf;

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
\testscenario checkIsInvisibleNoFormat
Description: 
1. if 	isInvisible = 1:	
	check that boot sector signature = 0x2727, partition signature = 0x2727,
	partition type = 0x27.
 else check that boot sector signature != 0x2727, partition signature != 0x2727,
	partition type != 0x27.
2. check we can open the exist file and read him.


parameter:
isInvisible	: in:  1, if the partition should be invisible when mounted under Windows
*/

XDEBUG_DEFINE_FILE("checkIsInvisibleNoFormat.c", XFS)


static int checkIsInvisibleNoFormat(int isInvisible)
{

	XDEBUG_DEFINE_FUNC(checkIsInvisibleNoFormat)

	PTABLE			ptable;
	XTVFSSTATUS 	status = XTVFS_ERROR;
	BLKBUFF			*pbuf;
	byte 			*BootSector;
	int 			ppartno, res = 0;
	BLKBUFF 		*BootSectorBuffer;
	char			name1[16] ="STR1.STR";
	xtvfsFile		handle1;
	int				numByte=0;
	int             i,buf[24192],*tmp;/* buffer size = 128 integers = 512 bytes = 1 sector size*/

	i = (int)buf;
	tmp = (int *)(i+512-(i%512));

	printf("enter checkIsInvisibleNoFormat");

	if (NULL == pc_parseppart(&ppartno,"A:",ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	pc_scratch_blk(&BootSectorBuffer);
	BootSector = (BootSectorBuffer->data);
	if (devio_read(ppartno, 0 , BootSector, 1, FALSE)){
	/*use in devio_read, for read from the disk and not from the cache*/	
		res = ( isInvisible ==  (to_WORD(&BootSector[BOOT_SECTOR_SIGNATURE_OFFSET]) == INVISIBLE_BOOT_SECTOR_SIGNATURE) );
		XERR_GO(res);
	}
	status = GetPtable(0, &pbuf, &ptable, 0, isInvisible);
	CU_ASSERT(!status);
	res = ((isInvisible == ((ptable.ents[0].p_typ == INVISIBLE_PARTITION_TYPE))) && (isInvisible == ((ptable.signature == INVISIBLE_MBR_SIGNATURE))));			 
	XERR_GO(res);
	CU_ASSERT(XTVFS_SUCCEED == XTVFS_Open(name1, XFS_MODE_RD_ONLY , 0, &handle1));
	status = XTVFS_ReadEx(handle1, (char *)tmp,1024,&numByte) ;
	CU_ASSERT(!status);
	status = XTVFS_Close(handle1);
	CU_ASSERT(!status);

XDEBUG_EXIT_POINT
	return res;
}

/* Description: check 5 senarios in invisible disk:
1. XTVFS_SetPartitionVisibility, bad sector in Ptable, mount and check we can read the existing file.
2. XTVFS_SetPartitionVisibility, bad sector in Ptable backup, mount and check we can read the existing file.
3. XTVFS_SetPartitionVisibility, bad sector in Ptable and his backup, mount and check we can read the existing file.
4. XTVFS_SetPartitionVisibility ,bad sector in boot sector,  mount and check we can read the existing file.
5. XTVFS_SetPartitionVisibility ,bad sector in boot sector and his backup, mount and check we can read the existing file.
6. format utility with parameter 'hide'.
7. format utility with parameter 'unhide'.


Note: 

1. pass only if xtvfs_format exist.
2. in this test we do unmount after create bad sector because we want to bypass linux cache. it is possible because  
we don't doing other operations. 

*/
int checkInvisWithBadSector(void)
{
	XDEBUG_DEFINE_FUNC(checkInvisWithBadSector)
	XTVFSSTATUS 	status = XTVFS_ERROR; 
	int 			isInvisible = 1, isVisible; 
	char			*PpartPath = "A:";
	char			device_name[20];
	MSD_DEVICE_ID	msd_dev_id = -1;
	XSTATUS			res;
	char			name1[16] ="STR1.STR";
	xtvfsFile		handle1;
	int				numByte=0;
	int             i,buf[24192],*tmp;/* buffer size = 128 integers = 512 bytes = 1 sector size*/

	/*Sets the status of O_DIRECT FORCING, for all read/write operations to be from disk and not from cache*/
	XITS_Set_force_O_DIRECT( "A:", TRUE); 
	
	/* init device name */
	MSD_HIGH_GetInternalDeviceName(device_name, 20); 

	i = (int)buf;
	tmp = (int *)(i+512-(i%512));


	/* a. create bad sector in partition table*/
	res = MSD_HIGH_GetIdFromString(device_name, &msd_dev_id);
	CU_ASSERT(res == XSTATUS_OK);
	status=XITS_CreateBadSector(msd_dev_id, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);

	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisibleNoFormat(1);
	CU_ASSERT (isInvisible);

	/* b. create bad sector in partition table backup*/
	status=XITS_CreateBadSector(msd_dev_id, MBR_COPY_LBA);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisibleNoFormat(1);
	CU_ASSERT (isInvisible);


	/* c. create bad sector in partition table and his backup*/
	status=XITS_CreateBadSector(msd_dev_id, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);

	status=XITS_CreateBadSector(msd_dev_id, MBR_COPY_LBA);
	CU_ASSERT(XTVFS_SUCCEED == status);

	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	/* check if it is 4K drive. */
	if (TSTAUX_get_physical_sector_size_from_disk(device_name) == 4096 ){
		/*in 4K drive the mount failed because ReadAdditionalDataSectors return error and fail mount*/
		CU_ASSERT(XTVFS_SUCCEED != status);
		/*format and create new file for continue the test*/
		status = XTVFS_Format("A:");
		CU_ASSERT(XTVFS_SUCCEED == status);
		CU_ASSERT(XTVFS_SUCCEED == XTVFS_Open(name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS |  XFS_MODE_LOOPING, 0, &handle1));
		status = XTVFS_Write(handle1, (char *)s_buf , 96256, 0);
		CU_ASSERT(96256 == status);
		status = XTVFS_Seek(handle1, 0, XFS_SEEK_MODE_SET, 0);
		CU_ASSERT(!status);
		status = XTVFS_ReadEx(handle1, (char *)tmp,1024,&numByte) ;
		CU_ASSERT(!status);
	}
	else {
		CU_ASSERT(XTVFS_SUCCEED == status);
		isInvisible = checkIsInvisibleNoFormat(1);
		/*the mount succeed, but the values recalculate by default and not like invisible status*/
		CU_ASSERT (!isInvisible);

	}
	status = XTVFS_SetPartitionVisibility("A:", XFALSE);
	CU_ASSERT(XTVFS_SUCCEED == status);	

	/* d. create bad sector in boot sector */
	status=XITS_CreateBadSector(msd_dev_id, XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR));
	CU_ASSERT(XTVFS_SUCCEED == status);

	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisibleNoFormat(1);
	printf("isInvisible = %d", isInvisible);
	CU_ASSERT (isInvisible);


	/* e. create bad sector in boot sector and boot sector copy*/
	status=XITS_CreateBadSector(msd_dev_id, XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR));
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status=XITS_CreateBadSector(msd_dev_id, XITS_GetStart(PpartPath, XTVFS_DISK_REGION_BOOT_SECTOR_BACKUP));	
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath);
	/* check if it is 4K drive. */
	if (TSTAUX_get_physical_sector_size_from_disk(device_name) == 4096 ){
		/*in 4K drive the mount failed because ReadAdditionalDataSectors return error and fail mount*/
		CU_ASSERT(XTVFS_SUCCEED != status);
		/*format and create new file for continue the test*/
		status = XTVFS_Format("A:");
		CU_ASSERT(XTVFS_SUCCEED == status);
		CU_ASSERT(XTVFS_SUCCEED == XTVFS_Open(name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS |  XFS_MODE_LOOPING, 0, &handle1));
		status = XTVFS_Write(handle1, (char *)s_buf , 96256, 0);
		CU_ASSERT(96256 == status);
		status = XTVFS_Seek(handle1, 0, XFS_SEEK_MODE_SET, 0);
		CU_ASSERT(!status);
		status = XTVFS_ReadEx(handle1, (char *)tmp,1024,&numByte) ;
		CU_ASSERT(!status);
	}
	else {
		CU_ASSERT(XTVFS_SUCCEED == status);
		isInvisible = checkIsInvisibleNoFormat(1);
		/*the mount succeed, but the values recalculate by default and not like invisible status*/
		CU_ASSERT (isInvisible);
	}
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);

#ifndef _MSC_VER
	/*now checking the format utility*/
	if (system("xtvfs_format /dev/sda d hide")){
		printf("fails to run xtvfs_format /dev/sda d hide");
	}
	else {
		printf("xtvfs_format /dev/sda d hide succeed");
		/*do mount for read from disk*/
		status = XTVFS_Mount(PpartPath);
		CU_ASSERT(XTVFS_SUCCEED == status);
		isVisible = checkIsInvisibleNoFormat(1);
		CU_ASSERT (isVisible);
	}
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	if (system("xtvfs_format /dev/sda d unhide")){
		printf("fails to run xtvfs_format /dev/sda d unhide");
	}
	else {
		printf("xtvfs_format /dev/sda d unhide succeed");
		/*do mount for read from disk*/
		status = XTVFS_Mount(PpartPath);
		CU_ASSERT(XTVFS_SUCCEED == status);
		isVisible = checkIsInvisibleNoFormat(0);
		CU_ASSERT (isVisible);
	}
#endif
		
	return 1;	
}

/**
 @brief  Check after remount with badsector that disk is still invisible. Not for Fusion.
 		in Mor scenario - also call xtvfs_format utility, must be available.
 @return  Always 1
 @ingroup General_Tests
*/
int InvisWithoutFormatTest(void)
{ 
	XDEBUG_DEFINE_FUNC(InvisWithoutFormat)
	XTVFSSTATUS 	status = XTVFS_ERROR; 
	int 			handle, isInvisible = 1, isVisible; 
	int 			bag_created = FALSE; 
	char 			*PpartPath = "A:";
	struct 			pcblk0 Boot_Sector;
	char 			device_name[20];
	char			name1[16] ="STR1.STR";
	xtvfsFile		handle1;
	int				numByte=0;
	int             i,buf[24192];/* buffer size = 128 integers = 512 bytes = 1 sector size*/

	CU_ASSERT(XTVFS_SUCCEED == XTVFS_Open(name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS |  XFS_MODE_LOOPING, 0, &handle1));
	i = (int)buf;
	s_buf=(int *)(i+512-(i%512));
	for(i=0;i<24064;i++)
	{
	s_buf[i]=i;
	}
	status = XTVFS_Write(handle1, (char *)s_buf , 96256, 0);
	CU_ASSERT(96256 == status);
	status = XTVFS_Seek(handle1, 0, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(!status);
	status = XTVFS_ReadEx(handle1, (char *)s_buf,1024,&numByte) ;
	printf("stat is %d = ",status);
	CU_ASSERT(!status);
	status = XTVFS_Close(handle1);
	CU_ASSERT(!status);
	
	printf("Bytes are read %d = ",numByte);

	/*Sets the status of O_DIRECT FORCING, for all read/write operations to be from disk and not from cache*/
	XITS_Set_force_O_DIRECT( "A:", TRUE); 
	
	status = XTVFS_UnMount(PpartPath,0); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Mount(PpartPath); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_SetPartitionVisibility("A:", XFALSE);
	CU_ASSERT(XTVFS_SUCCEED == status);
	isInvisible = checkIsInvisibleNoFormat(1);
	CU_ASSERT (isInvisible);
	CU_ASSERT(XTVFS_SUCCEED == XTVFS_Open(name1, XFS_MODE_RD_ONLY , 0, &handle1));
	status = XTVFS_ReadEx(handle1, (char *)s_buf,1024,&numByte) ;
	CU_ASSERT(!status);
	status = XTVFS_Close(handle1);
	CU_ASSERT(!status);
	checkInvisWithBadSector();

	status = XTVFS_SetPartitionVisibility("A:", XTRUE);
	CU_ASSERT(!status);
	isVisible = checkIsInvisibleNoFormat(0);
	CU_ASSERT (isVisible);

	status = XTVFS_Delete(name1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Format("A:");
	CU_ASSERT(XTVFS_SUCCEED == status);
	if (TRUE == bag_created) {
		XTVFS_DestroyPpartInfoBag(handle); 
	}
	return 1; 	
}
