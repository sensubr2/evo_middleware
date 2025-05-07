/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

*********************************************************************/

#ifndef __DBENGINE_CONF_H__
#define __DBENGINE_CONF_H__

#define MAX_RETRY_SCHEMA_CHANGED                  (3U)
#define DBENGINE_MAX_POOL_NAME_LENGTH             (63U)
#define DUMP_PATH_LENGTH                          (63U)
#define DBE_JOURNAL_MODE_LENGTH                   (25U)
#define VFS_STR_LEN                               (15U)
#define SQL_MAX_POOL_NAME_LEN                     (15U)
#define MAX_NUMBER_OF_POOLS                       (20U)

#define DBENGINE_CONFIG_FILENAME                  "dbengine.cfg"
#define DBENGINE_SRV_DIAG_SEGMENT_NAME            "DBENGINE_SRV"

#define DBENGINE_MEMMAN_CONFIG_FILE_SECTION_NAME  "DBENGINE_MEMMAN_CONFIGURATION"

#define DBENGINE_MEMMAN_POOL_NAME                 "DBENGINE_POOL_NAME"
#define DBENGINE_MEMMAN_POOL_SIZE                 "DBENGINE_POOL_SIZE"
#define DBENGINE_MEMMAN_POOL_FLAG                 "DBENGINE_POOL_FLAG"

#define DBENGINE_SQL_POOL_NAME                    "DBENGINE_SQL_POOL_NAME"
#define DBENGINE_SQL_POOL_SIZE                    "DBENGINE_SQL_POOL_SIZE"
#define DBENGINE_SQL_GENERAL_CHUNK_SIZE           "DBENGINE_SQL_GENERAL_CHUNK_SIZE"
#define DBENGINE_SQL_PAGE_CHUNK_SIZE              "DBENGINE_SQL_PAGE_CHUNK_SIZE"
#define DBENGINE_SQL_SCRATCH_CHUNK_SIZE           "DBENGINE_SQL_SCRATCH_CHUNK_SIZE"
#define DBENGINE_SQL_POOL_FLAGS                   "DBENGINE_SQL_POOL_FLAGS"

#define DBENGINE_SQL_LARGE_CHUNK_POOL_SIZE        "DBENGINE_SQL_LARGE_CHUNK_POOL_SIZE"
#define DBENGINE_SQL_LARGE_CHUNK_POOL_NAME        "DBENGINE_SQL_LARGE_CHUNK_POOL_NAME"
#define DBENGINE_SQL_LARGE_CHUNK_POOL_FLAGS       "DBENGINE_SQL_LARGE_CHUNK_POOL_FLAGS"

#define DBENGINE_MISC                             "DBENGINE_MISC"
#define ENABLE_STATS                              "ENABLE_STATS"
#define ENABLE_MONITORING                         "ENABLE_MONITORING"
#define ENABLE_SOFT_MEM_LIMIT                     "ENABLE_SOFT_MEM_LIMIT"
#define ENABLE_MEM_MAP_DUMP                       "ENABLE_MEM_MAP_DUMP"
#define DUMP_DELAY                                "DUMP_DELAY"
#define VFS                                       "VFS"
#define DBENGINE_POOLS_BANK                       "DBENGINE_POOLS_BANK"
#define SQL_POOLS_BANK_NAME                       "SQL_POOLS_BANK_NAME"
#define SQL_POOLS_BANK_FLAGS                      "SQL_POOLS_BANK_FLAGS"
#define N_POOLS                                   "N_POOLS"
#define DUMP_DIR                                  "DUMP_DIR"
#define DBENGINE_JOURNAL                          "DBENGINE_JOURNAL"
#define DBENGINE_JOURNAL_MODE                     "DBENGINE_JOURNAL_MODE" 

#define DBE_SYSTEMCOMMON_CONFIG_FILENAME 		  "systemcommon.cfg"
#define DBE_SYSTEMCOMMON_CONFIG_FILE_SECTION_NAME  "MAX_BOOKING"
#define DBE_MAX_BOOKINGS                           "MAX_NUMBER_OF_BOOKINGS"

								
typedef struct DBENGINE_Conf_t {
    uint32_t  bWantStats;
    uint32_t  bWantMonitoring;
	uint32_t  bWantSoftLimit;
    uint32_t  delay; /* in seconds */
    char      vfs[VFS_STR_LEN + 1U];
    char      mainPoolName[DBENGINE_MAX_POOL_NAME_LENGTH];
    uint32_t  mainPoolFlags;
    uint32_t mainPoolSize;
    char      sqlPoolName[SQL_MAX_POOL_NAME_LEN + 1U];
    uint32_t  sqlPoolFlags;
    uint32_t  sqlPoolSize;
    uint32_t  sqlGeneralChunkSize;
    uint32_t  sqlPageChunkSize;
    uint32_t  sqlScratchChunkSize;
	char      sqlLargeChunkPoolName[SQL_MAX_POOL_NAME_LEN + 1U];
	uint32_t  sqlLargeChunkPoolSize;
	uint32_t  sqlLargeChunkPoolFlags;
	uint32_t  bWantMemMapDump;
	char      dumpDir[DUMP_PATH_LENGTH + 1U];
	char      DbenginejournalMode[DBE_JOURNAL_MODE_LENGTH];
#if (DBENGINE_USE_MEMOTHER_MEM3) || (DBENGINE_USE_MEMOTHER_MEM5)
	uint32_t  n_pools;
	uint32_t  pSlotSize[MAX_NUMBER_OF_POOLS];
	uint32_t  pNSlots[MAX_NUMBER_OF_POOLS];
#endif
}DBENGINE_Conf_t;

#endif /* __DBENGINE_CONF_H__ */

