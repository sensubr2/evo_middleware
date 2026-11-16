/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.5
*  Task/Module Name    : CDB
*  File Name           : cdbconfig.h
*  Author              : Karthick R
*  Creation Date       :
*
*  Description         : Compile time Configuration parameters to CDB
*
******************************************************************************/

#ifndef CDB_CONFIG_INCLUDED
#define CDB_CONFIG_INCLUDED

/*!!!!! CAUTION !!!!!
CORE_EITSC_DATABASE_VERSION has to be incremented if change is done in the schema.
Reason: If there is software update with schema change, after box reboot box cannot load Eit data
from flash to Inmemory, as the schema in stored files and InMemory would be different*/
#define CORE_EITSC_DATABASE_VERSION             (6)

#define CDB_MAX_SERVICE_NAME_LENGTH             (MAX_DVB_STRING_LENGTH)

/* Maximum number of services can be stored in DB */
#ifndef CDB_MAX_NUM_SERVICES
#define CDB_MAX_NUM_SERVICES                    (NUM_OF_EIT_SC_SUB_TABLES / 2)
#endif /* !CDB_MAX_NUM_SERVICES */

/* cdb threshold free memory */
#ifdef CDB_THRESHOLD_FREE_MEMORY
#define THRESHOLD_FREE_MEMORY                    (CDB_THRESHOLD_FREE_MEMORY)
#endif /* CDB_THRESHOLD_FREE_MEMORY */

#ifndef CDB_DB_FILE_NAME_MAX_LENGTH
/* File name max length */
#define CDB_DB_FILE_NAME_MAX_LENGTH             (31 + FS_NAME_LENGTH_MAX )  /* FS_NAME_LENGTH_MAX is filesystem identifier 'bfs://' */
                                                                            /* Not including NULL TERMINATOR */
#endif /* !CDB_DB_FILE_NAME_MAX_LENGTH */

#ifdef CDB_ENABLE_TMPFS_MOUNT
#define CDB_DB_FILE_SYSTEM_PATH_LENGTH		255

#define CDB_MAX_MOUNT_OPTION_LENGTH  (32)                           /* Maximum length of each option to mount system call*/

#define CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT		1

typedef struct _CDB_STORAGE_INFO_CONFIG
{
    ULONG max_mem_size;                 /* To store the maximum memory size which can be used in bytes*/
    UBYTE mem_size[CDB_MAX_MOUNT_OPTION_LENGTH];                 /* To store the size */
    UBYTE path_name[CDB_DB_FILE_SYSTEM_PATH_LENGTH];            /* To store the path */
} CDB_STORAGE_INFO_CONFIG;

typedef struct _CDB_EIT_INFO_CONFIG
{
    ULONG max_cache_events_to_commit;
    LONG db_page_cache_size;
} CDB_EIT_INFO_CONFIG;

#endif /* CDB_ENABLE_TMPFS_MOUNT */

#ifdef ENABLE_SARFT_SUPPORT
#define CDB_DB_FILE_SYSTEM_IDENTIFIER           "unix://"
#else
#ifdef CDB_ENABLE_TMPFS
#ifdef CDB_ENABLE_TMPFS_MOUNT
#define CDB_DB_FILE_SYSTEM_PATH                 g_cdb_storage_info.path_name
#else
#define CDB_DB_FILE_SYSTEM_PATH                 "/mnt/tmp/"
#endif /* CDB_ENABLE_TMPFS_MOUNT */
#define CDB_DB_FILE_SYSTEM_IDENTIFIER           "unix://"
#else
#define CDB_DB_FILE_SYSTEM_PATH                 ""
#define CDB_DB_FILE_SYSTEM_IDENTIFIER           FS_BFS_NAME
#endif /* CDB_ENABLE_TMPFS */
#endif /* ENABLE_SARFT_SUPPORT */


#ifndef CDB_EI_MAX_NUMBER_OF_DAYS
/* Maximum no of days ei to be stored in DB */
#define CDB_EI_MAX_NUMBER_OF_DAYS               (7)
#endif /* !CDB_EI_MAX_NUMBER_OF_DAYS */

#ifndef CDB_MAX_DAYS_OF_EIT_STORAGE
/* Maximum no of days ei to be stored in FLASH */
#define CDB_MAX_DAYS_OF_EIT_STORAGE             (14)    /* Maximum days of event info can be stored in flash */
#endif /* !CDB_MAX_DAYS_OF_EIT_STORAGE */


#ifndef CDB_MINIMUM_MEMORY_TO_BE_RECOVERED
/* Minimum amount of memory to be recovered. Minimum of 64 events of size 512 bytes can be stored after one trial of memory recovery */
#define CDB_MINIMUM_MEMORY_TO_BE_RECOVERED      (32 * 1024) /* 32KB minimum memory limit. */
#endif /* !CDB_MINIMUM_MEMORY_TO_BE_RECOVERED */

#ifndef CDB_MAX_COLUMNS_PER_TABLE
/* maximum no of colomns among the tables */
#define CDB_MAX_COLUMNS_PER_TABLE               (50)
#endif /* !CDB_MAX_COLUMNS_PER_TABLE */

#ifndef CDB_FILE_CACHE_SIZE
/* CDB deals with BFS and FFS currently. For bulk file operations CDB allocates buffers. This is the size of one such buffer */
#define CDB_FILE_CACHE_SIZE                 (64 * 1024)
#endif /* !CDB_FILE_CACHE_SIZE */

/* MAX_DVB_EXTENDED_EVENT_INFO_LENGTH is used in eitsc.h. Reusing the same in CDB. */
#ifdef MAX_DVB_EXTENDED_EVENT_INFO_LENGTH
#define CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH  (MAX_DVB_EXTENDED_EVENT_INFO_LENGTH)
#else
#define CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH  (1024)
#endif /* CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH */


/*
 * Sample calculation for 7 days of EI.
 * BFS has 4 KB sector size. for 7 files it is 28 KB.
 * To do vacuum/ to drop synopsis one more file is created.
 * So by theory 32 KB of BFS over head is required. 2 extra sectors are added for safety.
 */
#define CDB_BFS_BLOCK_OVERHEAD                  ((CDB_EI_MAX_NUMBER_OF_DAYS + 1 + 2)*(BFS_SECTOR_SIZE_PARTITION_A))


#endif /* !CDB_CONFIG_INCLUDED */

