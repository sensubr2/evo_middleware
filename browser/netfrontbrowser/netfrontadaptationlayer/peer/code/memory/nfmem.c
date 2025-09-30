/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :
*  File Name           :  nfmem.c
*  Author              :  saravananr
*
*  Description         :  NetFront Memory Peer
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"

#include "appmgr.h"

#include "nfengine.h"
#include "netappdef.h"
#include "nfcfg.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "nfmemstat.h"

#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEMORY_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

extern void* slimMemoryAltMemCpy(void* in_dest, void* in_src, slim_int in_count);
extern void *memmove(void *dst, const void *src, size_t len);

static BOOLEAN IsMemoryAllocationPerSession(void);
static BOOLEAN RequestMemoryBlock(void);
static BOOLEAN ReleaseMemoryBlock(void);

static MEMORY_TAG f_memory_tag = NULL;
void* f_memory_base_ptr = NULL;


STATUS NFMEM_Initialize(void)
{
    STATUS  status      = ERROR;
    BOOLEAN is_success  = FALSE;

    NF_ENTRY_DBG(("NFMEM_Initialize"));
    NF_DBG(("NFMEM_Initialize: Netfront Max Memory Allocated = %ld", NFMEM_GetMaxMemory()));

    is_success = RequestMemoryBlock();

    NF_DBG(("NFMEM_Initialize: RequestMemoryBlock - is_success[%d]", is_success));

    if(TRUE == is_success)
    {
#ifdef STB_EXT_PIXMAP
    status = NFALTPIXMAP_Initialize();
#else
    status = OK;
#endif /* STB_EXT_PIXMAP */
    }

    NF_EXIT_DBG(("NFMEM_Initialize"));

    return(status);
}

void NFMEM_Finalize(void)
{
    NF_ENTRY_DBG(("NFMEM_Finalize"));

    ReleaseMemoryBlock();
#ifdef STB_EXT_PIXMAP
    NFALTPIXMAP_Finalize();
#endif

    NF_EXIT_DBG(("NFMEM_Finalize"));
}

ULONG NFMEM_GetFreeMemory(void)
{
    ULONG total = 0, longest = 0;

    NF_ENTRY_DBG(("NFMEM_GetFreeMemory"));

    if(NetfrontInit_GetStatus() == NETFRONT_BROWSER_WORKING)
    {
#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
        NFALTMEM_GetMemStats(&total, &longest);
#else
        #error "SLIM_CONFIG_USE_ALT_MEMORY_PEER should be defined!!!"
#endif
#else
#ifdef SLIM_CONFIG_MOD_MEMORY
        slim_tank_memory_get_free_size((slim_int *)&total, (slim_int *)&longest);
#else
        #error "SLIM_CONFIG_MOD_MEMORY should be defined!!!"
#endif
#endif
    }

    NF_DBG(("NetfrontMemory_GetFreeMemory: Free mem[%d]", total));
    NF_EXIT_DBG(("NFMEM_GetFreeMemory"));
    return (ULONG)total;
}

ULONG NFMEM_GetMaxMemory(void)
{
    return (ULONG)NF_MAX_MEMORY_SIZE;
}

void* NFMEM_GetMemoryBasePtr(void)
{
    return f_memory_base_ptr;
}

#ifndef ENABLE_NF_MEMTRACER
void* NFMEM_Malloc(slim_int in_size)
{
    void* ptr = NULL;

    ptr = APIMalloc(in_size);

    if (ptr == NULL)
    {
        NF_FATAL_DBG(("NetfrontMemory_Malloc: Netfront Application malloc"
            " failed for size [%d]!!!!", in_size));
    }

    return ptr;
}

void NFMEM_FreePtr(void **in_ptr)
{
    if((NULL != in_ptr) && (NULL != *in_ptr))
    {
        APIFree(*in_ptr);
        *in_ptr = NULL;
    }
}
#endif /*!ENABLE_NF_MEMTRACER*/

void* slimMemoryAltMemCpy(void* in_dest, void* in_src, slim_int in_count)
{
    return (void*) memmove(in_dest, in_src, in_count);
}

BOOLEAN NFMEM_IsMemoryPoolCreated(void)
{
    BOOLEAN is_success = FALSE;

    if(NULL != f_memory_tag)
    {
        is_success = TRUE;
    }

    return(is_success);
}

static BOOLEAN RequestMemoryBlock(void)
{
    STATUS status = ERROR;
    BOOLEAN is_success = FALSE;

    if (IsMemoryAllocationPerSession() == TRUE)
    {
        NF_DBG(("RequestMemoryBlock: Memory Alloc Per Session "));
        status = APIMemoryRequest(&f_memory_tag, NO_DISCARD, NFMEM_GetMaxMemory());
    }
    else
    {
        NF_DBG(("RequestMemoryBlock: Single Memory Alloc for Multiple Session"));
        if (f_memory_tag == NULL)
        {
            NF_DBG(("RequestMemoryBlock: Memory Allcated for the first time"));
            status = APIMemoryRequest(&f_memory_tag, NO_DISCARD, NFMEM_GetMaxMemory());
        }
        else
        {
            NF_DBG(("RequestMemoryBlock: Already Memory Allocated"));
            status = OK;
        }
    }

    if (status == OK)
    {
        status = APIMemoryLock(f_memory_tag, &f_memory_base_ptr);
        if ((status == OK) && (f_memory_base_ptr != NULL))
        {
            NF_DBG(("RequestMemoryBlock: Memory Locked"));
            is_success = TRUE;

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
            status = NFALTMEM_Configure(f_memory_base_ptr,  NFMEM_GetMaxMemory());
            if (status == OK)
            {
                is_success = TRUE;
                NF_DBG(("RequestMemoryBlock: Alt Memory Manager Configured"));
            }
            else
            {
                is_success = FALSE;
                NF_ERROR_DBG(("RequestMemoryBlock: Failed to configure Alt Memory Manger"));
            }
#endif /* SLIM_CONFIG_USE_ALT_MEMORY_PEER */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */
        }
        else
        {
            f_memory_base_ptr = NULL;
            status = APIMemoryRelease(&f_memory_tag);
            f_memory_tag = NULL;
            NF_ERROR_DBG(("RequestMemoryBlock: Failed to lock memory - status[0x%x]", status));
        }
    }
    else
    {
        f_memory_tag = NULL;
        NF_ERROR_DBG(("CreateAltMemPartition: Failed to allocate memory - status[0x%x]", status));;
    }

    if (is_success == FALSE)
    {
        NF_FATAL_DBG(("NFTANKMEM_TankMalloc: Main tank allocation failed "));
    }

    return is_success;
}


static BOOLEAN ReleaseMemoryBlock(void)
{
    BOOLEAN is_success = FALSE;
    STATUS status = ERROR;

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
    NFALTMEM_Destroy();
#endif /* SLIM_CONFIG_USE_ALT_MEMORY_PEER */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */

   if (IsMemoryAllocationPerSession() == TRUE)
    {
        if (f_memory_tag != NULL)
        {
            status = APIMemoryRelease(&f_memory_tag);
        }

        if (status == OK)
        {
            f_memory_tag = NULL;
            NF_DBG(("ReleaseMemoryBlock: Memory Released"));
            is_success = TRUE;
        }
        else
        {
            NF_ERROR_DBG(("ReleaseMemoryBlock: ReleaseMemoryBlock: status[0x%x]",status));
        }
    }
    else
    {
        if (f_memory_tag != NULL)
        {
            status = APIMemoryUnlock(f_memory_tag);
        }

        f_memory_base_ptr = NULL;
        if (status == OK)
        {
            NF_DBG(("ReleaseMemoryBlock: Memory Unlocked"));
            is_success = TRUE;
        }
        else
        {
            NF_ERROR_DBG(("ReleaseMemoryBlock: Memory Unlock Failure - status[0x%x]",status));
        }
    }

    return is_success;
}

static BOOLEAN IsMemoryAllocationPerSession(void)
{
    BOOLEAN is_alloc_per_session = TRUE;

#ifdef ENABLE_SINGLE_ALLOC_FOR_MULTI_SESSION
    is_alloc_per_session = FALSE;
#endif

    return is_alloc_per_session;
}

void NFMEM_Stats(BOOLEAN is_print)
{
    static ULONG max_usage = NF_MAX_MEMORY_SIZE;

    ULONG total          =   0;
    ULONG longest        =   0;

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
    NFALTMEM_GetMemStats(&total, &longest);
#endif
#else
#ifdef SLIM_CONFIG_MOD_MEMORY
    slim_tank_memory_get_free_size((slim_int *)&total, (slim_int *)&longest);
#else
    #error "Memory Model Not Supported"
#endif
#endif

    if (total < max_usage)
    {
        max_usage = total;
    }

    if (is_print == TRUE)
    {
        NF_MEM_TEST_DBG(("Max Alloted[%d]KB Free Memory[%d]KB Largest "
            "Block[%d]KB Max Usage[%d]KB",NF_MAX_MEMORY_SIZE/1024, total/1024,
            longest/1024, (NF_MAX_MEMORY_SIZE - max_usage)/1024));
    }
}

void NFMEM_GetMemoryStatus(NF_MEMORY_STATUS *mem_stat)
{
    NF_ENTRY_DBG(("NFMEM_GetMemoryStatus"));
    if (mem_stat)
    {
        /* Initialize to zero */
        memset(mem_stat, 0, sizeof(NF_MEMORY_STATUS));

        /* Set the Netfront heap memory usage details */
        mem_stat->heap_total_size = NFMEM_GetMaxMemory();
        mem_stat->heap_free = NFMEM_GetFreeMemory();
        mem_stat->heap_used = (mem_stat->heap_total_size - mem_stat->heap_free);

#ifdef STB_EXT_PIXMAP
        /* Set the Pixmap memory usage details */
        mem_stat->pixmap_total_size = NFALTPIXMAP_GetTotalAllocatedMemory();
        mem_stat->pixmap_free = NFALTPIXMAP_GetTotalFreeMemory();
        mem_stat->pixmap_used = (mem_stat->pixmap_total_size - mem_stat->pixmap_free);
#endif /* STB_EXT_PIXMAP */

        NF_DBG(("NFMEM_GetMemoryStatus:   heap_total_size [%d],   heap_used [%d],   heap_free [%d]",
            mem_stat->heap_total_size, mem_stat->heap_used, mem_stat->heap_free));
        NF_DBG(("NFMEM_GetMemoryStatus: pixmap_total_size [%d], pixmap_used [%d], pixmap_free [%d]",
            mem_stat->pixmap_total_size, mem_stat->pixmap_used, mem_stat->pixmap_free));
    }
    else
    {
        NF_ERROR_DBG(("NFMEM_GetMemoryStatus: Invalid input parameter"));
    }
    
    NF_EXIT_DBG(("NFMEM_GetMemoryStatus"));
}
