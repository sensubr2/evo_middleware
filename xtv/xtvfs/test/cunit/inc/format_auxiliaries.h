
/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for test auxiliaries. Test auxiliaries are functions
  intended to be used by test software on top of XTVFS APIs. 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_test_support.h $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 17/12/2008 17:43 $   
  
\*****************************************************************************/

#ifndef H_FORMAT_AUXILIARIES
#define H_FORMAT_AUXILIARIES

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvdisk.h"
#include "multiple_storage_device.h"
#include "xtvdisk.h"

/**********************************************\
DEFINITIONS
\**********************************************/
#define DATA_CLUSTER_SIZE_BY_SECTORS (ROOT_CLUSTER_SIZE)
#define NUM_OF_IMPORTANT_SECTORS 4
#define INDEX_FROM_DEV_ID(deviceId) (deviceId)
/* definitiona used as input parameters by TSTAUX_Rebind_format_by_config() */
#define WITH_NO_FORMAT   0
#define WITH_FORMAT 1
/* definitions for internal usage of Format functionality */
#define LAYOUT_512 0
#define LAYOUT_4K 1
#define LAYOUT_CLUSTER 2
#define LAYOUT_PART 4
#define LAYOUT_NO_FORMAT 8
#define LAYOUT_512_P	(LAYOUT_512 | LAYOUT_PART)
#define LAYOUT_4K_P		(LAYOUT_4K  | LAYOUT_PART)
#define LAYOUT_3TB		(LAYOUT_4K  | LAYOUT_PART | LAYOUT_CLUSTER)


/* array with locations of "important sectors" */
#define BOOT_SECTOR_INDEX 0
#define FSINFO_INDEX 1
#define ROOT_COPY_START_INDEX 2
#define ADD_INFO_INDEX 3

/**********************************************\
VARIABLES
\**********************************************/


/**********************************************\
Function Prototypes
\**********************************************/



/**  @brief Check the format layout
	Checks:
		Alignment size
		Boor sector at the correct sector location (63 or 64)
		Compare content of original and backup of:
			Boot sector
			FSInfo
			ROOT DIR start address sector
			Additiona info sector
		For 4k layout verify that sectors 80-83, 85-87 are not used (contains zeros)
		For 4k layout verify that various regions start at aligned location (check_data_start_is_aligned)
		
	@param[in] drive_letter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] deviceId The corresponding device ID
      @param[in] is_4k_layout flag indicating if the check is for 4k or 512 format layout

      @return int set if error occured
*/
XTVFSSTATUS TSTAUX_check_partition_format(char *pDeviceLetter, char *pDeviceName, int is_4k_layout);




/**  @brief Check the format layout
	Checks that partition size is less than disk size - partition start for old layout and disk size - partition start for new layout.
	The reson that old format partition size is smaller is due to the fact that partition size is rounded down to be multuple of cylinders x number of heads. 
	This test should not be used if the drive_letter is representing a partition (i.e. partition based).
		
	@param[in] drive_letter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] deviceId The corresponding device ID
      @param[in] is_4k_layout flag indicating if the check is for 4k or 512 format layout

      @return int set if error occured
*/
int TSTAUX_check_partition_size(char *drive_letter,  char *pDeviceName, int is_4k_layout);


/**  @brief Write sectors with zeros
	If mount pass, verify that the bad sector was correctted.
		
      @param[in] deviceId The corresponding device ID
      @param[in] lba where to write. The address is absolute.
      @param[in] count how many sectors to write

      @return int set if error occured
*/
int TSTAUX_wipe_sectors(char *pDeviceName, XSECTOR lba, int count);

/**  @brief wipe specific bytes in specific sectors
		
      @param[in] pDeviceLetter The device Letter
      @param[in] blockno The block number of the specific sector (partition relative)
      @param[in] byte_offset The offset in the sector
      @param[in] byte_count The number of bytes to wipe in teh sector

      @return int XTVFS_SUCCESS, or erro if faile to read o write
*/
int TSTAUX_wipe_bytes_in_sector(char *pDeviceName, BLOCKT blockno, int byte_offset, int byte_count);

/**  @brief UnMount and Format drive usng XTVFS_FormatEx
		
	@param[in] pDriveLetter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] format_spec flag indicating if the check is for 4k or 512 format layout

      @return int set if error occured
*/


int TSTAUX_unMount_formatEx(char *pDriveLetter, int format_spec);

/**  @brief Format drive usng XTVFS_FormatEx
		
	@param[in] pDriveLetter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @param[in] format_4k flag indicating if the check is for 4k or 512 format layout

      @return int set if error occured
*/
int TSTAUX_formatEx(char *pDriveLetter, int format_spec);

/**  @brief Get sectors per track from XTVFS information
		
	@param[in] pDriveLetter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
      @return unsigned long return partition size in sectors
*/
unsigned long TSTAUX_get_sec_per_track_from_ppart(char * pDriveLetter);

/**  @brief Bind
		
	@param[in] deviceName - device name i.e. /dev/hda If device name ends with the letter "1" (i.e. partition name) then the bind is done using :Volume as partition"
	@param[in] pDriveLetter - name by which the device is identified. 
				      The name has been set by the XTVFS_Bind call.

      @return int set if error occured
*/
int TSTAUX_bind(char *deviceName, char *pdriveletter);
/**  @brief rebind
		
	@param[in] deviceName - device name i.e. /dev/hda 
	@param[in] pDriveLetter - name by which the device is identified. 
				      The name has been set by the XTVFS_Bind call.

      1. use for external/internal disk
      		       mounted/unmounted disk
      2. doesnt do mount 

      @return int set if error occured
*/
int TSTAUX_rebind(char *deviceName, char *pdriveletter);


/**  @brief Bind and Mount
		
	@param[in] deviceName - device name i.e. /dev/hda If device name ends with the letter "1" (i.e. partition name) then the bind is done using :Volume as partition"
	@param[in] pDriveLetter - name by which the device is identified. 
				      The name has been set by the XTVFS_Bind call.

      @return int set if error occured
*/
int TSTAUX_bind_mount(char *deviceName, char *pDriveLetter);

/**  @brief Check if data partition size is correct		
	 Cacluate the data partition size *(=stream partition start- xtvfs partition start) from stream file parameters:
		get the first cluster of the file and the first lba of stream file
		Calculate the stream partition start by the following equition
		first_lba - (first_cluster - 2)*3008 - xtvfs_partition start
	Then calculate the data partition to xtvfs partition ratio and check is OK

		@param[in] pDriveLetter - letter by which the device is identified. 
						      The letter has been set by the XTVFS_Bind call.
		@param[in] pdevicename -   device name.

      @return int set if not aligned
*/
XTVFSSTATUS TSTAUX_check_data_partition_size_is_correct(char * pDriveLetter, char *pDeviceName, int is_4k_drive);

int TSTAUX_get_physical_sector_size_from_disk(char *pDeviceName);

void TSTAUX_set_boot_sector_location(int dev_index, XSECTOR loc);

XSECTOR TSTAUX_get_boot_sector_location(int dev_index);

void TSTAUX_init_buffers(void);

char * TSTAUX_get_aligned_buf(void);

void TSTAUX_invalidate_Linux_cache(void);

int TSTAUX_get_spt_from_disk(char *pDeviceName);

int TSTAUX_bind_format(char *deviceName, char *pdriveletter, int format_spec);

#endif /* H_FORMAT_AUXILIARIES*/

