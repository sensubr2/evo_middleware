/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
 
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
#include "xtvfsutil.h"
#include "format_auxiliaries.h"
#include "test_auxiliaries.h"
#include "xtvfs_internal_test_support.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int emulate_disk_size_format(char * pDriveletter, char *pDeviceName	, XSECTOR size);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**	@brief 	Used to test for correct partition size and data/stream ratio.
			Not for Fusion environment.
	@return  Always 1
	@ingroup General_Tests
*/
int PartSizeTest(void)
{
	char *		DeviceName1;
	char *      DeviceName2;
	/* Partition device name to be used for partition based operation. */
	char		PartName1[]={"/dev/sda1"};  /* default value can be chnaged later */
	char		PartLetter[]={"A:"};
	XSECTOR		disk_size;
	XTVFSSTATUS status ; 
	int			dev_index, ph_sec_size, spt;
	int			is_4k_drive = 0;

	TSTAUX_init_buffers();

	DeviceName1 = TSTAUX_GetDeviceName_by_config();
	strcpy(PartName1,DeviceName1);
	strcat(PartName1,"1");
	dev_index = XITS_get_device_index_by_name(DeviceName1);

	XITS_set_spt_to_63(DeviceName1);
	spt = TSTAUX_get_spt_from_disk(DeviceName1);
	if (spt == -1) {
		printf("############### ATA not supported, aborting ###############\n");
	}
	CU_ASSERT_FATAL(spt != -1);
	printf("############### ATA is supported ###############\n");		
	ph_sec_size = TSTAUX_get_physical_sector_size_from_disk(DeviceName1);
	printf("############### ph_sec_size = %d ###############\n", ph_sec_size);
	if (ph_sec_size == 4096) {
		is_4k_drive = 1;
		XITS_set_spt_to_64(DeviceName1);
	}
	if (spt == 64) {
		XITS_set_spt_to_64(DeviceName1);
	}
	/* test using the size from configuration file */
	TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(PartLetter));
	disk_size = GetDiskTotalLba(dev_index);
	printf("disk size="XSECTOR_FORMAT_STRING" sectors\n", disk_size);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter,DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 80 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 160000000);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 160 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 312579695);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 250 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 488397168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 300 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 586114704);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 300 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 586072368);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 320 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 625142448);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 500 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 976773168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/*  1 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 1953525168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 1.2 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 2453525168lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/*  1.5 TB special case, the disk size of DRX895 which is hard coded in the mount code */
	emulate_disk_size_format(PartLetter, DeviceName1, 2930277168lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 1.5 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 3000000000lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 2 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 0xffff0000);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* > 2 TB, must use partition based operation */
	init_tests_part3TB();
	is_4k_drive = 1;
	dev_index = XITS_get_device_index_by_name(PartName1);
	TSTAUX_set_boot_sector_location(dev_index, 0);	/* partition based */
	/* 3 TB (3*(10^12)/512*/
	emulate_disk_size_format(PartLetter, PartName1, 5859375000u);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, PartName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);

	/* 4 TB (4*(10^12)/512*/
	emulate_disk_size_format(PartLetter, PartName1, 7812500000);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, PartName1, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
//	status = XTVFS_UnMount(PartLetter,0); 
//	CU_ASSERT(XTVFS_SUCCEED == status);
//	status = XTVFS_UnBind (PartLetter);
//	CU_ASSERT(XTVFS_SUCCEED == status);

	XITS_Set_Total_LBA_emulation(DeviceName1, 0);  /* reset emulation size */

#ifdef MOR_TEST
	return 1 ; 
#endif
	/* check 4k drive */
	is_4k_drive = 1;
	init_tests_4k();

	dev_index = XITS_get_device_index_by_name(DeviceName1);
	TSTAUX_set_boot_sector_location(dev_index, TSTAUX_get_sec_per_track_from_ppart(PartLetter));  /* disk based */
	status = TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	disk_size = GetDiskTotalLba(dev_index);
	printf("disk size="XSECTOR_FORMAT_STRING" sectors\n", disk_size);

	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);

	emulate_disk_size_format(PartLetter, DeviceName1, 160000000);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 160 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 312579695);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 250 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 488397168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 300 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 586114704);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 300 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 586072368);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 320 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 625142448);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 500 GB */
	emulate_disk_size_format(PartLetter, DeviceName1, 976773168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/*  1 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 1953525168);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 1.2 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 2453525168lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/*  1.5 TB special case, the disk size of DRX895 which is hard coded in the code 
		it should is NOT a special case if it is 4k drive */
	emulate_disk_size_format(PartLetter, DeviceName1, 2930277168lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 1.5 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 3000000000lu);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);
	/* 2 TB */
	emulate_disk_size_format(PartLetter, DeviceName1, 0xffff0000);
	status = TSTAUX_check_data_partition_size_is_correct(PartLetter, DeviceName1, 1);
	CU_ASSERT(XTVFS_SUCCEED == status);

	/* No need to test bigger size, since above 2 Tb is always 4k aligned and was tested above*/
	return 1 ; 
}
/* separate test. Can be called in scope of configuration setup. Enable to "emulate" 500Gb disk on disk of 3TB */

int SetLBA_Emulation500Gb_Test(void)
{
	char *		DeviceName;

	DeviceName = TSTAUX_GetDeviceName_by_config();
	printf("set total LBA emulation to 500gb (976773168) \n");

	XITS_Set_Total_LBA_emulation(DeviceName, 976773168);

return 1 ; 
}
/* separate test. Can be called in scope of configuration setup. To "emulate" 1TB disk on disk of 3TB */


int SetLBA_Emulation1TB_Test(void)
{
	char *		DeviceName;

	DeviceName = TSTAUX_GetDeviceName_by_config();
	printf("set total LBA emulation to 1TB (1953525168) \n" );

	XITS_Set_Total_LBA_emulation(DeviceName, 1953525168);

return 1 ; 
}

/* separate test. Should be run once you finish to run the test/tests, for which you used one of LBA emulations above.  */

int ResetLBA_EmulationTest(void)
{
	char *		DeviceName;

	DeviceName = TSTAUX_GetDeviceName_by_config();
	printf("reset Total LBA emulation\n");

	XITS_Reset_Total_LBA_emulation(DeviceName);
	

return 1 ; 
}

static int emulate_disk_size_format(char * pDriveletter, char *pDeviceName	, XSECTOR size)
{
	XTVFSSTATUS status ; 

	XITS_Set_Total_LBA_emulation(pDeviceName, size);
	status = TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	return 0;
}
