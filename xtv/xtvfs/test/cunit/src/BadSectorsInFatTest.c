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
  File: BadSectorInFatTest.c
  Module: XTVFS Testing
  
  Description: Create bad sectors in the FAT and check recovery on mount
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

#include "multiple_storage_device.h"
#include "xtvfs_test_support.h"
#include "format_auxiliaries.h"
#include "msd_high.h"
#include "nds_ATA_Wrapper.h"
#include "xtvdisk.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FAT_CACHE_ENTRIES 448*128 /* 448 FAT sectors which has 128 entries in each sector */
#define FAT_CACHE_FIX_ENTRIES 8*128 /* First 8 FAT sectors are fixed in the cache */
#define STREAM_CLUSTER_SIZE_IN_SECTORS 3008
#define STREAM_CLUSTER_SIZE_IN_BYTES STREAM_CLUSTER_SIZE_IN_SECTORS*512
#define DATA_CLUSTER_SIZE_IN_SECTORS 64
#define DATA_CLUSTER_SIZE_IN_BYTES DATA_CLUSTER_SIZE_IN_SECTORS*512
#define TEST_BUFFER_SIZE 128*64*512
XDEBUG_DEFINE_FILE("BadSectorInFatTest.c",XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char buff[TEST_BUFFER_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int BadSectorsInFatTest(void);
void BadSectorsInDFatTest(char *DeviceName1);
void BadSectorsInVFatTest(char *DeviceName1);

void InitBuffer(char *aligned_buffer);
void SeekAndWrite(xtvfsFile	handle, char *alignedBuffer, int* pWhereToWrite);
static XSECTOR GetFatStart(char* driveLetter, int fat1, int dataFat);
void MakeBadSectorInDFatAndCompare(char *DeviceName, int* bad_sector_location, char* file_name, char* aligned_buffer);
void ReadAndCompare(xtvfsFile	handle, char *aligned_buffer, int* p_where_to_read);
void MakeBadSectorInDFat(char *ppartname, int* bad_sector_location, MSD_DEVICE_ID deviceId, int doMountUmnount);
void AllocateSpecificClustersAndMakeFatSwap(xtvfsFile handle1, xtvfsFile	handle2, int cluster_to_allocate);
static int GetRelativeFatSectorForCluster(int clusterNumber);
static XSECTOR GetAbsoluteFatSectorForCluster(char* driveLetter, int clusterNumber, int fat1, int dFat);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/* FAT stands for File Allocation Table */
/*!
  @brief After changing FAT cache to read 4k, we need to test the mechanism of recovery 
  	from bad sector in FAT.  We check 2 things:
    1. After mount, FatCheckAndFix() fix the bad sectors.
    2. Without mount, fat_read fix bad sectors. For fat_read to be called, we should trigger a fat swap.
    The test simulates 1 with data file and 2 with stream file.
  @return Always 1
  @ingroup Bad_Sector_or_Corrupt_Data_Tests
*/
int BadSectorsInFatTest(void)
{
	char *		DeviceName1;
	DeviceName1=TSTAUX_GetDeviceName_by_config();

	/* force O_Direct, in order to force Linux to read from the disk and handle the bad sector. 
		The bad sector is done using ATA pass through and not through standard read/wrirte commands.
	   So, Linux read from cache, as the cache is still valid since the bad sector was done at lower level (disk) */
	XITS_Set_force_O_DIRECT( DeviceName1, TRUE);

	BadSectorsInDFatTest(DeviceName1);
	BadSectorsInVFatTest(DeviceName1);


	XITS_Set_force_O_DIRECT( DeviceName1, FALSE);

	return 1;
}

/* Create bad sectors in the FAT and check recovery on mount (on FatCheckAndFix()).
    Use array of the clusters that their representation in the FAT will be damage by bad sector (clusters_to_damage_arr).
    1. Create big data file 
    2. Write specific characters in the file in the clusters that we are going to damage its representation in the FAT (by clusters_to_damage_arr)
    3. Close the file
    4. Unmount
    5. Create the bad sectors in the FAT according the clusters in the clusters_to_damage_arr. The bad sectors are in FAT1 & FAT2 alternately.
    6. Mount. Now the bad sectors should be fixed
    7. Open the file and Read the clusters from clusters_to_damage_arr and ensure the content is what we write
    8. Close the file
    9. Delete the file
    As can be seen in clusters_to_damage_arr the bad sectors location are in different 64 sectors in the FAT since the recovery mechanism in mount read 64 FAT sectors each time.
    The FAT bad sectors locations are:
    a) In FAT1, in First 8 FAT sectors, which are always in the FAT cache and never swapped. (sector 6, FAT1)
    b) In FAT2 in the second 64 FAT sectors. (sector 70, FAT2)
    c) In FAT1, in the third 64 FAT sectors. (sector 134, FAT1)
    d) In FAT2, in the fourth 64 FAT sectors. (sector 198, FAT2)
    e) In FAT1, in  the fourth 64 FAT sectors in the same 8 sectors as d) but in different sector. 
        This should lead to reading the FAT sector by sector in order to recover from FAT1 to FAT2 and from FAT2 to FAT1. (sector 199, FAT1)
    f) In FAT2, in the fifth 64 FAT sectors. (sector 256, FAT2).
    g) In FAT1, in the fifth 64 FAT sectors but in different 8 sectors of f). This will lead to reading 8 sectors each time and recover from FAT1 to 
        FAT2 (CompareAndFix2ndCopy()) and from FAT2 to FAT1 (fat_read_ex() of sector by sector). (sector 264, FAT1).
    Assumption: The disk start from clean so cluster number X is also the cluster number X in the file.

    
    
*/
void BadSectorsInDFatTest(char *DeviceName1)
{
	XSTATUS 		status;
	long			tmp;
	char 			file_name1[] = "FIL1.DAT";
	xtvfsFile		handle1;
	int 			flags = XFS_MODE_DFS;
	char			*aligned_buffer;
	int 			i, num_written, last_bad_sector, align_size=0;
	/*
	Each FAT sector, represents 128 clusters.
	The recovery mechanism read 64 FAT sectors each time, so we create bad sectors in different 64 FAT sectors.
	clusters_to_damage_arr contains the clusters which we will create bad sector in its repersentation in the FAT.
	fat_read read 8 sectors each time, so we mentioned in [,] the 8 FAT sectors that should be read for the specific sector.
	For example (first entry in the array): cluster 800 is represented in the FAT sector number 6 (800/128 = 6+),
	so reading fat sector [0,7] is needed for read sector 6.

	We make the bad sectors in 3 sessions (with unmount+mount between the 3 sessions) since there is a timeout
	for fixing the bad sectors (at FatCheckAndFix) and too many bad sectors might reach the timeout.
	*/
	int first_cluster_with_bad_sector = 800;
	int clusters_to_damage_arr1[] = {
								 first_cluster_with_bad_sector,			/* In FAT sector 6 -> [0,7]. For bad sector in FAT1. This is special case since first 8 FAT sectors are always in the cache  */
								 64*128+first_cluster_with_bad_sector, /* In  FAT sector 70 -> [64,71]. For bad sector in FAT2. Simulate FAT1 OK, FAT2 bad */
						 		 2*64*128+first_cluster_with_bad_sector, /* In  FAT sector 134 -> [128,135]. For bad sector in FAT1. Simulate FAT1 bad, FAT2 OK. */
								 0};

	int clusters_to_damage_arr2[] = {
								 3*64*128+first_cluster_with_bad_sector, /* In  FAT sector 198 -> [192,199]. For bad sector in FAT2.  */
								 128+3*64*128+first_cluster_with_bad_sector, /* In  FAT sector 199 -> [192,199]. For bad sector in FAT1.
								 											 With previous entry, simulate FAT1 & FAT2 bad, in different sector but in the same 8 sectors */
								 0};
	int clusters_to_damage_arr3[] = {
								 4*64*128, /* In  FAT sector 256 -> [256,263]. For bad sector in FAT2  */
								 4*64*128+128*8, /* In  FAT sector 264 -> [264,271]. For bad sector in FAT1 
											With previous entry, simulate FAT1 & FAT2 bad, in different sector and in different 8 sectors */
								 0};

	/* prepare */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for (i=0; i<TEST_BUFFER_SIZE/512-1; i++)
		aligned_buffer[i*512] = 0;
	
	
	/* open file */ 
	status = XTVFS_Open( file_name1, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle1) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	/* Allocate big data file. For doing it quick we write 128*64 sectors each time*/
	last_bad_sector = clusters_to_damage_arr3[1];
	for (i=0; i<last_bad_sector*DATA_CLUSTER_SIZE_IN_BYTES; i+=TEST_BUFFER_SIZE){
		status = XTVFS_WriteEx(handle1, aligned_buffer, TEST_BUFFER_SIZE, &num_written);
		CU_ASSERT(TEST_BUFFER_SIZE == num_written);
	}
	  
	/* write to the file in the clusters that will be damage later in the FAT.
	 * We need it for read it later and verify everything ok */
	InitBuffer(aligned_buffer);
	SeekAndWrite(handle1, aligned_buffer, clusters_to_damage_arr1);
	SeekAndWrite(handle1, aligned_buffer, clusters_to_damage_arr2);
	SeekAndWrite(handle1, aligned_buffer, clusters_to_damage_arr3);

	status = XTVFS_Close(handle1);
	CU_ASSERT(status == XTVFS_SUCCEED); 

	/* Create bad sectors + mount in 3 sessions to avoid timeout in mount when fixing the bad sectors. */
	MakeBadSectorInDFatAndCompare(DeviceName1, clusters_to_damage_arr1, file_name1, aligned_buffer);

	status = XTVFS_GetFormattedDiskAlignSize(DeviceName1, &align_size);
	CU_ASSERT(status == XTVFS_SUCCEED);
	if (align_size != 4096){
		/* The following case cannot be recovered in 4K formatted disk since all the 8 sectors are read together and cannot be handled sector by sector */ 
		MakeBadSectorInDFatAndCompare(DeviceName1, clusters_to_damage_arr2, file_name1, aligned_buffer);
	}

	MakeBadSectorInDFatAndCompare(DeviceName1, clusters_to_damage_arr3, file_name1, aligned_buffer);

	status = XTVFS_Delete(file_name1);
	CU_ASSERT(status == XTVFS_SUCCEED);

}

void MakeBadSectorInDFatAndCompare(char *DeviceName, int* bad_sector_location, char* file_name, char* aligned_buffer)
{
	XSTATUS 		status;
	char*			drive_letter = "A:";
	MSD_DEVICE_ID	deviceId = -1;
	char file_name1[] = "FIL1.DAT";
	xtvfsFile	handle1;
	int flags = XFS_MODE_DFS;

	status = MSD_HIGH_GetIdFromString(DeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* Make bad sectors and mount*/
	printf("Do unmount + create bad sectors + mount\n");
	MakeBadSectorInDFat(drive_letter, bad_sector_location, deviceId, 1);

	/* open file */ 
	status = XTVFS_Open( file_name1, XFS_MODE_RDWR | flags, 0 , &handle1) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	/* Read the file and check the content. Should succeed if the bad sectors been recovered successfully */
	ReadAndCompare(handle1, aligned_buffer, bad_sector_location);

	status = XTVFS_Close(handle1);
	CU_ASSERT(status == XTVFS_SUCCEED); 

}

/* Check bad sector recovery while reading the FAT:
	Allocate in stream file specific clusters, then cause the clusters representation in the FAT cache to be swapped and then damage the cluster representation in the FAT by bad sector.
	Then allocate more specific clusters to the stream file. This append should lead to FAT chain updating. For this the specific representation in the FAT, which has bad sector, 
	should be read again to the cache. In this fat_read the bad sectors should be recovered.
	The bad sector locations are:
	a) In FAT1, in the second 64 FAT sectors. (sector 64, FAT1)
	b) In FAT1, in the third 64 FAT sectors. (sector 128, FAT1)
	c) In FAT2, in the third 64 FAT sectors in the same 8 FAT sectors as b) but in different sector.
	    this should lead to reading the FAT, sector by sector (in fat_read_ex). (sector 129, FAT2)
	The test stages:
	1. Open 2 stream files: file1 and file2.
	2. Allocate specific 2 clusters to file1 and then to file2 such as the FAT representation of the clusters of file1 will be swapped from FAT cache.
	3. Create bad sector in FAT representation of the last cluster of file1. (in FAT sector 64 in FAT1.)
	4. Allocate another 2 specific clusters to file1 and file2 and lead to FAT swap. in the allocation to file1, the previos bad sector in FAT1 should be recovered.
	5. Create another 2 bad sectors in the FAT representation of the last cluster of file1 in FAT1 (at FAT sector 128, FAT1.) and in the next FAT sector in FAT2 ( (at FAT sector 129 in FAT2.)
	   The 2 bad sectors in FAT1 and FAT2 are in the same 8 FAT sectors, so the recovery should be done sector by sector (since reading the 8 sectors will be failed from FAT1 as well as FAT2).
	6. Append more 2 clusters to file1 and file2. The appened to file1 should lead to recovery of the 2 bad sectors from stage 5.
	7. Close the 2 files.
	8. Release the allcoation.
*/
void BadSectorsInVFatTest(char *DeviceName1)
{
	XSTATUS 		status;
	long			tmp;
	char*			drive_letter = "A:";
	MSD_DEVICE_ID	deviceId = -1;
	char 			file_name1[] = "FIL1.STR";
	char 			file_name2[] = "FIL2.STR";
	xtvfsFile		handle1, handle2 ;
	int 			flags = XFS_MODE_VFS;
	char			*aligned_buffer;
	XI64 			xtmp, xlba;	
	int 			i, another_bad_sector, align_size=0;
	/*
	This array holds the 3 cluster pairs to allocate.
	*/
	int 			clusters_arr[] = {
								 64*128, /* In  FAT sector 64 -> [64,71]. For bad sector in FAT1. Simulate FAT1 bad, FAT2 OK */
						 		 2*64*128, /* In  FAT sector 128 -> [128,135]. For bad sector in FAT1. Simulate FAT1 bad, FAT2 OK. */
								 3*64*128		/* In  FAT sector 192 -> [192,199]. */
								};

   
	/* prepare */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for (i=0; i<TEST_BUFFER_SIZE/512-1; i++)
		aligned_buffer[i*512] = 0;

	status = TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(status == XTVFS_SUCCEED);

	status = MSD_HIGH_GetIdFromString(DeviceName1, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/* open 2 files */ 
	status = XTVFS_Open( file_name1, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle1) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	status = XTVFS_Open( file_name2, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle2) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	/* Allocate pairs of specific clusters which are represented in FAT sectors: 70, 134, 198 
	    This function allocates also clusters pair to a second file such as a FAT swap will occur*/
	AllocateSpecificClustersAndMakeFatSwap(handle1, handle2, clusters_arr[0]);



	/* Create bad sector in last cluster in first file. We take here  (clusters_arr[0]+1) to damage the last cluster of the 2 clusters pair, i.e. the last cluster in the chain*/
	printf("Create bad sector in last cluster in first file. cluster = %d, bad sector in %d in FAT1. lba = "XSECTOR_FORMAT_STRING"\n",
				(clusters_arr[0]+1), (clusters_arr[0]+1)/128,GetAbsoluteFatSectorForCluster(drive_letter, clusters_arr[0]+1, 1, 0));	

	status=XITS_CreateBadSector(deviceId,GetAbsoluteFatSectorForCluster(drive_letter,clusters_arr[0]+1, 1, 0));
	CU_ASSERT(status == XSTATUS_OK);


	/* Append 2 clusters to file1. Append acquire write and read from the FAT cache so this will cause bad sector fix (via fat_read) */
	status = XTVFS_GetFormattedDiskAlignSize(DeviceName1, &align_size);
	CU_ASSERT(status == XTVFS_SUCCEED);
	if (align_size != 4096){
		/* The following case cannot be recovered in 4K formatted disk since all the 8 sectors are read together and cannot be handled sector by sector */ 
		printf("Append 2 clusters to file1. Bad sector should be fixed in fat_read\n");
		AllocateSpecificClustersAndMakeFatSwap(handle1, handle2, clusters_arr[1]);

			
		/* Create 2 new bad sectors in the same 8 FAT sectors but in different FATs. 
		    First bad sector is FAT representation of (clusters_arr[1]+1) in  FAT1 and secnd bad sector is FAT representation of clusters_arr[1]+128*/
		printf("Create bad sector in last cluster in first file. cluster = %d, bad sector in %d in FAT1. lba="XSECTOR_FORMAT_STRING"\n",
				(clusters_arr[1]+1), GetRelativeFatSectorForCluster(clusters_arr[1]+1),GetAbsoluteFatSectorForCluster(drive_letter,clusters_arr[1]+1, 1, 0));	
		/* . We take here  (clusters_arr[1]+1) to damage the last cluster of the 2 clusters pair, i.e. the last cluster in the chain.*/

		
		status=XITS_CreateBadSector(deviceId,GetAbsoluteFatSectorForCluster(drive_letter,clusters_arr[1]+1, 1, 0));
		CU_ASSERT(status == XSTATUS_OK);

		

		another_bad_sector = clusters_arr[1]+128;
		printf("Create another new bad sector in the same 8 FAT sectors but in different FATs. cluster = %d, bad sector in %d in FAT2. lba="XSECTOR_FORMAT_STRING"\n",
				another_bad_sector, GetRelativeFatSectorForCluster(another_bad_sector), GetAbsoluteFatSectorForCluster(drive_letter,another_bad_sector, 0, 0));	
		status=XITS_CreateBadSector(deviceId,GetAbsoluteFatSectorForCluster(drive_letter,another_bad_sector, 0, 0));
		CU_ASSERT(status == XSTATUS_OK);



		printf("Append 2 clusters to file1\n");
		AllocateSpecificClustersAndMakeFatSwap(handle1, handle2, clusters_arr[2]);
		XI64SetLong(&xtmp, 0,0);
	}
		
	/* Clean */
	status = XTVFS_Close(handle1);
	CU_ASSERT(status == XTVFS_SUCCEED); 
	status = XTVFS_Close(handle2);
	CU_ASSERT(status == XTVFS_SUCCEED); 

	status = XTVFS_FinalizeDiskFragmentation(drive_letter);
	CU_ASSERT(status == XTVFS_SUCCEED); 

	/* clean up */
	status = TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	XDEBUG_ASSERT(!status);
	

}

void AllocateSpecificClustersAndMakeFatSwap(xtvfsFile handle1, xtvfsFile	handle2, int cluster_to_allocate)
{
	XSTATUS status;
	LBA lba ; 
	unsigned long number_of_allocated_blocks;

	
	printf("Allocating cluster pair for handle1: cluster = %d\n",cluster_to_allocate);
	status = XTVFS_GetSpecificFreeContiguousBlocks(handle1,cluster_to_allocate,2,&lba, &number_of_allocated_blocks);
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	/* Allocate cluster for the second file such as a FAT swap will occur*/
	printf("Allocating cluster pair for handle2: cluster = %d, for making FAT swap\n",cluster_to_allocate+FAT_CACHE_ENTRIES-FAT_CACHE_FIX_ENTRIES);
	status = XTVFS_GetSpecificFreeContiguousBlocks(handle2,cluster_to_allocate+FAT_CACHE_ENTRIES-FAT_CACHE_FIX_ENTRIES,2,&lba, &number_of_allocated_blocks);
	CU_ASSERT(status == XTVFS_SUCCEED); 
}

void InitBuffer(char *aligned_buffer)
{
	int i;	

	/* Write specific numbers in the buffer */ 
	for(i = 0; i < 7; i++){
		aligned_buffer[i*512] = i + 1;
	}
}

/*
	In a loop of n_to_write steps, seek 2 data clusters (2*32K) and write the next sector from the given aligned_buffer.
*/
void SeekAndWrite(xtvfsFile	handle, char *alignedBuffer, int* pWhereToWrite)
{
	char	*pbuf;
	XI64 	xoffset;
	XSTATUS status;
	int 	num_written, i;
	
	pbuf = alignedBuffer;
	for (i = 0; pWhereToWrite[i]!=0; i++)
	{
		XI64SetLong(&xoffset, 0, pWhereToWrite[i]*DATA_CLUSTER_SIZE_IN_BYTES);
		status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, 0);
		CU_ASSERT(status == 0);

		status = XTVFS_WriteEx(handle, pbuf, 512, &num_written);
		CU_ASSERT(512 == num_written);
		CU_ASSERT(status == XTVFS_SUCCEED); 
		pbuf+=512;
	}
}

void ReadAndCompare(xtvfsFile	handle, char *buf_to_compare, int* p_where_to_read)
{
	char 	*pbuf;
	char tmpbuf[512*2];
	XI64 	xoffset;
	XSTATUS status;
	int 	num_read, i;
	long	tmp;
	
	/* init buffer */
	tmp = (long)tmpbuf;
	pbuf = tmpbuf + (512-(tmp%512));
	for (i = 0; p_where_to_read[i]!=0; i++)
	{
		XI64SetLong(&xoffset, 0, p_where_to_read[i]*DATA_CLUSTER_SIZE_IN_BYTES);
		status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, 0);
		CU_ASSERT(status == 0);

		num_read = XTVFS_Read(handle, pbuf, 512);
		CU_ASSERT(512 == num_read);
		CU_ASSERT(buf_to_compare[i*512] == pbuf[0]);
	}
}

void MakeBadSectorInDFat(char *ppartname, int* bad_sector_location, MSD_DEVICE_ID deviceId, int doMountUmnount)
{
	int 		  i;
	XI64 		  xlba;
	XSTATUS 	  status;
	XTVFSSTATUS	  status2;
	XSECTOR		  dfat1_start, dfat2_start;

	dfat1_start = GetFatStart(ppartname,1,1);
	dfat2_start = GetFatStart(ppartname,0,1);

	if (doMountUmnount) {
		status2 = XTVFS_UnMount (ppartname, 0);
		CU_ASSERT_FATAL(status2 == XSTATUS_OK);
	}

	for (i=0; bad_sector_location[i]!=0; i++) {
		
		printf ("MakeBadSectorInDFat: bad_sector_location[i]=%d, make bad sector in: %d\n", 
			bad_sector_location[i], GetRelativeFatSectorForCluster(bad_sector_location[i]));
		if (i%2 ==0) {
			/* in second parameter we translate cluster number to its sector in the FAT */
			
			status=XITS_CreateBadSector(deviceId,dfat1_start + GetRelativeFatSectorForCluster(bad_sector_location[i]));
			CU_ASSERT(status == XSTATUS_OK);
		} else {
			/* in second parameter we translate cluster number to its sector in the FAT */
			status=XITS_CreateBadSector(deviceId,dfat2_start + GetRelativeFatSectorForCluster(bad_sector_location[i]));
			CU_ASSERT(status == XSTATUS_OK);
			
		}
		
	}

	if (doMountUmnount) {
		status2 = XTVFS_Mount (ppartname);
		CU_ASSERT(status2 == XTVFS_SUCCEED);
	}
}


static XSECTOR GetFatStart(char* driveLetter, int fat1, int dataFat)
{

	XSTATUS 		status;
	int 			ppartno ; 
	PHPARTITION*	phpart ; 
	XSECTOR		 	Regionsize, fat_start;
	unsigned long   next_chunk_start_cluster;
	int				chunk_start_cluster = 0;
	XTVFS_DISK_REGION_TYPE regionType;

	if (dataFat) {
		regionType = fat1 ? XTVFS_DISK_REGION_DFAT_ONE : XTVFS_DISK_REGION_DFAT_TWO;
	} else {
		regionType = fat1 ? XTVFS_DISK_REGION_VFAT_ONE : XTVFS_DISK_REGION_VFAT_TWO;
	}
	
	/* Get FAt1/FAT2 start lba */
	status =	XITS_GetContiguousPartitionRegionRange(driveLetter, regionType, NULL, chunk_start_cluster,
								&fat_start, &Regionsize, &next_chunk_start_cluster);
	CU_ASSERT_FATAL(status == XSTATUS_OK); 

	/* Add to fat_start the partition start in order to make it absolute */
	if (NULL == pc_parseppart(&ppartno,driveLetter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}
	phpart = pc_getpprt(ppartno,TRUE); 
	XDEBUG_ASSERT(NULL != phpart); 
	fat_start += phpart->physical_partition_start;

	return fat_start;

}

/* Return the sector number in a FAT for a give cluster number */
static int GetRelativeFatSectorForCluster(int clusterNumber)
{
	/* Each FAT sector represent 128 clusters */	
	return clusterNumber/128;
}

/* return the sector number in a FAT + the appropriate fat start (absolute address), for a given cluster number*/
static XSECTOR GetAbsoluteFatSectorForCluster(char* driveLetter, int clusterNumber, int fat1, int dFat)
{
	XSECTOR fat_start = GetFatStart(driveLetter, fat1, dFat);

	/* Each FAT sector represent 128 clusters */
	return (clusterNumber/128)+fat_start;
}


