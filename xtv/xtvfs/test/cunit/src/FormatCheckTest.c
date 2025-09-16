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
#ifdef _MSC_VER
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <errno.h>

#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include <string.h>
#include "xtvdisk.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "../../test_support/xtvfs_internal_test_support.h"
#include "../../test_support/nds_ATA_Wrapper.h"
#include "xtvfsutil.h" 
#include "TestXtvfs.h" 
#include "format_auxiliaries.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive);
int FormatCheckTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
IMPORTATNT NOTE1: drives configuration
	For MOR STB, only one drive will be available and it can be either 512 or 4k.
	So all tests for A: should check the format layout and perform the test according to layout
	For NWNP, the tsets below assume that that tests.cfg information will cause setting of:
		/dev/hda to be 512 bytes drive with 63 sectors per track and with ATA pass through support
		/dev/hdb to be 4k drive with 64 sectors per track and with ATA pass through support
	/dev/hda will be binded automatically to A:, while /dev/hdb will be binded below to B: 
	ATA support can be set dynamically by XTVFS_SetEmulationFile_is_ATA_supported()
	 Following is a copy of the cfg that was used:
-disk_name=/dev/hda     the device name to configure emulation 
-disk_type=file_disk    the type of the disk emulation (real_disk,file_disk)
-span=XtvFsPc0.img      the name of the file disk, or the number of physical drive separated by commas.
-size=80316000 			the size of the emulated disk. It yield with un-aligned data, when used with regular format.
-disk_alloc_size=500   the size of the pre - allocated space for file disk in MB's (1024*1024)
-flags_4K_63_ATA=3	bit2: 4k=disk have 4k sectors; bit1: 63=boot sector at lba 63 instead 64; bit0: ATA=ATA pass through supportted
-disk_name=/dev/hdb     the device name to configure emulation 
-disk_type=file_disk    the type of the disk emulation (real_disk,file_disk)
-span=XtvFsPc1.img		the name of the file disk, or the number of physical drive separated by commas.
-size=80316480 		the size of the emulated disk.
-disk_alloc_size=500	the size of the pre - allocated space for file disk in MB's (1024*1024)
-flags_4K_63_ATA=5	bit2: 4k=disk have 4k sectors; bit1: 63=boot sector at lba 63 instead 64; bit0: ATA=ATA pass through supportted

IMPORTATNT NOTE2
	Device IDs: It is assumed that MSD device ID start from 0 and is increametal 
	
IMPORTATNT NOTE3
	When using XTVFS_Format() and XTVFS_FormatEX() with 4k pbag parameter no set,
		4k layout format will be used if ATA command is supported and the drive is 4k.
		Otherwise, 512 layout will be sued.
	When using XTVFS_FormatEX() with 4k pbag parameter set, 4k layout will be formatted, regard less of drive type.

IMPORTATNT NOTE4
	TSTAUX_get_sec_per_track_from_XTVFS() function is used to get the sec/track number from XDRIVE structure.
*/
/**
 @brief  Checks that partition on disk is formatted correctly?
 	     For MOR only.
 @return  Always 1
 @ingroup General_Tests
*/
int FormatCheckTest(void)
{
#if defined(XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME) && defined(MOR_TEST)
	char        	DeviceName1[] = "/dev/sda";
#else
	char        	DeviceName1[] = "/dev/hda";
#endif
	MSD_DEVICE_ID 	deviceId1 = -1;
	int 			ph_sec_size = 512, used_sec_size, res;
	int				is_4k_drive = 0;
	int				spt, is_4k_compiled = 0;
	XTVFSSTATUS 	status ; 

	XDEBUG_DEFINE_FUNC(FormatCheckTest);


    printf("############## FormatCheckTest Start ###############\n"); 
    printf("############## 0. Init ###############\n"); 
	/* invalidate cache */
	TSTAUX_invalidate_Linux_cache();

	/* is_4k_compiled will indicate if the 4k feature is supported at compilation level */
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	is_4k_compiled = 1;
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is defined ###############\n");		
#else
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is  NOT  defined ###############\n");		
#endif

	TSTAUX_init_buffers();

	status = XTVFS_UnMount("A:",0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_UnBind("A:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);
    printf("############## Prepare for drive A: testing ###############\n"); 
	status = XTVFS_Bind(DeviceName1,DeviceName1,"A:", -1);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = MSD_HIGH_GetIdFromString(DeviceName1, &deviceId1);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* check if ATA is supported. If not abort */
	spt = NAW_get_spt_from_disk(deviceId1);
	if (spt == -1) {
		printf("############### ATA not supported, aborting ###############\n");
	}
	CU_ASSERT_FATAL(spt != -1);

	printf("DeviceName1=%s\n",DeviceName1);

	printf("############### ATA is supported ###############\n");		
	ph_sec_size = TSTAUX_get_physical_sector_size_from_disk(DeviceName1);
	used_sec_size = ph_sec_size;
	printf("############### ph_sec_size = %d ###############\n", ph_sec_size);
	if (ph_sec_size == 4096) {
		is_4k_drive = 1;
	}
	printf("############### check format validity ###############\n");
	status = XTVFS_UnBind("A:");
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	res = RunTestPass(DeviceName1, "A:", is_4k_drive);
	status = TSTAUX_bind_mount(DeviceName1, "A:");
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	return 1 ; 
}
static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive)
{
	XTVFSSTATUS 	status ; 
	MSD_DEVICE_ID 	deviceId = -1;
	int 			alignSize, expectedAlign, ret_res = 0;
	char        	str[50];
	int 			use_drive_4K = 0, dev_index;

	XDEBUG_DEFINE_FUNC(RunTestPass);
	
	status = TSTAUX_bind_mount(pDeviceName, pPartName);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	dev_index = XITS_get_device_index_by_name(pDeviceName);
	
	/* Run XTVFS_Format  can be any drive (512 or 4k)
	*/
    printf("##############  Verify the format correctness ###############\n"); 
	TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(pPartName));
	expectedAlign = 512;
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	if (is_4k_drive) {
		TSTAUX_set_boot_sector_location(dev_index, BOOT_SECTOR_LOCATION_4K);
		expectedAlign = 4096;
		use_drive_4K =1;
	}
#endif
	strcpy(str,pPartName);
	strcat(str,"\\");
	XTVFS_GetFormattedDiskAlignSize(str, &alignSize);
	CU_ASSERT(alignSize == expectedAlign);
	ret_res |= !(alignSize == expectedAlign);
	/* Check alignment function also with file anme */
	strcat(str,"ROOT_DIR.CP0");
	XTVFS_GetFormattedDiskAlignSize(str, &alignSize);
	CU_ASSERT(alignSize == expectedAlign);
	ret_res |= !(alignSize == expectedAlign);

	/* prepare x;\  in str */
	strcpy(str,pPartName);
	strcat(str,"\\");

	status = TSTAUX_check_partition_size(str,pDeviceName,use_drive_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	status = TSTAUX_check_partition_format(str,pDeviceName,use_drive_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	/* prepare for next round */
	status = XTVFS_UnMount (pPartName, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	/* UnBind to re-Init and get the new sector per track number */
	status = XTVFS_UnBind(pPartName);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	return 		ret_res ; 
}


