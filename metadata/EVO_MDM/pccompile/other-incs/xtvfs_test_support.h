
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
	XTVFS_DISK_REGION_DFAT_ONE,  /*!< @brief  DFAT1  */
	XTVFS_DISK_REGION_DFAT_TWO,  /*!< @brief  DFAT2  */
	XTVFS_DISK_REGION_VFAT_ONE,  /*!< @brief  VFAT1  */
	XTVFS_DISK_REGION_VFAT_TWO,  /*!< @brief  VFAT2  */
	XTVFS_DISK_REGION_ROOTDIR,   /*!< @brief  Root Directory   */
	XTVFS_DISK_REGION_LAST       /*!< @brief  Last  */

} XTVFS_DISK_REGION_TYPE;

/** XTVFS Disk Standing Type */
typedef enum _XTVFS_DISK_STAND {
	XTVFS_DISK_STAND_UNDEF = 0,
	XTVFS_DISK_STAND_PRIMARY,
	XTVFS_DISK_STAND_SECONDARY,
	XTVFS_DISK_STAND_LAST
} XTVFS_DISK_STAND ; 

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
	@brief Returns the start lba and the size in blocks of the requested region
	@param[in] regionType The type of the requested region
	@param[out] pRegionStartAddress a pointer to an integer representing the start LBA (absolute, not partition based), of the requested region.
	@param[out] pRegionsize a pointer to an int representing the size in blocks of the range. 
	@return XTVFS_SUCCEED 
*/

void GetRegionRange(XTVFS_DISK_REGION_TYPE regionType, unsigned long * pRegionStartAddress, unsigned long * pRegionsize) ; 


/**
	@brief Sets an emulation of an "STB" disk, to be a real (physical) disk.
	@param[in] span an array of integer, each one is the number of the connected disk. These numbers can be extracted from
			   Windows Disk Management. The emulated disk will be spanned over the given disks. This array must contain at least one number.
			   BEWARE : NOTICE NOT TO GIVE IN THIS ARRAY A DISK YOU ARE USING in your PC !
	@param[in] span_size the size of the span array, corresponds to the number of physical disks that emulates the STB disk. This must be specified.
	@param[in] disk_size_in_sectors this will override the total number of sectors in the disk, and the emulated disk will be
				of the specified size. 0 will emulated the emulated disk as the sum of physical disk sizes. 
	@param[in] disk_stand this can be XTVFS_DISK_STAND_PRIMARY or XTVFS_DISK_STAND_SECONDERY. Primary is internal disk, secondery is external.
				This parameter must be specified.
	@param[out] handle the handle to the emulated disk. 
	@return XTVFS_SUCCEED iff setting the parameters of the disk was successful. 
*/

XTVFSSTATUS XTVFS_SetEmulationRealDisk(int * span, int span_size, unsigned long disk_size_in_sectors, XTVFS_DISK_STAND disk_stand, int * handle);

/**
	@brief Sets an emulation of an "STB" disk, to be a file disk.
	@param[in] file_name The file name of the emulation file disk. If not specified, will use default .
	@param[in] disk_size_in_sectors The emulated size of the disk. This will not be the size of the file disk, but will only be the size by which
				The file system meta data (DFAT VFAT sizes, root directory start sector etc.) will be calculated. 0 wil use a default number
	@param[in] disk_allocated_size The actual size of the file disk. If not specified, will use default.
	@param[in] disk_stand this can be XTVFS_DISK_STAND_PRIMARY or XTVFS_DISK_STAND_SECONDERY. Primary is internal disk, secondery is external. 
				This parameter must be specified.
	@param[out] handle the handle to the emulated disk.
	@return XTVFS_SUCCEED iff setting the parameters of the disk was successfull. 
*/
XTVFSSTATUS XTVFS_SetEmulationFileDisk( char * file_name, unsigned long disk_size_in_sectors, XTVFS_DISK_STAND disk_stand , unsigned long disk_allocated_size, int * handle) ;

/**
	@brief Sets an emulation of an "STB" disk, to be a partition disk.
	@param[in] partition_name The name of the partition ("E:","F:". MUST BE specified! otherwise it fails.
	@param[in] disk_stand this can be XTVFS_DISK_STAND_PRIMARY or XTVFS_DISK_STAND_SECONDERY. Primary is internal disk, secondery is external. 
				This parameter must be specified.
	@param[out] handle the handle to the emulated disk.
	@return XTVFS_SUCCEED iff setting the parameters of the disk was successfull. 
*/

XTVFSSTATUS XTVFS_SetEmulationPartitionDisk( char * partition_name, XTVFS_DISK_STAND disk_stand , int * handle) ;


/* @} */
/* end of testsupport group */

#ifdef __cplusplus
}
#endif

#endif           
