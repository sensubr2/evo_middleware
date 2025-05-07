/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : SQlite configuration
 *       File Name    : evo_sql_memcfg.h
 *       Author       : Shrinivas Kamath,
 *       Created      : 08/25/2015 06:51:02 PM
 *       Originated   :
 *       Description  : sqlite memory configuration
 *
 ******************************************************************************/
#ifndef __EVO_SQL_MEMCFG_H__
#define __EVO_SQL_MEMCFG_H__

 /*
   If there are changes to the values of SQLITE_HEAPSIZE, the Legacy
   Interactive Team must be notified, as the simulator depends on
   these.
  */
 /* This is the size of the heap, in BYTES */

 /* CQ 1495034 SQLITE heap size define feature wise , any new feature that uses SQLITE
   has to define the SQLITE heap size required for that feature */

#ifndef CDB_MAX_MEMORY_ALLOCATED
#define CDB_MAX_MEMORY_ALLOCATED 0
#endif

#ifndef PCDB_MAX_MEMORY_ALLOCATED
#define PCDB_MAX_MEMORY_ALLOCATED 0
#endif

#ifdef CDB_USED
#ifndef CDB_INTERNAL_MEMORY
#define CDB_INTERNAL_MEMORY                 (768*1024) /* 768KB */
#endif
#else
#define CDB_INTERNAL_MEMORY                 (0)
#endif

 /* CQ 1495034 - Retained default which was defined earlier can be optimized on calculating
    the actual usage */
#ifdef REMOTE_PANORAMA
#define PANAROMA_SQLITE_MEMORY              (768*1024)
#else
#define PANAROMA_SQLITE_MEMORY              (0)
#endif

#ifdef ENABLE_MDM_THUMBNAIL_SUPPORT
#ifndef MDM_THUMBNAIL_SQLITE_MEMORY
#define MDM_THUMBNAIL_SQLITE_MEMORY         (700 *1024)
#endif
#else
#define MDM_THUMBNAIL_SQLITE_MEMORY         (0)
#endif

#ifdef ENABLE_MDM_CHANNELLOGO_SUPPORT
#define MDM_CHANNELLOGO_SQLITE_MEMORY       (200 *1024)
#else
#define MDM_CHANNELLOGO_SQLITE_MEMORY       (0)
#endif

#ifdef ENABLE_MHSI_SUPPORT
#ifndef MHSI_SQLITE_MEMORY
#define MHSI_SQLITE_MEMORY                  (768*1024)
#endif
#else
#define MHSI_SQLITE_MEMORY                  (0)
#endif

#ifdef ENABLE_ATSC_SUPPORT
#define ATSC_SQLITE_MEMORY                  (150*1024)
#else
#define ATSC_SQLITE_MEMORY                  (0)
#endif

 /* CQ 1707650 */
 /* Memory calculated assuming maximum 5000 rows in the database and with
    max of 10 objects queried in a single query */
#ifdef ENABLE_METADATA_AGGREGATOR
#ifndef METADATA_AGGR_MAX_SQLITE_MEM
#define METADATA_AGGR_MAX_SQLITE_MEM            (500 * 1024)
#endif
#else
#define METADATA_AGGR_MAX_SQLITE_MEM            (0)
#endif /* ENABLE_METADATA_AGGREGATOR */

#ifdef ENABLE_EMD_SUPPORT
#ifndef EMD_MAX_SQLITE_MEMORY
#define EMD_MAX_SQLITE_MEMORY                   (5*1024*1024)
#ifndef EMD_COLLAPSE_QUERY_SQLITE_MEMORY
/* 300KB for Nested query with Sort properties (currently 5): for 1000 Records each result needs 300Bytes */
#define EMD_COLLAPSE_QUERY_SQLITE_MEMORY        (300 * 1024)
#endif
#endif
#else
#define EMD_COLLAPSE_QUERY_SQLITE_MEMORY                (0)
#define EMD_MAX_SQLITE_MEMORY                   (0)
#endif /* ENABLE_EMD_SUPPORT */

#ifndef EMD_COLLAPSE_QUERY_SQLITE_MEMORY
#define EMD_COLLAPSE_QUERY_SQLITE_MEMORY        (0)
#endif

/* BEGIN_IRIS_SQLITE  */
/* PURPOSE: Add memory for IRIS_SDK sqlite usage */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_CLIENT)
#ifndef DAI_SDK_SQLITE_MEMORY
#define DAI_SDK_SQLITE_MEMORY                 (512*1024) /* 512KB */
#endif
#else
#define DAI_SDK_SQLITE_MEMORY                 (0)
#endif
/* END_IRIS_SQLITE  */

 /* ULive02395113: This is an optional SQLite page cache size definition for VOD DB view.
 Each SQLite page size is 1KB. so memory required is (page_cache_size * 1024).
 Projects can configure this value from defines.mk */
#ifndef DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE
#define DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE                   (0)	/* Default value */
#endif /* DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE */

/* CQ 1495034 */
/* BEGIN_IRIS_SQLITE  */
/* PURPOSE: Add memory for IRIS_SDK sqlite usage */
#define SQLITE_HEAPSIZE ( CDB_MAX_MEMORY_ALLOCATED + CDB_INTERNAL_MEMORY + \
                           PCDB_MAX_MEMORY_ALLOCATED + PANAROMA_SQLITE_MEMORY + \
                           MDM_THUMBNAIL_SQLITE_MEMORY + MHSI_SQLITE_MEMORY + \
                           ATSC_SQLITE_MEMORY + MDM_CHANNELLOGO_SQLITE_MEMORY + \
                           METADATA_AGGR_MAX_SQLITE_MEM + EMD_MAX_SQLITE_MEMORY + \
                           (DP_MAX_VOD_DB_SQLITE_PAGE_CACHE_SIZE * 1024) + EMD_COLLAPSE_QUERY_SQLITE_MEMORY + DAI_SDK_SQLITE_MEMORY)
/* END_IRIS_SQLITE  */

void InitSQLMemory(void);

#endif /* __EVO_SQL_MEMCFG_H__ */
