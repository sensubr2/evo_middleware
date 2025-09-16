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
  File: PartitionStartBackupsTest.c
  Description: Check xtvfs data backups (include 4k backup) at the partition start when the disk is 512 layout.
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
#include "format_auxiliaries.h"
#include "xtvfs_test_support.h"
#include "xtvfs_internal_test_support.h"
#include "msd_high.h"
#include "xtvdisk.h"
#include "nds_ATA_Wrapper.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20  
#define OFFSET 100  /* same as  ROOT_COPY_START_CLUSTER_DISC_OFFSET */
#define OFFSET_BACKUP sizeof("XFS0") /* same as ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP */

typedef enum _DATA_TYPE {
	DATA_TYPE_ORIGIN = 0, 
	DATA_TYPE_BACKUP,	 
	DATA_TYPE_4K_BACKUP, 
} DATA_TYPE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char				*sDriveLetter = "A:";
static MSD_DEVICE_ID	sDeviceId = -1;
static int				sAlignSize;
static char  			sDeviceName[DEVICE_NAME_BUFFER_SIZE];
static char				sBuff[3][1024];
static char		*sBuffAligned[3];
static char		sLabelRead[XTVFS_MAX_DISK_LABEL_NAME + 1];
static char		sLabelWrite[XTVFS_MAX_DISK_LABEL_NAME];

/* Arrays of data location on the disk:
    [0] - refer to the original
    [1] - refer to the backup
    [2] - refer to the 4k backup
*/
static LBA				sAdditionalData[3];
static LBA				sBoot[3];
static LBA				sFsInfo[3];
static LBA				sRootDirCopyFirstCluster[3];


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void InitDataLbaAll();
static void GetDataLba(LBA *xtvfs_data, XTVFS_DISK_REGION_TYPE origin, XTVFS_DISK_REGION_TYPE backup);

static void CompareAll();
static void Compare(LBA *xtvfs_data);

static void MkbadsectorAndRecoverAll(DATA_TYPE dataType);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/**	@brief 	Check xtvfs data backups (include 4k backup) at the partition start when the 
			disk is 512 layout.  Not for Fusion environment.
	@return  Always 1
	@ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
/*	the partition start data:
	sectors 0-7 includes :
		1. additional data + backup
		2. boot sector
		3. root dir copy first cluster + backup
		4. fs info + backup
	sectors 8-15 includes:
		1. boot sector backup
	sectors 16-23 includes:	
		1. additional data 4k backup
		2. boot sector 4k backup
		3. root dir copy first cluster 4k backup
		4. fs info 4k backup
	
	As result of MSCQ1074459 we added 4k backup support for format 512 (and not only 4k).
		
	on our test we check the consistency of all data backups in several cases:
		 1. after mount
		 2. after bad sector in orignal data
		 3. after bad sector in backup data
		 4. after bad sector in 4k backup data
*/
int PartitionStartBackupsTest(void)
{
	XTVFSSTATUS 	status;

	MSD_HIGH_GetInternalDeviceName(sDeviceName, DEVICE_NAME_BUFFER_SIZE); 

	/*the test not check 4k disk, so for 4k layout the test always succeed*/
	if (TSTAUX_get_physical_sector_size_from_disk(sDeviceName) == 4096 ){
		return 1;
	}

	/* format the disk with 512 layout */
	status = XTVFS_Format(sDriveLetter); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	/* init fs info */
	strcpy(sLabelWrite, "ABCD");
	status = XTVFS_SetPartitionLabel(sDriveLetter,sLabelWrite);
	CU_ASSERT(status == XTVFS_SUCCEED);
	/* init data LBAs */
	InitDataLbaAll(); 
	/* init sAlignSize */
	status = XTVFS_GetFormattedDiskAlignSize(sDriveLetter, &sAlignSize);
	CU_ASSERT(status == XTVFS_SUCCEED);
	
	/* check the consistency of all data backups in several cases: */

	/*  1. after mount */
	CompareAll();

	/*  2. after bad sector in orignal data */
	MkbadsectorAndRecoverAll(DATA_TYPE_ORIGIN);
	CompareAll();

	/*  3. after bad sector in backup data */
	MkbadsectorAndRecoverAll(DATA_TYPE_BACKUP);
	CompareAll();

	/*  4. after bad sector in 4k backup data */
	MkbadsectorAndRecoverAll(DATA_TYPE_4K_BACKUP);
	CompareAll();

	return 1 ; 
}

/* init all data LBAs */
static void InitDataLbaAll(){
	
	XSTATUS 	xstatus;
	
	/* get device id */
	xstatus = MSD_HIGH_GetIdFromString(sDeviceName, &sDeviceId);
	CU_ASSERT_FATAL(xstatus == XSTATUS_OK);

	/* get LBAs of data original and backups */
	GetDataLba(sAdditionalData, XTVFS_DISK_REGION_ADDITIONAL, 
									  XTVFS_DISK_REGION_ADDITIONAL_BACKUP);
	GetDataLba(sRootDirCopyFirstCluster, XTVFS_DISK_REGION_ROOTDIR_CPY_START, 
											   XTVFS_DISK_REGION_ROOTDIR_CPY_START_BACKUP);
	GetDataLba(sFsInfo, XTVFS_DISK_REGION_FSINFO, XTVFS_DISK_REGION_FSINFO_BACKUP);
	GetDataLba(sBoot, XTVFS_DISK_REGION_BOOT_SECTOR, XTVFS_DISK_REGION_BOOT_SECTOR_BACKUP );
	
}

/* get Data lba of  original , backup and 4k backup 
    param:
    	out		xtvfs_data - array of data lbas to set
    	in		origin  	  - the origin region type
    	in		backup     - the backup region type
*/
static void GetDataLba(LBA *xtvfs_data, XTVFS_DISK_REGION_TYPE origin, XTVFS_DISK_REGION_TYPE backup){

	/* 1. get original */
	xtvfs_data[DATA_TYPE_ORIGIN] = XITS_GetStart(sDriveLetter, origin);
	/* 2. get backup */
	xtvfs_data[DATA_TYPE_BACKUP] = XITS_GetStart(sDriveLetter, backup);
	/* 3. get 4k backup */
	xtvfs_data[DATA_TYPE_4K_BACKUP] = xtvfs_data[DATA_TYPE_ORIGIN] + XTVFS_4K_LAYOUT_BACKUP_OFFSET;
}

static void CompareAll(){
	
	Compare(sAdditionalData);
	Compare(sRootDirCopyFirstCluster);
	Compare(sFsInfo);
	Compare(sBoot);
}

/* read xtvfs_data sectors and check consistency */
static void Compare(LBA *xtvfs_data){
	
	XSTATUS 	xstatus = XSTATUS_OK;
	int 			i;	

	/* 1. init buffers and read the sectors */
	for(i = 0; i < 3; i++){
		sBuffAligned[i] = (char*)(((((int)sBuff[i]) + 511)/512)*512);
		memset(sBuffAligned[i],0,512);

		xstatus = MSD_HIGH_Read(sDeviceId ,xtvfs_data[i], sBuffAligned[i], 1);
		CU_ASSERT(XSTATUS_OK == xstatus); 
	}
	
	/* 2. check sectors consistency */

	if (xtvfs_data == sBoot){ /* boot:  xtvfs refers to backup or 4k backup but not to both */

		
		CU_ASSERT( (memcmp(sBuffAligned[DATA_TYPE_ORIGIN], sBuffAligned[DATA_TYPE_BACKUP], 512) == 0)
				 ||(memcmp(sBuffAligned[DATA_TYPE_ORIGIN], sBuffAligned[DATA_TYPE_4K_BACKUP], 512) == 0));
		
	}else if (xtvfs_data == sRootDirCopyFirstCluster) { /* root dir:  original and backup content is not the same - 
	                                                                                        the first cluster is written at different offset on the sector.  */
		CU_ASSERT(memcmp(sBuffAligned[DATA_TYPE_BACKUP], sBuffAligned[DATA_TYPE_4K_BACKUP], 512) == 0);
		CU_ASSERT(to_DWORD(sBuffAligned[DATA_TYPE_ORIGIN] + OFFSET)
			    == to_DWORD(sBuffAligned[DATA_TYPE_BACKUP] + OFFSET_BACKUP));
		
	}else{ /* fs info or additional data: compare all */

		CU_ASSERT(memcmp(sBuffAligned[DATA_TYPE_ORIGIN], sBuffAligned[DATA_TYPE_BACKUP], 512) == 0);
		CU_ASSERT(memcmp(sBuffAligned[DATA_TYPE_ORIGIN], sBuffAligned[DATA_TYPE_4K_BACKUP], 512) == 0);
	}
}

/*  create bad sector according to the data type - original / backup / 4k backup
     and then recover with mount and Get/Set PartitionLabel operations
*/
static void MkbadsectorAndRecoverAll(DATA_TYPE dataType){

	XTVFSSTATUS 	status ;
	XSTATUS			xstatus;
	static int 		s_is_read_fs_info = 1; /* alternately read / write fs_info */

	/* 1. get device id */
	xstatus = MSD_HIGH_GetIdFromString(sDeviceName, &sDeviceId);
	CU_ASSERT(xstatus == XSTATUS_OK);
	/* 2. unmount */
	status = XTVFS_UnMount(sDriveLetter, 0);
	CU_ASSERT(status == XTVFS_SUCCEED);
	/* 3. create bad sectors */	
	status=XITS_CreateBadSector(sDeviceId, sAdditionalData[dataType]);
	CU_ASSERT(XTVFS_SUCCEED == status);

	
	status=XITS_CreateBadSector(sDeviceId, sRootDirCopyFirstCluster[dataType]);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status=XITS_CreateBadSector(sDeviceId, sFsInfo[dataType]);
	CU_ASSERT(XTVFS_SUCCEED == status);

	 /* xtvfs refers to backup or 4k backup but not both - 
	      so we create bad sector only in the referred one */
	if (((dataType == DATA_TYPE_BACKUP)&&(sAlignSize == 512))
		|| ((dataType == DATA_TYPE_4K_BACKUP)&&(sAlignSize == 4096))){
		status=XITS_CreateBadSector(sDeviceId, sBoot[dataType]);		
		CU_ASSERT(XTVFS_SUCCEED == status);
	}
	/* 4. mount ( recover additional data / boot / root dir copy firsr clusrer) */
	status = XTVFS_Mount(sDriveLetter);
	/* PLEASE NOTE: If the test fails on this mount and there is a timeout in the log
	     (FatCheckAndFix: timed out !!!!!), you should change the kernel in the STB 
	     to kerenl that does not retry to read after read failure (this is a configuration 
	     before kernel compilation). 
	     In the field, we must use kernel that been compiled to not retry upon read failure.*/
	XTVFS_CU_ASSERT(status == XTVFS_SUCCEED, 
		"ERROR! Mount fail! If fail on timeout (search 'FatCheckAndFix: timed out' or 'INIT_TIMED_OUT' in the log), please change to kernel without read retries!!");

	/* recover fs info with read / write alternately */
	if (s_is_read_fs_info){
		status = XTVFS_GetPartitionLabel(sDriveLetter,sLabelRead);
		CU_ASSERT(status == XTVFS_SUCCEED);
		CU_ASSERT(strcmp(sLabelRead, sLabelWrite) == 0);
	}else{
		status = XTVFS_SetPartitionLabel(sDriveLetter,sLabelWrite);
		CU_ASSERT(status == XTVFS_SUCCEED);		
	}
	s_is_read_fs_info = !s_is_read_fs_info; /* on next call - do the alternative */
}


