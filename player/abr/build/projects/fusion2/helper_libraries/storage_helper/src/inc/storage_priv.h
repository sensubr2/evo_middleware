/**
 * @file       storage_priv.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       STORAGE HELPER LIB internal interface
 */

#ifndef _STORAGE_HELPER_INT_H
#define _STORAGE_HELPER_INT_H

/******************************************************\
  Include  files
  \******************************************************/
/* storage headers */
#include <nds/xstd.h>
#include <nds/xstore.h>

/* posix headers */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

/*man page says to define _GNU_SOURCE for O_DIRECT*/
#ifndef _GNU_SOURCE
#define _GNU_SOURCE  /*for O_DIRECT*/
#endif

/*In many platforms fcntl.h needs __USE_GNU for O_DIRECT*/
#ifndef __USE_GNU
#define __USE_GNU
#endif

#include <fcntl.h>

#ifdef _STORAGE_HELPER_DEBUG
#include <assert.h>
#endif

/* platform specific headers */
#if defined(_STORAGE_LINUX)
#include <linux/hdreg.h>
#include <linux/fs.h>
#include <linux/major.h>
#endif
#if defined (_STORAGE_WIN32) || defined (_STORAGE_CROSSNT) 
#include <CdiMajor.h>
#endif

/******************************************************\
  Definitions
  \******************************************************/
#ifndef FALSE
#define FALSE 0
#define TRUE 1
#endif
/**
Layout of one 16-byte partition record
*/
#ifdef __linux__
struct partition_record {
        uint8_t status;               /* 0x80 = bootable (active), 0x00 = non-bootable, other = invalid  */
        uint8_t start_head;           /* byte representing HEAD part of CHS address of first absolute sector in partition. */
        uint8_t start_sector;         /* byte representing SECTOR part of CHS address of first absolute sector in partition. */
        uint8_t start_cylinder;       /* byte representing CYLINDER part of CHS address of first absolute sector in partition. */
        uint8_t partition_type;       /* partition type */
        uint8_t end_head;             /* byte representing HEAD part of CHS address of last absolute sector in partition. */
        uint8_t end_sector;           /* byte representing SECTOR part of CHS address of last absolute sector in partition. */
        uint8_t end_cylinder;         /* byte representing CYLINDER part of CHS address of first absolute sector in partition. */
        uint32_t first_sector_LBA;    /* LBA of first absolute sector in the partition */
        uint32_t num_sectors;         /* Number of sectors in partition, in little-endian format */
} __attribute__((packed));
#else

struct partition_record {
        uint8_t status;               /* 0x80 = bootable (active), 0x00 = non-bootable, other = invalid  */
        uint8_t start_head;           /* byte representing HEAD part of CHS address of first absolute sector in partition. */
        uint8_t start_sector;         /* byte representing SECTOR part of CHS address of first absolute sector in partition. */
        uint8_t start_cylinder;       /* byte representing CYLINDER part of CHS address of first absolute sector in partition. */
        uint8_t partition_type;       /* partition type */
        uint8_t end_head;             /* byte representing HEAD part of CHS address of last absolute sector in partition. */
        uint8_t end_sector;           /* byte representing SECTOR part of CHS address of last absolute sector in partition. */
        uint8_t end_cylinder;         /* byte representing CYLINDER part of CHS address of first absolute sector in partition. */
        uint32_t first_sector_LBA;    /* LBA of first absolute sector in the partition */
        uint32_t num_sectors;         /* Number of sectors in partition, in little-endian format */
};
#endif
/** @name Operating System specific typedefs
 */
/*@{*/
#if defined (_STORAGE_BSD)
typedef xuint64_t __storage_uint64_t;
typedef xint64_t __storage_int64_t;

#elif defined (_STORAGE_WIN32)

typedef unsigned __int64 __storage_uint64_t;
typedef signed __int64 __storage_int64_t;

#elif defined (_STORAGE_CROSSNT)

typedef unsigned long long __storage_uint64_t;
typedef signed long long __storage_int64_t;

#else   /* (_STORAGE_LINUX) */

typedef uint64_t __storage_uint64_t;
typedef int64_t __storage_int64_t;

#endif
/*@}*/


/** @name Debug logging macros
 */
/*@{*/
/* Traces define */
#if defined (_STORAGE_HELPER_DEBUG)
#define DEBUG_ASSERT() assert(0); /**< Storage helper assert which stops process execution when assert is hit.*/
extern int32_t _storage_dbug_level ; /**< Debugging prints level */
/** This macro is used to  note down the newly entered function name. DBUG_ENTER() must precede
  DBUG_PRINT if DBUG_PRINT is used in the function.
 */
#define DBUG_ENTER(a)   char * _storage_dbug_fct_name = a ;    _storage_dbug_level ++ ;                    \
{int32_t i ; for (i = 0;  i < _storage_dbug_level ; i ++ ) { printf("  |");}; }     \
printf("> "); printf("%d : ",__LINE__); printf(a) ; printf("\n")
#define DBUG_PRINT(a,b)                                                                             \
{int32_t i ; for (i = 0;  i < _storage_dbug_level ; i ++ ) {printf("  |");}; }     \
   printf("%d : ",__LINE__) ;  printf(a) ; printf(":"); printf b ; printf("\n")
#if defined (_STORAGE_MEM_HELP)
#define DBUG_PRINT_MEM(a,b)                                                                         \
{int32_t i ; for (i = 0;  i < _storage_dbug_level ; i ++ ) {printf("  |");}; }     \
printf("%d : ",__LINE__) ;  printf(a) ; printf(": dynamic allocation ptr=0x%x", b); printf("\n")
#else
#define DBUG_PRINT_MEM(a,b)
#endif
#define DBUG_PROCESS(a)
#define DBUG_RETURN(a)                                                                              \
{int32_t i ; for (i = 0;  i < _storage_dbug_level ; i ++ ) {printf("  |");}; }     \
printf("< ") ; printf("%d : ",__LINE__) ; printf(_storage_dbug_fct_name) ; printf("\n"); _storage_dbug_level -- ;return(a)
#define DBUG_VOID_RETURN                                                                            \
{int32_t i ; for (i = 0;  i < _storage_dbug_level ; i ++ ) {printf("  |");}; }     \
printf("< "); printf("%d : ",__LINE__) ; printf(_storage_dbug_fct_name) ; printf("\n"); _storage_dbug_level -- ; return

#ifdef  _HAVE_LONG_LONG
#if !defined (_STORAGE_WIN32)
#define STORAGE_PRINTF_INT64(a) printf(" %lld\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %llu\n", a); 
#else
#define STORAGE_PRINTF_INT64(a) printf(" %d\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %u\n", a); 
#endif
#else /* _HAVE_LONG_LONG */
#define STORAGE_PRINTF_INT64(a) printf(" .high = 0x%x, .low = 0x%x\n", a.high, a.low);
#define STORAGE_PRINTF_UINT64(a) printf(" .high = 0x%x, .low = 0x%x\n", a.high, a.low);
#endif

#else /*!_STORAGE_HELPER_DEBUG*/
#define DEBUG_ASSERT() 
#define DBUG_ENTER(a)
#define DBUG_PRINT(a,b)
#define DBUG_PRINT_MEM(a,b)
#define DBUG_PROCESS(a)
#define DBUG_RETURN(a)      return(a)
#define DBUG_VOID_RETURN    return
#define STORAGE_PRINTF_INT64(a) 
#define STORAGE_PRINTF_UINT64(a) 
#endif
/*@}*/

/** @name Memory allocation defines
 */
/*@{*/
#if defined (_STORAGE_MEM_HELP)
extern int32_t storage_mem_counter;
#define STORAGE_MALLOC(a)   malloc(a); storage_mem_counter++; printf("%d : malloc() storage_mem_counter = %d\n", __LINE__, storage_mem_counter)
#define STORAGE_FREE(a)     free(a); storage_mem_counter--; printf("%d : free(0x%x) storage_mem_counter = %d\n", __LINE__, a, storage_mem_counter)
#else
#define STORAGE_MALLOC(a)   malloc(a)
#define STORAGE_FREE(a)     free(a)
#endif
/*@}*/


/** @name Device and Partition defines
 */
/*@{*/
#if defined (_STORAGE_BSD)
#define DEVICE_ENTRY_SIZE       5 /**< Global device list maximum size */
#else   /* _STORAGE_LINUX or _STORAGE_CROSSNT or _STORAGE_WIN32*/
#define DEVICE_ENTRY_SIZE       20 /**< Global device list maximum size */
#endif
#define MAX_DISK_DEVICES        5
#define MAX_PARTITIONS          16 /**< Maximum number of partitions for a device*/
#define STORAGE_DEVICE_PATH_MAX 32 /**< Max size of the Storage device path. */
#define SECTOR_SIZE             512 /**< Size of Hard disk sector */

#define MBR_SECTOR_MAX_PART_TABLE           4 /**< Number of entries in MBR's partition table */
#define EXTENDED_SECTOR_MAX_PART_TABLE  2 /**< Number of entries in EBR's partition table. There will be 4 but only 2 are used.*/

#if defined(IS_LITTLE_ENDIAN)
#define PART_TABLE_FLAG         0xaa55U  /**< MBR signature */
#elif defined(IS_BIG_ENDIAN)
#define PART_TABLE_FLAG         0x55aaU  /**< MBR signature */
#define LE_TO_BE_32(Address_p) ((uint32_t) (((*(((uint8_t*) (Address_p))))) |  \
         ((*(((uint8_t*) (Address_p)) + 1U)) << 8 ) |  \
         ((*(((uint8_t*) (Address_p)) + 2U)) << 16) |  \
         ((*(((uint8_t*) (Address_p)) + 3U)) << 24)))
#else
#error BIG_ENDIAN or LITTLE ENDIAN not defined
#endif

#ifdef _STORAGE_CLONE_EXEC
/**
 *Size of the child stack which is passed from parent process to child process in clone function 
 */
#define CHILD_STACK_SIZE (8*1024)          
#endif

#define storage_table_check(b)  ((unsigned short *)((b) + 0x1feU)) /**< Boot record signature found in EBR*/
#define storage_offset(b, n)    ((struct partition_record *)((b) + 0x1beU + \
         ( (n) * sizeof(struct partition_record )))) /**< Offset of Partition table's first entry in MBR/EBR*/

#define storage_start_sector_offset(b, n)   ( (uint32_t *) storage_offset(b, n) + 2) /**< offset of Start sector field present in an entry of partition table*/
#define storage_numofsector_offset(b, n)   ( (uint32_t *) storage_offset(b, n) + 3) /**< offset of number of sectors field present in an entry of partition table*/

#define ACTIVE_FLAG             0x80   /**< Boot Indicator field in each entry of parition table*/
#define EXTENDED                5   /**< partition type is Extended partition*/

#define STORAGE_MAJOR(a)        (((a) >> 8U) & 0xFFU)



#define HDD_SECTOR_BACKUP
#define BACKUP_SECTOR_FOR_ZEROTH_SECTOR         6 /**< Back up sector for Boot Sector. This sector contain duplicate MBR.*/


/*EXT2/3 Superblock magic number and flag for journalling support*/
#if defined(IS_LITTLE_ENDIAN)
#define STORAGE_EXT_SB_MAGIC    0xEF53       /**< EXT2/3 Superblock magic number */
#define STORAGE_EXT_HAS_JOURNAL 0x00000004  /**<An Ext3 flag for journalling support*/
#elif defined(IS_BIG_ENDIAN)
#define STORAGE_EXT_SB_MAGIC    0x53EF        /**< EXT2/3 Superblock magic number */
#define STORAGE_EXT_HAS_JOURNAL 0x04000000  /**<An Ext3 flag for journalling support*/
#else
#error BIG_ENDIAN or LITTLE ENDIAN not defined
#endif
/*@}*/


/**
 *EXT fs superblock structure
 */
typedef struct {
   unsigned char unused_bytes[56];
   unsigned short magic;
   unsigned char dummy_bytes[34];
   unsigned long feature;
}storage_ext_sb;

/** @name FileSystem type after reading superblock
 */
/*@{*/
#define STORAGE_FS_NON_EXT                          (0x0)
#define STORAGE_FS_EXT2                         (0x1)
#define STORAGE_FS_EXT3                         (0x2)
/*@}*/

/** @name ATA Power Management commands 
 */
/*@{*/
#define XSTORE_ATA_CHECK_POWER                      (0xE5U)
#define XSTORE_ATA_IDLE                                     (0xE3U)
#define XSTORE_ATA_IDLE_IMMEDIATE                (0xE1U)
#define XSTORE_ATA_SLEEP                                (0xE6U)
#define XSTORE_ATA_STANDBY                              (0xE2U)
#define XSTORE_ATA_STANDBY_IMMEDIATE         (0xE0U)
/*@}*/

/* Tests for IDE devices */
#if defined (_STORAGE_WIN32) || defined (_STORAGE_CROSSNT)
#define STORAGE_IDE_DISK_MAJOR(M)       ( ( (M) == (dev_t)MHW_IDE0_MAJOR ) || ( (M) == (dev_t)MHW_IDE1_MAJOR) || \
      ( (M) == (dev_t)MHW_IDE2_MAJOR ) || ( (M) == (dev_t)MHW_IDE3_MAJOR ) || \
      ( (M) == (dev_t)MHW_IDE4_MAJOR ) || ( (M) == (dev_t)MHW_IDE5_MAJOR) )
#else
#define STORAGE_IDE_DISK_MAJOR(M)       0
#endif

/* Tests for SCSI devices. */
#if defined (_STORAGE_WIN32) || defined ( _STORAGE_CROSSNT )
#define STORAGE_SCSI_DISK_MAJOR(M)      (( (M) == (dev_t)MHW_SCSI_DISK0_MAJOR ) || \
      (( (M) >= (dev_t)MHW_SCSI_DISK1_MAJOR ) && ( (M) <= (dev_t)MHW_SCSI_DISK7_MAJOR )))
#else
#define STORAGE_SCSI_DISK_MAJOR(M)      0
#endif

#define MTD_DEVICE_NAME_SIZE 14 /**< Size of MTD device partition name */

/** @name Defines for  MTD partitions
 */
/*@{*/
#define DEV_MTD         "/dev/mtd"
#define DEV_MTD_BLOCK   "/dev/mtdblock"
#define DEV_MTD_BLOCK_0 "/dev/mtdblock0"
#define DEV_MTD_BLOCK_1 "/dev/mtdblock1"
#define DEV_MTD_BLOCK_2 "/dev/mtdblock2"
#define DEV_MTD_BLOCK_3 "/dev/mtdblock3"
#define DEV_MTD_BLOCK_4 "/dev/mtdblock4"
#define DEV_MTD_BLOCK_5 "/dev/mtdblock5"
#define DEV_MTD_BLOCK_6 "/dev/mtdblock6"
#define DEV_MTD_BLOCK_7 "/dev/mtdblock7"
#define DEV_MTD_BLOCK_8 "/dev/mtdblock8"
#define DEV_MTD_BLOCK_9 "/dev/mtdblock9"
/*@}*/

/**
 *Fields of storageDiskInfo
 *
 *extendedOffset -> start sector offset of Extended parttion
 * - if extendedOffset > 0, then extended partition exists.
 *   
 *offsets[0-16] -> It is the start offset of the Boot Record of (primary/logical) partition
 * - offsets[0-3] = 0; beacuse MBR will be at byte 0(sector 0)
 * - offsets[>3] - Location of EBR. Extended Boot Record (EBR) will precede the corresponding
 * logical partition.This is used to read from/write to EBR/MBR.
 *
 *diskBuffer[0-13] -> temporary buffer which represents EBR/MBR. 
 *           Later its contents are copied to on-disk EBR/MBR.
 *
 *extendedIndex -> tells which primary partition is marked as extended partition
 *
 *storagePartitionTable[0-16] -> Partition table entry present in MBR/EBR
 * - storagePartitionTable[0-3] - This is the partition table entry in MBR, which tells about 
 *                                 the corresponding primary/extended partition. 
 * - storagePartitionTable[4-16] - This is the first entry of partition table  in EBR, 
 *                                 which tells about the corresponding logical partition.
 *
 *storageExtendedPointers[4-16] -> exists only for logical partitions.
 * - storageExtendedPointers[0-3] = NULL
 * - storageExtendedPointers[4-16] - This is the Second entry of  partition table  EBR,
 *                                 which tells about the location of EBR of next logical partition.
 *
 *Heads,Sectors,Cylinders - CHS of the disk
 */
typedef struct
{
   char deviceName[STORAGE_DEVICE_PATH_MAX];
   char changed[MAX_PARTITIONS];
   int32_t fd;
   int32_t partitions;
   int32_t extendedIndex;
   uint32_t heads;
   uint32_t sectors;
   uint32_t cylinders;
   uint32_t fullBits;
   uint32_t offsets[MAX_PARTITIONS];
   uint32_t extendedOffset;
   char * diskBuffer[MAX_PARTITIONS];
#if defined (_STORAGE_LINUX) || defined (_STORAGE_WIN32)
   struct partition_record * storagePartitionTable[MAX_PARTITIONS];
   struct partition_record * storageExtendedPointers[MAX_PARTITIONS];
#endif
} storageDiskInfo;

/**
 *@brief Global Partition  List. Information about all partitions of a device is
 * maintained in this list. 
 */
typedef struct _listXStorePartitionInfo listXStorePartitionInfo;
/**
 *@brief Global Partition  List. Information about all partitions of a device is
 * maintained in this list. 
 */
struct _listXStorePartitionInfo
{
   XStorePartitionInfo * partElem;
   listXStorePartitionInfo * partNext;
};

/**
 *@brief Global Device List. Information about all devices connected to the box is
 * maintained in this list. 
 */
typedef struct _listXStoreDeviceInfo listXStoreDeviceInfo;
/**
 *@brief Global Device List. Information about all devices connected to the box is
 * maintained in this list. 
 */
struct _listXStoreDeviceInfo
{
   XStoreDeviceInfo * deviceElem;
   listXStorePartitionInfo * listXStorePartitionInfoPerDevice;
   storageDiskInfo * storageDiskInfoPerDevice;
   listXStoreDeviceInfo * devNext;
};

/**
 *@brief Partition session list. Each entry in the list contain session id and diskInfo.
 *As partitioning is done in steps, session id is used to refer to same diskInfo
 *in the entire partitioning session.
 */
typedef struct _listXStorePartitionSessionId listXStorePartitionSessionId;
/**
 *@brief Partition session list. Each entry in the list contain session id and diskInfo.
 *As partitioning is done in steps, session id is used to refer to same diskInfo
 *in the entire partitioning session.
 */
struct _listXStorePartitionSessionId
{
   XStorePartitionSessionId sessionId;
   storageDiskInfo * storageDiskInfoPerSession;
   listXStorePartitionSessionId * sessionNext;
};

/* MHNFS structure */
#define K_VERSION_ID    "NFSv2_MNTARGSv2"
typedef struct nfs_args_st_s
{
   char            *version_id;
   int             nfs_srv_ip_addr;
   char            *nfs_srv_mnt_pt;
   char            *nfs_clt_machine_name;
   unsigned int    nfs_clt_uid;
   unsigned int    nfs_clt_gid;
   unsigned int    use_portmapper;
   unsigned int    nfs_srv_port;
} nfs_args_st_t;

/** @name ATA Command Protocols
 */
/*@{*/
#define ATA_PROTOCOL_ND     0U
#define ATA_PROTOCOL_PI     1U
#define ATA_PROTOCOL_PO     2U
#define ATA_PROTOCOL_DR     3U
#define ATA_PROTOCOL_DD     4U
#define ATA_PROTOCOL_S      5U
#define ATA_PROTOCOL_P      6U
/*@}*/

/** @name ATA Smart Features
 *  Definition of ATA Smart Features
 */
/*@{*/
#define STORAGE_SMART_READ_VALUES               0xD0U
#define STORAGE_SMART_READ_THRESHOLDS        0xD1U    /* obsolete ATA/ATAPI-6 */
#define STORAGE_SMART_AUTOSAVE                     0xD2U
#define STORAGE_SMART_SAVE                            0xD3U    /* obsolete ATA/ATAPI-6 */
#define STORAGE_SMART_IMMEDIATE_OFFLINE      0xD4U
#define STORAGE_SMART_READ_LOG_SECTOR        0xD5U
#define STORAGE_SMART_WRITE_LOG_SECTOR       0xD6U
#define STORAGE_SMART_WRITE_THRESHOLDS       0xD7U    /* obsolete ATA/ATAPI-6 */
#define STORAGE_SMART_ENABLE                       0xD8U
#define STORAGE_SMART_DISABLE                      0xD9U
#define STORAGE_SMART_STATUS                       0xDAU
#define STORAGE_SMART_AUTO_OFFLINE              0xDBU    /* obsolete ATA/ATAPI-6 */
/*@}*/
#define STORAGE_BLOCK_SIZE           16U     /* unit sectorss*/ /* Refer 59 word of TDENTIFY DEVICE */

/** @name SCSI Commands
 *  Definition of SCSI Commands
 */
/*@{*/
#define  STORAGE_SCSI_TEST_UNIT_READY   0x00U
#define  STORAGE_SCSI_REQUEST_SENSE  0x03U
#define  STORAGE_SCSI_READ_6      0x08U
#define  STORAGE_SCSI_READ_10     0x28U
#define  STORAGE_SCSI_READ_12     0xa8U
#define  STORAGE_SCSI_READ_16     0x88U
#define  STORAGE_SCSI_WRITE_6     0xaU
#define  STORAGE_SCSI_WRITE_10    0x2aU
#define  STORAGE_SCSI_WRITE_12    0xaaU
#define  STORAGE_SCSI_WRITE_16    0x8aU
#define  STORAGE_SCSI_INQUIRY       0x12U
#define  STORAGE_SCSI_MODE_SELECT_6  0x15U
#define  STORAGE_SCSI_MODE_SELECT_10 0x55U
#define  STORAGE_SCSI_MODE_SENSE_6      0x1AU
#define  STORAGE_SCSI_MODE_SENSE_10  0x5AU
#define  STORAGE_SCSI_START_STOP_UNIT   0x1BU
#define  STORAGE_SCSI_LOAD_UNLOAD          0x1BU
#define  STORAGE_SCSI_RECEIVE_DIAGNOSTIC_RESULTS      0x1CU
#define  STORAGE_SCSI_READ_CAPACITY  0x25U
#define  STORAGE_SCSI_REPORT_LUNS    0xa0U
/*@}*/

#define  STORAGE_PASSTHROUGH_ATA16_COMMAND     0x85U
#define STORAGE_SGIO_TIMEOUT 20000
/** @name ATA Passthrough(16) CDB Protocol values
 *  Definition values used in protocal field of ATA Passthroug(16) command CDB
 */
/*@{*/
#define STORAGE_ATAPST_CDBFLD_PROT_HARD_RST    0
#define STORAGE_ATAPST_CDBFLD_PROT_NON_DATA    3
#define STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_IN    4
#define STORAGE_ATAPST_CDBFLD_PROT_PIO_DATA_OUT    5
#define STORAGE_ATAPST_CDBFLD_PROT_DEV_RST   9
/*@}*/

/** @name ATA Passthrogh(16) BYTE_BLOCK Field values
 *  This files tells whether SATL transfers in bytes or blocks.
 *  SATL transfers number of bytes/blocks specified in T_LENGTH field.
 */
/*@{*/
#define TRANSFER_BYTES 0 /*SATL transfers bytes*/
#define TRANSFER_BLOCKS  1 /*SATL transfers blocks*/
/*@}*/

/** @name ATA Passthrough(16) CDB CK_COND field values
 *  Definition values used in CK_COND field of ATA Passthroug(16) command CDB
 *  if CK_COND field is set 1, SATL retrun a copy of ATA Registe Information in sense data
 *  after command completion, either succesfully or with error. Otherwise returns only when command 
 *  is completed with error
 */
/*@{*/
#define RET_ATAREGINFO_ALWAYS           1
#define RET_ATAREGINFO_ONERROR              0
/*@}*/

/** @name ATA Passthrough(16) CDB Protocol values
 *  Definition values used in T_DIR field of ATA Passthroug(16) command CDB
 * If Transfer Direction(T_DIR) is set to 1, SATL transfers data from the ATA device to the Application Client.
 * If its is set to zero,trasfers from Application client to the ATA device.
 */
/*@{*/
/**/
#define APP_CLIENT_TO_DEV   0
#define DEV_TO_APP_CLIENT   1
/*@}*/

/******************************************************\
  Functions prototypes
  \******************************************************/
/* device discovery */
int32_t storage_devices_management_init(void);

/* pratitioning management */
int32_t storage_partitions_management_update( const XStoreDeviceInfo * devInfoElem);
#if defined (_STORAGE_LINUX)
uint32_t storage_calculate_disk_params(uint32_t partNum, const storageDiskInfo * diskInfo);
void storage_set_starting_hsc_params(struct partition_record * p, const storageDiskInfo * diskInfo, uint32_t sectorNumber);
void storage_set_ending_hsc_params(struct partition_record * p, const storageDiskInfo * diskInfo, uint32_t sectorNumber);
void storage_clear_partition(struct partition_record * p);
void storage_set_partition(int32_t newPartIndex, struct partition_record * p, uint32_t start, uint32_t stop, uint8_t sys, uint32_t offset, storageDiskInfo * diskInfo);
int32_t storage_disk_partitions_read(storageDiskInfo * diskInfo);
int32_t storage_read_extended_partitions(uint32_t partNum, storageDiskInfo * diskInfo);
int32_t storage_add_partition(const XStorePartitionInfo * newPart, int32_t newPartIndex, uint8_t defaultSys, storageDiskInfo * diskInfo);
int32_t storage_delete_partition(int32_t delPart, storageDiskInfo * diskInfo);
int32_t storage_new_partition(XStorePartitionInfo * newPart, storageDiskInfo * diskInfo);
uint32_t storage_rounded(const storageDiskInfo * diskInfo, uint32_t calcul, uint32_t start);
void storage_check_partition_boundaries(const storageDiskInfo * diskInfo, uint32_t * first, uint32_t * last);
int32_t storage_write_table(storageDiskInfo * diskInfo);
int32_t storage_get_extfs_type(char *dev_name);
#if defined (_STORAGE_LINUX_STB)
int32_t storage_drive_taskfile(const XStoreDeviceInfo * pXStoreDeviceInfo, const XStoreATADeviceCommand * pXStoreATADeviceCommand);
int32_t storage_scsi_passthrough(const XStoreDeviceInfo * pXStoreDeviceInfo, XStoreScsiDeviceCommand *pXStoreScsiDeviceCommand);
#endif
#endif

/* tools */
char * storage_tool_research(char * tool, char * extension, size_t globalToolSize);
__storage_int64_t storage_ull2ll_compliant(__storage_uint64_t num);

/* list management */
listXStoreDeviceInfo * listXStoreDeviceInfo_insert_start(listXStoreDeviceInfo * list, XStoreDeviceInfo * newElem);
listXStoreDeviceInfo * listXStoreDeviceInfo_insert_end(listXStoreDeviceInfo * list, XStoreDeviceInfo * newElem);
listXStoreDeviceInfo * listXStoreDeviceInfo_remove_elem(listXStoreDeviceInfo * list, const XStoreDeviceInfo * removeElem);
listXStoreDeviceInfo * listXStoreDeviceInfo_remove_first(listXStoreDeviceInfo * list);
uint32_t listXStoreDeviceInfo_getSize(listXStoreDeviceInfo * list);
void listXStoreDeviceInfo_delete(listXStoreDeviceInfo * list);
XStoreDeviceInfo * listXStoreDeviceInfo_findElemByNum(listXStoreDeviceInfo * list, uint32_t deviceNum);
XStoreDeviceInfo * listXStoreDeviceInfo_findElemByName(listXStoreDeviceInfo * list, DeviceName device);

listXStoreDeviceInfo * listXStorePartitonInfo_insert_end(listXStoreDeviceInfo * devList, const XStoreDeviceInfo * devElem, XStorePartitionInfo * newPartElem);
uint32_t listXStorePartitonInfo_getSize(listXStoreDeviceInfo * devList, const XStoreDeviceInfo * devElem);
XStorePartitionInfo * listXStorePartitionInfo_findElemByNum(listXStoreDeviceInfo * devList, const XStoreDeviceInfo * devElem, uint32_t partNum);
listXStoreDeviceInfo * listXStorePartitonInfo_delete(listXStoreDeviceInfo * devList, const XStoreDeviceInfo * devElem);

listXStorePartitionSessionId * listXStorePartitionSessionId_insert_elem(listXStorePartitionSessionId * sessionList, storageDiskInfo * newDiskInfoElem);
listXStorePartitionSessionId * listXStorePartitionSessionId_remove_elem(listXStorePartitionSessionId * sessionList, const storageDiskInfo * removeDiskInfoElem);
storageDiskInfo * listXStorePartitionSessionId_findElemByNum(listXStorePartitionSessionId * sessionList, XStorePartitionSessionId sessionId);
void listXStorePartitionSessionId_delete(listXStorePartitionSessionId * sessionList);
int32_t xstore_ReadWriteSector(const XStoreDeviceInfo * pXStoreDeviceInfo, const XStoreATADeviceCommand * pXStoreATADeviceCommand);



/* mutex */
pthread_mutex_t * storage_mutex_create(void);
int32_t storage_mutex_destroy(pthread_mutex_t * mutexId);
int32_t storage_mutex_lock(pthread_mutex_t * mutexId);
int32_t storage_mutex_unlock(pthread_mutex_t * mutexId);

/*Debug info*/
void Display_XStoreDeviceInfo(const XStoreDeviceInfo * XStoreDeviceInfo_disp);
void Display_XStorePartitionInfo(const XStorePartitionInfo * XStorePartitionInfo_disp);

#endif



