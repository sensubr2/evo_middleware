/*****************************************************************************\
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Coding standards H file template
\*****************************************************************************/


#ifndef _XTVFS_INTERNAL_TEST_SUPPORT_H_
#define _XTVFS_INTERNAL_TEST_SUPPORT_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "multiple_storage_device.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _CORRUPT_PARAM
{
	FCLUSTER = 0,
	FNAME,
	RESAREA
} CORRUPT_PARAM;

typedef enum _FCLUSTER_TYPE
{
	ZERO = 0,
	FREE,
	OUT_OF_LIMIT
} FCLUSTER_TYPE;

typedef enum _ALLOCATION_ORDER
{
	RANDOM = 0,
	INCREASE,
	DECREASE
} ALLOCATION_ORDER;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**
	@brief returns a the size and start cluster of a contiguous chunk inside a region.

	@param[in] drive_letter - the partition on which the region lies.
	@param[in] regionType - the type of the region (boot sector, FAT, root directory, path, etc.)
	@param[in] chunk_start_cluster - if non zero, it is the cluster from which to start finding the contiguous chunk. if zero, 
										the contiguous chunk will be found from the start of the region.
	@param[out] pRegionStartLba - the lba of the first sector in the region
	@param[out] pRegionsize - the region size of the contiguous chunk
	@param[out] next_chunk_start_cluster - the cluster of the next contiguous chunk in the region. If there is no next chunk, returns zero.
*/
XTVFSSTATUS XITS_GetContiguousPartitionRegionRange(char *drive_letter, XTVFS_DISK_REGION_TYPE regionType,
												   char * path, unsigned long chunk_start_cluster, 
												   XSECTOR * pRegionStartLba,
												   XSECTOR * pRegionsize, unsigned long * next_chunk_start_cluster);

/**
	@brief do corruption in dir entry.

	@param[in] drive_letter -  the partition on which the region lies. used to get data partiton of the file/dir.
	@param[in] path -            path of the file/dir to which it entry will be corrupted.
	@param[in] corrupt_ param - the parameter to be corrupted.
	@param[in] fcluster_type - if corrupt_type is FCLUSTER - the type of corruption to set in fcluster
					
	@return #XTVFSSTATUS

*/
XTVFSSTATUS XITS_SetCorruptionInEntry(char *drive_letter, char *path, CORRUPT_PARAM corrupt_param,  FCLUSTER_TYPE fcluster_type ) ;

/**
	@brief add corrupted entry in dir to it first block. 
	         if the first block is full, new entry will not be added

	@param[in] dir_path - path of the dir to which corrupted entry will be added in the first block.
	                              

	@return #XTVFSSTATUS

*/
XTVFSSTATUS XITS_AddCorruptedEntryInDir(char *dir_path) ;


/**  @brief Waits for the free space mechanism to free all clusters and then calls XTVFS_GetFreeSpace.

			The purpose of this function is to allow tests to get exact free space right after deleting files,
			without falling into the pitfall of single clusters causing the returned value to be inaccurate.

	@param[in] pPartPath Partition name
	@param[out] diskInfo Free space information
      
	@return #XTVFSSTATUS

*/ 
XTVFSSTATUS XITS_WaitFreeSpaceCompletionAndGetFreeSpace(char* PpartStr, XTVFSSpaceInfo *ppartInfo );

/** 
	@brief Fills and fragment a given partition.  The partition is filled and then 
	fragmented from the start position (given in percent of the partition that is filled)
	to the end of the partition. The density of the fragmented part is configurable
	based on the how much should be filled in the fragmented part. 

	*** The partition is NOT formatted ***
	*** It is assumed that the fragmented part is formatted ***
	*** It is highly recommended to format the partition before calling this function ***
	
	Fragmentation depends on the percentFilledInFragPart paramter.
	The common is 33 which means that for every 3 clusters 1 is allocated and 2 are free.

	For example, if start is 70 and end is 100 and the HDD is 1000MB.

	If the disk is formatted then 0-700MB are filled and 700MB - 1000MB are fragmented.
	So between 700MB and 1000MB, 100MB are allocated and 200 are free.

	If the disk is already filled between 0 - 500MB then 500-850MB are filled and
	850MB - 1000MB are fragmented.

	@param[in] PpartPath the partition that needs to be fragmented e.g. A:
	@param[in] percentFilled the percent of the free space to be filled from the
			    beginning of the partition.
	@param[in] percentFilledInFragPart the percent to be filled of the fragmented part
	@param[in] allocOrder the order of free list after the fragmentaiton is complete
	@return XTVFS_SUCCEED if and only if the operation was successful
*/
XTVFSSTATUS XITS_FillFragPartition(char *PpartPath, 
									 int percentFilled, 
									 int percentFilledInFragPart, 
									 ALLOCATION_ORDER allocOrder);


/**
	@brief returns a the size and start cluster of a contiguous chunk inside a region.

	@param[in] drive_letter - the partition on which the region lies.
	@param[in] path - path to file

	@param[out] pStartCluster - the first cluster of the file
	@param[out] pStartLba - the lba of the first sector in the region

	@return #XTVFSSTATUS
*/
XTVFSSTATUS XITS_GetFirstCluster_and_FirstLba(char *drive_letter, char * path, unsigned long *pStartCluster,
			XSECTOR *pStartLba);

/**
	@brief Sets the status of ATA support blocking. This is testing feature that allow to block disk ATA commands support,
	thus emulating lack of ATA support by drivers.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@param[in] enable if set disable ATA pass through support. 
*/
XTVFSSTATUS XITS_block_ATA_support(char* pDevName, int enable);

/**
	@brief Get the status of ATA support.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"

	@return int set if ATA pass through is supportted.
*/
int XITS_is_ATA_support_blocked(char* pDevName);

/**
	@brief Sets the value of emulated sector per track.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
*/
XTVFSSTATUS XITS_set_spt_to_63(char* pDevName);

/**
	@brief Sets the value of emulated sector per track.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
*/
XTVFSSTATUS XITS_set_spt_to_64(char* pDevName);

/**
	@brief Get value of enulated boot sector location.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"

	@return int value of boot sector location
*/
int XITS_get_boot_sector_address(char* pDevName);

/**
	@brief Sets the status of O_DIRECT FORCING. If enable it will all read/write operation in hdlinux.c to be O_DIRECT.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@param[in] enable If enable it will all read/write operation in hdlinux.c to be O_DIRECT. 
*/
XTVFSSTATUS XITS_Set_force_O_DIRECT(char* pDevName, int enable);

/**
	@brief Get value of O_DIRECT forcing
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"

	@return int value of O_DIRECT forcing status
*/
int XITS_Get_force_O_DIRECT(char* pDevName);


int XITS_Set_Total_LBA_emulation(char* pDevName, XSECTOR totalLba);
int XITS_Reset_Total_LBA_emulation(char* pDevName);
XSECTOR XITS_Get_emulated_Total_LBA(char* pDevName);
int XITS_get_device_index_by_name(char* pDevName);

/** @brief Checks if the given drive letter is in use.

	@param[in] drive_letter  the driver letter to check

	@return TRUE if the drive letter is already used, FALSE otherwise
*/
int XITS_IsDriveLetterNotInUse(char * drive_letter); 

/** @brief Checks if the device is already mounted
		
	@param[in] drive letter of the device to check

	@return TRUE if the device is mounted, FALSE otherwise
*/

int XITS_IsDeviceMounted(char * drive_letter); 

/** @brief returns the device letter that is attached to the given device name

	@param[in] device_name device name
	@param[out] drive_letter the drive letter attached to the given device name

	@return #XTVFSSTATUS
*/
XTVFSSTATUS  XITS_GetDriveLetterForDeviceName(char * device_name, char * drive_letter); 

/** @brief Mounts the partition. It does not perform any recovery operations, only the minimal 
			set of operations to calculate the layout of the partition. 
			during the Lite Mount, no data is written to the disk - this means that no bad sector recovery is 
			performed.

	@param[in] PpartPath the drive letter of the partition to mount. 
*/

XTVFSSTATUS XITS_MountLite(char *PpartPath); 

/** @brief UnMounts the partition after XITS_MountLite operation iswas call

	@param[in] PpartPath the drive letter of the partition to mount. 
	@param[in] b_DiskExtracted Indicate whether the disk was phusically extracted.

*/

XTVFSSTATUS XITS_UnMountLite(char *PpartPath,int b_DiskExtracted); 

/** @brief Creates a bad sector at the given address

	@param[in] msdDevId Device id
	@param[in] lba address of the sector

*/

XSTATUS XITS_CreateBadSector(MSD_DEVICE_ID msdDevId, XSECTOR	lba);

/** @brief Check if there is  a bad sector at the given address
	
		@param[in] msdDevId Device id
		@param[in] lba address of the sector
	
*/

XSTATUS XITS_ReadVerifyBadSector(MSD_DEVICE_ID msdDevId, XSECTOR	lba);

/** @brief Get start lba of the requested region

	@param[in] drive_letter drive letter
	@param[in] regionType Type of region

*/

XSECTOR XITS_GetStart(char* drive_letter, XTVFS_DISK_REGION_TYPE regionType);

#endif  /* _XTVFS_INTERNAL_TEST_SUPPORT_H_ */
