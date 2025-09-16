/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  Copyright © 2014 - 2014 by Cisco Systems, Inc. All rights reserved.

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
#include <assert.h>


/* project include files */
#include "xtvfsapi.h"
//#include "xdebug_ng_local.h"
#include "device_access_test_support.h"
#include "xtvdisk.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* filey type */
typedef enum _FILE_TYPE {
	DATA_FILE = 0,  
	SMALL_STR_FILE, 
	LARGE_STR_FILE
} FILE_TYPE;

typedef struct _CB_INFO
{
	LBA lba;
	unsigned long expected_area_offset ; 
} CB_INFO;

/* files size in sectors */
#define DATA_FILE_SIZE_IN_SC 512 
#define SMALL_FILE_SIZE_IN_SC 1024 
#define LARGE_FILE_SIZE_IN_SC 3008*10 /* 10 clusters */

/* num files */
#define NUM_SMALL_FILES 4
#define NUM_LARGE_FILES 4
#define NUM_DATA_FILES 4

#define MAX_FILE_HANDLES 5

#define FILE_PATH 20

#define ARRAY_SIZE 10

#define DEVICE_NAME_BUFFER_SIZE 20

#define STREM_ALLOC_UNIT  2*3008  /* 2 clusters in sectors */

#define FALSE 0
#define TRUE 1
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char s_drive_letter[] = "A:";

static char s_device_name[] = "/dev/sda";
/* 
    in regular case - /dev/sda1
    in emulation of 3 partitions - /dev/sda3 
*/
static char s_part_name[DEVICE_NAME_BUFFER_SIZE];

/* MBR used for emulate disk with 3 partitions */
static char s_upc_boot_sec[] = "00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001010083fe3f3e3f00000040710f000000013f83fe7f387f710f007a483d000000413901fefffff9b94c004892eb390000000000000000000000000000000055aa";

/* the regular case. will be update in case of 3 partitions emulation */
static int s_partition_start = 63;

static char data_file[NUM_DATA_FILES][FILE_PATH] = {"D1","D2","D3","D4"};
static char small_file[NUM_SMALL_FILES][FILE_PATH] = {"S1.STR","S2.STR","S3.STR","S4.STR"};
static char large_file[NUM_LARGE_FILES][FILE_PATH] = {"L1.STR","L2.STR","L3.STR","L4.STR"};
static char full_path [FILE_PATH + 10];

/* use in the callbacks: */
static CB_INFO s_cb_info_array [ARRAY_SIZE]; /* for make bad secotr /  scan */
DATS_AREA* s_area_of_bad_sector_create; /* for scan */
static int s_num_bad_sector_found = 0; /* for scan */
static int s_num_bad_sector_create = 0; /* for make bad secotr */
static int s_num_files_found = 0;	/* for xtvfsls */
static unsigned long s_corrent_chunk_offset = 0; /* for wipe/mapregion */
static XSECTOR s_last_chunk_lba = 0;/* for mapregion */


static char		s_buff[STREM_ALLOC_UNIT*512 + 512 /* for alignment*/]; /* 2 clusters*/
static char 	*s_aligned_buffer;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** general **/
static void formatAndMountPart(int is_many_partitions);
static void getPtable(unsigned char* aligned_buff);
static void ReReadPtable(void);
static void UnMountBind(void);
static void MountBindAsPart(void);
static void CreateFiles(const char* dir_in, FILE_TYPE fileType, int numFiles, unsigned long numSc);
static void SetExpectedBadSecInArrayInfo(int startArrayIndex, unsigned long startOffset, 
										 unsigned long intervalOfBadSec, unsigned long BadSecCount);
static void ReadZeros(char* file_path, unsigned long sec_offset, int num_sec);
static void CreateHugeFile(char* file_name);
static void ComperAndDelete(char* file_name1, char* file_name2);

/** tests **/
static void DatsTest_Regular(void);
static void DatsTest_Emulate3parts(void);  /* TBD not used now */
static void DatsTestEx(void);
static void DatTestDataFile(char* sub_dir_path);
static void DatTestSmallStreamFile(char* sub_dir_path);
static void DatTestFragStreamFile(char* sub_dir_path);
static void DatTestDir(char* dir_path);
static void DatTestAreas(void);


static void DatsTest_prepareRelease(void);
static void DatsTest_ident(void);
static void DatsTest_spindown(void);
static void DatsTest_setPowerState(DEVICE_HANDLE handle, XTV_POWER_STATE power_state);
static void DatsTest_freespace(void);
static void DatsTest_copy(void);
static void DatsTest_xtvfsls(char* dir_path, int num_file_expected);
static void DatsTest_getAreaSize(DATS_AREA *p_area, unsigned long *p_size_in_sec);
static void DatsTest_checkAreaSize(char* file_path, unsigned long expected_size_in_sc);
static void DatsTest_mkbadsctByPercentageAndFix(char* file_path, unsigned long size_in_sc);
static void DatsTest_mkbadsctByInetrvalAndFix(char* file_path, unsigned long size_in_sc,
												int interval);
static void DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_TYPE area_type, 
 													 char* file_path, int offset, 
									  				 int num_sec);
static void DatsTest_wipeInArea(XTVFS_DISK_REGION_TYPE area_type, char* file_path, int offset, 
									  int num_sec);
static void DatsTest_map(XTVFS_DISK_REGION_TYPE area_type, char* file_path, 
							 int offset, int num_sec);
static void DatsTest_maplba(LBA lba , XTVFS_DISK_REGION_TYPE expected_area_type, 
								 char* expected_file_path, unsigned long expected_area_offset);

/** callbacks **/
static void DatsTest_bad_sector_create_cb(LBA lba, unsigned long area_offset, 
												   void *private_data);
static void DatsTest_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, 
												int is_read_verify,
												void *private);
static void DatsTest_no_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, 
												int is_read_verify,
												void *private);
static void DatsTest_file_cb(char *filename, XI64* fsize, int is_dir, void *private);
static void DatsTest_wipe_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
								  void *private);
static void DatsTest_mapregion_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
								  void *private);
static void DatsTest_slow_chunk_empty_cb(LBA lba, int chunk_size, void *private); 

static void DatsTest_progress_empty_cb(LBA lba, int percent_left, void *private); 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
int DatsTest(void);

/**
 @brief  Test dats layer (device_access_test_support.c) of xtvfs_utils (MSCQ506161).
 		  For the MOR environment only.
 @return  Always 1
 @ingroup General_Tests
*/
/*
   check the following operations:
   	- DATS_DevicePrepare
   	- DATS_DeviceRelease
   	- DATS_PrintIdentInfo
   	- DATS_SpinDown
   	- DATS_GetFilesIndir
   	- DATS_PrintFreeSpace
   	- DatsTest_copy
   	- DATS_BadSectorCreate
   	- DATS_ScanRegionForBadSectors
   	- DATS_OperateOnChunk
   	- DATS_MapLbaToRegion
*/
int DatsTest(void)
{
	DatsTest_Regular();
	return 1;
}


/*
\ DatsTest_Regular
   test disk with one partition.
*/
static void DatsTest_Regular(void)
{	
    printf("start : DatsTest_Regular\n");
	formatAndMountPart(0);
	DatsTestEx();
    printf("end : DatsTest_Regular\n");
}


/*
\ DatsTest_Emulate3parts
    test disk with several partitions.

    in a single run it works fine but with DatsTest_Regular there is assert - 
    might be due to the overwrite of partition table (although we reset it back). 
    was not fully resolved and there for, for now, it doesn't run as part of DatsTest.
*/ 
#if 0    /* TBD avoid warning until test will be fixed */ 
static void DatsTest_Emulate3parts(void)
{	
    printf("start : DatsTest_Emulate3parts\n");
	formatAndMountPart(1);
	DatsTestEx();
    printf("end : DatsTest_Emulate3parts\n");
}
#endif
/* 
	A. create files for the tests
	B. unbind and unmount - so dats will do bind and mount by itself
	C. perform tests on dats API
	D. clean up - format the disk
*/
static void DatsTestEx(void)
{
	XTVFSSTATUS status;

/********* create files for the tests *********/
	
	/* 1.  creat files under root dir */
	CreateFiles(NULL, DATA_FILE, 	  NUM_DATA_FILES,  DATA_FILE_SIZE_IN_SC);
	CreateFiles(NULL, SMALL_STR_FILE, NUM_SMALL_FILES, SMALL_FILE_SIZE_IN_SC);	
	CreateFiles(NULL, LARGE_STR_FILE, NUM_LARGE_FILES, LARGE_FILE_SIZE_IN_SC);

	/* 2.   creat files under DIR */
	status = XTVFS_MkDir("DIR");
	CU_ASSERT(status == XTVFS_SUCCEED);
	CreateFiles("DIR", DATA_FILE, 	  NUM_DATA_FILES,  DATA_FILE_SIZE_IN_SC);
	CreateFiles("DIR", SMALL_STR_FILE, NUM_SMALL_FILES, SMALL_FILE_SIZE_IN_SC);	
	CreateFiles("DIR", LARGE_STR_FILE, NUM_LARGE_FILES, LARGE_FILE_SIZE_IN_SC);

	
/**** unbind and unmount - so dats will do it itself ****/

	UnMountBind();

/********* perform tests on dats  API *********/

	/* 
	    DATS_DevicePrepare / DATS_DeviceRelease
	*/
	DatsTest_prepareRelease();  
	printf("end : DatsTest_prepareRelease\n");

	/* 
	    DATS_PrintIdentInfo / DATS_SpinDown
	*/
	DatsTest_ident();
	printf("end : DatsTest_ident\n");
	DatsTest_spindown();
	printf("end : DatsTest_spindown\n");

	/*
	   DATS_GetFilesIndir 

		   +2 refers to ROOT_DIR.CP0 and DIR directory. 
		   *2 reffer to EXT file
	*/ 
	DatsTest_xtvfsls("\\", NUM_SMALL_FILES*2 + NUM_LARGE_FILES*2 + NUM_DATA_FILES + 2);
	printf("end : DatsTest_xtvfsls on root dir\n");
	DatsTest_xtvfsls("DIR", NUM_SMALL_FILES*2 + NUM_LARGE_FILES*2 + NUM_DATA_FILES);
	printf("end : DatsTest_xtvfsls on DIR\n");

	/*
	    DATS_PrintFreeSpace 
	*/
	DatsTest_freespace();
	printf("end : DatsTest_freespace\n");

	/*
	    DatsTest_copy 
	*/
	DatsTest_copy();
	printf("end : DatsTest_copy\n");

	/* 
	     DATS_BadSectorCreate 
	     DATS_ScanRegionForBadSectors
	     DATS_OperateOnChunk (wipe /map region)
	     DATS_MapLbaToRegion 
	    
	*/ 

/* DATA FILE TEST -  mkbadsector , scan, wipe, map */
	DatTestDataFile("\\");
	DatTestDataFile("DIR\\");

/* SMALL STREAM FILE TEST -  mkbadsector , scan, wipe, map */
	DatTestSmallStreamFile("\\");
	DatTestSmallStreamFile("DIR\\");

/* FRAGMENTED STREAM FILE TEST  -  mkbadsector , scan, wipe, map */
	DatTestFragStreamFile("\\");
	DatTestFragStreamFile("DIR\\");

/* DIR TEST -  mkbadsector , scan , map */
	DatTestDir("DIR");
	MountBindAsPart();
    status = XTVFS_RmDir("DIR"); /* rm dir to avoid errors in next test cause of bad sectors */
	CU_ASSERT(status == XTVFS_SUCCEED);			
	UnMountBind();
	
/* AREAS TEST - mkbadsector , scan , map , wipe */
	DatTestAreas();

/********* clean up *********/
	
	status = XTVFS_Format(s_drive_letter); /* clean all bad sectors */
	CU_ASSERT(status == XTVFS_SUCCEED);
}


/********************** private functions **************************/

static void DatTestDataFile(char* sub_dir_path){

	/* check size */	
	sprintf(full_path, "%s%s", sub_dir_path, data_file[0]);
	DatsTest_checkAreaSize(full_path, DATA_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_checkAreaSize on data file\n", full_path);
	/* mkbadsector and scan */	
	DatsTest_mkbadsctByPercentageAndFix(full_path, DATA_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_mkbadsctByPercentageAndFix on data file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, data_file[1]);
	DatsTest_mkbadsctByInetrvalAndFix(data_file[1], DATA_FILE_SIZE_IN_SC , 10);
	printf("end : %s DatsTest_mkbadsctByInetrvalAndFix on data file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, data_file[2]);
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_PATH, full_path ,200 , 7);
	printf("end : %s DatsTest_mkbadsctInAreaAndMap on data file\n", full_path);
	/* wipe */	
	DatsTest_wipeInArea(XTVFS_DISK_REGION_PATH, full_path ,200, 7);
	printf("end : %s DatsTest_wipeInArea on data file\n", full_path);
	/* map */	
	sprintf(full_path, "%s%s", sub_dir_path, data_file[3]);
	DatsTest_map(XTVFS_DISK_REGION_PATH, full_path, 500, 12);
	printf("end : %s DatsTest_map on data file\n", full_path);

}

static void DatTestSmallStreamFile(char* sub_dir_path){
	
	/* check size */	
	sprintf(full_path, "%s%s", sub_dir_path, small_file[0]);
	DatsTest_checkAreaSize(full_path, SMALL_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_checkAreaSize on small stream file\n", full_path);
	/* mkbadsector and scan */	
	DatsTest_mkbadsctByPercentageAndFix(full_path, SMALL_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_mkbadsctByPercentageAndFix on small stream file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, small_file[1]);
	DatsTest_mkbadsctByInetrvalAndFix(full_path, SMALL_FILE_SIZE_IN_SC , 100);
	printf("end : %s DatsTest_mkbadsctByInetrvalAndFix on small stream file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, small_file[2]);
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_PATH, full_path ,SMALL_FILE_SIZE_IN_SC - 5 , 5);
	printf("end : %s DatsTest_mkbadsctInAreaAndMap on small stream file\n", full_path);
	/* wipe */	
	DatsTest_wipeInArea(XTVFS_DISK_REGION_PATH, full_path ,SMALL_FILE_SIZE_IN_SC - 5, 5);
	printf("end : %s DatsTest_wipeInArea on small stream file\n", full_path);
	/* map */	
	sprintf(full_path, "%s%s", sub_dir_path, small_file[3]);
	DatsTest_map(XTVFS_DISK_REGION_PATH, full_path, 555, 210);
	printf("end : %s DatsTest_map on small stream file\n", full_path);

}

static void DatTestFragStreamFile(char* sub_dir_path){

	/* check size */	
	sprintf(full_path, "%s%s", sub_dir_path, large_file[0]);
	DatsTest_checkAreaSize(full_path, LARGE_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_checkAreaSize on fragmented stream file\n", full_path);
	/* mkbadsector and scan */	
	DatsTest_mkbadsctByPercentageAndFix(full_path, LARGE_FILE_SIZE_IN_SC);
	printf("end : %s DatsTest_mkbadsectorByPercentageAndFix on fragmented stream file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, large_file[1]);
	DatsTest_mkbadsctByInetrvalAndFix(full_path, LARGE_FILE_SIZE_IN_SC, 1000);
	printf("end : %s DatsTest_mkbadsctByInetrvalAndFix on fragmented stream file\n", full_path);
	sprintf(full_path, "%s%s", sub_dir_path, large_file[2]);
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_PATH, full_path, 2*STREM_ALLOC_UNIT - 5, 10);
	printf("end : %s DatsTest_mkbadsctInAreaAndMap on fragmented stream file\n", full_path);
	/* wipe */	
	DatsTest_wipeInArea(XTVFS_DISK_REGION_PATH, full_path ,2*STREM_ALLOC_UNIT - 5, 10);
	printf("end : %s DatsTest_wipeInArea on fragmented stream file\n", full_path);
	/* map */	
	sprintf(full_path, "%s%s", sub_dir_path, large_file[3]);
	DatsTest_map(XTVFS_DISK_REGION_PATH, full_path, 2*STREM_ALLOC_UNIT - 40, 100);
	printf("end : %s DatsTest_map on fragmented stream file\n", full_path);

}

static void DatTestDir(char* dir_path){

	/* check size */	
	DatsTest_checkAreaSize(dir_path, 2);
	printf("end : %s DatsTest_checkAreaSize on directory\n", dir_path);

	DatsTest_map(XTVFS_DISK_REGION_PATH, dir_path, 0, 2); 
	printf("end : %s DatsTest_map on directory\n", dir_path);

	DatsTest_wipeInArea(XTVFS_DISK_REGION_PATH, dir_path ,1, 1);
	printf("end : %s DatsTest_wipeInArea on directory\n", dir_path);

	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_PATH, dir_path ,0, 1);
	printf("end : %s DatsTest_mkbadsctInAreaAndMap on directory\n", dir_path);

}

static void DatTestAreas(void)
{
	int 			i;
	DATS_AREA 		area;
	unsigned long 	size_in_sec;

	/* map ptable sector  - its not in xtvfs partition --> unknown */
	DatsTest_maplba(0, XTVFS_DISK_REGION_UNDEF, NULL, 0); /* to check */
	printf("end : DatsTest_wipeInArea on unknown\n");

	/* go over all area beside path and do map*/
	for (i=XTVFS_DISK_REGION_DEVICE; i<XTVFS_DISK_REGION_PATH;i++){

		area.area_type = i;
		size_in_sec = 0;
		DatsTest_getAreaSize(&area, &size_in_sec);
		DatsTest_map(i, NULL, 0, size_in_sec); 
		printf("end : DatsTest_map on area type = %d , size_in_sec = %lu\n",i, size_in_sec);		
	}
	/* check mkbadsector/scan and wipe on some of the areas */
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_DFAT_ONE, NULL, 2, 3);
	printf("end : DatsTest_mkbadsctInAreaAndMap on area type XTVFS_DISK_REGION_DFAT_ONE\n");
	DatsTest_wipeInArea(XTVFS_DISK_REGION_ROOTDIR_CPY, NULL ,10, 5);
	printf("end : DatsTest_wipeInArea on area type XTVFS_DISK_REGION_ROOTDIR_CPY\n");
	DatsTest_wipeInArea(XTVFS_DISK_REGION_VFAT_TWO, NULL ,7, 2);
	printf("end : DatsTest_wipeInArea on area type XTVFS_DISK_REGION_VFAT_TWO\n");
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_ADDITIONAL_BACKUP, NULL, 0, 1);
	printf("end : DatsTest_mkbadsctInAreaAndMap on area type XTVFS_DISK_REGION_ADDITIONAL_BACKUP\n");
	DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_BOOT_SECTOR, NULL, 0, 1);
	printf("end : DatsTest_mkbadsctInAreaAndMap on area type XTVFS_DISK_REGION_BOOT_SECTOR\n");
}


/*
	1. format the disk with one partition (is_many_partitions = 0) or three (is_many_partitions = 1).
	2. mount xtvfs partition.
*/
static void formatAndMountPart(int is_many_partitions)
{
	XTVFSSTATUS 	xtvfs_status;
	XSTATUS 		xstatus = XSTATUS_ERROR;
	MSD_DEVICE_ID 	device_id = -1; 
	int 			ppartInfoBagHandle;
	unsigned char * aligned_buff;
	unsigned char  	buff[1024];

	MSD_HIGH_GetInternalDeviceName(s_part_name, DEVICE_NAME_BUFFER_SIZE); 
	
	if (is_many_partitions)
	{
		/* write the MBR sector of UPC disk (3 partitions) and update s_partition_start */
		aligned_buff = (unsigned char*)(((((int)buff) + 511)/512)*512);
		getPtable(aligned_buff); /* get MBR sector from s_upc_boot_sec buffer (hard coded) */
		MSD_HIGH_GetIdFromString(s_part_name, &device_id);
		xstatus = MSD_HIGH_Write(device_id , 0, aligned_buff, 1); /* write to sector 0 */
		CU_ASSERT(XSTATUS_OK == xstatus);
		s_partition_start = 5028345;	/* update xtvfs partition start  */
		/* update linux with the changes by re-read partition table */
		ReReadPtable();

		UnMountBind();

		/* convert device name to partition /dev/sda3 */
		s_part_name[strlen(s_part_name) + 1] = '\0';
		s_part_name[strlen(s_part_name)] = '3';
		
		/* bind as partition */
		xtvfs_status = XTVFS_CreatePpartInfoBag(s_drive_letter, &ppartInfoBagHandle);
		CU_ASSERT(!xtvfs_status);
	
		xtvfs_status = XTVFS_BindInfoSetManageVolumeAsPartition(ppartInfoBagHandle);
		CU_ASSERT(!xtvfs_status);
		
		xtvfs_status = XTVFS_Bind(s_part_name, s_part_name, 
								  s_drive_letter, ppartInfoBagHandle);
		CU_ASSERT(!xtvfs_status);
	
		/* format the partition */
		xtvfs_status = XTVFS_FormatEx(s_drive_letter, ppartInfoBagHandle);
		CU_ASSERT(!xtvfs_status);
	
		xtvfs_status = XTVFS_DestroyPpartInfoBag(ppartInfoBagHandle);
		CU_ASSERT(!xtvfs_status);	

	}else{

		/* format the disk - one partition */
		UnMountBind();
		xtvfs_status = XTVFS_Format(s_drive_letter);
		CU_ASSERT(!xtvfs_status);

		/* convert device name to partition - /dev/sda1  */
		s_part_name[strlen(s_part_name) + 1] = '\0';
		s_part_name[strlen(s_part_name)] = '1';
		UnMountBind();
		MountBindAsPart();
	}

}


static void getPtable(unsigned char* aligned_buff)
{
	int 	i;
	char	*pos = s_upc_boot_sec;

	for(i = 0; i < 512 ; i++) 
	{         
		 sscanf(pos, "%2hhx", &aligned_buff[i]);         
		 pos += 2 * sizeof(char);   
	} 
}

/* update linux with the changes by re-read partition table */
static void ReReadPtable(void){
	int 			res;

	if (strstr(s_part_name,"/dev/sda") != NULL)
	{
		system("hdparm -z /dev/sda");
	}else{
		system("hdparm -z /dev/hda");
	}
	if (res == -1) {
		printf("errno=%d, %s \n", errno, strerror(errno));
	}
}

static void UnMountBind(void)
{
	XTVFSSTATUS xtvfs_status;

	xtvfs_status = XTVFS_UnMount(s_drive_letter,0);
	CU_ASSERT(!xtvfs_status);
	xtvfs_status = XTVFS_UnBind(s_drive_letter);
	CU_ASSERT(!xtvfs_status);
}

static void MountBindAsPart(void)
{
	XTVFSSTATUS xtvfs_status;
	int ppartInfoBagHandle, res;

	res = system("echo 3 > /proc/sys/vm/drop_caches");
	if (res == -1) {
		printf("errno=%d, %s \n", errno, strerror(errno));
	}
	printf("/proc/sys/vm/drop_caches\n");

	/* mount as partition */
	xtvfs_status = XTVFS_CreatePpartInfoBag(s_drive_letter, &ppartInfoBagHandle);
	CU_ASSERT(!xtvfs_status);

	xtvfs_status = XTVFS_BindInfoSetManageVolumeAsPartition(ppartInfoBagHandle);
	CU_ASSERT(!xtvfs_status);
	
	xtvfs_status = XTVFS_Bind(s_device_name, s_part_name, s_drive_letter, ppartInfoBagHandle);
	CU_ASSERT(!xtvfs_status);

	xtvfs_status = XTVFS_DestroyPpartInfoBag(ppartInfoBagHandle);
	CU_ASSERT(!xtvfs_status);

	xtvfs_status = XTVFS_Mount(s_drive_letter);
	CU_ASSERT(!xtvfs_status);

	res = system("echo 3 > /proc/sys/vm/drop_caches");
	if (res == -1) {
		printf("errno=%d, %s \n", errno, strerror(errno));
	}
	printf("/proc/sys/vm/drop_caches\n");
}


/* 
	create data/stream files (according to FILE_TYPE) with size of num_sc 
	if num_sc is bigger then STREM_ALLOC_UNIT , the created files are fragmented !!!

	if dir_in is NULL - create files under root
*/
	static void CreateFiles(const char* dir_in, FILE_TYPE fileType, 
				int numFiles, unsigned long numSc)
{

	XTVFSSTATUS 	stat;
	char 			file_path[FILE_PATH];
	long			tmp;
	xtvfsFile		handle[MAX_FILE_HANDLES];
	int 			numbytes, flags, i;
	unsigned long 	sec_left_to_writ, sec_to_writ;

	CU_ASSERT(numFiles <= MAX_FILE_HANDLES);

	// init buffer - of 2 cluster size	
	tmp = (long)s_buff;	
	s_aligned_buffer = s_buff + (512-(tmp%512));
	memset(s_aligned_buffer, '1', STREM_ALLOC_UNIT*512);
	
	/* open all files */
	for (i = 0; i < numFiles ; i++)
	{

		/* build  file full path */
		if (dir_in){
			sprintf(file_path,"%s\\", dir_in); 
		}else{
			file_path[0] = 0;
		}
		switch (fileType) {
			case DATA_FILE:
				strcat(file_path, data_file[i]); 
				break;
			case SMALL_STR_FILE:
				strcat(file_path, small_file[i]); 
				break;
			default: /* LARGE_STR_FILE */
				strcat(file_path, large_file[i]); 
				break;
		}
		
		flags = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;	
		if (strstr(file_path,".STR"))
		{
			flags |= XFS_MODE_VFS;
		}
		stat = XTVFS_Open(file_path, flags ,0,&handle[i]);
		CU_ASSERT(!stat);
	}

	/* write to all files in loop -this way the files are fragmented
	    in each iteration write up to STREM_ALLOC_UNIT
	 */
	sec_left_to_writ = numSc;
	while (sec_left_to_writ > 0)
	{
		sec_to_writ = (sec_left_to_writ <= STREM_ALLOC_UNIT )? 
				   	   sec_left_to_writ: STREM_ALLOC_UNIT;
		for (i = 0; i < numFiles ; i++)
		{
			stat = XTVFS_WriteEx(handle[i], s_aligned_buffer, sec_to_writ*512 , 
								 &numbytes); 
			CU_ASSERT(numbytes == sec_to_writ*512);
		}
		sec_left_to_writ -= sec_to_writ;
	}
	/* close all files */
	for (i = 0; i < numFiles ; i++)
	{
		stat = XTVFS_Close(handle[i]);
		CU_ASSERT(!stat);
	}
}

/*
	set to array info the expected offsets of bad sector in area. 
	it will be checked in the callback of bad sector create.
*/
static void SetExpectedBadSecInArrayInfo(int startArrayIndex, unsigned long startOffset, 
												 unsigned long intervalOfBadSec, unsigned long BadSecCount)
{
	int i;
	unsigned long offset;
	int max_index;

	max_index = startArrayIndex + BadSecCount;
	CU_ASSERT(max_index <= ARRAY_SIZE);
	offset = startOffset;
	
	for (i = startArrayIndex; i < max_index ; i++)
	{
		s_cb_info_array[i].expected_area_offset = offset;
		offset += intervalOfBadSec + 1;
	}
}

static void ReadZeros(char* file_path, unsigned long sec_offset, int num_sec)
{
	XTVFSSTATUS 	status;
	int 			numbytes, flags;
	int 			handle, i;
	unsigned long 	sec_left_to_read, sec_to_read;
	XI64 			xoffset;

	flags = XFS_MODE_RD_ONLY ;	
	if (strstr(file_path,".STR"))
	{
		flags |= XFS_MODE_VFS;
	}
	status = XTVFS_Open(file_path, flags ,0,&handle);
	CU_ASSERT(!status);

	sec_left_to_read = num_sec;
	while (sec_left_to_read > 0)
	{
		sec_to_read = (sec_left_to_read <= STREM_ALLOC_UNIT )? 
				   	   sec_left_to_read: STREM_ALLOC_UNIT;
		
		XI64SetLong(&xoffset, 0, sec_offset*512);
		status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, 0);
		CU_ASSERT(status == XTVFS_SUCCEED);

		status = XTVFS_ReadEx(handle, s_aligned_buffer, sec_to_read*512 , 
							 &numbytes); 
		CU_ASSERT(numbytes == sec_to_read*512);		
		for(i = 0; i < numbytes ; i+=512)
		{
			if (s_aligned_buffer[i] != 0){
				printf("s_aligned_buffer[%d] =%d \n",i, s_aligned_buffer[i]);
			} 
			CU_ASSERT(s_aligned_buffer[i] == 0);
		}

		sec_left_to_read -= sec_to_read;
	}
	status = XTVFS_Close(handle);
	CU_ASSERT(!status);
}

/* create stream file of 2GB+ */
static void CreateHugeFile(char* fileName){

	XTVFSSTATUS     xtvfs_status;
	XI64			fsize;
	int 			fhandle, num_written;

	MountBindAsPart();

	/* open file and write one sector */
	xtvfs_status = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | 
										XFS_MODE_TRUNCATE | XFS_MODE_VFS,0,&fhandle);
	CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
	
	xtvfs_status = XTVFS_WriteEx(fhandle, s_aligned_buffer, 512 ,&num_written);
	CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);	
	CU_ASSERT(num_written == 512);

	XI64SetLong(&fsize, 0, 2);
	XI64ShiftL(&fsize, &fsize, 30); /* 2*1024*1024*1024 */

	/* seek 2GB from file end */
	xtvfs_status = XTVFS_Seek(fhandle, &fsize, XFS_SEEK_MODE_END, 0);
	CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);

	/* write another sector */
	xtvfs_status = XTVFS_WriteEx(fhandle, s_aligned_buffer, 512 ,&num_written);
	CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
	CU_ASSERT(num_written == 512);
	
	xtvfs_status = XTVFS_Close(fhandle);
	CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);

	UnMountBind();

}

/* check files size is equal and then delete them */
static void ComperAndDelete(char* fileName1, char* fileName2){

	XTVFSSTATUS     xtvfs_status;
	XI64			fsize[2];
	int 			fhandle[2];
	int				i;
	char			*fname;

	MountBindAsPart();

	fname = fileName1;
	for (i = 0; i < 2; i++){
		xtvfs_status = XTVFS_Open(fname, XFS_MODE_RD_ONLY | XFS_MODE_VFS,0,&fhandle[i]);
		CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
		xtvfs_status = XTVFS_GetSize(fhandle[i], &fsize[i]);
		CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
		fname = fileName2;
	}
	CU_ASSERT(XI64Equal(&fsize[0], &fsize[1]));
	/* TO DO: should also compare  content (read) */
	
	fname = fileName1;
	for (i = 0; i < 2; i++){
		xtvfs_status = XTVFS_Close(fhandle[i]);
		CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
		xtvfs_status = XTVFS_Delete(fname); 
		CU_ASSERT(xtvfs_status == XTVFS_SUCCEED);
		fname = fileName2;
	}
	
	UnMountBind();
}



/*
    DATS_DevicePrepare :
    
     1. check failure of:
       a. bad device name
       b. mount needed or no
       c. bad combination of area type and device type
     2. check success of:
       a. prepare with DATS_MOUNT_NONE
       b. prepare with DATS_MOUNT_LITE
       c. prepare with DATS_MOUNT_NORMAL
       
    DATS_DeviceRelease :
    
     1. check success of operation
     2. check handle was release
     
*/
static void DatsTest_prepareRelease(void)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;

	/*check failure - bad device name */
	dats_status = DATS_DevicePrepare("/devsda",XTVFS_DISK_REGION_DEVICE, 
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT(dats_status == DATS_STATUS_BAD_DEVICE_NAME);
	/*check failure - mount is needed or not */
	dats_status = DATS_DevicePrepare(s_part_name ,XTVFS_DISK_REGION_PARTITION, 
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT(dats_status == DATS_STATUS_MOUNT_IS_REQUIRED);
	dats_status = DATS_DevicePrepare(s_device_name ,XTVFS_DISK_REGION_DEVICE, 
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT(dats_status == DATS_STATUS_CANT_MOUNT_DEVICE);
	/*check failure - bad combination */
	dats_status = DATS_DevicePrepare(s_part_name ,XTVFS_DISK_REGION_DEVICE, 
									 E_DATS_MOUNT_TYPE_NORMAL, &handle);
	CU_ASSERT(dats_status == DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA);
	dats_status = DATS_DevicePrepare(s_device_name ,XTVFS_DISK_REGION_PATH, 
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT(dats_status == DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA);
	
	/*check successes:  */

	/*prepare with DATS_MOUNT_NONE - only for disk device */
	
	dats_status = DATS_DevicePrepare(s_device_name, XTVFS_DISK_REGION_DEVICE, 
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* if DATS_DeviceRelease didnt really release the handle - 
	    the next Prepare will fail , cause only one handle can be allocated at a time*/
	
	/*prepare with DATS_MOUNT_LITE - only for partition*/
	dats_status = DATS_DevicePrepare(s_part_name, XTVFS_DISK_REGION_ROOTDIR, 
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/*prepare with DATS_MOUNT_NORMAL -only for partition*/
	dats_status = DATS_DevicePrepare(s_part_name, XTVFS_DISK_REGION_PATH, 
									 E_DATS_MOUNT_TYPE_NORMAL, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
}


/*
	check ident operation succeeds 
*/
static void DatsTest_ident(void)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;


	/*prepare with DATS_MOUNT_NONE */
	dats_status = DATS_DevicePrepare(s_device_name ,XTVFS_DISK_REGION_DEVICE,
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);

	dats_status = DATS_PrintIdentInfo(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}

/*
	check spindown operation succeeds 
*/
static void DatsTest_spindown(void)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;


	/*prepare with DATS_MOUNT_NONE */
	dats_status = DATS_DevicePrepare(s_device_name ,XTVFS_DISK_REGION_DEVICE,
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);

	DatsTest_setPowerState(handle, E_XTV_POWER_STATE_OFF);
	DatsTest_setPowerState(handle, E_XTV_POWER_STATE_IDLE);
	DatsTest_setPowerState(handle, E_XTV_POWER_STATE_STAND_BY);
	DatsTest_setPowerState(handle, E_XTV_POWER_STATE_SLEEP);
	
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}

static void DatsTest_setPowerState(DEVICE_HANDLE handle, XTV_POWER_STATE power_state){
	DATS_STATUS dats_status;

	dats_status = DATS_SpinDown(handle, E_XTV_POWER_STATE_ON); 
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	dats_status = DATS_SpinDown(handle, power_state); 
	CU_ASSERT(dats_status == DATS_STATUS_OK);
}


/*
	check freespace operation succeeds 
*/
static void DatsTest_freespace(void)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;


	/*prepare with DATS_MOUNT_NONE */
	dats_status = DATS_DevicePrepare(s_part_name ,XTVFS_DISK_REGION_PARTITION,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);

	dats_status = DATS_PrintFreeSpace(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

}

/*
	check copy of 2GB+ from XTVFS partition to /mnt/nfs and vice versa. 
*/
static void DatsTest_copy(void)
{
	DATS_STATUS 	dats_status;
	int 			ret;
	DEVICE_HANDLE 	handle;
	DATS_REGION 	xtvfs_file, other_file;

	/* 1. create file of 2GB+  */
	CreateHugeFile("2GB.STR");

	dats_status = DATS_DevicePrepare(s_part_name ,XTVFS_DISK_REGION_PATH,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);

	xtvfs_file.area.area_type = XTVFS_DISK_REGION_PATH;
	other_file.area.area_type = XTVFS_DISK_REGION_UNDEF;
	
	/* 2. copy xtvfs file to mnt/nfs/ */
	strcpy(xtvfs_file.area.path_name,"2GB.STR");
	strcpy(other_file.area.path_name,"/mnt/nfs/2GB.STR");
	dats_status = DATS_Copy(handle, 0, &xtvfs_file, &other_file);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	/* 3. copy mnt/nfs file to xtvfs partition  */
	ret = system("chmod 777 /mnt/nfs/2GB.STR");
	CU_ASSERT(ret == 0);
	strcpy(xtvfs_file.area.path_name,"2GB2X.STR");
	dats_status = DATS_Copy(handle, 0, &other_file, &xtvfs_file);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* 4. check size equal and delete files */
	ComperAndDelete("2GB.STR", "2GB2X.STR");
	
	ret = system("rm /mnt/nfs/2GB.STR");
	CU_ASSERT(ret == 0);
	
}


/*
	check xtvfsls operation.
*/
static void DatsTest_xtvfsls(char* dir_path, int num_file_expected)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;

	dats_status = DATS_DevicePrepare(s_part_name ,XTVFS_DISK_REGION_PATH, 
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);
	
	/* set params for the callback */
	s_num_files_found = 0;
	
	dats_status = DATS_GetFilesIndir(handle, dir_path, 0, DatsTest_file_cb,NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	CU_ASSERT(s_num_files_found == num_file_expected);
	
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}


static void DatsTest_getAreaSize(DATS_AREA *p_area, unsigned long *p_size_in_sec)
{
	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;

	/* Prepare device*/
	if (XTVFS_DISK_REGION_DEVICE == p_area->area_type){
		dats_status = DATS_DevicePrepare(s_device_name, p_area->area_type,
										 E_DATS_MOUNT_TYPE_NONE, &handle);
	}else{
		dats_status = DATS_DevicePrepare(s_part_name, p_area->area_type,
										 E_DATS_MOUNT_TYPE_LITE, &handle);
	}
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	CU_ASSERT(handle != INVALID_DEVICE_HANDLE);

	dats_status = DATS_GetAreaSizeInSec(handle, p_area, p_size_in_sec);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}


static void DatsTest_checkAreaSize(char* file_path, unsigned long expected_size_in_sc){
	DATS_AREA 		area;
	unsigned long 	size_in_sec = 0;

	area.area_type = XTVFS_DISK_REGION_PATH;
	strcpy(area.path_name, file_path);
	DatsTest_getAreaSize(&area, &size_in_sec);
	printf("file_path = %s size_in_sec = %lu \n", file_path, size_in_sec);
	CU_ASSERT(size_in_sec == expected_size_in_sc);

	/* if its stream file - check the extent */
	if (strstr(area.path_name, ".STR")!= NULL){

		area.path_name[strlen(area.path_name)- 3] = '\0';
		strcat(area.path_name, "EXN");
		DatsTest_getAreaSize(&area, &size_in_sec);
		CU_ASSERT(size_in_sec == 1);
	}
}


/* 
	mkbadsector:
	
	phase 1 : make bad secotr by percentage - 
			 create 5 bad sectors starting from the 60th percentage of the file 
	phase 2 : make bad secotr by percentage - 
  		       create 2 bad sectors at the end of the file:
  		       the region is the last 2 secotrs of the files.
  		       percentage is 0 - stat from the region start
  		       how_many - 10 (that leads to location bigger than file size)
	scan:
	
	phase 3 : scan the whole file and find the bad secotrs 
	
 	phase 4 : scan again and expect not to find any bad sector 
 */
static void DatsTest_mkbadsctByPercentageAndFix(char* file_path, 
															unsigned long size_in_sc){

	DATS_STATUS dats_status;
	DEVICE_HANDLE handle;
	DATS_REGION region;
	unsigned long percentage, interval, how_many, report_only ;
	unsigned long 	how_many_created ,how_many_limit;
	int should_fix, should_map_part;

	/* Prepare device*/

	dats_status = DATS_DevicePrepare(s_part_name, XTVFS_DISK_REGION_PATH,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* phase 1 : make bad secotr by percentage - 
			     create 5 bad sectors starting from the 60th percentage of the file */

	/* set params for dats */
	region.area.area_type = XTVFS_DISK_REGION_PATH;
	strcpy(region.area.path_name, file_path);
	region.num_sectors = DATS_MAX_SECTORS; /* all path area */
	region.offset = 0;
	percentage = 60;
	how_many = 5;
	report_only = 0;
	interval = 0;
	
	/* set params for the callback */
	s_num_bad_sector_create = 0;
	SetExpectedBadSecInArrayInfo(0, size_in_sc*6/10, interval, how_many);		
		
	dats_status = DATS_BadSectorCreate(handle, &region, percentage,interval, 
											how_many,report_only,
											DatsTest_bad_sector_create_cb, 
											NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_create == how_many);
	how_many_created = how_many; /* save num bad sector from the present dats call */

	/* phase 2 : make bad secotr by percentage - 
			     create 2 bad sectors at the end of the file:
			     the region is the last 2 secotrs of the files.
			     percentage is 0 - stat from the region start
			     how_many - 10 (that leads to location bigger than file size)
	*/
	
	/* set params for dats */
	region.offset = (size_in_sc - 2); /*very close to EOF */
	region.num_sectors = DATS_MAX_SECTORS; /* till EOF */
	how_many = 10;
	percentage = 0;
	how_many_limit = 2; /* the expected */

	/* set params for the callback */
	s_num_bad_sector_create = how_many_created;
	SetExpectedBadSecInArrayInfo(s_num_bad_sector_create, region.offset, interval,
								 how_many_limit);	

	dats_status = DATS_BadSectorCreate(handle, &region, percentage, interval, 
											how_many,report_only,
											DatsTest_bad_sector_create_cb, 
											NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_create == how_many_created + how_many_limit);

	/* phase 3 : scan the whole file and find the bad secotrs */

	/* set params for dats */
	region.offset = 0;
	region.num_sectors = DATS_MAX_SECTORS; /* till end of file */
	should_fix = 1;
	should_map_part = 0;
	/* set params for the callback */
	s_num_bad_sector_found = 0;
	s_area_of_bad_sector_create = &(region.area);	
	dats_status = DATS_ScanRegionForBadSectors(handle, &region, 
											   DatsTest_bad_sector_found_cb, 
											   DatsTest_slow_chunk_empty_cb, 
											   DatsTest_progress_empty_cb, should_fix,
											   should_map_part, NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_found == s_num_bad_sector_create);

	/* phase 4 : scan again and expect not to find any bad sector */

	/* set params for the callback */
	s_num_bad_sector_found = 0;
	dats_status = DATS_ScanRegionForBadSectors(handle, &region, 
											   DatsTest_no_bad_sector_found_cb, 
            								   DatsTest_slow_chunk_empty_cb, 
            								   DatsTest_progress_empty_cb, should_fix,
            								   should_map_part, NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);	

}


/* 
	mkbadsector:
	
	phase 1 : make bad secotr by interval - 
			 create 3 bad sectors from file start with space of interval1 +1

	phase 2 : make bad secotr by interval - 
			 create up to 5 bad sectors with big interval (gets to the file end).
			 the region start after the bad sector that were created in the phase 1.
			 interval is calculated this way that it limits the how_many to 5 
			 how_many - 10 (that leads to location bigger than file size)
	scan:
	
	phase 3 : scan the DEVICE and find the bad secotrs with fix option.
			the start offset is the lba of the first bad sector (in disk base)
			the num_sectors need to be big enough to include all file clusters
			chunks in the file (the file is fragmented) 
			note: in order to scan the DEV we beed to reprepare the device

 	phase 4 : scan again and expect not to find any bad sector  
 */

static void DatsTest_mkbadsctByInetrvalAndFix(char* file_path, 
														  unsigned long size_in_sc,
														  int interval1){

	DATS_STATUS 	dats_status;
	DEVICE_HANDLE 	handle;
	DATS_REGION 	region;
	DATS_REGION 	dev_region;
	unsigned long 	percentage, interval, how_many, report_only;
	unsigned long 	how_many_created ,how_many_limit;
	int 			should_fix, should_map_part;

	/* Prepare device*/
	dats_status = DATS_DevicePrepare(s_part_name, XTVFS_DISK_REGION_PATH,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* 	phase 1 : make bad secotr by interval - 
			 	create 3 bad sectors from file start with space of interval1 +1
	*/

	/* set params for dats */
	region.area.area_type = XTVFS_DISK_REGION_PATH;
	strcpy(region.area.path_name, file_path);
	region.offset = 0;
	region.num_sectors = DATS_MAX_SECTORS; /* all path area */
	percentage = 0;
	how_many = 3;
	report_only = 0;
	interval = interval1;
	/* set params for the callback */
	s_num_bad_sector_create = 0;
	/* set the expected offsets */ 
	SetExpectedBadSecInArrayInfo(0, region.offset, interval, how_many);	
	
	dats_status = DATS_BadSectorCreate(handle, &region, percentage,interval, 
											how_many,report_only,
											DatsTest_bad_sector_create_cb, 
											NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_create == how_many);
	how_many_created = how_many;

	/* 	phase 2 : make bad secotr by interval - 
			 	create up to 5 bad sectors with big interval (gets to the file end).
			 	the region start after the bad sector that were created in the phase 1.
			      interval is calculated this way that it limits the how_many to 5 
			      how_many - 10 (that leads to location bigger than file size)
	*/
	
	/* set params for dats */
	region.offset = (interval1+1)*how_many ; /* offset after the bad sectors */
	CU_ASSERT(region.offset < size_in_sc);
	region.num_sectors = DATS_MAX_SECTORS; /* till end of file */
	how_many = 10;
	interval = (size_in_sc - region.offset)/5; 
	how_many_limit = (size_in_sc - region.offset)/(interval+1)+ 1; /* will be up to 5 */
	
	/* set params for the callback */
	s_num_bad_sector_create = how_many_created;
	SetExpectedBadSecInArrayInfo(s_num_bad_sector_create, region.offset, interval, 
								 how_many_limit);	
	
	dats_status = DATS_BadSectorCreate(handle, &region, percentage,interval, 
											how_many,report_only,
											DatsTest_bad_sector_create_cb, 
											NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_create == how_many_created + how_many_limit);

	/* phase 3 : scan the DEVICE and find the bad secotrs with fix option.
			     the start offset is the lba of the first bad sector (in disk base)
			     the num_sectors need to be big enough to include all file clusters
			     chunks in the file (the file is fragmented) 
			     note: in order to scan the DEV we beed to reprepare the device
	*/

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
	/* Prepare device*/
	dats_status = DATS_DevicePrepare(s_device_name, XTVFS_DISK_REGION_DEVICE,
									 E_DATS_MOUNT_TYPE_NONE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);
	
	/* set params for dats */
	dev_region.area.area_type = XTVFS_DISK_REGION_DEVICE;
	dev_region.offset = s_cb_info_array[0].lba ;
	dev_region.num_sectors = size_in_sc; 
	/* the file is fragmented we scan bigger size */
	if (size_in_sc > STREM_ALLOC_UNIT){
		dev_region.num_sectors *= NUM_LARGE_FILES;
	}
	should_fix = 1;
	should_map_part = 0;
	/* set params for the callback */
	s_num_bad_sector_found = 0;
	s_area_of_bad_sector_create = &(dev_region.area);	
	dats_status = DATS_ScanRegionForBadSectors(handle, &dev_region, 
											   (bad_sector_found_cb)DatsTest_bad_sector_found_cb, 
											   DatsTest_slow_chunk_empty_cb, 
											   DatsTest_progress_empty_cb, should_fix,
											   should_map_part, NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	printf("s_num_bad_sector_found = %d  ,s_num_bad_sector_create = %d",s_num_bad_sector_found, s_num_bad_sector_create);
	CU_ASSERT(s_num_bad_sector_found == s_num_bad_sector_create);

 	/* phase 4 : scan again and expect not to find any bad sector */

	/* set params for the callback */
	s_num_bad_sector_found = 0;
	dats_status = DATS_ScanRegionForBadSectors(handle, &dev_region, 
											   (bad_sector_found_cb)DatsTest_no_bad_sector_found_cb, 
											   DatsTest_slow_chunk_empty_cb, 
											   DatsTest_progress_empty_cb, should_fix,
											   should_map_part, NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	printf("Release device: dats_status = %d\n ", dats_status);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}


/* 
	mkbadsector:
	
	phase 1 : make num_sec bad in the requested area_type (contiguous)

	phase 2 : re-prepare device. check that lite mount succeeds.
	
	scan:
	
	phase 3 : scan the PARTITION and find the bad secotrs with map options.
			 the start offset is the lba of the first bad sector (in partititon base)

	################## note: the bad sector are not fixed ################
 */
static void DatsTest_mkbadsctInAreaAndMap(XTVFS_DISK_REGION_TYPE area_type, 
 													 char* file_path, int offset, 
									  				 int num_sec){

	DATS_STATUS 	dats_status;
	DEVICE_HANDLE 	handle;
	DATS_REGION 	region;
	DATS_REGION 	partition_region;
	unsigned long 	percentage, interval, how_many, report_only;
	int 			should_fix, should_map_part;

	/* Prepare device*/
	dats_status = DATS_DevicePrepare(s_part_name, area_type,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* phase 1 : make num_sec bad in the requested area_type  */

	/* set params for dats */
	region.area.area_type = area_type;
	if (area_type == XTVFS_DISK_REGION_PATH)
	{
		strcpy(region.area.path_name, file_path);
	}
	region.offset = offset;
	region.num_sectors = num_sec;
	percentage = 0;
	how_many = num_sec;
	report_only = 0;
	interval = 0;
	/* set params for the callback */
	s_num_bad_sector_create = 0;
	/* set the expected offsets */ 
	SetExpectedBadSecInArrayInfo(0, region.offset, interval, how_many);	
	
	dats_status = DATS_BadSectorCreate(handle, &region, percentage, interval, 
										how_many,report_only,
										DatsTest_bad_sector_create_cb, 
										NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_create == how_many);

 	/* phase 2 : re-prepare device. check that lite mount succeeds.  */

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* Prepare device*/
	dats_status = DATS_DevicePrepare(s_part_name, area_type,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* phase 3 : scan the PARTITION and find the bad secotrs with map options.
			     the start offset is the lba of the first bad sector (in partititon base)
	*/
	
	/* set params for dats */
	partition_region.area.area_type = XTVFS_DISK_REGION_PARTITION;
	partition_region.offset = s_cb_info_array[0].lba - s_partition_start; /* file start in the partition */
	partition_region.num_sectors = num_sec; 
	/* the region might be fragmented so we scan bigger size */
	if (area_type == XTVFS_DISK_REGION_PATH)
	{
		partition_region.num_sectors += NUM_LARGE_FILES*STREM_ALLOC_UNIT;
	}
	should_fix = 0;
	should_map_part = 1;
	/* set params for the callback */
	s_num_bad_sector_found = 0;
	s_area_of_bad_sector_create = &(region.area);	
	dats_status = DATS_ScanRegionForBadSectors(handle, &partition_region, 
											   (bad_sector_found_cb)DatsTest_bad_sector_found_cb, 
											   DatsTest_slow_chunk_empty_cb, 
											   DatsTest_progress_empty_cb, should_fix,
											   should_map_part, NULL);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_num_bad_sector_found == s_num_bad_sector_create);

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

}
/*
	check wipe operation.
	perform wipe at the requested region.
	if the area is file - read and check the region was zeroed
*/
static void DatsTest_wipeInArea(XTVFS_DISK_REGION_TYPE area_type, char* file_path, int offset, 
									 int num_sec){
	DATS_STATUS 	dats_status;
	XTVFSSTATUS     xtvfs_status;
	DEVICE_HANDLE	handle;
	DATS_REGION 	region;
	int 			b_dir;

	/* Prepare device*/
	if (XTVFS_DISK_REGION_DEVICE == area_type){
		dats_status = DATS_DevicePrepare(s_device_name, area_type,
										 E_DATS_MOUNT_TYPE_NONE, &handle);
	}else{
		dats_status = DATS_DevicePrepare(s_part_name, area_type,
										 E_DATS_MOUNT_TYPE_LITE, &handle);
	}
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* set params for dats */
	region.area.area_type = area_type;
	if (area_type == XTVFS_DISK_REGION_PATH)
	{
		strcpy(region.area.path_name, file_path);
	}
	CU_ASSERT(num_sec <= ARRAY_SIZE); /* the array for the bad sectors is limited to 10 */ 
	region.offset = offset;
	region.num_sectors = num_sec;
	s_corrent_chunk_offset = offset;
	dats_status = DATS_OperateOnChunk(handle, &region, DatsTest_wipe_cb,
									  E_DATS_CHUNK_OPERATE_WIPE, NULL); 
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_corrent_chunk_offset == region.offset + region.num_sectors);

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	
	/* read and check zeros*/
	
	if (area_type == XTVFS_DISK_REGION_PATH)/* TO DO: should be checked for area also */
	{
		MountBindAsPart();
		xtvfs_status = XFS_IsDir(file_path, &b_dir);
		if ((xtvfs_status == XTVFS_SUCCEED) && !b_dir){
			ReadZeros(file_path, region.offset, region.num_sectors);
		}
		UnMountBind();
	}

}


/*
	check map lba / map region operations:

	phase 1: map the requested region to its LBAs 
	phase 2: map the last lba of the region and check if it as expected
	
*/
static void DatsTest_map(XTVFS_DISK_REGION_TYPE area_type, char* file_path, 
							 int offset, int num_sec){

	
	DATS_STATUS 	dats_status;
	DEVICE_HANDLE	handle;
	DATS_REGION 	region;
	DATS_AREA		area;
	unsigned long 	area_offset;

	/* Prepare device*/
	if (XTVFS_DISK_REGION_DEVICE == area_type){
		dats_status = DATS_DevicePrepare(s_device_name, area_type,
										 E_DATS_MOUNT_TYPE_NONE, &handle);
	}else{
		dats_status = DATS_DevicePrepare(s_part_name, area_type,
										 E_DATS_MOUNT_TYPE_LITE, &handle);
	}
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	/* phase 1: map the requested region to its LBAs */ 
	
	/* set params for dats */
	region.area.area_type = area_type;
	if (area_type == XTVFS_DISK_REGION_PATH)
	{
		strcpy(region.area.path_name, file_path);
	}
	region.offset = offset;
	region.num_sectors = num_sec;
	s_corrent_chunk_offset = offset;
	dats_status = DATS_OperateOnChunk(handle, &region, DatsTest_mapregion_cb,
									  E_DATS_CHUNK_OPERATE_MAPREGION, (void*)&region); 
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	CU_ASSERT(s_corrent_chunk_offset == region.offset + region.num_sectors);

	/* phase 2: map the last lba of the region and check if it as expected */ 
	if (area_type != XTVFS_DISK_REGION_DEVICE && area_type != XTVFS_DISK_REGION_PARTITION){
		dats_status = DATS_MapLbaToRegion(handle, s_last_chunk_lba, &area, &area_offset); 
		CU_ASSERT(dats_status == DATS_STATUS_OK);
		printf("DatsTest_maplba area.area_type = %d  expected_area_type = %d\n",area.area_type, area_type);

		CU_ASSERT(area.area_type == area_type);
		if (area.area_type == XTVFS_DISK_REGION_PATH){
			printf("area.path_name = %s  file_path = %s\n",area.path_name, file_path);
			CU_ASSERT(strstr(area.path_name, file_path) != NULL); /* the return path name start with \ */
		}
		CU_ASSERT(area_offset == (offset + num_sec - 1));
	}
	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}


/*
	check maplba operation.
*/
static void DatsTest_maplba(LBA lba , XTVFS_DISK_REGION_TYPE expected_area_type, 
								 char* expected_file_path, unsigned long expected_area_offset){

	DATS_STATUS 	dats_status;
	DEVICE_HANDLE	handle;
	DATS_AREA       area;
	unsigned long   area_offset;

	/* Prepare device*/
	dats_status = DATS_DevicePrepare(s_part_name, XTVFS_DISK_REGION_PARTITION,
									 E_DATS_MOUNT_TYPE_LITE, &handle);
	CU_ASSERT_FATAL(dats_status == DATS_STATUS_OK);

	dats_status = DATS_MapLbaToRegion(handle, lba, &area, &area_offset); 
	CU_ASSERT(dats_status == DATS_STATUS_OK);

	/* check area type and offset */
	CU_ASSERT(area.area_type == expected_area_type);
	if (area.area_type == XTVFS_DISK_REGION_PATH){
		CU_ASSERT(strstr(area.path_name, expected_file_path) != NULL);
	}
	CU_ASSERT(area_offset == expected_area_offset);

	/* Release device*/
	dats_status = DATS_DeviceRelease(handle);
	CU_ASSERT(dats_status == DATS_STATUS_OK);
	
}


/************ callbacks ****************/


/* 
   callback for creation of bad sector:
   - check expected relative offset
   - save bad sector create info in global vars
 */
static void DatsTest_bad_sector_create_cb(LBA lba, 
												 unsigned long area_offset, 
												 void *private_data)
{
	printf("DatsTest_bad_sector_create_cb: lba = %lu, area_offset = %lu\n", lba, area_offset);	

	CU_ASSERT(area_offset == s_cb_info_array[s_num_bad_sector_create].expected_area_offset);
	s_cb_info_array[s_num_bad_sector_create].lba = lba;
	s_num_bad_sector_create++;
	printf("DatsTest_bad_sector_create_cb s_num_bad_sector_create = %d\n",s_num_bad_sector_create);
}


/* 
   callback for finding bad sector:
   - check bad sector found info with the info of the it creation
 */
static void DatsTest_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, 
												int is_read_verify,
												void *private)
{
	printf("DatsTest_bad_sector_found_cb lba = %lu , area_type = %d, area_offset = %lu\n", 
		lba, p_area->area_type, area_offset);		

	CU_ASSERT(p_area->area_type == s_area_of_bad_sector_create->area_type);
	if(p_area->area_type == XTVFS_DISK_REGION_PATH)
	{	/* the return path name start with \  in case of -map option */
		printf("DatsTest_bad_sector_found_cb path_name = %s , \n",p_area->path_name);
		CU_ASSERT(strstr(p_area->path_name, s_area_of_bad_sector_create->path_name) != NULL);
	}
	CU_ASSERT(lba == s_cb_info_array[s_num_bad_sector_found].lba);
	if(p_area->area_type == XTVFS_DISK_REGION_DEVICE) /* in DEV scan, offste = lba */
	{
		CU_ASSERT(area_offset == s_cb_info_array[s_num_bad_sector_found].lba);
	}else{
		CU_ASSERT(area_offset == s_cb_info_array[s_num_bad_sector_found].expected_area_offset);
	}
	
	s_num_bad_sector_found++;
	printf("in DatsTest_bad_sector_found_cb s_num_bad_sector_found = %d\n",s_num_bad_sector_found);
}


/* 
   callback for finding bad sector that shouldn't be:
   - raise error 
 */
static void DatsTest_no_bad_sector_found_cb(LBA lba, DATS_AREA *p_area, 
												unsigned long area_offset, 
												int is_read_verify,
												void *private)
{
	/* if we get here its an error */
	printf("DatsTest_no_bad_sector_found_cb: lba = %lu , area_type = %d (path_name  = %s), area_offset = %lu\n",
			lba, p_area->area_type ,p_area->path_name ,area_offset); 
	CU_ASSERT(0 == 1);
}


/* 
   callback for xtvfsls:
   - check if the file is one of:
	   1. ROOT_DIR.CP0
	   2. small file
	   3. large file
	   4. DIR
	if was found - increase s_num_files_found
	if not - raise error
 */
static void DatsTest_file_cb(char *filename, XI64* fsize, int is_dir, void *private){

	unsigned long	size;
	XI64			fsize1;
	long 			high;
	int 			i;
	int 			was_found = FALSE;

	printf("DatsTest_file_cb: filename = %s, is_dir = %d, fsize = %s\n", 
			filename, is_dir, XI64ToChar(fsize));

	if (strcmp("ROOT_DIR.CP0", filename) == 0){ 
		
		CU_ASSERT(!is_dir);
		was_found = TRUE;
		
	}else if(strcmp("DIR", filename) == 0){

		CU_ASSERT(is_dir);
		was_found = TRUE;
		
	}else 
	{
		XI64ShiftR(&fsize1 ,fsize ,9); /* get size in sectors */
		XI64GetLong(&fsize1 , &high, &size);
		/* if count in bytes is not aligned to sector size, round it up */
		XI64ShiftL(&fsize1, &fsize1, 9);
		if (!XI64Equal(&fsize1, fsize)){
			size++;
		}

		/* check if its data file */
		for (i = 0; (i < NUM_DATA_FILES); i++)
		{
			if (strcmp(data_file[i], filename) == 0)
			{
				CU_ASSERT(size == DATA_FILE_SIZE_IN_SC);
				CU_ASSERT(!is_dir);
				was_found = TRUE;
			}	
		}

		/* check if its small file */
		for (i = 0; (i < NUM_SMALL_FILES)&& (!was_found); i++)
		{
			if (strncmp(small_file[i], filename, 2) == 0)/* only file name */
			{
				CU_ASSERT(!is_dir);
				was_found = TRUE;

				if (strstr(filename, ".STR" ) != NULL){ /* STR */
					CU_ASSERT(size == SMALL_FILE_SIZE_IN_SC);
				}else{/* EXT */
					CU_ASSERT(size == 1);
				} 
			}	
		}
		
		/* check if its large file */
		for (i = 0; (i < NUM_LARGE_FILES)&& (!was_found); i++)
		{
			if (strncmp(large_file[i], filename, 2) == 0) /* only file name */
			{
				CU_ASSERT(!is_dir);
				was_found = TRUE;

				if (strstr(filename, ".STR" ) != NULL){ /* STR */
					CU_ASSERT(size == LARGE_FILE_SIZE_IN_SC);
				}else{/* EXT */
					CU_ASSERT(size == 1);
				} 
			}	
		}
	}
	if (was_found){
		s_num_files_found++;
	}else{ /* it is not file we expected to find */
		CU_ASSERT(0 == 1);
	}
	printf("DatsTest_file_cb s_num_files_found = %d\n",s_num_files_found );
} 


/* 
   callback for wipe region:
   check the current offset is as expected and update it.
 */
static void DatsTest_wipe_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
								  void *private)
{
	printf("DatsTest_wipe_cb: start_lba = %lu, area_offset = %lu, count = %lu\n", 
			start_lba, area_offset, count);
	
	CU_ASSERT(s_corrent_chunk_offset == area_offset);
	s_corrent_chunk_offset+= count;
}

/* 
   callback for map region:
    - check the current offset is as expected and update it.
    - update s_last_chunk_lba
 */
static void DatsTest_mapregion_cb(LBA start_lba, unsigned long area_offset, unsigned long count, 
								  void *private)
{
	DATS_REGION *p_region = (DATS_REGION *)private;

	printf("DatsTest_mapregion_cb: start_lba = %lu, area_offset = %lu, count = %lu\n", 
			start_lba, area_offset, count);
	
	CU_ASSERT(s_corrent_chunk_offset == area_offset);
	s_corrent_chunk_offset+= count;
	s_last_chunk_lba = start_lba + count - 1; /* count includes the start_lba */

	if (p_region->area.area_type == XTVFS_DISK_REGION_DEVICE){ 
		CU_ASSERT(area_offset == start_lba);/* offset = lba */
		CU_ASSERT(count == p_region->num_sectors);/* contiguous region */
		
	}else if (p_region->area.area_type == XTVFS_DISK_REGION_PARTITION){ 
		CU_ASSERT(area_offset + s_partition_start == start_lba); /* offset + start partition = lba */
		CU_ASSERT(count == p_region->num_sectors); /* contiguous region */
	}
}


/* 
   empty callbacks
 */
static void DatsTest_slow_chunk_empty_cb(LBA lba, int chunk_size, void *private){}

static void DatsTest_progress_empty_cb(LBA lba, int percent_left, void *private){}
