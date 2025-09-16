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


#ifndef _DEVICE_ACCESS_TEST_SUPPORT_H_
#define _DEVICE_ACCESS_TEST_SUPPORT_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvfsapi.h"
#include "xtvfs_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*! @brief return status values for this API */
typedef enum _DATS_STATUS
{
	DATS_STATUS_OK = 0,
	DATS_STATUS_ERROR,
	DATS_STATUS_BAD_DEVICE_NAME,
	DATS_STATUS_CANT_OPEN_DEVICE,
	DATS_STATUS_CANT_MOUNT_DEVICE,
	DATS_STATUS_INVALID_INPUT,
	DATS_STATUS_INVALID_DEVICE_HANDLE,
	DATS_STATUS_MOUNT_IS_REQUIRED,
	DATS_STATUS_PATH_IS_NOT_A_DIRECTORY,
	DATS_STATUS_PATH_NOT_EXISTS,
	DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA,
	DATS_STATUS_FAIL_TO_CREARTE_BAD_SECTOR,
	DATS_STATUS_FAIL_TO_SCAN_AREA,
	DATS_STATUS_FAILS_TO_WRITE_ZERO,
	DATS_STATUS_FAILS_TO_MAP_LBA,
	DATS_STATUS_MISSING_LOW_LEVEL_SUPPORT,	
	DATS_STATUS_CANT_OPEN_FILE,
	DATS_STATUS_CANT_WRITE_FILE, 
	DATS_STATUS_CANT_READ_FILE,
	DATS_STATUS_CANT_CLOSE_FILE,	
	DATS_STATUS_PATH_EXISTS,
} DATS_STATUS;

/*! 
	@brief used to identify the case where the number of sectors is not 
	relevant (or to the maximum) 
*/
#define DATS_MAX_SECTORS (0xffffffffUL)

#define MAX_DATS_ERROR_STRING 100
#define MAX_RECURSION_LEVEL 8

/*! @brief handle for a device ready for use */
typedef unsigned long DEVICE_HANDLE;
/*! @brief invalid handle (means sdevice cannot be accessed) */
#define INVALID_DEVICE_HANDLE (0)

/*! @brief allowed length of device name (including NULL termination) */
#define MAX_DEVICE_NAME_BUFFER (20)

/*! @brief types of mount operation to be done by DATS_DEVICE_Prepare. */
typedef enum _DATS_MOUNT_TYPE {
	E_DATS_MOUNT_TYPE_UNDEF = 0,  
	E_DATS_MOUNT_TYPE_NONE,  /* used in case the area type is DEV */
	E_DATS_MOUNT_TYPE_LITE, /* mount withount recovery (there is no write to the disk!!!!) 
					           if area type is not DEV, it minimally requires lite mount */
	E_DATS_MOUNT_TYPE_NORMAL, /* regular XTVFS_Mount with recovery */
} DATS_MOUNT_TYPE;

/*! @brief types of operations to perform in DATS_OperateOnChunk. */
typedef enum _DATS_CHUNK_OPERATE {
	E_DATS_CHUNK_OPERATE_UNDEF = 0,  
	E_DATS_CHUNK_OPERATE_WIPE, /* set with zeros the requested region */
	E_DATS_CHUNK_OPERATE_MAPREGION, /* map region to its LBAs */
} DATS_CHUNK_OPERATE;


/*! 
	@brief An area in a device. The area is logical and may be contiguous or not 
	according to the area type. 
*/
typedef struct _DATS_AREA
{
	XTVFS_DISK_REGION_TYPE		area_type;
	char			path_name[EMAXPATH]; /* relevant only if area_type is XTVFS_DISK_REGION_PATH.
										    The path name should begin with '\' */
} DATS_AREA;

typedef struct _DATS_FILE_INFO
{
	char*			full_name; 
	int				is_stream;
} DATS_FILE_INFO;



/* @brief A region within an area */
typedef struct _DATS_REGION
{
	DATS_AREA		area;
	unsigned long	offset;			/* Offset in sectors from the beginning of the area */
	unsigned long	num_sectors;	/* Number of sectors in the region. DATS_MAX_SECTORS 
									   stands for "from offset until end of area" */
} DATS_REGION;

/** @brief  Callback function used in DatsEnumerateAreaChunks.
		    Execute the operation for a successive chunk on the disk 
		    and return true if need to continue the chunk enumeration.
		    
	@param[in] lba - first lba in chunk
	@param[in] count - number of blocks in chunk
	@param[in] is_last - is this the last chunk in the area
	@param[in] private - data that was passed to the EnumerateAreaChunks 
						 together with this function. 
      @param[out] is_more_chunk_needed 
*/
typedef DATS_STATUS (*area_chunk_cb)(LBA lba, unsigned long count, int is_last, 
									   void *private, int* is_more_chunk_needed);

/*^^^^^^^^^^^^ report callback start ^^^^^^^^^^^^*/

/**  @brief Callback for creation of bad sector.

      @param[in] lba - sector in disk in which bad sector was created. 
      @param[in] area_offset - sector offset in area in which bad sector was created. 
      @param[in] private_data - private data passed with the callback
*/
typedef void (*bad_sector_created_cb)(LBA lba, unsigned long area_offset, 
										   void *private_data);

/** @brief Callback for bad sector found

	@param[in] lba the lba of the found bad sector
	@param[in] p_area the area in which the bad sector is found
	@param[in] area_offset sector offset in area in which bad sector was found. 
	@param[in] is_read_verify indicate if scan was performed by read verify or regular read
	                                    note: if we use regular read and the read failed we assume(!!!) 
                                            it becuase of bad sector. the bad sector in this case will be 
                                            in address <= lba (first param). 
	@param[in] private private data for the callback
*/
typedef void (*bad_sector_found_cb)(LBA lba, DATS_AREA *p_area,unsigned long area_offset, 
										int is_read_verify, void *private); 

/** @brief Callback for slow chunk was found

	@param[in] handle the handle of the scanned device
	@param[in] lba the absolute lba of the found bad sector
	@param[in] chunk_size the number of blocks in the slow chunk
	@param[in] private private data for the callback
*/
typedef void (*slow_chunk_found_cb)(LBA lba, int chunk_size, void *private); 

/** @brief Callback for progress status.

	@param[in] lba the lba to be scanned 
	@param[in] percent_left how many sector are left for the scan (in percent)
	@param[in] private private data for the callback
*/
typedef void (*progress_cb)(LBA lba, int percent_left, void *private); 

/** @brief Callback for the next file that was found

	@param[in] filename the file name 
	@param[in] fsize    file size in bytes 
	@param[in] is_dir   indicate if the file is directory 
	@param[in] private  private data of the ls files process
*/
typedef void (*file_cb)(char *filename, XI64* fsize, int is_dir, void *private); 


/**  @brief Callback for contiguous chunk. 
                used in wipe and scan report-only operations.

      @param[in] start_lba - the start sector on the disk. 
      @param[in] area_offset - the start sector offset in area. 
      @param[in] count - size of the chunk. 
      @param[in] private_data - private data passed with the callback
*/
typedef void (*chunk_cb)(LBA start_lba, unsigned long area_offset, unsigned long count,
						  void *private);

/*^^^^^^^^^^^^ report callback end ^^^^^^^^^^^^*/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/**  @brief Prepare a device for access.  
      @param[in] device_name - system name of device (e.g. /dev/sda). 
      @param[in] area_type - e.g. DEV, PART,PATH. 
      @param[in] mount_type - the mount operation to be done
      @param[out] p_handle - handle to the ready device

  @return 
	- DATS_STATUS_OK - function succeeded and device is ready for use.
	- DATS_STATUS_ERROR - any failure
*/
	DATS_STATUS DATS_DevicePrepare(char *device_name, XTVFS_DISK_REGION_TYPE area_type, 
										  DATS_MOUNT_TYPE mount_type, 
										  DEVICE_HANDLE *p_handle);


/**  @brief Release a device handle.  
      @param[in] handle - device to release

  @return 
	- DATS_STATUS_OK - function succeeded.
	- DATS_STATUS_ERROR - no such handle.

*/
DATS_STATUS DATS_DeviceRelease(DEVICE_HANDLE handle);

/**  @brief Print the disk attributes
@param[in] handle - device handle 

@return 	- DATS_STATUS_OK - function succeeded.
		- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_PrintIdentInfo(DEVICE_HANDLE handle);


/**  @brief Get area size
      @param[in] handle - device handle where area is located
	  @param[in] p_area - area to check
	  @param[out] p_size - size of area in blocks

  @return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
	
*/
DATS_STATUS DATS_GetAreaSizeInSec(DEVICE_HANDLE handle, DATS_AREA *p_area, 
							 unsigned long *p_size);


/**  @brief Create bad sectors in a region.
      @param[in] handle - device handle
	  @param[in] p_region - region in which to make bad sector
	  @param[in] percentage - number between 0 and 100. If not 0, create how_many 
				 bad sectors starting from the position calculated as follows:
				 Define "sectors" as the number of sectors in the region
				 (identical to num_sectors except if num_sectors equals DATS_MAX_SECTORS).
				 The position is calculated as offset+(sectors*percentage)/100
				 Within a file this is calculated logically.
	  @param[in] interval - number between 0 and the number of sectors in the region. 
				 bad sectors will be created starting at region start offset and then at
				 the given interval+1 up to the end of the region.
				 in case the interval is zero the creation of bad sector will be contiguous.
	  @param[in] how_many - maximum number of sectors to create. DATS_MAX_SECTORS 
				 indicates no limit. 
	  @param[in] report_only - 1 means perform all activities (including calling callback)
	             except for actually creation the bad sector. 
  	  @param[in] cb - callback to be called for each creation of bad sector
	  @param[in] private_data - data to be passed to the callback. 

	  NOTE: percentage and interval are mutually exclusive. I.e. at least one must equal 0. 

	  Set the input in DATS_BAD_SECTOR_SESSION structure

  @return
	- DATS_STATUS_OK - function succeeded.
	- DATS_STATUS_ERROR - any failure

*/ 
DATS_STATUS DATS_BadSectorCreate(DEVICE_HANDLE handle, DATS_REGION *p_region, 
									  unsigned long percentage, unsigned long interval, 
									  unsigned long how_many, int report_only, 
									  bad_sector_created_cb cb, void *private_data);

/** @brief Scans a region for bad sectors. Also reports about slow chunks
	
	@param[in] handle					the device handle of the device to scan
	@param[in] p_region 				the region to scan
	@param[in] cb_bad_sector_found 	callback when a bad sector is found 
	@param[in] cb_slow_chunk_found 	callback on a slow chunk that was found
	@param[in] cb_progress 			callback on the progress of the scan 
	@param[in] should_fix indicate		if the scan should also fix bad sectors by writing zero 
	@param[in] should_map_part 		in case we scan partition area, indicate if the scan should 
							 		also map bad sectors to its specific area in the partition.
			   			       		note: for other area type (not DEV) the bad sector already 
                                    			               mapped to it area. 
	@param[in] private_data 			private data for the callbacks
*/

DATS_STATUS DATS_ScanRegionForBadSectors(DEVICE_HANDLE handle, DATS_REGION *p_region, 
										 bad_sector_found_cb cb_bad_sector_found, 
										 slow_chunk_found_cb cb_slow_chunk_found, 
										 progress_cb cb_progress, int should_fix, 
										 int should_map_part, void* private_data);  

/**  @brief Display all files under a specific dir_path (not recursive)
@param[in] handle - device handle where area is located
@param[in] dir_path - the dir to display it's files
@param[in] cb_file - callback for each file
@param[in] private_data private data for the callbacks

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_GetFilesIndir(DEVICE_HANDLE handle, char *dir_path, int isRecursive,
									file_cb cb_file, void* private);

/**  @brief return the error string of dats status 
@param[in] status - dats status is
@param[out] error_string - the string error

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_GetErrorString(DATS_STATUS	status, char *error_string);


/**  @brief set dats Verbose option. 
                any dats opertion can optionally display more information if verbose is set.
                
@param[in] verbose - indicate if dats oepration prints should be verbose. 0 -no, else yes.

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_SetVerbose(int verbose);


/** @brief map LBA to its spesific region
	
	@param[in] handle the device handle of the device to scan
	@param[in] lba the lba to map
	@param[out] area where the lba is mapped to
	@param[out] area_offset  where the lba is mapped to
*/
DATS_STATUS DATS_MapLbaToRegion(DEVICE_HANDLE handle,  LBA lba, 
							   DATS_AREA* area, unsigned long * area_offset);

/** @brief preform operation according to operation param
      (map region to LBAs / wipe region)

	@param[in] handle the device handle of the device to scan
	@param[in] region for the operation
	@param[in] cb_chunk - callback for contiguous area
    @param[in] operation to preform (see DATS_CHUNK_OPERATE)
	@param[in] private_data private data for the callback
*/
DATS_STATUS DATS_OperateOnChunk(DEVICE_HANDLE handle, DATS_REGION *p_region,
								   		 chunk_cb cb_chunk, DATS_CHUNK_OPERATE operation, 
								   		 void *private_data);

/**  @brief Change disk power state
@param[in] handle - device handle where area is located
@param[in] power_state to change to

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_SpinDown(DEVICE_HANDLE handle, XTV_POWER_STATE power_state);

/**  @brief Print the free space in the partiton (indicator for disk fragmentation)
@param[in] handle - device handle 

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_PrintFreeSpace(DEVICE_HANDLE handle);


/**  @brief copy file. 
	 ### this API is not completed and should be tested ###
@param[in] handle 			- device handle 
@param[in] p_region_source 	- the source file to copy
@param[in] p_region_target	 	- the target file to copy to

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
*/
DATS_STATUS DATS_Copy(DEVICE_HANDLE handle, int isRecursive, DATS_REGION *p_region_source, 
                               DATS_REGION *p_area_target);
DATS_STATUS DATS_CopyDir(DEVICE_HANDLE handle, DATS_REGION *p_region_source, 
				    DATS_REGION *p_region_target);
DATS_STATUS DATS_MakeDir(DEVICE_HANDLE handle, DATS_REGION *p_region_source);

DATS_STATUS DATS_RemoveDir(DEVICE_HANDLE handle, DATS_REGION *p_region_source);

/*******not supported*******/

/**  @brief Analyze all files under specific directory.
@param[in] handle - device handle where area is located
@param[in] p_area - area to check
@param[in] isRecursive - perform the check recursively on sub-directory.
@param[in] file_cb - callback for each file
@param[in] private_data private data for the callbacks

the verbose flag was moved by calling to DatsSetVerbose.

@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure
			
*/
DATS_STATUS DATS_ListFilesInPath(DEVICE_HANDLE handle,DATS_REGION *p_area,
								 int isRecursive,file_cb cb_file,void* private);



#endif  /* _DEVICE_ACCESS_TEST_SUPPORT_H_ */
