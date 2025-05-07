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

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intra-module includes */
#include "sqlite3.h"

#include "evo_sql_memcfg.h"

/*
    The minimum allocation size is capped at 2^12. Reasonable values for the minimum
    allocation size are 2^5 through 2^8
*/
#define MIN_ALLOCATION_SIZE (32)

/*
    Set an upper bound on the total amount of outstanding memory that the general-purpose
    memory allocator for SQLite will allow to be outstanding at one time.  On reachign this limit,
    SQL tries to free the memory cache to keep the usage below heap soft limit. In case SQLite
    is unable to free unused memory, it will still allow total outstanding memory to grow more
    that soft heap limit.

    Starting from SQLite version 3.7.3, the soft heap limit is enforced regardless of compiling
    with or without 'SQLITE_ENABLE_MEMORY_MANAGEMENT' option. With 'SQLITE_ENABLE_MEMORY_MANAGEMENT'option
    soft heap limit is enforced on every memory allocation. Without it, soft heap is enforced only when memory
    is allocated by page caceh. Please see http://sqlite.org/c3ref/soft_heap_limit64.html

    Setting the soft heap size to 70% of the toat heap size, instead of reaching the very end.
*/
#define SQLITE_SOFT_HEAP_MEMEORY_LIMIT (sqlite3_int64)(((unsigned int)((SQLITE_HEAPSIZE)*70))/100)

static void *heap_total_memory[SQLITE_HEAPSIZE/(size_t)sizeof(void*)];

void InitSQLMemory(void)
{
    int sqlite_status = SQLITE_ERROR;

    sqlite_status = sqlite3_config(SQLITE_CONFIG_HEAP, heap_total_memory,
                                   SQLITE_HEAPSIZE, MIN_ALLOCATION_SIZE);

    sqlite3_soft_heap_limit64(SQLITE_SOFT_HEAP_MEMEORY_LIMIT);

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "InitSQLMemory",
                    "sqlite_status 0x%x", sqlite_status));
}

