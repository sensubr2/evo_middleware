/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h"
#ifndef XDEVMAN_LABRAT_BUILD
#include "xtvfsapi.h"
#endif
#include "n3t008.h"
#include "xporting.h"
#include "xi64api.h"
#include "xt_t048.h"

/* project include files */
#include "deviceman_common.h"
#include "xdev_LD_exp_disk.h"
#include "alarm.h"
#include "fsm.h"
#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
#include <sys/types.h>
#include "nds/xstd.h"
#include "osw_pnp.h"
#include "sam_init.h"
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#include "deviceman.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Possible state machine inputs */
typedef enum E_EXP_DISK_INP_
{
	E_EXP_DISK_INP_NULL,
	E_EXP_DISK_INP_ALLOCATE,
	E_EXP_DISK_INP_FREE,
	E_EXP_DISK_INP_CONNECT,
	E_EXP_DISK_INP_MOUNT,
	E_EXP_DISK_INP_FS_NOT_SUPPORTED,
	E_EXP_DISK_INP_ACTIVATE,
	E_EXP_DISK_INP_FORMAT,
	E_EXP_DISK_INP_FORMATTED,
	E_EXP_DISK_INP_LABEL,
	E_EXP_DISK_INP_READ_CONFIG,
	E_EXP_DISK_INP_DATA_STORE,
	E_EXP_DISK_INP_UNPLUGGED,
	E_EXP_DISK_INP_DISMOUNTED,
	E_EXP_DISK_INP_DISCONNECTED,
	E_EXP_DISK_INP_ERROR,
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    E_EXP_DISK_INP_EHDD_ACTIVATE,
#endif
	E_EXP_DISK_INP_LAST

}E_EXP_DISK_INP;

/* Possible state machine states */
typedef enum E_EXP_DISK_INT_ST_
{
	E_EXP_DISK_INT_ST_NULL,
	E_EXP_DISK_INT_ST_DISCONNECTED,
	E_EXP_DISK_INT_ST_CONNECTED,
	E_EXP_DISK_INT_ST_MOUNTING,
/*	E_EXP_DISK_INT_ST_MOUNTING_NO_LABEL,*/
	E_EXP_DISK_INT_ST_LABELING,
	E_EXP_DISK_INT_ST_STORING_DATA,
	E_EXP_DISK_INT_ST_FORMATTED,
/*	E_EXP_DISK_INT_ST_FORMATTED_NO_LABEL,*/
	E_EXP_DISK_INT_ST_ACTIVE,
	E_EXP_DISK_INT_ST_FORMATTING,
	E_EXP_DISK_INT_ST_FOREIGN_DISK,
	E_EXP_DISK_INT_ST_DISMOUNTING,
	E_EXP_DISK_INT_ST_DISCONNECTING,
#ifdef XTVSER_FEATURE_HDD_EXTENDER
    E_EXP_DISK_INT_ST_EHDD_WAITING,
#endif
	E_EXP_DISK_INT_ST_LAST
}E_EXP_DISK_INT_ST;

/* Activation entry*/
typedef struct EXP_DISK_INFO_
{
	XDEVMAN_LOGICAL_DEVICE* pLDevice;
	XHANDLE       	fsm;
	XUSHORT			eOldState;
	ALARM_ABS		exp_disk_timer;
	E_EXP_DISK_INP	next_input;
	XBOOL			bExtracted;
	XBOOL			bDeviceDataStored;
	/*temporary for Phase 1 store here Format process data */
	/* { */
	XBOOL			bRebootRequired;
	XPARTITON_TYPE	ePartitionType;
	XBOOL			bForbidUpdateModificationTime;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	XBOOL			bIsExplicitFormat;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XBOOL           bIsEmptyLabel;
    XBOOL           bShouldWaitforPVR;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
	/* } */
#ifdef XTVSER_CONFIG_PROJECT_MOR
	XSTATUS		extendedErrCode;
#endif /* XTVSER_CONFIG_PROJECT_MOR */
}EXP_DISK_INFO;

typedef enum _XDEVMAN_EXPANSION_DISK_MESSAGE
{
	XDEVMAN_EXPANSION_DISK_MESSAGE_FSM = XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_START,

	XDEVMAN_EXPANSION_DISK_MESSAGE_LAST = XDEVMAN_LOGICAL_DEVICE_MESSAGE_EXP_DISK_END

}XDEVMAN_EXPANSION_DISK_MESSAGE;

#define XDEVMAN_LD_MOUNT_PART_FLAGS	(	OSW_STORAGE_MOUNT_READ_WRITE | \
										OSW_STORAGE_MOUNT_MS_NODEV | \
										OSW_STORAGE_MOUNT_MS_NOEXEC | \
										OSW_STORAGE_MOUNT_MS_NOATIME | \
										OSW_STORAGE_MOUNT_MS_NODIRATIME)

#define XDEV_EXP_DISK_INFO info.l[0]

#define XDEV_EXP_DISK_FSM_INPUT info.s[2]

#define XDEV_MAX_SUPPORTED_EXPANSION_DISKS (XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES)

#define XDEVMAN_ILLEGAL_FILE_HANDLE (0xFFFFFFFF)

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#define XDEVMAN_INTERNAL_DISK_CAPABILITY  (XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR)
#else
#define XDEVMAN_INTERNAL_DISK_CAPABILITY  (XDEVMAN_LD_CAPABILITY_DATABASE | \
                                           XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE | \
                                           XDEVMAN_LD_CAPABILITY_PVR)
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
#ifndef XDEVMAN_DEVICE_CONNECTION_WAIT_PERIOD
#define XDEVMAN_DEVICE_CONNECTION_WAIT_PERIOD (6*1000) /*6 Secs*/
#endif /*!XDEVMAN_DEVICE_CONNECTION_WAIT_PERIOD*/
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
#define XDEVMAN_MAX_MAGIC_STRING_LEN    (8)

#define E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH (16)
#define XDEVMAN_MAX_PLAYABILITY_KEY_LEN (E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH)

#define XDEVMAN_DISK_MAX_STBS_SUPPORTED (10)

#ifdef XDEVMAN_INTERNAL_DISK_LABEL
#undef XDEVMAN_INTERNAL_DISK_LABEL
#endif
#define XDEVMAN_INTERNAL_DISK_LABEL     "NDSHDD_000"
#define XDEVMAN_EXTERNAL_DISK_LABEL     "NDSHDD_001"

#ifdef XDEVMAN_INTERNAL_DRIVE_LETTER
#undef XDEVMAN_INTERNAL_DRIVE_LETTER
#endif

#define XDEVMAN_INTERNAL_DRIVE_LETTER   "A:"

#define XDEVMAN_MAGIC_STRING            "XDEVMAN"


typedef struct _XDEVMAN_DESCRIPTOR_VERSION_3_
{
    XCHAR   magic_string[XDEVMAN_MAX_MAGIC_STRING_LEN];
    XUCHAR  playability_key_buffer[XDEVMAN_MAX_PLAYABILITY_KEY_LEN];
            /* stores the buffer received from XCA and same is used in validation */
    XCHAR   Disk_Unique_ID[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
            /* [STB_ID].[format_time_stamp] in %08x.%08x format*/
    XCHAR   reserved_1;
    XCHAR   reserved_2;
    XULONG  Sharing_STBs_Count; /* 1 for eHDD */
    XULONG  checksum32; /* for below section*/
}XDEVMAN_DESCRIPTOR_VERSION_3;

typedef struct _XDEVMAN_SHARED_STBS_
{
    XULONG STBserialID;
    XULONG capability_flags;
/*  XCHAR  HDD_ID[18]; = "[STB_ID].[format_time_stamp]"//%08x.%08x*/
}XDEVMAN_SHARED_STBS;

#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#if defined (XTVSER_SUPPORT_EXT3_FS)
	#define XDEVMAN_EXT_FS_FORMAT_FLAG	(OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT3)
#elif defined (XTVSER_SUPPORT_EXT2_FS)
	#define XDEVMAN_EXT_FS_FORMAT_FLAG	(OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT2)
#elif defined (XTVSER_SUPPORT_EXT4_FS)
	#define XDEVMAN_EXT_FS_FORMAT_FLAG	(OSW_STORAGE_PARTITION_FORMAT_EXT_FS_EXT4)
#else
	#error "Neither EXT2 nor EXT3 is defined. Enable atleast one of this"
#endif/*XTVSER_SUPPORT_EXT3_FS*/

#ifdef  ADD_CONST_EXTx_DATA_PAR_SIZE
#define XDEVMAN_ADD_CONST_EXTx_DATA_PAR_SIZE	ADD_CONST_EXTx_DATA_PAR_SIZE
#endif

#define XDEVMAN_EXT_FS_MOUNT_POINT		"/mnt/db"
#define XDEVMAN_DATA_PART_START_SECTOR_NUM	(64)

/* notes:

ATA devices; to use they pretend to have 255 heads, and 63 sectors per track, and sectors of 512 bytes.

This gives rather odd units. These units are "cylinders".

Units:	 "cylinders" of heads * sectors per track * sector size in bytes
						255   * 63				  * 512
		 =				   16065				  * 512
		 = 8225280 bytes

and we must work in these units of cylinders through storage helper. The thing that
will vary when dealing with disks is the number of available cylinders.

for example a 60GB disk may report 7475 cylinders. (61.5Gb)
 "	  " 	  300GB 	   "	   36472	"

and so on.

All partitions must be aligned to lengths of whole cylinders.

Some drives have physical sectors of 4096 bytes but still pretend to have sectors of 512 bytes.
For these drives there is a siginificant performance hit if partitions are not aligned to physical
sectors, i.e. 4096 bytes.

Thus, partitions should be aligned both to lengths of whole cylinders & 4096 bytes. Cylinders are only
aligned to 512 bytes - thus partitions should be aligned to multiples of 8 cylinders (8*512=4096)

Rather awkwardly, the device actually reports the number of available sectors, which, even more
awkwardly, may or may not be a multiple of the size of a cylinder.

Note, the first partition on disk contains the MBR - so first partition is always listed to
start at sector 64. We are only concerned here in this function with the length as it would be,
ignoring this offset of 64 sectors allocated for the MBR, the partitioning code will take into
account this first partition start offset.

So. Our size calculation must round DOWN to the nearest multiple of 8 "cylinders", in terms of sectors.

Also, our drive information is in terms of sectors, so we are not concerned with sector size,
thus our rounding factor is [cylinder size in sectors]*8 = 255*63*8
(not [cylinder size in bytes]*8 = 8225280*8).

*/

#define XDEVMAN_SECTORS_PER_CYLINDER(X,Y)       (X * Y * 8) /* calculation must round DOWN to the nearest multiple of 8 "cylinders", in terms of sectors */
#define XDEVMAN_PARTITION_SECTOR_HUNDREDPCNT	(10000U)
#define XDEVMAN_4K_BLOCK_SIZE					(4096)
#define XDEVMAN_MIN_CONFIG_DATA_PAR_SIZE_DIFF_IN_MB         (512)    /* 512 MB */
#define XDEVMAN_1MB                                       (1024*1024)  /* 1 MB in Bytes*/
#define XDEVMAN_ALIGN_TO_4K_BOUNDARY(X,Y) (Y=((X+(XDEVMAN_4K_BLOCK_SIZE-1))&~(XDEVMAN_4K_BLOCK_SIZE-1)))

#if (XTVSER_CONFIG_DATA_PARTITION_SIZE==0)||(XTVSER_CONFIG_DATA_PARTITION_SIZE>=XDEVMAN_PARTITION_SECTOR_HUNDREDPCNT)
	#error "XTVSER_CONFIG_DATA_PARTITION_SIZE is configured as 0 or >=10000.Value Should be between 1 to 9999!!!"
#endif

#ifndef XTVSER_CONFIG_EXTx_JOURNAL_TYPE
#define XDEVMAN_DEFAULT_JOURNAL (OSW_STORAGE_MOUNT_EXT_JOURNALED)
#else
#define XDEVMAN_DEFAULT_JOURNAL	(XTVSER_CONFIG_EXTx_JOURNAL_TYPE)
#endif /*XTVSER_EXT3_MOUNT_WITH_JOURNAL*/

#ifndef XTVSER_EXTx_ENABLE_WRITE_BARRIER
#define XDEVMAN_DEFAULT_EXT3_MOUNT_FLAG (XDEVMAN_DEFAULT_JOURNAL)
#else
#define XDEVMAN_DEFAULT_EXT3_MOUNT_FLAG (XDEVMAN_DEFAULT_JOURNAL|OSW_STORAGE_MOUNT_EXT_BARRIER)
#endif /*!XTVSER_EXTx_ENABLE_WRITE_BARRIER*/

#ifndef XTVSER_CONFIG_DATA_PARTITION_SIZE
#define XTVSER_CONFIG_DATA_PARTITION_SIZE	(200)
#endif  /*!XTVSER_CONFIG_DATA_PARTITION_SIZE*/
#else
#define XDEVMAN_DEFAULT_EXT3_MOUNT_FLAG 0
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

#ifdef XTVSER_ENABLE_PARTITION_MGMT
#define XDEVMAN_EXT_FS_MOUNT_POINT		"/mnt/db"

#define XDEVMAN_BIND_BY_FS(FSTYPE,LDDEVINFO){\
				switch( FSTYPE )\
				{\
					case XDEVMAN_FILE_SYSTEM_TYPE_XTVFS:\
					{\
						XDEBUG_LOW_REPORT_0(0U,"BIND XTVFS");\
						int hPBag;\
						status = XTVFS_CreatePpartInfoBag((char*)LDDEVINFO.expansionDisk.driveLetter,&hPBag);\
						if ( status == XSTATUS_OK )\
						{\
							status = XTVFS_BindInfoSetManageVolumeAsPartition(hPBag);\
							if ( status == XSTATUS_OK )\
							{\
								status = XTVFS_Bind ((char*)LDDEVINFO.expansionDisk.pPDeviceName,\
													 (char*)LDDEVINFO.expansionDisk.deviceName,\
													 (char*)LDDEVINFO.expansionDisk.driveLetter,\
													  hPBag);\
							}\
							if ( status == XSTATUS_OK )\
							{\
								status = XTVFS_DestroyPpartInfoBag(hPBag);\
								pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_INTERNAL_DISK_CAPABILITY;\
								pInfo->pLDevice->logDevFsType=FSTYPE;\
							}\
						}\
					}\
					break;\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT2:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT3:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT4:\
					{\
						struct stat l_stat_buf;\
						const mode_t PERMISSION = (mode_t )(S_IRWXU + S_IRWXG + S_IRWXO);\
						XDEBUG_LOW_REPORT_0(0U,"BIND EXTx");\
						if (0 != stat(XDEVMAN_EXT_FS_MOUNT_POINT, &l_stat_buf))\
						{\
							mkdir(XDEVMAN_EXT_FS_MOUNT_POINT, PERMISSION);\
						}\
						strcpy(LDDEVINFO.expansionDisk.driveLetter,XDEVMAN_EXT_FS_MOUNT_POINT);\
						pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;\
						pInfo->pLDevice->logDevFsType=FSTYPE;\
						status = XSTATUS_OK;\
					}\
					break;\
					default:\
					pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_PVR;\
					status = XSTATUS_OK;\
					break;\
				}\
		}

/*
 * ENABLE_EXT2_FOR_DVRLITE is enabled for projects with EXT2 on external disk to support PDL/DVR functionalities.
 * When EXT2 disk check is triggered, e2fsck utility is being run which consumes too much of CPU & scheduler does more task/process switch.
 * It resulted in Key buffering/AV freeze/AV loss/ect & e2fsck utility consumes more time [30 seconds ~ 2minutes, depending on disk metadata out-of-sync/errors] to complete
 * Based on experiments & discussions, it was decided to disbale OSW_StoreCheckPartition() code & to execute this utility offline prior to launching mor_epg application.
 * This shall address all the above listed issues & also External disk projects can decide on frequency of running e2fsck as well based on the features supported.
 */
/* Introduced this define ENABLE_EXT2_PARTITION_CHECK to enable ext2 partition check for attempting to fix disk errors. FEATURE_EXT2_ENABLE_PARTITION_CHECK to be enabled
 * in project defines to enable ENABLE_EXT2_PARTITION_CHECK */
#if !defined (ENABLE_EXT2_FOR_DVRLITE) || defined (ENABLE_EXT2_PARTITION_CHECK)
#define XDEVMAN_MOUNT_BY_FS(FSTYPE,LDDEVINFO){\
				switch ( FSTYPE )\
				{\
					case XDEVMAN_FILE_SYSTEM_TYPE_XTVFS:\
					{\
						XDEBUG_LOW_REPORT_1(0U,"DL[%s]",LDDEVINFO.expansionDisk.driveLetter);\
						status = XTVFS_Mount ((char*)LDDEVINFO.expansionDisk.driveLetter);\
					}\
					break;\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT2:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT3:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT4:\
					{\
						OSW_STORAGE_PARTITION_FSEXTMount mountData[XDEVMAN_FILE_SYSTEM_TYPE_LAST]={\
															{0},\
											 			    {OSW_STORAGE_MOUNT_EXT_NONE},\
															{XDEVMAN_DEFAULT_EXT3_MOUNT_FLAG},\
															{OSW_STORAGE_MOUNT_EXT_JOURNALED|\
																OSW_STORAGE_MOUNT_EXT_BARRIER}};\
						ShimStoragePartitionMountPoint mountPoint;\
						OSW_STATUS retStat;\
						SHIMDeviceName phyDevice;\
						OSW_STORAGE_PARTITION_INFO infoOfpart2Mount={0};\
						XDEBUG_LOW_REPORT_2(0U,"DL[%s]DN[%s]",LDDEVINFO.expansionDisk.driveLetter,\
															 LDDEVINFO.expansionDisk.deviceName);\
						sprintf ( mountPoint, LDDEVINFO.expansionDisk.driveLetter);\
						phyDevice.name = LDDEVINFO.expansionDisk.pPDeviceName;\
						phyDevice.length = strlen(phyDevice.name);\
						infoOfpart2Mount.deviceName.name = LDDEVINFO.expansionDisk.deviceName;\
						infoOfpart2Mount.deviceName.length = strlen(infoOfpart2Mount.deviceName.name);\
						retStat = OSW_StoreGetPartitionInfo(phyDevice,0,&infoOfpart2Mount);\
						if (retStat == 0 )\
						{\
							retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_AUTO_REPAIR);\
							if ( retStat != 0 )\
							{\
								retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_REPAIR_USE_ALT_SUPERBLOCK);\
								if (retStat != 0)\
								{\
									XDEBUG_LOW_REPORT_0(0U,"EXT2 File system check failed\n" );\
								}\
							}\
						}\
						if(retStat ==0)\
						{\
							retStat = OSW_StoreMountPartition(mountPoint,&infoOfpart2Mount,\
																XDEVMAN_LD_MOUNT_PART_FLAGS ,&mountData[FSTYPE]);\
							XDEBUG_LOW_REPORT_1(0U,"mount EXT part retStat=%d",retStat);\
							if ( retStat != 0 )\
							{\
								retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_AUTO_REPAIR);\
								if ( retStat != 0 )\
								{\
									retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_REPAIR_USE_ALT_SUPERBLOCK);\
								}\
								retStat =OSW_StoreMountPartition (mountPoint,&infoOfpart2Mount,\
																	XDEVMAN_LD_MOUNT_PART_FLAGS,&mountData[FSTYPE]);\
								XDEBUG_LOW_REPORT_1(0U,"mount_part after check part retStat=%d",retStat);\
							}\
						}\
						status = retStat;\
					}\
					break;\
					default:\
					status = XSTATUS_ERROR;\
					break;\
				}\
		}
#else

#define XDEVMAN_MOUNT_BY_FS(FSTYPE,LDDEVINFO){\
				switch ( FSTYPE )\
				{\
					case XDEVMAN_FILE_SYSTEM_TYPE_XTVFS:\
					{\
						XDEBUG_LOW_REPORT_1(0U,"DL[%s]",LDDEVINFO.expansionDisk.driveLetter);\
						status = XTVFS_Mount ((char*)LDDEVINFO.expansionDisk.driveLetter);\
					}\
					break;\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT2:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT3:\
					case XDEVMAN_FILE_SYSTEM_TYPE_EXT4:\
					{\
						OSW_STORAGE_PARTITION_FSEXTMount mountData[XDEVMAN_FILE_SYSTEM_TYPE_LAST]={\
															{0},\
											 			    {OSW_STORAGE_MOUNT_EXT_NONE},\
															{XDEVMAN_DEFAULT_EXT3_MOUNT_FLAG},\
															{OSW_STORAGE_MOUNT_EXT_JOURNALED|\
																OSW_STORAGE_MOUNT_EXT_BARRIER}};\
						ShimStoragePartitionMountPoint mountPoint;\
						OSW_STATUS retStat;\
						SHIMDeviceName phyDevice;\
						OSW_STORAGE_PARTITION_INFO infoOfpart2Mount={0};\
						XDEBUG_LOW_REPORT_2(0U,"DL[%s]DN[%s]",LDDEVINFO.expansionDisk.driveLetter,\
															 LDDEVINFO.expansionDisk.deviceName);\
						sprintf ( mountPoint, LDDEVINFO.expansionDisk.driveLetter);\
						phyDevice.name = LDDEVINFO.expansionDisk.pPDeviceName;\
						phyDevice.length = strlen(phyDevice.name);\
						infoOfpart2Mount.deviceName.name = LDDEVINFO.expansionDisk.deviceName;\
						infoOfpart2Mount.deviceName.length = strlen(infoOfpart2Mount.deviceName.name);\
						retStat = OSW_StoreGetPartitionInfo(phyDevice,0,&infoOfpart2Mount);\
						if(retStat ==0)\
						{\
							retStat = OSW_StoreMountPartition(mountPoint,&infoOfpart2Mount,\
																XDEVMAN_LD_MOUNT_PART_FLAGS ,&mountData[FSTYPE]);\
							XDEBUG_LOW_REPORT_1(0U,"mount EXT part retStat=%d",retStat);\
							if ( retStat != 0 )\
							{\
								retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_AUTO_REPAIR);\
								if ( retStat != 0 )\
								{\
									retStat = OSW_StoreCheckPartition(&infoOfpart2Mount,OSW_STORAGE_CHECK_REPAIR_USE_ALT_SUPERBLOCK);\
								}\
								retStat =OSW_StoreMountPartition (mountPoint,&infoOfpart2Mount,\
																	XDEVMAN_LD_MOUNT_PART_FLAGS,&mountData[FSTYPE]);\
								XDEBUG_LOW_REPORT_1(0U,"mount_part after check part retStat=%d",retStat);\
							}\
						}\
						status = retStat;\
					}\
					break;\
					default:\
					status = XSTATUS_ERROR;\
					break;\
				}\
		}
#endif

#define XDEVMAN_UNMOUNT_BY_FS(FSTYPE,LDDEVINFO){\
				switch( FSTYPE )\
				{\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT2:\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT3:\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT4:\
						{\
							OSW_STATUS retStat;\
							retStat = OSW_StoreUnmountPartition(XDEVMAN_EXT_FS_MOUNT_POINT,0);\
							XDEBUG_LOW_REPORT_1(0U,"Unmount EXTx Partition stat=%d",retStat);\
						}\
						break;\
					case XDEVMAN_FILE_SYSTEM_TYPE_XTVFS:\
					{\
							XDEBUG_LOW_REPORT_1(0U,"DL[%s]",LDDEVINFO.expansionDisk.driveLetter);\
							status = XTVFS_UnMount ((char*)LDDEVINFO.expansionDisk.driveLetter,pInfo->bExtracted);\
					}\
					break;\
					default:\
					status = XSTATUS_OK;\
					break;\
				}\
		}
#define XDEVMAN_UNBIND_BY_FS(FSTYPE,LDDEVINFO){\
				switch ( FSTYPE )\
				{\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT2:\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT3:\
						case XDEVMAN_FILE_SYSTEM_TYPE_EXT4:\
						{\
							status = XSTATUS_OK;\
						}\
						break;\
					case XDEVMAN_FILE_SYSTEM_TYPE_XTVFS:\
					{\
							XDEBUG_LOW_REPORT_1(0U,"DL[%s]",LDDEVINFO.expansionDisk.driveLetter);\
							status = XTVFS_UnBind ((char*)LDDEVINFO.expansionDisk.driveLetter);\
					}\
					break;\
					default:\
					status = XSTATUS_OK;\
					break;\
				}\
		}
#else
#ifdef XTVSER_FEATURE_HDD_EXTENDER
#define XDEVMAN_BIND_BY_FS(FSTYPE,LDDEVINFO){\
					status = XTVFS_Bind ((char*)LDDEVINFO.expansionDisk.pPDeviceName,\
										 (char*)LDDEVINFO.expansionDisk.deviceName,\
										 (char*)LDDEVINFO.expansionDisk.driveLetter,\
										 (int)INVALID_PPART_INFO_BAG_HANDLE);\
				}
#else
#define XDEVMAN_BIND_BY_FS(FSTYPE,LDDEVINFO){\
					status = XTVFS_Bind ((char*)LDDEVINFO.expansionDisk.pPDeviceName,\
										 (char*)LDDEVINFO.expansionDisk.deviceName,\
										 (char*)LDDEVINFO.expansionDisk.driveLetter,\
										 (int)INVALID_PPART_INFO_BAG_HANDLE);\
					if ( status == XSTATUS_OK )\
					{\
						pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_INTERNAL_DISK_CAPABILITY;\
					}\
				}
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
#define XDEVMAN_MOUNT_BY_FS(FSTYPE,LDDEVINFO){\
						status = XTVFS_Mount ((char*)LDDEVINFO.expansionDisk.driveLetter);\
				}

#define XDEVMAN_UNBIND_BY_FS(FSTYPE,LDDEVINFO){\
					status = XTVFS_UnBind((char*)LDDEVINFO.expansionDisk.driveLetter);\
				}

#define XDEVMAN_UNMOUNT_BY_FS(FSTYPE,LDDEVINFO){\
					status = XTVFS_UnMount ((char*)LDDEVINFO.expansionDisk.driveLetter,pInfo->bExtracted);\
				}
#endif /*XTVSER_ENABLE_PARTITION_MGMT*/

typedef struct _DEVMAN_DESCRIPTOR_HEADER
{
	XULONG m_nVersion;
	XULONG m_nSize;
}XDEVMAN_DESCRIPTOR_HEADER;

typedef struct _DEVMAN_DESCRIPTOR_VERSION_2
{
	XULONG m_nCapabilitiesFlags;
}XDEVMAN_DESCRIPTOR_VERSION_2;

#define DEVICEMAN_DATA_FILE "XDEVMAN.DAT"
#define DEVICEMAN_DATA_BUP_FILE "XDEVMAN.BUP"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XDEV)

XDEVMAN_StateChangeNotifyFunc StateNotify;

XBOOL* DriveLettersPointer = XNULL;

XUSHORT* NextDriveLetterPointer = XNULL;

static EXP_DISK_INFO ExpDisks[XDEV_MAX_SUPPORTED_EXPANSION_DISKS];

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
ALARM_REL	wait4devConnection;		/* alarm timer to see if device connection is available */
XBOOL bIsDeviceConnected = XFALSE;
#endif

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
XBOOL bIsLiveReversionHappened = XFALSE;
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
static XINIT_USER_HANDLE xinit_clbk_hndl = XINIT_ILLEGAL_HANDLE;
static XBOOL bIsPVR_Disk_Activated = XFALSE;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/


/* Variable introduced to identify if any of the logical devices are of foreign format */
/* The variable is set , incase there is a mount failure for any of the logical devices */
XBOOL IsLogicalDevForeignFormat = XFALSE;

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT

typedef struct XDEV_SECTOR_INFO_
{
    uint32_t totalSectorsHigh;
    uint32_t totalSectorsLow;
    uint32_t numExtxSectorsHigh;
    uint32_t numExtxSectorsLow;
    uint32_t sectorSize;
}XDEV_SECTOR_INFO;

#endif /* XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XDEVMAN_EXPANSION_DISK_Dismount(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Disconnect(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Allocate(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Free(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Connect(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_InputFailed(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Mount(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_ReadConfig(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_CannotMount(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Activate(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_StartFormat(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_SetLabel(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_StoreData(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC void XDEVMAN_EXPANSION_DISK_Disconnected(_in_out_ EXP_DISK_INFO* pInfo);


PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_TimerHandler(_in_out_ ALARM_ABS *pAlarm);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_HandleFSMInput(_in_ EXP_DISK_INFO *pInfo,
	_in_ E_EXP_DISK_INP fsm_input, _in_ XBOOL is_async);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_AssignStateMachine(XDEVMAN_LOGICAL_DEVICE* pLDevice);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetDriveLetter(XCHAR* pDriveLetter);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_FindEntry(XDEVMAN_LOGICAL_DEVICE* pLDevice,
	EXP_DISK_INFO** ppInfo);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ConvertState(E_EXP_DISK_INT_ST eIntState,
	XUSHORT* pState);

PRVFUNC XBOOL XDEVMAN_EXPANSION_DISK_IsSendRequired(XUSHORT oldState, XUSHORT newState);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_StoreDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_LoadDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice);

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice);

#ifdef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode ( _in_ XSTATUS errorCode );
#endif /* XTVSER_CONFIG_PROJECT_MOR */

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC void XDEVMAN_EXPANSION_DISK_eHDD_Waiting(_in_out_ EXP_DISK_INFO* pInfo);

PRVFUNC XULONG XDEVMAN_EXPANSION_DISK_calculateChkSm(XUCHAR* stream_bytes, XULONG length);
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ResetDriveLetter(XCHAR* pDriveLetter);

#if defined(ENABLE_EXT2_FOR_DVRLITE) && defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ValidatePartionSizes (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL *pValidationSuccess);
#endif

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetNumExtxPartitionSectors (XCHAR *pPhyDeviceName, XDEV_SECTOR_INFO *pSectorInfo);
#endif


/*****************************************************************************\
  \State machine transitions
\*****************************************************************************/

static FSM_ENTRY ExpDiskEntries[] = {

    E(  FSM_ALL_STATES,                 				/* state */
        E_EXP_DISK_INP_UNPLUGGED,                 		/* input */
		E_EXP_DISK_INT_ST_DISMOUNTING,					/* new state */
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Dismount),	/* action */

    E(  E_EXP_DISK_INT_ST_DISMOUNTING,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_DISMOUNTING,
        (FSM_ACTION)XNULL),

    E(  E_EXP_DISK_INT_ST_DISCONNECTING,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_DISCONNECTING,
        (FSM_ACTION)XNULL),

    E(  E_EXP_DISK_INT_ST_DISCONNECTED,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_NULL,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Free),

	E(  E_EXP_DISK_INT_ST_NULL,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_NULL,
        (FSM_ACTION)XNULL),

	E(  E_EXP_DISK_INT_ST_CONNECTED,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_DISCONNECTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnect),

	E(  E_EXP_DISK_INT_ST_FOREIGN_DISK,
        E_EXP_DISK_INP_UNPLUGGED,
		E_EXP_DISK_INT_ST_DISCONNECTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnect),

    E(  FSM_ALL_STATES,
        E_EXP_DISK_INP_FREE,
		E_EXP_DISK_INT_ST_NULL,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Free),

    E(  E_EXP_DISK_INT_ST_NULL,
        E_EXP_DISK_INP_FREE,
		E_EXP_DISK_INT_ST_NULL,
        (FSM_ACTION)XNULL),

    E(  E_EXP_DISK_INT_ST_NULL,
        E_EXP_DISK_INP_ALLOCATE,
		E_EXP_DISK_INT_ST_DISCONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Allocate),

	E(  E_EXP_DISK_INT_ST_DISCONNECTED,
        E_EXP_DISK_INP_CONNECT,
		E_EXP_DISK_INT_ST_CONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Connect),

	E(  E_EXP_DISK_INT_ST_CONNECTED,
        E_EXP_DISK_INP_MOUNT,
		E_EXP_DISK_INT_ST_MOUNTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Mount),

	E(  E_EXP_DISK_INT_ST_CONNECTED,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_DISCONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

    E(  E_EXP_DISK_INT_ST_MOUNTING,
        E_EXP_DISK_INP_READ_CONFIG,
		E_EXP_DISK_INT_ST_FORMATTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_ReadConfig),

    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_DATA_STORE,
		E_EXP_DISK_INT_ST_STORING_DATA,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_StoreData),

	E(	E_EXP_DISK_INT_ST_STORING_DATA,
		E_EXP_DISK_INP_READ_CONFIG,
		E_EXP_DISK_INT_ST_FORMATTED,
		(FSM_ACTION)XDEVMAN_EXPANSION_DISK_ReadConfig),

	E(	E_EXP_DISK_INT_ST_STORING_DATA,
		E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,
		(FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

    E(  E_EXP_DISK_INT_ST_MOUNTING,
        E_EXP_DISK_INP_FS_NOT_SUPPORTED,
		E_EXP_DISK_INT_ST_FOREIGN_DISK,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_CannotMount),

    E(  E_EXP_DISK_INT_ST_MOUNTING,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_ACTIVATE,
		E_EXP_DISK_INT_ST_ACTIVE,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Activate),

    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_FORMAT,
		E_EXP_DISK_INT_ST_FORMATTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_StartFormat),

    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_LABEL,
		E_EXP_DISK_INT_ST_LABELING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_SetLabel),

    E(  E_EXP_DISK_INT_ST_ACTIVE,
        E_EXP_DISK_INP_FORMAT,
		E_EXP_DISK_INT_ST_FORMATTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_StartFormat),

    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

    E(  E_EXP_DISK_INT_ST_FORMATTING,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

	E(  E_EXP_DISK_INT_ST_FORMATTING,
        E_EXP_DISK_INP_FORMATTED,
		E_EXP_DISK_INT_ST_LABELING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_SetLabel),

    E(  E_EXP_DISK_INT_ST_LABELING,
        E_EXP_DISK_INP_READ_CONFIG,
		E_EXP_DISK_INT_ST_FORMATTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_ReadConfig),

    E(  E_EXP_DISK_INT_ST_LABELING,
        E_EXP_DISK_INP_DATA_STORE,
		E_EXP_DISK_INT_ST_STORING_DATA,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_StoreData),

/*	E(  E_EXP_DISK_INT_ST_MOUNTING_NO_LABEL,
        E_EXP_DISK_INP_FS_NOT_SUPPORTED,
		E_EXP_DISK_INT_ST_FOREIGN_DISK,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_CannotMount),
*/
	E(  E_EXP_DISK_INT_ST_FOREIGN_DISK,
        E_EXP_DISK_INP_FORMAT,
		E_EXP_DISK_INT_ST_FORMATTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_StartFormat),

/*	E(  E_EXP_DISK_INT_ST_MOUNTING_NO_LABEL,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,
        (FSM_ACTION)XNULL*//*XDEVMAN_EXPANSION_DISK_InputFailed*//*),	*/

	E(  E_EXP_DISK_INT_ST_LABELING,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_CONNECTED,/*E_EXP_DISK_INT_ST_FORMATTED_NO_LABEL,*/
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_InputFailed),

/*	E(  E_EXP_DISK_INT_ST_FORMATTED_NO_LABEL,
        E_EXP_DISK_INP_LABEL,
		E_EXP_DISK_INT_ST_LABELING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_SetLabel),
*/
	E(  E_EXP_DISK_INT_ST_DISMOUNTING,
        E_EXP_DISK_INP_DISMOUNTED,
		E_EXP_DISK_INT_ST_DISCONNECTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnect),

	E(  E_EXP_DISK_INT_ST_DISMOUNTING,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_DISCONNECTING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnect),

	E(  E_EXP_DISK_INT_ST_DISCONNECTING,
        E_EXP_DISK_INP_DISCONNECTED,
		E_EXP_DISK_INT_ST_DISCONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnected),

	E(  E_EXP_DISK_INT_ST_DISCONNECTING,
        E_EXP_DISK_INP_ERROR,
		E_EXP_DISK_INT_ST_DISCONNECTED,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Disconnected)
#ifdef XTVSER_FEATURE_HDD_EXTENDER
,
    E(  E_EXP_DISK_INT_ST_FORMATTED,
        E_EXP_DISK_INP_EHDD_ACTIVATE,
        E_EXP_DISK_INT_ST_EHDD_WAITING,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_eHDD_Waiting),

    E(  E_EXP_DISK_INT_ST_EHDD_WAITING,
        E_EXP_DISK_INP_ACTIVATE,
        E_EXP_DISK_INT_ST_ACTIVE,
        (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Activate)
#endif /* XTVSER_FEATURE_HDD_EXTENDER */

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	,
	E(	E_EXP_DISK_INT_ST_MOUNTING,
		E_EXP_DISK_INP_ACTIVATE,
		E_EXP_DISK_INT_ST_ACTIVE,
		(FSM_ACTION)XDEVMAN_EXPANSION_DISK_Activate)
	,
	E(	E_EXP_DISK_INT_ST_FOREIGN_DISK,
		E_EXP_DISK_INP_FORMATTED,
		E_EXP_DISK_INT_ST_MOUNTING,
            (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Mount)
    ,
    /*Special case handling.
      If an external disk having two partitions is connected to a pc and
      if the xtvfs partition is formatted using a different filesystem,when
      the disk is connected to box, logical device for ext2 will become active,while
      the logical device for  xtvfs will initiate the format. This state change will
      allow the remouting of ext2 partition after format is complete.
      */
    E(	E_EXP_DISK_INT_ST_ACTIVE,
            E_EXP_DISK_INP_FORMATTED,
            E_EXP_DISK_INT_ST_MOUNTING,
            (FSM_ACTION)XDEVMAN_EXPANSION_DISK_Mount)
        ,
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS XDEVMAN_EXPANSION_DISK_Init(XDEVMAN_StateChangeNotifyFunc pNotify,
									XBOOL* bDriveLetters,
									XUSHORT* pNextDriveLetter)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Init)

	int i = 0;
  	FSM_INIT	init; /* FSM initialization structure */

  	memset(ExpDisks, 0, sizeof(EXP_DISK_INFO) * XDEV_MAX_SUPPORTED_EXPANSION_DISKS);

	for (i=0; i<XDEV_MAX_SUPPORTED_EXPANSION_DISKS; i++) {
  		/* create an associated finite state machine per item */

		if(ExpDisks[i].fsm != 0)
			{
				FSM_Term(ExpDisks[i].fsm );
				ExpDisks[i].fsm  =0;
			}
  		memset( &init, 0, sizeof(FSM_INIT));

  		init.num_entries  = XELEMENTS(ExpDiskEntries);
  		init.entries      = ExpDiskEntries;
  		init.data		  = (void *)(&(ExpDisks[i]));
  		strncpy((char *)init.name, "", 20);

		ExpDisks[i].pLDevice = XNULL;

		ExpDisks[i].fsm = FSM_Init(&init);

		/* Initialize fsm timer */
		ExpDisks[i].exp_disk_timer.timer_proc = XDEVMAN_EXPANSION_DISK_TimerHandler;
		ExpDisks[i].exp_disk_timer.userdata = (void *)(&(ExpDisks[i]));
		ExpDisks[i].bExtracted = XFALSE;
		ExpDisks[i].bDeviceDataStored = XFALSE;
		ExpDisks[i].bRebootRequired = XFALSE;
		ExpDisks[i].ePartitionType = E_XPARTITION_TYPE_UNDEF;
		ExpDisks[i].bForbidUpdateModificationTime = XFALSE;
		ExpDisks[i].eOldState = E_EXP_DISK_INT_ST_NULL;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		ExpDisks[i].bIsEmptyLabel = XFALSE;
		ExpDisks[i].bShouldWaitforPVR = XFALSE;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
	}

	StateNotify = pNotify;

	DriveLettersPointer = bDriveLetters;
	NextDriveLetterPointer = pNextDriveLetter;

	return XSTATUS_OK;
}

XSTATUS XDEVMAN_EXPANSION_DISK_Term(void)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Term)

	int i = 0;

	StateNotify = XNULL;

	DriveLettersPointer = XNULL;

	for (i=0; i<XDEV_MAX_SUPPORTED_EXPANSION_DISKS; i++)
	{
		FSM_Term(ExpDisks[i].fsm);
	}

	return XSTATUS_OK;
}


XSTATUS XDEVMAN_EXPANSION_DISK_InitDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_InitDevice)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;


	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == XSTATUS_OK)
	{
		memset(pLDevice->device.expansionDisk.pPDeviceName, 0, XDEV_DEVICE_NAME_LENGTH);
		memset(pLDevice->device.expansionDisk.deviceName, 0, XDEV_DEVICE_NAME_LENGTH);
		memset(pLDevice->device.expansionDisk.diskLabel, 0, XTV_DISK_LABEL_LENGTH);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        memset(pLDevice->device.expansionDisk.diskUniqueID,
                                0, XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
		memset(pLDevice->device.expansionDisk.driveLetter, 0, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
		pLDevice->device.expansionDisk.nSectorSize = 0;
		pLDevice->device.expansionDisk.nSectorsNumberHi = 0;
		pLDevice->device.expansionDisk.nSectorsNumberLo = 0;

		status = XDEVMAN_EXPANSION_DISK_AssignStateMachine(pLDevice);
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "finished, status = %d",status);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == XSTATUS_OK);

	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_StartDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										   XDEV_DISCOVERY_LOGICAL_DEVICE* pDLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_StartDevice)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	EXP_DISK_INFO* pInfo = XNULL;

	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEVMAN_Lock(&lock_status, &status);

	if(status == XSTATUS_OK)
	{
		/*store information in the device*/
		strncpy((char*)pLDevice->device.expansionDisk.deviceName,
			(char*)pDLDevice->pcDeviceName, XDEV_DEVICE_NAME_LENGTH);
		strncpy((char*)pLDevice->device.expansionDisk.pPDeviceName,
			(char*)pDLDevice->pPDeviceName, XDEV_DEVICE_NAME_LENGTH);
		pLDevice->device.expansionDisk.nSectorSize =
			pDLDevice->expDiskInfo.nSectorSize;
		pLDevice->device.expansionDisk.nSectorsNumberHi =
			pDLDevice->expDiskInfo.nNumberSectorsHi;
		pLDevice->device.expansionDisk.nSectorsNumberLo =
			pDLDevice->expDiskInfo.nNumberSectorsLo;
		pLDevice->logDevFsType = pDLDevice->lDeviceFsType;
		status = XDEVMAN_EXPANSION_DISK_FindEntry(pLDevice, &pInfo);
	}

	if(status == XSTATUS_OK)
	{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		if (pInfo != XNULL )
		{
			/*If no of partitions is not 2 then set it as foreign disk*/
			pInfo->pLDevice->bIsForeignFormat = pLDevice->bIsForeignFormat;
		}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo,
			E_EXP_DISK_INP_CONNECT, XTRUE);
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "finished, status = %d",status);
	}

	XDEVMAN_Unlock(&lock_status);

	XDEBUG_ASSERT(status == XSTATUS_OK);

	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_StopDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										  XBOOL bExtracted)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_StopDevice)
	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	EXP_DISK_INFO* pInfo = XNULL;

	XDEVMAN_Lock(&lock_status, &status);

	if(status == XSTATUS_OK)
	{
		status = XDEVMAN_EXPANSION_DISK_FindEntry(pLDevice, &pInfo);
	}

	if(status == XSTATUS_OK)
	{
		pInfo->bExtracted = bExtracted;
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo,
			E_EXP_DISK_INP_UNPLUGGED, XTRUE);
	}
	/* else if entry is not found it should not be unplugged also */

	XDEVMAN_Unlock(&lock_status);

	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_TermDevice(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_TermDevice)
	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	EXP_DISK_INFO* pInfo = XNULL;

	XDEVMAN_Lock(&lock_status, &status);

	if(status == XSTATUS_OK)
	{
		status = XDEVMAN_EXPANSION_DISK_FindEntry(pLDevice, &pInfo);
	}

	if(status == XSTATUS_OK)
	{
		/* Have to be synchronous in the logical device to allow terminate devices
		in case of errors in the stopping process without additional state in
		the physical device*/
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo,
			E_EXP_DISK_INP_FREE, XFALSE);
	}

	XDEVMAN_Unlock(&lock_status);

	return status;
}


XSTATUS XDEVMAN_EXPANSION_DISK_ReceiveMessage(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_ReceiveMessage)
	XSTATUS status = XSTATUS_OK;

	if((msg==XNULL) || (msg->msg_class != E_XDEVMAN_MESSAGE_CLASS_LOGICAL_DEVICE))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	switch(msg->type)
	{
	case XDEVMAN_EXPANSION_DISK_MESSAGE_FSM:
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput((EXP_DISK_INFO*)(msg->XDEV_EXP_DISK_INFO),
			(E_EXP_DISK_INP)(msg->XDEV_EXP_DISK_FSM_INPUT), XFALSE);
		break;
	default:
		XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
		status = XDEVMAN_ERR_NOT_SUPPORTED;
		break;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_GetState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
										XUSHORT* pState)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetState)
	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	EXP_DISK_INFO* pInfo = XNULL;
	XUSHORT eIntState = (XUSHORT)E_EXP_DISK_INT_ST_NULL;

	XDEVMAN_Lock(&lock_status, &status);

	if(status == XSTATUS_OK)
	{
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
		status = XDEVMAN_EXPANSION_DISK_FindEntry(pLDevice, &pInfo);
	}

	if(status == XSTATUS_OK)
	{
		status = FSM_GetState(pInfo->fsm, &eIntState);

		if(status == XSTATUS_OK)
		{
			status = XDEVMAN_EXPANSION_DISK_ConvertState((E_EXP_DISK_INT_ST)eIntState, pState);
		}
	}
	/* else if entry is not found the state stays undef, error is returned */

	XDEVMAN_Unlock(&lock_status);

	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											 XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetDeviceInfo)

	if((pLDevice==XNULL) || (pDeviceInfo == XNULL))
	{
		XDEBUG_ERROR_2(0u, "Invalid parameter is given: pLDevice = 0x%x, pDeviceInfo = 0x%x",
			pLDevice, pDeviceInfo);
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(pDeviceInfo->deviceSpec.diskInfo.driveLetter != XNULL)
	{
		strncpy((char*)pDeviceInfo->deviceSpec.diskInfo.driveLetter, (char*)pLDevice->device.
			expansionDisk.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "DriveLetter points to NULL!!!");
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(pDeviceInfo->deviceSpec.diskInfo.diskLabel != XNULL)
	{
		strncpy((char*)pDeviceInfo->deviceSpec.diskInfo.diskLabel,
                (char*)pLDevice->device.expansionDisk.diskLabel,
                XTV_DISK_LABEL_LENGTH);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Disk label points to NULL!!!");
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	return XSTATUS_OK;
}

XSTATUS XDEVMAN_EXPANSION_DISK_IsEqual(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo,
									   XDEVMAN_LOGICAL_DEVICE* pLDevice,
									   XBOOL* pbEqual)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_IsEqual)

	if((pInfo==XNULL) || (pLDevice == XNULL) || (pbEqual == XNULL))
	{
		XDEBUG_ERROR_3(0u, "Invalid parameter is given: pInfo = 0x%x, pLDevice = 0x%x, pbEqual = 0x%x",
			pInfo, pLDevice, pbEqual);

		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pbEqual = XFALSE;

	switch(pInfo->key)
	{
	case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER:
		if(strncmp((char*)pInfo->value.driveLetter, (char*)pLDevice->device.expansionDisk.
			driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH)==0)
		{
			*pbEqual = XTRUE;
		}
		return XSTATUS_OK;
	case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL:
		if(strncmp((char*)pInfo->value.diskLabel, (char*)pLDevice->device.expansionDisk.diskLabel,
			XTV_DISK_LABEL_LENGTH)==0)
		{
			*pbEqual = XTRUE;
		}
		return XSTATUS_OK;
	default:
		XDEBUG_LOW_REPORT_2(0u, "The search criteria %d is not supported for the device type %d",
			pInfo->key, pLDevice->deviceType);
		return XDEVMAN_ERR_NOT_SUPPORTED;
	}
}

XSTATUS XDEVMAN_EXPANSION_DISK_Format(XDEVMAN_LOGICAL_DEVICE* pLDevice,
									  XDEVMAN_PROCESS_FORMAT_DATA* pData)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Format)
	XSTATUS status = XSTATUS_OK;
	EXP_DISK_INFO* pInfo = XNULL;
	XUSHORT diskState;

	if((pLDevice == XNULL) || (pData == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	XDEBUG_LOW_REPORT_1(0u, "Format for device handle = %d is requested!", pLDevice->hLDevice);

	status = XDEVMAN_EXPANSION_DISK_FindEntry(pLDevice, &pInfo);

	if(status == XSTATUS_OK)
	{
		pInfo->bRebootRequired = pData->bRebootRequired;
		pInfo->ePartitionType = pData->ePartitionType;
		pInfo->bForbidUpdateModificationTime = pData->bForbidUpdateModificationTime;
		pInfo->pLDevice->nCapabilitiesFlags = pData->nCapabilitiesFlags;
		pInfo->bDeviceDataStored = XTRUE;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		pLDevice->bIsForeignFormat = pInfo->pLDevice->bIsForeignFormat;
        pInfo->pLDevice->bIsForeignFormat = XFALSE;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

/* Moved to start format API */
#if 0
        /* Reset the flag before format.Next mount should work */
        IsLogicalDevForeignFormat = XFALSE;
#endif

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		status = XDEVMAN_EXPANSION_DISK_GetState(pLDevice,&diskState);
		/*Only for XTV PVR Disks active notification can be avoided*/
		if ( (status == 0) && ( diskState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) &&\
				( pData->nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR ) )
		{
			pInfo->bIsExplicitFormat = XTRUE;
		}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo,
			E_EXP_DISK_INP_FORMAT, XTRUE);
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_2(0u, "Format for device = %d failed with status = %d",
			pLDevice->hLDevice, status);
	}

	return status;
}

XSTATUS XDEVMAN_EXPANSION_DISK_IsFinalState(XDEVMAN_LOGICAL_DEVICE* pLDevice,
											XBOOL* pIsFinalState)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_IsFinalState)
	XSTATUS status = XSTATUS_OK;
	XUSHORT state = 0;

	if((pLDevice == XNULL) || (pIsFinalState == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*pIsFinalState = XFALSE;

	status = XDEVMAN_EXPANSION_DISK_GetState(pLDevice, &state);

	if(status == XSTATUS_OK)
	{
		if((state == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) ||
			(state == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT))
		{
			*pIsFinalState = XTRUE;
		}
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_2(0u, "for device = %d failed with status = %d",
			pLDevice->hLDevice, status);
	}

	return status;
}


/*---------------------------------------------------------------------------*/
/*--------- internal state machine transition functions ---------------------*/
/*---------------------------------------------------------------------------*/

PRVFUNC void XDEVMAN_EXPANSION_DISK_Dismount(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Dismount)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XSTATUS temp_status = XSTATUS_OK;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	XMSG msg;
#endif


	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			XDEVMAN_UNMOUNT_BY_FS(pInfo->pLDevice->logDevFsType,pInfo->pLDevice->device);
			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;
		}

		#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
                if(status == XSTATUS_OK)
                {
               #ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			   		if(pInfo->pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS)
			   #endif
                	{
		/*Need to power off the device before unbind*/
			   	    msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_MANAGER;
  			    	msg.type = E_XDEVMAN_MESSAGE_POWER_OFF_IMMEDIATELY;
			       	msg.info.l[0]=(XULONG)pInfo->pLDevice->hLDevice;
		    	   	status = XDEVMAN_SendMessage(&msg);
			   		if(status == XSTATUS_OK)
                	{
		/*Need delay of 20 secs before unbind. Introducing it here as for CDI XTVFS set power is synchronous. For HDI design need to be changed*/
		       			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*20);
                	}
					else
					{
						XDEBUG_ERROR_1(0u, "XDEVMAN_SendMessage failed, status = %d",status);
						XDEBUG_ASSERT(status == XSTATUS_OK);
					}
                }
                }
		#endif

		if(status == XSTATUS_OK)
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_DISMOUNTED, XTRUE);
		}
		else
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_Disconnect(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Disconnect)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			XDEVMAN_UNBIND_BY_FS(pInfo->pLDevice->logDevFsType,pInfo->pLDevice->device);

			if(status == XSTATUS_OK)
			{
				#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				if(pInfo->pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS)
				#endif
				{
				status = XDEVMAN_EXPANSION_DISK_ResetDriveLetter(
									pInfo->pLDevice->device.expansionDisk.driveLetter);
			}
			}

			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;
		}

		if(status == XSTATUS_OK)
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_DISCONNECTED, XTRUE);
		}
		else
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}


PRVFUNC void XDEVMAN_EXPANSION_DISK_Allocate(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Allocate)
	XCHAR str[20];
	XSTATUS status = XSTATUS_OK;
	XUSHORT eIntState = (XUSHORT)E_EXP_DISK_INT_ST_NULL;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		pInfo->next_input = E_EXP_DISK_INP_NULL;
		pInfo->bExtracted = XFALSE;
		pInfo->bDeviceDataStored = XFALSE;
		pInfo->bRebootRequired = XFALSE;
		pInfo->ePartitionType = E_XPARTITION_TYPE_UNDEF;
		pInfo->bForbidUpdateModificationTime = XFALSE;
		pInfo->eOldState = E_EXP_DISK_INT_ST_NULL;
		pInfo->pLDevice->nLastErrorStatus = XSTATUS_OK;
		pInfo->pLDevice->bErrorReported = XFALSE;
		sprintf((char*)str, "exp_disk:%lu", pInfo->pLDevice->hLDevice);
		FSM_SetName(pInfo->fsm,str);
		status = FSM_GetState(pInfo->fsm, &eIntState);
		pInfo->eOldState = (E_EXP_DISK_INT_ST)eIntState;
		if(status != XSTATUS_OK) XDEBUG_ASSERT(status ==XSTATUS_OK);
	}
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_Free(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Free)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;


	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			pInfo->pLDevice->nLastErrorStatus = XSTATUS_OK;
			pInfo->pLDevice->bErrorReported = XFALSE;

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));

			pInfo->next_input = E_EXP_DISK_INP_NULL;
			pInfo->bExtracted = XFALSE;
			pInfo->bDeviceDataStored = XFALSE;
			pInfo->bForbidUpdateModificationTime = XFALSE;
			pInfo->bRebootRequired = XFALSE;
			pInfo->ePartitionType = E_XPARTITION_TYPE_UNDEF;
			pInfo->eOldState = E_EXP_DISK_INT_ST_NULL;
			FSM_SetName(pInfo->fsm,(XCHAR*)"");
			pInfo->pLDevice->bStopped = XTRUE;
			pInfo->pLDevice = XNULL;
		}

		XDEVMAN_Unlock(&lock_status);
	}
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_Connect(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Connect)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	XCHAR pDriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
#else
	XCHAR pDriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] = XDEVMAN_INTERNAL_DRIVE_LETTER;
#endif
    XBOOL bTrytoBindAsEHDD = XFALSE;
  #else
    XCHAR pDriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
	int isXtvfsInit = XFALSE;
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#endif /*XTVSER_CONFIG_MW_OPENTV*/
	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		if(status == XSTATUS_OK)
		{
			memset(pDriveLetter,0,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
			if ( pInfo->pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS )
			{
			status = XDEVMAN_EXPANSION_DISK_GetDriveLetter(pDriveLetter);
				XDEBUG_LOW_REPORT_1(0U,"Get Drive Letter = %s",pDriveLetter);
			}
		}
#else
		DriveLettersPointer[0] = XTRUE;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
		memset(pDriveLetter,0,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
		strncpy(pDriveLetter, DEVICEMAN_GetPVRPath(), XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
#endif
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
		if(status == XSTATUS_OK)
		{
			strncpy((char *)pInfo->pLDevice->device.expansionDisk.driveLetter,
				(char *)pDriveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH) ;
		}

		if(status == XSTATUS_OK)
		{
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
			/*
			* Added following code for android
			* it should be handled once storage manager for android is completed
			*/

			pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE|XDEVMAN_LD_CAPABILITY_PVR;
#else
#if defined XTVSER_CONFIG_MW_OPENTV
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
		isXtvfsInit = XtvFsInitialised();
		if(isXtvfsInit == XTRUE)
		{
#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
#endif /*XTVSER_CONFIG_MW_OPENTV*/
			XDEVMAN_BIND_BY_FS(pInfo->pLDevice->logDevFsType,pInfo->pLDevice->device);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
            /* XDEVMAN_BIND_BY_FS sets capability as pvr in case of unsupported filesystem */
            /* For ext2, the capability should not be set as pvr */
            /* Hence overriding the setting here */

            if (( status == XSTATUS_OK ) &&
                (pInfo->pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_UNSUPPORTED) &&
                ( pInfo == &ExpDisks[0] ))
            {
                pInfo->pLDevice->nCapabilitiesFlags = 0;
            }
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
			if(status != XSTATUS_OK)  {
                /*binding as internal HDD failed. try to bind as eHDD*/
                XDEBUG_LOW_REPORT_0(0u,"binding to \"A:\" failed. try to bind as eHDD");
                bTrytoBindAsEHDD = XTRUE;
				status = XSTATUS_OK;
			}
            else   {
			    /*read label*/
                status = XTVFS_GetPartitionLabel(
                (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter),
                (char*)(pInfo->pLDevice->device.expansionDisk.diskLabel));
                if(XTVFS_SUCCEED  == status)    {
                    /*if it is NDSHDD_000, then proceed*/
                    if(!strncmp((char*)(pInfo->pLDevice->device.expansionDisk.diskLabel),
                        (char *)XDEVMAN_INTERNAL_DISK_LABEL,
                        XTV_DISK_LABEL_LENGTH))
                    {
    		    		pInfo->next_input = E_EXP_DISK_INP_MOUNT;
                        pInfo->pLDevice->nCapabilitiesFlags =
                                            XDEVMAN_INTERNAL_DISK_CAPABILITY;
                    }
                    /*else if it is NDSHDD_001, */
                    else if(!strncmp((char*)(pInfo->pLDevice->device.expansionDisk.diskLabel),
                        (char *)XDEVMAN_EXTERNAL_DISK_LABEL,
                        XTV_DISK_LABEL_LENGTH))
                    {
                        XDEBUG_LOW_REPORT_0(0u,"External HDD");
                        bTrytoBindAsEHDD = XTRUE;
                    }
                    else if('\0' == pInfo->pLDevice->device.expansionDisk.diskLabel[0])
                    {
                        /*Naama*/
                        /*INTERNAL HDD:XTVFS_GetPartitionLabel return XTVFS_SUCCEED + empty label.*/
                        pInfo->bIsEmptyLabel = XTRUE;
                        pInfo->pLDevice->nCapabilitiesFlags =
                                            XDEVMAN_INTERNAL_DISK_CAPABILITY;
						XDEBUG_LOW_REPORT_0(0u,"INTERNAL HDD: EMPTY label set");
                    }
                    else   {
                        /* DVR-Lite Used Disk*/
                        pInfo->pLDevice->bIsForeignFormat = XTRUE;
                        pInfo->bIsEmptyLabel = XTRUE;
                        pInfo->pLDevice->nCapabilitiesFlags =
                                            XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
						XDEBUG_LOW_REPORT_0(0u,"DVRLITE HDD: EMPTY label set");
                        bTrytoBindAsEHDD = XTRUE;
                    }
                }
                else {
                    /*Naama*/
                    /*External Disk: Before format, after bind, XTVFS_GetPartitionLabel will return XTVFS_ERROR.*/
                    pInfo->pLDevice->bIsForeignFormat = XTRUE;
                    pInfo->bIsEmptyLabel = XTRUE;
                    pInfo->pLDevice->nCapabilitiesFlags =
                                        XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
                    status = XSTATUS_OK;
					XDEBUG_LOW_REPORT_0(0u,"FORIEGN HDD: EMPTY label set");
                    bTrytoBindAsEHDD = XTRUE;
                }
                if(XTRUE == bTrytoBindAsEHDD)   {
                    /*then it has to be unbound*/
                    status = XTVFS_UnBind(
                        (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter));
                    XDEBUG_LOW_REPORT_2(0u,"UnBind %s %s",pInfo->pLDevice->device.expansionDisk.driveLetter,
                        (status == XSTATUS_OK)?"Success":"Failed");
                }
			}
			if((status == XSTATUS_OK)&& (XTRUE == bTrytoBindAsEHDD))
			{
			    /*bind to next drive letter, */
                memset(pDriveLetter,0,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
                status = XDEVMAN_EXPANSION_DISK_GetDriveLetter(pDriveLetter);
                if(XSTATUS_OK == status) {
                    status = XTVFS_Bind ((char*)(pInfo->pLDevice->device.expansionDisk.pPDeviceName),
                        (char*)(pInfo->pLDevice->device.expansionDisk.deviceName),
                        (char*)pDriveLetter,INVALID_PPART_INFO_BAG_HANDLE);
                    strncpy((char *)pInfo->pLDevice->device.expansionDisk.driveLetter,
            				(char *)pDriveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH) ;
                    if(XTVFS_SUCCEED != status){
                        XDEBUG_LOW_REPORT_1(0u,"binding to \"%s\" failed", pDriveLetter);
                    }
                    else {
                        XDEBUG_LOW_REPORT_1(0u,"binding to \"%s\" Success", pDriveLetter);
                        status = XTVFS_GetPartitionLabel(
                            (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter),
                            (char*)(pInfo->pLDevice->device.expansionDisk.diskLabel));
                        if(XTVFS_SUCCEED  == status)    {
                            /*if it is NDSHDD_000, then proceed*/
                            if(('\0' != pInfo->pLDevice->device.expansionDisk.diskLabel[0]) &&
                               (!strncmp((char*)(pInfo->pLDevice->device.expansionDisk.diskLabel),
                                         (char *)XDEVMAN_INTERNAL_DISK_LABEL, XTV_DISK_LABEL_LENGTH)))
                            {
                                /* already internal disk detected
                                    then it has to be unbound and ignored*/
                                status = XTVFS_UnBind(
                                    (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter));
                                status = X_ERROR;
                                XDEBUG_LOW_REPORT_1(0u,"internal disk already mounted: ignoring %s",
                                    pInfo->pLDevice->device.expansionDisk.pPDeviceName);
                            }
							/*else if it is NDSHDD_001, */
            				else if(!strncmp((char*)(pInfo->pLDevice->device.expansionDisk.diskLabel),
            					(char *)XDEVMAN_EXTERNAL_DISK_LABEL,
            					XTV_DISK_LABEL_LENGTH))
            				{
            					status = XSTATUS_OK;
            				}
            				else
            				{
            					pInfo->pLDevice->bIsForeignFormat = XTRUE;
            					pInfo->bIsEmptyLabel = XTRUE;
            					pInfo->pLDevice->nCapabilitiesFlags =
            							XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
            					XDEBUG_LOW_REPORT_0(0u,"DVRLITE_DISK :EMPTY label set");
            					status = XSTATUS_OK;
                            }
            			}
                        else
            			{
            				XDEBUG_LOW_REPORT_1(0u,"XTVFS_GetPartitionLabel returned %lu",status);
            				/*For Foreign Disk, no partition label will be available. But
            				 *set status to ok such that in mount it will throw foreign
            				 *disk error */
            				pInfo->pLDevice->bIsForeignFormat = XTRUE;
            				pInfo->bIsEmptyLabel = XTRUE;
            				pInfo->pLDevice->nCapabilitiesFlags =
            							XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
            				status = XSTATUS_OK;
                        }
                    }
                    if(XSTATUS_OK == status) {
                        XDEBUG_LOW_REPORT_0(0u,"set capability STREAMING_CONTENT_STORAGE");
                        pInfo->pLDevice->nCapabilitiesFlags =
                            XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
                        pInfo->bShouldWaitforPVR = XTRUE;
                    }
                    else    {
        				pInfo->next_input = E_EXP_DISK_INP_ERROR;
#ifdef XTVSER_CONFIG_PROJECT_MOR
    					pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode(status);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
    					status = XDEVMAN_ERR_DRIVE_BINDING_FAILED;
    	            }
    			}
                else {
                    XDEBUG_LOW_REPORT_1(0u,
                        "XDEVMAN_EXPANSION_DISK_GetDriveLetter returned %lu",status);
                }
			}
    		#endif /*XTVSER_FEATURE_HDD_EXTENDER		*/
    		#if defined XTVSER_CONFIG_MW_OPENTV
    		#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
    		}
    		else
    		{
    		    status = X_ERROR;
    		}
    		#endif /* XTVSER_CONFIG_PROJECT_FOXTEL */
    		#endif /*XTVSER_CONFIG_MW_OPENTV*/
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
			if(status == XSTATUS_OK)
			{
				pInfo->next_input = E_EXP_DISK_INP_MOUNT;
                XDEBUG_LOW_REPORT_0(0u,"connected: now mount");
			}
			else
			{
				pInfo->next_input = E_EXP_DISK_INP_ERROR;
                XDEBUG_LOW_REPORT_0(0u,"connect failed");
#ifdef XTVSER_CONFIG_PROJECT_MOR
				pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode(status);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
				status = XDEVMAN_ERR_DRIVE_BINDING_FAILED;
			}
		}

        pInfo->pLDevice->nLastErrorStatus = status;
        pInfo->pLDevice->bErrorReported = XFALSE;

        temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
        if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status == XSTATUS_OK);

        StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
        XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
        pInfo->eOldState = newState;

        /* not to check status here because there is possible error input, which should be sent anycase */
        XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, pInfo->next_input, XTRUE);

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}


PRVFUNC void XDEVMAN_EXPANSION_DISK_InputFailed(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_InputFailed)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
            if(XTRUE == pInfo->pLDevice->bIsForeignFormat)  {
                XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                        pInfo, E_EXP_DISK_INP_MOUNT, XTRUE);
            }
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}


PRVFUNC void XDEVMAN_EXPANSION_DISK_Mount(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Mount)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XTVFS_STATE xtvfs_state = XTVFS_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) && defined(ENABLE_EXT2_FOR_DVRLITE)
    XBOOL validationSuccess = XFALSE;
#endif

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
		if(status == XSTATUS_OK)
		{
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ACTIVATE, XTRUE);
#else
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        /*TBD: will have to remove when the same disk can be shared across
          STBs in a home network*/
	        if(XTRUE == pInfo->pLDevice->bIsForeignFormat)
			{
	            status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                        pInfo, E_EXP_DISK_INP_FS_NOT_SUPPORTED, XTRUE);
				/* unmount is not required in start format API even if no of partitions found is less than 2 */
				IsLogicalDevForeignFormat = XTRUE;
            pInfo->pLDevice->bIsForeignFormat = XFALSE;
        }
        else
        {
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

				/* condition is added to ignore mount attempt of any further partitions if previous partition is found as invalid */
			/*
			* Commented mounting code for android since android is the default owner for storage and
			* android mounts the storage before notifiying the application about HDD insertiton
			*/
            	if(IsLogicalDevForeignFormat == XFALSE)
            {
                XDEVMAN_MOUNT_BY_FS(pInfo->pLDevice->logDevFsType,pInfo->pLDevice->device);
            	}
				else
				{
					status = XSTATUS_ERROR;
				}

                if(status != XSTATUS_OK)
                {
#ifdef XTVSER_CONFIG_PROJECT_MOR
                    pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode(status);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
                    status = XDEVMAN_ERR_DRIVE_MOUNT_FAILED;
                }

                XDEBUG_LOW_REPORT_2(0U,"Status of Mounting of fs[%d]=%d\n",pInfo->pLDevice->logDevFsType,status);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				/* in case of fstype either found as extx or unsupported (other than xtvfs) */
                if (pInfo->pLDevice->logDevFsType != XDEVMAN_FILE_SYSTEM_TYPE_XTVFS)
                {
                	/* condition is added to identify if previous partition is invalid. If existed, current partition will also be declared as invalid */
                	if(IsLogicalDevForeignFormat == XFALSE)
                    {
                    	/* if mount of current partition is successfull */
                    if(status == XSTATUS_OK)
                    {
#ifdef ENABLE_EXT2_FOR_DVRLITE
                        /* Validate whether the configured and logical partion sizes match */
                        status = XDEVMAN_EXPANSION_DISK_ValidatePartionSizes(pInfo->pLDevice->hLDevice,&validationSuccess);

                        /* Move to Foreign Disk State to notify EPG if size validation failed */
                        if ((status == XSTATUS_OK) && (validationSuccess == XFALSE))
                        {
                            XDEBUG_LOW_REPORT_1(0U,"Partition Size Validation Failed for FS Type: [%d]\n",pInfo->pLDevice->logDevFsType);

								/* unmount the current mounted partition */
								XDEVMAN_UNMOUNT_BY_FS(pInfo->pLDevice->logDevFsType,pInfo->pLDevice->device);

                            IsLogicalDevForeignFormat = XTRUE;
                            temp_status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                                    pInfo,E_EXP_DISK_INP_FS_NOT_SUPPORTED, XTRUE );
                            if(temp_status == XSTATUS_OK) status = XSTATUS_OK;
                        }
                        else
#endif /* ENABLE_EXT2_FOR_DVRLITE */
                        {
                            status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                                    pInfo, E_EXP_DISK_INP_ACTIVATE, XTRUE);
                        }

                    }
						else /* in case of either unknown fstype or mount of current partition got failed */
	                    {
							if(pInfo->pLDevice->hLDevice != ExpDisks[0].pLDevice->hLDevice)
                    {
								/* unmount the previously mounted partition */
								XDEVMAN_UNMOUNT_BY_FS(ExpDisks[0].pLDevice->logDevFsType,ExpDisks[0].pLDevice->device);
							}

                        IsLogicalDevForeignFormat = XTRUE;
                        temp_status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                                pInfo,E_EXP_DISK_INP_FS_NOT_SUPPORTED, XTRUE );
                        if(temp_status == XSTATUS_OK) status = XSTATUS_OK;
                    }

                	}
                    else
                    {
                        temp_status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
                                pInfo,E_EXP_DISK_INP_FS_NOT_SUPPORTED, XTRUE );
                        if(temp_status == XSTATUS_OK) status = XSTATUS_OK;
                    }

					/* exit immediately */
                    XERR_GO_S(0);

                }
				else
#endif/*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
				{ /* in case of fstype is found as xtvfs  */
                pInfo->pLDevice->nLastErrorStatus = status;
                pInfo->pLDevice->bErrorReported = XFALSE;

                temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
                if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

                StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
                        XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
                pInfo->eOldState = newState;

		            if(IsLogicalDevForeignFormat == XTRUE)
            {
                /* We reach here if IsLogicalDevForeignFormat was set to xtrue because of foreign disk identification by ext2 logical device */
                /* In this case, forcing xtvfs logical device to detect a non supported fs */
                /* This case happens if we format only ext2 partition in  windows */

                temp_status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_FS_NOT_SUPPORTED, XTRUE);
                if(temp_status == XSTATUS_OK) status = XSTATUS_OK;

            }
            else
            {
                if(status == XSTATUS_OK)
                {
                    XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_READ_CONFIG, XTRUE);
                }
                else
                {
                    temp_status = XTVFS_GetState((char*)(pInfo->pLDevice->device.
                                expansionDisk.driveLetter), &xtvfs_state);

                    if((temp_status == XSTATUS_OK) && (xtvfs_state != XTVFS_STATE_INIT_FATAL) &&
                            (xtvfs_state != XTVFS_STATE_INIT_TIMED_OUT))
                    {
                        /* IN Bharthi DVR Lite TC [ST7111] STB, image been burned onto flash,empty OSD pop up arised in various
                           scenarios. On tracking the cause of the issue, when non-xtv HDD is inserted mount failure error
                           notification is send to engine and when engine gets the device info, it gets the status as CONNNECTED
                           instead of FOREIGN_DISK. In working scenario engine gets the mount failed error notification and in
                           getdevice info the activation state is FOREIGN_DISK and in the E_EXP_DISK_INP_FS_NOT_SUPPORTED activation
                           state change notification is given to engine.Issue happens bcoz after receiving the error notifiation,
                           engine acquires the lock in getdevice info before deviceman takes in the state transition. So making the
                           FSM as syncronous here to avoid the delay and accomplish the need. CQs are 1134455,1135443,1144478  */
                        /* here we want to change the current status because not supported FS is not error */

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
								if(pInfo->pLDevice->hLDevice != ExpDisks[0].pLDevice->hLDevice)
								{
									/* unmount the previously mounted partition */
									XDEVMAN_UNMOUNT_BY_FS(ExpDisks[0].pLDevice->logDevFsType,ExpDisks[0].pLDevice->device);
								}

								IsLogicalDevForeignFormat = XTRUE;
#endif/*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

                        temp_status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_FS_NOT_SUPPORTED, XFALSE /*XTRUE*/);
                        if(temp_status == XSTATUS_OK) status = XSTATUS_OK;

                    }
                    else
                    {
                        XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);
                    }

		                }

                }

            }

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        }
#endif
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
    XDEBUG_EXIT_POINT;
		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);

		}

	}

}

PRVFUNC void XDEVMAN_EXPANSION_DISK_ReadConfig(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_ReadConfig)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	XDEVMAN_Lock(&lock_status, &status);
	pInfo->next_input = E_EXP_DISK_INP_ACTIVATE;
	pInfo->pLDevice->bErrorReported = XFALSE;

	temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
	if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

	StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
		XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
	pInfo->eOldState = newState;

	if(status == XSTATUS_OK)
	{
		XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, pInfo->next_input, XTRUE);
	}
	XDEVMAN_Unlock(&lock_status);

#else
	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);
        if(status == XSTATUS_OK)
		{
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			status = XTVFS_GetPartitionLabel(
                (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter),
                (char*)(pInfo->pLDevice->device.expansionDisk.diskLabel));

			if(status == XSTATUS_OK)
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
			{
				status = XDEVMAN_EXPANSION_DISK_LoadDeviceData(pInfo->pLDevice);
				if(status == XSTATUS_OK)
				{
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
				#ifdef XTVSER_FEATURE_HDD_EXTENDER
    				XDEBUG_LOW_REPORT_2(0u,
        				"pInfo->bShouldWaitforPVR = %d, bIsPVR_Disk_Activated= %d\n",
        				pInfo->bShouldWaitforPVR, bIsPVR_Disk_Activated);
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
                    if(XTRUE == pInfo->pLDevice->bIsNewStb)
					{
                        pInfo->next_input = E_EXP_DISK_INP_DATA_STORE;
                    }
					if(XTRUE != pInfo->bIsEmptyLabel)
					{
						XDEBUG_LOW_REPORT_0(0u,"EMPTY label: NOT set");
                    }
                    if(XTRUE == pInfo->bIsEmptyLabel)
					{
                        /* set a new label if the existing label is empty
                         - it is possible that the process was interrupted */
                        pInfo->next_input = E_EXP_DISK_INP_LABEL;
						XDEBUG_LOW_REPORT_0(0u,"EMPTY label: set the label");
                    }
#ifdef XTVSER_FEATURE_HDD_EXTENDER
				    else if((XTRUE == pInfo->bShouldWaitforPVR) &&
                        (XFALSE == bIsPVR_Disk_Activated))
                    {
                        pInfo->next_input = E_EXP_DISK_INP_EHDD_ACTIVATE;
                    }
#endif/*XTVSER_FEATURE_HDD_EXTENDER*/
                    else
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
					{
                        pInfo->next_input = E_EXP_DISK_INP_ACTIVATE;
					}
    			}
                else
				{
#ifdef XTVSER_FEATURE_HDD_EXTENDER
                    if(XTRUE == pInfo->pLDevice->bIsForeignFormat)
					{
                        pInfo->next_input = E_EXP_DISK_INP_ERROR;
                        /*not checking for the unmount status here*/
                        XTVFS_UnMount(
                            (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter),
                            pInfo->bExtracted);
                        status = XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData(pInfo->pLDevice);
                    }
                    else
#endif  /* XTVSER_FEATURE_HDD_EXTENDER*/
					{
    					if(!pInfo->bDeviceDataStored)
    					{
    						status = XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData(pInfo->pLDevice);
            			}
    					if(status == XSTATUS_OK)
    					{
    						pInfo->next_input = E_EXP_DISK_INP_DATA_STORE;
    		            }
    					else
                        {
    						/* leave error status to store it in the nLastErrorStatus variable */
    						pInfo->next_input = E_EXP_DISK_INP_ERROR;
    					}
            		}
                }
            }
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
            else
			{
                /* set a new label if get partition label did not succeed
    			 : it is possible that the process was interrupted */
    			pInfo->next_input = E_EXP_DISK_INP_LABEL;
    			status = XSTATUS_OK;
    		}
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
			if(status != XSTATUS_OK)
			{
				status = XDEVMAN_ERR_DEVICE_DATA_READ;
			}
			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;

			if(status == XSTATUS_OK)
			{
				XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, pInfo->next_input, XTRUE);
			}
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
#endif
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_CannotMount(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_CannotMount)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
            #ifdef XTVSER_FEATURE_HDD_EXTENDER
            XDEBUG_LOW_REPORT_4(0u,"pInfo->bShouldWaitforPVR = %d,bIsPVR_Disk_Activated  = %d, xinit_clbk_hndl = 0x%x, XINIT_ILLEGAL_HANDLE = 0x%x",
                            pInfo->bShouldWaitforPVR,
                            bIsPVR_Disk_Activated,
                            xinit_clbk_hndl,XINIT_ILLEGAL_HANDLE);

            if( ( XTRUE == pInfo->bShouldWaitforPVR ) &&
                ( XFALSE == bIsPVR_Disk_Activated ) )
            {
                XDEBUG_LOW_REPORT_0(0u,"foriegn  eHDD: hold notification till box enters PVR mode");
                if(XINIT_ILLEGAL_HANDLE == xinit_clbk_hndl)
				{
                    status = XINIT_RegisterStateNotifyFunc(XDEVMAN_XINIT_Entermode_Callback, 0);
                    XDEBUG_ASSERT(status ==XSTATUS_OK);
					xinit_clbk_hndl = 0;
                }
            }
            else
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
            {
    			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
    			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

    			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
    				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
    			pInfo->eOldState = newState;
            }
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_Activate(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Activate)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	XDEVMAN_Lock(&lock_status, &status);
	XDEBUG_LOW_REPORT_0(0u, "Adding device to sam");

	status = SAM_AddDevice(
							pInfo->pLDevice->hLDevice,
							DEVICEMAN_GetPVRPath(),	//"/data/data/com.cisco.catis/"
							pInfo->pLDevice->logDevFsType,
							pInfo->pLDevice->nCapabilitiesFlags );
	XDEBUG_LOW_REPORT_3(0U, "pLDevice:0x%08X fsType:%d SAM_AddDevice ret status:%d", pInfo->pLDevice, pInfo->pLDevice->logDevFsType,  status);
	temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
	StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
	XDEVMAN_Unlock(&lock_status);
	XDEBUG_ASSERT(status == XSTATUS_OK);
#else
#ifdef XTVSER_CONFIG_PROJECT_MOR
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	XTVFSSTATUS errorStatus;
	XBOOL	partitionVisibilty = XTRUE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			/* temporary for Phase 1 the reboot code is in activation state machine */
			if(pInfo->bRebootRequired == XTRUE)
			{
				XDEBUG_EXTBEFORE_0(0u, "XMW_WarmBoot");
				XMW_WarmBoot();
				XDEBUG_EXTAFTER_0(0u, "XMW_WarmBoot");
			}

			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

#ifdef XTVSER_CONFIG_PROJECT_MOR

#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#ifdef XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS
			/*
			 * When build is not debug_selected or debug.i.e. only in
			 * release mode set partition visibility to false
			 */
#ifndef DEBUG
			partitionVisibilty = XFALSE;
#endif /*!DEBUG*/
#endif /* XTVSER_CONFIG_HIDE_XTVFS_PARTITIONS */
			if (pInfo->pLDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_XTVFS)
			{
				errorStatus = XTVFS_SetPartitionVisibility(
										(char*)pInfo->pLDevice->device.expansionDisk.driveLetter,
										partitionVisibilty );
				XDEBUG_LOW_REPORT_2(0u,"Partition Visiblity stat for [%s]= %d\n",
											pInfo->pLDevice->device.expansionDisk.driveLetter,
											errorStatus );
				status = errorStatus;
			}
#endif /*!XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

#endif /* XTVSER_CONFIG_PROJECT_MOR */

#ifdef XTVSER_FEATURE_HDD_EXTENDER
            if( ( bIsPVR_Disk_Activated == XFALSE ) && ( xinit_clbk_hndl == XINIT_ILLEGAL_HANDLE) )
			{
	            status = XINIT_RegisterStateNotifyFunc(XDEVMAN_XINIT_Entermode_Callback, 0);
				XDEBUG_ASSERT(status ==XSTATUS_OK);
				xinit_clbk_hndl = 0;
            }
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			status = SAM_AddDevice(
							pInfo->pLDevice->hLDevice,
							pInfo->pLDevice->device.expansionDisk.driveLetter,
							pInfo->pLDevice->logDevFsType,
							pInfo->pLDevice->nCapabilitiesFlags );
			XDEBUG_LOW_REPORT_1(0U,"SAM Add device Stat = %d",status);
			if ( pInfo->bIsExplicitFormat == XFALSE )
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
			{
			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			else
			{
				pInfo->bIsExplicitFormat = XFALSE;
			}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
			pInfo->eOldState = newState;
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
#endif
}

#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC void XDEVMAN_EXPANSION_DISK_eHDD_Waiting(_in_out_ EXP_DISK_INFO* pInfo)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_eHDD_Waiting)
    XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

            if(XSTATUS_OK == status)   {
    			pInfo->eOldState = newState;
            }
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}

}
#endif    /*XTVSER_FEATURE_HDD_EXTENDER*/

PRVFUNC void XDEVMAN_EXPANSION_DISK_StartFormat(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_StartFormat)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;
	int hFormatPBag;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XCHAR pLabel[XTV_DISK_LABEL_LENGTH];
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	XCHAR logDeviceName[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES][XDEV_DEVICE_NAME_LENGTH] = { 0 };
#ifdef ENABLE_EXT2_FOR_DVRLITE
       XBOOL bIsExplicitFormat = XFALSE;
	XUSHORT LDCounter;
	EXP_DISK_INFO* DiskInfo;
#endif
    int32_t numExtxSectorsHigh = 0;
    int32_t numExtxSectorsLow = 0;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
	XLONG retStat = 0;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		{
			XDEVMAN_PHYSICAL_DEVICE* pPDevice = XNULL;
			XDEVMAN_LOGICAL_DEVICE* pLDevice = XNULL;
			XUSHORT partitionIndex = 0;
			uint32_t numOfPartitions = 0;
			SHIMDeviceName phyDevice;
		    xint64_t    totalNumSectors,extxEndSectorNum;
			XLONG numOfSectorsLow = 0,numOfSectorsHigh = 0;
			ShimStoragePartitionSessionId formatsessionId;
			OSW_STORAGE_PARTITION_INFO extxPartitionInfo = { 0 },xtvfsPartitionInfo = { 0 };
			OSW_STORAGE_PARTITION_FSEXT_FORMAT extFormatParams = { 0 };
            XDEV_SECTOR_INFO sectorInfo = {0, 0, 0, 0, 0};

			status = XDEVMAN_GetLogicalDevice(pInfo->pLDevice->hLDevice,&pPDevice,&pLDevice);

			if ( status == XSTATUS_OK )
			{
				OSW_STORAGE_PARTITION_INFO partitionInfo={0};
				XUSHORT partitionCounter=0;

				phyDevice.name = pInfo->pLDevice->device.expansionDisk.pPDeviceName;
				phyDevice.length = strlen(phyDevice.name);
 				temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
				if(temp_status != XSTATUS_OK)	XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

				retStat = OSW_StoreGetNumberOfPartitions(phyDevice,(uint32_t*)&numOfPartitions);
				XDEBUG_ASSERT(retStat == XSTATUS_OK);

/* #ifdef ENABLE_EXT2_FOR_DVRLITE */
/*                 		bIsExplicitFormat = (numOfPartitions==2)?XTRUE:XFALSE; */
/*             			for ( LDCounter = 0; LDCounter<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;++LDCounter ) */
/*             			{ */
/*             				DiskInfo = &ExpDisks[LDCounter]; */
/*             				DiskInfo->bIsExplicitFormat=bIsExplicitFormat; */
/*             			} */
/* #endif */

				/*This condition check is added to avoid unmount if mount hasn't happened*/
				if(IsLogicalDevForeignFormat == XFALSE)
				{
				partitionInfo.deviceName.name = pInfo->pLDevice->device.expansionDisk.deviceName;\
				partitionInfo.deviceName.length = strlen(partitionInfo.deviceName.name);\

				for ( partitionCounter = 0; partitionCounter<numOfPartitions; ++partitionCounter )
				{
					retStat = OSW_StoreGetPartitionInfo(phyDevice,partitionCounter,&partitionInfo);\

					switch ( partitionInfo.type )
					{
						case OSW_STORAGE_PARTITION_FS_EXT_GENERIC:
						{
							retStat = OSW_StoreUnmountPartition(XDEVMAN_EXT_FS_MOUNT_POINT,0);
							XDEBUG_LOW_REPORT_1(0U,"Unmount EXTx Partition stat=%d",retStat);
							XERR_GO(XSTATUS_OK==retStat);
						}
						break;

						case OSW_STORAGE_PARTITION_FS_XTV:
						{
							status = XTVFS_UnMount((char*)pInfo->pLDevice->device.expansionDisk.driveLetter,
																							pInfo->bExtracted);
							XDEBUG_LOW_REPORT_1(0U,"Unmount XTV Partition stat=%d",status);
							XERR_GO(XSTATUS_OK==status);

							status = XTVFS_UnBind((char*)pInfo->pLDevice->device.expansionDisk.driveLetter);
							XDEBUG_LOW_REPORT_1(0U,"Unbind XTV Partition stat=%d",status);
							XERR_GO(XSTATUS_OK==status);
						}
						break;

						default:
						XDEBUG_LOW_REPORT_0(0U,"Unsupported File system. So NOP" );
						break;
					}
				}

				}
				else
				{
					/* Reset the flag to make sure Next mount should work */
        			IsLogicalDevForeignFormat = XFALSE;
				}

                            sprintf(pInfo->pLDevice->device.expansionDisk.driveLetter,"%s","A:");

#ifdef   ENABLE_EXT2_FOR_DVRLITE
				if ( (retStat == 0) && (pInfo->bIsExplicitFormat == XFALSE))
                            {
                                status = XTVFS_UnBind((char*)pInfo->pLDevice->device.expansionDisk.driveLetter);
                             }
#endif

				retStat = OSW_StoreStartPartitionSession(phyDevice,&formatsessionId );
				XDEBUG_LOW_REPORT_1(0U,"Start Partition session stat=%d",retStat);

				extxPartitionInfo.deviceName.name = (char*)logDeviceName[partitionIndex];
				for ( partitionIndex=0;partitionIndex<numOfPartitions;partitionIndex++ )
				{
					retStat = OSW_StoreGetPartitionInfo(phyDevice,partitionIndex,&extxPartitionInfo);
					XERR_GO(XSTATUS_OK==retStat);

					retStat = OSW_StoreDeletePartition(formatsessionId,&extxPartitionInfo );
					XDEBUG_LOW_REPORT_2(0U,"Delete Partition[%d] stat=%d",partitionIndex, retStat);
					XERR_GO(XSTATUS_OK==retStat);
				}
				retStat = OSW_StoreFinishPartitionSession(formatsessionId,(retStat==0)?
																				OSW_STORAGE_PARTITION_SESSION_COMMIT:\
																				OSW_STORAGE_PARTITION_SESSION_DISCARD);
				XDEBUG_LOW_REPORT_1(0U,"Finish Partition session for delete part stat=%d",retStat);
				XERR_GO(XSTATUS_OK==retStat);

				for ( partitionIndex=0;partitionIndex<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;partitionIndex++ )
				{

					sprintf ( logDeviceName[partitionIndex],"%s%d",
													phyDevice.name,(pPDevice->hPDevice+partitionIndex+1));
				}

				extxPartitionInfo.features = OSW_STORAGE_PARTITION_FEATURE_CHECKABLE|
													OSW_STORAGE_PARTITION_FEATURE_ALT_SUPERBLOCK;
				extxPartitionInfo.type = OSW_STORAGE_PARTITION_FS_EXT_GENERIC;
				xtvfsPartitionInfo.type = OSW_STORAGE_PARTITION_FS_XTV;

				partitionIndex = 0;
				extxPartitionInfo.deviceName.name =  logDeviceName[partitionIndex];
				extxPartitionInfo.deviceName.length = strlen(logDeviceName[partitionIndex]);
				extxPartitionInfo.startSector = i32_to_xint64_t(0,XDEVMAN_DATA_PART_START_SECTOR_NUM);

                sectorInfo.totalSectorsHigh = pPDevice->deviceInfo.massStorage.nSectorsNumberHi;
                sectorInfo.totalSectorsLow = pPDevice->deviceInfo.massStorage.nSectorsNumberLo;
                sectorInfo.numExtxSectorsHigh = 0;
                sectorInfo.numExtxSectorsLow  = 0;
                sectorInfo.sectorSize = pPDevice->deviceInfo.massStorage.nSectorSize;

                /* Note: Total Sectors fields in sectorInfo is modified by this function for rounding
                   off to cylinder boundary. */
	        	retStat = XDEVMAN_EXPANSION_DISK_GetNumExtxPartitionSectors(pPDevice->deviceInfo.massStorage.pcDeviceName,&sectorInfo);
				XERR_GO(XSTATUS_OK==retStat);

                totalNumSectors = i32_to_xint64_t(
                                    sectorInfo.totalSectorsHigh,
                                    sectorInfo.totalSectorsLow);

				XDEBUG_LOW_REPORT_2(0U,"Total No Of Sectors Low[%u] High[%u]",
															sectorInfo.totalSectorsLow,
															sectorInfo.totalSectorsHigh);

                extxEndSectorNum = i32_to_xint64_t(
									sectorInfo.numExtxSectorsHigh,
									sectorInfo.numExtxSectorsLow);

				extxPartitionInfo.numSectors = xint64_t_sub( &extxEndSectorNum,&extxPartitionInfo.startSector);
                numExtxSectorsHigh = xint64_t_high(&extxPartitionInfo.numSectors);
                numExtxSectorsLow = xint64_t_low(&extxPartitionInfo.numSectors);

				XDEBUG_LOW_REPORT_2(0U,"EXTx Start Sector Low[%u] High[%u]",
															xint64_t_low(&extxPartitionInfo.startSector),
															xint64_t_high(&extxPartitionInfo.startSector));

				XDEBUG_LOW_REPORT_2(0U,"EXTx No Of Sectors Low[%u] High[%u]",
															xint64_t_low(&extxPartitionInfo.numSectors),
															xint64_t_high(&extxPartitionInfo.numSectors));
				++partitionIndex;

				xtvfsPartitionInfo.deviceName.name =  (char*) logDeviceName[partitionIndex];
				xtvfsPartitionInfo.deviceName.length = strlen((char*)logDeviceName[partitionIndex]);
				xtvfsPartitionInfo.startSector = xint64_t_add(
															&extxPartitionInfo.startSector,
															&extxPartitionInfo.numSectors);

				/*XTVFS Start Sector should be aligned to 4K Boundary */
				XDEVMAN_ALIGN_TO_4K_BOUNDARY(xint64_t_low(&xtvfsPartitionInfo.startSector),numOfSectorsLow);
				XDEVMAN_ALIGN_TO_4K_BOUNDARY(xint64_t_high(&xtvfsPartitionInfo.startSector),numOfSectorsHigh);
				xtvfsPartitionInfo.startSector = i32_to_xint64_t(numOfSectorsHigh,numOfSectorsLow);
				XDEBUG_LOW_REPORT_2(0U,"XTV Start Sector Low[%u] High[%u]",
															xint64_t_low(&xtvfsPartitionInfo.startSector),
															xint64_t_high(&xtvfsPartitionInfo.startSector));

				xtvfsPartitionInfo.numSectors = xint64_t_sub( &totalNumSectors,&xtvfsPartitionInfo.startSector);
				XDEBUG_LOW_REPORT_2(0U,"XTV No Of Sectors Low[%u] High[%u]",
															xint64_t_low(&xtvfsPartitionInfo.numSectors),
															xint64_t_high(&xtvfsPartitionInfo.numSectors));
				retStat = OSW_StoreStartPartitionSession(phyDevice,&formatsessionId );
				XDEBUG_LOW_REPORT_1(0U,"Start Partition session stat=%d",retStat);
				XERR_GO(XSTATUS_OK==retStat);

				retStat = OSW_StoreCreatePartition( formatsessionId,&extxPartitionInfo);
				XDEBUG_LOW_REPORT_1(0U,"Create EXT Partition stat=%d",retStat);
				XERR_GO(XSTATUS_OK==retStat);

				retStat = OSW_StoreCreatePartition( formatsessionId,&xtvfsPartitionInfo);
				XDEBUG_LOW_REPORT_1(0U,"Create XTV Partition stat=%d",retStat);
				XERR_GO(XSTATUS_OK==retStat);

				retStat = OSW_StoreFinishPartitionSession(formatsessionId,(retStat==0)?
																				OSW_STORAGE_PARTITION_SESSION_COMMIT:\
																				OSW_STORAGE_PARTITION_SESSION_DISCARD);
				XDEBUG_LOW_REPORT_1(0U,"Finish Partition session for create part stat=%d",retStat);
				XERR_GO(XSTATUS_OK==retStat);
				/*We do have 512B or 4096B sector size only & for both the block size will be 4096*/
				extFormatParams.blockSize = XDEVMAN_4K_BLOCK_SIZE;
				extFormatParams.fmtFlags = OSW_STORAGE_PARTITION_FORMAT_EXT_FMT_DESTRUCTIVE;
				extFormatParams.fsFlags = XDEVMAN_EXT_FS_FORMAT_FLAG;
				retStat = OSW_StoreFormatPartition(&extxPartitionInfo,(void*)&extFormatParams );
				XDEBUG_LOW_REPORT_1(0U,"Format Partition stat=%d",retStat);
				/* Added to exit immediately in case of formatting failure */
				XERR_GO(XSTATUS_OK==retStat);

				sprintf(pInfo->pLDevice->device.expansionDisk.deviceName,"%s",logDeviceName[1]);
				pInfo->pLDevice->nCapabilitiesFlags = XDEVMAN_INTERNAL_DISK_CAPABILITY;
				pInfo->pLDevice->logDevFsType = XDEVMAN_FILE_SYSTEM_TYPE_XTVFS;
				if ( retStat == 0 )
				{

					XDEVMAN_BIND_BY_FS(XDEVMAN_FILE_SYSTEM_TYPE_XTVFS,pInfo->pLDevice->device);
					XDEBUG_LOW_REPORT_1(0U,"Bind XTV Partition stat=%d",status);
				}
			}
			XDEBUG_ASSERT(retStat == XSTATUS_OK);
		}
#endif /* XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */

		if(status == XSTATUS_OK)
		{
			status = XTVFS_CreatePpartInfoBag((char*)(pInfo->pLDevice->device.
				expansionDisk.driveLetter),&hFormatPBag);
		}

		if(status == XSTATUS_OK)
		{
			status = XTVFS_SetPpartInfoPartitionType(hFormatPBag, pInfo->ePartitionType);
		}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        pInfo->pLDevice->bIsNewStb = XTRUE;
        if(XDEVMAN_INTERNAL_DISK_CAPABILITY == pInfo->pLDevice->nCapabilitiesFlags)
		{
            /*it is a internal disk with PVR and database capability*/
            strncpy((char*)pLabel,
                XDEVMAN_INTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH);
            status = XSTATUS_OK;
        }
        else if(XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE == pInfo->pLDevice->nCapabilitiesFlags)
		{
            /*it is a external disk with only streaming capability*/
            strncpy((char*)pLabel,
                XDEVMAN_EXTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH);
            status = XSTATUS_OK;
        }
		if(status == XSTATUS_OK)
		{
			status = XTVFS_SetPpartInfoPartitionLabel(hFormatPBag, (char*)pLabel);
		}
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */

#if defined(XTVSER_ENABLE_PARTITION_MGMT) || defined (XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)
		if (status == XSTATUS_OK)
		{
			status = XTVFS_BindInfoSetManageVolumeAsPartition(hFormatPBag);
		}
#endif /* XTVSER_ENABLE_PARTITION_MGMT*/

		if((status == XSTATUS_OK) &&
           (pInfo->bForbidUpdateModificationTime == XTRUE))
		{
			status = XTVFS_SetPpartInfoDontUpdateModificationTime(hFormatPBag);
		}

/* Moved the formatting failure notification code for both ext2 and xtv under XDEBUG_EXIT_POINT */
#if 0
		if(status != XSTATUS_OK)
		{
#ifdef XTVSER_CONFIG_PROJECT_MOR
			pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode(status);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
			status = XDEVMAN_ERR_DRIVE_FORMAT_FAILED;
		}
#endif

		if(status == XSTATUS_OK)
		{
			status = XTVFS_FormatEx((char*)(pInfo->pLDevice->device.
				expansionDisk.driveLetter), hFormatPBag);

/* Moved the formatting failure notification code for both ext2 and xtv under XDEBUG_EXIT_POINT */
#if 0
			if(status != XSTATUS_OK)
			{
#ifdef XTVSER_CONFIG_PROJECT_MOR
				pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode(status);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
				status = XDEVMAN_ERR_DRIVE_FORMAT_FAILED;
			}

			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;
#endif

			XTVFS_DestroyPpartInfoBag(hFormatPBag);

/* Moved the formatting failure notification code for both ext2 and xtv under XDEBUG_EXIT_POINT */
#if 0
			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;
#endif
		}

		if(status == XSTATUS_OK)
		{
#ifdef ENABLE_EXT2_FOR_DVRLITE
		    if (pInfo->bIsExplicitFormat != XTRUE)
		    {
                strcpy(ExpDisks[0].pLDevice->device.expansionDisk.driveLetter,XDEVMAN_EXT_FS_MOUNT_POINT);
                ExpDisks[0].pLDevice->nCapabilitiesFlags =XDEVMAN_LD_CAPABILITY_DATABASE;
                ExpDisks[0].pLDevice->logDevFsType =XDEVMAN_FILE_SYSTEM_TYPE_EXT2;
                ExpDisks[0].pLDevice->device.expansionDisk.nSectorsNumberHi = numExtxSectorsHigh;
                ExpDisks[0].pLDevice->device.expansionDisk.nSectorsNumberLo = numExtxSectorsLow;

				/* Bind Extx partition irrespective of it's current binding status */
				if ( retStat == 0 )
				{
					/* Taking the backing up of pInfo and restoring it after the bind of extx partition */
					DiskInfo = pInfo;
					pInfo = &ExpDisks[0];
					XDEVMAN_BIND_BY_FS(XDEVMAN_FILE_SYSTEM_TYPE_EXT2,pInfo->pLDevice->device);
					XDEBUG_LOW_REPORT_1(0U,"Bind EXTx Partition stat=%d",status);
					pInfo = DiskInfo;
				}

				for ( LDCounter = 0; LDCounter<XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES;++LDCounter )
				{
					DiskInfo = &ExpDisks[LDCounter];
					sprintf(DiskInfo->pLDevice->device.expansionDisk.deviceName,"%s",logDeviceName[LDCounter]);
					XDEVMAN_EXPANSION_DISK_HandleFSMInput(DiskInfo, E_EXP_DISK_INP_FORMATTED, XTRUE);
				}
		    }
		    else
		    {
				XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_FORMATTED, XTRUE);
		    }
#else
		    XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_FORMATTED, XTRUE);
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
		}

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		XDEBUG_EXIT_POINT;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
		/* Handled the formatting failure notification for both ext2 and xtv in a single place */
		if((status != XSTATUS_OK) || (retStat != 0))
		{
#ifdef XTVSER_CONFIG_PROJECT_MOR
			pInfo->extendedErrCode = XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode((status != XSTATUS_OK)? status : retStat);
#endif /* XTVSER_CONFIG_PROJECT_MOR */
			status = XDEVMAN_ERR_DRIVE_FORMAT_FAILED;

			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;

			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);

			XDEBUG_ERROR_1(0u, "finished, status = %d",status);

		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);

	}

}

PRVFUNC void XDEVMAN_EXPANSION_DISK_SetLabel(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_SetLabel)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XULONG nSerialID = 0;
	XULONG nTicks = 0;
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
    XCHAR pLabel[XTV_DISK_LABEL_LENGTH];
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		if(status == XSTATUS_OK)
		{
			XDEBUG_EXTBEFORE_0(0u, "X_GetIrdSerialNumber");
			status = X_GetIrdSerialNumber(&nSerialID);
			XDEBUG_EXTAFTER_2(0u, "X_GetIrdSerialNumber finished with status = %d, Serial ID = %d", status, nSerialID);
		}

		if(status == XSTATUS_OK)
		{
			XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Get_Time_In_Ticks");
			nTicks = X_NDS_OS_Get_Time_In_Ticks();
			XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Get_Time_In_Ticks, time in ticks = %d", nTicks);

			nTicks = nTicks & 0xFFF;

			sprintf((char*)pLabel,"%8x.%3x",(unsigned int)nSerialID, (unsigned int)nTicks);

			pLabel[XTV_DISK_LABEL_LENGTH-1]='\0';
		}
		#else
			status = XSTATUS_ERROR;
        if(XDEVMAN_INTERNAL_DISK_CAPABILITY == pInfo->pLDevice->nCapabilitiesFlags)
		{
                /*it is a internal disk with PVR and database capability*/
                strncpy((char*)pLabel,
                    XDEVMAN_INTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH);
                status = XSTATUS_OK;
            }
        else if(XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE == pInfo->pLDevice->nCapabilitiesFlags)
		{
                /*it is a external disk with only streaming capability*/
                strncpy((char*)pLabel,
                    XDEVMAN_EXTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH);
                status = XSTATUS_OK;
            }
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
        if(XSTATUS_OK == status)
		{
                status = XTVFS_SetPartitionLabel (
                    (char*)(pInfo->pLDevice->device.expansionDisk.driveLetter),
                    (char*)pLabel);
            }
		if(XSTATUS_OK == status)
		{
                strncpy((char*)pInfo->pLDevice->device.expansionDisk.diskLabel,
                                            (char *)pLabel, XTV_DISK_LABEL_LENGTH);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                pInfo->bIsEmptyLabel = XFALSE;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
			}

			if(XSTATUS_OK != status)
			{
				status = XDEVMAN_ERR_DRIVE_LABELING_FAILED;
			}
			pInfo->pLDevice->nLastErrorStatus = status;
			pInfo->pLDevice->bErrorReported = XFALSE;

			temp_status = XDEVMAN_EXPANSION_DISK_GetState(
                                            pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;
		}

		if(status == XSTATUS_OK)
		{
		     if((pInfo->bDeviceDataStored) ||
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        (XTRUE == pInfo->pLDevice->bIsNewStb))
				#else
		(0))
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
				XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_DATA_STORE, XTRUE);
			else
			{
				XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_READ_CONFIG, XTRUE);
			}
		}
		else
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}
		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_StoreData(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_StoreData)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			status = XDEVMAN_EXPANSION_DISK_StoreDeviceData(pInfo->pLDevice);
		}

		if(status != XSTATUS_OK)
		{
			status = XDEVMAN_ERR_DEVICE_DATA_WRITE;
		}
		pInfo->pLDevice->nLastErrorStatus = status;
		pInfo->pLDevice->bErrorReported = XFALSE;

		temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
		if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

		StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
			XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
		pInfo->eOldState = newState;

		if(status == XSTATUS_OK)
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_READ_CONFIG, XTRUE);
		}
		else
		{
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_ERROR, XTRUE);
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}

PRVFUNC void XDEVMAN_EXPANSION_DISK_Disconnected(_in_out_ EXP_DISK_INFO* pInfo)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_Disconnected)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	if((pInfo == XNULL) || (pInfo->pLDevice==XNULL))
	{
		XDEBUG_ASSERT_ZERO("NULL pointer received!!!");
	}
	else
	{
		XDEVMAN_Lock(&lock_status, &status);

		if(status == XSTATUS_OK)
		{
			temp_status = XDEVMAN_EXPANSION_DISK_GetState(pInfo->pLDevice, &newState);
			if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

			StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
				XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
			pInfo->eOldState = newState;

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
			status = SAM_RemoveDevice(pInfo->pLDevice->hLDevice);
			XDEBUG_LOW_REPORT_1(0U,"SAM remove device Stat = %d",status);
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
			XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, E_EXP_DISK_INP_FREE, XTRUE);
		}

		if(status != XSTATUS_OK)
		{
			XDEBUG_ERROR_1(0u, "finished, status = %d",status);
		}

		XDEVMAN_Unlock(&lock_status);
		XDEBUG_ASSERT(status == XSTATUS_OK);
	}
}

/*---------------------------------------------------------------------------*/
/*-------------------- internal functions -----------------------------------*/
/*---------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_TimerHandler(_in_out_ ALARM_ABS *pAlarm)
/*!<
  \Description: Callback function executed when the timer expires.
  \Parameters:
		alarm - the timer that expired.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* lock is not done in this function because it is called within the timer context */
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_TimerHandler)

	XSTATUS status = XSTATUS_OK;
	EXP_DISK_INFO *pInfo = XNULL;

	/* get the expansion disk info */
	pInfo = (EXP_DISK_INFO *) (pAlarm->userdata);

	/* process the input associated with the timer */
	if (status == XSTATUS_OK) {
		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(pInfo, pInfo->next_input, XTRUE);
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_HandleFSMInput(_in_ EXP_DISK_INFO *pInfo,
													  _in_ E_EXP_DISK_INP fsm_input,
													  _in_ XBOOL is_async)
/*!<
  \Description: Handles FSM input. It can be done synchronously or asynchronously
  \Parameters:
      \- pInfo :		device to which the input will be applied
      \- fsm_input :	FSM input
      \- is_async :		synchronous or asynchronous handling of the input
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_HandleFSMInput)

  	XSTATUS	status = XSTATUS_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	XDEBUG_ASSERT(pInfo!=XNULL);

	if((pInfo == XNULL) || (fsm_input<=E_EXP_DISK_INP_NULL) ||
		(fsm_input >= E_EXP_DISK_INP_LAST))
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	if (is_async == XTRUE)
	{
		/* send message to handle state transitions */
		msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_LOGICAL_DEVICE;
  		msg.type = XDEVMAN_EXPANSION_DISK_MESSAGE_FSM;
		msg.XDEV_EXP_DISK_INFO = (XLONG)pInfo;
		msg.XDEV_EXP_DISK_FSM_INPUT = (XSHORT)fsm_input;
		status = XDEVMAN_SendMessage(&msg);
	} else {
		/* process the input by the FSM immediately */
		if (pInfo->pLDevice != XNULL)
		{
			status = FSM_Input (pInfo->fsm, (XUSHORT)fsm_input);
		}
	}


	return status;

}

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_AssignStateMachine(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_AssignStateMachine)

  	XSTATUS	status = XSTATUS_OK;
	int i = 0;
	XBOOL bFound = XFALSE;

	if(pLDevice == XNULL)
	{
		status = XDEVMAN_ERR_INVALID_PARAM;
	}

	for(i=0; i<XDEV_MAX_SUPPORTED_EXPANSION_DISKS && status == XSTATUS_OK; i++)
	{
		if(ExpDisks[i].pLDevice == XNULL)
		{
			ExpDisks[i].pLDevice = pLDevice;

			status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(&(ExpDisks[i]),
				E_EXP_DISK_INP_ALLOCATE, XFALSE);

			bFound = XTRUE;
			break;
		}
	}

	if((status == XSTATUS_OK) && (bFound == XFALSE))
	{
		status = XDEVMAN_ERR_NO_FREE_ENTRY;
	}

	if(status != XSTATUS_OK)
	{
		XDEBUG_ERROR_1(0u, "Did not succeed to assign a state machine to device due to error = %d",
			status);
	}

	XDEBUG_ASSERT(status == XSTATUS_OK);

	return status;
}

/* preferably move the function to a base class for all logical devices -
BASE_LOGICAL_DEVICE - a new module. Currently, will stay here until
a new device requires drive letter (and may be additional generic functionality)
will not be added*/
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetDriveLetter(XCHAR* pDriveLetter)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetDriveLetter)

    XUSHORT nStartLetter = 0;
	int i = 0;

	if((NextDriveLetterPointer == XNULL) || (DriveLettersPointer == XNULL))
	{
		XDEBUG_ASSERT_ZERO("Pointer is not initialized!");
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	if(DriveLettersPointer == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	nStartLetter = *NextDriveLetterPointer;

	for(i=*NextDriveLetterPointer; i<XDEVMAN_MAX_LETTERS; i++)
	{
		if(DriveLettersPointer[i]==XFALSE)
		{
			sprintf((char*)pDriveLetter,"%c:",i+'A');
			DriveLettersPointer[i]=XTRUE;
			*NextDriveLetterPointer = i+1;
			if(*NextDriveLetterPointer>=(XDEVMAN_MAX_LETTERS-1))
			{
				/* 0 = A: is reserved for internal disk only */
				*NextDriveLetterPointer=XDEVMAN_START_LETTER;
			}
			return XSTATUS_OK;
		}
	}

	for(i=XDEVMAN_START_LETTER; i<nStartLetter; i++)
	{
		if(DriveLettersPointer[i]==XFALSE)
		{
			sprintf((char*)pDriveLetter,"%c:",i+'A');
			DriveLettersPointer[i]=XTRUE;
			*NextDriveLetterPointer = i+1;
			if(*NextDriveLetterPointer>=(XDEVMAN_MAX_LETTERS-1))
			{
				/* 0 = A: is reserved for internal disk only */
				*NextDriveLetterPointer=XDEVMAN_START_LETTER;
			}
			return XSTATUS_OK;
		}
	}

	sprintf((char*)pDriveLetter,"%c", ' ');
	return XDEVMAN_ERR_NO_FREE_ENTRY;
}

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_FindEntry(XDEVMAN_LOGICAL_DEVICE* pLDevice,
												 EXP_DISK_INFO** ppInfo)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_FindEntry)
	int i = 0;

	if((pLDevice == XNULL) || (ppInfo == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	*ppInfo = XNULL;

	for(i=0;i<XDEV_MAX_SUPPORTED_EXPANSION_DISKS;i++)
	{
		if(ExpDisks[i].pLDevice != XNULL)
		{
			if(pLDevice->hLDevice == ExpDisks[i].pLDevice->hLDevice)
			{
				*ppInfo = &(ExpDisks[i]);
				return XSTATUS_OK;
			}
		}
	}

	return XDEVMAN_ERR_NOT_FOUND;
}

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ConvertState(E_EXP_DISK_INT_ST eIntState,
													XUSHORT* pState)
{
	switch(eIntState)
	{
	case E_EXP_DISK_INT_ST_NULL:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
		return XSTATUS_OK;
	case E_EXP_DISK_INT_ST_DISCONNECTED:
	case E_EXP_DISK_INT_ST_DISCONNECTING:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED;
		return XSTATUS_OK;
	case E_EXP_DISK_INT_ST_CONNECTED:
	case E_EXP_DISK_INT_ST_MOUNTING:
/*	case E_EXP_DISK_INT_ST_MOUNTING_NO_LABEL:	*/
	case E_EXP_DISK_INT_ST_LABELING:
/*	case E_EXP_DISK_INT_ST_FORMATTED_NO_LABEL:*/
	case E_EXP_DISK_INT_ST_FORMATTING:
	case E_EXP_DISK_INT_ST_DISMOUNTING:
	case E_EXP_DISK_INT_ST_STORING_DATA:
#ifdef XTVSER_FEATURE_HDD_EXTENDER
   	case E_EXP_DISK_INT_ST_EHDD_WAITING:
#endif
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED;
		return XSTATUS_OK;
	case E_EXP_DISK_INT_ST_FORMATTED:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED;
		return XSTATUS_OK;
	case E_EXP_DISK_INT_ST_FOREIGN_DISK:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT;
		return XSTATUS_OK;
	case E_EXP_DISK_INT_ST_ACTIVE:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE;
		return XSTATUS_OK;
	default:
		*pState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
		return XDEVMAN_ERR_INVALID_PARAM;
	}
}

PRVFUNC XBOOL XDEVMAN_EXPANSION_DISK_IsSendRequired(XUSHORT oldState,
													XUSHORT newState)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_IsSendRequired)

/*	switch(newState)
	{
	case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
	case XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED:
	case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT:
	case XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED:
	case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
		XDEBUG_HIGH_REPORT_1(0u, "Send notification on state %d", newState);
		return XTRUE;
	}
	*/
	if(oldState != newState)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_StoreDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_StoreDeviceData)
	XSTATUS status = XSTATUS_OK;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanFileName[24] = "";
	XDEVMAN_DESCRIPTOR_HEADER desc_header;
	int numBytesWritten = 0;
	int isDir = XFALSE;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XI64    ptarget;
    int     numBytesRead = 0;
    XULONG  shared_stb_info_len = 0;
    XULONG  stblist_index= 0;
	XDEVMAN_DESCRIPTOR_VERSION_3 desc;
    XDEVMAN_SHARED_STBS SharedSTBs[XDEVMAN_DISK_MAX_STBS_SUPPORTED];
	xtvfsFile xfsDevmanBupFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanBupFileName[24] = "";
    XUCHAR* streamPtr = (XUCHAR*)SharedSTBs;
    XLONG   temp = 0;
	#else
	XDEVMAN_DESCRIPTOR_VERSION_2 desc;
#endif /*	XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */


	if(pLDevice == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	sprintf ( xfsDevmanFileName, "%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_FILE );

	fsStat = XTVFS_IsDir(xfsDevmanFileName, (Nboolean*)(&isDir));
	if(fsStat == XTVFS_SUCCEED)
	{
		XTVFS_Delete(xfsDevmanFileName);
	}
	/* do not check status here, because it is possible that the file does not exist */

	fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanFile) ;

	XERR_GO(fsStat == XTVFS_SUCCEED);

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	desc_header.m_nVersion = 3;
	#else
	desc_header.m_nVersion = 2;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

	desc_header.m_nSize = sizeof(desc);
	fsStat = XTVFS_WriteEx(xfsDevmanFile, (char*)(&desc_header), sizeof(XDEVMAN_DESCRIPTOR_HEADER), &numBytesWritten);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(XDEVMAN_DESCRIPTOR_HEADER));

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	fsStat = XTVFS_ReadEx(xfsDevmanFile, (char*)(&desc),
                            desc_header.m_nSize, &numBytesRead);
	XERR_GO(fsStat == XTVFS_SUCCEED);
    XDEBUG_LOW_REPORT_3(0u,"numBytesRead = %lu, sizeof(XDEVMAN_DESCRIPTOR_VERSION_3) = %lu, %s",
        numBytesRead, sizeof(XDEVMAN_DESCRIPTOR_VERSION_3),
        (XTRUE == pLDevice->bIsNewStb)?"new STB":"not new STB");

	if((numBytesRead != sizeof(XDEVMAN_DESCRIPTOR_VERSION_3)) && (XTRUE == pLDevice->bIsNewStb))
    {
    /* fresh disk / first time eHDD scenario*/
        memset(&desc, '\0', sizeof(XDEVMAN_DESCRIPTOR_VERSION_3));
        /*load default values */
        status = XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData(pLDevice);
		strncpy((char*)desc.magic_string,
		        XDEVMAN_MAGIC_STRING, XDEVMAN_MAX_MAGIC_STRING_LEN);
        XDEBUG_LOW_REPORT_1(0u,"Disk_Unique_ID %s",
                pLDevice->device.expansionDisk.diskUniqueID);
        strncpy((char*)desc.Disk_Unique_ID,
                (char*)pLDevice->device.expansionDisk.diskUniqueID,
                XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);
        desc.Sharing_STBs_Count = pLDevice->nSharing_STBs_Count;
	}
	sprintf ( xfsDevmanBupFileName,"%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_BUP_FILE);
	fsStat = XTVFS_Open (xfsDevmanBupFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0,&xfsDevmanBupFile) ;
	XERR_GO(fsStat == XTVFS_SUCCEED);

	fsStat = XTVFS_WriteEx(xfsDevmanBupFile,(char*)(&desc_header), sizeof(XDEVMAN_DESCRIPTOR_HEADER), &numBytesWritten);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(XDEVMAN_DESCRIPTOR_HEADER));

    //checksum32; /* for below section*/
    memset((void*)(&SharedSTBs),0,
        (XDEVMAN_DISK_MAX_STBS_SUPPORTED *sizeof(XDEVMAN_SHARED_STBS)));

    if(XTRUE == pLDevice->bIsNewStb) {
        /* this disk is being connected first time to this STB*/
        shared_stb_info_len = (desc.Sharing_STBs_Count - 1) * (sizeof(XDEVMAN_SHARED_STBS));
        if(0 != shared_stb_info_len)    {
            /*if there are other STB Descriptors, cache them*/
            fsStat = XTVFS_ReadEx(xfsDevmanFile, (char*)(&SharedSTBs),
                      shared_stb_info_len, &numBytesRead);

            XERR_GO(fsStat == XTVFS_SUCCEED);
            if(numBytesRead != shared_stb_info_len)     {
                desc.Sharing_STBs_Count = 1;    /* assume fresh disk scenario*/
                /* handle the error case
                should we assert ?*/
            }
        }
        stblist_index = desc.Sharing_STBs_Count - 1;
        SharedSTBs[stblist_index].capability_flags = pLDevice->nCapabilitiesFlags;

        sscanf((char*)pLDevice->device.expansionDisk.diskUniqueID, "%08x.%08x",
                                (unsigned int *)&(SharedSTBs[stblist_index].STBserialID), (unsigned int *)&temp);

        XDEBUG_LOW_REPORT_3(0u,"Disk_Unique_ID = %s, read_serial_id = 0x%08x, timestamp = 0x%08x",
                                pLDevice->device.expansionDisk.diskUniqueID,
                                (unsigned int *)SharedSTBs[stblist_index].STBserialID, (unsigned int *)temp);
        /*add length of new disk descriptor*/
        shared_stb_info_len = (sizeof(XDEVMAN_SHARED_STBS) * desc.Sharing_STBs_Count);
        desc.checksum32 = XDEVMAN_EXPANSION_DISK_calculateChkSm((XUCHAR*)(&SharedSTBs), shared_stb_info_len);
    }
    XI64SetLong(&ptarget, 0, sizeof(XDEVMAN_DESCRIPTOR_HEADER));
    fsStat = XTVFS_Seek(xfsDevmanFile, &ptarget, XFS_SEEK_MODE_SET, 0);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	#else
	desc.m_nCapabilitiesFlags = pLDevice->nCapabilitiesFlags;
#endif/*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

	fsStat = XTVFS_WriteEx(xfsDevmanFile, (char*)(&desc), sizeof(desc), &numBytesWritten);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(desc));

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	fsStat = XTVFS_WriteEx(xfsDevmanBupFile, (char*)(&desc), sizeof(desc), &numBytesWritten);
	XERR_GO(fsStat == XTVFS_SUCCEED);
	XERR_GO(numBytesWritten == sizeof(desc));

    if(XTRUE == pLDevice->bIsNewStb)
	{
    	fsStat = XTVFS_WriteEx(xfsDevmanFile, (char*)streamPtr, shared_stb_info_len, &numBytesWritten);
        XDEBUG_LOW_REPORT_3(0u,"XTVFS_WriteEx stat = %u, shared_stb_info_len (%lu),numBytesWritten(%lu)",
                                fsStat, shared_stb_info_len, numBytesWritten);
    	XERR_GO(fsStat == XTVFS_SUCCEED);
    	XERR_GO(numBytesWritten == shared_stb_info_len);
        pLDevice->bIsNewStb = XFALSE;

		fsStat = XTVFS_WriteEx(xfsDevmanBupFile, (char*)streamPtr, shared_stb_info_len, &numBytesWritten);
		XDEBUG_LOW_REPORT_3(0u,"XTVFS_WriteEx stat = %u, shared_stb_info_len (%lu),numBytesWritten(%lu)",
								fsStat, shared_stb_info_len, numBytesWritten);
		XERR_GO(fsStat == XTVFS_SUCCEED);
		XERR_GO(numBytesWritten == shared_stb_info_len);
    }
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

	/* just try to flush it without errors check */
	XTVFS_Flush(xfsDevmanFile);

	XDEBUG_EXIT_POINT;
	if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanFile);
	}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	if ( xfsDevmanBupFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanBupFile);
	}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
	if(fsStat != XTVFS_SUCCEED)
	{
		status = XDEVMAN_ERR_DEVICE_DATA_WRITE;
	}
	XDEBUG_ASSERT(status == XSTATUS_OK);
	return status;
}

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC XTVFSSTATUS XDEVMAN_EXPANSION_DISK_RecoverFile ( xtvfsFile hSrcFile, xtvfsFile hDestFile )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_RecoverFile)
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	XUCHAR buffer[100] = {0};
	int32_t bytesRead = 0,bytesWritten = 0;
	XI64 fileSize = {0};
	XLONG dummy;
	XULONG bytes_remaining,bytesToRead = 100;

	XDEBUG_EAPIENTER_0(0u,"-");
	fsStat = XTVFS_GetSize(hSrcFile,&fileSize);
	if (fsStat == XTVFS_SUCCEED )
	{
		XI64GetLong(&fileSize, &dummy, &bytes_remaining);
		XDEBUG_HIGH_REPORT_1(0u, "File Size = %d", bytes_remaining);
		while ( bytes_remaining )
		{
			if ( bytes_remaining <= bytesToRead )
			{
				bytesToRead = bytes_remaining;
			}
			fsStat = XTVFS_ReadEx ( hSrcFile,buffer,bytesToRead,&bytesRead);
			XDEBUG_HIGH_REPORT_4(0U,"Read Status = 0x%x, buffer = 0x%x, bytestoread=%d,bytesRead=%d",fsStat,buffer,bytesToRead, bytesRead);
			if (fsStat == XTVFS_SUCCEED)
			{
				fsStat = XTVFS_WriteEx ( hDestFile,buffer,bytesRead,&bytesWritten );
				XDEBUG_HIGH_REPORT_4(0U,"Write Status = 0x%x, buffer = 0x%x, bytesread=%d,bytesWritten=%d",fsStat,buffer,bytesToRead, bytesWritten);
				if ((fsStat != XTVFS_SUCCEED)||(bytesRead!=bytesWritten))
				{
					break;
				}
			}
			else
	 		{
				break;
			}

			bytes_remaining -= bytesToRead;
		}
	}
	XDEBUG_LOW_REPORT_1(0U,"Return Status = 0x%x",fsStat);
	return fsStat;
}
#endif /* XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_LoadDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_LoadDeviceData)
	XSTATUS status = XSTATUS_OK;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	xtvfsFile xfsDevmanFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
	char xfsDevmanFileName[24] = "";
	XDEVMAN_DESCRIPTOR_HEADER desc_header;
	int numBytesRead = 0;
#ifndef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XDEVMAN_DESCRIPTOR_VERSION_2 desc_ver_2;
#else
    XULONG shared_stb_info_len = 0;
    XULONG nSerialID = 0;
    XULONG read_serial_id = 0;
    XULONG calc_checksum = 0;
    XULONG temp = 0;
    XULONG itr = 0;
	char xfsDevmanBupFileName[24] = "";
    xtvfsFile xfsDevmanBupFile = XDEVMAN_ILLEGAL_FILE_HANDLE;
    XDEVMAN_DESCRIPTOR_VERSION_3 desc_ver_3;
    XDEVMAN_SHARED_STBS SharedSTBs[XDEVMAN_DISK_MAX_STBS_SUPPORTED];
#endif /*!XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

	sprintf ( xfsDevmanFileName, "%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_FILE);

	fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_RDWR,0, &xfsDevmanFile) ;

    XERR_GO(fsStat == XTVFS_SUCCEED);

	fsStat = XTVFS_ReadEx(xfsDevmanFile, (char*)(&desc_header), sizeof(XDEVMAN_DESCRIPTOR_HEADER), &numBytesRead);
	XERR_GO(fsStat == XTVFS_SUCCEED);

	if(desc_header.m_nVersion == 2)
	{
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		pLDevice->bIsForeignFormat = XTRUE;
        status = XSTATUS_ERROR; /*this should trigger STORE_DATA*/
    #else
		XDEBUG_ASSERT(sizeof(XDEVMAN_DESCRIPTOR_VERSION_2) == desc_header.m_nSize);
		fsStat = XTVFS_ReadEx(xfsDevmanFile, (char*)(&desc_ver_2),
                                desc_header.m_nSize, &numBytesRead);

		XERR_GO(fsStat == XTVFS_SUCCEED);
		if((XULONG)numBytesRead != desc_header.m_nSize)
		{
			XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
			fsStat = XTVFS_ERROR;
			XERR_GO(fsStat == XTVFS_SUCCEED);
		}
        pLDevice->nCapabilitiesFlags = desc_ver_2.m_nCapabilitiesFlags;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
	}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	sprintf ( xfsDevmanBupFileName,"%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_BUP_FILE);
	if(desc_header.m_nVersion == 3)
	{
	    XDEBUG_ASSERT(sizeof(XDEVMAN_DESCRIPTOR_VERSION_3) == desc_header.m_nSize);
		fsStat = XTVFS_ReadEx(xfsDevmanFile, (char*)(&desc_ver_3),desc_header.m_nSize, &numBytesRead);
		XERR_GO(fsStat == XTVFS_SUCCEED);

		if((XULONG)numBytesRead != desc_header.m_nSize)
		{
			XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
			fsStat = XTVFS_ERROR;
			XERR_GO(fsStat == XTVFS_SUCCEED);
		}
        XDEBUG_LOW_REPORT_2(0u,"desc_ver_3.Sharing_STBs_Count(%lu), (sizeof(XDEVMAN_SHARED_STBS))(%lu)",
                desc_ver_3.Sharing_STBs_Count,(sizeof(XDEVMAN_SHARED_STBS)));
        shared_stb_info_len = desc_ver_3.Sharing_STBs_Count * (sizeof(XDEVMAN_SHARED_STBS));
        memset((void*)(&SharedSTBs),0,(XDEVMAN_DISK_MAX_STBS_SUPPORTED *sizeof(XDEVMAN_SHARED_STBS)));
        if(0 != shared_stb_info_len)
		{
            fsStat = XTVFS_ReadEx(xfsDevmanFile,(char*)(SharedSTBs),shared_stb_info_len, &numBytesRead);

            XDEBUG_LOW_REPORT_3(0u,"fsStat(0x%x),shared_stb_info_len(%lu), numBytesRead(%lu)",
                fsStat, shared_stb_info_len, numBytesRead);
            XERR_GO(fsStat == XTVFS_SUCCEED);
            if(numBytesRead != shared_stb_info_len)     {
                XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
                fsStat = XTVFS_ERROR;
                XERR_GO(fsStat == XTVFS_SUCCEED);
            }
            calc_checksum = XDEVMAN_EXPANSION_DISK_calculateChkSm(
                                (XUCHAR*)(&SharedSTBs), shared_stb_info_len);
			/*If Check sum varies, read bup file & store it in main file*/
			if(desc_ver_3.checksum32 != calc_checksum )
			{
				fsStat = XTVFS_Open (xfsDevmanBupFileName, XFS_MODE_RDWR,0, &xfsDevmanBupFile) ;
				XERR_GO(fsStat == XTVFS_SUCCEED);

				fsStat = XTVFS_ReadEx(xfsDevmanBupFile,(char*)(&desc_header),
										sizeof(XDEVMAN_DESCRIPTOR_HEADER), &numBytesRead);
				XERR_GO(fsStat == XTVFS_SUCCEED);

				fsStat = XTVFS_ReadEx(xfsDevmanBupFile, (char*)(&desc_ver_3),desc_header.m_nSize, &numBytesRead);
				XERR_GO(fsStat == XTVFS_SUCCEED);

				if((XULONG)numBytesRead != desc_header.m_nSize)
				{
					XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
					fsStat = XTVFS_ERROR;
					XERR_GO(fsStat == XTVFS_SUCCEED);
				}
				XDEBUG_LOW_REPORT_2(0u,"desc_ver_3.Sharing_STBs_Count(%lu), (sizeof(XDEVMAN_SHARED_STBS))(%lu)",
						desc_ver_3.Sharing_STBs_Count,(sizeof(XDEVMAN_SHARED_STBS)));
				shared_stb_info_len = desc_ver_3.Sharing_STBs_Count * (sizeof(XDEVMAN_SHARED_STBS));
				memset((void*)(&SharedSTBs),0,(XDEVMAN_DISK_MAX_STBS_SUPPORTED *sizeof(XDEVMAN_SHARED_STBS)));

				if(0 != shared_stb_info_len)
				{
					fsStat = XTVFS_ReadEx(xfsDevmanBupFile, (char*)(SharedSTBs),shared_stb_info_len, &numBytesRead);

            XDEBUG_LOW_REPORT_3(0u,"fsStat(0x%x),shared_stb_info_len(%lu), numBytesRead(%lu)",
                fsStat, shared_stb_info_len, numBytesRead);
            XERR_GO(fsStat == XTVFS_SUCCEED);
					if(numBytesRead != shared_stb_info_len)
					{
                XDEBUG_ASSERT_ZERO("Number of read bytes is wrong!!!");
                fsStat = XTVFS_ERROR;
                XERR_GO(fsStat == XTVFS_SUCCEED);
            }
		            calc_checksum = XDEVMAN_EXPANSION_DISK_calculateChkSm((XUCHAR*)(&SharedSTBs), shared_stb_info_len);
        		    XERR_CHECK_RAISE((desc_ver_3.checksum32 == calc_checksum),status, XDEVMAN_ERR_DEVICE_DATA_READ);

					fsStat = XTVFS_WriteEx(xfsDevmanFile, (char*)(&desc_header), sizeof(desc_header),&numBytesRead);
					XERR_GO(fsStat == XTVFS_SUCCEED);
					XERR_GO(numBytesRead == sizeof(desc_header));

					fsStat = XTVFS_WriteEx(xfsDevmanFile,(char*)(&desc_ver_3),desc_header.m_nSize,&numBytesRead);
					XDEBUG_LOW_REPORT_3(0u,"XTVFS_WriteEx stat = %u, shared_stb_info_len (%lu),numBytesWritten(%lu)",
											fsStat, desc_header.m_nSize, numBytesRead);
					XERR_GO(fsStat == XTVFS_SUCCEED);
					XERR_GO(numBytesRead == desc_header.m_nSize);

					fsStat = XTVFS_WriteEx(xfsDevmanFile,(char*)(SharedSTBs),shared_stb_info_len,&numBytesRead);
					XDEBUG_LOW_REPORT_3(0u,"XTVFS_WriteEx stat = %u, shared_stb_info_len (%lu),numBytesWritten(%lu)",
											fsStat, shared_stb_info_len, numBytesRead);
					XERR_GO(fsStat == XTVFS_SUCCEED);
					XERR_GO(numBytesRead == shared_stb_info_len);
				}
        }
			else
			{
				/*
				 * XDEVMAN.DAT file open is successful and not corrupted. Try opening bup file and if it fails create
  				 * it and recover the data for bup from main file
				 */
				fsStat = XTVFS_Open (xfsDevmanBupFileName, XFS_MODE_RDWR,0, &xfsDevmanBupFile);
				if ( fsStat != XTVFS_SUCCEED )
				{
					XI64 offset,newOffset ;

					fsStat = XTVFS_Open (xfsDevmanBupFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanBupFile);
					XERR_GO(fsStat == XTVFS_SUCCEED);

					XI64SetLong ( &offset,0,0);
					fsStat = XTVFS_Seek(xfsDevmanFile,&offset,XFS_SEEK_MODE_SET,&newOffset);
					XERR_GO(fsStat == XTVFS_SUCCEED);

					fsStat = XDEVMAN_EXPANSION_DISK_RecoverFile(xfsDevmanFile,xfsDevmanBupFile);
					XERR_GO(fsStat == XTVFS_SUCCEED);
				}
			}
        }

        XDEBUG_EXTBEFORE_0(0u, "X_GetIrdSerialNumber");
#ifdef ENABLE_EXT2_FOR_DVRLITE
	nSerialID = 0x00000000;
	read_serial_id = nSerialID;
	status = XSTATUS_OK;
#else
	status = X_GetIrdSerialNumber(&nSerialID);
	/*validate Disk_Unique_ID to find, if this disk belongs to this STB**/
         sscanf((char*)desc_ver_3.Disk_Unique_ID, "%08x.%08x",
                                (unsigned int *)&read_serial_id, (unsigned int *)&temp);
#endif
        XDEBUG_EXTAFTER_2(0u, "X_GetIrdSerialNumber finished with status = %d, Serial ID = %08x", status, nSerialID);

        XDEBUG_LOW_REPORT_3(0u,"Disk_Unique_ID = %s, read_serial_id = 0x%08x, timestamp = 0x%08x",
                                desc_ver_3.Disk_Unique_ID,read_serial_id, temp);
        if(read_serial_id != nSerialID) {
            /* TEMP: to consider other box eHDD as foriegn disk,
               TBD: remove later*/
            pLDevice->bIsForeignFormat = XTRUE;
            printf("CRITICAL ERROR: XDEVMAN_EXPANSION_DISK_LoadDeviceData: IrdSerialID not matching with read_serial_id from [XDEVMAN.DAT]!!! Box may boot in Zapper-mode!!! \n");
            XERR_RAISE(status,XSTATUS_ERROR);
        }

        strncpy((char*)pLDevice->device.expansionDisk.diskUniqueID,
                (char*)desc_ver_3.Disk_Unique_ID, XDEVMAN_MAX_UNIQUE_DISK_ID_LEN);

        pLDevice->nSharing_STBs_Count = desc_ver_3.Sharing_STBs_Count;
        XDEBUG_LOW_REPORT_1(0u,"desc_ver_3.Sharing_STBs_Count %lu",
                            desc_ver_3.Sharing_STBs_Count);
        for(itr =0; itr<desc_ver_3.Sharing_STBs_Count; itr++) {
            if(nSerialID == SharedSTBs[itr].STBserialID)  {
                pLDevice->nCapabilitiesFlags =  SharedSTBs[itr].capability_flags;
                pLDevice->bIsNewStb = XFALSE;
                break;
            }
        }
        if(nSerialID != SharedSTBs[itr].STBserialID)  {
            /* this means it needs to be added to the list of device descriptors
            in the XDEVMAN.DAT file.
            store device data to be triggered.
            this is done in data store now.*/
            pLDevice->bIsNewStb = XTRUE;
            pLDevice->nSharing_STBs_Count++;
            /* TEMP: to consider other box eHDD as foriegn disk,
               TBD: remove later*/
            pLDevice->bIsForeignFormat = XTRUE;
            status = XSTATUS_ERROR;
        }
	}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
	else
	{
		fsStat = XTVFS_ERROR;
	}
	XDEBUG_EXIT_POINT;

	if(fsStat != XTVFS_SUCCEED)
	{
	    /*XDEVMAN.DAT doesnot EXIST*/
		status = XDEVMAN_ERR_DEVICE_DATA_READ;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        pLDevice->bIsNewStb = XTRUE;
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
    }

	if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanFile);
	}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	if(xfsDevmanBupFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
	{
		XTVFS_Close(xfsDevmanBupFile);
	}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/
	XDEBUG_LOW_REPORT_1(0U,"Status = %d",status);
	return status;
}

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC XTVFSSTATUS XDEVMAN_EXPANSION_DISK_RetrieveDiskUniqueId ( xtvfsFile hSrcFile, XDEVMAN_LOGICAL_DEVICE* pLDevice )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_RetrieveDiskUniqueId)
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;
	XDEVMAN_DESCRIPTOR_HEADER desc_header;
	XDEVMAN_DESCRIPTOR_VERSION_3 desc_ver_3 = { 0 };
	XI64 offset,newOffset;
	XUSHORT bytesWritten = 0;
	int32_t bytesRead = 0;

	fsStat = XTVFS_ReadEx(hSrcFile,&desc_header,sizeof(desc_header),&bytesRead);

	if ((fsStat==XTVFS_SUCCEED)&&(bytesRead==sizeof(desc_header)))
	{
		fsStat = XTVFS_ReadEx(hSrcFile,&desc_ver_3,sizeof(desc_ver_3),&bytesRead);
		if ((fsStat==XTVFS_SUCCEED)&&(bytesRead==sizeof(desc_ver_3)))
		{
			sprintf((char*)pLDevice->device.expansionDisk.diskUniqueID,"%s",desc_ver_3.Disk_Unique_ID);
			XDEBUG_LOW_REPORT_1(0U,"Retrieved Unique Id from bup is %s",desc_ver_3.Disk_Unique_ID);
			XI64SetLong ( &offset,0,0);
			fsStat = XTVFS_Seek ( hSrcFile,&offset,XFS_SEEK_MODE_SET,&newOffset);
		}
	}
	XDEBUG_LOW_REPORT_1(0U,"Return Status = 0x%x",fsStat);
	return fsStat;
}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData(XDEVMAN_LOGICAL_DEVICE* pLDevice)
{
	/* this behavior should be project specific if possible to allow
	set the device capabilities without user interaction*/
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_LoadDefaultDeviceData)
	/* common case */
	/* pLDevice->nCapabilitiesFlags = 0;
	status = XDEVMAN_ERR_DEVICE_DATA_READ; - this will allow to user to define capabilities of the device*/
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XSTATUS status = XSTATUS_OK;
	XULONG nTicks = 0;
    XULONG nSerialID = 0;
	char xfsDevmanBupFileName[24] = "", xfsDevmanFileName[24] ="";
	xtvfsFile xfsDevmanBupFile = XDEVMAN_ILLEGAL_FILE_HANDLE,xfsDevmanFile=XDEVMAN_ILLEGAL_FILE_HANDLE;
	XTVFSSTATUS fsStat = XTVFS_SUCCEED;

	sprintf ( xfsDevmanBupFileName, "%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_BUP_FILE );
	fsStat = XTVFS_Open(xfsDevmanBupFileName, XFS_MODE_RDWR,0, &xfsDevmanBupFile) ;
	if ( fsStat == XTVFS_SUCCEED )
	{
		status = XSTATUS_ERROR;
		sprintf ( xfsDevmanFileName, "%s\\%s",pLDevice->device.expansionDisk.driveLetter,DEVICEMAN_DATA_FILE);
		fsStat = XTVFS_Open (xfsDevmanFileName, XFS_MODE_CREATE|XFS_MODE_RDWR,0, &xfsDevmanFile);
		if (fsStat == XTVFS_SUCCEED)
		{
			fsStat = XDEVMAN_EXPANSION_DISK_RetrieveDiskUniqueId (xfsDevmanBupFile, pLDevice);
			if ( fsStat == XTVFS_SUCCEED )
			{
				fsStat = XDEVMAN_EXPANSION_DISK_RecoverFile ( xfsDevmanBupFile,xfsDevmanFile);
				if ( fsStat == XTVFS_SUCCEED )
				{
					ExpDisks[pLDevice->hLDevice].bDeviceDataStored = XTRUE;
					status = XSTATUS_OK;
				}
				if(xfsDevmanFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
				{
					XTVFS_Close(xfsDevmanFile);
				}
				if(xfsDevmanBupFile != XDEVMAN_ILLEGAL_FILE_HANDLE)
				{
					XTVFS_Close(xfsDevmanBupFile);
				}
			}
		}
		return status;
	}

    pLDevice->nSharing_STBs_Count = 1;
    XDEBUG_EXTBEFORE_0(0u, "X_GetIrdSerialNumber");
#ifdef ENABLE_EXT2_FOR_DVRLITE
	nSerialID = 0x00000000;
	status = XSTATUS_OK;
#else
	status = X_GetIrdSerialNumber(&nSerialID);
#endif
    XDEBUG_EXTAFTER_2(0u, "X_GetIrdSerialNumber finished with status = %d, Serial ID = 0x%08x", status, nSerialID);

    if(status == XSTATUS_OK)
    {
        XDEBUG_EXTBEFORE_0(0u, "X_NDS_OS_Get_Time_In_Ticks");
        nTicks = X_NDS_OS_Get_Time_In_Ticks();
        XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Get_Time_In_Ticks, time in ticks = 0x%08x", nTicks);
        sprintf((char*)pLDevice->device.expansionDisk.diskUniqueID,
                "%08x.%08x",(unsigned int)nSerialID, (unsigned int)nTicks);
        XDEBUG_LOW_REPORT_1(0U,"diskUniqueID is %s",pLDevice->device.expansionDisk.diskUniqueID);
    }
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	if ( strcmp((char*)pLDevice->device.expansionDisk.driveLetter, DEVICEMAN_GetPVRPath())== 0)
#else
	if ( strcmp((char*)pLDevice->device.expansionDisk.driveLetter, XDEVMAN_INTERNAL_DRIVE_LETTER) == 0 )
#endif
	{
		pLDevice->nCapabilitiesFlags = XDEVMAN_INTERNAL_DISK_CAPABILITY;
	}
	else
	{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
		pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
#else
		pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/
	}
#else
	if(pLDevice->deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_FLASH_INTERNAL)
	{
		/* for Shrek 2 project */
		pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_DATABASE;
	}
	else
	{
	/* for DVR Lite project */
		pLDevice->nCapabilitiesFlags = XDEVMAN_INTERNAL_DISK_CAPABILITY;
	}
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT */
	return XSTATUS_OK;

	/* for External Disk project */
	/*pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_PVR;
	status = XSTATUS_OK;*/

	/* for Archive Disk project */
	/*pLDevice->nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_CONTENT_STORAGE;
	status = XSTATUS_OK;*/
}

#ifdef XTVSER_CONFIG_PROJECT_MOR
XSTATUS XDEVMAN_EXPANSION_DISK_GetExtendedError (
										XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice,
										XSTATUS last_operation_error,
										XSTATUS *extended_error_code )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetExtendedError)
	EXP_DISK_INFO *pExpDiskInfo;
	XUCHAR	deviceCounter;
	XBOOL 	bIsCorrectHandle = XFALSE;
	XSTATUS	errCodeStatus = XSTATUS_PARAM_ERROR;

	XERR_GO(extended_error_code != XNULL);
	for ( deviceCounter = 0; deviceCounter < XDEV_MAX_SUPPORTED_EXPANSION_DISKS;deviceCounter++ )
	{
		pExpDiskInfo = &ExpDisks[deviceCounter];
		if ( pExpDiskInfo->pLDevice->hLDevice == hLDevice )
		{
			if ( pExpDiskInfo->pLDevice->nLastErrorStatus == last_operation_error)
			{
				*extended_error_code = pExpDiskInfo->extendedErrCode;
				bIsCorrectHandle = XTRUE;
			}
			break;
		}
	}

	if ( bIsCorrectHandle == XTRUE )
	{
		errCodeStatus = XSTATUS_OK;
	}

	XDEBUG_EXIT_POINT;
	return errCodeStatus;
}

PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode ( _in_ XSTATUS errorCode )
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetSpecificErrorCode)
	XSTATUS	specificErrorCode;

	switch ( errorCode )
	{
		case XTVFS_E_ARGUMENT:
		{
			specificErrorCode = XSTATUS_XTVFS_ARGUMENT;
		}
		break;

		case XTVFS_E_INIT:
		{
			specificErrorCode = XSTATUS_NOT_INITIALIZED;
		}
		break;

		case XTVFS_ERROR:
		{
			specificErrorCode = XSTATUS_XTVFS_ERROR;
		}
		break;
		default:
		{
			specificErrorCode = errorCode;
		}
		break;
	}

	return specificErrorCode;
}
#endif /*XTVSER_CONFIG_PROJECT_MOR */

#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
void XDEVMAN_InformDeviceConnection ( void )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_InformDeviceConnection);
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XSTATUS status = XSTATUS_OK;

	XDEBUG_LOW_REPORT_0(0U,"Device Is Connected Now....");

	XDEVMAN_Lock(&lock_status, &status);
	bIsDeviceConnected = XTRUE;
	XDEVMAN_Unlock(&lock_status);
}


PRVFUNC XSTATUS XDEVMAN_DeviceConnectionAlarm ( ALARM_REL *timer )
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceConnectionAlarm);
	XNOTIFY_PAYLOAD msg = { 0 };
	XCLIENT_NOTIFY_FILTER_DATA filter_data;
	XSTATUS lock_status = XDEVMAN_ERR_NOT_LOCKED;
	XSTATUS status = XSTATUS_OK;

	XDEBUG_EAPIENTER_0(0u,"XDEVMAN_DeviceConnectionAlarm");
	XDEVMAN_Lock(&lock_status, &status);

	filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
	status = ALARM_ClearREL(&wait4devConnection);
	if ( bIsDeviceConnected == XFALSE )
	{
		status |= XCLIENT_SendNotification(
						XCLIENT_ILLEGAL_ID,
						XCLIENT_ILLEGAL_ID,
						E_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED,
						0,
						msg.result.unsigned_val,&filter_data);
	}
	XDEVMAN_Unlock(&lock_status);
	return status;
}

PUBFUNC XSTATUS XDEVMAN_DeviceConnectionTimer_Start( void )
{
#ifndef XTVSER_FEATURE_USB_XTVLITE
	/*For dvr-lite we shouldn't start the timer. Device can be connected at any time. If NO_PVR_DISK_DETECTED is send there may be chance to enter into degraded mode*/
	XDEBUG_DEFINE_FUNC(XDEVMAN_DeviceConnectionTimer_Start);
	XDEBUG_EAPIENTER_0(0u,"XDEVMAN_DeviceConnectionTimer_Start");
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	/*If function is called due to Reversion from PVR to LIVE we shouldn't start the timer*/
	if (bIsLiveReversionHappened ==  XTRUE)
	{
		XDEBUG_LOW_REPORT_0(0U,"XDEVMAN_DeviceConnectionTimer_Start called due to Live Reversion");
		bIsLiveReversionHappened = XFALSE;
		return XSTATUS_OK;
	}
#endif

	wait4devConnection.milli = XDEVMAN_DEVICE_CONNECTION_WAIT_PERIOD;
	wait4devConnection.repeat = XFALSE;
	wait4devConnection.timer_proc = XDEVMAN_DeviceConnectionAlarm;
	wait4devConnection.userdata = XNULL;
	if (ALARM_SetREL(&wait4devConnection)!= XSTATUS_OK)
	{
		return XSTATUS_ERROR;
	}

#endif
	return XSTATUS_OK;
}

#endif


#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PRVFUNC XULONG XDEVMAN_EXPANSION_DISK_calculateChkSm(XUCHAR* stream_bytes, XULONG length)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_calculateChkSm)
    XULONG  cksumVal = 0;

    while(length--)   {
        cksumVal += *stream_bytes;
        stream_bytes++;
    }
    cksumVal = (~cksumVal) + 1 ;
    XDEBUG_LOW_REPORT_1(0u,"check sum : 0x%x", cksumVal);
    return cksumVal;

}

PUBFUNC XSTATUS XDEVMAN_XINIT_Entermode_Callback (XINIT_STATE xdev_xinit_state,
                                               XULONG user_data)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_XINIT_Entermode_Callback)
	XSTATUS status = XSTATUS_OK;
    EXP_DISK_INFO *pInfo = XNULL;
    XULONG itr;
    XUSHORT eIntState = (XUSHORT)E_EXP_DISK_INT_ST_NULL;
	XUSHORT newState = XDEVMAN_DISK_ACTIVATION_STATE_UNDEF;
	XSTATUS temp_status = XSTATUS_OK;

	XDEBUG_LOW_REPORT_1(0u, "XDEVMAN_XINIT_Entermode_Callback: state =%d\n", xdev_xinit_state);

	/*
	 * For CQ1478623.
	 * XINIT state is checked with E_XINIT_STATE_PVR_INITIALIZED instead of E_XINIT_STATE_PVR_MODE
	 * is bcoz in case of no signal system state will be PVR_INITIALIZED & not PVR_MODE
	 * This is needed since PB & TX can happen even without RF
	 */
	switch ( xdev_xinit_state )
	{
#ifdef XTVSER_FEATURE_HDD_EXTENDER
		case E_XINIT_STATE_PVR_INITIALIZED:
		{
	        XDEBUG_LOW_REPORT_0(0u,"XINIT: enter mode clbk Recieved\n");

			bIsPVR_Disk_Activated = XTRUE;
	        /*loop through all exp disks devices and get this handle*/
	        for(itr =0; itr<XDEV_MAX_SUPPORTED_EXPANSION_DISKS && status == XSTATUS_OK; itr++)
	    	{
	    	    if(XNULL != ExpDisks[itr].pLDevice) {
	                status = FSM_GetState(ExpDisks[itr].fsm, &eIntState);
	                if(E_EXP_DISK_INT_ST_EHDD_WAITING == eIntState)
	                {
	    	    		pInfo = &ExpDisks[itr];
	                    pInfo->bShouldWaitforPVR = XFALSE;
	                    XDEBUG_LOW_REPORT_1(0u,
	                        "pInfo->bShouldWaitforPVR = %d\n", pInfo->bShouldWaitforPVR);
	                    /*post a message to logical devices */
	            		status = XDEVMAN_EXPANSION_DISK_HandleFSMInput(
	    		                pInfo, E_EXP_DISK_INP_ACTIVATE, XTRUE);
	                    break;
	        		}
	                else if(E_EXP_DISK_INT_ST_FOREIGN_DISK == eIntState)
	                {
	    	    		pInfo = &ExpDisks[itr];
	                    pInfo->bShouldWaitforPVR = XFALSE;
	                    XDEBUG_LOW_REPORT_0(0u,
	                            "state = E_EXP_DISK_INT_ST_FOREIGN_DISK\n");
	                    temp_status = XDEVMAN_EXPANSION_DISK_GetState(
	                                    pInfo->pLDevice, &newState);
	                    XDEBUG_LOW_REPORT_1(0u,
	                            "new state = %d\n",newState);

	                    if(temp_status != XSTATUS_OK) XDEBUG_ASSERT(temp_status ==XSTATUS_OK);

	                    StateNotify(pInfo->pLDevice, pInfo->eOldState, newState,
	                        XDEVMAN_EXPANSION_DISK_IsSendRequired(pInfo->eOldState, newState));
	                    pInfo->eOldState = newState;
	                    break;
	        		}
	    	    }
	        }
	    }
		break;
#endif
#if defined(XTVSER_FEATURE_HDD_EXTENDER) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)
		/*
		 *CQ1480121:When PVR initialization fails,XINIT triggers CB with state
		 *DISABLING_PVR.i.e.REVERT_TO_LIVE. So reset the variable
		 */
		case E_XINIT_STATE_DISABLING_PVR:
		{
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			if ( bIsPVR_Disk_Activated == XTRUE )
			{
				bIsPVR_Disk_Activated = XFALSE;
			}
#endif
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
			bIsLiveReversionHappened = XTRUE;
#endif

		}
		break;
#endif/*XTVSER_FEATURE_HDD_EXTENDER*/

		case E_XINIT_STATE_LIVE_INITIALIZED:
		{
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			xinit_clbk_hndl = 0;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
			/* Start Deviceman Timer */
#if defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT) || defined (XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND)

			status = XDEVMAN_DeviceConnectionTimer_Start();
#endif
		}
		break;

		default:
		break;
	}
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XDEBUG_LOW_REPORT_1(0u, "bIsPVR_Disk_Activated =%d\n", bIsPVR_Disk_Activated);
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
    return status;
}
#endif /* XTVSER_FEATURE_HDD_EXTENDER */
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ResetDriveLetter(XCHAR* pDriveLetter)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_ResetDriveLetter)

	XSHORT	driveLetterIndex = -1;

	if((NextDriveLetterPointer == XNULL) || (DriveLettersPointer == XNULL) || ( pDriveLetter == XNULL ) )
	{
		XDEBUG_ASSERT_ZERO("Pointer is not initialized!");
		return XDEVMAN_ERR_INVALID_PARAM;
	}

	driveLetterIndex = pDriveLetter[0] - 'A';
	XDEBUG_LOW_REPORT_2( 0u,"DriveLetter = %s, driveLetterIndex = %d\n",
												pDriveLetter,driveLetterIndex );
	if ( DriveLettersPointer[driveLetterIndex ] == XTRUE)
	{
		DriveLettersPointer[driveLetterIndex ] = XFALSE;
		*NextDriveLetterPointer = driveLetterIndex;
	}
	else
	{
		return XDEVMAN_ERR_NO_FREE_ENTRY;
	}

	return XSTATUS_OK;
}


#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
/* This function calculates the number of sectors to allocate for EXT-2 Data Partition based on Project configurations:
   1. XTVSER_CONFIG_DATA_PARTITION_SIZE: Percentage of total number of secotors. 100 is 1%, 200 is 2% ans so on.
   2. ADD_CONST_EXTx_DATA_PAR_SIZE: Additional data partition to be configured in MB

   Input Parameters: (XDEV_SECTOR_INFO)
   1. sectorSize: Size of one sector in physical device.

   Input/Output Parameters:
   1. totalSectorsHigh: Most significant 32 bits of total number of sectors in physical device.
   2. totalSectorsLow: Least significant 32 bits of total number of sectors in physical device.
   NOTE: The number of sectors is modified to be aligned to the cylinder boundary 'XDEVMAN_SECTORS_PER_CYLINDER'

   Output paramters:
   1. numExtxSectorsHigh: Most Significant 32 bits of number of extx sectors calculated.
   2. numExtxSectorsLow: Least Significant 32 bits of number of extx sectors calculated.
   The number of sectors calculated is aligned to the cylinder boundary 'XDEVMAN_SECTORS_PER_CYLINDER'

*/
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_GetNumExtxPartitionSectors (XCHAR *pPhyDeviceName, XDEV_SECTOR_INFO *pSectorInfo)
{
        xint64_t hundredPercent = i64zero;
        xint64_t cylinderRoundoff = i64zero;
        xint64_t totalSectors64 = i64zero;
        xint64_t numExtxSectors64 = i64zero;
#ifdef  ADD_CONST_EXTx_DATA_PAR_SIZE
        xint64_t    additionalSectors = i64zero;
        xint64_t    additionalConstSize = i64zero;
        xint64_t    oneMBSize = i64zero;
        xint64_t    sectorSize64 = i64zero;
#endif
	SHIMDeviceName deviceName;
	XSTATUS retStat = 0;
	OSW_STORAGE_DEVICE_GEOMETRY geometry = {0};

    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_GetNumExtxPartitionSectors)

	deviceName.name = pPhyDeviceName;
    deviceName.length = strlen(deviceName.name);

	/* get the device geometry details to determine the correct cylinder roundoff factor for the connected device */
    retStat = OSW_StoreGetDeviceGeometry(deviceName,&geometry);
	XDEBUG_LOW_REPORT_1(0U,"Get Devicegeometry stat=%d",retStat);

	if(retStat == XSTATUS_OK)
	{

#ifdef  ADD_CONST_EXTx_DATA_PAR_SIZE

        oneMBSize = i32_to_xint64_t(0, XDEVMAN_1MB);
        additionalConstSize = i32_to_xint64_t(0, XDEVMAN_ADD_CONST_EXTx_DATA_PAR_SIZE);
        additionalConstSize = xint64_t_mult(&oneMBSize, &additionalConstSize);

        sectorSize64 = i32_to_xint64_t(0, pSectorInfo->sectorSize);
        if (pSectorInfo->sectorSize != 0)
        {
            additionalSectors = xint64_t_div(&additionalConstSize, &sectorSize64);
        }
        else
        {
            additionalSectors = i32_to_xint64_t(0, 0);
            XDEBUG_ERROR_0(0u, "sectorSize64 is ZERO!!! ");
            XDEBUG_ASSERT_ZERO("SECTOR Size is ZERO!!!");
        }

#endif

        hundredPercent = i32_to_xint64_t(0, XDEVMAN_PARTITION_SECTOR_HUNDREDPCNT);
        cylinderRoundoff = i32_to_xint64_t(0, XDEVMAN_SECTORS_PER_CYLINDER(geometry.heads,geometry.sectors));

        totalSectors64 = i32_to_xint64_t(pSectorInfo->totalSectorsHigh,pSectorInfo->totalSectorsLow);

        totalSectors64 = xint64_t_div(&totalSectors64, &cylinderRoundoff);
        totalSectors64 = xint64_t_mult(&totalSectors64, &cylinderRoundoff);

        XDEBUG_LOW_REPORT_2(0U,"Total No Of Sectors Low[%u] High[%u]",
                                                    xint64_t_low(&totalSectors64),
                                                    xint64_t_high(&totalSectors64));

        /* calculating the amount of sectors we would like */
        numExtxSectors64 = i32_to_xint64_t(0,XTVSER_CONFIG_DATA_PARTITION_SIZE);
        numExtxSectors64 = xint64_t_mult(&totalSectors64, &numExtxSectors64);
        numExtxSectors64 = xint64_t_div(&numExtxSectors64, &hundredPercent);

#ifdef  ADD_CONST_EXTx_DATA_PAR_SIZE
        numExtxSectors64 = xint64_t_add(&numExtxSectors64,&additionalSectors);
#endif

        /* ATA, roundoff to cylinder boundary */
        numExtxSectors64 = xint64_t_div(&numExtxSectors64, &cylinderRoundoff);
        numExtxSectors64 = xint64_t_mult(&numExtxSectors64, &cylinderRoundoff);

        /* Update total sectors and num extx sector variables */
        pSectorInfo->numExtxSectorsHigh = xint64_t_high(&numExtxSectors64);
        pSectorInfo->numExtxSectorsLow = xint64_t_low(&numExtxSectors64);
        pSectorInfo->totalSectorsHigh = xint64_t_high(&totalSectors64);
        pSectorInfo->totalSectorsLow = xint64_t_low(&totalSectors64);

	}

	return retStat;

}

#endif /* XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */


#if defined(ENABLE_EXT2_FOR_DVRLITE) && defined(XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT)

/*
    This function validates whether the configured Data partition size and logical data partition size match.
    If the physical data partiotion size or the sector size is INVALID (0), then it returns XSTATUS_ERROR.

    The function gets the number of sectors in logical data partition and number of sectors required through
    configuration. The sector difference count multiplied with the sector-size to get the size difference.
    This is compared with a THRESHOLD 'XDEVMAN_MIN_CONFIG_DATA_PAR_SIZE_DIFF_IN_MB' to determine whether
    size-validation is success or failed.

*/
PRVFUNC XSTATUS XDEVMAN_EXPANSION_DISK_ValidatePartionSizes (XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XBOOL *pValidationSuccess)
{
    XDEV_SECTOR_INFO sectorInfo = {0};
    XDEVMAN_PHYSICAL_DEVICE *pPhyDevice = NULL;
    XDEVMAN_LOGICAL_DEVICE *pLogDevice = NULL;
    XSTATUS status = XSTATUS_ERROR;
    xint64_t    configDataPartitionSectors = i64zero;
    xint64_t    logDataPartitionSector = i64zero;
    xint64_t    sectorDiff = i64zero;
    xint64_t    oneMB = i64zero;
    xint64_t    totalNumSectors = i64zero;
    xint64_t    sizeDiff = i64zero;
    xint64_t    threshold = i64zero;

    XDEBUG_DEFINE_FUNC(XDEVMAN_EXPANSION_DISK_ValidatePartionSizes)

    status = XDEVMAN_GetLogicalDevice(hLDevice, &pPhyDevice,&pLogDevice);

    if (status == XSTATUS_OK)
    {
        totalNumSectors = i32_to_xint64_t(
                                pPhyDevice->deviceInfo.massStorage.nSectorsNumberHi,
                                pPhyDevice->deviceInfo.massStorage.nSectorsNumberLo);

        XDEBUG_LOW_REPORT_2(0U,"Total number of sectors: Low[%d] High[%d]\n",
                                                    pPhyDevice->deviceInfo.massStorage.nSectorsNumberLo,
                                                    pPhyDevice->deviceInfo.massStorage.nSectorsNumberHi);

        XDEBUG_LOW_REPORT_1(0U,"Sector Size [%d]", pPhyDevice->deviceInfo.massStorage.nSectorSize);

        if ((!(IS_ZERO(&totalNumSectors))) && (pPhyDevice->deviceInfo.massStorage.nSectorSize != 0))
        {
            /* EXTx Data Partition */
            if (pLogDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_EXT2 ||
                pLogDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_EXT3 ||
                pLogDevice->logDevFsType == XDEVMAN_FILE_SYSTEM_TYPE_EXT4)
            {

                sectorInfo.totalSectorsHigh = xint64_t_high(&totalNumSectors);
                sectorInfo.totalSectorsLow = xint64_t_low(&totalNumSectors);
                sectorInfo.numExtxSectorsHigh = 0;
                sectorInfo.numExtxSectorsLow = 0;
                sectorInfo.sectorSize = pPhyDevice->deviceInfo.massStorage.nSectorSize;

                /* Get the number of Data partition sectors required based on configurations */
                status = XDEVMAN_EXPANSION_DISK_GetNumExtxPartitionSectors(pPhyDevice->deviceInfo.massStorage.pcDeviceName,&sectorInfo);
                if (status == XSTATUS_OK)
                {
	                XDEBUG_LOW_REPORT_2(0U,"Configured Data partion sectors count Low[%u] High[%u]",
	                                                            sectorInfo.numExtxSectorsLow,
	                                                            sectorInfo.numExtxSectorsHigh);

                configDataPartitionSectors = i32_to_xint64_t(sectorInfo.numExtxSectorsHigh,
                                                             sectorInfo.numExtxSectorsLow);

                logDataPartitionSector = i32_to_xint64_t(pLogDevice->device.expansionDisk.nSectorsNumberHi,
                                                         pLogDevice->device.expansionDisk.nSectorsNumberLo);

                XDEBUG_LOW_REPORT_2(0U,"Physical Data partion sector count Low[%u] High[%u]",
                                                            xint64_t_low(&logDataPartitionSector),
                                                            xint64_t_high(&logDataPartitionSector));

                if (!(IS_ZERO(&logDataPartitionSector)))
                {
                    /* compare physical data partion sector count and configured data partion sector count */
                    if (xint64_t_cmp(&logDataPartitionSector, &configDataPartitionSectors) >= 0)
                    {
                        sectorDiff  = xint64_t_sub(&logDataPartitionSector, &configDataPartitionSectors);
                    }
                    else
                    {
                        sectorDiff  = xint64_t_sub(&configDataPartitionSectors, &logDataPartitionSector);
                    }

                    XDEBUG_LOW_REPORT_2(0U,"Sector Difference between configured and physical data partion Low[%d] High[%d]",
                                                                xint64_t_low(&sectorDiff),
                                                                xint64_t_high(&sectorDiff));

                    /* Calculate the size difference in MB */
                    oneMB = i32_to_xint64_t(0, XDEVMAN_1MB);
                    sizeDiff = i32_to_xint64_t(0, pPhyDevice->deviceInfo.massStorage.nSectorSize);
                    sizeDiff = xint64_t_mult(&sizeDiff, &sectorDiff);
                    sizeDiff = xint64_t_div(&sizeDiff, &oneMB);

                    XDEBUG_LOW_REPORT_2(0U,"Size Difference between configured and physical data partion in MB low[%d] high [%d] ",
                                                                xint64_t_low(&sizeDiff), xint64_t_high(&sizeDiff));

                    threshold = i32_to_xint64_t(0, XDEVMAN_MIN_CONFIG_DATA_PAR_SIZE_DIFF_IN_MB);

	                    /* Check whether the difference in configured and physcial sizes is more than a threshold */
	                    if (xint64_t_cmp(&sizeDiff, &threshold) > 0)
	                    {
	                        (*pValidationSuccess) = XFALSE;
	                        XDEBUG_LOW_REPORT_0(0U,"Data Partition Size Validaion failed.");
	                        status = XSTATUS_OK;
	                    }
	                    else
	                    {
	                        (*pValidationSuccess) = XTRUE;
	                        XDEBUG_LOW_REPORT_0(0U,"Data Partition Size Validaion success.");
	                        status = XSTATUS_OK;
	                    }
	                }
	                else
	                {
	                    XDEBUG_LOW_REPORT_0(0U, "Invalid physical data partition size. Returning ERROR");
	                    status = XSTATUS_ERROR;
	                }
	            }
	            else
                {
                    XDEBUG_LOW_REPORT_0(0U, "Invalid data partition configuration. Returning ERROR");
	                status = XSTATUS_ERROR;
                }
            }
            else
            {
                /* TODO: Size Validation for Stream/XTVFS partion. Returning OK */
                (*pValidationSuccess) = XTRUE;
                status = XSTATUS_OK;
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0U, "Invalid total number of sectors in disk or Invalid sector size. Returning ERROR");
            status = XSTATUS_ERROR;
        }
    }

    XDEBUG_LOW_REPORT_1(0U, "Exit Status: %d", status);

    return status;
}

#endif /* ENABLE_EXT2_FOR_DVRLITE AND XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */


