 /*****************************************************************************

*  Copyright (c) 2015 : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                :  osw_fs_mount.h
*  Author                   :  nagesven
*  Originated               :  04/March/2015
*
******************************************************************************/

/*
    CQ=>ULive02382441-SHIM Interface for file system mounting support
    
*/

#ifndef _OSW_FS_MOUNT
#define _OSW_FS_MOUNT

#include "osw_pnp.h"

#define OSW_STORAGE_PARTITION_FS_TMPFS            	  (0x21U) /* The filesystem on this partition is tmpfs */
#define OSW_STORAGE_MOUNT_TMPFS_NONE     			  (0x00000000U) /* Mount the partition without any specific options*/
#define OSW_STORAGE_MOUNT_TMPFS_SIZE               	  (0x00000001U) /* Indicates size is specified for tmpfs*/
#define OSW_STORAGE_MOUNT_TMPFS_MODE                  (0x00000002U) /* Indicates the permissions of tmpfs mount*/

#define OSW_STORE_MAX_OPTION_LENGTH    (32U)

/* SHIMXStoreFSTMPFSMount structure, Please refer storage helper macro MOUNT_OPTION_FLAG_BUFFER_SIZE if you want to add more members */
typedef struct SHIMXStoreFSTMPFSMount
{
	char  size[OSW_STORE_MAX_OPTION_LENGTH];      // ex: size=3m means 3 MegaBytes for tmpfs
	char  mode[OSW_STORE_MAX_OPTION_LENGTH];
    uint32_t  options;
} OSW_STORAGE_PARTITION_FS_TMPFS_MOUNT;


/* Following is needed if you want to achieve re-entrant while mounting. 
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
 
API Name: 
	OSW_StoreFileSystemInit
Description:
	Create a semaphore
Parameters:	
	void
Return:
	On success – It returns OSW_OK  
	On Failure – OSW_NOT_OK – if the request is failed						

OSW_STATUS OSW_StoreFileSystemInit(void);
									
*/


/* 
API Name: 
	OSW_StoreMountFileSystem
Description:
	Mount the specified partition at the specified mount point 
Parameters:	
	mountPoint 		- [in] full path of the directory is to be the mount point
	partitionInfo 	- [in] the partition to be mounted
	mountFlags		- [in] one or more of the OSW_STORAGE_MOUNT_* flags
	mountData		- [in] pointer to the structure containing data describing how the file system shall be mounted.
	
Limitations for ext2 & ext3:
	file name length - 255
	file size - 2TB	

Return:
	On success – It returns OSW_OK  
	On Failure – It returns the following
		OSW_PARAMETER_ERROR – If it received invalid parameter
		OSW_NOT_OK – if the request is failed
	
*/

OSW_STATUS OSW_StoreMountFileSystem(const ShimStoragePartitionMountPoint mountPoint,
                               const OSW_STORAGE_PARTITION_INFO * const partitionInfo,
                               const uint32_t mountFlags,
                               const void * const mountData);
#endif
