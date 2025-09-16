/***************************************************************************** \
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
 \Implementation details: Implementation of functionality defined in device_access_test_support.h

 Using clients:
 - XTVFS utilities
 - Test clients (component tests and external)

 Error handling policy:
 keep quite for things that can go wrong even if client provides good data (e.g., device can't open). 
 A good sign is whether the API has special code for that (e.g. bad device name). 
 Be noisy only when problem looks like a bug (e.g. can't allocate a device).
 Rationalle - This module is used by XTVFS utilities which would like to print accurate and user-meaningful 
 error messages

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
/* project include files */
#include "xtvdisk.h" /* set before sys/types.h and sys/types.h to avoid error in UPC 
						compilation of redefinition of st_atime:  
		                         expected ':', ',', ';', '}' or '__attribute__' before '.' token 
		                         get from xtvdisk.h -->  internalapi.h --> DATESTR	st_atime; 
					*/
/* for posix open  - DATS_Copy */
#include <sys/types.h> 
#include <fcntl.h> 
#include <dirent.h> /* added for DATS_CopyDir, works only for linux */
#include "xtvhd_linux.h"  /* for DATS_SpinDown */
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"
#include "nds_ATA_Wrapper.h"
#include "xtvfs_driver.h"
#include "xtvfs_internal_test_support.h"
#include "xporting.h"
#include "extmanager.h"
#include "device_access_test_support.h"
#include "xsector.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("device_access_test_support.c",XFS)

/* for future use in DATS_Copy */
#define _FILE_OFFSET_BITS   64  /* type off_t will become 64 bit for sure. */
/* _GNU_SOURCE (For supporting writing to large files (>2GB) in Linux ) 
   and  _LARGEFILE64_SOURCE (in order to use the 'lseek64' function) are already defined 
*/

#define DATS_MAX_DEVICES (1)
#define DATS_MAX_BS_SESSIONS (1)
#define DEFAULT_BLOCK_SIZE	(512)
#define DRIVE_LETTER_BUFFER (3)
#define DATS_MAX_SCAN_SIZE (1048576) /* 1024*1024 sectors at max will be 
										scanned in one iteration*/
#define DATS_SCAN_TIME_THRESHOLD (30000) /* time in milliseconds of normal time 
											for scanning a chunk */
#define CHUNK_THRESHOLD_PRINT 24

#define READ_BUF_MAX_SIZE_SEC 512 /* 512 sectors --> 256K */

#define  DISK_2TB_SIZE_SECTORS ((1900000000000ull)/512)  /* disk sizes are expressed by decimal valuses. for 2 TB the exact size is around 2000000000000.
															In oreder to be sure and since the close value is 1.5 TB, we use 1.9 TB */
#define MBR_SIGNATURE_ADDRESS (0x1fe)
#define MBR_SIGNATURE_ADDRESS_BYTE1 (0x55)
#define MBR_SIGNATURE_ADDRESS_BYTE2 (0xAA)
#define MBR_PARTITION_TABLE_START_ADDRESS (0x1be)
#define MBR_PARTITION_TABLE__ENTRY_SIZE (16)
#define MBR_PARTITION_TYPE_PROTECTIVE_GPT (0xee)

/*
   holds information regarding the device. 
   the device can be either containing device (e.g /dev/sda) or a partition (e.g /dev/sda1).
   for partition, the containing device params will be set too.
*/
typedef struct _DATS_DEVICE_INFO
{
	int		is_used;					/* for management inside an array */
	int		is_partition;					/* indicate if the device structure is a partition */
	char		device_name[MAX_DEVICE_NAME_BUFFER];	/* system recognized 
															   name (e.g. /dev/sda1) */
	char		drive_letter[DRIVE_LETTER_BUFFER]; /* relevant for partition device.
													     used in case the device was bound 
													     by DATS. 0 in the first byte indicates 
													     that it was not bound here. */
	MSD_DEVICE_ID	containing_device_msd_dev_id; /* MSD device id of the containing device 
													 (the whole physical device and not a partiton).
													 when performing NAW and IO operations 
													 we access directly to the disk with absolute addresses.
													 therefore we use the msd_dev_id of the whole device
													 and not of a partition.	
												    */
	char		containing_device_drive_letter[DRIVE_LETTER_BUFFER]; 
												/* used in case the containing_device was bound 
												    by DATS. 0 in the first byte indicates 
												    that it was not bound here. 
												  */
	int		containing_device_bound_by_dats; /* indicates if the containing device was bound by DATS*/
	int		bound_by_dats;			/* relevant for partition device.
											    indicates if the device was bound by DATS*/
	int		mount_by_dats;			/* relevant for partition device.
											     indicates if the device was mounted by DATS*/
	DATS_MOUNT_TYPE mount_type;				/* indicates the mount type */
	XSECTOR     	num_blocks;				/* number of blocks in device (in sectors)*/
	int		block_size;				/* size in bytes of block in the device */			
	XSECTOR     	partition_start;		/* offset of first block in the partiton.
											    the offset is relative to the physical device. 
											    Zero for physical device (containing device).*/

}DATS_DEVICE_INFO;

/*** used for create bad sector operation ***/
typedef struct _DATS_BAD_SECTOR_SESSION
{
	int				 is_used;			/* for management inside an array */
    DATS_DEVICE_INFO *p_device;			/* device on which the session operates */
	DATS_REGION		 *p_region;			/* region on which the session operates */
	unsigned long	 interval;			/* Sets the interval (number of blocks _NOT_ to be made bad)
										   between sectors to be made bad. */
	unsigned long	 how_many;			/* maximum number of bad sectors to create in this session. */
	int				 report_only;		/* the session should not actually create bad sectors. 
										   Only report "as-if" created. */ 
    XSECTOR     	 start_offset_in_chunk;	/* The session operates on chunks reported from the 
										    enumeration mechanism. this param represent the offset in 
										    the chunk to make bad. at first it holds the start offset of
										    the region, (so start_offset_in_chunk > chunk size is possible)
										    and it'll decrease till we find the first relevant chunk. 
										    between chunks (which are reported in separate callbacks)
										    this data stores how much is left for an interval to complete. */
    unsigned long	 iterated_sector_counter;  /* number of blocks iterated */
    unsigned long	 bad_sector_counter;   /* number of blocks made bad (or simulated in case of 
										  report-only) in this session. */
    void 			*private_data;	   /* private data for the callbacks */
	bad_sector_created_cb cb_bad_sector_created; /* callback to call for each bad sector created 
										  (or simulated in case of report-only) */
} DATS_BAD_SECTOR_SESSION;

/*** used for scan operation ***/
typedef struct _DATS_SCAN_DATA {
    DATS_DEVICE_INFO 	*p_device;			/* device on which the session operates */
	DATS_REGION			*p_region;			/* region on which the session operates */
	XSECTOR     		region_start_offset ; 
	XSECTOR     		size_left ;			
	int					should_fix ; 
	int					should_map ; 
	void 				*private_data ;		 /* private data for the callbacks */
	bad_sector_found_cb cb_bad_sector_found ;/* operation callbacks */
	slow_chunk_found_cb cb_slow_chunk_found ;
	progress_cb			cb_progress ;
	int					is_read_verify_supported ;
} DATS_SCAN_DATA;


/*** used for wipe / map region operations ***/
typedef struct _DATS_OPERATE_CHUNK {
    DATS_DEVICE_INFO *p_device;			/* device on which the session operates */
	DATS_REGION		 *p_region;			/* region on which the session operates */
    XSECTOR     	 chunk_start_offset;/* param used to find the start offset of the region in a chunk.
    										    at first it holds the start offset of the region.
    										    while chunk is not in the boundary of the region start offset (param > chunk size),
    										    reduce chunk size from param and get next chunk.
    										    when reaching chunk in the boundary, set param with zero so it 
    										    will be ignored (as we find the chunk with the region start offset) */
    XSECTOR     	 size_left; 
	chunk_cb 		 cb_chunk;
	DATS_CHUNK_OPERATE operation;
	void 			 *private_data;
} DATS_OPERATE_CHUNK;


/*** used for maplba/scan operation - when going over a specific area and look for the lba ***/
typedef struct _FIND_REGION_OF_LBA {
	int is_found ; 
	XI64 *xarea_offset ; 
	XI64 *xlba_to_map ; 
} FIND_REGION_OF_LBA;

/*** used for lsfiles - not supported ***/
typedef struct _DATS_EXTENT_ENUMERATION_PARAMS {
	CLUSTERTYPE		first_cluster_start ; 
	CLUSTERTYPE		first_offset_in_clusters ;  
	CLUSTERTYPE		second_cluster_start ; 
	CLUSTERTYPE		second_offset_in_clusters ; 
	CLUSTERTYPE		last_cluster_requested ;
	int				isFirstIteration ; 
} DATS_EXTENT_ENUMERATION_PARAMS ;

/*** holds error string of each status ***/
typedef struct _DATS_ERROR_STRINGS
{
	DATS_STATUS	status;
	char		*string;
} DATS_ERROR_STRINGS;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static DATS_DEVICE_INFO s_device_info_array[DATS_MAX_DEVICES];
static DATS_BAD_SECTOR_SESSION s_bad_sectors_array[DATS_MAX_BS_SESSIONS];
static int s_dats_initialized = 0;
static int s_dats_verbose = 0;

/* 
  holds the error string massage of all xtvfs utils statuses. 
  the error string is up to limit of MAX_DATS_ERROR_STRING
 */
static DATS_ERROR_STRINGS s_dats_error_strings[] = {
	{DATS_STATUS_OK, "operation succeeded"},
	{DATS_STATUS_ERROR, "operation failed"},
	{DATS_STATUS_BAD_DEVICE_NAME, "bad device name"},
	{DATS_STATUS_CANT_OPEN_DEVICE, "can't open device"},
	{DATS_STATUS_CANT_MOUNT_DEVICE, "can't mount device"},
	{DATS_STATUS_MOUNT_IS_REQUIRED, "mount is required"},
	{DATS_STATUS_PATH_IS_NOT_A_DIRECTORY, "path is not a directory"},
	{DATS_STATUS_PATH_NOT_EXISTS, "path not exists"},
	{DATS_STATUS_INVALID_DEVICE_HANDLE, "invalid device handle"},
	{DATS_STATUS_INVALID_INPUT, "invalid input"},
	{DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA, "bad combination of device and area"},
	{DATS_STATUS_FAIL_TO_CREARTE_BAD_SECTOR, "fails in creation of bad sector"},
	{DATS_STATUS_FAIL_TO_SCAN_AREA, "fails in scanning the area"},
	{DATS_STATUS_FAILS_TO_WRITE_ZERO, "fails in writing zero"},
	{DATS_STATUS_FAILS_TO_MAP_LBA, "fails in mapping lba"},
	{DATS_STATUS_MISSING_LOW_LEVEL_SUPPORT, "operation failed due to lack of low level suppot"},
	{DATS_STATUS_CANT_OPEN_FILE, "fails to open file. please check file permissions"},
	{DATS_STATUS_CANT_WRITE_FILE, "fails to write file"},
	{DATS_STATUS_CANT_READ_FILE, "fails to read file"},
	{DATS_STATUS_CANT_CLOSE_FILE, "fails to close file"},
	{DATS_STATUS_PATH_EXISTS, "directory exists already"},
	};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** DATS_DevicePrepare/Release device private functions **/
static void DatsInit(void);
static DATS_DEVICE_INFO * DatsAllocateDevice(char *device_name, DEVICE_HANDLE *p_handle); 
static DATS_STATUS DatsGetMsdDeviceIdForContainingDevice(DATS_DEVICE_INFO *p_device) ;
static DATS_STATUS DatsPartitionBindAndMount(DATS_DEVICE_INFO *p_device);
static DATS_STATUS DatsGetPartitionFirstBlock(MSD_DEVICE_ID msd_dev_id, 
											  int partition_number, 
											  DATS_DEVICE_INFO *p_device);
static void DatsFindUnusedDriveLetter(char *drive_letter);
static int DatsIsSubDevice(char *device_name);
static int DatsIsValidDeviceName(char *device_name);
static void DatsReleaseDevice(DATS_DEVICE_INFO * p_device);

/** enumeration of contiguous chunks of an area **/
static DATS_STATUS DatsEnumerateAreaChunks(DATS_DEVICE_INFO *p_device, DATS_AREA *p_area, 
										   area_chunk_cb operation_cb, void *private);

static DATS_STATUS DatsGetNextChunk(DATS_DEVICE_INFO * p_device, 
									XTVFS_DISK_REGION_TYPE area_type, 
									char* full_path_name, unsigned long chunk_start_cluster, 
									LBA * chunk_start_lba, 
									XSECTOR *chunk_size,
									unsigned long * next_chunk_start_cluster);


/** DATS_GetAreaSizeInSec private functions **/
static DATS_STATUS DatsAreaSizeCb(LBA lba, unsigned long count, int is_last, 
						  void *private, int* is_more_chunk_needed); 

static DATS_STATUS DatsGetDirSize(char* full_path, unsigned long *p_area_size_in_sec);


/** DATS_BadSectorCreate private functions **/
static DATS_STATUS DatsBadSectorCb(LBA lba, unsigned long count, int is_last, 
						   void *private, int* is_more_chunk_needed);
static DATS_BAD_SECTOR_SESSION *DatsAllocateBadSectorSession(void);
static void DatsReleaseBadSectorSession(DATS_BAD_SECTOR_SESSION * p_bs_session);

/** DATS_ScanRegionForBadSectors private functions **/
static DATS_STATUS DatsRegionScanCb(LBA lba, unsigned long count, int is_last, 
							void *private_data, int* is_more_chunk_needed);
static unsigned long DatsGetSizeToScan(unsigned long size_left, unsigned long count); 
static int DatsIsReadVerifySupported(MSD_DEVICE_ID msd_dev_id);
static DATS_STATUS DatsScanStep(MSD_DEVICE_ID msd_device_id, 
								  XI64 *lba_to_start_scan, 
								  unsigned long size_to_scan, 
								  DATS_SCAN_DATA * p_scan_data,
								  unsigned long* current_size_scanned); 
static DATS_STATUS DatsReadVerify(MSD_DEVICE_ID msd_dev_id, int is_read_verify_supported,
							XI64 * lba, unsigned long count, XI64* address_of_bad_sector, 
							int * was_bad_sector_found);

static DATS_STATUS DatsWriteZero(MSD_DEVICE_ID msd_device_id, XI64* xlba, int count); 

/** DATS_MapLbaToRegion private functions **/
static DATS_STATUS DatsFindLbaInAreaCb(LBA lba, unsigned long count ,int is_last,
								 void *private_data, int* is_more_chunk_needed); 
static DATS_STATUS DatsGetAreaAndRelativeLbaForAbsoluteLba(DATS_DEVICE_INFO *p_device, 
													XI64 *xlba, DATS_AREA * area, XI64* xarea_offset); 
static DATS_STATUS DatsfindLbaInFiles(DATS_DEVICE_INFO *p_device, char *dir_path , 
                                          FIND_REGION_OF_LBA* frld , DATS_AREA * area);

/** DATS_OperateOnChunk private functions **/
static DATS_STATUS DatsOperationCb(LBA lba, unsigned long count, int is_last, 
						   void *private, int* is_more_chunk_needed);

/** DATS_PrintFreeSpace private functions **/
static void DatsFatPrintFree(LPARTITION *plpart);

/** DATS_Copy private functions **/
static DATS_STATUS DatsCopyFile(char *driveLetter, DATS_REGION *pSource, DATS_REGION *pTarget);
static int DatsCopyOpen(char *driveLetter, DATS_REGION *pFileRegion, int isSource, int *handle);
static int DatsCopyRead(int handle, XTVFS_DISK_REGION_TYPE regType, char * pBuff, unsigned long numBytes, unsigned long *numBytesRead);
static int DatsCopyWrite(int handle, XTVFS_DISK_REGION_TYPE regType,  char * pBuff, unsigned long numBytes);
static int DatsCopyClose(int handle, XTVFS_DISK_REGION_TYPE regType);
static int DatsCopyIsFile(DATS_REGION *pSource, DATS_REGION *pTarget);


/** general **/
static DATS_DEVICE_INFO * DatsHandleToDevice(DEVICE_HANDLE handle);
static int DatsIsVerbose(void);
static DATS_STATUS DatsCheckAndUpdateRegion(DEVICE_HANDLE handle, DATS_REGION *p_region);
static void DatsGetFullPath(char * path_name, char* drive_letter, char *full_path_name);
static int FileNameIsStream(const char *pname, int len);
static int FileIsExtent(const char *pname, int len);
static DATS_STATUS DATS_GetFilesRecursive(char *in_path, int isRecursive, file_cb cb_file, void* private);


/** lsfiles - not supported yet **/
XSTATUS PrintFAT(DROBJ *p,  unsigned long partition_start);
static XSTATUS HandleEvent(int drivno, unsigned long location, unsigned long count);
static DATS_STATUS DatsListFilesInPath(DATS_DEVICE_INFO *p_device, char * pattern,int isRecursive,
									   file_cb cb_file, void* private); 
XSTATUS ProcessFile(char *fileName, unsigned long partition_start);
static unsigned long GetFsizeRoundedUpToCluster (DROBJ * pobj) ;
static DATS_STATUS DatsAnalizeFile(char *filename, int ppartno) ;
static DATS_STATUS DATS_get_sgdisk_info(DATS_DEVICE_INFO *p_device);
static void add_dir_sep_if_needed(char sep, char *dest, char *src);
static void check_add_dir_sep_if_needed(XTVFS_DISK_REGION_TYPE area_type, char *dest, char *src);
static DATS_STATUS makedir_and_copy(DEVICE_HANDLE handle, DATS_REGION *pRegionSource, DATS_REGION *pRegionTarget,
										int recursion_level, char * lfname, char *dest_name, char * src_name);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************\
\								PUBLIC
\*****************************************************************************/

/*
	
	Prepare the device for access:
	- Init XTVFS and DATS 
	- Allocate DATS_DEVICE_INFO structure under limitation of DATS_MAX_DEVICES
	- Open and mount the device (if wasn't opened/ mounted yet) according to area_type (see below).
	
	There are some ways to open the device:
	A.	As containing device - the whole device (e.g. /dev/sda)
		Enables performing IO and NAW operations (both operations 
		access the disk with absolute addresses).
	B.	As partition - only XTVFS partition (e.g. /dev/sda1)
		Enables accessing to any area in the partition 
		( all area types but DEVICE - see XTVFS_DISK_REGION_TYPE). 
	C.	Both A and B (via two different open)
		Enables also mapping of relative offset at the partition to absolute 
		address on the disk (by reading the disk's partition table).
		
	NOTE: Since DATS is one code base for both FUSION and MOR we can't assume 
	XTVFS is the whole device (correct only for MOR) and refer A and B as the same thing.
	
	Since the basic idea of DATS is to do operation on the device, opening the device 
	as a containing device is necessary in any case (way A). 
	In addition, open the device as partition will be needed only if the operation refers 
	to an area at XTVFS partition (way C).
	Conclusion: 
		# If area_type is DEV, open in A way - only bind the contaning device.
		# If area_type refer XTVFS partition (not DEV), open in C way:
		    1. bind the contaning device
		    2. bind & mount the partition according to DATS_MOUNT_TYPE 

	Mount with XTVFS file system is relevant only if the device was opened 
	as partition (see note above). DATS support two ways of mount:
	A.	Full mount - regular mount which include scanning of all file and recovery 
		in case of bad sector or inconsistency of XTVFS metadata (e.g. file size in FAT and EXTENT). 
		This mount might change the disk content.
	B.	Lite mount - include minimum initialization. Avoid scanning of all file 
		and skip recovery / fixing of data. This mount doesn't change the disk content.

	In case mount of XTVFS partition is needed, the CLI calls DATS_DevicePrepare 
	with mount lite by default. The assumption is that on investigations the user doesn't want to 
	change disk content. If, for any reason, the command requires full mount it must be specified 
	in the command details.
	
	Returns  a handle to the ready device.

	REMARK: It must be called before any execution of DATS operations!!!
*/
DATS_STATUS DATS_DevicePrepare(char *device_name, XTVFS_DISK_REGION_TYPE area_type, 
       								  DATS_MOUNT_TYPE mount_type, 
									  DEVICE_HANDLE *p_handle)
{
	DATS_STATUS		status = DATS_STATUS_ERROR;
	XTVFSSTATUS		xtvfs_status;
	DATS_DEVICE_INFO *p_device = NULL;
	XDEBUG_DEFINE_FUNC(DATS_DevicePrepare);

	/* validate the device name  */
	XERR_CHECK_RAISE(DatsIsValidDeviceName(device_name) , status, DATS_STATUS_BAD_DEVICE_NAME);

	/* if its partition - area is not DEV and mount is required*/
	if (DatsIsSubDevice(device_name)){
		XERR_CHECK_RAISE(area_type != XTVFS_DISK_REGION_DEVICE, status, 
						 DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA);
		XERR_CHECK_RAISE(mount_type != E_DATS_MOUNT_TYPE_NONE, status, 
						 DATS_STATUS_MOUNT_IS_REQUIRED);
	}else{ /* if its device - area is DEV and no mount is required */
		XERR_CHECK_RAISE(area_type == XTVFS_DISK_REGION_DEVICE, status, 
						 DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA);
		XERR_CHECK_RAISE(mount_type == E_DATS_MOUNT_TYPE_NONE, status, 
						 DATS_STATUS_CANT_MOUNT_DEVICE);
	}
	
	/* init DATS and XTVFS if needed */
	DatsInit();
	xtvfs_status =  XTVFS_InitOnly() ; 
	XERR_CHECK_RAISE(XSTATUS_OK == xtvfs_status, status, DATS_STATUS_ERROR);

	/* allocate a device structure */
	*p_handle = INVALID_DEVICE_HANDLE;
	p_device = DatsAllocateDevice(device_name, p_handle);
	XERR_CHECK_RAISE(p_device != NULL,status, DATS_STATUS_ERROR);
	/* init params */
	p_device->drive_letter[0] = 0; 
	p_device->partition_start = 0;		/* its device until proven XTVFS partition */
	p_device->num_blocks = 0;
	p_device->bound_by_dats = FALSE ; 
	p_device->mount_by_dats = FALSE ; 
	p_device->containing_device_bound_by_dats = FALSE ;
	p_device->containing_device_drive_letter[0] = 0;
	p_device->mount_type = mount_type ; 
	p_device->block_size = DEFAULT_BLOCK_SIZE;
	p_device->is_partition = 0;

	/* bind the containing device */
	status = DatsGetMsdDeviceIdForContainingDevice(p_device); 
	XERR_GO(DATS_STATUS_OK == status); 
	
	/* if device is a partition - bind and mount it */
	if (DatsIsSubDevice(device_name)) {
		p_device->is_partition = 1;
		status = DatsPartitionBindAndMount(p_device); 
		XERR_GO(DATS_STATUS_OK == status); 
	} 
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	if ((DATS_STATUS_OK != status) && (*p_handle != INVALID_DEVICE_HANDLE)) {
		
		DATS_DeviceRelease(*p_handle);
		*p_handle = INVALID_DEVICE_HANDLE;
	}
	return status;
}

/*
	Release the device.
	if bind / mount were occurred by dats , unmount / unbind the device.
	REMARK: It must be called at the end of DATS operations execution!!!
*/
DATS_STATUS DATS_DeviceRelease(DEVICE_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(DATS_DeviceRelease)
	DATS_DEVICE_INFO *p_device;
	DATS_STATUS status = DATS_STATUS_ERROR;
	XTVFSSTATUS xtvfs_status = DATS_STATUS_ERROR;

	ARGSUSED_INT((int)xtvfs_status);

	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	if (TRUE == p_device->mount_by_dats) {

		if (E_DATS_MOUNT_TYPE_NORMAL == p_device->mount_type){
			xtvfs_status = XTVFS_UnMount(p_device->drive_letter, FALSE);

		}else if (E_DATS_MOUNT_TYPE_LITE == p_device->mount_type){
			xtvfs_status = XITS_UnMountLite(p_device->drive_letter, FALSE);
		}else{
			xtvfs_status = XTVFS_E_ARGUMENT;
		}
		XDEBUG_ASSERT(XTVFS_SUCCEED == xtvfs_status);
		p_device->mount_by_dats = FALSE ;  	
	}

	if (TRUE == p_device->bound_by_dats) {
		xtvfs_status = XTVFS_UnBind(p_device->drive_letter);
		XDEBUG_ASSERT(XTVFS_SUCCEED == xtvfs_status);
		p_device->bound_by_dats = FALSE ;  	
	}

	if (TRUE == p_device->containing_device_bound_by_dats) {
		xtvfs_status = XTVFS_UnBind(p_device->containing_device_drive_letter);
		XDEBUG_ASSERT(XTVFS_SUCCEED == xtvfs_status);
		p_device->containing_device_bound_by_dats = FALSE ;  
	}
	
	DatsReleaseDevice(p_device);

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}


DATS_STATUS DATS_PrintIdentInfo(DEVICE_HANDLE handle)
{
	XSTATUS xtvfs_status ;
	DATS_DEVICE_INFO *p_device;
	DATS_STATUS status = DATS_STATUS_ERROR;
	XDEBUG_DEFINE_FUNC(DATS_PrintIdentInfo); 


	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	xtvfs_status = NAW_PrintIdent(p_device->containing_device_msd_dev_id);
	XERR_GO(XSTATUS_OK == xtvfs_status); 


	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}


/*
	In case the operation requires going over the region sequentially, we call 
	DatsEnumerateAreaChunks that will perform enumeration of the chunks in 
	the area and for each successive chunk on the disk do the operation.

	function steps:
	if the area is path - get file size from drobj
	else call DatsEnumerateAreaChunks with DatsAreaSizeCb callback 
	for calculating an area size enumeration
*/
DATS_STATUS DATS_GetAreaSizeInSec(DEVICE_HANDLE handle, DATS_AREA *p_area, 
								   unsigned long *p_size_in_sec)
{
	unsigned long 	area_size = 0 ; 
	DATS_DEVICE_INFO *p_device;
	DATS_STATUS 	status = DATS_STATUS_ERROR; 
	XTVFSSTATUS 	xtvfs_status = XTVFS_ERROR;
	DROBJ 			*pobj ;
	long 			high;
	XI64  			xfsize_in_sec;
	char			full_path[EMAXPATH];
	int 			b_dir;
	XDEBUG_DEFINE_FUNC(DATS_GetAreaSizeInSec); 
	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	if (p_area->area_type == XTVFS_DISK_REGION_PATH)/* get file size from drobj */
	{
		DatsGetFullPath(p_area->path_name, p_device->drive_letter, full_path); 

		xtvfs_status = XTVFS_IsDir(full_path, &b_dir); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, 
						DATS_STATUS_PATH_NOT_EXISTS);
		if (!b_dir)
		{
			xtvfs_status = pc_fndnode(full_path, &pobj, ILLEGAL_CONTEXT);
			XERR_CHECK_RAISE(xtvfs_status == XTVFS_SUCCEED, status, DATS_STATUS_ERROR);
			XI64ShiftR(&xfsize_in_sec, &pobj->finode->fsize, 9);
			XI64GetLong(&xfsize_in_sec, &high, &area_size);
			/* if count in bytes is not aligned to sector size, round it up */
			XI64ShiftL(&xfsize_in_sec, &xfsize_in_sec, 9);
			if (!XI64Equal(&xfsize_in_sec, &pobj->finode->fsize)){
				area_size++;
			}
			pc_freeobj(pobj); 
			
		}else{
			status = DatsGetDirSize(full_path, &area_size);
			XERR_GO(DATS_STATUS_OK == status); 
		}
		
	}else{/* get area by the enumeration function */
		status = DatsEnumerateAreaChunks(p_device, p_area, DatsAreaSizeCb , 
									 (void*)&area_size); 
		XERR_GO(DATS_STATUS_OK == status); 
	}	
	*p_size_in_sec = area_size ; 

	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}


/*

	In case the operation requires going over the region sequentially, we call 
	DatsEnumerateAreaChunks that will perform enumeration of the chunks in 
	the area and for each successive chunk on the disk do the operation.

	function steps:
	1. Set the input in DATS_BAD_SECTOR_SESSION structure
	2. call DatsEnumerateAreaChunks with DatsBadSectorCb callback for creating bad sector
*/
DATS_STATUS DATS_BadSectorCreate(DEVICE_HANDLE handle, DATS_REGION *p_region, 
									  unsigned long percentage, unsigned long interval, 
									  unsigned long how_many, int report_only, 
									  bad_sector_created_cb cb, void *private_data)
{
	XDEBUG_DEFINE_FUNC(DATS_BadSectorCreate)
	int						badSectorSessionCreated = FALSE ; 
	DATS_STATUS 			status = DATS_STATUS_ERROR;
	unsigned long 			limit, percentage_in_sectors; 
	DATS_BAD_SECTOR_SESSION *p_bs_session = NULL; 

	XERR_GO(1 == s_dats_initialized); 

	/* interval and percentage can't be both set with values */
	XERR_CHECK_RAISE(!((interval != 0) && (percentage != 0)), status, DATS_STATUS_INVALID_INPUT);
	
	/* allocate a bad sector session structure */
	p_bs_session = DatsAllocateBadSectorSession();
	XERR_CHECK_RAISE(p_bs_session != NULL, status, DATS_STATUS_ERROR);
	badSectorSessionCreated = TRUE ; 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_bs_session->p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_bs_session->p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	status = DatsCheckAndUpdateRegion(handle, p_region);
	XERR_GO(status == DATS_STATUS_OK);
	
	/* set region offset to be the percentage (if percentage = 0 , has no impact) */
	percentage_in_sectors = (p_region->num_sectors)*percentage/100;
	p_region->offset += percentage_in_sectors;
	/* the first offset to make bad  */
	p_bs_session->start_offset_in_chunk = p_region->offset;

	/* Set how_many to be up to limit of region size */
	if (interval) { 
		/* bad sector is created every (interval+1) sectors  ( + 1 is the start offset) */
		limit = p_region->num_sectors/(interval+1) + 1  ;	
	}else{
		limit = p_region->num_sectors - percentage_in_sectors;/* (if percentage = 0 , has no impact) */
	}
	p_bs_session->how_many = (how_many > limit) ? (limit): how_many;

	/* set the rest parameters for the bad sector creation session */
	p_bs_session->p_region = p_region;
	p_bs_session->interval = interval;
	p_bs_session->report_only = report_only; 
	p_bs_session->cb_bad_sector_created = cb;
	p_bs_session->private_data = private_data;
	p_bs_session->iterated_sector_counter = 0;
	p_bs_session->bad_sector_counter = 0;
	
	status = DatsEnumerateAreaChunks(p_bs_session->p_device, &p_region->area, DatsBadSectorCb, 
									 p_bs_session );
	XERR_GO(status == DATS_STATUS_OK);

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	if (TRUE == badSectorSessionCreated) {
		DatsReleaseBadSectorSession(p_bs_session); 
	}
	return status;
}


/*
	
	In case the operation requires going over the region sequentially, we call 
	DatsEnumerateAreaChunks that will perform enumeration of the chunks in 
	the area and for each successive chunk on the disk do the operation.

	function steps:
	1. Set the input in DATS_SCAN_DATA structure
	2. call DatsEnumerateAreaChunks with DatsRegionScanCb callback for for scanning region
*/
DATS_STATUS DATS_ScanRegionForBadSectors(DEVICE_HANDLE handle, DATS_REGION *p_region, 
													 bad_sector_found_cb cb_bad_sector_found, 
													 slow_chunk_found_cb cb_slow_chunk_found, 
													 progress_cb cb_progress,
													 int should_fix, int should_map_part, 
													 void* private_data)
{
	DATS_STATUS status = DATS_STATUS_ERROR; 
	DATS_SCAN_DATA scan_data ; 
	XDEBUG_DEFINE_FUNC(DATS_ScanRegionForBadSectors); 

	XERR_GO(1 == s_dats_initialized); 
	
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	scan_data.p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(scan_data.p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	status = DatsCheckAndUpdateRegion(handle, p_region);
	XERR_GO(status == DATS_STATUS_OK);

	/* set the parameters in scan data structure */
	scan_data.cb_bad_sector_found = cb_bad_sector_found ; 
	scan_data.cb_slow_chunk_found = cb_slow_chunk_found ; 
	scan_data.cb_progress = cb_progress; 
	scan_data.p_region = p_region;	
	scan_data.region_start_offset = p_region->offset ; 
	scan_data.size_left = p_region->num_sectors;
	scan_data.should_fix = should_fix ; 
	scan_data.private_data = private_data ; 
	scan_data.is_read_verify_supported= DatsIsReadVerifySupported(scan_data.p_device->containing_device_msd_dev_id); 
	if (scan_data.is_read_verify_supported){
		XDEBUG_LOW_REPORT_0(0u, " use read verify ");
	}else{
		XDEBUG_LOW_REPORT_0(0u, " use regular read ");
	}				
	/* 
	  if map for PART regions is set - check this is realy the case.
	  note: for other areas (but DEV) there is no need to map 
      (its already mapped to those areas) 
	*/
	if ((should_map_part == 1)
		&&(p_region->area.area_type == XTVFS_DISK_REGION_PARTITION))
	{
		scan_data.should_map = 1;  
	} else {
		scan_data.should_map = 0; 
	}

	XDEBUG_LOW_REPORT_0(0u, "start DatsEnumerateAreaChunks\n");
	status = DatsEnumerateAreaChunks(scan_data.p_device, &p_region->area,DatsRegionScanCb, 
									(void*)&scan_data); 
	XERR_GO(DATS_STATUS_OK == status); 

	status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT
	return status ; 
}


/*
	Get the operation arguments, callbacks for printing report 
	regarding the operation, and private data that might be needed for the callback.

	function steps:
	1. go over the files in specific dir_path  
	2. call report callback for each file
*/
DATS_STATUS DATS_GetFilesIndir(DEVICE_HANDLE handle, char *dir_path, int isRecursive,
									file_cb cb_file, void* private)
{
	DATS_STATUS 		dats_status = DATS_STATUS_ERROR ;
	XTVFSSTATUS 		xtvfs_status ; 
	char				full_path[EMAXPATH]; 
	DATS_DEVICE_INFO 	*p_device;
	int 				b_dir;
	XDEBUG_DEFINE_FUNC(DATS_GetFilesIndir);

	XERR_GO(1 == s_dats_initialized); 
	
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, dats_status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	DatsGetFullPath(dir_path, p_device->drive_letter, full_path); 

	/* check this is a dir */
	xtvfs_status = XTVFS_IsDir(full_path, &b_dir); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status, 
					 DATS_STATUS_PATH_NOT_EXISTS); 
	XERR_CHECK_RAISE(b_dir == TRUE, dats_status, DATS_STATUS_PATH_IS_NOT_A_DIRECTORY); 

	DATS_GetFilesRecursive(full_path, isRecursive, cb_file, private);
	
	dats_status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT			
	return dats_status; 
}

DATS_STATUS DATS_GetFilesRecursive(char *in_path, int isRecursive, file_cb cb_file, void* private)
{
	char				pattern[EMAXPATH]; 
	DATS_STATUS 		dats_status = DATS_STATUS_ERROR;
	XTVFSSTATUS 		xtvfs_status; 
	xtvfsStatusObject 	ls_object ;
	XDEBUG_DEFINE_FUNC(DATS_GetFilesRecursive);


	/* add backslash if missing */
	if ('\\' == in_path[strlen(in_path)-1]) {
		sprintf(pattern,"%s*",in_path); 
	} else {
		sprintf(pattern,"%s\\*", in_path); 
		sprintf(in_path,"%s\\", in_path);  /* add \\ to input as well. No issue as all defined with length of EMAXPATH */
	}
	xtvfs_status = XTVFS_GFirst(&ls_object, pattern); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
	do {
		if ('.' != ls_object.fname[0]) {  /* skip . and .. */
			if ((ls_object.fattribute & ADIRENT) &&  isRecursive) {
				sprintf(pattern,"%s%s", in_path, ls_object.lfname); 
				cb_file(pattern, &ls_object.fsize,(ls_object.fattribute & ADIRENT)	,private);
				DATS_GetFilesRecursive(pattern,isRecursive, cb_file, private);
			}
			else {
				cb_file(ls_object.lfname, &ls_object.fsize,(ls_object.fattribute & ADIRENT)	,private);	
			}
		}
	} while (!XTVFS_GNext(&ls_object)); 
	
	xtvfs_status = XTVFS_GDone(&ls_object); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
	
	dats_status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT
	if (dats_status == DATS_STATUS_ERROR) {
				printf("dats_error in file is %s, pattern = %s\n", in_path, pattern);
	}
	return dats_status; 
}


DATS_STATUS DATS_GetErrorString(DATS_STATUS	status, char *error_string)
{
	int i;
	DATS_STATUS reutrn_status = DATS_STATUS_ERROR;
	int found = 0;
	int num_status = (sizeof(s_dats_error_strings)) / sizeof(DATS_ERROR_STRINGS);
	XDEBUG_DEFINE_FUNC(DATS_GetErrorString);

	for(i = 0; (i < num_status)&&(!found); i++)
	{
		if(s_dats_error_strings[i].status == status)
		{
			strncpy(error_string, s_dats_error_strings[i].string, MAX_DATS_ERROR_STRING);
			found = 1;
		}
	}
	if (found){
		reutrn_status = DATS_STATUS_OK;
	}
	return reutrn_status;
}

DATS_STATUS DATS_SetVerbose(int verbose)
{
	s_dats_verbose = verbose;
	return DATS_STATUS_OK;
}

/*
	function steps: map the lba to its specific region
*/
DATS_STATUS DATS_MapLbaToRegion(DEVICE_HANDLE handle,  LBA lba, 
                                       DATS_AREA* area, unsigned long * area_offset){
	DATS_DEVICE_INFO *p_device;
	DATS_STATUS status = DATS_STATUS_ERROR; 
	XI64  xlba, xarea_offset;
	long high ; 

	XDEBUG_DEFINE_FUNC(DATS_MapLbaToRegion);

	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);
	/* map can be performed only if we mounted (and we mount only as partition) */
	XERR_CHECK_RAISE(p_device->is_partition, status, DATS_STATUS_MOUNT_IS_REQUIRED);

	XI64SetLong(&xlba, 0, lba);
	status = DatsGetAreaAndRelativeLbaForAbsoluteLba(p_device, &xlba, area, &xarea_offset); 
	XERR_GO(DATS_STATUS_OK == status); 
	
	XI64GetLong(&xarea_offset, &high, area_offset);
	status = DATS_STATUS_OK; 	
	
XDEBUG_EXIT_POINT	
	return status ;
}

/*
	In case the operation requires going over the region sequentially, we call 
	DatsEnumerateAreaChunks that will perform enumeration of the chunks in 
	the area and for each successive chunk on the disk do the operation.

	function steps:
	1. Set the input in DATS_OPERATE_CHUNK structure
	2. call DatsEnumerateAreaChunks with DatsOperationCb callback for wipe / map region
*/
DATS_STATUS DATS_OperateOnChunk(DEVICE_HANDLE handle, DATS_REGION *p_region,
										 chunk_cb cb_chunk, DATS_CHUNK_OPERATE operation, 
										 void *private_data)
{
	DATS_DEVICE_INFO 	*p_device;
	DATS_STATUS status = DATS_STATUS_ERROR; 
	DATS_OPERATE_CHUNK operation_data;

	XDEBUG_DEFINE_FUNC(DATS_OperateOnChunk)

	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	status = DatsCheckAndUpdateRegion(handle, p_region);
	XERR_GO(status == DATS_STATUS_OK);

	/* init parameters in wipe data structure */
	operation_data.p_device = p_device;
	operation_data.p_region = p_region;
	operation_data.chunk_start_offset = p_region->offset;
	operation_data.size_left = p_region->num_sectors;
	operation_data.cb_chunk = cb_chunk;
	operation_data.private_data = private_data;
	operation_data.operation = operation;
	
	status = DatsEnumerateAreaChunks(p_device, &p_region->area, DatsOperationCb, 
									 (void*)&operation_data);
	XERR_GO(status == DATS_STATUS_OK);

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}


DATS_STATUS DATS_SpinDown(DEVICE_HANDLE handle, XTV_POWER_STATE power_state){

		XSTATUS xtvfs_status ;
		DATS_DEVICE_INFO *p_device;
		DATS_STATUS status = DATS_STATUS_ERROR;
		XDEBUG_DEFINE_FUNC(DATS_SpinDown); 
	
		XERR_GO(1 == s_dats_initialized); 
		/* 
		   Get the device structure from the handle of the device. 
		   If the handle is invalid, an error will be returned
		*/
		p_device = DatsHandleToDevice(handle);
		XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);
	
		xtvfs_status = XHddLnxChangePowerState(p_device->containing_device_msd_dev_id, power_state);
		XERR_GO(XSTATUS_OK == xtvfs_status); 
	
		status = DATS_STATUS_OK; 
	XDEBUG_EXIT_POINT
		return status ; 
}


DATS_STATUS DATS_PrintFreeSpace(DEVICE_HANDLE handle)
{
	DATS_DEVICE_INFO *p_device;
	DATS_STATUS 	status = DATS_STATUS_ERROR;
	int 			ppartno;
	LPARTITION      *str_plpart;
	LPARTITION		*data_plpart;
	XDEBUG_DEFINE_FUNC(DATS_PrintFreeSpace); 

	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	/* get data and stream plpart */
	if (!pc_parseppart( &ppartno, p_device->drive_letter, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, DATS_STATUS_ERROR); 
	}
	data_plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE); 
	XERR_CHECK_RAISE(data_plpart != NULL, status, DATS_STATUS_ERROR);
	str_plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	XERR_CHECK_RAISE(str_plpart != NULL, status, DATS_STATUS_ERROR);

	DatsFatPrintFree(data_plpart);
	DatsFatPrintFree(str_plpart);
	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}


DATS_STATUS DATS_Copy(DEVICE_HANDLE handle, int isRecursive, DATS_REGION *pRegionSource, 
                               DATS_REGION *pRegionTarget){

	DATS_DEVICE_INFO *p_device = NULL;
	DATS_STATUS 	status = DATS_STATUS_ERROR;
	char				full_path[EMAXPATH] = {0};
	int b_dir = 0;
	DIR *dir_handle = NULL;
	XDEBUG_DEFINE_FUNC(DATS_Copy); 

	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);


	if (DatsCopyIsFile(pRegionSource, pRegionTarget) && (isRecursive == 0)){
		if(pRegionSource->area.area_type == XTVFS_DISK_REGION_PATH)
		{
			DatsGetFullPath(pRegionSource->area.path_name, p_device->drive_letter, full_path); 
			/* check this is a dir */
			XTVFS_IsDir(full_path, &b_dir); 		
			XERR_CHECK_RAISE(b_dir == 0, status, 
			DATS_STATUS_INVALID_INPUT);
		}
		else
		{
			dir_handle = opendir(pRegionSource->area.path_name);
			XERR_CHECK_RAISE(NULL == dir_handle, status, 
			DATS_STATUS_INVALID_INPUT);
		}
		status = DatsCopyFile(p_device->drive_letter, pRegionSource, pRegionTarget);
		XERR_GO(status == DATS_STATUS_OK);
	}else if (isRecursive == 1){
		status = DATS_CopyDir(handle, pRegionSource, pRegionTarget); 
		XERR_GO(status == DATS_STATUS_OK);
	}
	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}

void add_dir_sep_if_needed(char sep, char *dest, char *src)
{
	if (sep == src[strlen(src)-1]) 
		sprintf(dest,"%s*",src); 
	else 
		sprintf(dest,"%s\\*", src); 
}

void check_add_dir_sep_if_needed(XTVFS_DISK_REGION_TYPE area_type, char *dest, char *src)
{
	char sep;
	/* For XTVFS path backslash is used ('\\'). For Linux path slash is used ('/') */
	/* if not XTVFS PATH it can be any other area. In this case it is assumed that user entered Linux path */	
	if (XTVFS_DISK_REGION_PATH == area_type) 
		sep = '\\'; 
	else 
		sep = '/';
	add_dir_sep_if_needed(sep, dest,src);
}

static DATS_STATUS makedir_and_copy(DEVICE_HANDLE handle, DATS_REGION *pRegionSource, DATS_REGION *pRegionTarget,
								int recursion_level, char * lfname, char *dest_name, char * src_name)
{
	DATS_STATUS dats_status = DATS_STATUS_ERROR;

	XDEBUG_DEFINE_FUNC(makedir_and_copy);
	
	if(recursion_level <= MAX_RECURSION_LEVEL)
	{
		sprintf(pRegionTarget->area.path_name, "%s%s", dest_name, lfname); 
		dats_status = DATS_MakeDir(handle, pRegionTarget);
		XERR_GO(dats_status == DATS_STATUS_OK); 
		printf("Dir Created: %s \n", lfname);
		sprintf(pRegionSource->area.path_name, "%s%s", src_name, lfname); 
		dats_status = DATS_CopyDir(handle, pRegionSource, pRegionTarget);
		XERR_GO(dats_status == DATS_STATUS_OK);	
	}
	else 
	{
		printf("recursion ends and %s isn't created \n",lfname);
	}
	dats_status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT
	return dats_status;
}

DATS_STATUS DATS_CopyDir(DEVICE_HANDLE handle, DATS_REGION *pRegionSource, DATS_REGION *pRegionTarget)
{
	DATS_STATUS 		dats_status = DATS_STATUS_ERROR ;
	XTVFSSTATUS 		xtvfs_status = XTVFS_ERROR; 
	xtvfsStatusObject 	ls_object;
	char				pattern[EMAXPATH] = {0}; 
	char				full_path[EMAXPATH] = {0};
	char				src_name[EMAXPATH] = {0};
	char				dest_name[EMAXPATH] = {0};
	DATS_DEVICE_INFO 	*p_device = NULL;
	int 				b_dir = -1, ret = -1, ext_check = 0;
	static int	recursion_level = 0;
	DIR *iterate_dir  = NULL, *dir_handle = NULL;
	struct dirent *dir_ptr = NULL;


	XDEBUG_DEFINE_FUNC(DATS_CopyDir);
	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, dats_status, DATS_STATUS_INVALID_DEVICE_HANDLE);

	/* save source and target path name as it will be altered in the loop for every file to be copied */
	if(pRegionSource->area.area_type == XTVFS_DISK_REGION_PATH)
	{
		DatsGetFullPath(pRegionSource->area.path_name, p_device->drive_letter, full_path); 
		/* check this is a dir */
		xtvfs_status = XTVFS_IsDir(full_path, &b_dir); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status, 
			DATS_STATUS_PATH_NOT_EXISTS); 
		XERR_CHECK_RAISE(b_dir == TRUE, dats_status, DATS_STATUS_PATH_IS_NOT_A_DIRECTORY); 
	}
	else
	{
		dir_handle = opendir(pRegionSource->area.path_name);
		XERR_CHECK_RAISE(NULL != dir_handle, dats_status, 
			DATS_STATUS_PATH_NOT_EXISTS); 
	}
	check_add_dir_sep_if_needed(pRegionSource->area.area_type, src_name, pRegionSource->area.path_name);
	check_add_dir_sep_if_needed(pRegionTarget->area.area_type, dest_name, pRegionTarget->area.path_name);
	printf("Recursion level: %d\n",recursion_level);
	/* when source is xtvfs, destination any other or xtvfs*/
	if(pRegionSource->area.area_type == XTVFS_DISK_REGION_PATH)
	{
		add_dir_sep_if_needed('\\', pattern, full_path);
		xtvfs_status = XTVFS_GFirst(&ls_object, pattern); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
		/* parse through directory contents */
		do 
		{
			if ('.' != ls_object.fname[0])
			{
				/* when its a file copy directly*/
				if ((ls_object.fattribute & ADIRENT) == 0)
				{
					sprintf(pRegionSource->area.path_name, "%s%s", src_name, ls_object.lfname); 
					sprintf(pRegionTarget->area.path_name, "%s%s", dest_name,ls_object.lfname); 
					ext_check = FileIsExtent(pRegionSource->area.path_name, strlen(pRegionSource->area.path_name));
					if(ext_check == 1)
					{
						continue;
					}
					dats_status = DatsCopyFile(p_device->drive_letter, pRegionSource, pRegionTarget);
					if(dats_status != DATS_STATUS_OK)
						perror ("Copy failed due to");
					XERR_GO(dats_status == DATS_STATUS_OK);	
				}
				else 
				{
					/* when its a directory, create a new directory and get inside it to copy recursively*/
					dats_status = makedir_and_copy(handle, pRegionSource, pRegionTarget, ++recursion_level, ls_object.lfname, dest_name, src_name);
				}
			}
		}while (!XTVFS_GNext(&ls_object)); 
		xtvfs_status = XTVFS_GDone(&ls_object); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 	
		/* reset recursion level on exit of a directory*/
		recursion_level = 0;
	}
	/* when source is other fs and destination xtvfs*/
	else
	{
		dir_handle = opendir(pRegionSource->area.path_name);
		if (dir_handle != NULL)
		{
			while ((dir_ptr = readdir(dir_handle)) != NULL)
			{
				/* ignore the current and one previous directory*/
				if((strcmp(dir_ptr->d_name,".") == 0)|| (strcmp(dir_ptr->d_name,"..") == 0))
					continue;
				sprintf(pRegionSource->area.path_name,"%s%s",src_name,dir_ptr->d_name);
				iterate_dir = opendir(pRegionSource->area.path_name);
				/* if its a directory opendir will not return NULL, in this case its a recursive call */
				if(iterate_dir != NULL)
				{
					dats_status = makedir_and_copy(handle, pRegionSource, pRegionTarget, ++recursion_level, dir_ptr->d_name, dest_name, src_name);
					ret = closedir(iterate_dir);
					XERR_CHECK_RAISE(ret == 0, dats_status, DATS_STATUS_ERROR);
				}
				else /* file is directly copied */
				{
					sprintf(pRegionTarget->area.path_name, "%s%s", dest_name,dir_ptr->d_name); 
					dats_status = DatsCopyFile(p_device->drive_letter, pRegionSource, pRegionTarget);
					XERR_GO(dats_status == DATS_STATUS_OK);	
				}
			}
		}
		/* source directory handle is closed after parsing through all the contents*/
		ret = closedir(dir_handle);
		XERR_CHECK_RAISE(ret == 0, dats_status, DATS_STATUS_ERROR);
		recursion_level = 0;
	}
	dats_status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT
	return dats_status ; 	
}

DATS_STATUS DATS_MakeDir(DEVICE_HANDLE handle, DATS_REGION *pRegionSource)
{

	DATS_DEVICE_INFO *p_device = NULL;
	DATS_STATUS 	status = DATS_STATUS_ERROR;
	XTVFSSTATUS		xtvfs_status = XTVFS_ERROR;
	char	full_path[EMAXPATH] = {0};
	int ret = -1;
	
	XDEBUG_DEFINE_FUNC(DATS_MakeDir); 
	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);
	DatsGetFullPath(pRegionSource->area.path_name, p_device->drive_letter, full_path); 

	if (pRegionSource->area.area_type == XTVFS_DISK_REGION_PATH) /* xtvfs */
	{ 
		xtvfs_status = XTVFS_MkDir(full_path);
		XERR_CHECK_RAISE(XTVFS_E_EXIST != xtvfs_status, status, 
						 DATS_STATUS_PATH_EXISTS);
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, 
						 DATS_STATUS_ERROR);
	}
	else /* other fs */
	{
		ret = mkdir(pRegionSource->area.path_name, S_IRWXU | S_IRWXG | S_IRWXO);
		XERR_CHECK_RAISE(ret == 0, status, DATS_STATUS_ERROR);
	}
	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}

DATS_STATUS DATS_RemoveDir(DEVICE_HANDLE handle, DATS_REGION *pRegionSource)
{
	DATS_DEVICE_INFO *p_device = NULL;
	DATS_STATUS 	status = DATS_STATUS_ERROR;
	XTVFSSTATUS		xtvfs_status  = XTVFS_ERROR;
	char	full_path[EMAXPATH] = {0};

	XDEBUG_DEFINE_FUNC(DATS_RemoveDir); 	
	XERR_GO(1 == s_dats_initialized); 
	/* 
	   Get the device structure from the handle of the device. 
	   If the handle is invalid, an error will be returned
	*/
	p_device = DatsHandleToDevice(handle);
	XERR_CHECK_RAISE(p_device != NULL, status, DATS_STATUS_INVALID_DEVICE_HANDLE);
	DatsGetFullPath(pRegionSource->area.path_name, p_device->drive_letter, full_path); 
	
	xtvfs_status = XTVFS_RmDir(full_path);
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, 
					 DATS_STATUS_ERROR);

	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}
/*
not supported
	Get the operation arguments and flags, callbacks for printing report 
	regarding the operation, and private data that might be needed for the callback.

	function steps:
	1. call recursive function DatsListFilesInPath to go over the requested files
*/
DATS_STATUS DATS_ListFilesInPath(DEVICE_HANDLE handle, DATS_REGION *p_area,
									  int isRecursive,file_cb cb_file,void* private)
{
	DATS_DEVICE_INFO *p_device;
	char			 full_path[EMAXPATH]; 
	XDEBUG_DEFINE_FUNC(DATS_ListFilesInPath); 

	printf(" ### DATS_ListFilesInPath is not supported yet ###\n");

	p_device = DatsHandleToDevice(handle);
	XDEBUG_ASSERT(NULL != p_device); 
	XDEBUG_ASSERT(p_device->drive_letter[0] != 0); 

	DatsGetFullPath(p_area->area.path_name, p_device->drive_letter, full_path); 

	return DatsListFilesInPath(p_device, full_path, isRecursive, cb_file, private); 
}


/*****************************************************************************\
\								PRIVATE
\*****************************************************************************/

/** DATS_DEVICE_Prepare/Release private functions **/

/* initializes some data structures. 
May (and should) be called in each of the interfaces. Ignores multiple calls. */
static void DatsInit(void)
{
	int i;

	if (s_dats_initialized == 0) {
		for (i=0;i<DATS_MAX_DEVICES;i++) {
			s_device_info_array[i].is_used = 0;
		}

		for (i=0;i<DATS_MAX_BS_SESSIONS;i++) {
			s_bad_sectors_array[i].is_used = 0;
		}
		s_dats_initialized = 1;
	}
}

/* 
   allocates a device instance, associates it with the device name, and creates 
   a handle for the device. 
*/
static DATS_DEVICE_INFO * DatsAllocateDevice(char *device_name, DEVICE_HANDLE *p_handle)
{
	int location;
	DATS_DEVICE_INFO *p_device = NULL;
	*p_handle = INVALID_DEVICE_HANDLE;
	
	for (location=0;location<DATS_MAX_DEVICES;location++) {
		if (s_device_info_array[location].is_used == 0) {
			p_device = &(s_device_info_array[location]);
			p_device->is_used=  1;
			*p_handle = location +1;
			break;
		}
	}

	if (p_device != NULL)
	{
		XDEBUG_ASSERT(strlen(device_name) < MAX_DEVICE_NAME_BUFFER-1);
		strncpy(p_device->device_name, device_name, MAX_DEVICE_NAME_BUFFER);
        p_device->device_name[MAX_DEVICE_NAME_BUFFER-1]=0;
	}

	return p_device;
}


/*
	if was not bound, bind the containing device (e.g. /dev/sda) and get it msd_dev_id. 
	update p_device params:
	 1. containing_device_msd_dev_id 
	 2. containing_device_bound_by_dats - (if we bind it)
	 3. num_blocks.  
	 in case p_device->device_name is a partition  (e.g. /dev/sda1), num_blocks will be overwritten in 
	 DatsPartitionBindAndMount.	
*/
static DATS_STATUS DatsGetMsdDeviceIdForContainingDevice(DATS_DEVICE_INFO *p_device) 
{
	DATS_STATUS status = DATS_STATUS_ERROR; 
	char drive_letter[4]; 
	char containing_device_name[10];
	XSTATUS xtvfs_status ; 
	MSD_DEVICE_ID msd_dev_id; 
	XDEBUG_DEFINE_FUNC(DatsGetMsdDeviceIdForContainingDevice); 

	/* ignore the digit of the partition */
	strncpy(containing_device_name,p_device->device_name,8); 
	containing_device_name[8]='\0'; 
	/* check if device is occupied*/
	if (XITS_GetDriveLetterForDeviceName(containing_device_name, drive_letter)!= XTVFS_SUCCEED) { 
		
		/* bind as a device */
		DatsFindUnusedDriveLetter(drive_letter);		
		xtvfs_status = XTVFS_Bind(containing_device_name, containing_device_name, drive_letter, -1); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_CANT_OPEN_DEVICE);
		
		strcpy(p_device->containing_device_drive_letter, drive_letter);
		p_device->containing_device_bound_by_dats = TRUE ; 
	}
	
	xtvfs_status = XTVFS_GetDeviceSize(drive_letter, &p_device->num_blocks); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);
	
	xtvfs_status = MSD_HIGH_GetIdFromString(containing_device_name, &msd_dev_id); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);
	p_device->containing_device_msd_dev_id = msd_dev_id ; 

	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 
}


/* perform bind and mount (according to mount type) */
static DATS_STATUS DatsPartitionBindAndMount(DATS_DEVICE_INFO *p_device)
{
	DATS_STATUS		status = DATS_STATUS_ERROR;
	char			drive_letter[DRIVE_LETTER_BUFFER]; 
	XTVFSSTATUS		xtvfs_status;
	int				PpartInfoBagHandle = -1;
	XDEBUG_DEFINE_FUNC(DatsPartitionBindAndMount); 

	/* update device num_blocks and partition_start */
	status = DatsGetPartitionFirstBlock(p_device->containing_device_msd_dev_id, 
										((int)p_device->device_name[strlen(p_device->device_name)-1] - '0'),
										 p_device);
	XERR_CHECK_RAISE(DATS_STATUS_OK == status, status, DATS_STATUS_ERROR);

	/* check if device already bound */
	if (XITS_GetDriveLetterForDeviceName(p_device->device_name, drive_letter)!= XTVFS_SUCCEED) { 

		DatsFindUnusedDriveLetter(drive_letter);
		/* bind as a partition */
		xtvfs_status = XTVFS_CreatePpartInfoBag(drive_letter, &PpartInfoBagHandle);
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);

		xtvfs_status = XTVFS_BindInfoSetManageVolumeAsPartition(PpartInfoBagHandle);
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);

		if (p_device->num_blocks > DISK_2TB_SIZE_SECTORS) {
			xtvfs_status = XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(PpartInfoBagHandle);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);
		}
		
		xtvfs_status = XTVFS_Bind(p_device->device_name, p_device->device_name, drive_letter, 
								  PpartInfoBagHandle);
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_CANT_OPEN_DEVICE);

		strcpy(p_device->drive_letter, drive_letter);
		p_device->bound_by_dats = TRUE ; 

		xtvfs_status = XTVFS_DestroyPpartInfoBag(PpartInfoBagHandle);
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);
	}else{
		strcpy(p_device->drive_letter, drive_letter);
	}
	
	if(XITS_IsDeviceMounted(drive_letter)) /* device already mounted as XTVFS */
	{
		xtvfs_status = XTVFS_SUCCEED;
	}
	else /* mount according to the requested mount type */
	{
		if (E_DATS_MOUNT_TYPE_LITE == p_device->mount_type){
			xtvfs_status = XITS_MountLite(drive_letter);	 
		}else if (E_DATS_MOUNT_TYPE_NORMAL == p_device->mount_type){
			xtvfs_status = XTVFS_Mount(drive_letter);	  
		}else{
			xtvfs_status = XTVFS_E_ARGUMENT;
		}
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, 
						 DATS_STATUS_CANT_MOUNT_DEVICE);
		p_device->mount_by_dats = TRUE ;
	}
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR);

	status = DATS_STATUS_OK ; 
XDEBUG_EXIT_POINT
		return status ; 
}

/* 
   read first block of the disk (boot sector) and calculate the partition
   first block in the disk and it size in blocks
*/
static DATS_STATUS DatsGetPartitionFirstBlock(MSD_DEVICE_ID msd_dev_id, 
											  int partition_number, 
											  DATS_DEVICE_INFO *p_device)
{
	unsigned long	base = 0;
	unsigned char	buffer[512];
	int				partition_entry_base;
	DATS_STATUS		status = DATS_STATUS_ERROR;
	XSTATUS			xtvfs_status ; 
	XDEBUG_DEFINE_FUNC(DatsGetPartitionFirstBlock); 

	xtvfs_status = MSD_HIGH_Read(msd_dev_id,0,buffer,1); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR); 

	/* CHECK MBR signature. If not valid - partition cannot exist. */
	XERR_CHECK_RAISE(buffer[MBR_SIGNATURE_ADDRESS] == MBR_SIGNATURE_ADDRESS_BYTE1 && 
						buffer[MBR_SIGNATURE_ADDRESS+1] == MBR_SIGNATURE_ADDRESS_BYTE2, status, DATS_STATUS_ERROR);
	/* get location of start of partition entry in the partition table */
	partition_entry_base = MBR_PARTITION_TABLE_START_ADDRESS + (partition_number-1)*MBR_PARTITION_TABLE__ENTRY_SIZE; 
	/* check if this is GPT partition table */
	if (buffer[partition_entry_base + 4] == MBR_PARTITION_TYPE_PROTECTIVE_GPT) {
		/* GPT partition type */
		status = DATS_get_sgdisk_info(p_device);
		XERR_CHECK_RAISE(DATS_STATUS_OK == status, status, DATS_STATUS_ERROR); 
	}
	else {
		base =	buffer[partition_entry_base + 8] + 
				(buffer[partition_entry_base + 9] << 8) +
				(buffer[partition_entry_base + 10] << 16) +
				(buffer[partition_entry_base + 11] << 24);

		/* indication that partition is not valid. Couldn't find the ultimate way to signal invalid entry, 
		but this looks safe enough for our purposes. */
		XERR_CHECK_RAISE(base != 0, status, DATS_STATUS_ERROR);

		p_device->num_blocks = buffer[partition_entry_base + 12] + 
			(buffer[partition_entry_base + 13] << 8) +
			(buffer[partition_entry_base + 14] << 16) +
			(buffer[partition_entry_base + 15] << 24);
	}
	p_device->partition_start = base;
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

/* 
	finds an unused drive letter
	[in]	drive_letter - buffer of three chars.
	[out]	drive_letter - string containing the driver letter + ':' (e.g. "K:"
*/
static void DatsFindUnusedDriveLetter(char *drive_letter)
{
	int i;
	strcpy(&drive_letter[1], ":");

	for (i=0;i+'A'<='Z';i++)
	{
		drive_letter[0] = 'A' + i;
		if (XITS_IsDriveLetterNotInUse(drive_letter))
		{
			break;
		}
	}
	XDEBUG_ASSERT(i+'A'<='Z');
}

static int DatsIsSubDevice(char *device_name)
{
	return (isdigit(device_name[strlen(device_name)-1]));
}

/* return 1 if looks a valid name.
Quite heuristic and insufficient. Any more correct checks are welcome. */
static int DatsIsValidDeviceName(char *device_name)
{
	int is_valid;

	is_valid = (strncmp(device_name, "/dev/", 5) == 0);

	return is_valid;
}

/* releases a device instance */
static void DatsReleaseDevice(DATS_DEVICE_INFO * p_device)
{
	p_device->is_used = 0;
}

/** enumeration of contiguous chunks of an area **/

/* 
	
	Get callback function for executing an operation on a successive chunk.
	Perform enumeration of the chunks in the area and for each successive 
	chunks on the disk call the callback function with the first sector of the chunk, 
	it size and the operation's data (the private parameter).
	
	@param[in] p_device - device info
	@param[in] p_area - area to enumerate
	@param[in] operation_cb - callback to be called for every chunk
	@param[in] private - private data that will be passed to the callback

	@return 	- DATS_STATUS_OK - function succeeded.
			- DATS_STATUS_ERROR - any failure (e.g. no such area)
*/
static DATS_STATUS DatsEnumerateAreaChunks(DATS_DEVICE_INFO *p_device, 
                                                    DATS_AREA *p_area, 
										   			area_chunk_cb operation_cb, void *private)
{
	unsigned long enumeration_chunk_start_cluster ;
	LBA chunk_start_lba;
	XSECTOR chunk_size; 
	DATS_STATUS status = DATS_STATUS_ERROR;
	int is_more_chunk_needed , is_last_chunk; 
	char			full_path_name[EMAXPATH]; 
	XDEBUG_DEFINE_FUNC(DatsEnumerateAreaChunks);
	

	/*  
	  perform the enumeration of the chunks in the area. 
	  For each area, find successive chunks in the area, and call the call back 
	  with the first sector of the area, and the size of the area.
	*/
	enumeration_chunk_start_cluster = 0 ; /*  the start of the area*/
	XDEBUG_LOW_REPORT_3(0u, "before DatsGetNextChunk, p_area->area_type=%d,"
							"path_name=%s, p_device->mount_by_dats=%d\n",
							p_area->area_type,p_area->path_name,p_device->mount_by_dats);
	
	if (XTVFS_DISK_REGION_PATH == p_area->area_type) {
		DatsGetFullPath(p_area->path_name, p_device->drive_letter, full_path_name); 
	}
	do {
		/* enumeration_chunk_start_cluster - used as In (present chunk) and Out (next chunk)  param*/
		status = DatsGetNextChunk(p_device, p_area->area_type, full_path_name, 
								  enumeration_chunk_start_cluster, 
								  &chunk_start_lba, &chunk_size,
								  &enumeration_chunk_start_cluster); 
		XDEBUG_LOW_REPORT_4(0u, "after DatsGetNextChunk, enumeration_chunk_start_cluster=%lu,"
			                    " lba=" XSECTOR_FORMAT_STRING ", size=" XSECTOR_FORMAT_STRING ", status=%d\n",
								enumeration_chunk_start_cluster, chunk_start_lba,
								chunk_size, status);
		XERR_GO(DATS_STATUS_OK == status); 
		is_last_chunk = (enumeration_chunk_start_cluster == 0);
		status = operation_cb(chunk_start_lba , chunk_size, is_last_chunk, private, 
			 				  &is_more_chunk_needed);
		XERR_GO(DATS_STATUS_OK == status); 
	} while ( (is_more_chunk_needed) && (!is_last_chunk) ); 

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

/** @brief Returns the next chunk of contiguous data.  

	@param[in] p_device - device info
	@param[in] area_type - the area to get. 
	@param[in] path_name - used in case area type is PATH 
	@param[in] chunk_start_cluster -Zero value represents the 
				   				start of the area.
	@param[out] chunk_start_lba
	@param[out] chunk_size 
	@param[out] next_chunk_start_cluster - the cluster of the next contiguous chunk in the area. 
	                                                       If there is no next chunk, returns zero.

	@return 
		- DATS_STATUS_OK - function succeeded. 
		- DATS_STATUS_ERROR - reading the properties of the chunks has failed.
*/
	static DATS_STATUS DatsGetNextChunk(DATS_DEVICE_INFO * p_device, 
										XTVFS_DISK_REGION_TYPE area_type, 
										char* full_path_name, unsigned long chunk_start_cluster, 
										LBA * chunk_start_lba, 
										XSECTOR       *chunk_size,
										unsigned long * next_chunk_start_cluster)

{
	DATS_STATUS status = DATS_STATUS_ERROR;
	XTVFSSTATUS xtvfs_status ; 
	XDEBUG_DEFINE_FUNC(DatsGetNextChunk);

	XDEBUG_LOW_REPORT_3(0u, "in DatsGetNextChunk, p_area->area_type=%d,"
							"path_name=%s, p_device->mount_by_dats=%d\n",
							 area_type,full_path_name,p_device->mount_by_dats);
	/* for DEV area we return one chunk - the whole device */
	if (XTVFS_DISK_REGION_DEVICE == area_type) {
		XERR_CHECK_RAISE(!p_device->is_partition, status, 
						 DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA); 
		XDEBUG_ASSERT(0 == p_device->partition_start); 
		*chunk_start_lba = 0 ; 
		*chunk_size = p_device->num_blocks;
		*next_chunk_start_cluster = 0 ; 
	} else {
		XERR_CHECK_RAISE(p_device->is_partition, status, 
						 DATS_STATUS_BAD_COMBINATION_OF_DEVICE_AND_AREA); 
		xtvfs_status = XITS_GetContiguousPartitionRegionRange(p_device->drive_letter, 
															  area_type, full_path_name,
															  chunk_start_cluster, 
															  chunk_start_lba, 
															  chunk_size, 
															  next_chunk_start_cluster); 
		XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR ) ;
		*chunk_start_lba += p_device->partition_start; 
	}
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

/** DATS_GetAreaSizeInSec private functions **/

/*
	the callback for area size calculation.
	its called by DatsEnumerateAreaChunks.
	it execute the operation for a successive chunk
	and tells the enumeration whether to call for more chunks.

	the operation: calculate the area size in sectors by adding the current 
	                    chunck size to the counter (area_size).                    
*/
static DATS_STATUS DatsAreaSizeCb(LBA lba, unsigned long count, int is_last, 
									   void *private, int* is_more_chunk_needed)

{
	unsigned long *area_size ; 
	ARGSUSED_INT(lba); 
	area_size = (unsigned long *) private ; 
	*area_size += count; 
	*is_more_chunk_needed = (is_last)? 0:1; 
	return DATS_STATUS_OK;
}


static DATS_STATUS DatsGetDirSize(char* full_path, unsigned long *p_area_size_in_sec){


	DATS_STATUS 		dats_status = DATS_STATUS_ERROR ;
	XTVFSSTATUS 		xtvfs_status ; 
	xtvfsStatusObject 	ls_object ;
	char				pattern[EMAXPATH]; 
	unsigned long 		count_entries = 0;
	XDEBUG_DEFINE_FUNC(DatsGetDirSize);


	if ('\\' == full_path[strlen(full_path)-1]) {
		sprintf(pattern,"%s*",full_path); 
	} else {
		sprintf(pattern,"%s\\*", full_path); 
	}
	xtvfs_status = XTVFS_GFirst(&ls_object, pattern); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
	count_entries = 1;
	while (!XTVFS_GNext(&ls_object)){
			count_entries++;
	}
	xtvfs_status = XTVFS_GDone(&ls_object); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 

	/* each entry is 32 bytes --> size in sectors = (count_entries*32)/512 = count_entries/16 */
	*p_area_size_in_sec = count_entries/16 ; 
	/* if count in bytes is not aligned to sector size, round it up */
	if (*p_area_size_in_sec * 16 != count_entries){
		(*p_area_size_in_sec)++;
	}
	dats_status = DATS_STATUS_OK ; 
	
	XDEBUG_EXIT_POINT			
		return dats_status; 
}


/** DATS_BAD_SECTOR_TS_Create private functions **/

/*
	the callback for creation of bad sector.
	its called by DatsEnumerateAreaChunks.
	it execute the operation for a successive chunk
	and tells the enumeration whether to call for more chunks.

	the operation: make bad sectors within the chunk region with spaces
	                    of interval+1. in case the interval is zero the creation
	                    of bad sectors will be contiguous. 
*/
static DATS_STATUS DatsBadSectorCb(LBA lba, unsigned long count, 
 										int is_last, void *private, 
 										int* is_more_chunk_needed)
{
	DATS_STATUS status = DATS_STATUS_ERROR;
	XSTATUS xstatus = XSTATUS_ERROR; 
	DATS_BAD_SECTOR_SESSION *p_session = (DATS_BAD_SECTOR_SESSION*)private;
	int need_more; 
	unsigned long offset_in_chunk = p_session->start_offset_in_chunk;
	LBA lba_to_make_bad;
	unsigned long offset_in_area;
	XI64 xlba_to_make_bad;
	XDEBUG_DEFINE_FUNC(DatsBadSectorCb); 
	/* while we are in the chunk boundary and we still have bad sectors to make */ 
	while ( (offset_in_chunk < count) 
		  &&(p_session->bad_sector_counter < p_session->how_many) )
	{
		lba_to_make_bad = lba + offset_in_chunk;
		if(!p_session->report_only)
		{
			XI64SetLong(&xlba_to_make_bad, 0, lba_to_make_bad);
			xstatus = NAW_CreateBadSector(p_session->p_device->containing_device_msd_dev_id, 
										 &xlba_to_make_bad);
		}else{
			xstatus = XSTATUS_OK;
		}
		if (xstatus == XSTATUS_NOT_AVAILABLE){
			XERR_CHECK_RAISE(XSTATUS_OK == xstatus, status, DATS_STATUS_MISSING_LOW_LEVEL_SUPPORT) ;
		}
		XERR_CHECK_RAISE(XSTATUS_OK == xstatus, status, DATS_STATUS_FAIL_TO_CREARTE_BAD_SECTOR) ;
		/* the report callback */
		offset_in_area = p_session->p_region->offset  /* region stat offset */
					   + p_session->iterated_sector_counter;
		p_session->cb_bad_sector_created(lba_to_make_bad, offset_in_area, 
										 p_session->private_data);
		p_session->bad_sector_counter++;
		p_session->iterated_sector_counter += (p_session->interval+1);
		offset_in_chunk += (p_session->interval+1);
	}
	if (p_session->bad_sector_counter == p_session->how_many) /* session stopped due to limit*/
	{
		need_more = 0;
	}else{
		need_more =1;
		/* 
		   in the next chunk, the first offset to make bad will be whats 
		   left for an interval to complete.
		*/
		p_session->start_offset_in_chunk = offset_in_chunk - count;
	}
	*is_more_chunk_needed = need_more;

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}

/* allocates a device instance and creates a handle for the device. */
static DATS_BAD_SECTOR_SESSION *DatsAllocateBadSectorSession(void)
{
	int i;
	DATS_BAD_SECTOR_SESSION *p_session = NULL;

	for (i=0;i<DATS_MAX_BS_SESSIONS;i++) {
		if (s_bad_sectors_array[i].is_used == 0) {
			p_session = &(s_bad_sectors_array[i]);
			p_session->is_used = 1;
			break;
		}
	}

	return p_session;
}

static void DatsReleaseBadSectorSession(DATS_BAD_SECTOR_SESSION * p_bs_session)
{
	p_bs_session->is_used = 0;
}


/** DATS_ScanRegionForBadSectors private functions **/

/*
	
	the callback for scan region.
	its called by DatsEnumerateAreaChunks.
	it execute the operation for a successive chunk
	and tells the enumeration whether to call for more chunks.

	the operation: scan the chunk in a loop.
				 in each iteration:
				 1. call DatsScanStep and scan up to 65536 sectors.
				 2. calc the next location to scan
*/
static DATS_STATUS DatsRegionScanCb (LBA lba, unsigned long count, int is_last,
							 void *private_data, int* is_more_chunk_needed)
{

	DATS_STATUS status = DATS_STATUS_ERROR;
	DATS_SCAN_DATA *p_scan_data = (DATS_SCAN_DATA*) private_data ; 
	DATS_DEVICE_INFO *p_device ; 
	unsigned long size_of_area_to_scan ;  
	unsigned long size_scanned, current_size_scanned; 
	unsigned long cur_size_to_scan, lba_of_current_position ; 
	XI64 xlba_to_start_scan, xlba_of_current_position;
	unsigned long percent_left, update_count_delta , update_count = 0;
	long high;
	XI64 xsize_left, xpercent_left, xhundred, xnum_sectors; 

	XDEBUG_DEFINE_FUNC(DatsRegionScanCb); 
	p_device = p_scan_data->p_device; 
	/* 
	   if the region start offset is not in the chunk boundary, adjust the offset 
	   and continue the enumeration 
	*/
	if (count <= p_scan_data->region_start_offset) {
		p_scan_data->region_start_offset -= count ; 
	}else{/* do scan */

		/* calculate  the percent_left form the region to scan  - for the use of progress cb */
		XI64SetLong(&xhundred , 0, 100);
		XI64SetLong(&xsize_left, 0, p_scan_data->size_left);
		XI64SetLong(&xnum_sectors , 0, p_scan_data->p_region->num_sectors);
		/* percent_left = (size_left*100)/num_sectors */
		XI64Mul(&xpercent_left, &xsize_left, &xhundred);
		XI64Div(&xpercent_left, &xpercent_left, &xnum_sectors); 
		XI64GetLong(&xpercent_left, &high,&percent_left);
		/* calculate the absolute lba and the count of sectors to scan */	
		XI64SetLong(&xlba_to_start_scan, 0, lba + p_scan_data->region_start_offset); 
		size_of_area_to_scan = DatsGetSizeToScan(p_scan_data->size_left, 
												 count - p_scan_data->region_start_offset);
		/* first reoprt - at start */
		if (p_scan_data->size_left == p_scan_data->p_region->num_sectors){
			p_scan_data->cb_progress(lba + p_scan_data->region_start_offset, 100,
							     	p_scan_data->private_data);
		}
		/*  update scan progress every 1% of the requested region (approximately)
		update_count_delta = p_scan_data->p_region->num_sectors < 10000 ?
		                     100 : p_scan_data->p_region->num_sectors/100 ; */
		update_count_delta = p_scan_data->p_region->num_sectors/100 ;
		/*  update scan progress at least once  */
		if (update_count_delta > count ){
			update_count_delta = count;
		}
		/* 
		  as the start offset is relevant only for the first chunk, 
		  make it zero after the first chunk
		*/
		p_scan_data->region_start_offset = 0 ; 

		/* scan the chunk in loop :
		     if a bad sector encountered, report about bad sector
		     and continue scan from after the bad sector
		*/
		size_scanned = 0 ; 
		current_size_scanned = 0;
		XI64Set(&xlba_of_current_position, &xlba_to_start_scan);
		while (size_scanned < size_of_area_to_scan) {
		
			cur_size_to_scan = size_of_area_to_scan - size_scanned;
			status = DatsScanStep(p_device->containing_device_msd_dev_id,
								  &xlba_of_current_position, 
								  cur_size_to_scan, p_scan_data, &current_size_scanned) ;
			XERR_GO(DATS_STATUS_OK == status); 
			size_scanned += current_size_scanned;
			/* calculate the address of the next lba to scan */
			XI64SetLong(&xlba_of_current_position,0,size_scanned); 
			XI64Add(&xlba_of_current_position, 
				    &xlba_of_current_position, &xlba_to_start_scan); 

			/* call progress cb if needed */
			update_count += current_size_scanned;
			/* we scan at least 1% of the region and we didnt end */
			if ((update_count >= update_count_delta)&&(p_scan_data->size_left!=0)){ 
				/* percent_left = (size_left*100)/num_sectors */
				XI64SetLong(&xsize_left, 0, p_scan_data->size_left);
				XI64SetLong(&xnum_sectors , 0, p_scan_data->p_region->num_sectors);
				XI64Mul(&xpercent_left, &xsize_left, &xhundred); 
				XI64Div(&xpercent_left, &xpercent_left, &xnum_sectors); 
				XI64GetLong(&xpercent_left, &high,&percent_left);
				XI64GetLong(&xpercent_left, &high,&percent_left);
				
				XI64GetLong(&xlba_of_current_position, &high, &lba_of_current_position);
				p_scan_data->cb_progress(lba_of_current_position, percent_left,
									   	 p_scan_data->private_data);
				update_count -= update_count_delta;
			}
		}			
	}
	/* if 0 == size left, then stop the enumeration*/
	*is_more_chunk_needed = (0 != p_scan_data->size_left);

	if (!*is_more_chunk_needed){ /* last progress report for scan */
		XI64GetLong(&xlba_of_current_position, &high, &lba_of_current_position);
		p_scan_data->cb_progress(lba_of_current_position, 0,
								 p_scan_data->private_data);
	}
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}

static unsigned long DatsGetSizeToScan(unsigned long size_left, unsigned long count)
{
	unsigned long size_to_scan ; 
	
	if (DATS_MAX_SECTORS == size_left) 
	{
		size_to_scan = count ; 
	} else {
		size_to_scan = (size_left > count)? count : size_left ; 
	}
	return size_to_scan ; 
}


/*
   scan step:
   1. call to NAW function - NAW_ReadVerify - reading without actually getting the data.
       NAW_ReadVerify read the requested area and returns when it finds bad sector or
       when it ends to read.
    2. if bad sector was found - fix/map and report it.
    3. if not found - check the read operation didnt took more than DATS_SCAN_TIME_THRESHOLD
    4. return the size of the read area (till the bad sector or the whole area - up to 65536 sectors- 32MB)
*/
static DATS_STATUS DatsScanStep(MSD_DEVICE_ID msd_device_id, 
								  XI64 *lba_to_start_scan, 
								  unsigned long size_to_scan, 
								  DATS_SCAN_DATA * p_scan_data,
								  unsigned long* current_size_scanned)
{
	DATS_STATUS status = DATS_STATUS_ERROR;
	XI64 address_of_bad_sector ; 
	XI64 temp_64 ; 
	unsigned long size_scanned = 0 ;
	unsigned long actual_size_to_scan;
	unsigned long start_scan_time ; 
	unsigned long end_scan_time ; 
	int was_bad_sector_found = FALSE;  
	long high ; 
	unsigned long area_offset;
	DATS_AREA area ;
	LBA lba;	

	XDEBUG_DEFINE_FUNC(DatsScanStep); 
	/* NAW_ReadVerify can not handle more than 65536 sectors */
	actual_size_to_scan = (size_to_scan < 65536)? size_to_scan: 65536;
	/* start the time measurement */
	start_scan_time = X_NDS_OS_Get_Time_In_Ticks() / X_NDS_OS_Time_Tick_Per_Sec(); 
	status = DatsReadVerify(msd_device_id, p_scan_data->is_read_verify_supported, 
							lba_to_start_scan, actual_size_to_scan, &address_of_bad_sector, 
							&was_bad_sector_found);
	XERR_GO(DATS_STATUS_OK == status);
	if (TRUE == was_bad_sector_found) {
		/* 1. calculate the scanned size */
		XI64Sub(&temp_64,&address_of_bad_sector,lba_to_start_scan); 
		XI64GetLong(&temp_64, &high, &size_scanned); 
		size_scanned += 1; /* include the bad sector */
		/* 2. fix bad sector if needed */
		if (p_scan_data->should_fix){
			status = DatsWriteZero(msd_device_id, &address_of_bad_sector, 1);
			XERR_GO(DATS_STATUS_OK == status);
		}
		/* 3. map bad sector lba if needed */
		if (p_scan_data->should_map){/*look for the area in which the LBA is mapped to */
			status = DatsGetAreaAndRelativeLbaForAbsoluteLba(p_scan_data->p_device,
															 &address_of_bad_sector, 
															 &area, &temp_64);
			XERR_GO(DATS_STATUS_OK == status);
			XI64GetLong(&temp_64, &high, &area_offset);
		}else{ /* take the area from the scan param and calc the offset in the region */
			area.area_type = p_scan_data->p_region->area.area_type ; 
			strcpy(area.path_name, p_scan_data->p_region->area.path_name);
			area_offset = p_scan_data->p_region->offset; /* start region offset */
			/* adding scanned sectors */
			area_offset += (p_scan_data->p_region->num_sectors - p_scan_data->size_left); 
			area_offset += size_scanned - 1; /* adding scanned sectors of this step */
		}
		/* 4. report */
		XI64GetXsector(&address_of_bad_sector, &lba);
		p_scan_data->cb_bad_sector_found(lba, &area , area_offset, p_scan_data->is_read_verify_supported,
										 p_scan_data->private_data); 
	} else { /* no bad sector - check if it was a slow chunk */
		/* take end time */
		end_scan_time = X_NDS_OS_Get_Time_In_Ticks() / X_NDS_OS_Time_Tick_Per_Sec(); 
		size_scanned += actual_size_to_scan ; 
		/* if end time - start time > threshold report */
		if (end_scan_time - start_scan_time > DATS_SCAN_TIME_THRESHOLD) {
			XI64GetXsector(lba_to_start_scan,&lba);
			p_scan_data->cb_slow_chunk_found(lba, actual_size_to_scan, 
										   p_scan_data->private_data); 
		}
	}
	p_scan_data->size_left -= size_scanned ; 
	*current_size_scanned = size_scanned;
	
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}

static DATS_STATUS DatsReadVerify(MSD_DEVICE_ID msd_dev_id, int is_read_verify_supported,
							XI64 * lba, unsigned long count, XI64* address_of_bad_sector, 
							int * was_bad_sector_found)
{
	XSTATUS 		xstatus = XSTATUS_OK;
	DATS_STATUS 	status = DATS_STATUS_ERROR; 
	LBA 			current_lba;
	unsigned long 	buffer_size_in_sec, num_read, num_to_read, left;
	char 			*buff;
	char			*aligned_buff;

	XDEBUG_DEFINE_FUNC(DatsReadVerify); 

	if (is_read_verify_supported){
		xstatus = NAW_ReadVerify(msd_dev_id, lba, count, address_of_bad_sector, 
							 was_bad_sector_found);
		XERR_CHECK_RAISE(XSTATUS_OK == xstatus, status, DATS_STATUS_FAIL_TO_SCAN_AREA );
	}else{
		buffer_size_in_sec = ( count < READ_BUF_MAX_SIZE_SEC) ? count :READ_BUF_MAX_SIZE_SEC;
		buff =  malloc((buffer_size_in_sec + 1)*512); /* +1 for alignment */
		aligned_buff = (char*)(((((int)buff) + 511)/512)*512);
		num_read = 0;
		num_to_read = 0;
		left = count;
		XI64GetXsector(lba,&current_lba);
		do{
			num_read += num_to_read;
			current_lba += num_read;
			left = count - num_read;
			num_to_read = left < buffer_size_in_sec ? left : buffer_size_in_sec;
			xstatus = MSD_HIGH_Read(msd_dev_id , current_lba, aligned_buff, num_to_read);
		}while ((xstatus == XSTATUS_OK)&&(left));
			
		if (left){
			/* its estimation - the end of read failure*/
			XI64SetLong(address_of_bad_sector, 0, current_lba + num_to_read -1); 
			*was_bad_sector_found = 1;
		}
	}
	status = DATS_STATUS_OK;
	
XDEBUG_EXIT_POINT
	return status;
}

static int DatsIsReadVerifySupported(MSD_DEVICE_ID msd_dev_id)
{
	XSTATUS xstatus = XSTATUS_OK;
	XI64 address_of_bad_sector;
	XI64 lba0;
	int  was_bad_sector_found;
	
	XDEBUG_DEFINE_FUNC(DatsIsReadVerifySupported); 

	XI64SetLong(&lba0, 0, 0);

	xstatus = NAW_ReadVerify(msd_dev_id, &lba0, 1, &address_of_bad_sector, 
							 &was_bad_sector_found); 
	return (xstatus != XSTATUS_NOT_AVAILABLE);
}

static DATS_STATUS DatsWriteZero(MSD_DEVICE_ID msd_device_id, XI64* xlba, int count)
{
	XSTATUS xstatus = XSTATUS_OK;
	DATS_STATUS status = DATS_STATUS_ERROR;
	char	buff[1024];
	char* aligned_buff;
	LBA lba;
	int i;
	XDEBUG_DEFINE_FUNC(DatsWriteZero); 
	aligned_buff = (char*)(((((int)buff) + 511)/512)*512);
	memset(aligned_buff,0,512);

	XI64GetXsector(xlba,&lba);
	for (i = 0; i < count; i++) {
		xstatus = MSD_HIGH_Write(msd_device_id ,lba + i, aligned_buff, 1);
		XERR_CHECK_RAISE(XSTATUS_OK == xstatus, status, DATS_STATUS_FAILS_TO_WRITE_ZERO ) ; 
	}
	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}

/**  DATS_MapLbaToRegion private functions **/

/*
	the callback for finding LBA in area
	its called by DatsEnumerateAreaChunks.
	it execute the operation for a successive chunk
	and tells the enumeration whether to call for more chunks.

	operation: check if lba_to_map is in the current chunk and calulate the area offset
*/
static DATS_STATUS DatsFindLbaInAreaCb(LBA lba, unsigned long count ,int is_last,
								void *private_data, int* is_more_chunk_needed)
{
	FIND_REGION_OF_LBA *frld = (FIND_REGION_OF_LBA*) private_data; 
	LBA lba_to_map ; 
	XI64 sectors_to_add; 

	XI64GetXsector(frld->xlba_to_map,&lba_to_map); 
	/* if lba_to_map is in the chunk */
	if ((lba_to_map >= lba) && (lba_to_map < lba + count)) {
		XI64SetLong(&sectors_to_add, 0, lba_to_map - lba);
		frld->is_found = TRUE ; 
	} else {
		XI64SetLong(&sectors_to_add, 0, count);
	}
	/* update the area offset */
	XI64Add(frld->xarea_offset,frld->xarea_offset,&sectors_to_add); 

	if ((frld->is_found)||(is_last))
	{
		*is_more_chunk_needed = 0;     
	}else{
		*is_more_chunk_needed = 1; 
	}
	return DATS_STATUS_OK;

}

static DATS_STATUS DatsGetAreaAndRelativeLbaForAbsoluteLba(DATS_DEVICE_INFO *p_device, 
													XI64 *xlba, DATS_AREA * area, XI64* xarea_offset)
{
	DATS_STATUS status = DATS_STATUS_ERROR;
	DATS_AREA cur_area; 
	XTVFS_DISK_REGION_TYPE cur_region ; 
	FIND_REGION_OF_LBA frld ; 

	XDEBUG_DEFINE_FUNC(DatsGetAreaAndRelativeLbaForAbsoluteLba) ;

	frld.is_found = FALSE ; 
	frld.xarea_offset = xarea_offset ; 
	frld.xlba_to_map = xlba ; 

	/* check the lba in all region type beside PATH */
	for (cur_region = XTVFS_DISK_REGION_BOOT_SECTOR; cur_region < XTVFS_DISK_REGION_PATH ; 
		  ++cur_region ) {
		/* init args */
		cur_area.area_type = cur_region ; 
		XI64SetLong(frld.xarea_offset,0,0); 
		/* enumerate on the region with a specific callback */
		status = DatsEnumerateAreaChunks(p_device, &cur_area, DatsFindLbaInAreaCb, 
										 (void*)&frld) ;
		XERR_GO(DATS_STATUS_OK == status); 
		if (TRUE == frld.is_found) {
			break ; 
		}
	}
	/* if did not find LBA yet*/
	if (FALSE == frld.is_found) {
		/*go over all of the files in the system, and search for the lba */
		status =DatsfindLbaInFiles(p_device, "\\", &frld, &cur_area);
		XERR_GO(DATS_STATUS_OK == status); 
	}
	
	/* Set the value of the region. The value of the area offset is already set */
	if (TRUE == frld.is_found) {
		area->area_type = cur_area.area_type ; 
		strcpy(area->path_name, cur_area.path_name); 
	} else {
		XI64SetLong(frld.xarea_offset,0,0); 
		area->area_type = XTVFS_DISK_REGION_UNDEF; 
	}

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}

/* recursive function */
static DATS_STATUS DatsfindLbaInFiles(DATS_DEVICE_INFO *p_device, char *dir_path , 
                                          FIND_REGION_OF_LBA* frld , DATS_AREA * area){

	XTVFSSTATUS 		xtvfs_status ; 
	DATS_STATUS 		status = DATS_STATUS_ERROR;
	xtvfsStatusObject 	statobj ; 
	char				pattern[EMAXPATH]; 
	char				file_path[EMAXPATH]; 
	char				full_path[EMAXPATH];
	int					b_dir ;
	int					is_ends_with_slash;
	int					found = 0;

	XDEBUG_DEFINE_FUNC(DatsfindLbaInFiles) ;
	/* check and build full dir path */
	DatsGetFullPath(dir_path, p_device->drive_letter, full_path); 
	xtvfs_status = XTVFS_IsDir(full_path, &b_dir); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, 
					 DATS_STATUS_PATH_NOT_EXISTS); 
	XERR_CHECK_RAISE(b_dir == TRUE, status, DATS_STATUS_PATH_IS_NOT_A_DIRECTORY); 
	
	if ('\\' == full_path[strlen(full_path)-1]) {
		sprintf(pattern,"%s*",full_path); 
		is_ends_with_slash = 1; 
	} else {
		sprintf(pattern,"%s\\*", full_path); 
		is_ends_with_slash = 0; 
	}

	/* go over the files in the dir */
	area->area_type = XTVFS_DISK_REGION_PATH ; 
	xtvfs_status = XTVFS_GFirst(&statobj, pattern); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR ) ;
	do {
		if ('.' != statobj.fname[0])
		{
			/* init args */
			if (is_ends_with_slash){
				sprintf(file_path,"%s%s",dir_path,statobj.lfname); 
			} else {
				sprintf(file_path,"%s\\%s",dir_path,statobj.lfname); 
			}
			strcpy(area->path_name,file_path);
			XI64SetLong(frld->xarea_offset, 0, 0); 

			/* enumerate on the area with a callback */
			status = DatsEnumerateAreaChunks(p_device, area, DatsFindLbaInAreaCb, 
											 (void*)frld) ;
			XERR_GO(DATS_STATUS_OK == status);

			if (TRUE == frld->is_found) { /* if was found - exit */
				found = 1 ; 
			}else if (statobj.fattribute & ADIRENT){ /* if it dir - recoursive call  */
				status = DatsfindLbaInFiles(p_device, file_path ,frld , area);
				XERR_GO(DATS_STATUS_OK == status);
				if (TRUE == frld->is_found)/* if was found in the sub dir - exit  */
					found = 1 ; 
			}
		}
		xtvfs_status = XTVFS_GNext(&statobj); 
	} while ((XTVFS_SUCCEED == xtvfs_status) && (!found)); 
	xtvfs_status = XTVFS_GDone(&statobj); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, status, DATS_STATUS_ERROR ) ;

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}


/** DATS_OperateOnChunk private functions **/

/*
	the callback for wipe region (set with zeros) / map region to LBAs.
	its called by DatsEnumerateAreaChunks.
	it execute the operation for a successive chunk
	and tells the enumeration whether to call for more chunks.

	the operation: wipe /map the chunk according the requested region 
*/
static DATS_STATUS DatsOperationCb(LBA lba, unsigned long count, 
 										int is_last, void *private, 
 										int* is_more_chunk_needed)
{
	DATS_STATUS status = DATS_STATUS_ERROR;
	DATS_OPERATE_CHUNK *p_operation_data = (DATS_OPERATE_CHUNK*)private;
	int need_more; 
	LBA start_lba;
	XI64 xstart_lba;
	int count_to_operate;
	unsigned long area_offset;
	XDEBUG_DEFINE_FUNC(DatsBadSectorCb); 
	/* 
	   if the region start offset is not in the current chunk boundary, 
	   adjust the offset to the next chunk and continue the enumeration 
	*/
	if (count <= p_operation_data->chunk_start_offset) {
		p_operation_data->chunk_start_offset -= count ; 
	} else {
	
		start_lba = lba + p_operation_data->chunk_start_offset;
		count -= p_operation_data->chunk_start_offset;
		/* as we find the chunk of region start offset , set param with zero so it will be ignored */
		p_operation_data->chunk_start_offset = 0 ; 
		
		count_to_operate = (p_operation_data->size_left < count)? p_operation_data->size_left : count ;
		XI64SetLong(&xstart_lba, 0, start_lba);
		/* perform wipe of contiguous area */
		if (p_operation_data->operation == E_DATS_CHUNK_OPERATE_WIPE){
			status = DatsWriteZero( p_operation_data->p_device->containing_device_msd_dev_id, 
							   &xstart_lba, count_to_operate);					   
			XERR_GO(DATS_STATUS_OK == status);
		}
		/* report by callback */
		area_offset = p_operation_data->p_region->offset; /* start region offste */
		/* the current offset to report */
		area_offset += p_operation_data->p_region->num_sectors - p_operation_data->size_left; 
		p_operation_data->cb_chunk(start_lba, area_offset, count_to_operate, p_operation_data->private_data);
		p_operation_data->size_left -= count_to_operate;
	}

	if (p_operation_data->size_left > 0) 
	{
		need_more = 1;
	}else{
		need_more = 0;	
	}
	*is_more_chunk_needed = need_more;

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;
}


/** DATS_PrintFreeSpace private functions **/
     
/*
	go over the logical partiiton's fat (dfat or vfat) and report on every free contiguous chunck 
*/
static void DatsFatPrintFree(LPARTITION *plpart)
{
	int			    m, chunk_len = 0, first = 1;
	XULONG			cluster, previous_cluster = 0;
	CLUSTERTYPE		value;
	XULONG			cl[10], ch_len[10], count_free = 0;

	if (plpart->partition_type == DATA_PARTITION ){
		printf("\n****  Start DFAT free chunks check  ****\n");
		printf(" cluster size in sectors = 64\n");
	}else{
		printf("\n****  Start VFAT free chunks check  ****\n");
		printf(" cluster size in sectors = 3008\n");
	}
	printf(" Num Clusters        =  %lu\n", plpart->maxfindex);
	if (plpart->known_free_clusters == -1){
		printf(" Known Free Clusters =  not available\n");
	}else{
		printf(" Known Free Clusters =  %lu \n",plpart->known_free_clusters);
	}
  	printf(" Free Contig Base    =  %lu\n",plpart->free_contig_base);
	if (plpart->free_contig_pointer != -1){
		printf(" Free Contig Pointer =  %lu\n",plpart->free_contig_pointer);
	}else{
		printf(" Free Contig Pointer =  not available\n");
	}
    printf(" Free Dir Base       =  %lu\n",plpart->free_dir_base);
	printf("****************************************\n");
    printf("free space list:\n");
	printf("  Start cluster 	 Count\n");

 	/* go over the fat and report free contiguous chunck */
	m=0;			
	first = 1;
	for(cluster = 2; cluster <= plpart->maxfindex; cluster += 1) {  /* Loop on FAT clusters */
		pc_faxx(plpart, cluster, &value);
		if (IsFree(value))
		{
			if (first) {
				/* first cluster in a chunk */
				previous_cluster = cluster;
				chunk_len = 1;
				first = 0;
				continue;
			}
			if (cluster == previous_cluster + chunk_len) {
				/* next cluster in a chunk */
				chunk_len++;
				continue;
			}
		}else {
			if (!first) {
				/* chunk ended */
				cl[m] = previous_cluster;
				ch_len[m] = chunk_len;
				m++;
				if (m > 0)
				{
					printf("%10lu:       %10lu\n", cl[0],ch_len[0]);
					count_free += ch_len[0];
					m = 0;
				}
				first = 1;
			}
		}
	}
	if (!first) {
		/* chunk ended due to end of FAT */
		cl[m] = previous_cluster;
		ch_len[m] = chunk_len;
		printf("%10lu:       %10lu\n", cl[0],ch_len[0]);
		count_free += ch_len[0];
	}
	printf(" Count of free clusters = %lu\n", count_free);
}


/** DATS_Copy private functions **/
static DATS_STATUS DatsCopyFile(char *driveLetter, DATS_REGION *pSource, DATS_REGION *pTarget){

	int 			CHUNK_SIZE = 1024*1024;
	int 			ret;
	DATS_STATUS 	status = DATS_STATUS_ERROR;
	int 			source_handle, target_handle;
	char 			*p_buffer = (char*)malloc(CHUNK_SIZE);
	unsigned long 	num_bytes_read;
	int 			reached_EOF = 0;
	unsigned long	total_bytes = 0;
	int 			iterations_count;
	XDEBUG_DEFINE_FUNC(DatsCopyFile); 

	p_buffer = (char*)(((((unsigned int)p_buffer)+ 511)/512)*512);

	printf("Copying source file:  %s to target file:  %s \n", pSource->area.path_name, pTarget->area.path_name);

	ret = DatsCopyOpen(driveLetter, pSource, 1, &source_handle);
	XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_OPEN_FILE);
	ret = DatsCopyOpen(driveLetter, pTarget, 0, &target_handle);
	XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_OPEN_FILE);

	iterations_count = 0;
    while (reached_EOF == 0)
    { 
		ret = DatsCopyRead(source_handle, pSource->area.area_type, p_buffer, CHUNK_SIZE, &num_bytes_read);
		XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_READ_FILE);
		if (num_bytes_read < CHUNK_SIZE) /* reached EOF */
		{
			reached_EOF = 1;
		}
		if (num_bytes_read){
			ret = DatsCopyWrite(target_handle, pTarget->area.area_type, p_buffer, num_bytes_read);
			XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_WRITE_FILE);
		}
		total_bytes += num_bytes_read;
		if (iterations_count % 15 == 0){
			fprintf(stderr, "Progress report:   copied bytes:  %lu\r", total_bytes);
			fflush(stderr); /* it seemed like printf dosnt actually print until there is \n.
					    in our print we use \r - so we force the print display ourself */
		}
		iterations_count++;
    }
	printf("Total bytes:  %lu\n", total_bytes);

	ret = DatsCopyClose(source_handle, pSource->area.area_type);
	XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_CLOSE_FILE);
	ret = DatsCopyClose(target_handle, pTarget->area.area_type);
	XERR_CHECK_RAISE(TRUE == ret, status, DATS_STATUS_CANT_CLOSE_FILE);

	status = DATS_STATUS_OK; 
XDEBUG_EXIT_POINT
	return status ; 

}

static int DatsCopyIsFile(DATS_REGION *pSource, DATS_REGION *pTarget){

	/* if both source and target are files (of xtvfs or other) */
	if (((pSource->area.area_type == XTVFS_DISK_REGION_PATH)
	     ||(pSource->area.area_type == XTVFS_DISK_REGION_UNDEF))
	  &&((pTarget->area.area_type == XTVFS_DISK_REGION_PATH)
	     ||(pTarget->area.area_type == XTVFS_DISK_REGION_UNDEF))){
	   	return TRUE;
	}else{
		return FALSE;
	}
}

static int DatsCopyOpen(char *driveLetter, DATS_REGION *pFileRegion, int isSource, int *handle){

	XTVFSSTATUS 	status;
	int				flags;	
	int 			mode = 0;
	int				ret = FALSE;
	int 			isStream;
	char			full_path[EMAXPATH]; 
	XDEBUG_DEFINE_FUNC(DatsCopyOpen); 

	if (pFileRegion->area.area_type == XTVFS_DISK_REGION_PATH){ /* xtvfs */

		if (isSource){
			flags = XFS_MODE_RD_ONLY;
		}else{
			flags = XFS_MODE_RDWR | XFS_MODE_CREATE;
		}
		isStream = FileNameIsStream(pFileRegion->area.path_name, strlen(pFileRegion->area.path_name));
		if (isStream){
			flags |= XFS_MODE_VFS;
		}
		DatsGetFullPath(pFileRegion->area.path_name, driveLetter, full_path); 		
		status = XTVFS_Open(full_path, (long)flags, 0, handle); 
		XERR_CHECK_RAISE(status ==  XTVFS_SUCCEED, ret, FALSE);

	}else{ /* not xtvfs PATH, can be any other area, assuming user entered OS path */
		if (isSource){
			flags = O_RDONLY | O_LARGEFILE;
		}else{
			flags = O_CREAT | O_RDWR | O_LARGEFILE;
			/* mode added as per Fusion Architecture Rules doc*/
			mode =  S_IRUSR |S_IWUSR;
		}
		*handle = open(pFileRegion->area.path_name, flags, mode);
		XERR_CHECK_RAISE(*handle >= 0, ret, FALSE);
	}

	ret = TRUE ; 
XDEBUG_EXIT_POINT 
	return ret;
}

static int DatsCopyRead(int handle, XTVFS_DISK_REGION_TYPE regType, char * pBuff, unsigned long numBytes, 
			unsigned long *numBytesRead){

	int		ret = FALSE;
	XDEBUG_DEFINE_FUNC(DatsCopyRead); 

	if (regType == XTVFS_DISK_REGION_PATH){ /* xtvfs */
		*numBytesRead = XTVFS_Read(handle, pBuff, numBytes);
	}else{
		*numBytesRead = read(handle, pBuff, numBytes);
	}
	XERR_CHECK_RAISE(*numBytesRead >= 0, ret, FALSE);
	ret = TRUE ; 
XDEBUG_EXIT_POINT 
	return ret;

}

static int DatsCopyWrite(int handle, XTVFS_DISK_REGION_TYPE regType,  char * pBuff, unsigned long numBytes){

	int 	num_bytes_written;
	int		ret = FALSE;
	XDEBUG_DEFINE_FUNC(DatsCopyWrite); 

	if (regType == XTVFS_DISK_REGION_PATH){ /* xtvfs */
		num_bytes_written = XTVFS_Write(handle, pBuff, numBytes, 0);
	}else{
		num_bytes_written = write(handle, pBuff, numBytes);
	}
	XERR_CHECK_RAISE(num_bytes_written == numBytes, ret, FALSE);
	
	ret = TRUE ; 
XDEBUG_EXIT_POINT 
	return ret;
}

static int DatsCopyClose(int handle, XTVFS_DISK_REGION_TYPE regType){

	XTVFSSTATUS 	status;
	int 			ret = FALSE;
	XDEBUG_DEFINE_FUNC(DatsCopyClose); 

	if (regType == XTVFS_DISK_REGION_PATH){ /* xtvfs */
		status = XTVFS_Close(handle);
		XERR_CHECK_RAISE(status ==  XTVFS_SUCCEED, ret, FALSE);
	}else{
		handle = close(handle);
		XERR_CHECK_RAISE(handle == 0, ret, FALSE);
	}
	
	ret = TRUE ; 
XDEBUG_EXIT_POINT 
	return ret;
}


/** general **/

/* translates handle to a device */
static DATS_DEVICE_INFO * DatsHandleToDevice(DEVICE_HANDLE handle) {
	XDEBUG_ASSERT(handle != INVALID_DEVICE_HANDLE && 
		handle-1 < (sizeof(s_device_info_array)/sizeof(s_device_info_array[0])) );

	return &(s_device_info_array[handle-1]);
}

static int DatsIsVerbose(void)
{
	return s_dats_verbose;
}


/* validate the region size and update num_sectors according to the area size*/
static DATS_STATUS DatsCheckAndUpdateRegion(DEVICE_HANDLE handle ,DATS_REGION *p_region)
{
	XDEBUG_DEFINE_FUNC(DatsCheckAndUpdateRegion)
	DATS_STATUS 			status = DATS_STATUS_ERROR;
	unsigned long 			area_size; 

	status = DATS_GetAreaSizeInSec(handle, &p_region->area, &area_size); 
	XERR_GO(DATS_STATUS_OK == status); 

	/* 
	   DATS_MAX_SECTORS means "from offset until end of area" .
	   update region num sector up to the limit of area size 
	*/
	if (p_region->num_sectors == DATS_MAX_SECTORS){ 
		p_region->num_sectors =  area_size - p_region->offset;
	}

	/* validate input */
	XERR_CHECK_RAISE(p_region->offset <= area_size , status, DATS_STATUS_INVALID_INPUT);
	XERR_CHECK_RAISE((p_region->num_sectors + p_region->offset) <= area_size , status, 
				 DATS_STATUS_INVALID_INPUT);

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
	return status;

}


static void DatsGetFullPath(char * path_name, char* drive_letter, char *full_path_name){

	if ('\\' == path_name[0]) /* start with slash */
	{
		sprintf(full_path_name, "%s%s", drive_letter, path_name); 
	}else{
		sprintf(full_path_name, "%s\\%s", drive_letter, path_name); 
	}
	
}

/*---------------------------------------------------------------------------*/
static int FileNameIsStream(const char *pname, int len)
/*!<
  \Description: Checks, if name has extension .STR or .str
  \Parameters: 
      \- pname	: in : name
      \- len	: in : length of name
  \Returns: 1, if name has extension .STR or .str
			0 othewise
\*---------------------------------------------------------------------------*/ 
{
	if(len > 4) {
		char const * ext = &pname[len - 4];
		if(!strncmp(ext, ".str", 4) || !strncmp(ext, ".STR", 4)) {
			return 1;
		}
	}
	return 0;
}

/*---------------------------------------------------------------------------*/
static int FileIsExtent(const char *pname, int len)
/*!<
  \Description: Checks, if name has extension .EXT or .EXN
  \Parameters: 
      \- pname	: in : name
      \- len	: in : length of name
  \Returns: 1, if name has extension .EXT or .EXN
			0 otherwise
\*---------------------------------------------------------------------------*/ 
{
	if(len > 4) {
		char const * ext = &pname[len - 4];
		if(!strncmp(ext, ".EXT", 4) || !strncmp(ext, ".EXN", 4) || !strncmp(ext, ".EXC", 4)) {
			return 1;
		}
	}
	return 0;
}

/** lsfiles -  private functions. not supported yet**/


/*
	go over the requested files and for each check the fie and print information.
	if isRecursive is true - go over the sub-dir recursively 
	if DatsIsVerbose is true - print more details about the chunks (contiguous clusters) 
						  and the extent.

	note: when reading the extent assuming little endian
*/


/* missing +1 for "chunk at abs sector"  - need to check the calculation.... */
static DATS_STATUS DatsListFilesInPath(DATS_DEVICE_INFO *p_device, char * start_dir,int isRecursive,file_cb cb_file,void* private)
{
	DATS_STATUS dats_status = DATS_STATUS_ERROR ;
	XTVFSSTATUS xtvfs_status ; 
	int 			 ppartno;
	xtvfsStatusObject ls_object ;
	int			is_ends_with_slash; 
	char		full_path[EMAXPATH]; 
	char		pattern[EMAXPATH]; 
	XDEBUG_DEFINE_FUNC(DatsListFilesInPath); 
	
	/* get ppartno */
	if (NULL == pc_parseppart(&ppartno,p_device->drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound"); 
	}

	if ('\\' == start_dir[strlen(start_dir)-1]) {
		is_ends_with_slash = 1; 
		sprintf(pattern,"%s*.*",start_dir); 
	} else {
		is_ends_with_slash = 0; 
		sprintf(pattern,"%s\\*.*",start_dir); 
	}
	xtvfs_status = XTVFS_GFirst(&ls_object,pattern); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
	/* go over the files in the dir */
	do {
		if ('.' != ls_object.fname[0]) {
			
			if (is_ends_with_slash) {
				sprintf(full_path,"%s%s",start_dir,ls_object.lfname); 
			} else {
				sprintf(full_path,"%s\\%s",start_dir,ls_object.lfname); 
			}
            if (!(ls_object.fattribute & ADIRENT)){ /* its a file */
				/* print file name */
	            //cb_file(full_path,private);
				printf("***** full_path  = %s \n", full_path);
				
				/* go over the FAT chain in the and print:
					1. file size 
					2. if Verbose flag was set- chunks (contiguous clusters) details
				*/
				ProcessFile(full_path, p_device->partition_start); // WHO HANDLE DIR ??????????????????????
				/* 
				     check the file in the FAT (and EXTENT for stream)
				     prints:
				     1. errors
				     2. if hole was found  
				     3. if Verbose flag was set- extent information
				*/
				DatsAnalizeFile(full_path , ppartno); 
				printf("******************* \n\n");
            }else{ /* its a directory */
            	if (isRecursive){
					DatsListFilesInPath(p_device, full_path, isRecursive, cb_file, private); 		
				}
			}
		}
	} while (!XTVFS_GNext(&ls_object)); 
	
	xtvfs_status = XTVFS_GDone(&ls_object); 
	XERR_CHECK_RAISE(XTVFS_SUCCEED == xtvfs_status, dats_status,DATS_STATUS_ERROR); 
	
	dats_status = DATS_STATUS_OK ; 
	XDEBUG_EXIT_POINT
		return dats_status; 
}


static unsigned long GetFsizeRoundedUpToCluster (DROBJ * pobj) 
{
	unsigned long	cl_size_minus_1 ; 
	XI64			size_from_dirent_rounded_up_to_cluster;
	unsigned long	fsize_in_clusters = 0;
	long			high ; 

	cl_size_minus_1 = pobj->plpart->bytespcluster - 1;
	XI64SetLong(&size_from_dirent_rounded_up_to_cluster, 0L, cl_size_minus_1);
	XI64Add(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster, 
			&pobj->finode->fsize);
	XI64Div(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster,
			&pobj->plpart->xbytespcluster);
	XI64GetLong(&size_from_dirent_rounded_up_to_cluster, &high, &fsize_in_clusters);
	return fsize_in_clusters ; 
}

/* assuming little endian */ 
static unsigned long DatsToDword(byte * from)
{
	/* little endian */
	dword res;
	res =   ( *(from + 0)  );
	res |= ((dword)( *(from  + 1) ) << 8L);
	res |= ((dword)( *(from  + 2) ) << 16L);
	res |= ((dword)( *(from  + 3) ) << 24L);
	return(res);


/*  big endian - Similar to a number written on paper 
    dword res;
    res =	( *(from+3)  );
    res |= ((dword)( *(from  + 2) ) << 8L);
    res |= ((dword)( *(from  + 1) ) << 16L);
    res |= ((dword)( *(from  + 0) ) << 24L);
    return(res);
*/

}

/* 

	the function look for the cluster in the EXTENT file.
	the function assumes we walk on the FAT chain and for each cluster call her
	so we walk on the FAT and the EXTENT respectively.
	DATS_EXTENT_ENUMERATION_PARAMS holds the information from the last call 

	if hole was found - print information
	if Verbose flag was set - print extent information
	note: when reading the extent assuming little endian
	
	return num clusters that were skipped in correct iteration 
*/
static int FindClusterInExtent(xtvfsFile handle,LPARTITION * plpart,
							   CLUSTERTYPE fat_cluster,
							   DATS_EXTENT_ENUMERATION_PARAMS* enum_params)
{
	int skipped; 
	int num_read ; 
	byte buf[10]; 
	unsigned long offset, holeSize = 0 ; 
	unsigned long lba_start, holeStart, chuckSize ;
	int isHole = 0;

	/* 
		not first time -check fat_cluster is in the range of the current extent entry 
		note: in the current entry the previous  fat_cluster was found 
	*/
	if (!enum_params->isFirstIteration) {
		if (	(enum_params->first_cluster_start 
			  + (enum_params->second_offset_in_clusters 
			      - enum_params->first_offset_in_clusters)   > fat_cluster) 
			&&	(fat_cluster >= enum_params->first_cluster_start)) 
		{
			if (fat_cluster > enum_params->last_cluster_requested ) {
				skipped = (int) (fat_cluster - enum_params->last_cluster_requested); 
				enum_params->last_cluster_requested = fat_cluster ; 
				return (skipped); 
			} else {
				return -1 ; 
			}
		}
	} 
	/* if first time - read first entry */
	if (enum_params->isFirstIteration) {
		skipped = 0 ; 
		po_read(handle,buf, 8,&num_read); 
		if (8 != num_read) {
			return -1 ; 
		}
		/* assuming little endian */
		offset = DatsToDword(buf); 
		lba_start = DatsToDword(&buf[4]); 

		enum_params->first_cluster_start = pc_sec2cluster(plpart, lba_start); 
		enum_params->first_offset_in_clusters = offset / 3008 ; 
		
	} else { /* save last entry */
		enum_params->first_cluster_start = enum_params->second_cluster_start ; 
		enum_params->first_offset_in_clusters = enum_params->second_offset_in_clusters ; 
		skipped = (enum_params->second_offset_in_clusters - enum_params->first_offset_in_clusters) 
			     - (enum_params->last_cluster_requested - enum_params->first_cluster_start); 
	}
	enum_params->isFirstIteration = 0; 
	while (1) {
		
		/* read the next entry in the extent */
		po_read(handle,buf, 8,&num_read); 
		if (8 != num_read) {
			return -1 ; 
		}
		offset = DatsToDword(buf); 
		lba_start = DatsToDword(&buf[4]); 
		enum_params->second_cluster_start = pc_sec2cluster(plpart, lba_start); 
		enum_params->second_offset_in_clusters = offset / 3008 ; 
		/* 	
			if the fat_cluster is in the range of the current extent entry 
			second_offset_in_clusters -first_offset_in_clusters = num contiguous 
			clusters from first_cluster_start .
		*/
		if (	(enum_params->first_cluster_start 
			  + (enum_params->second_offset_in_clusters - enum_params->first_offset_in_clusters) 
              > fat_cluster) 
			&&	(fat_cluster >= enum_params->first_cluster_start)) 
		{
			/* if hole was found before - print information */
			if (isHole) {
				holeStart = enum_params->first_offset_in_clusters-holeSize;
				holeSize += fat_cluster - enum_params->first_cluster_start;
				printf("Hole was found in the EXTENT, start=%lu, length=%lu\n",holeStart,holeSize);
				chuckSize = enum_params->second_cluster_start - fat_cluster;
			}
			else {
				chuckSize = enum_params->second_offset_in_clusters-enum_params->first_offset_in_clusters;
			}
			/* if Verbose flag was set - print extent information */
			if (DatsIsVerbose()) {
				printf("FAT cluster %lu in the EXTENT [offset/3008 ,cluster]: "
					   "1st [%lu,%lu] 2nd [%lu,%lu]  length=%lu", fat_cluster,
					enum_params->first_offset_in_clusters, enum_params->first_cluster_start,
					enum_params->second_offset_in_clusters, enum_params->second_cluster_start,
					chuckSize);

				if (chuckSize > CHUNK_THRESHOLD_PRINT) {
					printf("   *****\n");
				}
				else {
					printf("\n");
				}
			}
			enum_params->last_cluster_requested = fat_cluster ; 
			return (skipped + enum_params->last_cluster_requested - enum_params->first_cluster_start);
		/* 
			fat_cluster wasn't found yet - means that the current entry is a hole
			(when doing GC - the file chain in the FAT is update as oppose to the file extent)
			note: the function assumes we walk on the FAT and the EXTENT respectively 
			        (we at the same location in the file).
		*/
		} else { 
			isHole = 1;
			skipped += enum_params->second_offset_in_clusters - enum_params->first_offset_in_clusters; 
			holeSize += enum_params->second_offset_in_clusters - enum_params->first_offset_in_clusters; 
		}
		enum_params->first_cluster_start = enum_params->second_cluster_start ; 
		enum_params->first_offset_in_clusters = enum_params->second_offset_in_clusters ; 
	}
}
static int IsExtFileEnd(xtvfsFile handle, DATS_EXTENT_ENUMERATION_PARAMS * enum_params) 
{
	int num_read ; 
	byte buf[10]; 
	XDEBUG_DEFINE_FUNC(IsExtFileEnd)
	po_read(handle,buf, 8,&num_read); 
	if (8 == num_read) {
		return (0);
	} else {
		if (enum_params->last_cluster_requested == enum_params->second_cluster_start-1) {
			return 1 ; 
		} else {
			return 0 ;
		}
	}
	XDEBUG_ASSERT_ZERO("Conditions do not comply with all cases"); 
	return 0 ; 
}

/*
	check that :
	1. file size in cluster and size from the FAT are even
	2. the last entry in the chain is terminated
	3. for stream file - EXTENT and FAT are the same
	
	prints:
	1. if there is an error
	2. in FindClusterInExtent :
		2.1 if hole was found  
		2.2 if Verbose flag was set print extent information
		
	note: when reading the extent assuming little endian
*/
static DATS_STATUS DatsAnalizeFile(char *filename, int ppartno) 
{
	int	isFATbiggerThanExtentPrinted = 0 ;
	int ret = 0; 
	int clusters_skipped ; 
	CLUSTERTYPE fat_cluster;
	CLUSTERTYPE last_chain_cluster ; 
	CLUSTERTYPE last_cluster_entry ; 
//	CLUSTERTYPE lastClusterInCurrentExtentChunk ; 
	XTVFSSTATUS status ;
	int drobjAllocated = 0; 
	int fileOpened = 0 ; 
	DROBJ *pobj = 0;
//	long high ; 
	unsigned long	num_clusters = 0;
	unsigned long	fsize_in_clusters = 0;
	char			ExtFileName[EMAXPATH]; 
	xtvfsFile		extent_handle ; 
	DATS_EXTENT_ENUMERATION_PARAMS enum_params ; 
	XDEBUG_DEFINE_FUNC(DatsAnalizeFile); 

	ARGSUSED_INT(ret);

	memset(&enum_params, 0, sizeof(enum_params)); 
	enum_params.isFirstIteration = 1 ; 
 
	status = pc_fndnode(filename, &pobj, ILLEGAL_CONTEXT);
	XERR_GO(XTVFS_SUCCEED == status); 
	drobjAllocated = 1 ; 

	last_chain_cluster = 1 ; 
	fat_cluster = pc_finode_cluster(pobj->plpart, pobj->finode);

	/* Round up fsize to cluster boundary and find how many bytes the file should occupy in the FAT. */
	fsize_in_clusters = GetFsizeRoundedUpToCluster(pobj); 
	
	/* 
		count num of cluster in the file
		 - for data file go over the FAT
		 - for stream file go over the EXTENT too (and check matching)
	*/
	if (STREAM_PARTITION != pobj->plpart->partition_type) {
		while (fat_cluster)
		{	
			if (0 == pc_clnext(pobj->plpart, fat_cluster)) {
				last_chain_cluster = fat_cluster ; 
			}
			fat_cluster = pc_clnext(pobj->plpart, fat_cluster);
			num_clusters++;
		}	
	} else {
		/* open extent file */
		ret = BuildExtFileName(filename, ExtFileName, DEFAULT_EXTENT_FILE_BASE(PPARTNO_TO_DISKNO(ppartno)));
		XDEBUG_ASSERT(0 == ret); 
		ret = po_open(ExtFileName, PO_RDONLY, PS_IREAD, ILLEGAL_CONTEXT, &extent_handle);
		XDEBUG_ASSERT(0 == ret);
		fileOpened = 1 ;
		while (fat_cluster) {
		/* while not end of chain 
			1. get next entry in extent until found cluster.
			1.5 if not found in extent, ERROR
			2. get next cluster
			3. increase num_clusters
		*/
			if (!isFATbiggerThanExtentPrinted) {
				clusters_skipped = FindClusterInExtent(extent_handle, pobj->plpart,fat_cluster, &enum_params) ;
				if (-1 == clusters_skipped) {
					isFATbiggerThanExtentPrinted = 1 ; 
					printf("file %s has FAT larger than extent \n", filename) ; 
					printf("extent entry not found in extent at chain index %lu, cluster number = %lu\n", 
						num_clusters, fat_cluster) ; 
				}
			}
			if (0 == pc_clnext(pobj->plpart, fat_cluster)) {
				last_chain_cluster = fat_cluster ; 
			}
			fat_cluster = pc_clnext(pobj->plpart, fat_cluster);
			++num_clusters ; 
		}
		/* if next in extent is not zero - ERROR */
		if ( !IsExtFileEnd(extent_handle,&enum_params)) {
			printf("file %s has FAT smaller than extent\n", filename) ; 
			printf("	number of clusters in chain = %lu\n", num_clusters); 
			printf("	last cluster in FAT chain=%lu\n",last_chain_cluster); 
			printf("	extent first cluster=%lu, extent first offset=%lu\n", 
				enum_params.first_cluster_start,
				enum_params.first_offset_in_clusters
				); 
			printf("	extent second cluster=%lu, current extent second offset=%lu\n", 
				enum_params.second_cluster_start,
				enum_params.second_offset_in_clusters
				); 

		}
	}
	/* compare file size and size from the FAT*/
	if (	(fsize_in_clusters != num_clusters) 
		&&	!(pobj->finode->fattribute & ADIRENT)
		) {
		printf("file %s has file size different than FAT chain\n", filename) ; 
		printf("	fsize in clusters = %lu, num clusters by FAT= %lu\n", fsize_in_clusters, num_clusters); 
	}
	/* find if the last entry in the chain is marked as free */
	if (1 != last_chain_cluster ) {
		pc_faxx(pobj->plpart,last_chain_cluster,&last_cluster_entry); 

		/* if last entry is not chain terminated, notify */
		if ( last_cluster_entry != 0x0FFFFFFFul) {
			printf("file %s has an open FAT chain\n", filename) ; 
		}
	}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (1 == drobjAllocated ) {
		pc_freeobj(pobj);
	}
	if (1 == fileOpened) {
		po_close(extent_handle); 
	}
	return status ; 
}













































static XSTATUS HandleEvent(int drivno, unsigned long location, unsigned long count)
{
	return 0;
}



/*
	open file and print information
	regarding it size in the FAT (and chunks in case of verbose) 
*/
XSTATUS ProcessFile(char *fileName, unsigned long partition_start)
{
	XSTATUS		status = XSTATUS_OK;
	xtvfsFile	handle;
	PC_FILE *	pfile;
	int			isStream = 0;
	xtvfsMode	mode;

	isStream = FileNameIsStream((const char *)(fileName), strlen(fileName));
	mode = XFS_MODE_RDWR;
	if (isStream) {
		mode |= XFS_MODE_VFS;
	}
	status = XFS_Open (fileName, mode , 0, &handle);
   	if (XTVFS_SUCCEED != status) {
		XDBG_Printf("ProcessBS2ile: XFS_Open failed stat=0x%x !!!!!\n", status);
		return status;
	}
	if ( (pfile = pc_fd2file(handle, 0)) == 0) {
		return X_ERROR ;
	}
		status = PrintFAT(pfile->pobj, partition_start);
	XTVFS_Close(handle);
	return status;
}


/* 
	for a given file (DROBJ) go over it clusters chain in the FAT 
	print: 
	1. file size 
	2. fat chain size
	3. if Verbose flag was set - print chunks (contiguous clusters) details
*/
XSTATUS PrintFAT(DROBJ *p, unsigned long partition_start)
{
	unsigned long	file_size;
	FINODE *pi;
	LPARTITION *plpart;
	CLUSTERTYPE cl;
	int chunk_len;
	unsigned long cluster, previous_cluster; 
	XSECTOR 	  chunk_start_sector, chunk_end_sector;
	unsigned long count, current_size, total_count;
	unsigned long chunk_offset, next_sector_for_ecc_creation;
	unsigned long event_count, event_offset, event_interval;
	unsigned long total_clusters=0, low;
	long high;
	XSTATUS res;
	XI64 tmp1, tmp2;

	/* for future use */
	event_count = 1;
	event_offset = 0x7fffffff;
	event_interval = 1;
	
	plpart = p->plpart;
	pi = p->finode;
	total_count = 0;
	/* get LSB and MSB of file size */
	XI64GetLong(&pi->fsize, &high, &file_size);
	printf("filesize in bytes = %ld : %lu \n",high,file_size);
	current_size = high<<23;  /* move lower 9 bits to be msb emulating  high:0 >> 9 -> high */
	current_size += (file_size+511)>>9;
	printf("filesize in sectors = %lu \n",current_size);

	current_size = 0;

	/* find the first cluster of the file */
	cl= pc_finode_cluster(plpart, pi);
	if (cl < 2) {
		/* error -> abort this entry */
		XDBG_Printf("addBS2file: cl<2 size is %u, starting cluster is %u !!!!!\n",
				file_size,cl);
		return XSTATUS_PARAM_ERROR;	
	}
	chunk_len = 1;	/* file size is at least one cluster */
	chunk_offset = event_offset;
	/* convert file size to sectors */
	high = 0;
	if (file_size%512) {
		high = 1;
	}
	file_size = file_size/512 + high;
	cluster = cl;
	previous_cluster = cluster;
	while( cluster != 0 ){
		current_size += plpart->secpalloc;
		/* find contiguous clusters */
		cluster = pc_clnext(plpart, cluster);
		if (cluster == previous_cluster+chunk_len) {
			chunk_len++;
		}else {
			total_clusters +=chunk_len;
			/* not contiguous any more */
			chunk_start_sector = pc_cl2lba(plpart,previous_cluster);
			if (chunk_start_sector == 0) {
				XDBG_Printf("XtvSpoil Enumcb: problem in pc_cl2lba!!!!!\n");
				return X_ERROR;	
			}
			chunk_end_sector = chunk_start_sector + plpart->secpalloc * chunk_len -1;
			/* if Verbose flag was set - print chunk information */
			if (DatsIsVerbose()) {
				printf("      chunk start at cluster = %lu, sectors =" XSECTOR_FORMAT_STRING 
								" : " XSECTOR_FORMAT_STRING ",   number of clusters =%d",
						previous_cluster, chunk_start_sector, chunk_end_sector,chunk_len);
				if (chunk_len > CHUNK_THRESHOLD_PRINT) {
					printf("   *****\n");
				}
				else {
					printf("\n");
				}
			}
			printf("      chunk at abs sector = " XSECTOR_FORMAT_STRING ":" XSECTOR_FORMAT_STRING "\n",
					chunk_start_sector+ partition_start, chunk_end_sector + partition_start);
			/* make ecc error on this area */
			if (current_size > file_size) {
				/* last chunk */
				chunk_end_sector -= current_size - file_size;
			}
			next_sector_for_ecc_creation = chunk_start_sector + chunk_offset;
			if ( next_sector_for_ecc_creation <= chunk_end_sector) {
				/* next ECC error address in current chunk */
				/* find how many  in chunk */
				count = (chunk_end_sector - next_sector_for_ecc_creation + 1) / event_interval;
				if ((chunk_end_sector - next_sector_for_ecc_creation + 1) % event_interval) {
					count++;
				}
				if (total_count + count > event_count) {
					count = event_count - total_count;
				}
				res = HandleEvent(0, next_sector_for_ecc_creation+partition_start, count);
				if (res) {
					return res;
				}
				total_count += count;
				if (total_count>=event_count) {
					break;
				}
				next_sector_for_ecc_creation += event_interval*(count-1);
				/* next chunk offset */
				chunk_offset = event_interval - (chunk_end_sector - next_sector_for_ecc_creation + 1);
			}
			else {
				/* next location is behinde current chunk */
				chunk_offset = chunk_offset -(chunk_end_sector-chunk_start_sector+1);
			}
			/* prepare for next chunk */
			chunk_len = 1;
			previous_cluster = cluster;
		}
	}
	high = 0;
	low = total_clusters;
	XI64SetLong(&tmp1, high,low);
	low = plpart->bytespcluster;
	XI64SetLong(&tmp2, high,low);
	XI64Mul(&tmp1,&tmp1,&tmp2);
	XI64GetLong(&tmp1, &high,&low);
	printf("total_clusters = %lu, size by FAT = ( %ld , %lu )\n",total_clusters, high, low);
	return XTVFS_SUCCEED;
}

			

static DATS_STATUS DATS_get_sgdisk_info(DATS_DEVICE_INFO *p_device)
{
	DATS_STATUS	status = DATS_STATUS_ERROR;
	FILE *p;
	char res[20];
	char cmd[100];
	char device_name[MAX_DEVICE_NAME_BUFFER];

	XDEBUG_DEFINE_FUNC(DATS_get_sgdisk_info); 

	strcpy(device_name, p_device->device_name);
	device_name[8] = 0; /* get the disk name */
	sprintf(cmd, "sgdisk %s -i=%c | grep First | cut -d ' ' -f3", device_name, p_device->device_name[8]);
	p = popen(cmd, "r");
	XERR_CHECK_RAISE(p != 0, status, DATS_STATUS_ERROR);
	fgets( res, sizeof res, p);
	sscanf(res," " XSECTOR_FORMAT_STRING " ",&p_device->partition_start);
	XERR_CHECK_RAISE(pclose(p) != -1, status, DATS_STATUS_ERROR);
	sprintf(cmd, "sgdisk %s -i=%c | grep size | cut -d ' ' -f3", device_name, p_device->device_name[8]);
	p = popen(cmd, "r");
	XERR_CHECK_RAISE(p != 0, status, DATS_STATUS_ERROR);
	fgets( res, sizeof res, p);
	sscanf(res," " XSECTOR_FORMAT_STRING " ",&p_device->num_blocks);
	XERR_CHECK_RAISE(pclose(p) != -1, status, DATS_STATUS_ERROR);

	status = DATS_STATUS_OK;
XDEBUG_EXIT_POINT
    return status;
}
