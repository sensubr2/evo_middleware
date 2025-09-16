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
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "../../test_support/xtvfs_internal_test_support.h"
#include "../../test_support/nds_ATA_Wrapper.h"
#include "xtvfsutil.h" 
#include "TestXtvfs.h" 
#include "format_auxiliaries.h"
#include "msd_internal.h"




/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MSD_INTERNAL_DEVICE_NAME_BUFFER 20  

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void secptrack( XSECTOR bootSectorLocation);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
	SecPTrack is a variable that used for two things:
	1. define the the location of the boot sector - the beginning of the
	   a partition (63/64) which includes the info on the stream partition 
	   location.
	2. use for calculate the partition size.

	in case we have bad sector in the boot sector and it's backup,
	we try to recover by calculate the partition size so we will know where 
	the stream partition is started (2% is for data and the rest for stream).
	in order to calculate the partition size we need to "guess" the SecPTrack.
	if ORCHID_MIGRATION_RECOVERY_SCHEME is defined we set it to 63, else to 64.
	
	in case ORCHID_MIGRATION_RECOVERY_SCHEME is defined
	if the disk bootSectorLocation == 63  --> recovery succeeds
	if the disk bootSectorLocation == 64  --> recovery fails
	and on the contrary...
	
	recovery fails means that we will be able to read a stream file but from 
	wrong location.

	the test check those cases:
	1. we define the disk bootSectorLocation (63/64) 
	2. we create a stream file to check it later
	3. we do bad secotr in the boot sector and it's backup
	4. we rebind so the partition structs will be init
	5. do mount and try to recovery
	6. clean up

	notes:
	1. ORCHID_MIGRATION_RECOVERY_SCHEME is defined by compilation.
	2. the test doesn't support 4K
	3. not fot Fusion

*/
/**
 @brief  Start with a disk configured with boot sector at location 64.  Test what happens 
 		when both the boot sector and it's backup are ruined with a bad sector.  The file
 		system has to guess if the boot sector was at location 63 or 64.  Test is for 
 		512-sector-size disks only, 4K sector-size not supported. Not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int SecPTrackTest64(void){

	secptrack(64);
	return 1;
}
/**
 @brief  Start with a disk configured with boot sector at location 63.  Test what happens 
 		when both the boot sector and it's backup are ruined with a bad sector.  The file
 		system has to guess if the boot sector was at location 63 or 64.  Test is for 
 		512-sector-size disks only, 4K sector-size not supported. Not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int SecPTrackTest63(void){

	secptrack(63);
	return 1;
}

static void secptrack( XSECTOR bootSectorLocation)
{
	XTVFSSTATUS 	status;
	int 			bind_handle;
	MSD_DEVICE_ID 	deviceId = -1;
	char 			internalDeviceName[MSD_INTERNAL_DEVICE_NAME_BUFFER];
	char 			*buf;
	XSECTOR			bootSectorBackupLocation = bootSectorLocation + BOOT_SECTOR_BACKUP;
	int				res;
	XI64			xlba;
	xtvfsFile 		handle;
	int 			bytesWritten;
	int				orchid_migration_decovery_scheme = 0,len = 0;
 
/* the define meaning - in recovery secPtrack will be set to 63 */
#ifdef ORCHID_MIGRATION_RECOVERY_SCHEME  
	orchid_migration_decovery_scheme = 1;
#endif

	/* get device info */
	MSD_HIGH_GetInternalDeviceName(internalDeviceName,MSD_INTERNAL_DEVICE_NAME_BUFFER);

	/* 
		step 1: define the boot Sector location 
	*/
	if (bootSectorLocation == 63){
		XITS_set_spt_to_63(internalDeviceName);
	}else{
		XITS_set_spt_to_64(internalDeviceName);
	}
	/* 
	     unbind the partition so the boot Sector location will be updated
	     and then format the disk.
	 */
	status = XTVFS_UnMount ("A:", 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_UnBind("A:");
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	
	status = XTVFS_Format("A:");
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	/* only in OTV systems boot sector location is 63 - so this file is required */
	if (orchid_migration_decovery_scheme){
		status = XFS_Open("A:\\OTVERT.MAP",XFS_MODE_WRITE | XFS_MODE_CREATE | 
							XFS_MODE_RDWR,0,&handle);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
		status = XTVFS_Close(handle);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	}

	/* get updated device id */
	status = MSD_HIGH_GetIdFromString(internalDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	
	/* 
		step 2: create file  - so we will check it after the recovery of the root
	*/
	TSTAUX_init_buffers();
	buf = TSTAUX_get_aligned_buf();
	memcpy(buf, "yoav", 5);
	status = XTVFS_Open("A:\\FILE.STR", XFS_MODE_RDWR | XFS_MODE_CREATE |XFS_MODE_VFS| 
											XFS_MODE_TRUNCATE , 0, &handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	status = XTVFS_WriteEx(handle, buf, 512, &bytesWritten);
	CU_ASSERT_FATAL((status == XTVFS_SUCCEED) && (bytesWritten == 512));
	
	status = XTVFS_Close(handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	/* 
		step 3: create bad sectors in both root dir and root dir copy
	*/

	/* 
	   force O_Direct, in order to force Linux to read from the disk and handle 
	   the bad sector.The bad sector is done using ATA pass through and not 
	   through standard read/wrirte commands.So, Linux read from cache, as the 
	   cache is still valid since the bad sector was done at lower level (disk) 
	*/
	XITS_Set_force_O_DIRECT( internalDeviceName, XTRUE);
	
	status = XTVFS_UnMount ("A:", 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	
	status = XITS_CreateBadSector(deviceId,bootSectorLocation);
	CU_ASSERT(status == XSTATUS_OK);
	

	status = XITS_CreateBadSector(deviceId,bootSectorBackupLocation);
	CU_ASSERT(status == XSTATUS_OK);


	/*	
		step 4: rebind so the partition structs will be init
	*/
	/* set default init value. see XHddLowOpen */
	XITS_set_spt_to_64(internalDeviceName);
	status = XTVFS_UnBind ("A:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_Bind(internalDeviceName,internalDeviceName,"A:", -1);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	/* get updated device id */
	status = MSD_HIGH_GetIdFromString(internalDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/*	
		step 5: recovery.
		try to recover the bad sectors and read the file.
		in case ORCHID_MIGRATION_RECOVERY_SCHEME is defined
		(means we set spt to 63):
			if bootSectorLocation == 63  --> recovery succeeds
			if bootSectorLocation == 64  --> recovery fails
		and on the contrary...
	*/	
	status = XTVFS_Mount ("A:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	status = XTVFS_Open("A:\\FILE.STR", XFS_MODE_READ , 0, &handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	status = XTVFS_ReadEx(handle, buf, 5, &bytesWritten);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED) ;
	CU_ASSERT_FATAL(bytesWritten == 5) ;

	/* check the data content */
	if (((orchid_migration_decovery_scheme)&&(bootSectorLocation == 63))||
   		((!orchid_migration_decovery_scheme)&&(bootSectorLocation == 64)))
	{
		
		CU_ASSERT(memcmp(buf, "yoav", 5) == 0);

		/* verify that bad sector was fixed */
		res = MSD_HIGH_Read(deviceId,bootSectorLocation, buf,1);
		CU_ASSERT(res == XSTATUS_OK);	

	}else /* no recovery */
	{
		CU_ASSERT(memcmp(buf, "yoav", 5) != 0);
	}

	/* 
	    step 6: clean up.
	    set default init value. (see XHddLowOpen )
	    unbind the partition so the boot Sector Location will be updated
	    and then format the disk.
	*/
	XITS_set_spt_to_64(internalDeviceName);
	status = XTVFS_UnMount ("A:", 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_UnBind ("A:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_Format("A:");
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	XITS_Set_force_O_DIRECT(internalDeviceName, XFALSE);
	
}
