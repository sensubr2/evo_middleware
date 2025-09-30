/*****************************************************************************
*  Copyright (c) 1995-2000  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  STB MEMORY ALLOCATION
*  File Name           :  smalloc.c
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
*  $Revision:   1.41  $$Author:   gibsonw  $$Date:   Aug 15 2003 16:43:42  $
*
******************************************************************************/

#include "jsstddef.h"	/* JamesW, 7/1/99, for JS_debug_print */
#include <stdio.h>
#include "type.h"
#include "apitype.h"

/*  For JS memory statistics */
#ifdef MHDK_STBS
	#define REPORT_WARNINGS		(1)
#endif


#ifdef OUTPUT_DEBUG_INFO
#include <stdarg.h>
void STB_OutputDebugString(char *fmt, ...);
#endif /* OUTPUT_DEBUG_INFO */

#include "api_ieng.h"
#include "api_cmm.h"

/* Define this to use the standard RTL version of malloc */
/*
#if defined(_WINDOWS) && defined(_DEBUG)
#undef malloc
#undef free
#undef realloc
#define APIMalloc malloc
#define APIFree free
#define APIRealloc realloc
#define APIMemsize _msize
#define USE_MALLOC
#else
#undef USE_MALLOC
#endif
*/

/* ******************************************************************************************

  Heap Globals

****************************************************************************************** */

#ifdef REPORT_WARNINGS
static size_t dbg_smemcount=0;
static size_t dbg_smemalloc=0;
static size_t dbg_smemhigh=0;
static size_t dbg_smemlargest=0;
#endif /* REPORT_WARNINGS */

/* ******************************************************************************************

  STB "Heap" Wrapper

****************************************************************************************** */

#ifdef ENABLE_LP64_SUPPORT
void *STB_malloc(size_t size);
void STB_free(void *memblock);
void *STB_realloc(void *memblock, size_t new_size);
UBYTE *JAVASCRIPT_DumpJAVASCRIPTMemStats(void);
#endif /* ENABLE_LP64_SUPPORT */

void *STB_malloc(size_t size)
{
	void *rc = APIMalloc( size );
#ifdef REPORT_WARNINGS
	if ( rc != NULL )
	{
		size_t asize = APIMemsize( rc );

		dbg_smemalloc+=asize;
		dbg_smemcount++;

		if (dbg_smemhigh < dbg_smemalloc)
		{
			dbg_smemhigh = dbg_smemalloc;
		}
		if (dbg_smemlargest < asize )
		{
			dbg_smemlargest=asize;
		}
	}
#endif /* REPORT_WARNINGS */
#if defined(OUTPUT_DEBUG_INFO) && defined(REPORT_WARNINGS)
	if ( rc == NULL )
	{
		STB_OutputDebugString("Javascript memory allocation failed, size (%d)\n", size );
	}
#endif /* OUTPUT_DEBUG_INFO && REPORT_WARNINGS */
	return rc;
}

void STB_free(void *memblock)
{
#ifdef REPORT_WARNINGS
    dbg_smemalloc-=APIMemsize( memblock );
    dbg_smemcount--;
#endif /* REPORT_WARNINGS */
	APIFree( memblock );
}

void *STB_realloc(void *memblock, size_t new_size)
{
#ifdef REPORT_WARNINGS
	size_t old_size = APIMemsize( memblock );
#endif /* REPORT_WARNINGS */

	void *rc = APIRealloc( memblock, new_size );

#ifdef REPORT_WARNINGS
	if ( rc!=NULL )
	{
		size_t asize = APIMemsize( rc );
		dbg_smemalloc-=old_size;
		dbg_smemalloc+=asize;
		if (dbg_smemhigh < dbg_smemalloc)
		{
			dbg_smemhigh = dbg_smemalloc;
		}
		if (dbg_smemlargest < asize )
		{
			dbg_smemlargest=asize;
		}
	}
#endif /* REPORT_WARNINGS */
#if defined(OUTPUT_DEBUG_INFO) && defined(REPORT_WARNINGS)
	if ( rc == NULL )
	{
		STB_OutputDebugString("Javascript memory re-allocation failed\n" );
	}
#endif /* OUTPUT_DEBUG_INFO && REPORT_WARNINGS */
	return rc;
}

UBYTE *JAVASCRIPT_DumpJAVASCRIPTMemStats(void)
{
    static UBYTE szMemStats[100];
#ifdef REPORT_WARNINGS
    sprintf((char *)szMemStats, "JAVASCRIPT Mem Stats: Blocks=%8d Alloc=%8d High=%8d Largest=%8d\n", dbg_smemcount, dbg_smemalloc, dbg_smemhigh, dbg_smemlargest);
#else
	sprintf((char *)szMemStats, "No Heap Information Kept\n" );
#endif
    return(szMemStats);
}

/* ******************************************************************************************

  DEBUG Output Handler

****************************************************************************************** */

#ifdef OUTPUT_DEBUG_INFO

#ifdef _WINDOWS

/* if _DEBUG is defined, then the application can output debug strings to the output window
   with the OutputDebugString function.
   NB: The function is explicitly imported as including the windows header file causes problems
*/
#define OutputDebugString(x) OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);

#endif /* _WINDOWS */

/* ***************************************************

  STB_OutputDebugString()

  A "debug" version of printf().

*************************************************** */

void STB_OutputDebugString(char *fmt, ...)
{
    static char buffer[2048];
    va_list args;

    va_start(args, fmt);

    vsprintf(buffer, fmt, args);
#ifdef _WINDOWS
    OutputDebugString(buffer);
#endif /* _WINDOWS */

#ifdef _ICC
    JS_debug_print(buffer);
#endif /* ICC */
    va_end(args);
}

#endif /* OUTPUT_DEBUG_INFO */

#ifdef REPORT_WARNINGS
/*****************************************************************************
 * Names:       JS_getMemCount
 *              JS_getMemAlloc
 *              JS_getMemHigh
 *              JS_getMemLargest
 *
 * Description: Getter functions for memory statistics
 *
 * Parameters:  None
 *
 * Returns:     size_t - The requested statistic
 *
 ****************************************************************************/

size_t JS_getMemCount()
{
    return dbg_smemcount;
}

size_t JS_getMemAlloc()
{
    return dbg_smemalloc;
}

size_t JS_getMemHigh()
{
    return dbg_smemhigh;
}

size_t JS_getMemLargest()
{
    return dbg_smemlargest;
}

#endif

/* ******************************************************************************************

  E N D   O F   S O U R C E

****************************************************************************************** */
