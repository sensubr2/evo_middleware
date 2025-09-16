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
#include "../../test_support/xtvfs_internal_test_support.h"
#include "xtvdisk.h"
#include "format_auxiliaries.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20  
XDEBUG_DEFINE_FILE("CorruptionInRootTest.c",XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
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
static int corrupt_sector(MSD_DEVICE_ID deviceId, XSECTOR corrupted_sector_location);
static void fillRootDir(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/**
 @brief  Check mount and format operation after corruption in root directory.  Not for Fusion.
 @return  Always 1
 @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
/*	the meaning of corruption of data is that it can be read but it
	contain garbage.
	therefore, in case there is a corruption in the root dir we expect:
	1. succeed of mount operation  ( it should ignore it  see MSCQ729052 )
	2. success of format operation (whatever was wrriten before -it initialize it)

	the tests steps:
	1. create some directories and files under root
	2. corrupt the root in the first sector
	3. try to do remount --> success
	4. try to do format  --> success

	doesnt run in fusion.
*/
int CorruptionInRootTest(void)
{
	XSTATUS 		stat;
	int 			res;
	char* 			drive_letter = "A:";
	MSD_DEVICE_ID 	deviceId = -1;
	XSECTOR		 	rootdir_start;
	xtvfsFile 		handle_2_close;
	char 			DeviceName[DEVICE_NAME_BUFFER_SIZE];


	MSD_HIGH_GetInternalDeviceName(DeviceName, DEVICE_NAME_BUFFER_SIZE); 
	stat = MSD_HIGH_GetIdFromString(DeviceName, &deviceId);
	CU_ASSERT_FATAL(stat == XSTATUS_OK);

	/* Create some directories and files under root */
	fillRootDir();

	rootdir_start = getRootDirStart(drive_letter);

	/* Corrupt the root in the first sector */
	res = corrupt_sector(deviceId, rootdir_start);
	CU_ASSERT(res == XSTATUS_OK);


	/* assert remount succeed */
	res = XTVFS_UnMount(drive_letter, 0);
	CU_ASSERT(res == XTVFS_SUCCEED);
	res = XTVFS_Mount(drive_letter);
	CU_ASSERT(res == XTVFS_SUCCEED);

	/* assert format succeed */
	res = TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(res == XTVFS_SUCCEED);

	return 1 ; 
}


static XSECTOR getRootDirStart(char* drive_letter)
{
	XSTATUS 		stat;
	int 			ppartno ; 
	PHPARTITION*	phpart ; 
	XSECTOR		 	Regionsize, rootdir_start;
	unsigned long next_chunk_start_cluster;
	int				chunk_start_cluster = 0;
	
	/* Get root dir lba */
	stat =	XITS_GetContiguousPartitionRegionRange(drive_letter,
		        XTVFS_DISK_REGION_ROOTDIR, NULL, chunk_start_cluster,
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

/**  @brief corrupt a sector by writing garbage to it
	
  @param[in] deviceId The corresponding device ID
  @param[in] corrupted_sector_location where to make the 
             corrupted sector. The address is absolute.
  @return int - the write status
*/
static int corrupt_sector(MSD_DEVICE_ID deviceId, XSECTOR corrupted_sector_location)
{
	int res;
	char buf[] = 
		"ÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿ";

	res = MSD_HIGH_Write(deviceId,corrupted_sector_location, buf,1);
	CU_ASSERT_FATAL(res == XSTATUS_OK);

	return res;
}

/*
	This function create 10 directories and 10 files under root.
	Each root sector contain 16 entries, so here
	we have 2 sectors in the root (20 entries).
*/
static void fillRootDir(void) 
{
	XTVFSSTATUS stat;
	xtvfsFile 	handle; 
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
}


