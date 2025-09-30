/*****************************************************************************
*  Copyright (c) 1995-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  More efficient substitute for core memory allocation API
*  File Name           :  bmalloc.c
*  Author              :  Steve Taylor
*  Originated          :  C Baudouin (DBMAN/smem.c)
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:26:56  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h> /* for memcpy */

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

#include "jsapi.h"
#include "frame.h"
#include "browser.h"

#include "api_ieng.h"
#include "api_cmm.h"

/*  For HTML memory statistics */
#ifdef MHDK_STBS
	#define OUTPUT_DEBUG_INFO	       (1)
	#define REPORT_WARNINGS		(1)
#endif


/* ******************************************************************************************

  Heap Globals

****************************************************************************************** */

#ifdef OUTPUT_DEBUG_INFO
#include <stdio.h>
static size_t dbg_bmemcount=0;
static size_t dbg_bmemalloc=0;
static size_t dbg_bmemhigh=0;
static size_t dbg_bmemlargest=0;
#endif /* OUTPUT_DEBUG_INFO */

/* ******************************************************************************************

  BROWSER "Heap" Wrapper

****************************************************************************************** */

void *BROWSER_malloc(size_t size)
{
	void *rc = APIMalloc( size );

#ifdef OUTPUT_DEBUG_INFO
	if ( rc != NULL )
	{
		size_t asize = APIMemsize( rc );

        dbg_bmemalloc+=asize;
        dbg_bmemcount++;

	    if (dbg_bmemhigh < dbg_bmemalloc)
		{
			dbg_bmemhigh = dbg_bmemalloc;
		}
		if (dbg_bmemlargest < asize )
		{
			dbg_bmemlargest=asize;
		}
	}
#endif /* OUTPUT_DEBUG_INFO */

#ifdef REPORT_WARNINGS
	if ( rc == NULL )
	{
		Browser_ReportWarning("Memory allocation failed, size (%d)\n", size );
	}
#endif /* REPORT_WARNINGS */

	return rc;
}

void BROWSER_free(void *memblock)
{
#ifdef OUTPUT_DEBUG_INFO
    dbg_bmemalloc-=APIMemsize( memblock );
    dbg_bmemcount--;
#endif /* OUTPUT_DEBUG_INFO */
	APIFree( memblock );
}

void *BROWSER_realloc(void *memblock, size_t new_size)
{
#ifdef OUTPUT_DEBUG_INFO
	size_t old_size = APIMemsize( memblock );
#endif

	void *rc = APIRealloc( memblock, new_size );

#ifdef OUTPUT_DEBUG_INFO
	if ( rc!=NULL )
	{
		size_t asize = APIMemsize( rc );
		dbg_bmemalloc-=old_size;
        dbg_bmemalloc+=asize;
	    if (dbg_bmemhigh < dbg_bmemalloc)
		{
			dbg_bmemhigh = dbg_bmemalloc;
		}
		if (dbg_bmemlargest < asize )
		{
			dbg_bmemlargest=asize;
		}
	}
#endif

#ifdef REPORT_WARNINGS
	if ( rc == NULL )
	{
		Browser_ReportWarning("Memory re-allocation failed\n" );
	}
#endif /* REPORT_WARNINGS */

	return rc;
}

#if defined(REPORT_WARNINGS) && defined(OUTPUT_DEBUG_INFO)

UBYTE *BROWSER_DumpBROWSERMemStats(void)
{
    static UBYTE szMemStats[100];
    sprintf((char *)szMemStats, "BROWSER    Mem Stats: Blocks=%8d Alloc=%8d High=%8d Largest=%8d\n", dbg_bmemcount, dbg_bmemalloc, dbg_bmemhigh, dbg_bmemlargest);
    return(szMemStats);
}

#endif
#ifdef OUTPUT_DEBUG_INFO
/*****************************************************************************
 * Names:       BROWSER_getMemCount
 *              BROWSER_getMemAlloc
 *              BROWSER_getMemHigh
 *              BROWSER_getMemLargest
 *
 * Description: Getter functions for memory statistics
 *
 * Parameters:  None
 *
 * Returns:     size_t - The requested statistic
 *
 ****************************************************************************/

size_t BROWSER_getMemCount(void)
{
    return dbg_bmemcount;
}

size_t BROWSER_getMemAlloc(void)
{
    return dbg_bmemalloc;
}

size_t BROWSER_getMemHigh(void)
{
    return dbg_bmemhigh;
}

size_t BROWSER_getMemLargest(void)
{
    return dbg_bmemlargest;
}

#endif /* OUTPUT_DEBUG_INFO */

/* ******************************************************************************************

  E N D   O F   S O U R C E

****************************************************************************************** */
