/**
******************************************************************
*
* @file xstore.h
*
*  Project Name        : FusionOS
*  Task/Module Name    : Storage API
*
*  Copyright (c) NDS Limited 2005
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
*
******************************************************************
*/

#ifndef __nds_xstore_h__
#define __nds_xstore_h__

#include <nds/xstd.h>

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* Posix headers */
#include <stdint.h>
#include <sys/types.h>
#include <limits.h>

/* CDI headers */
#include <common.h>

/**************************/
/* Definitions and types. */
/**************************/

#define DEPRECATED_TYPES

/* Storage device type definitions */
#define XSTORE_STORAGE_TYPE_FLASH                (0x04U)
#define XSTORE_STORAGE_TYPE_NVRAM               (0x05U)
#define XSTORE_STORAGE_TYPE_RAM                   (0x06U)

#define XSTORE_STORAGE_TYPE_MASS_STORAGE    (0x10U)


/* Device features */
#define XSTORE_DEVICE_FEATURE_POWER_IDLE            (0x00000002U)
#define XSTORE_DEVICE_FEATURE_POWER_STANDBY     (0x00000004U)
#define XSTORE_DEVICE_FEATURE_POWER_SLEEP           (0x00000008U)
#define XSTORE_DEVICE_FEATURE_REMOVABLE             (0x00000100U)
#define XSTORE_DEVICE_NOT_PARTITIONABLE                 (0x00000200U)
#define XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH       (0x00000400U)
#define XSTORE_DEVICE_FEATURE_SCSI_PASSTHROUGH      (0x00000800)

/* Power levels */
#define XSTORE_POWER_NORMAL                         (0x00000001U)
#define XSTORE_POWER_IDLE                               (0x00000002U)
#define XSTORE_POWER_STANDBY                        (0x00000004U)
#define XSTORE_POWER_SLEEP                              (0x00000008U)

/* Partition types */
#define XSTORE_FS_UNUSED                                (0x00U)
#define XSTORE_FS_XTV                                   (0x01U)
#define XSTORE_FS_NFS                                   (0x20U)
#define XSTORE_FS_UNSUPPORTED                           (0x5A)
#define XSTORE_FS_EXT_GENERIC                           (0x83U)
#define XSTORE_FS_MHSBFS                                (0x89U)
#define XSTORE_FS_MHFFS                                 (0xA0U)
#define XSTORE_FS_MHNVRAMFS                             (0xA2U)
#define XSTORE_FS_MHPLUGFS                              (0xA4U)
#define XSTORE_FS_JFFS2                                 (0xA1U)
#define XSTORE_FS_YAFFS                                 (0xA3U)
#define XSTORE_FS_UBIFS                                 (0xA6U)
#define XSTORE_FS_BLANK                                 (0xFFU)

/* Partition features */
#define XSTORE_PARTITION_FEATURE_READ_ONLY      (0x00000001U)
#define XSTORE_PARTITION_FEATURE_CHECKABLE      (0x00000002U)
#define XSTORE_PARTITION_FEATURE_EXT3           (0x00000004U)
#define XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK (0x00000008U)

/* Features supported by the API library */

#define XSTORE_FEATURE_REPARTITION_REBOOT               (0x00000002U)
#define XSTORE_FEATURE_FS_XTV                           (0x00000200U)
#define XSTORE_FEATURE_FS_MHSBFS                        (0x00000400U)
#define XSTORE_FEATURE_FS_MHFFS                         (0x00000800U)
#define XSTORE_FEATURE_FS_MHNVRAMFS                     (0x00001000U)
#define XSTORE_FEATURE_FS_NFS                           (0x00004000U)
#define XSTORE_FEATURE_FS_JFFS2                         (0x00008000U)
#define XSTORE_FEATURE_FS_EXT_GENERIC                   (0x00010000U)
#define XSTORE_FEATURE_FS_XTV_SECTOR                    (0x00020000U)
#define XSTORE_FEATURE_SMART_ATTRIBUTES                 (0x00040000U)
#define XSTORE_FEATURE_FS_YAFFS                         (0x00080000U)
#define XSTORE_FEATURE_FS_UBIFS                         (0x00100000U)


/*The filesystem on this partition shall have data structures with the default alignment.*/
#define XSTORE_FS_XTVFS_SECTOR_DEFAULT             (1)
/*The filesystem on this partition shall have data structures optimised for 4K physical sector alignment.*/
#define XSTORE_FS_XTVFS_SECTOR_4K              (2)


/* xoff_t definition */
typedef xint64_t xoff_t;

/* XStoreDeviceInfo structure */
typedef struct
{
  xint64_t    sectorCount;
  DeviceName  device;
  uint32_t    sectorSize;
  uint32_t    deviceType;
  uint32_t    features;
  uint32_t    powerState;
} XStoreDeviceInfo;

/* XStorePartitionInfo structure */
typedef struct
{
  xint64_t    startSector;
  xint64_t    numSectors;
  DeviceName  device;
  uint32_t    features;
  uint8_t     type;
} XStorePartitionInfo;


/* API events */
#define XSTORE_EVENT_DEVICE_PLUGGED             (0x00000001U)
#define XSTORE_EVENT_DEVICE_UNPLUGGED           (0x00000002U)

/* XStoreEvent structure */
typedef struct
{
  uint32_t    event;
  DeviceName  device;
} XStoreEvent;

/* Partition commit definitions */
#define XSTORE_PARTITION_SESSION_DISCARD        (0)
#define XSTORE_PARTITION_SESSION_COMMIT         (1)

/* XStorePartitionSessionId definition */
typedef uint32_t XStorePartitionSessionId;

/* Partition mount flags definition */
#define XSTORE_MOUNT_READ_ONLY                  (0x00000001U)
#define XSTORE_MOUNT_READ_WRITE                 (0x00000002U)

/* Partition unmount flags definition */
#define XSTORE_UNMOUNT_FORCE                    (0x00000001U)

/* Partition checking parameters definition */
#define XSTORE_CHECK_VERBOSE                    (0x00000001U)
#define XSTORE_CHECK_AUTO_REPAIR                (0x00000002U)
#define XSTORE_CHECK_FORCE_CHECK                (0x00000004U)
#define XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK  (0x00000008U)

/* XStoreMountPoint definition */
typedef char XStoreMountPoint[_POSIX_PATH_MAX];

/***************/
/* ATA DEVICES */
/***************/
/* AtaCommand definitions */
#define XSTORE_ATA_DEVICE_RESET                     (0x08U)
#define XSTORE_ATA_DOWNLOAD_MICROCODE     (0x92U)
#define XSTORE_ATA_DEVICE_DIAGNOSTIC          (0x90U)
#define XSTORE_ATA_FLUSH_CACHE                      (0xE7U)
#define XSTORE_ATA_FLUSH_CACHE_EXT          (0xEAU)
#define XSTORE_ATA_GET_MEDIA_STATUS           (0xDAU)
#define XSTORE_ATA_IDENTIFY_DEVICE               (0xECU)
#define XSTORE_ATA_IDENTIFY_PACKET              (0xA1U)
#define XSTORE_ATA_MEDIA_EJECT                      (0xEDU)
#define XSTORE_ATA_MEDIA_LOCK                       (0xDEU)
#define XSTORE_ATA_MEDIA_UNLOCK                     (0xDFU)
#define XSTORE_ATA_PACKET                               (0xA0U)
#define XSTORE_ATA_SMART                                (0xB0U)
#define XSTORE_ATA_READ_BUFFER              (0xE4U)
#define XSTORE_ATA_WRITE_BUFFER                 (0xE8U)
#define XSTORE_ATA_READ_DMA                     (0xC8U)
#define XSTORE_ATA_WRITE_DMA                    (0xCAU)
#define XSTORE_ATA_READ_DMA_EXT                 (0x25U)
#define XSTORE_ATA_WRITE_DMA_EXT            (0x35U)
#define XSTORE_ATA_READ_DMA_QUEUED      (0xC7U)
#define XSTORE_ATA_WRITE_DMA_QUEUED          (0xCCU)
#define XSTORE_ATA_READ_DMA_QUEUED_EXT  (0x26U)
#define XSTORE_ATA_WRITE_DMA_QUEUED_EXT     (0x36U)
#define XSTORE_ATA_READ_MULTIPLE                (0xC4U)
#define XSTORE_ATA_WRITE_MULTIPLE           (0xC5U)
#define XSTORE_ATA_READ_MULTIPLE_EXT        (0x29U)
#define XSTORE_ATA_WRITE_MULTIPLE_EXT       (0x39U)
#define XSTORE_ATA_READ_SECTOR              (0x20U)
#define XSTORE_ATA_WRITE_SECTOR                 (0x30U)
#define XSTORE_ATA_READ_SECTOR_EXT          (0x24U)
#define XSTORE_ATA_WRITE_SECTOR_EXT         (0x34U)

/* XStoreATAInRegisters structure */
typedef struct
{
  uint8_t     commandReg;
  uint8_t     devControlReg;
  uint8_t     devHeadReg;
  uint16_t    cylHighReg;
  uint16_t    cylLowReg;
  uint16_t    featuresReg;
  uint16_t    sectorCountReg;
  uint16_t    sectorNumberReg;
} XStoreATAInRegisters;

/* XStoreATAOutRegisters structure */
typedef struct
{
  uint8_t     devHeadReg;
  uint8_t     errorReg;
  uint16_t    cylHighReg;
  uint16_t    cylLowReg;
  uint16_t    sectorCountReg;
  uint16_t    sectorNumberReg;
  uint16_t    statusReg;
} XStoreATAOutRegisters;

/* XStoreATADeviceCommand structure */
typedef struct
{
  XStoreATAInRegisters    *inAtaRegs;
  XStoreATAOutRegisters *outAtaRegs;
  uint32_t                dataLength;
  uint8_t                 *inBuffer;
  uint8_t                 *outBuffer;
  uint16_t                packetLength;
  uint8_t                 *packetCmd;
} XStoreATADeviceCommand;

/*This structure carries images of the CDB to be set before the command is executed. 
 In general, the meaning of the CDB is command-specific.*/
typedef struct 
{
  uint8_t     cdbLength;
  uint8_t     cdb[16]; /*The Command Description Block to be sent to the device.
                         This is a fixed 16 byte array, where the number of valid bytes is determined by the command being issued. 
                         The remaining bytes shall be ignored */
} XStoreScsiCdb;

/*This structure holds the sense data, if applicable*/    
typedef struct 
{
  uint8_t     requestSenseData[18]; /*An array containing the first 18 bytes of the
                                      Request Sense data from the SCSI device. */
} XStoreScsiSense;

/*This structure carries the passthrough command to be sent to the SCSI device*/    
typedef struct
{
  XStoreScsiCdb        command;
  uint32_t             dataLength;
  uint8_t              *outBuffer;
  uint8_t              *inBuffer;
  uint8_t              status;
  XStoreScsiSense      sense;
} XStoreScsiDeviceCommand;


/*****************/
/* XSTORE_FS_NFS */
/*****************/
/* NFS definitions */
#define XSTORE_FS_NFS_PATH_LEN      (256)

/* XStoreFSNFSMount structure */
typedef struct
{
  uint32_t    serverIpAddress;
  uint32_t    serverPort;
  char        serverMountPoint[XSTORE_FS_NFS_PATH_LEN];
} XStoreFSNFSMount;

/*************************/
/* XSTORE_FS_EXT_GENERIC */
/*************************/
/*EXT format flags */
#define XSTORE_FORMAT_EXT_FMT_UPGRADE           (0x00000000U)
#define XSTORE_FORMAT_EXT_FMT_DESTRUCTIVE       (0x00000001U)

/*EXT filesystem flags */
#define XSTORE_FORMAT_EXT_FS_EXT2           (0x00000000U)
#define XSTORE_FORMAT_EXT_FS_EXT3           (0x00000001U)

/* XStoreFSEXTFormat structure */
typedef struct
{
  uint32_t    blockSize;
  uint32_t    fmtFlags;          /* Format flags */                
  uint32_t    fsFlags;           /* Filesystem flags */ 
}XStoreFSEXTFormat;

/*EXT Mount Flags */
#define XSTORE_MOUNT_EXT_NONE               (0X00000000U)
#define XSTORE_MOUNT_EXT_WRITEBACK          (0X00000001U)
#define XSTORE_MOUNT_EXT_ORDERED            (0X00000002U)
#define XSTORE_MOUNT_EXT_JOURNALED          (0X00000003U)

/* XStoreFSEXTMount structure */
typedef struct
{
  uint32_t    flags;
}XStoreFSEXTMount;

/***********************/
/* XSTORE_FS_MHNVRAMFS */
/***********************/
/* MHNVRAMFS definitions */
#define XSTORE_FS_MHNVRAMFS_FILENAME_SIZE   (2)
#define XSTORE_FS_MHNVRAMFS_FIX_INDICATOR   (0x80)

/* XStoreFSNVRAMFSEntry structure */
typedef struct
{
  unsigned char   filename[XSTORE_FS_MHNVRAMFS_FILENAME_SIZE];
  uint32_t        relativeStart;
  uint32_t        relativeEnd;
  uint8_t         uid;
  uint8_t         gid;
  uint8_t         relocatable;
} XStoreFSMHNVRAMFSEntry;

/* XStoreFSMHNVRAMFSFormat structure */
typedef struct
{
  int32_t                 relativeSuperBlock;
  uint8_t                 superBlockImmutable;
  uint32_t                numFileEntries;
  XStoreFSMHNVRAMFSEntry  *fileEntries;
} XStoreFSMHNVRAMFSFormat;

/* XStoreFSMHNVRAMFSMount structure */
typedef struct
{
  int32_t     relativeSuperBlock;
} XStoreFSMHNVRAMFSMount;

/*These are deprecated definitions. This will be removed in later versions.*/
#ifdef DEPRECATED_TYPES
#define XSTORE_FS_EXT2                                      (0x83U)
#define XSTORE_FS_EXT3                                      (0x88U)

#define XSTORE_FEATURE_FS_EXT2                              (0x00000100U)
#define XSTORE_FEATURE_FS_EXT3                              (0x00002000U)

/******************/
/* XSTORE_FS_EXT2 */
/******************/
/* XStoreFSEXT2Format structure */
typedef struct
{
  uint32_t    blockSize;
} XStoreFSEXT2Format;

/******************/
/* XSTORE_FS_EXT3 */
/******************/
/* XStoreFSEXT3Format structure */
typedef struct
{
  uint32_t    blockSize;
} XStoreFSEXT3Format;   
#endif

/*SMART Attributes */
#define XSTORE_SMART_ATTRIBUTE_READ_ERRORS					(0x01U)
#define XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS			(0x05U)
#define XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE				(0xC2U)

/*SMART Attribute Flags*/
#define XSTORE_SMART_ATTR_FLAGS_PREFAILURE					(0x0001U)
#define XSTORE_SMART_ATTR_FLAGS_ONLINE						(0x0002U)
#define XSTORE_SMART_ATTR_FLAGS_ACTUALVALUE_VALID				(0x4000U)
#define XSTORE_SMART_ATTR_FLAGS_NOT_SUPPORTED					(0x8000U)

typedef struct
{
    uint16_t		attributeFlags;
    uint8_t		normalisedValue;
    uint8_t		worstValue; 
    uint8_t		threshold;
    uint8_t		actualValue[6];
}XStoreSMARTAttribute;


/**************************/
/*       Functions        */
/**************************/
/* API functions */
extern int32_t xstore_initialise(void);
extern void xstore_terminate(void);
extern void xstore_get_features(uint32_t * const features);

/* Events functions */
extern void xstore_subscribe_events(const uint32_t events);
extern int32_t xstore_poll(XStoreEvent  * const event, const int    timeout);

/* Discovery functions */
extern int32_t xstore_get_num_devices(uint32_t * const numDrives);
extern int32_t xstore_get_device_info_by_num(const uint32_t   deviceNumber,	XStoreDeviceInfo * const deviceInfo);
extern int32_t xstore_get_device_info_by_name(const DeviceName device,	XStoreDeviceInfo * const deviceInfo);
extern int xstore_get_num_partitions(const DeviceName   device, uint32_t * const numPartitions);
extern int32_t xstore_get_partition_info(const DeviceName device, const uint32_t  partitionNumber, XStorePartitionInfo  * const partitionInfo);

/* Partitioning functions */
extern int32_t xstore_start_partition_session(const DeviceName device, XStorePartitionSessionId * const sessionId);
extern int32_t xstore_finish_partition_session(const XStorePartitionSessionId sessionId, const int commit);
extern int32_t xstore_create_partition(const XStorePartitionSessionId  sessionId, XStorePartitionInfo * const partition);
extern int32_t xstore_delete_partition(const XStorePartitionSessionId  sessionId, const XStorePartitionInfo * const partition);

/* Partition format and usage functions */
extern int32_t xstore_mount_partition(const XStoreMountPoint mountPoint, const XStorePartitionInfo * const partitionInfo, const uint32_t mountFlags, const void * const mountData);
extern int32_t xstore_unmount_partition(const XStoreMountPoint mountPoint, const uint32_t unmountFlags);
extern int32_t xstore_format_partition(const XStorePartitionInfo * const partition, const void * const fsData);
extern int32_t xstore_check_partition(const XStorePartitionInfo * const partition, const uint32_t checkFlags);

/* Passthrough functions */
extern int32_t xstore_passthrough(const XStoreDeviceInfo * const device, void * const deviceCommand);

/* Power control functions */
extern int32_t xstore_power_control(const DeviceName    * const device, const uint32_t powerState);
extern int32_t xstore_get_power_state(const DeviceName * const device, uint32_t * const  powerState);

extern int32_t xstore_get_smart_attribute(const XStoreDeviceInfo *device, uint8_t attributeID, XStoreSMARTAttribute *const attributeInfo);


#ifdef __cplusplus
};
#endif

#endif /* __nds_xstore_h__ */
