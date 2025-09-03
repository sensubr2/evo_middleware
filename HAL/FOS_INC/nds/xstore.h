/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 20
*/

/*
FOS header file for the storage helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XSTORE_H__
#define __NDS_OSI_XSTORE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>
#include <limits.h>
#include <nds/xstd.h>
#include <common.h>

/* Definitions and types. */
typedef xint64_t xoff_t;

/* Storage Device Type Definitions definitions. */
#define XSTORE_STORAGE_TYPE_FLASH           (0x04U)
#define XSTORE_STORAGE_TYPE_NVRAM           (0x05U)
#define XSTORE_STORAGE_TYPE_RAM             (0x06U)
#define XSTORE_STORAGE_TYPE_MASS_STORAGE    (0x10U)
/* Obsolete:
	The following definitions for XSTORE_STORAGE_TYPE_* are obsolete
	as of Issue 5.
	The definitions may be removed in a future version 
	of the specification and from this header file.
*/
#define XSTORE_STORAGE_TYPE_ATA             (0x01U)
#define XSTORE_STORAGE_TYPE_SATA            (0x02U)
#define XSTORE_STORAGE_TYPE_SCSI            (0x03U)
#define XSTORE_STORAGE_TYPE_ESATA           (0x07U)
#define XSTORE_STORAGE_TYPE_USB             (0x09U)

/* Storage Device Features definitions. */
#define XSTORE_DEVICE_FEATURE_POWER_IDLE           (0x00000002U)
#define XSTORE_DEVICE_FEATURE_POWER_STANDBY        (0x00000004U)
#define XSTORE_DEVICE_FEATURE_POWER_SLEEP          (0x00000008U)
#define XSTORE_DEVICE_FEATURE_REMOVABLE            (0x00000100U)
#define XSTORE_DEVICE_FEATURE_NOT_PARTITIONABLE    (0x00000200U)
#define XSTORE_DEVICE_FEATURE_ATA_PASSTHROUGH      (0x00000400U)
#define XSTORE_DEVICE_FEATURE_SCSI_PASSTHROUGH     (0x00000800U)
#define XSTORE_DEVICE_FEATURE_GPT                  (0x00001000U)
#define XSTORE_DEVICE_FEATURE_MMC                  (0x00002000U)

/*  definitions. */

/* Obsolete:
   The following definitions for  (XSTORE_DEVICE_NOT_PARTITIONABLE*)
   are obsolete as of Issue 13.
   The definition may be removed in a future version of this specification
   and from this header file.
*/
#define XSTORE_DEVICE_NOT_PARTITIONABLE    (XSTORE_DEVICE_FEATURE_NOT_PARTITIONABLE)

/* Power Levels definitions. */
#define XSTORE_POWER_NORMAL     (0x00000001U)
#define XSTORE_POWER_IDLE       (0x00000002U)
#define XSTORE_POWER_STANDBY    (0x00000004U)
#define XSTORE_POWER_SLEEP      (0x00000008U)

/* XStoreDeviceInfo structure */
typedef struct XStoreDeviceInfo_cdi
{
    xint64_t    sectorCount;
    DeviceName  device;
    uint32_t    sectorSize;
    uint32_t    deviceType;
    uint32_t    features;
    uint32_t    powerState;
} XStoreDeviceInfo;

/* Partition Types definitions. */
#define XSTORE_FS_UNUSED         (0x00U)
#define XSTORE_FS_XTV            (0x01U)
#define XSTORE_FS_NFS            (0x20U)
#define XSTORE_FS_UNSUPPORTED    (0x5AU)
#define XSTORE_FS_EXT_GENERIC    (0x83U)
#define XSTORE_FS_MHSBFS         (0x89U)
#define XSTORE_FS_MHFFS          (0xA0U)
#define XSTORE_FS_MHNVRAMFS      (0xA2U)
#define XSTORE_FS_MHPLUGFS       (0xA4U)
#define XSTORE_FS_JFFS2          (0xA1U)
#define XSTORE_FS_YAFFS          (0xA3U)
#define XSTORE_FS_UBIFS          (0xA6U)
#define XSTORE_FS_MSDOS          (0x0BU)
#define XSTORE_FS_VFAT           (0x0DU)
#define XSTORE_FS_BLANK          (0xFFU)
/* Obsolete:
	The following definitions for XSTORE_FS_* are obsolete
	as of Issue 9.
	The definitions may be removed in a future version 
	of the specification and from this header file.
*/
#define XSTORE_FS_EXT2           (0x83U)
#define XSTORE_FS_EXT3           (0x88U)

/* Partition Features definitions. */
#define XSTORE_PARTITION_FEATURE_READ_ONLY         (0x00000001U)
#define XSTORE_PARTITION_FEATURE_CHECKABLE         (0x00000002U)
#define XSTORE_PARTITION_FEATURE_EXT3              (0x00000004U)
#define XSTORE_PARTITION_FEATURE_ALT_SUPERBLOCK    (0x00000008U)
#define XSTORE_PARTITION_FEATURE_EXT4              (0x00000010U)

/* Encryption Algorithms definitions. */
#define XSTORE_LV_FEATURE_EA_AES128    (0x00000001U)
#define XSTORE_LV_FEATURE_EA_AES256    (0x00000002U)
#define XSTORE_LV_FEATURE_EA_3DES      (0x00000004U)

/* Cipher Chaining Mode definitions. */
#define XSTORE_LV_FEATURE_CC_CBC    (0x00000001U)
#define XSTORE_LV_FEATURE_CC_CTR    (0x00000002U)
#define XSTORE_LV_FEATURE_CC_XTS    (0x00000004U)
#define XSTORE_LV_FEATURE_CC_LRW    (0x00000008U)

/* Initialisation Vectors definitions. */
#define XSTORE_LV_FEATURE_IV_NONE            (0x00000000U)
#define XSTORE_LV_FEATURE_IV_ESSIV_SHA256    (0x00000001U)
#define XSTORE_LV_FEATURE_IV_ESSIV_SHA512    (0x00000002U)
#define XSTORE_LV_FEATURE_IV_PLAIN           (0x00000004U)
#define XSTORE_LV_FEATURE_IV_PLAIN64         (0x00000008U)
#define XSTORE_LV_FEATURE_IV_BENBI           (0x00000010U)

/* XStorePartitionInfo structure */
typedef struct XStorePartitionInfo_cdi
{
    xint64_t    startSector;
    xint64_t    numSectors;
    DeviceName  device;
    uint32_t    features;
    uint8_t     type;
} XStorePartitionInfo;

int32_t xstore_initialise(void);

void xstore_terminate(void);

/* Features Definition definitions. */
#define XSTORE_FEATURE_REPARTITION_REBOOT     (0x00000002U)
#define XSTORE_FEATURE_FS_XTV                 (0x00000200U)
#define XSTORE_FEATURE_FS_MHSBFS              (0x00000400U)
#define XSTORE_FEATURE_FS_MHFFS               (0x00000800U)
#define XSTORE_FEATURE_FS_MHNVRAMFS           (0x00001000U)
#define XSTORE_FEATURE_FS_NFS                 (0x00004000U)
#define XSTORE_FEATURE_FS_JFFS2               (0x00008000U)
#define XSTORE_FEATURE_FS_EXT_GENERIC         (0x00010000U)
#define XSTORE_FEATURE_FS_XTV_SECTOR          (0x00020000U)
#define XSTORE_FEATURE_SMART_ATTRIBUTES       (0x00040000U)
#define XSTORE_FEATURE_FS_YAFFS               (0x00080000U)
#define XSTORE_FEATURE_FS_UBIFS               (0x00100000U)
#define XSTORE_FEATURE_LOGICAL_VOLUMES        (0x00200000U)
#define XSTORE_FEATURE_LV_ENCRYPTION          (0x00400000U)
#define XSTORE_FEATURE_FS_EXT3_BARRIER        (0x00800000U)
#define XSTORE_FEATURE_FS_EXT_GENERIC_4       (0x01000000U)
#define XSTORE_FEATURE_FS_GPT_SUPPORT         (0x02000000U)
#define XSTORE_FEATURE_FS_FORCE_REPAIR        (0x04000000U)
#define XSTORE_FEATURE_FS_XTV_FAST_BOOT       (0x08000000U)
#define XSTORE_FEATURE_FS_EXT4_CHECKSUMS      (0x10000000U)
#define XSTORE_FEATURE_FS_MSDOS               (0x20000000U)
#define XSTORE_FEATURE_FS_VFAT                (0x40000000U)
#define XSTORE_FEATURE_ADDITIONAL_FEATURES    (0x80000000U)
/* Obsolete:
	The following definition for XSTORE_FEATURE_HOTPLUG_SUPPORT is obsolete
	as of Issue 5.
	The definition may be removed in a future version 
	of the specification and from this header file.
*/
#define XSTORE_FEATURE_HOTPLUG_SUPPORT        (0x00000001U)
/* Obsolete:
	The following definitions for XSTORE_FEATURE_* are obsolete
	as of Issue 9.
	The definitions may be removed in a future version 
	of the specification and from this header file.
*/
#define XSTORE_FEATURE_FS_EXT2                (0x00000100U)
#define XSTORE_FEATURE_FS_EXT3                (0x00002000U)

void xstore_get_features(uint32_t * const features);

/* Additional Features Definition definitions. */
#define XSTORE_ADDITIONAL_FEATURE_DEVICE_GEOMETRY    (0x00000001U)

void xstore_get_additional_features(uint32_t * const additional_features);

/* API Events definitions. */
/* Obsolete:
	The following definitions for XSTORE_EVENT_* are obsolete
	as of Issue 5.
	The definitions may be removed in a future version 
	of the specification and from this header file.
*/
#define XSTORE_EVENT_DEVICE_PLUGGED      (0x00000001U)
#define XSTORE_EVENT_DEVICE_UNPLUGGED    (0x00000002U)


/* Obsolete:
   The following definition for function xstore_subscribe_events
   is obsolete as of Issue 5.
   The definition may be removed in a future version of the specification
   and from this header file.
*/
void xstore_subscribe_events(const uint32_t events);

/* XStoreEvent structure */
typedef struct XStoreEvent_cdi
{
    uint32_t    event;
    DeviceName  device;
} XStoreEvent;


/* Obsolete:
   The following definition for function xstore_poll
   is obsolete as of Issue 5.
   The definition may be removed in a future version of the specification
   and from this header file.
*/
int32_t xstore_poll(XStoreEvent * const event,
                    const int timeout);

/* XStoreVolumeInfo structure */
typedef struct XStoreVolumeInfo_cdi
{
    DeviceName  volume;
    DeviceName  device;
} XStoreVolumeInfo;

int32_t xstore_get_num_devices(uint32_t * const numDrives);

int32_t xstore_get_num_encrypted_volumes(uint32_t * const numVolumes);

int32_t xstore_get_device_info_by_num(const uint32_t deviceNumber,
                                      XStoreDeviceInfo * const deviceInfo);

int32_t xstore_get_device_info_by_name(const DeviceName device,
                                       XStoreDeviceInfo * const deviceInfo);

int32_t xstore_get_encrypted_volume_info(const uint32_t index,
                                         XStoreVolumeInfo * const volumeInfo);

int xstore_get_num_partitions(const DeviceName device,
                              uint32_t * const numPartitions);

int32_t xstore_get_partition_info(const DeviceName device,
                                  const uint32_t partitionNumber,
                                  XStorePartitionInfo * const partitionInfo);

/* XStoreDeviceGeometry structure */
typedef struct XStoreDeviceGeometry_cdi
{
    uint32_t  heads;
    uint32_t  sectors;
    uint32_t  cylinders;
} XStoreDeviceGeometry;

int32_t xstore_get_device_geometry(const DeviceName device,
                                   XStoreDeviceGeometry * const geometry);

typedef uint32_t XStorePartitionSessionId;

int32_t xstore_start_partition_session(const DeviceName device,
                                       XStorePartitionSessionId * const sessionId);

/* Commit Definition definitions. */
#define XSTORE_PARTITION_SESSION_DISCARD    (0)
#define XSTORE_PARTITION_SESSION_COMMIT     (1)

int32_t xstore_finish_partition_session(const XStorePartitionSessionId sessionId,
                                        const int commit);

int32_t xstore_create_partition(const XStorePartitionSessionId sessionId,
                                XStorePartitionInfo * const partition);

int32_t xstore_delete_partition(const XStorePartitionSessionId sessionId,
                                const XStorePartitionInfo * const partition);

/* Partition Table Type definitions. */
#define XSTORE_DEVICE_PART_LEGACY    (0x00U)
#define XSTORE_DEVICE_PART_GPT       (0x01U)

int32_t xstore_configure_partition_table(const XStorePartitionSessionId sessionId,
                                         const uint8_t partitionType);

typedef char XStoreMountPoint[_POSIX_PATH_MAX];

/* Mount Flags definitions. */
#define XSTORE_MOUNT_READ_ONLY     (0x00000001U)
#define XSTORE_MOUNT_READ_WRITE    (0x00000002U)

int32_t xstore_mount_partition(const XStoreMountPoint mountPoint,
                               const XStorePartitionInfo * const partitionInfo,
                               const uint32_t mountFlags,
                               const void * const mountData);

/* Unmount Flags definitions. */
#define XSTORE_UNMOUNT_FORCE    (0x00000001U)

int32_t xstore_unmount_partition(const XStoreMountPoint mountPoint,
                                 const uint32_t unmountFlags);

int32_t xstore_format_partition(const XStorePartitionInfo * const partition,
                                const void * const fsData);

int32_t xstore_format_encrypted_volume(const DeviceName * const volume,
                                       const uint8_t fsType,
                                       const void * const fsData);

/* Check Flags definitions. */
#define XSTORE_CHECK_VERBOSE                      (0x00000001U)
#define XSTORE_CHECK_AUTO_REPAIR                  (0x00000002U)
#define XSTORE_CHECK_FORCE_CHECK                  (0x00000004U)
#define XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK    (0x00000008U)
#define XSTORE_CHECK_REPAIR_FORCE_REPAIR          (0x00000010U)

int32_t xstore_check_partition(const XStorePartitionInfo * const partition,
                               const uint32_t checkFlags);

int32_t xstore_passthrough(const XStoreDeviceInfo * const device,
                           void * const deviceCommand);

int32_t xstore_power_control(const DeviceName * const device,
                             const uint32_t powerState);

int32_t xstore_get_power_state(const DeviceName * const device,
                               uint32_t * const powerState);

/* SMART Attribute definitions. */
#define XSTORE_SMART_ATTRIBUTE_READ_ERRORS            (0x01U)
#define XSTORE_SMART_ATTRIBUTE_REALLOCATED_SECTORS    (0x05U)
#define XSTORE_SMART_ATTRIBUTE_HDD_TEMPERATURE        (0xC2U)

/* SMART Attribute Flag definitions. */
#define XSTORE_SMART_ATTR_FLAGS_PREFAILURE           (0x0001U)
#define XSTORE_SMART_ATTR_FLAGS_ONLINE               (0x0002U)
#define XSTORE_SMART_ATTR_FLAGS_ACTUALVALUE_VALID    (0x4000U)
#define XSTORE_SMART_ATTR_FLAGS_NOT_SUPPORTED        (0x8000U)

/* XStoreSMARTAttribute structure */
typedef struct XStoreSMARTAttribute_cdi
{
    uint16_t  attributeFlags;
    uint8_t   normalisedValue;
    uint8_t   worstValue;
    uint8_t   threshold;
    uint8_t   actualValue[6];
} XStoreSMARTAttribute;

int32_t xstore_get_smart_attribute(const XStoreDeviceInfo * device,
                                   uint8_t attributeID,
                                   XStoreSMARTAttribute * const attributeInfo);

/* XStoreEncryption structure */
typedef struct XStoreEncryption_cdi
{
    uint32_t  encryptionAlgorithm;
    uint32_t  chainingMode;
    uint32_t  initialisationVector;
} XStoreEncryption;

int32_t xstore_get_volume_encryption_features(uint32_t *const encryptions,
                                              uint32_t *const ivs,
                                              uint32_t *const chains);

/* Volume Source Type definitions. */
#define XSTORE_LV_SOURCE_DEVICE       (0x01U)
#define XSTORE_LV_SOURCE_PARTITION    (0x02U)

int32_t xstore_create_encrypted_volume(uint8_t sourceType,
                                       DeviceName source,
                                       xint64_t sectorStart,
                                       xint64_t sectorCount,
                                       const uint8_t *clientName,
                                       uint8_t clientNameLength,
                                       const uint8_t *passphrase,
                                       uint8_t passphraseLength,
                                       uint32_t encryption,
                                       uint32_t chain,
                                       uint32_t iVector,
                                       DeviceName *const volume);

int32_t xstore_delete_encrypted_volume(const DeviceName volume);

/* ATA Command definitions. */
#define XSTORE_ATA_DEVICE_RESET            (0x08U)
#define XSTORE_ATA_DOWNLOAD_MICROCODE      (0x92U)
#define XSTORE_ATA_DEVICE_DIAGNOSTIC       (0x90U)
#define XSTORE_ATA_FLUSH_CACHE             (0xE7U)
#define XSTORE_ATA_FLUSH_CACHE_EXT         (0xEAU)
#define XSTORE_ATA_GET_MEDIA_STATUS        (0xDAU)
#define XSTORE_ATA_IDENTIFY_DEVICE         (0xECU)
#define XSTORE_ATA_IDENTIFY_PACKET         (0xA1U)
#define XSTORE_ATA_MEDIA_EJECT             (0xEDU)
#define XSTORE_ATA_MEDIA_LOCK              (0xDEU)
#define XSTORE_ATA_MEDIA_UNLOCK            (0xDFU)
#define XSTORE_ATA_PACKET                  (0xA0U)
#define XSTORE_ATA_SMART                   (0xB0U)
#define XSTORE_ATA_READ_BUFFER             (0xE4U)
#define XSTORE_ATA_WRITE_BUFFER            (0xE8U)
#define XSTORE_ATA_READ_DMA                (0xC8U)
#define XSTORE_ATA_WRITE_DMA               (0xCAU)
#define XSTORE_ATA_READ_DMA_EXT            (0x25U)
#define XSTORE_ATA_WRITE_DMA_EXT           (0x35U)
#define XSTORE_ATA_READ_DMA_QUEUED         (0xC7U)
#define XSTORE_ATA_WRITE_DMA_QUEUED        (0xCCU)
#define XSTORE_ATA_READ_DMA_QUEUED_EXT     (0x26U)
#define XSTORE_ATA_WRITE_DMA_QUEUED_EXT    (0x36U)
#define XSTORE_ATA_READ_MULTIPLE           (0xC4U)
#define XSTORE_ATA_WRITE_MULTIPLE          (0xC5U)
#define XSTORE_ATA_READ_MULTIPLE_EXT       (0x29U)
#define XSTORE_ATA_WRITE_MULTIPLE_EXT      (0x39U)
#define XSTORE_ATA_READ_SECTOR             (0x20U)
#define XSTORE_ATA_WRITE_SECTOR            (0x30U)
#define XSTORE_ATA_READ_SECTOR_EXT         (0x24U)
#define XSTORE_ATA_WRITE_SECTOR_EXT        (0x34U)

/* XStoreATAInRegisters structure */
typedef struct XStoreATAInRegisters_cdi
{
    uint8_t   commandReg;
    uint8_t   devControlReg;
    uint8_t   devHeadReg;
    uint16_t  cylHighReg;
    uint16_t  cylLowReg;
    uint16_t  featuresReg;
    uint16_t  sectorCountReg;
    uint16_t  sectorNumberReg;
} XStoreATAInRegisters;

/* XStoreATAOutRegisters structure */
typedef struct XStoreATAOutRegisters_cdi
{
    uint8_t   devHeadReg;
    uint8_t   errorReg;
    uint16_t  cylHighReg;
    uint16_t  cylLowReg;
    uint16_t  sectorCountReg;
    uint16_t  sectorNumberReg;
    uint16_t  statusReg;
} XStoreATAOutRegisters;

/* XStoreATADeviceCommand structure */
typedef struct XStoreATADeviceCommand_cdi
{
    XStoreATAInRegisters   *inAtaRegs;
    XStoreATAOutRegisters  *outAtaRegs;
    uint32_t               dataLength;
    uint8_t                *inBuffer;
    uint8_t                *outBuffer;
    uint16_t               packetLength;
    uint8_t                *packetCmd;
} XStoreATADeviceCommand;

/* XStoreScsiCdb structure */
typedef struct XStoreScsiCdb_cdi
{
    uint8_t  cdbLength;
    uint8_t  cdb[16];
} XStoreScsiCdb;

/* XStoreScsiSense structure */
typedef struct XStoreScsiSense_cdi
{
    uint8_t  requestSenseData[18];
} XStoreScsiSense;

/* XStoreScsiDeviceCommand structure */
typedef struct XStoreScsiDeviceCommand_cdi
{
    XStoreScsiCdb    command;
    uint32_t         dataLength;
    uint8_t          *outBuffer;
    uint8_t          *inBuffer;
    uint8_t          status;
    XStoreScsiSense  sense;
} XStoreScsiDeviceCommand;

/*  definitions. */
#define XSTORE_FS_NFS_PATH_LEN    (256U)

/* XStoreFSNFSMount structure */
typedef struct XStoreFSNFSMount_cdi
{
    uint32_t  serverIpAddress;
    uint32_t  serverPort;
    char      serverMountPoint[XSTORE_FS_NFS_PATH_LEN];
} XStoreFSNFSMount;

/* XStoreFSEXT2Format structure */
typedef struct XStoreFSEXT2Format_cdi
{
    uint32_t  blockSize;
} XStoreFSEXT2Format;

/* XStoreFSEXT3Format structure */
typedef struct XStoreFSEXT3Format_cdi
{
    uint32_t  blockSize;
} XStoreFSEXT3Format;

/*  definitions. */
#define XSTORE_FS_XTVFS_SECTOR_DEFAULT    (1U)
#define XSTORE_FS_XTVFS_SECTOR_4K         (2U)

/* Mounting Parameters definitions. */
#define XSTORE_FS_XTVFS_FAST_BOOT_ENABLE    (1U)

/*  definitions. */
#define XSTORE_FORMAT_EXT_FMT_UPGRADE        (0x00000000U)
#define XSTORE_FORMAT_EXT_FMT_DESTRUCTIVE    (0x00000001U)

/*  definitions. */
#define XSTORE_FORMAT_EXT_FS_EXT2    (0x00000000U)
#define XSTORE_FORMAT_EXT_FS_EXT3    (0x00000001U)
#define XSTORE_FORMAT_EXT_FS_EXT4    (0x00000002U)

/* XStoreFSEXTFormat structure */
typedef struct XStoreFSEXTFormat_cdi
{
    uint32_t  blockSize;
    uint32_t  fmtFlags;
    uint32_t  fsFlags;
} XStoreFSEXTFormat;

/*  definitions. */
#define XSTORE_MOUNT_EXT_NONE                     (0x00000000U)
#define XSTORE_MOUNT_EXT_WRITEBACK                (0x00000001U)
#define XSTORE_MOUNT_EXT_ORDERED                  (0x00000002U)
#define XSTORE_MOUNT_EXT_JOURNALED                (0x00000003U)
#define XSTORE_MOUNT_EXT_BARRIER                  (0x00000004U)
#define XSTORE_MOUNT_EXT_EXT4_ASYNC_COMMIT        (0x00000008U)
#define XSTORE_MOUNT_EXT_EXT4_NOXATTR             (0x00000010U)
#define XSTORE_MOUNT_EXT_EXT4_NO_DEFALLOC         (0x00000020U)
#define XSTORE_MOUNT_EXT_EXT4_JOURNAL_CHECKSUM    (0x00000040U)

/* XStoreFSEXTMount structure */
typedef struct XStoreFSEXTMount_cdi
{
    uint32_t  flags;
} XStoreFSEXTMount;

/* XStoreFSEXTMountEx structure */
typedef struct XStoreFSEXTMountEx_cdi
{
    uint32_t  flags;
    uint16_t  commitInterval;
    uint16_t  inodeReadahead;
} XStoreFSEXTMountEx;

/*  definitions. */
#define XSTORE_FS_MHNVRAMFS_FILENAME_SIZE    (2U)

/*  definitions. */
#define XSTORE_FS_MHNVRAMFS_FIX_INDICATOR    (0x80U)

/* XStoreFSMHNVRAMFSEntry structure */
typedef struct XStoreFSMHNVRAMFSEntry_cdi
{
    unsigned char  filename[XSTORE_FS_MHNVRAMFS_FILENAME_SIZE];
    uint32_t       relativeStart;
    uint32_t       relativeEnd;
    uint8_t        uid;
    uint8_t        gid;
    uint8_t        relocatable;
} XStoreFSMHNVRAMFSEntry;

/* XStoreFSMHNVRAMFSFormat structure */
typedef struct XStoreFSMHNVRAMFSFormat_cdi
{
    int32_t                 relativeSuperBlock;
    uint8_t                 superBlockImmutable;
    uint32_t                numFileEntries;
    XStoreFSMHNVRAMFSEntry  *fileEntries;
} XStoreFSMHNVRAMFSFormat;

/* XStoreFSMHNVRAMFSMount structure */
typedef struct XStoreFSMHNVRAMFSMount_cdi
{
    int32_t  relativeSuperBlock;
} XStoreFSMHNVRAMFSMount;

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XSTORE_H__ */
/* End of File. */
