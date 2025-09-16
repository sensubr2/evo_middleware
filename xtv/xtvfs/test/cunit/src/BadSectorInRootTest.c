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
#include "nds_ATA_Wrapper.h"
#include "xtvfs_test_support.h"
#include "xtvfs_internal_test_support.h"
#include "msd_high.h"
#include "xtvdisk.h"

XDEBUG_DEFINE_FILE("BadSectorInRootTest.c",XFS)
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static int device_id = 0;
static char base_dir_name[] = "A:\\dir";
static char base_file_name[] = "A:\\file";
static const int s_num_of_dirs_and_files = 10;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XSECTOR getRootDirStart(char* drive_letter);
static int make_bad_sector_and_check_mount(char *ppartname, MSD_DEVICE_ID deviceId, 
											XSECTOR bad_sector_location, char *device_name);
static xtvfsFile fillRootDir(void);
static void cleanRootDir(xtvfsFile handle2close) ;
static void accessSecondSector(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Create files in the root directory, make bad sector in the root and then mount in order to recover.
		    The expected behavior is that the root will be recovered from its copy.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int BadSectorInRootTest(void)
{
	char *		DeviceName1;
	XSTATUS 		stat;
	int 			res;
	char* 			drive_letter = "A:";
	MSD_DEVICE_ID 	deviceId = -1;
	unsigned long 	rootdir_start;
	xtvfsFile 		handle_2_close;

	/* prepare */
	TSTAUX_init_buffers();	
	DeviceName1=TSTAUX_GetDeviceName_by_config();
	
	stat = MSD_HIGH_GetIdFromString(DeviceName1, &deviceId);
	CU_ASSERT_FATAL(stat == XSTATUS_OK);

	/* Create some directories and files under root */
	handle_2_close = fillRootDir();
	
	/* force O_Direct, in order to force Linux to read from the disk and handle the bad sector. 
		The bad sector is done using ATA pass through and not through standard read/write commands.
	   So, Linux read from cache, as the cache is still valid since the bad sector was done at lower level (disk) */
	XITS_Set_force_O_DIRECT( DeviceName1, XTRUE);

	rootdir_start = getRootDirStart(drive_letter);

	/* Corrupt the root in the first sector */
	res = make_bad_sector_and_check_mount(drive_letter, deviceId, rootdir_start, DeviceName1);
	CU_ASSERT(res == XSTATUS_OK);

	/* Corrupt the root in other sector */
	res = make_bad_sector_and_check_mount(drive_letter, deviceId, rootdir_start+1, DeviceName1);
	CU_ASSERT(res == XSTATUS_OK);

	accessSecondSector();

	/* cleanup */
	XITS_Set_force_O_DIRECT( DeviceName1, XFALSE);
	
	cleanRootDir(handle_2_close);

	return 1 ; 
}


static XSECTOR getRootDirStart(char* drive_letter)
{
	XSTATUS 		stat;
	int 			ppartno ; 
	PHPARTITION*	phpart ; 
	XSECTOR		 	Regionsize, rootdir_start;
	unsigned long 	next_chunk_start_cluster;
	int				chunk_start_cluster = 0;
	
	/* Get root dir lba */
	stat =	XITS_GetContiguousPartitionRegionRange(drive_letter, XTVFS_DISK_REGION_ROOTDIR, NULL, chunk_start_cluster,
								&rootdir_start, &Regionsize, &next_chunk_start_cluster);
	CU_ASSERT_FATAL(stat == XSTATUS_OK); 

	/* Add to rootdir_start the partition start in order to make it absolute */
	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	phpart = pc_getpprt(ppartno,TRUE); 
	XDEBUG_ASSERT(NULL != phpart); 
	rootdir_start += phpart->physical_partition_start;

	return rootdir_start;

}

/*
This function create 10 directories and 10 files under root.
Each root ector contain 16 entries, so here
we have 2 sectors in the root (20 entries).
*/
static xtvfsFile fillRootDir(void) 
{
	XTVFSSTATUS stat;
	xtvfsFile 	handle, handle_2_close_later; 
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
	return handle;
}

static void cleanRootDir(xtvfsFile handle2close)
{
	XTVFSSTATUS stat;
	int			i;
	char        dir_name[30], stream_name[30];

	
	/* Remove the dirs and files under root*/
	for (i=0; i<s_num_of_dirs_and_files; i++) {
		sprintf(dir_name,"%s%d",base_dir_name,i);
		sprintf(stream_name,"%s%d.str",base_file_name,i);
		
		stat = XTVFS_RmDir(dir_name);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 

		stat = XTVFS_Delete(stream_name);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	}
}

/*  @brief Make bad sector and check mount
	If mount pass, verify that the bad sector was correctted.
		
	@param[in] ppartname - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] deviceId The corresponding device ID
      @param[in] bad_sector_location where to make the bad sector. The address is absolute.
      @param[in] is_4k_drive flag indicating if the check is for 4k or 512 format layout

      @return int return the Mount status
*/
static int make_bad_sector_and_check_mount(char *ppartname, MSD_DEVICE_ID deviceId, XSECTOR bad_sector_location, char *device_name)
{
	XI64			xlba;
	XTVFSSTATUS 	status ;
	int was_bad_sector_found = 1;
	int res;
	char *buf;
	
	buf = TSTAUX_get_aligned_buf();

	status = XTVFS_UnMount (ppartname, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	status=XITS_CreateBadSector(deviceId,bad_sector_location);
	CU_ASSERT(status == XSTATUS_OK);
	
	/* We call here to CU_ASSERT and not CU_ASSERT_FATAL since it might fail 
	if bad sector creation does not supported by the disk, but we need to do
	XTVFS_Mount even when not supported, for the following tests.*/
	CU_ASSERT(status == XSTATUS_OK);
	status = XTVFS_Mount (ppartname);
	/* no need to check status. It will be checked  by calling function */
	if (status == XSTATUS_OK) {
		/* verify that bad sector was fixed */
		res = MSD_HIGH_Read(deviceId,bad_sector_location, buf,1);
		CU_ASSERT_FATAL(res == XSTATUS_OK);
/*
		res = NAW_ReadVerify(deviceId, &xlba, 1, &xlba, &was_bad_sector_found);
		CU_ASSERT_FATAL(was_bad_sector_found == 0);
		CU_ASSERT_FATAL(res == XSTATUS_OK);
*/
	}
	else {
		/* mount failed, re-format drive for next test */
		/* unmount, but do not check */
		TSTAUX_wipe_sectors(device_name, 0, 96);
		res= TSTAUX_Rebind_format_by_config(WITH_FORMAT);
		CU_ASSERT(res == XSTATUS_OK);	/* give indication about the failure */
	}
	return status | res;
}

static void accessSecondSector(void)
{
	XTVFSSTATUS stat;
	xtvfsFile 	handle; 
	int			i=s_num_of_dirs_and_files-2;		/* Access a file in the second sector [file8] */
	char        file_name[20];
	
	sprintf(file_name,"%s%d.str",base_file_name,i);

	/* Access a file in the second sector of the Root and ensure is succeed */
	stat = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS , 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

}


