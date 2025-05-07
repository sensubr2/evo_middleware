/*****************************************************************************
*  Copyright (c) 1996  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Compacting Memory Manager
*  File Name           : cmm_int.h
*  Author              : Nick Howroyd
*  Originated          :
*
*  Description         :Internal CMM header file.
*                      :See Tech Pubs 1134
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   vimaladhithank  $$Date:   Apr 20 2007 13:46:22  $
*
******************************************************************************/

#ifndef MEM_MAN_INT_HEADER_INC
#define MEM_MAN_INT_HEADER_INC

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "api_cmm.h"
#include "dbconfig.h"
#include "cmi_cmm.h"

#ifdef MEMORY_LEAK_ANALYSIS
#define FILE_NAME_LENGTH 6                      /*Holds the number of characters to be stored of file name*/
#endif

#ifdef _DEBUG
/* Define this for improved error reporting - but slower execution time */
/*#define CMM_TRACE_ASSERT*/
/*#define CMM_STATS_OUT_USED */
/*#define STAT_DETAIL  4 */
#endif

/*CMM General definitions*/
#define MIN_HEAP_SIZE       (32)                /* min size of CMM's heap (KBytes)*/

/* Clear the content of active_files_list in RAM. Because a new list going to be build in ffs_ParseVolume() */
#ifdef FFS_READ_CACHE_ENABLE
#define FFS_READ_CHACHE_SIZE    (5)
#else
#define FFS_READ_CHACHE_SIZE    (0)
#endif/*FFS_READ_CACHE_ENABLE*/

/* if OFS_MAX_CACHE_SIZE is changed then we need to change OFS_MAX_CACHE_CAPACITY also */
#if !defined(OFS_MAX_CACHE_SIZE)
#if defined(DEBUG) || defined(STB_MINIMAL_RAM_USAGE)
#define OFS_MAX_CACHE_SIZE  (130)
#elif defined(SKYLIFE_HEAP_INCREASE)
#define OFS_MAX_CACHE_SIZE  (2418)
#else
#define OFS_MAX_CACHE_SIZE  (370)
#endif
#endif

/* NOTE: TTXT_MAX_PAGES_TO_CACHE is multiplied by 2 below since single page requires 2K of memory to store it in cache */
/* specify the teletext cache size */
#ifdef ENABLE_STB_TTXT_SUPPORT
#if !defined(TTXT_MAX_PAGES_TO_CACHE)
#define TTXT_MAX_PAGES_TO_CACHE  (TTXT_DEFAULT_MAX_PAGES_TO_CACHE)
#endif
/* TTXT_MAG_HEAP_SIZE represents memory needed for teletext mini caching of about 55 pages
   and for rendering bitmap OSD. This size will be around 430K and rounded off to 450K */
#define TTXT_MAG_HEAP_SIZE          (450)
#else
#if !defined(TTXT_MAX_PAGES_TO_CACHE)
#define TTXT_MAX_PAGES_TO_CACHE  (0)
#endif
#define TTXT_MAG_HEAP_SIZE          (0)
#endif

#define FONTS_SIZE          (0)
#define TWOFIVESIXPNG_SIZE  (64)
#ifdef _DEBUG
#define HEAP_EXTRA          (9)
#elif defined (XTREAMPLAY)
#define HEAP_EXTRA          (1152) /*As per Xtreamplay Requirements*/
#else
#define HEAP_EXTRA          (128)
#endif

#ifdef ENABLE_ATSC_SUPPORT
#define ON_DATABASE_RW_BUFFER   (20) /*20 KB*/
#else
#define ON_DATABASE_RW_BUFFER   (0)
#endif

#ifdef  SERIES_LINK
#define SEMS_HEAP          (10)
#define CRID_HEAP          (5)
#else
#define SEMS_HEAP          (0)
#define CRID_HEAP          (0)
#endif

#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
#define PLAYER_XML_MEMORY_POOL_SIZE (20)
#else
#define PLAYER_XML_MEMORY_POOL_SIZE (0)
#endif


/*CQ1256712: MRDVR WP1.5, STB acting as Control Point (Values to be optimized)*/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2))
/*CQ01485220: [IN] DBS MRDVR Phase1.5 - Enable 8 MRDVR and 4 Mediashare servers - Core Changes*/
#define NAVIGATOR_INTERNAL_MEM_SIZE     (256)
#else
#define NAVIGATOR_INTERNAL_MEM_SIZE     (0)
#endif


#ifdef ENABLE_CONTENT_STREAMING
/*
 * Memory to store the transcoder profile configuration.
 * Default is allocated for a maximum of 8 profiles.
 */

#ifndef TRANSCODER_PROFILES_MEM_SIZE
#define TRANSCODER_PROFILES_MEM_SIZE		(2)
#endif /* !TRANSCODER_PROFILES_MEM_SIZE */

#else /*of defined(ENABLE_CONTENT_STREAMING) */
#undef TRANSCODER_PROFILES_MEM_SIZE
#define TRANSCODER_PROFILES_MEM_SIZE        (0)
#endif /* defined(ENABLE_CONTENT_STREAMING)  */


/* EIT_MAX_CMM_MEM_USAGE from dbconfig.h */
#define HEAP_SIZE       (MIN_HEAP_SIZE + FONTS_SIZE + TWOFIVESIXPNG_SIZE + OFS_MAX_CACHE_SIZE + EIT_MAX_CMM_MEM_USAGE + (TTXT_MAX_PAGES_TO_CACHE*2) + SEMS_HEAP + CRID_HEAP + HEAP_EXTRA + \
                        TTXT_MAG_HEAP_SIZE + FFS_READ_CHACHE_SIZE + ON_DATABASE_RW_BUFFER + PLAYER_XML_MEMORY_POOL_SIZE + NAVIGATOR_INTERNAL_MEM_SIZE + TRANSCODER_PROFILES_MEM_SIZE)

#define MAX_DISCARD             (15)              /*max discard level*/
#define MAX_LOCK_COUNT          (15)              /*max lock count*/
#define SENTINEL_ID             (0)               /*id given to sentinel*/
#define BACKGROUND_ID           (61)              /*id of task performing background compaction*/
#define NO_OF_TASKS             (256)              /*no of tasks in OS (same as OS_MAX_TASKS)*/
#define BLOCK_LOG_SIZE          (sizeof(BLOCK_LOG)) /*size of block_log structure MUST BE EVEN FOR WORD ALIGNMENT*/
#define TAG_SIZE                (sizeof(MEMORY_TAG))/*size of block tag MUST BE EVEN FOR WORD ALIGNMENT*/
#define CMM_SLEEP_TICKS         (100)             /*Sleep tick count between successive Compact/ StatOut calls*/
#define END_OF_LIST             (0)               /*End of linked list value for BLOCK_LOG above and below pointers*/
#define FRAGMENTATION_THRESHOLD (8)               /*Degree of fragmentation CMM attempts to maintian (1-10)('10' would be best case)*/
#define MAX_FAST_COMPACT_COUNT  (5)               /*Number of permitted fast compactions before slow full compaction forced*/
#define DISCARDED_OFFSET        (0xffff)          /*special ptr given to above and below fields of discarded block log structure*/
#define NO_OF_MODULES           (4)  /*To maintain module wise usage*/
/*Word alignment*/
#ifdef ENABLE_LP64_SUPPORT
#define WORD_MODULUS    (sizeof(uintptr_t))
#else
#define WORD_MODULUS    (sizeof(int))
#endif
/*Statistical detail level definition (see 'stats.c') */
#ifdef _DEBUG

#if defined(CMM_STATS_DETAIL_ZERO)      /*CMM_STATS_DETAIL_xxxx from BM Core 2 Options*/
#define STAT_DETAIL     (0)
#elif defined(CMM_STATS_DETAIL_ONE)
#define STAT_DETAIL     (1)
#elif defined(CMM_STATS_DETAIL_TWO)
#define STAT_DETAIL     (2)
#elif defined(CMM_STATS_DETAIL_THREE)
#define STAT_DETAIL     (3)
#elif defined(CMM_STATS_DETAIL_FOUR)
#define STAT_DETAIL     (4)
#elif defined(CMM_STATS_DETAIL_FIVE)
#define STAT_DETAIL     (5)
#elif defined(CMM_STATS_DETAIL_SIX)
#define STAT_DETAIL     (6)
#elif defined(CMM_STATS_DETAIL_SEVEN)
#define STAT_DETAIL     (7)
#elif defined(CMM_STATS_DETAIL_EIGHT)
#define STAT_DETAIL     (8)
#else
#define STAT_DETAIL     (8)
#endif

#else
#define STAT_DETAIL     (0)                 /*RELEASE (DO NOT CHANGE FROM 0)*/
#endif

/*Number of memory overflow detection bytes*/
#if defined(CMM_HEADER_SIZE_ZERO)           /*CMM_HEADER_SIZE_xxxx from BM Core 2 Options*/
#define HEADER_SIZE                     (0)/*No overflow detection bytes*/
#elif defined(CMM_HEADER_SIZE_EIGHT)
#define HEADER_SIZE                   (8)/*8 bytes of overflow detection*/
#else
#define HEADER_SIZE                   (4)/*4 bytes of overflow detection*/
#endif

/*Further debugging definitions*/
#define FOOTER_SIZE       (HEADER_SIZE) /*size of over-run footer area*/
#define HEADER_SET        (41)          /*set value of header over-run area (253 same as MSDevStd malloc)*/
#define FOOTER_SET        (40)          /*set value of footer over-run area (253 same as MSDevStd malloc)*/
#define INIT_SET          (42)          /*set value for initial contents of block (205 same as MSDevStd malloc)*/
#define RELEASE_SET       (43)          /*set value for block after release (221 same as MSDevStd free)*/
#define DISCARD_SET       (44)          /*set value for block after it has been discarded*/
#define COMPACT_SET       (45)          /*set value for block which has been moved to a new place*/
#define DESTROY_LOG_SET   (00)          /*set value to indicate the destruction of a block log*/

/*Stat collect definitions*/
#define STAT_REQUEST      (1)                   /*a request occured*/
#define STAT_RELEASE      (2)                   /*a release occured*/
#define STAT_LOCK         (3)                   /*a lock occured*/
#define STAT_UNLOCK       (4)                   /*an unlock occured*/
#define STAT_OWNER        (5)                   /*an ownership change occured*/

/*Event code definitions*/
#define COMPST            (6)                   /*compaction started*/
#define COMPENDER         (7)                   /*compaction ended unsuccessfully*/
#define COMPENDOK         (8)                   /*compaction ended successfully*/
#define DISCST            (9)                   /*discarding started*/
#define DISCENDOK         (10)              /*discarding ended successfully*/
#define DISCENDER         (11)              /*discarding ended unsuccessfully*/
#define REQER             (12)              /*request error*/
#define TAGER             (13)              /*bad tag passed*/
#define DISCRER           (14)              /*discard range error*/
#define OVFLER            (15)              /*overflow error*/
#define UNFLER            (16)              /*underflow error*/
#define OWNERER           (17)              /*ownership violation*/
#define LCRER             (18)              /*lock count range error*/

/*Masks to extract block data (used in GET, SET macros)*/
#define STATE_MASK        (0xC0)                /*Bit mask for get/set of block state*/
#define OWNER_MASK        (0x3F)                /*Bit mask for get/set of block owner*/
#define DISCARD_MASK      (0xF0)                /*Bit mask for get/set of discard level*/
#define LOCK_COUNT_MASK   (0x0F)                /*Bit mask for get/set of lock count*/

/*Macros for calculating linked list offsets
 NOTE: (offsets now used instead of absolute ptrs to lower BLOCK_LOG_SIZE)*/
#define TAG_ABOVE(tag)      (end_of_list_ptr + (tag)->above)
#define TAG_BELOW(tag)      (end_of_list_ptr + (tag)->below)
#define GET_OFFSET(tag)     (USHORT)((tag) - end_of_list_ptr)

/* Macros for calculating linked list offsets in partition */
#define TAG_ABOVE_IN_PARTITION(p_head, tag) ((p_head)->end_of_list_ptr + (tag)->above)
#define TAG_BELOW_IN_PARTITION(p_head, tag) ((p_head)->end_of_list_ptr + (tag)->below)
#define GET_OFFSET_IN_PARTITION(p_head, tag)     (USHORT)((tag) - (p_head)->end_of_list_ptr)

/*Macros for packing/unpacking block data*/
#define GET_OWNER(tag)          (((tag)->state_owner) & OWNER_MASK)
#ifdef CMI_MEMORY_USAGE_STAT_ENABLE
#define SET_OWNER(tag,data)     ((tag)->state_owner = (UBYTE)(((tag)->state_owner) & ~OWNER_MASK) | data); ((tag)->owner_task_id = (UBYTE)data);
#define GET_OWNER_ID(tag, out)  (out = ((tag)->owner_task_id))
#else
#define SET_OWNER(tag,data)     ((tag)->state_owner = (UBYTE)(((tag)->state_owner) & ~OWNER_MASK) | data);
#define GET_OWNER_ID(tag, out)  /* Do Nothing */
#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */
#define GET_STATE(tag)          (((tag)->state_owner) & STATE_MASK)
#define SET_STATE(tag,data)     ((tag)->state_owner = (UBYTE)(((tag)->state_owner) & ~STATE_MASK) | data)
#define GET_DISCARD(tag)        ((((tag)->discard_lockcount) & DISCARD_MASK)>>4)
#define SET_DISCARD(tag,data)   ((tag)->discard_lockcount = (UBYTE)(((tag)->discard_lockcount) & ~DISCARD_MASK) | (data<<4))
#define GET_LOCK_COUNT(tag)     (((tag)->discard_lockcount) & LOCK_COUNT_MASK)
#define SET_LOCK_COUNT(tag,data)((tag)->discard_lockcount = (UBYTE)(((tag)->discard_lockcount) & ~LOCK_COUNT_MASK) | data)

/*BLOCK_LOG structure*/
typedef struct block_log
{
    void *ptr;                   /*pointer to current position of memory block*/
    size_t size;                 /*size of memory block*/
    USHORT above;                /*offset to prior structure in linked list*/
    USHORT below;                /*offset to next structure in linked list*/
    UBYTE discard_lockcount;     /*discard and lock_count data*/
    UBYTE state_owner;           /*state and owner data*/
    MEMORY_MODULE module_owner;  /*To calculate module wise usage*/
#ifdef MEMORY_LEAK_ANALYSIS
    UBYTE  file_name[FILE_NAME_LENGTH];   /*get the file name(store only first n(or whatever is defined as FILE_NM)
                                 character of the file name)*/
    USHORT line_no ;             /*get the line number*/
    ULONG time_stamp;            /*time stamp*/
#endif
#ifdef CMI_MEMORY_USAGE_STAT_ENABLE
    UBYTE owner_task_id;         /* owner task ID */
#endif /* CMI_MEMORY_USAGE_STAT_ENABLE */
}BLOCK_LOG;



/*CMM internal function prototypes*/

/*see "init.c"*/
ULONG GetMemMgrRamSize(void);
/*see "init.c"*/
size_t GetUnfragSize(void);
/*see "init.c"*/
size_t GetHoleSize(BLOCK_LOG *above_hole);
/*see "compact.c"*/
BOOLEAN Compact(size_t request_size, BLOCK_LOG **p_hole_start);
/*see "compact.c"*/
void BackgroundCompact(void);
/*see "discard.c"*/
BOOLEAN Discard(size_t size, UBYTE discard);
/*see "stats.c"*/
#if STAT_DETAIL > 0
void StatCollect(UBYTE event_code, BLOCK_LOG *tag);
#else
#define StatCollect(event_code, tag)
#endif
/*see "init.c"*/
void Initialise(void);
/*see "stats.c"*/
void OutputStats(void);
/*see "stats.c"*/
void OutputEvent(UBYTE event_code, unsigned int data_a, unsigned int data_b);
/*see "cmmtask.c*/
void CMMTask(void *pdata);
/*see 'stats.c'*/
#ifdef _DEBUG
#ifdef CMM_TRACE_ASSERT
void CMMAssert(BOOLEAN state, UBYTE event_code, unsigned int data_a, unsigned int data_b);
#else
#define CMMAssert(state, event_code, data_a, data_b) assert(state)
#endif /* CMM_TRACE_ASSERT */
#endif

/*Define global variables*/
#undef GLOBAL
#ifdef INCLUDE_MEMMAN_GLOBALS
#define GLOBAL
#else
#define GLOBAL extern
#endif
GLOBAL UBYTE *p_heap_start;
GLOBAL BLOCK_LOG *end_of_list_ptr;
GLOBAL BLOCK_LOG *p_top_log;
GLOBAL UBYTE *p_heap_end;
GLOBAL size_t discard_size[MAX_DISCARD+2];
GLOBAL size_t total_free_memory;
GLOBAL BLOCK_LOG *first_link;
GLOBAL BLOCK_LOG *last_link;
GLOBAL BLOCK_LOG *last_used_link;
GLOBAL OS_EVENT *p_CMM_event;
GLOBAL ULONG module_memory_usage[NO_OF_MODULES];

#endif /*(MEM_MAN_INT_HEADER_INC)*/


