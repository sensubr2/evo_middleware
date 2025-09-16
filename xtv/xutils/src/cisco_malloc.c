/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  XTV: Xutils
*  File Name           :  cisco_malloc.c
*  Author              :  Akash
*  Originated          :  27/8/15
*
*  Description         :  This file acts as a wrapper function to integrate
*                         open source code of xmalloc.c into Evolution stack.
*
*
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/
#include "xporting.h"
#include "xutils_common.h"

#ifndef XTVSER_CONFIG_PROJECT_MOR
#define XTVSER_CONFIG_PROJECT_MOR
#endif

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
    #ifdef XTVSER_CONFIG_PDM_ON
        #define XMALLOC_CONFIG_MEM_SIZE                 0x600000 /* 6*1024*1024 */
    #else /* not XTVSER_CONFIG_PDM_ON */
        // The USE_INTERNAL_FLASH_MEMORY must precede XPUSH_ON, as both are true on iQ2/iQ1.5
        #ifdef XTVSER_FEATURE_FOXTEL_EXPANDED_MEMORY_POOL
            #define XMALLOC_CONFIG_MEM_SIZE             0x100000 /*for Foxtel/SNT planner on flash feature*/
        #elif defined XTVSER_CONFIG_XPUSH_ON
            #define XMALLOC_CONFIG_MEM_SIZE             0xf0000 /*for BSkyB PVR3 Amstrad*/
        #else
            #define XMALLOC_CONFIG_MEM_SIZE             0x0dc000 /*for SkyIt*/
        #endif
    #endif /* XTVSER_CONFIG_PDM_ON */
#elif defined(XTVSER_CONFIG_PROJECT_MOR)
    #ifdef XTVSER_FEATURE_PCDB
        #define XTVSER_CONFIG_PCDB_MEM_SIZE                 ((160*1024) + (50*1024*PCDB_MAX_SESSIONS))
    #else
        #define XTVSER_CONFIG_PCDB_MEM_SIZE                 (0)
    #endif
    /*increased because of the issue 1473445*/
    #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        #ifdef XTVSER_FEATURE_PCDB
            #define XTVSER_CONFIG_TRANSCODE_XDB_MEM_SIZE    (250*1024)
        #else
            #ifdef CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES
                /* If feature transcoding is defined without PCDB then extra memory is required.
                 * Per 1000 records it requires 512K. So here calculated the memory based on 1000 records.
                 * If the records count configured in between 1000 base like 1500 or 1700, then add another 512K.
                 */
                #define XTVSER_CONFIG_TRANSCODE_XDB_MEM_SIZE    ((10*1024) + (250*1024) + ((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES/1000) * (512 * 1024)) + (((CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES%1000)!=0) * (512 * 1024)))
            #else
                /* If feature transcoding is defined without PCDB then extra memory is required so added (460*1024).
                 * Transcode feature required more memory, Currently it is working because it uses the memory allocated for PCDB
                 * Increasing (250*1024) for audio language support
                 * Increasing (10*1024) for subtitle lang support
                 */
                #define XTVSER_CONFIG_TRANSCODE_XDB_MEM_SIZE    ((10*1024) + (250*1024) + (460*1024) + (250*1024))
            #endif
        #endif
    #else
        #define XTVSER_CONFIG_TRANSCODE_XDB_MEM_SIZE        (0)
    #endif

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
    #define XTVSER_CONFIG_INCREASED_CATALOG_ENTRIES_MEM_SIZE (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 1024)
#else /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
    #define XTVSER_CONFIG_INCREASED_CATALOG_ENTRIES_MEM_SIZE (0)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#ifdef ENABLE_LP64_SUPPORT
    /* XTVSER_CONFIG_MEM_64_PLATFORM was introduced to accommodate
     * the extra memory(due to increase in size of long) required on
     * 64 bit platforms for caching the database records in RAM.
     * Memory calculations for For projects,
     *      without Transcoding on:                         385 KB
     *      with Transcoding on:                            450 KB
     *      with 2k CATALOG entries and Transcoding off:    717 KB
     * So average/max of 1MB reserved
     */
    #define XTVSER_CONFIG_MEM_64_PLATFORM           (1*1024*1024)
#else
    #define XTVSER_CONFIG_MEM_64_PLATFORM           (0)
#endif

    #define XTVSER_RCM_CLASH_SECTION_INCREASE       (2*1024)
    #define XMALLOC_CONFIG_BASE_MEM_SIZE            (2250*1024) /* 2250KB is allocated for now */
    #define XMALLOC_CONFIG_MEM_SIZE                 (                                        \
                                                     (XMALLOC_CONFIG_BASE_MEM_SIZE) +        \
                                                     XTVSER_CONFIG_PCDB_MEM_SIZE +           \
                                                     XTVSER_RCM_CLASH_SECTION_INCREASE+      \
                                                     XTVSER_CONFIG_TRANSCODE_XDB_MEM_SIZE+    \
                                                     XTVSER_CONFIG_INCREASED_CATALOG_ENTRIES_MEM_SIZE+ \
                                                     XTVSER_CONFIG_MEM_64_PLATFORM \
                                                    )
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
    #define XMALLOC_CONFIG_MEM_SIZE                 (4*1024*1024) /* */
#else
    /* do not define a default value - this must be defined correctly per project */
    #error "Not implemented for this project"
#endif




#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#define  XTV_STATIC_MEMORY  (400  * 1024) /* should be 400 K */
extern unsigned long xdb_memory_size;

extern long *mem;
unsigned long used = 0;

#endif


typedef char* (*Allocate_Memory_CB)(int size);

extern void Register_Allocate_Memory_CB(Allocate_Memory_CB fn);
extern int XmallocInit();

static char* xsbrk(int sz)
{
   /* XDEBUG_DEFINE_FUNC("xsbrk"); */

    char* ret = 0;

#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT

    static long mem[XMALLOC_CONFIG_MEM_SIZE/sizeof(long)];
    static unsigned long used = 0;

    /* if we run out of memory, we are in trouble  */
    /* XDEBUG_LOW_REPORT_3(0u, "-----------> xsbrk - size requested=%d, used size=%d max size=%d\n",sz,used,sizeof(mem)); */

    if ( (used + sz) > sizeof(mem) ) {
    /* XDEBUG_ERROR_0(0u, "xmalloc overrun\n"); */
    } else {
        ret = ((char *)mem) + used;
        used += sz;
    }
    return (ret);

#else
    static long mem_static[XTV_STATIC_MEMORY/sizeof(long)];
    static unsigned long used_static=0;
    xdb_memory_size = 3295  * 1025;



    if ( sz < 0 )
    {
        sz=0;
    }
    if(NULL  == mem)
    {

        if ( (used_static + sz) > sizeof( mem_static ) )
        {

            /* XDEBUG_ERROR_0(0u, "xmalloc overrun\n"); */

        }
        else
        {
            ret = ((char *)mem_static) + used_static;
            if ( sz   >= 0)
                used_static += sz;
        }


    return (ret);
}
    else
    {




        /* if we run out of memory, we are in trouble  */
        /* XDEBUG_LOW_REPORT_3(0u, "-----------> xsbrk - size requested=%d, used size=%d max size=%d\n",sz,used,sizeof(mem)); */
        if ( (used + sz) > (xdb_memory_size + XMALLOC_RCM_MEMORY_CONFG + XMALLOC_PVR_MEMORY_CONFG)  ) {
            /* XDEBUG_ERROR_0(0u, "xmalloc overrun\n"); */
        }
        else
        {
            ret = ((char *)mem) + used;
            if ( sz   >= 0)
                used += sz;

        }


        return (ret);
        }
#endif
}

XSTATUS NDS_Xmalloc_Init()
{
    XSTATUS		stat = XSTATUS_OK;

	Register_Allocate_Memory_CB(xsbrk);
    Register_Semaphore_CB( X_NDS_OS_CreateSemaphore,
                       X_NDS_OS_RequestSemaphore,
                       X_NDS_OS_ReleaseSemaphore);
	stat=XmallocInit();

    return(stat);
}



