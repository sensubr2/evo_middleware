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
static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive, char *arg);
int FormatUtilityCheckTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
IMPORTATNT NOTE1: drives configuration
	For MOR STB, only one drive will be vaiable and it can be either 512 or 4k.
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
 @brief  Checks that partition on disk is formatted correctly after running
 		 the format utility XTVFS_Format. Similar to FormatCheckTest(). For MOR only.
 @return  Always 1
 @ingroup General_Tests
*/
int FormatUtilityCheckTest(void)
{
#ifndef MOR_TEST

    printf("############## FormatUtilityCheckTest can run only on MOR platform ###############\n"); 
	CU_ASSERT_FATAL(0);

	return 1 ; 
#endif

#if defined(XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME)
	char        	DeviceName1[] = "/dev/sda";
#else
	char        	DeviceName1[] = "/dev/hda";
#endif
	MSD_DEVICE_ID 	deviceId1 = -1;
	int 			ph_sec_size = 512, used_sec_size, res;
	int				is_4k_drive = 0;
	int				spt, is_4k_compiled = 0;
	XTVFSSTATUS 	status ; 

	XDEBUG_DEFINE_FUNC(FormatUtilityCheckTest);


    printf("############## FormatUtilityCheckTest Start ###############\n"); 
    printf("############## 0. Init ###############\n"); 
	/* is_4k_compiled will indiocate if the 4k feature is supported at compilation level */
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	is_4k_compiled = 1;
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is defined ###############\n");		
#else
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is  NOT  defined ###############\n");		
#endif

	TSTAUX_init_buffers();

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
	printf("############### ATA is supported ###############\n");		
	ph_sec_size = TSTAUX_get_physical_sector_size_from_disk(DeviceName1);
	used_sec_size = ph_sec_size;
	printf("############### ph_sec_size = %d ###############\n", ph_sec_size);
	if (ph_sec_size == 4096) {
		is_4k_drive = 1;
	}

	printf("############### check format validity ###############\n");
	res = RunTestPass(DeviceName1, "A:", is_4k_drive, "d");
	CU_ASSERT(res == 0);
	res = RunTestPass(DeviceName1, "A:", is_4k_drive, "p");
	CU_ASSERT(res == 0);
	res = RunTestPass(DeviceName1, "A:", LAYOUT_4K, "d4k");
	CU_ASSERT(res == 0);
	res = RunTestPass(DeviceName1, "A:", LAYOUT_4K, "p4k");
	CU_ASSERT(res == 0);
	return 1 ; 
}



/*  @brief Test format utility operation
	Stages:
		Wipe relevant sectors with zeros before format
		Format the drive as needed
		Check proper alignment
		Check format is valid
		
      @param[in] pDeviceName The corresponding device name
	@param[in] pPartName - letter to be used. 
      @param[in] arg pointer to format utility oerands

      @return int set if error occured
*/
static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive, char *arg)
{
	XTVFSSTATUS 	status ; 
	int 			ret_res = 0;
	char        	str[50];
	int 			use_drive_4K = 0, res, wipeStartSector;
	int				devIndex;

	XDEBUG_DEFINE_FUNC(RunTestPass);
	
	/* format */
	/* wipe sectors before format to verify the format check */
	wipeStartSector = 0;
	strcpy(str, pDeviceName);
	if (arg[0] == 'p') {
		strcat(str, "1");
		wipeStartSector = 63;
	}
	devIndex = XITS_get_device_index_by_name(pDeviceName);
	
	/* need to wipe the disk such that all the sectors that will be written during formating will be zero before.
	     So number need was set to 96 to wipe disk up to start of FAT, in all cases */
	status = TSTAUX_wipe_sectors(pDeviceName, wipeStartSector, 96);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* UnBind to re-Init and get the new sector per track number */
	status = XTVFS_UnBind(pPartName);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* Build formating command and send to system 
	   it is assumed that the format utility is in teh same folder as the test program */
	/* update command  */
	strcpy(str,"xtvfs_format ");
	strcat(str, pDeviceName);
	if (arg[0] == 'p') {
		strcat(str, "1");
	}
	strcat(str, " ");
	strcat(str, arg);
	printf("######### formating command is %s ###############\n", str);
	res = system(str);
	if (res == -1) {
		printf("errno=%d, %s \n", errno, strerror(errno));
	}
	CU_ASSERT_FATAL(res != -1);
	printf("######### formating was OK ###############\n");
	/*  prepare for testing the format */
	printf("######### test the format ###############\n");
	status = TSTAUX_bind_mount(pDeviceName, pPartName);
	strcpy(str, pDeviceName);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	
	/* Run XTVFS_Format  can be any drive (512 or 4k)
	*/
    printf("##############  Verify the format correctness ###############\n");
	/* if disk is not 4k, then partition start is determined by the spt during format.
		It can be retrived from ppart. If it is 4k drive the location is fixed at BOOT_SECTOR_LOCATION_4K */
	TSTAUX_set_boot_sector_location(devIndex, TSTAUX_get_sec_per_track_from_ppart(pPartName));
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	if (is_4k_drive) {
		TSTAUX_set_boot_sector_location(devIndex, BOOT_SECTOR_LOCATION_4K);
		use_drive_4K =1;
	}
#endif

	/* prepare x;\  in str */
	strcpy(str,pPartName);
	strcat(str,"\\");

	/* chck only for disk based (even if formatted as partition). Since the check is based on GetTotalLba from disk  */
	status = TSTAUX_check_partition_size(str,pDeviceName,use_drive_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	status = TSTAUX_check_partition_format(str,pDeviceName,use_drive_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	/* prepare for next round */
	status = XTVFS_UnMount (pPartName, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	return 		ret_res ; 
}

