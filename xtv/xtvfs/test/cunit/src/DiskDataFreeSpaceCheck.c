/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.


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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char s_buff[1024];
static char *s_aligned_buff = 0;

static unsigned long 	s_freeClustersStart = 0;
static unsigned long 	s_totalClustersStart = 0;
static unsigned long 	s_AdditionalConstSizeMB = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void InitConstDataAndFreeSpace(unsigned long constSizeInMB);
static void CheckFreeSpace(unsigned long expectedAllocCluster, unsigned long expectedConstMB);
static unsigned long ToClusters(XI64 *num_bytes);
static void MkDirs(unsigned long count);
static void RmDirs(unsigned long count);
static void CreatFiles(int is_stream, unsigned long count);
static void DeleteFiles(int is_stream, unsigned long count);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  check new API : XTVFS_DiskDataFreeSpace (MSCQ1076385).  
 					Not for Fusion, because it formats the disk.
 @return  Always 1
 @ingroup General_Tests
*/
/*	tests steps:
		1. format with const data 5000 
		2. allocate dir/files and check free space
		3. delete dir/files and check free space
		4. restore format with const data 0 (default)
*/
int DiskDataFreeSpaceCheck(void)
{
	unsigned long expected_alloc;
	unsigned long expected_constMB;

	/* 1. format with const data 5000  */
	expected_constMB = 5000;
	InitConstDataAndFreeSpace(expected_constMB);
	
	/* 2. allocate dir/files and check free space */

	MkDirs(10);
	expected_alloc = 10;
	CheckFreeSpace(expected_alloc, expected_constMB);

	CreatFiles(0, 10); /* data files */
	expected_alloc += 10;
	CheckFreeSpace(expected_alloc, expected_constMB);

	CreatFiles(1, 10);/* stream files (ext files) */
	expected_alloc += 10; 
	CheckFreeSpace(expected_alloc, expected_constMB);

	/* 3. delete dir/files and check free space */

	DeleteFiles(0, 10);/* data files */
	expected_alloc -= 10;
	CheckFreeSpace(expected_alloc, expected_constMB);

	DeleteFiles(1, 10);/* stream files (ext files) */
	expected_alloc -= 10; 
	CheckFreeSpace(expected_alloc, expected_constMB);
	
	RmDirs(10);
	expected_alloc -= 10; 
	CheckFreeSpace(expected_alloc, expected_constMB);

	/* 4. restore format with const data 0 (default) */
	expected_constMB = 0;
	InitConstDataAndFreeSpace(expected_constMB);

	return 1 ; 
}

static void InitConstDataAndFreeSpace(unsigned long constSizeInMB){

	XTVFSSTATUS 	status;
	int				handle;

	status = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_SetPpartInfoAdditionalConstSize(handle, constSizeInMB); 
	CU_ASSERT(XTVFS_SUCCEED == status);

	status = XTVFS_FormatEx("A:", handle);
	CU_ASSERT(XTVFS_SUCCEED == status);

	status = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(XTVFS_SUCCEED == status);

	s_totalClustersStart = 0; /* need to reset static params */
	CheckFreeSpace(0, constSizeInMB);
}

static void CheckFreeSpace(unsigned long expectedAllocCluster, unsigned long expectedConstMB){

	XTVFSSTATUS 	status;
	char			device_letter[] ="A:";
	XTVFSSpaceInfo	disk_info;
	unsigned long 	additional_const_size_MB;
	unsigned long 	free_clusters;
	unsigned long 	total_clusters;

	/* get disk free space info */
	status = XTVFS_DiskDataFreeSpace(device_letter, &disk_info, &additional_const_size_MB);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	free_clusters = ToClusters(&disk_info.diskfreespace);
	total_clusters = ToClusters(&disk_info.disktotalspace);

	/* init static params */
	if (s_totalClustersStart == 0){ 

		s_totalClustersStart = total_clusters;
		s_freeClustersStart = free_clusters;
		s_AdditionalConstSizeMB = additional_const_size_MB;
		printf("XTVFS_DiskDataFreeSpace results: total_clusters=%lu , free_clusters=%lu pAadditionalConstSizeMB = %lu\n",
				s_totalClustersStart, s_freeClustersStart, s_AdditionalConstSizeMB);
	}
	/* 
		check values:
		1. free cluster - the diff in the free space from the start test should equal to the test allocations  
		2. s_AdditionalConstSizeMB - the size is const - no change is expected.
	*/
	CU_ASSERT_FATAL(expectedAllocCluster == (s_freeClustersStart - free_clusters));
	CU_ASSERT_FATAL(expectedConstMB == s_AdditionalConstSizeMB); 

}

static unsigned long ToClusters(XI64 *num_bytes){
	
	XI64 			tmp;
	XSECTOR	 		num_sectors;
	
	XI64ShiftR(&tmp, num_bytes, 9);
	/*num_sectors is a xsector, even though we're in data partition, just in case*/
	XI64GetXsector(&tmp, &num_sectors);

	return Sectors2NumberOfClusters(num_sectors,64);
}

static void MkDirs(unsigned long count){

	XTVFSSTATUS 	status;
	char			sub_dir[10];
	int 			i; 

	printf(" *** MkDirs  count = %lu  ***\n", count);
	for (i = 0; i < count ; i++)
	{
		sprintf(sub_dir, "M_DIR%d",i);
	
		status = XTVFS_MkDir(sub_dir);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}	
}
static void RmDirs(unsigned long count){

	XTVFSSTATUS 	status;
	char			sub_dir[10];
	int 			i; 

	printf(" *** RmDirs  count = %lu  ***\n", count);
	for (i = 0; i < count ; i++)
	{
		sprintf(sub_dir, "M_DIR%d",i);
	
		status = XTVFS_RmDir(sub_dir);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}	
}

static void CreatFiles(int is_stream, unsigned long count){
	XTVFSSTATUS 	status;
	xtvfsMode		flags;
	char			file_name[10];
	int 			handle;
	int 			i;
	int 			num_written;

	printf(" *** CreatFiles  is_stream = %d ,count = %lu  ***\n", is_stream, count);

	if (s_aligned_buff == 0){ 
		s_aligned_buff = (char*)((((long)s_buff + 511)/512)*512);
	}
	flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
	strcpy(file_name, "MT0");
	if (is_stream){
		flags|= XFS_MODE_VFS;
		strcat(file_name, ".STR");
	}
	for (i = 0; i < count; i++){

		file_name[2] = '0' + i; /* change digit */
		
		printf(" *** CreatFiles  file_name = %s  ***\n", file_name);
		status = XTVFS_Open(file_name, flags, 0, &handle);
		CU_ASSERT(status == XTVFS_SUCCEED);

		status = XTVFS_WriteEx(handle, s_aligned_buff, 512, &num_written);
		CU_ASSERT(512 == num_written);
		CU_ASSERT(status == XTVFS_SUCCEED);
		
		status = XTVFS_Close(handle);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}

}
static void DeleteFiles(int is_stream, unsigned long count){

	XTVFSSTATUS 	status;
	xtvfsMode		flags;
	char			file_name[10];
	int 			handle;
	int 			i;
	int 			num_written;

	printf(" *** DeleteFiles  is_stream = %d ,count = %lu  ***\n", is_stream, count);

	strcpy(file_name, "MT0");
	if (is_stream){
		strcat(file_name, ".STR");
	}
	for (i = 0; i < count; i++){

		file_name[2] = '0' + i; /* change digit */
		
		status = XTVFS_Delete(file_name);
		CU_ASSERT(status == XTVFS_SUCCEED);
	}
}


