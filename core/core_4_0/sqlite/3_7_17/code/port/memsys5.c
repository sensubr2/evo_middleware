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
 *       Author       : Satish ambati
 *       Created      : 09/29/2015 06:51:02 PM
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

#define MIN_ALLOCATION_SIZE (32) /* The minimum allocation size is capped at 2^12. Reasonable values for the minimum allocation size are 2^5 through 2^8 */

static void *heap_total_memory[SQLITE_HEAPSIZE / (size_t)sizeof(void*)];

void InitSQLMemory(void)
{
    int sqlite_status = SQLITE_ERROR;

    sqlite_status = sqlite3_config(SQLITE_CONFIG_HEAP, heap_total_memory,
                                   SQLITE_HEAPSIZE, MIN_ALLOCATION_SIZE);

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "InitSQLMemory",
                    "sqlite_status 0x%x", sqlite_status));
}

