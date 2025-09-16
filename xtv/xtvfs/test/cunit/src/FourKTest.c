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
#include <string.h>
#include "xtvdisk.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "../../test_support/xtvfs_internal_test_support.h"
#include "../../test_support/nds_ATA_Wrapper.h"
#include "xtvfsutil.h" 
#include "TestXtvfs.h" 
#include "format_auxiliaries.h"
#include "test_auxiliaries.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int make_bad_sector_and_check_mount(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR bad_sector_location, int is_4k_drive);
static int format_4k_with_bad_sector(char * ppartname, char *pDeviceName, XSECTOR lba);
static int bad_sector_test_4k(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR boot_sec_loc);
static int bad_sector_test_512(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR boot_sec_loc);
static int format_with_bad_sector_4k(char *ppartname, char *pDeviceName, int dev_index);
static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive,int is_partition_based);
static int check_basic_format_validity(char *drive_letter, char *pDeviceName, int is_4k_layout);
static int wipe_sectors_dev_ID(MSD_DEVICE_ID deviceId, XSECTOR lba, int count);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
IMPORTATNT NOTE1: drives configuration
	For MOR STB, only one drive will be available and it can be either 512 or 4k.
	So all tests for A: should check the format layout and perform the test according to layout

	For NWNP, the tests below assume that that tests.cfg information will cause setting of:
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
	TSTAUX_get_sec_per_track_from_ppart() function is used to get the sec/track number from XDRIVE structure.

CUNIT TEST CONFIGURATIONS
	In order to cover all options that could happen in reality, the test should be run with different init setups configuration's
	smaller that 2TB disk options:
	-----------------------------
	STB with small 512 disk :  INIT_TESTS config will cover the option:  disk based- 512  spt=63 or spt=64
	NWNP:  INIT_TESTS config will cover:       disk based - 512 spt=63 or spt=64
	NWNP:  INIT_TESTS_4k config in addition will cover:       disk based - 4k spt=63 or spt=64
	NWNP:  INIT_TESTS_PART config will cover:      partition based- 4k spt=0
	NWNP:  INIT_TESTS_PART4k config will cover:      partition based- 4k spt=0

	STB with big (3TB) disk: INIT_TESTS_PART3TB in addition to will cover: evolution-partition based - 4k spt=0
 

	
*/
/**
 @brief  Test the layout for 4K/512 sector size???  For PC/MOR only.  In 3TB_fill scenario, test 
 	     does nothing.
 @return  Always 1
 @ingroup General_Tests
*/
int FourKTest(void)
{
	int 			ph_sec_size = 512, used_sec_size, res;
	int				is_4k_drive = 0;
	int  			is_partition_based = 1;
	int				spt, is_4k_compiled = 0;
	XTVFSSTATUS 	status ; 
	XSECTOR			saved_spt;
	char *			DeviceName1;
	int             ppartno, diskno;
	XDEBUG_DEFINE_FUNC(FourKTest);
    
	DeviceName1 = TSTAUX_GetDeviceName_by_config();


	/*no need to run the test with this configuration, the result will be the same as with E_INIT_TYPE_PARTITION3TB, so return success immediatly */
   	if (E_INIT_TYPE_PARTITION3TB_FILL == TSTAUX_get_init_tests_override_config()) 
	{
		return 1;
	}

    printf("############## 4k test Start ###############\n"); 
    printf("############## 0. Init ###############\n"); 
	/* is_4k_compiled will indicate if the 4k feature is supported at compilation level */
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	is_4k_compiled = 1;
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is defined ###############\n");		
#else
	printf("############### XTVSER_FEATURE_SUPPORT_4K_DRIVE is  NOT  defined ###############\n");		
#endif

	TSTAUX_init_buffers();

    printf("############## Prepare for drive A: testing ###############\n"); 

	/* check if ATA is supported. If not abort */
	spt = TSTAUX_get_spt_from_disk(DeviceName1);
	if (spt == -1) {
		printf("############### ATA not supported, aborting ###############\n");
	}
	CU_ASSERT_FATAL(spt != -1);
	printf("############### ATA is supported ###############\n");		
	ph_sec_size = TSTAUX_get_physical_sector_size_from_disk(DeviceName1);
	used_sec_size = ph_sec_size;
	printf("############### ph_sec_size = %d ###############\n", ph_sec_size);

	/* below condition will be replaced by simple condition of
	    if (ph_sec_size == 4096) 
	     only after test  infrastructure update when 
	     using  E_INIT_TYPE_FULL4K & E_INIT_TYPE_PARTITION4K init configuration will return ph_sec_size = 4096*/
	
	if ((ph_sec_size == 4096) || (E_INIT_TYPE_FULL4K == TSTAUX_get_init_tests_override_config())|| (E_INIT_TYPE_PARTITION4K == TSTAUX_get_init_tests_override_config())){
					is_4k_drive = 1;
	}

	/* check if we run partition based */
	CU_ASSERT_FATAL(NULL != pc_parseppart( &ppartno, "A:", ILLEGAL_CONTEXT)); 
	diskno = PPARTNO_TO_DISKNO(ppartno);
	if(VOLUME_IS_PARTITION(diskno)){  /* take info from disk driver */
		 saved_spt=0;
		 printf("############### phase 1 - boot at 0 (partition based), ATA is supported ###############\n");
		 res = RunTestPass(DeviceName1, "A:", is_4k_drive,is_partition_based);
		 CU_ASSERT(res == 0);

	}
	else {
			saved_spt = XITS_get_boot_sector_address(DeviceName1);
			is_partition_based=0;
			printf("############### phase 1 - boot at 63, ATA is supported ###############\n");
			XITS_set_spt_to_63(DeviceName1);
			res = RunTestPass(DeviceName1, "A:", is_4k_drive,is_partition_based);
			CU_ASSERT(res == 0);
			printf("############### phase 2 - boot at 64, ATA is supported ###############\n");
			XITS_set_spt_to_64(DeviceName1);
			res = RunTestPass(DeviceName1, "A:", is_4k_drive,is_partition_based);
			CU_ASSERT(res == 0);
			/* restore spt */
			if (saved_spt == 63) {
				XITS_set_spt_to_63(DeviceName1);
			}else{
				XITS_set_spt_to_64(DeviceName1);
			}
		}
	
	/* clean up */		
	status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	return 1 ; 
}

static int RunTestPass(char *pDeviceName, char *pPartName, int is_4k_drive, int is_partition_based)
{
	XTVFSSTATUS 	status ; 
	MSD_DEVICE_ID 	deviceId = -1;
	int 			alignSize, expectedAlign, ret_res = 0;
	char        	str[20];
	XI64			xlba;
	int 			use_drive_4K = 0;
	int				dev_index;
	XSECTOR			boot_sector_location;

	XDEBUG_DEFINE_FUNC(RunTestPass);
	
	/* 0. prepare */
	dev_index = XITS_get_device_index_by_name(pDeviceName);
	
	status = TSTAUX_wipe_sectors(pDeviceName, 0, 96);	/* start from clean disk. Use count of n x 8 to accomodate 4k drives */
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* rebind the partition so the boot sector location will be updated */
	status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	ret_res |= status;

	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	
    printf("##############  1. Verify the format correctness ###############\n"); 
	TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(pPartName));
	expectedAlign = 512;
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	if (is_4k_drive) {
		TSTAUX_set_boot_sector_location(dev_index, BOOT_SECTOR_LOCATION_4K);
		expectedAlign = 4096;
		use_drive_4K =1;
	}
#endif
    if (is_partition_based) {
		TSTAUX_set_boot_sector_location(dev_index, BOOT_SECTOR_LOCATION_4K_PARTITION_BASED);
    	}
	boot_sector_location = TSTAUX_get_boot_sector_location(dev_index);
	strcpy(str,pPartName);
	strcat(str,"\\");
	status = XTVFS_GetFormattedDiskAlignSize(str, &alignSize);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	CU_ASSERT(alignSize == expectedAlign);
	ret_res |= !(alignSize == expectedAlign);
	/* Check alignment function also with file anme */
	strcat(str,"ROOT_DIR.CP0");
	status = XTVFS_GetFormattedDiskAlignSize(str, &alignSize);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	CU_ASSERT(alignSize == expectedAlign);
	ret_res |= !(alignSize == expectedAlign);

	/* prepare x;\  in str */
	strcpy(str,pPartName);
	strcat(str,"\\");
	status = check_basic_format_validity(str,pDeviceName,use_drive_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;

    printf("##############  2. Format 4k layout using XTVFS_FormatEx ###############\n"); 
	status = TSTAUX_wipe_sectors(pDeviceName, 0, 96);	/* start from clean disk */
	/* XTVFS_FormatEx ()  can force 4k format on 512 drive */
	status = TSTAUX_unMount_formatEx(pPartName, LAYOUT_4K);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	ret_res |= status;
	/* Boot sector location was forced to 4k location, update boot sector location reference */
	if (is_partition_based ){
			 TSTAUX_set_boot_sector_location(dev_index,BOOT_SECTOR_LOCATION_4K_PARTITION_BASED );
		}
	else {
	         TSTAUX_set_boot_sector_location(dev_index, BOOT_SECTOR_LOCATION_4K);
		}
	
	status = check_basic_format_validity(str,pDeviceName,LAYOUT_4K);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;

	/* Prepare 512 layout for 512 drive */
	/* XTVFS_FormatEx ()  can not force 512 format on 4k drive. */
	if (!is_4k_drive) {
		/****************************/
		printf("############## 3.  Format 512 layout using XTVFS_FormatEx ###############\n"); 
		status = TSTAUX_wipe_sectors(pDeviceName, 0, 96);	/* start from clean disk */
		
		status = TSTAUX_unMount_formatEx(pPartName, LAYOUT_512);
		CU_ASSERT(status == XSTATUS_OK);
		ret_res |= status;
		/* update boot sector location reference */
		TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(pPartName));
		
		status = check_basic_format_validity(str,pDeviceName,LAYOUT_512);
		CU_ASSERT(status == XSTATUS_OK);
		ret_res |= status;
	}
	/****************************/
    /* Corrupting MBR (creating bad sector on lba 0) only if disk based */
	if (!is_partition_based) 
		{
		
			/* check if bad sector can be created, otherwise bad sector recovery test can not be performed.
				If yes, the bad sector would be recovered during the test */
			status=XITS_CreateBadSector(deviceId,0);
			CU_ASSERT(status == XSTATUS_OK);

			
			/* if ATA is disabled by emulation, it is not an error */
			if (!XITS_is_ATA_support_blocked( pDeviceName)) {
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
			}
		if (status == XSTATUS_OK) {
			/* force O_Direct, in order to force Linux to read from the disk and handle the bad sector. 
			    The bad sector is done using ATA pass through and not through standard read/wrirte commands.
			   So, Linux read from cache, as the cache is still valid since the bad sector was done at lower level (disk) */
			XITS_Set_force_O_DIRECT( pDeviceName, TRUE);
			if (!is_4k_drive) {
				printf("############## 4. Bad sectors test - 512 ###############\n"); 
				status = bad_sector_test_512(pPartName, deviceId, boot_sector_location);
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
			}
			else {
				printf("############## 5. Bad sectors test - 4k ###############\n"); 
				status = bad_sector_test_4k(pPartName, deviceId, boot_sector_location);
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
				printf("############## 6. test format with 4k drive and bad sector ###############\n"); 
				/* this test check that formating 4k drive is working correctly in the presence of bad sectors.
					Since each physical sector is 8 logical sectors, writing one sector does not fix all sectors.
					This test just verify that this does not affex=ct teh format alogorithm.
				*/
				status = format_with_bad_sector_4k(str,pDeviceName, dev_index);
			}
			/* test recovery when both MBR copies are bad
				it should recover when boot sector for 512 and 4096 is the same i.e. 64 */
			/* format as 4k drive */
			
			status = TSTAUX_unMount_formatEx(pPartName, LAYOUT_4K);
			CU_ASSERT(status == XSTATUS_OK);
			ret_res |= status;
			TSTAUX_set_boot_sector_location(dev_index, BOOT_SECTOR_LOCATION_4K);
			status = check_basic_format_validity(str,pDeviceName, LAYOUT_4K);
			CU_ASSERT(status == XSTATUS_OK);
			ret_res |= status;
			
			status=XITS_CreateBadSector(deviceId,0);
			CU_ASSERT(status == XSTATUS_OK);
			
			status = make_bad_sector_and_check_mount(pPartName, deviceId, 32, LAYOUT_4K);
			if (TSTAUX_get_sec_per_track_from_ppart(pPartName) == BOOT_SECTOR_LOCATION_4K) {
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
			}
			else {
				CU_ASSERT(status != XSTATUS_OK);
				ret_res |= !status;
			}
			if (!is_4k_drive) {
				/* test recovery when both MBR copies are bad with 512 drive.
					It should recover in any case */
				/* format as 512 drive */
				
				status = TSTAUX_unMount_formatEx(pPartName, LAYOUT_512);
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
				TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(pPartName));
				
				status = check_basic_format_validity(str,pDeviceName, LAYOUT_512);
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;

				status=XITS_CreateBadSector(deviceId,0);
				CU_ASSERT(status == XSTATUS_OK);

				status = make_bad_sector_and_check_mount(pPartName, deviceId, 32, LAYOUT_512);
				CU_ASSERT(status == XSTATUS_OK);
				ret_res |= status;
			}
		}
	}
	/* wipe sectors as some sectors remains bad in 4k disk i.e. sector 1 */
	TSTAUX_wipe_sectors(pDeviceName, 0, 96);	/* clean the previos 4k format */
	XITS_Set_force_O_DIRECT( pDeviceName, FALSE);

	return 		ret_res ; 
}


/**  @brief Make bad sector and check mount
	If mount pass, verify that the bad sector was correctted.
		
	@param[in] ppartname - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] deviceId The corresponding device ID
      @param[in] bad_sector_location where to make the bad sector. The address is absolute.
      @param[in] is_4k_drive flag indicating if the check is for 4k or 512 format layout

      @return int return the Mount status
*/
static int make_bad_sector_and_check_mount(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR bad_sector_location, int is_4k_drive)
{
	XI64			xlba;
	XTVFSSTATUS 	status,result ;

	char *buf;
	
	buf = TSTAUX_get_aligned_buf();

	status = XTVFS_UnMount (ppartname, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	status=XITS_CreateBadSector(deviceId,bad_sector_location);
	CU_ASSERT(status == XSTATUS_OK);

	status = XTVFS_Mount (ppartname);
	/* no need to check status. It will be checked	by calling function */
	

	if (status == XSTATUS_OK) {
		/* verify that bad sector was fixed */
		result = XITS_ReadVerifyBadSector(deviceId,bad_sector_location);
		CU_ASSERT(result != XSTATUS_OK);	/* give indication about the failure */
		status |=!result;
	}
	else {
		/* mount failed, re-format drive for next test */
		/* unmount, but do not check */
		wipe_sectors_dev_ID(deviceId, 0, 96);
		
		result = TSTAUX_formatEx(ppartname, is_4k_drive);
		CU_ASSERT(result== XSTATUS_OK);	/* give indication about the failure */
		status |=result;
	}
	return status;
}


/*  @brief format 4k while a bad sector exist in the relevant area
		
      @param[in] deviceId The corresponding device ID
      @param[in] lba where to make the bad sector. The address is absolute.

      @return int set if error occured
*/
static int format_4k_with_bad_sector(char * ppartname, char *pDeviceName, XSECTOR lba)
{
	XI64	xlba;
	int deviceId, ppartno;
	XTVFSSTATUS 	status; 
	
	CU_ASSERT_FATAL(NULL != pc_parseppart( &ppartno, ppartname, ILLEGAL_CONTEXT)); 
	deviceId = (pc_getpprt(ppartno,FALSE)->msd_dev_id);

	status=XITS_CreateBadSector(deviceId,lba);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	status = TSTAUX_unMount_formatEx(ppartname, 1);
	
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	
	status = check_basic_format_validity(ppartname, pDeviceName, LAYOUT_4K);
	CU_ASSERT(status == XSTATUS_OK);
	return status;
}


static int bad_sector_test_512(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR boot_sec_loc)
{
	int res, ret_res = 0;
	
	/****************************/
	res = make_bad_sector_and_check_mount(ppartname, deviceId, 0, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	/* do not check FSInfor sector. It is not used */
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+2, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+3, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+4, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+5, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	/* do not check FSInfor sector copy. It is not used */
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+8, LAYOUT_512);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;

	return 	ret_res;
}

static int bad_sector_test_4k(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR boot_sec_loc)
{
	int res, ret_res = 0;

	res = make_bad_sector_and_check_mount(ppartname, deviceId, 0, LAYOUT_4K);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, 32, LAYOUT_4K);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc, LAYOUT_4K);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;
	res = make_bad_sector_and_check_mount(ppartname, deviceId, boot_sec_loc+XTVFS_4K_LAYOUT_BACKUP_OFFSET, LAYOUT_4K);
	CU_ASSERT(res == XSTATUS_OK);
	ret_res |= res;

	return 	ret_res;
}

static int format_with_bad_sector_4k(char *ppartname, char *pDeviceName, int dev_index)
{
	int status, ret_res = 0;

	status = format_4k_with_bad_sector(ppartname, pDeviceName, 0);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	status = format_4k_with_bad_sector(ppartname, pDeviceName, 32);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	status = format_4k_with_bad_sector(ppartname, pDeviceName, TSTAUX_get_boot_sector_location(dev_index));
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;
	status = format_4k_with_bad_sector(ppartname, pDeviceName, 80);
	CU_ASSERT(status == XSTATUS_OK);
	ret_res |= status;

	return 	ret_res;
}

static int check_basic_format_validity(char *drive_letter, char *pDeviceName, int is_4k_layout)
{
	int res, ret_res;

	res = TSTAUX_check_partition_size(drive_letter, pDeviceName, is_4k_layout);
	
	CU_ASSERT(res == 0);
	ret_res = res;

	res = TSTAUX_check_partition_format(drive_letter, pDeviceName, is_4k_layout);
	
	CU_ASSERT(res == 0);
	ret_res |= res;
	
	return ret_res;

}

static int wipe_sectors_dev_ID(MSD_DEVICE_ID deviceId, XSECTOR lba, int count)
{
	int i;
	XTVFSSTATUS 	status; 
	char buff1[1024];
	char* buff = (char*)(((((int)buff1) + 511)/512)*512); /* need aligned buffer for direct IO in Linux  */

	memset(buff,0,512);
	for (i=0;i<count;i++) {
		status = MSD_HIGH_Write(deviceId,lba+i, buff,1);
		CU_ASSERT_FATAL(status == XSTATUS_OK); 
	}
	return status;
}


