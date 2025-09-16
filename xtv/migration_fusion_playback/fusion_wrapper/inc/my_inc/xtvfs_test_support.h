
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for xtvfs_tests_support

  ===========================================================================
  VSS file:    $Workfile: xtvfs_test_support.h $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 17/12/2008 17:43 $   
  
\*****************************************************************************/

/*!
 @defgroup testsupport  XTV - XTVFS test Support functions
*/

#ifndef H_XTVFS_TEST_SUPPORT
#define H_XTVFS_TEST_SUPPORT

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvfsapi.h"
#include "xsector.h"
/**********************************************\
DEFINITIONS
\**********************************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup XTVFS_TEST_ENUM 
*/

/* @{ */

/** XTVFS Disk Region Type*/
typedef enum _XTVFS_DISK_REGION_TYPE {
	XTVFS_DISK_REGION_UNDEF = 0, /*!< @brief  Undefined Region  */
	XTVFS_DISK_REGION_DEVICE,	 /*!< @brief  entire device  */
	XTVFS_DISK_REGION_PARTITION, /*!< @brief  single partition  */
	XTVFS_DISK_REGION_BOOT_SECTOR, /*!< @brief  Boot Sector  */
	XTVFS_DISK_REGION_FSINFO,		/*!< @brief  The boot sector FSinfo sector. holds the partition label */
	XTVFS_DISK_REGION_FSINFO_BACKUP, /*!< @brief  Backup of the FSInfo sector */
	XTVFS_DISK_REGION_ADDITIONAL,	/*!< @brief  Additional info sector */
	XTVFS_DISK_REGION_ADDITIONAL_BACKUP, /*!< @brief  Additional info sector backup */
	XTVFS_DISK_REGION_ROOTDIR_CPY_START, /*!< @brief  The sector in which the first sector of the root dir copy is kept */
	XTVFS_DISK_REGION_ROOTDIR_CPY_START_BACKUP, /*!< @brief  Backup sector fort the sector in which the first sector of the root dir copy is kept */
	XTVFS_DISK_REGION_DFAT_ONE,  /*!< @brief  DFAT1  */
	XTVFS_DISK_REGION_DFAT_TWO,  /*!< @brief  DFAT2  */
	XTVFS_DISK_REGION_VFAT_ONE,  /*!< @brief  VFAT1  */
	XTVFS_DISK_REGION_VFAT_TWO,  /*!< @brief  VFAT2  */
	XTVFS_DISK_REGION_ROOTDIR,   /*!< @brief  Root Directory   */
	XTVFS_DISK_REGION_ROOTDIR_CPY, /*!< @brief  Copy of the root directory   */
	XTVFS_DISK_REGION_PATH,		/*!< @brief  region of a specific path   */
	XTVFS_DISK_REGION_BOOT_SECTOR_BACKUP, /*!< @brief  Backup of Boot Sector */
	XTVFS_DISK_REGION_LAST,       /*!< @brief  Last  */
	XTVFS_DISK_REGION_ADDITIONAL_4K_BACKUP /*!< @brief  Additional info sector backup in 4K drive*/
} XTVFS_DISK_REGION_TYPE;


/** XTVFS platform emulation type */
typedef enum _XTVFS_PLATFORM_EMULATION {
	XTVFS_PLATFORM_EMULATION_UNDEF = 0,	/*!< @brief  Undefined platform  */
	XTVFS_PLATFORM_EMULATION_LEGACY,		/*!< @brief  legacy platform  */
	XTVFS_PLATFORM_EMULATION_MOR,			/*!< @brief  MOR platform  */
	XTVFS_PLATFORM_EMULATION_LAST			/*!< @brief  Last  */
}XTVFS_PLATFORM_EMULATION;
/* @} */
/* end of XTVFS_TEST_ENUM group */


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/*! @addtogroup  testsupport

The section describes functions that special testing functionality.
*/
/* @{ */
/* XTV - XTVFS test Support functions */

	/**
	@brief XTVFS_GetSpecificFreeContiguousBlocks allocates the specified contiguous number of clusters, starting from the 
			specified cluster number in the stream partition. 
			This function may be called several times (with different ranges each time) but only right after calling 
			XTVFS_Format (i.e. before creating any other file or performing any write operation on this file).
			After calling this function (once or several times) the function XTVFS_FinalizeDiskFragmentation must be called.
			
			It is the responsibility of the caller to validate he asks for a free range of 
			clusters. If one of the clusters is not free, the call will fail entirely.

	@param[in] handle the file handle which the clusters be allocated to. 
	@param[in] start_cluster the cluster from which to start the allocation. 
	@param[in] clusters_to_allocate the number of contiguous clusters to allocate. MUST be an even number.
	@param[out] lba the logical block address of the first allocated sector on the disk. 
	@param[out] number_of_allocated_blocks the number of blocks that were allocated. 
	@return XTVFS_SUCCEED iff the requested allocation could be made.
	@return any other value in case of failure.
	@pre A file is open as a VFS (stream) file.
	@pre The disk must be formatted.
	@post The requested number of clusters, at the specified place on the disk will be allocated to the file
			referenced by the given file handle. 
	*/

XTVFSSTATUS XTVFS_GetSpecificFreeContiguousBlocks(xtvfsFile handle, long start_cluster, long clusters_to_allocate,
												  LBA *lba, unsigned long *number_of_allocated_blocks);


/**
	@brief XTVFS_FinalizeDiskFragmentation will finalize the changes that were caused to the disk by  
				XTVFS_GetSpecificFreeContiguousBlocks. It must be called after the calls to XTVFS_GetSpecificFreeContiguousBlocks
				in order for the file system to work correctly. If not called, XTVFS behaviour is unexpected.
	@param[in] PpartPath the partition that needs finalizing
	@return XTVFS_SUCCEED 
*/
XTVFSSTATUS XTVFS_FinalizeDiskFragmentation(char * PpartPath) ;


/**
	@brief Sets an emulation of an "STB" disk, to be a real (physical) disk.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@param[in] span an array of integer, each one is the number of the connected disk. These numbers can be extracted from
			   Windows Disk Management. The emulated disk will be spanned over the given disks. This array must contain at least one number.
			   BEWARE : NOTICE NOT TO GIVE IN THIS ARRAY A DISK YOU ARE USING in your PC !
	@param[in] span_size the size of the span array, corresponds to the number of physical disks that emulates the STB disk. This must be specified.
	@param[in] disk_size_in_sectors this will override the total number of sectors in the disk, and the emulated disk will be
				of the specified size. 0 will emulated the emulated disk as the sum of physical disk sizes. 
	@return XTVFS_SUCCEED if and only if setting the parameters of the disk was successful. 
*/

XTVFSSTATUS XTVFS_SetEmulationRealDisk(char * disk_name, int * span, int span_size, XSECTOR disk_size_in_sectors) ;

/**
	@brief Sets an emulation of an "STB" disk, to be a file disk.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@param[in] file_name The file name of the emulation file disk. If not specified, will use default .
	@param[in] disk_size_in_sectors The emulated size of the disk. This will not be the size of the file disk, but will only be the size by which
				The file system meta data (DFAT VFAT sizes, root directory start sector etc.) will be calculated. 0 wil use a default number
	@param[in] disk_allocated_size The actual size of the file disk. If not specified, will use default.
	@param[in] is_4k indicate if the disk emulated is of 4k bytes per sector type.
	@param[in] is_boot_63 indicate if the disk emulated is of legacy box, where the boot sector is located at LBA 63.
	@param[in] is_ATA indicate in the disk driver emulated emulated ATA pass-through support.
	@return XTVFS_SUCCEED if and only if setting the parameters of the disk was successful. 
*/
XTVFSSTATUS XTVFS_SetEmulationFileDisk( char * disk_name, char * file_name, XSECTOR disk_size_in_sectors,  
					XSECTOR disk_allocated_size, int is_4k, int is_boot_63, int is_ATA); 

/**
	@brief Check if is real disk.
	@param[in] disk_name the name of the disk. The available names are from "/dev/hda/" to "/dev/hdd"
	@return int. 1 for real disk and 0 otherwise. 
*/
int XTVFS_IsRealDisk( char * disk_name); 
	
	
	/**
	@brief Sets an emulation of ATA support.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@return int Set if ATA pass through is supportted. 
*/
int XTVFS_GetEmulationFile_is_ATA_supported( char * disk_name);

/**
	@brief Sets an emulation of an "STB" disk, to be a partition disk.
	@param[in] disk_name the name of the disk to set. The available names are from "/dev/hda/" to "/dev/hdd"
	@param[in] partition_name The name of the partition ("E:","F:". MUST BE specified! otherwise it fails.
	@return XTVFS_SUCCEED if and only if setting the parameters of the disk was successful. 
*/
XTVFSSTATUS XTVFS_SetEmulationPartitionDisk(char * disk_name, char * partition_name, int is_4k); 
/** 
	@brief Sets the platform emulation for device connection. For legacy, connection manager will be called upon
			device connection. For MOR, connection manager is not called upon device connection.

	@param[in] platform the identifier of the correct platform emulation
	@return XTVFS_SUCCEED if and only if the operation was successful
*/

XTVFSSTATUS XTVFS_SetPlatformEmulation(XTVFS_PLATFORM_EMULATION platform) ; 

/* @} */
/* end of testsupport group */

#ifdef __cplusplus
}
#endif

#endif           
