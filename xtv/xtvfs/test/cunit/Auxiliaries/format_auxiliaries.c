/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_fragmentation_util.c $    $Revision: 1 $
  VSS last change:    $Author: eDinur $    $Date: 18/11/08 14:33 $    
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h> 
#include <stdlib.h> 
#include <limits.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif
#include "xtvfs_test_support.h"
#include "xtvdisk.h"
#include "xdebug.h"
#include "xtvfs_ATA_Wrapper_low.h"
#include "format_auxiliaries.h"
#include "xtvfsutil.h"
#include "xtvfs_internal_test_support.h"
#include "nds_ATA_Wrapper.h"
#include "xtvfstest.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("format_auxiliaries.c",XFS)
static char	s_buff1[1024];
static char	s_buff2[1024];
static char * s_pbuf1;
static char * s_pbuf2;

XSECTOR s_boot_sector_location[4] = {64,64,64,64};

static XSECTOR	s_OriginalLba[NUM_OF_IMPORTANT_SECTORS] =	 {0,1,2,4};
static XSECTOR	s_BackupLba[2][NUM_OF_IMPORTANT_SECTORS]= {{8,7,3,5},
												{XTVFS_4K_LAYOUT_BACKUP_OFFSET, XTVFS_4K_LAYOUT_BACKUP_OFFSET+1,
												XTVFS_4K_LAYOUT_BACKUP_OFFSET+2, XTVFS_4K_LAYOUT_BACKUP_OFFSET+4}};

#define ONE_TB_DECIMAL				(1000000000000ULL)
#define ONE_TB_IN_SECTOR			(ONE_TB_DECIMAL>>9)
#define DISK_SIZE_4_TB				(ONE_TB_IN_SECTOR<<2)

/*****************************************************************************\
  \Static Functions Declarations
\*****************************************************************************/

static int check_address_is_aligned(char * drive_letter, XTVFS_DISK_REGION_TYPE region_type, char * file_name, int check_cluster_boundry);
static XTVFSSTATUS check_data_start_is_aligned(char * drive_letter);
static XSECTOR get_partition_size_from_XTVFS(char * pdriveletter);
static int 	comp_orig_with_backup(MSD_DEVICE_ID deviceId, int devIndex, int important_sector_idx, int backup_idx);
static XTVFSSTATUS create_stream_file(char * full_file_name);
static XSECTOR get_partition_start_from_XTVFS(char * pdriveletter);

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/* 
	Check the partition size
	If it is 4k drive than partition size should be disk size - boot sector location 
	If regular drive, partition size should be rounded down to multiple of spt*numHeads
*/
int TSTAUX_check_partition_size(char *drive_letter, char *pDeviceName, int is_4k_layout)
{
	XSECTOR	disk_size;
	XSECTOR	part_size;
	int res, res1;
	int devIndex, headsCount, secPtrack, cylCount;


	devIndex = XITS_get_device_index_by_name(pDeviceName);

	GetDiskGeometry(devIndex,&headsCount, &secPtrack, &cylCount, &disk_size);
	part_size = get_partition_size_from_XTVFS(drive_letter);
	printf("###########  disksize="XSECTOR_FORMAT_STRING", partsize="XSECTOR_FORMAT_STRING" ####################\n", disk_size, part_size);
	printf("###########  headsCount=%d, secPtrack=%d, cylCount=%d ####################\n", 
						headsCount, secPtrack, cylCount);
	if (is_4k_layout) {
		res = !((disk_size - part_size) == s_boot_sector_location[devIndex]);
	}
	else {
		res = ((disk_size - part_size) < s_boot_sector_location[devIndex]);
		res1 = ((disk_size - part_size) >= 
					(s_boot_sector_location[devIndex] + (unsigned long)(headsCount*secPtrack)));
		res = res | res1;
		if (res) {
			printf("res=%d, res1=%d\n", res, res1);
			printf("s_boot_sector_location[devIndex]="XSECTOR_FORMAT_STRING", devIndex=%d\n",
							s_boot_sector_location[devIndex],devIndex );
		}
	}
	return res;
}


XTVFSSTATUS TSTAUX_check_partition_format(char *drive_letter, char *pDeviceName, int is_4k_layout)
{
	XTVFSSTATUS status ; 
	int res = 0, ret_res = 0;
	int excpected_alignment, alignSize;
	char filename[20];
	MSD_DEVICE_ID deviceId;
	int devIndex;

	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	devIndex = XITS_get_device_index_by_name(pDeviceName);

	/* check excpected alignment */
	excpected_alignment = 512;
	if (is_4k_layout) {
		excpected_alignment = 4096;
	}
	status = XTVFS_GetFormattedDiskAlignSize(drive_letter, &alignSize);
	CU_ASSERT(status == XTVFS_SUCCEED);
	res = (alignSize != excpected_alignment);
	CU_ASSERT(res == 0);
	ret_res |= res;
	strcpy(filename, drive_letter);
	strcat(filename,"ROOT_DIR.CP0");
	status = XTVFS_GetFormattedDiskAlignSize(filename, &alignSize);
	CU_ASSERT(status == XTVFS_SUCCEED);
	res = (alignSize != excpected_alignment);
	CU_ASSERT(res == 0);
	ret_res |= res;

	res = comp_orig_with_backup(deviceId, devIndex, BOOT_SECTOR_INDEX, is_4k_layout);
	CU_ASSERT(res == 0);
	ret_res |= res;
	/* Check the OEM NAME. This have meaning only in legacy. In MOR, as the boot sector is at location 64 any way */
	res = strncmp(OEM_NAME,&s_pbuf1[3],6);
	CU_ASSERT(res == 0);
	ret_res |= res;
	res = comp_orig_with_backup(deviceId, devIndex, FSINFO_INDEX, is_4k_layout);
	CU_ASSERT(res == 0);
	ret_res |= res;
	res = comp_orig_with_backup(deviceId, devIndex, ROOT_COPY_START_INDEX, is_4k_layout);
	/* The call above is just for reading the data. We are not intereted with the comparison result, since the offset of the number is not the same in orog and copy, so
	   mem compare will fail. So check only magic number */
	res = memcmp(s_pbuf1,s_pbuf2,4);
	CU_ASSERT(res == 0);
	ret_res |= res;
	res = comp_orig_with_backup(deviceId, devIndex, ADD_INFO_INDEX, is_4k_layout);
	CU_ASSERT(res == 0);
	ret_res |= res;

	if (!is_4k_layout) {
		/* as result of CQ1074459, 4k backup is supported in 512 format as well.  
		   if 512 drive, verify that 4k backup of boot is zero 
           (the 4k backup is not needed because boot backup is already in diff 4k block) */
		memset(s_pbuf2,0,512);
		status = MSD_HIGH_Read(deviceId,s_boot_sector_location[devIndex]+ XTVFS_4K_LAYOUT_BACKUP_OFFSET, s_pbuf1,1);
		CU_ASSERT_FATAL(!status);	
		res = memcmp(s_pbuf1,s_pbuf2,512);
		CU_ASSERT(res == 0);
		ret_res |= res;

		res = comp_orig_with_backup(deviceId, devIndex, ADD_INFO_INDEX, LAYOUT_4K);
		CU_ASSERT(res == 0);
		ret_res |= res;
	}
	else {
		/* 4k layout: check that second copy of a-info is the same as first. The third was alreday tested above */
		res = comp_orig_with_backup(deviceId, devIndex, ADD_INFO_INDEX, LAYOUT_512);
		CU_ASSERT(res == 0);
		ret_res |= res;
		/* check the alignment of the data */
		/* first check that VFAT start */
		res = check_data_start_is_aligned(drive_letter);
		CU_ASSERT(res == 0);
		ret_res |= res;
	}
	
	return ret_res;
}


int TSTAUX_wipe_sectors(char *pDeviceName, XSECTOR lba, int count)
{
	int i;
	XTVFSSTATUS 	status; 
	MSD_DEVICE_ID deviceId;

	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	memset(s_pbuf1,0,512);
	for (i=0;i<count;i++) {
		status = MSD_HIGH_Write(deviceId,lba+i, s_pbuf1,1);
		CU_ASSERT_FATAL(status == XSTATUS_OK); 
	}
	return status;
}

/**  @brief wipe specific bytes in specific sectors
		
      @param[in] pDeviceLetter The device Letter
      @param[in] blockno The block number of the specific sector (partition relative)
      @param[in] byte_offset The offset in the sector
      @param[in] byte_count The number of bytes to wipe in teh sector

      @return int XTVFS_SUCCESS, or erro if faile to read o write
*/
int TSTAUX_wipe_bytes_in_sector(char *pDeviceLetter, BLOCKT blockno,int byte_offset, int byte_count)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int bufTaken = FALSE ; 
	BLKBUFF *allocated_block_buffer ; 
	byte *buffer;
	LPARTITION 	*plpart;
	int	ppartno = -1;

	XDEBUG_DEFINE_FUNC(TSTAUX_wipe_bytes_in_sector);
	XDEBUG_LOW_REPORT_4(0u, "Enter: pDeviceLetter=%s, blockno="XSECTOR_FORMAT_STRING",byte_offset=%d, byte_count=%d",pDeviceLetter, blockno, byte_offset, byte_count);

	ppartno = FindLetterInPpartMap(pDeviceLetter[0]);
	plpart = pc_prtno2prt(ppartno, DATA_PARTITION, FALSE);

	
	if ( XTVFS_SUCCEED != pc_read_blk(plpart, blockno, &allocated_block_buffer)) {
		XERR_RAISE(status,XTVFS_ERROR);
	}
	
	bufTaken = TRUE; 
	memset(&(allocated_block_buffer->data[byte_offset]), 0 ,byte_count);

	allocated_block_buffer->blockno = blockno ; 
	if (0 == pc_write_blk(allocated_block_buffer)) {
		XERR_RAISE(status, XTVFS_E_HARDWARE); 
	}	

	status = XTVFS_SUCCEED ; 
	XDEBUG_EXIT_POINT
	if (TRUE == bufTaken) {
		pc_free_buf(allocated_block_buffer, 0);
	}
	XDEBUG_LOW_REPORT_1(0u, "Exit: status=0x%x",status);
	return status; 
	
}

/**  @brief Compare two sectors
		
      @param[in] deviceId The corresponding device ID
      @param[in] important_sector_idx Index to important sector table which hold their locations
      @param[in] backup_idx Index to important sector backup table

      @return int memcmp result of comparison
*/


int TSTAUX_unMount_formatEx(char *pdriveletter, int format_spec)
{
	XTVFSSTATUS 	status; 

	status = XTVFS_UnMount (pdriveletter, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = TSTAUX_formatEx(pdriveletter, format_spec); 
	return status;
}


int TSTAUX_formatEx(char *pdriveletter, int format_spec)
{
	int handle;
	XTVFSSTATUS 	status, res; 

	status = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	if (format_spec & LAYOUT_4K) {
		status =  XTVFS_SetPpartInfoFourKPartitionLayout(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	if (format_spec & LAYOUT_PART) {
		status =  XTVFS_BindInfoSetManageVolumeAsPartition(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	if (format_spec & LAYOUT_CLUSTER) {
		status =  XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	status =  XTVFS_FormatEx(pdriveletter, handle);
	CU_ASSERT(status == XSTATUS_OK);
	res = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT_FATAL(res == XSTATUS_OK);
	return status;
}

unsigned long TSTAUX_get_sec_per_track_from_ppart(char * pdriveletter)
{
	int ppartno;
	
	CU_ASSERT_FATAL(NULL != pc_parseppart( &ppartno, pdriveletter, ILLEGAL_CONTEXT)); 
	return (unsigned long)(pc_getpprt(ppartno,FALSE)->pdrive->secptrk);

}

int TSTAUX_bind_format(char *deviceName, char *pdriveletter, int format_spec)
{
	int handle;
	XTVFSSTATUS 	status, res; 

	status = XTVFS_CreatePpartInfoBag("",&handle); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	if (format_spec & LAYOUT_4K) {
		status =  XTVFS_SetPpartInfoFourKPartitionLayout(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	if (format_spec & LAYOUT_PART) {
		status =  XTVFS_BindInfoSetManageVolumeAsPartition(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	if (format_spec & LAYOUT_CLUSTER) {
		status =  XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(handle);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
	}
	status = XTVFS_Bind(deviceName,deviceName,pdriveletter, handle);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	if ( !(format_spec & LAYOUT_NO_FORMAT)) { 
		status = XTVFS_FormatEx(pdriveletter, handle);
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	}
	res = XTVFS_DestroyPpartInfoBag(handle);
	CU_ASSERT(res == XSTATUS_OK);
	return status;
}

int TSTAUX_bind(char *deviceName, char *pdriveletter)
{
	int last_pos ; 
	XTVFSSTATUS status; 

	last_pos = strlen(deviceName) -1;
	if (deviceName[last_pos] == '1') {
		status = TSTAUX_bind_format(deviceName,pdriveletter, LAYOUT_PART | LAYOUT_NO_FORMAT);
	}
	else {
		status = TSTAUX_bind_format(deviceName,pdriveletter, LAYOUT_512 | LAYOUT_NO_FORMAT);
	}
	CU_ASSERT(status == XSTATUS_OK);
	return status;
}


int TSTAUX_rebind(char *deviceName, char *pdriveletter)
{
	XTVFSSTATUS 	status;
	int				ppartno= -1;
	int disk_extracted;

	CU_ASSERT_FATAL(pc_parseppart( &ppartno, pdriveletter, ILLEGAL_CONTEXT) != 0);
		
	if (IS_OPEN_PPART(ppartno)){

		if (strcmp(pdriveletter,"A:") == 0){
			disk_extracted = 0;
		}else{
			disk_extracted = 1;
		}
		status = XTVFS_UnMount(pdriveletter, disk_extracted);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	}
	if (IS_BOUND_PPART(ppartno)){
		status = XTVFS_UnBind(pdriveletter);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	}

	status = XTVFS_Bind(deviceName,deviceName,pdriveletter, -1);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	
	return status;
}



int TSTAUX_bind_mount(char *deviceName, char *pdriveletter)
{
	XTVFSSTATUS status; 

	status = TSTAUX_bind(deviceName, pdriveletter);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	status = XTVFS_Mount (pdriveletter);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	return status;
}

int TSTAUX_get_spt_from_disk(char *pDeviceName)
{
	MSD_DEVICE_ID deviceId;
	int status;

	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	return (NAW_get_spt_from_disk(deviceId));
}
int TSTAUX_get_physical_sector_size_from_disk(char *pDeviceName)
{
	SECTOR_SIZE_INFO 		sector_info;
	int status, sec_size = 512;
	MSD_DEVICE_ID deviceId;

	status = MSD_HIGH_GetIdFromString(pDeviceName, &deviceId);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	
	status = ATA_GetDiskSectorInfo(deviceId, &sector_info);
	if (status == XSTATUS_OK) {
		/* verify that the disk drive is configured as expected in XTV. 
			Meaning, logical (interface) sector size is 512 bytes. And "Sector Alignment" 
			(see ATA specification) is default (0) */
		CU_ASSERT_FATAL(0 == sector_info.sectorAligment);
		CU_ASSERT_FATAL(512 == sector_info.bytesPerLogicalSector);
		sec_size = sector_info.bytesPerPhysicalSector;
	}
	return sec_size;
}


void TSTAUX_set_boot_sector_location(int dev_index, XSECTOR loc)
{
	s_boot_sector_location[dev_index] = loc;
}

XSECTOR TSTAUX_get_boot_sector_location(int dev_index)
{
	return s_boot_sector_location[dev_index];
}

void TSTAUX_init_buffers(void)
{
	s_pbuf1 = (char*)(((((int)s_buff1) + 511)/512)*512); /* need aligned buffer for direct IO in Linux  */
	s_pbuf2 = (char*)(((((int)s_buff2) + 511)/512)*512);
    printf("############## Buffer are aligned, s_pbuf1=%p, s_pbuf2=%p  ###############\n", s_pbuf1, s_pbuf2); 
}

char * TSTAUX_get_aligned_buf(void)
{
	return s_pbuf2;
}

void TSTAUX_invalidate_Linux_cache(void)
{
	int res;

	printf("######### invalidate Linux cache ###############\n");
		/* if format was partition based, then /dev/sda1 was used to access XTVFS partition.
			Now need to invalidate cache, so changes will be written to the disk and will be read when using /dev/sda name */
		res = system("sync");
		if (res == -1) {
			printf("errno=%d, %s \n", errno, strerror(errno));
		}
		CU_ASSERT_FATAL(res != -1);
		res = system("echo 3 > /proc/sys/vm/drop_caches");
		if (res == -1) {
			printf("errno=%d, %s \n", errno, strerror(errno));
		}
		CU_ASSERT_FATAL(res != -1);
		res = system("sync");
		if (res == -1) {
			printf("errno=%d, %s \n", errno, strerror(errno));
		}
		CU_ASSERT_FATAL(res != -1);
}

/**  @brief Compare two sectors
		
      @param[in] deviceId The corresponding device ID
      @param[in] important_sector_idx Index to impartant sector table which hold thier locations
      @param[in] backup_idx Index to impartant sector backup table

      @return int memcmp result of comparison
*/
static int 	comp_orig_with_backup(MSD_DEVICE_ID deviceId, int devIndex, int important_sector_idx, int backup_idx)
{
	XTVFSSTATUS 	status; 
	int res;
	
		status= MSD_HIGH_Read(deviceId, s_OriginalLba[important_sector_idx] + s_boot_sector_location[devIndex] , s_pbuf1,1);
		CU_ASSERT_FATAL(status == XSTATUS_OK);
		status= MSD_HIGH_Read(deviceId, s_BackupLba[backup_idx][important_sector_idx] + s_boot_sector_location[devIndex], s_pbuf2,1);
		CU_ASSERT_FATAL(status == XSTATUS_OK); 
		res = memcmp(s_pbuf1,s_pbuf2,512);
		return res;
}


/**  @brief Check if partition is  4k aligned
		
	@param[in] drive_letter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.

      @return int set if not aligned
*/
static XTVFSSTATUS check_data_start_is_aligned(char * drive_letter)
{
	XTVFSSTATUS 	status; 
	XI64 numbytes; 	
	int res, ret_res = 0;
	char str[20];
	
	XI64SetLong(&numbytes, 0, 2*3008*512);
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_DFAT_TWO, NULL, 0);
	CU_ASSERT(res == 0);
	ret_res |= res;
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_VFAT_ONE, NULL, 0);
	CU_ASSERT(res == 0);
	ret_res |= res;
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_VFAT_TWO, NULL, 0);
	CU_ASSERT(res == 0);
	ret_res |= res;
	/* root dir should also be cluster aligned as well */
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_ROOTDIR, NULL, 1);
	CU_ASSERT(res == 0);
	ret_res |= res;
	/* Files (e.g. root dir copy) should also be cluster aligned as well */
	strcpy(str,drive_letter);
	strcat(str,"ROOT_DIR.CP0");
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_PATH, str , 1);
	CU_ASSERT(res == 0);
	ret_res |= res;
	/* Stream file should also be cluster aligned as well */
	strcpy(str,drive_letter);
	strcat(str,"STREAM.STR");
	status = create_stream_file(str);
	CU_ASSERT_FATAL(status == XSTATUS_OK); 
	res =  check_address_is_aligned(drive_letter, XTVFS_DISK_REGION_PATH, str, 0);
	CU_ASSERT(res == 0);
	ret_res |= res;
	return ret_res;
}

/**  @brief Check if address is 4k aligned
		
	@param[in] drive_letter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] region_type Indicate which XTVFS region to check
      @param[in] check_cluster_boundry if set the region should be data cluster aligned

      @return int set if not aligned
*/
static int check_address_is_aligned(char * drive_letter, XTVFS_DISK_REGION_TYPE region_type, char * file_name, int check_cluster_boundry)
{
	XTVFSSTATUS 	status; 
	int res, ret_res = 0;
	unsigned long  next_chunk_start_cluster;
	XSECTOR RegionStartAddress, Regionsize, file_start;


	/* for disk size of 80316000 bytes, the following should be the partition number (relative to boot sector):
		DFAT  size = 9908 sectors  (448 clusters)
		VFAT  size = 224 sectors
		DFAT1 start = 32	(96 absolute)
		DFAT2 start = 9840	(9904 absolute)
		VFAT1 start = 19648	(19712 absolute)
		VFAT2 start = 19872	(19936 absolute)
		ROOT  start = 20096	(20160 absolute)  (= cluster 9)
		PARTITION start = 19520	(19584 absolute)
		Cluster 1002 start = (1002*64 =64128 + 19520) = 83648  (should be the start of ROOT_DIR.CP0)
	*/
	status =  XITS_GetContiguousPartitionRegionRange(drive_letter, region_type, file_name, 0,
									&RegionStartAddress, &Regionsize, &next_chunk_start_cluster);
	CU_ASSERT_FATAL(status == XSTATUS_OK); 
	res = RegionStartAddress%8;
	CU_ASSERT(res == 0);
	ret_res |= res;
	if (check_cluster_boundry) {
		/* get lba of data start = address of VFAT1 */
		status =  XITS_GetContiguousPartitionRegionRange(drive_letter, XTVFS_DISK_REGION_VFAT_ONE, file_name, 0,
										&file_start, &Regionsize, &next_chunk_start_cluster);
		CU_ASSERT_FATAL(status == XSTATUS_OK); 
		/* should also be cluster aligned */
		res = (RegionStartAddress-file_start)%DATA_CLUSTER_SIZE_BY_SECTORS;
		CU_ASSERT(res == 0);
		ret_res |= res;
	}
	return ret_res;
}



XTVFSSTATUS TSTAUX_check_data_partition_size_is_correct(char * pdriveletter, char *pDeviceName, int is_4k_drive)
{	
	XSECTOR part_size, startLba, stream_start;
	XTVFSSTATUS 		status = XTVFS_ERROR, ret_res  = XTVFS_ERROR;
	unsigned long expected_ratio, ratio;
	char full_part_name[5];

	strcpy(full_part_name,pdriveletter);
	strcat(full_part_name,"\\");
	status = TSTAUX_check_partition_format(full_part_name, pDeviceName, is_4k_drive);
	CU_ASSERT(XTVFS_SUCCEED == status);
	stream_start = get_partition_start_from_XTVFS(pdriveletter);
	part_size = get_partition_size_from_XTVFS(pdriveletter);

	ratio = (unsigned long)(part_size/stream_start);
	
	/* now check results */
	if (part_size < 2147483648U) {
		expected_ratio = 49;
	}
	else if ( (2930271120U == part_size && !is_4k_drive) 
        /*    &&	(0 == add_const_data_par_sectors) 
		&&	(715346 == plpart_data->firstclblock) 
		&&	(64 == plpart_data->secpalloc)
		&&  (!phpart->isFourKLayout)  */) { 
		expected_ratio = 187;
		printf("Special case this is the 1.5 TB disk from Orchid\n");
	}
	else
	{
		/* In disks <= 2TB (fit in 32 bit variable).
		 *	 2TB: Data partition = 0.54% (ratio = 10000/54)
		 * In disks > 2TB:
		 * 	 3-4TB:  Data partition = 0.36% (ratio = 10000/36)
		 * 	 4TB and above: Data partition = 0.27% (ratio = 10000/27)
		 * 	 Note: Disks are usually whole numbers (2,3,4TB etc)
		 */
		/*In huge disks > 2TB*/
		if (part_size > ULONG_MAX )
		{
			if ((part_size < DISK_SIZE_4_TB))
			{
				printf("Disk size > 2TB and < 4TB \n");
				expected_ratio = 277;
			}
			else
			{
				printf("Disk size > 4TB\n");
				expected_ratio = 370;
			}
		}
		else
		{
			printf("Disk size > 1TB and <= 2B\n");
			expected_ratio = 185;
		}
	}

	if (ratio != expected_ratio) {
		printf("error: expected_ratio=%lu, part_size="XSECTOR_FORMAT_STRING", stream_start="XSECTOR_FORMAT_STRING", ratio=%lu\n",expected_ratio, part_size, stream_start, ratio);
		printf("error: startLba="XSECTOR_FORMAT_STRING",\n",startLba);
	}
	else {
		printf("part_size="XSECTOR_FORMAT_STRING", stream_start="XSECTOR_FORMAT_STRING", ratio=%lu\n",part_size, stream_start, ratio);
		ret_res = 0;
	}
	CU_ASSERT(ratio == expected_ratio);
	ret_res |= status;
	
	return ret_res;
}
/**  @brief Get partition size in sectors
		
	@param[in] pdriveletter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @return unsigned long return partition size in sectors
*/
static XSECTOR get_partition_size_from_XTVFS(char * pdriveletter)
{
	int ppartno;

	CU_ASSERT_FATAL(NULL != pc_parseppart( &ppartno, pdriveletter, ILLEGAL_CONTEXT));

	return (pc_getpprt(ppartno,FALSE)->numsecs );

}

/**  @brief Get partition size in sectors
		
	@param[in] pdriveletter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @return unsigned long return partition size in sectors
*/
static XSECTOR get_partition_start_from_XTVFS(char * pdriveletter)
{
	int ppartno;

	LPARTITION *plpart_stream ; 
	
	CU_ASSERT_FATAL(NULL != pc_parseppart( &ppartno, pdriveletter, ILLEGAL_CONTEXT)); 

	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	XDEBUG_ASSERT(NULL != plpart_stream); 

	return (plpart_stream->firstclblock);

}

static XTVFSSTATUS create_stream_file(char * full_file_name)
{
	char drive_letter[] ="A:";
	int writeHandle;
	XI64 numbytes; 	
	LBA lba = 0;
	XTVFSSTATUS status = XTVFS_ERROR;
	XI64SetLong(&numbytes, 0, 2*3008*512);
	status = XTVFS_Open(full_file_name,  XFS_MODE_VFS | XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &writeHandle);
	CU_ASSERT_FATAL(status == XSTATUS_OK); 
	status = XTVFS_GetFreeContiguousBlocks(writeHandle, &numbytes, &lba, 0);
	CU_ASSERT_FATAL(status == XSTATUS_OK); 
	status = XTVFS_Close(writeHandle);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	drive_letter[0] = full_file_name[0];
	WaitFreeSpaceTaskEnd(drive_letter);
	return status;
}
