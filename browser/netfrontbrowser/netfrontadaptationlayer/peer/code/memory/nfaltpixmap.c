/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Wave Peer
*  File Name           :  netfrontWavePeer.c
*  Author              :  Deepjyotis
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"
#include "api_dvci.h"

#include "nfengine.h"

#include "netappdef.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "netfrontdialog.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "debughelper.h"

#include "netfrontdebug.h"


#ifdef STB_EXT_PIXMAP
#ifndef SLIM_CONFIG_USE_ALT_MEMORY_PEER
#error "STB_EXT_PIXMAP" cannot be used without enabling alternate memory model, define "SLIM_CONFIG_USE_ALT_MEMORY_PEER"
#endif /* SLIM_CONFIG_USE_ALT_MEMORY_PEER */

#ifdef NF_DEBUG
    #define NF_DBG(params)          NF_PIXMAP_DBG(params)
#else
    #define NF_DBG(params)
#endif

#define RESET_REQUIRED_MEMORY   (0)

static MEMORY_TAG f_pixmap_memory_tag           = NULL;
static PARTITION_TAG f_pixmap_memory_partition_tag = NULL;
static LONG       f_pixmap_memory_total_size    = 0;
static LONG       f_currently_required_memory   = 0;


STATUS NFALTPIXMAP_Initialize(void)
{
    STATUS status = ERROR;
    DavinciGraphicsMemory graphics_mem;

    NF_ENTRY_DBG(("NFALTPIXMAP_Initialize"));

    if (f_pixmap_memory_partition_tag == NULL)
    {
        /* Get the Memory Tag from Graphics */
        memset(&graphics_mem, 0x00, sizeof(DavinciGraphicsMemory));
        status = APIDavinci_GetGraphicsMemory(DAVINCI_GRAPHICS_MEMORY_CLIENT_NETFRONT, &graphics_mem);

        NF_DBG(("NFALTPIXMAP_Initialize: APIDavinci_GetGraphicsMemory: Status[0x%x]"
            " Size[%d]MB, Ptr[0x%x]", status, graphics_mem.size/1024/1024, graphics_mem.pMemory));
        if ((status == OK) && (graphics_mem.size > 0) && (graphics_mem.pMemory != NULL))
        {
            f_pixmap_memory_tag = graphics_mem.pMemory;
            f_pixmap_memory_total_size = graphics_mem.size;

            /* Create a CMM Partition */
            status = APIPartitionRequest(&f_pixmap_memory_partition_tag, f_pixmap_memory_total_size, f_pixmap_memory_tag);
            if (status == OK)
            {
                NF_DBG(("NFALTPIXMAP_Initialize: Partition for pixmap created, status [%d]", status));
            }
            else
            {
                /* Log Error */
                NF_ERROR_DBG(("NFALTPIXMAP_Initialize: Failed to create partition for pixmap memory, status [%d]", status));
            }
        }
        else
        {
            /* Log Error */
            NF_FATAL_DBG(("NFALTPIXMAP_Initialize: Failed to obtain pixmap memory tag, status [0x%x]", status));
        }
    }
    else
    {
        status = OK;
        NF_DBG(("NFALTPIXMAP_Initialize: Paritition Available"));
    }

    NF_EXIT_DBG(("NFALTPIXMAP_Initialize"));
    return status;
}

STATUS NFALTPIXMAP_Finalize(void)
{
    NF_ENTRY_DBG(("NFALTPIXMAP_Finalize"));
    NF_EXIT_DBG(("NFALTPIXMAP_Finalize"));
    return OK;
}

void NFALTPIXMAP_SetCurrentlyRequiredMemory(LONG bytes)
{
    NF_ENTRY_DBG(("NFALTPIXMAP_SetCurrentlyRequiredMemory"));
    f_currently_required_memory = bytes;

    NF_EXIT_DBG(("NFALTPIXMAP_SetCurrentlyRequiredMemory"));
}

LONG NFALTPIXMAP_GetCurrentlyRequiredMemory(void)
{
    NF_ENTRY_DBG(("NFALTPIXMAP_GetCurrentlyRequiredMemory"));
    NF_EXIT_DBG(("NFALTPIXMAP_GetCurrentlyRequiredMemory"));
    return f_currently_required_memory;
}

LONG NFALTPIXMAP_GetTotalAllocatedMemory(void)
{
    NF_ENTRY_DBG(("NFALTPIXMAP_GetTotalAllocatedMemory"));
    NF_EXIT_DBG(("NFALTPIXMAP_GetTotalAllocatedMemory"));
    return f_pixmap_memory_total_size;
}

LONG NFALTPIXMAP_GetTotalUsedMemory(void)
{
    STATUS status = ERROR;
    CMM_STATS ccm_stat_info;
    LONG return_val = 0;

    NF_ENTRY_DBG(("NFALTPIXMAP_GetTotalUsedMemory"));

    memset(&ccm_stat_info, 0, sizeof(CMM_STATS));

    status = APIMemoryGetStatsInPartition(f_pixmap_memory_partition_tag, &ccm_stat_info);
    if (status == OK)
    {
        return_val = f_pixmap_memory_total_size - ccm_stat_info.total_free_memory;
    }
    else
    {
        NF_ERROR_DBG(("NFALTPIXMAP_GetTotalUsedMemory: Failed to get CMM stats, status [%d]", status));
    }
    NF_DBG(("NFALTPIXMAP_GetTotalUsedMemory: return_val [%d]", return_val));
    NF_EXIT_DBG(("NFALTPIXMAP_GetTotalUsedMemory"));
    return return_val;
}

LONG NFALTPIXMAP_GetTotalFreeMemory(void)
{
    STATUS status = ERROR;
    CMM_STATS ccm_stat_info;
    LONG return_val = 0;

    NF_ENTRY_DBG(("NFALTPIXMAP_GetTotalFreeMemory"));

    memset(&ccm_stat_info, 0, sizeof(CMM_STATS));

    status = APIMemoryGetStatsInPartition(f_pixmap_memory_partition_tag, &ccm_stat_info);
    if (status == OK)
    {
        return_val = ccm_stat_info.total_free_memory;
    }
    else
    {
        NF_ERROR_DBG(("NFALTPIXMAP_GetTotalFreeMemory: Failed to get CMM stats, status [%d]", status));
    }
    NF_DBG(("NFALTPIXMAP_GetTotalFreeMemory: return_val [%d]", return_val));
    NF_EXIT_DBG(("NFALTPIXMAP_GetTotalFreeMemory"));
    return return_val;
}

LONG NFALTPIXMAP_GetLargestFreeMemory(void)
{
    STATUS status = ERROR;
    MEMORY_INFO free_memory_info;
    LONG return_val = 0;

    NF_ENTRY_DBG(("NFALTPIXMAP_GetLargestFreeMemory"));

    memset(&free_memory_info, 0, sizeof(MEMORY_INFO));

    status = APIGetLargestFreeMemoryInPartition(f_pixmap_memory_partition_tag, &free_memory_info);
    if (status == OK)
    {
        return_val = free_memory_info.largest_free_block;
    }
    else
    {
        NF_ERROR_DBG(("NFALTPIXMAP_GetLargestFreeMemory: Failed to get largest chunk, status [%d]", status));
    }
    NF_DBG(("NFALTPIXMAP_GetLargestFreeMemory: return_val [%d]", return_val));
    NF_EXIT_DBG(("NFALTPIXMAP_GetLargestFreeMemory"));

    return return_val;
}

#ifdef NF_VERSION_MAJOR_THREE
/* This is the function for NF version 3.X */
slim_vhandle waveExtPixmapAllocPeer(slim_int in_size)
#else
/* This is the function for NF version 4.X */
slim_vhandle waveExtPixmapAllocPeer(slim_int in_size, slim_int in_height, slim_int in_width)
#endif /* NF_VERSION_MAJOR_THREE */
{
    MEMORY_TAG tag = NULL;
    STATUS status  = ERROR;

    NF_ENTRY_DBG(("waveExtPixmapAllocPeer"));

    NFALTPIXMAP_SetCurrentlyRequiredMemory(in_size);
    if (f_pixmap_memory_partition_tag != NULL)
    {
        status = APIMemoryRequestInPartition(f_pixmap_memory_partition_tag,  &tag, NO_DISCARD, in_size);
        NF_DBG(("waveExtPixmapAllocPeer - Requested [%d], Total [%d],"
                "Used [%d], Free [%d], Largest Memory [%d]", in_size,
                NFALTPIXMAP_GetTotalAllocatedMemory(), NFALTPIXMAP_GetTotalUsedMemory(),
                NFALTPIXMAP_GetTotalFreeMemory(), NFALTPIXMAP_GetLargestFreeMemory()));
        if ((status != OK) || (tag == NULL))
        {
            NF_ERROR_DBG(("waveExtPixmapAllocPeer - Requested STATUS NOT OK [%d], Total [%d], "
                "Used [%d], Free [%d], Largest Memory [%d]", in_size,
                NFALTPIXMAP_GetTotalAllocatedMemory(), NFALTPIXMAP_GetTotalUsedMemory(),
                NFALTPIXMAP_GetTotalFreeMemory(), NFALTPIXMAP_GetLargestFreeMemory()));

            /* Initiate Memory Crisis */
            if (NFALTCRISIS_PixmapMemoryCrisisHandler(in_size))
            {
                status = APIMemoryRequestInPartition(f_pixmap_memory_partition_tag,  &tag, NO_DISCARD, in_size);
            }
            else
            {
                NF_ERROR_DBG(("waveExtPixmapAllocPeer: NFALTCRISIS_PixmapMemoryCrisisHandler failed"));
            }
            if ((status != OK) || (tag == NULL))
            {
                /* Memory still could not be allocated even after invoking memory crisis handler */
                NF_ERROR_DBG(("waveExtPixmapAllocPeer: Cannot recover memory crisis, tag [0x%x]", tag));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("waveExtPixmapAllocPeer: Partition not created, cannot call APIMemoryRequestInPartition, tag [0x%x]", tag));
    }
    NFALTPIXMAP_SetCurrentlyRequiredMemory(RESET_REQUIRED_MEMORY);
    NF_EXIT_DBG(("waveExtPixmapAllocPeer"));
    return (slim_vhandle) tag;
}

slim_bool waveExtPixmapReallocPeer(slim_vhandle in_handle, slim_int in_size)
{
    NF_ENTRY_DBG(("waveExtPixmapReallocPeer"));
    /* Cannot Implement realloc with the given interface, no way to pass the new pointer */
    NF_ERROR_DBG(("waveExtPixmapReallocPeer: Not Supported"));
    NF_EXIT_DBG(("waveExtPixmapReallocPeer"));
    return slim_false;
}

void waveExtPixmapFreePeer(slim_vhandle in_handle)
{
    STATUS status  = ERROR;
    MEMORY_TAG tag = (MEMORY_TAG) in_handle;

    NF_ENTRY_DBG(("waveExtPixmapFreePeer"));

    if ((f_pixmap_memory_partition_tag != NULL) && (tag != NULL))
    {
        status  = APIMemoryReleaseInPartition(f_pixmap_memory_partition_tag, (MEMORY_TAG*) &tag);
        if (status != OK)
        {
            NF_ERROR_DBG(("waveExtPixmapFreePeer: APIMemoryReleaseInPartition has failed"));
        }
    }
    else
    {
        NF_ERROR_DBG(("waveExtPixmapFreePeer: Invalid input or No Partition created"));
    }

    NF_EXIT_DBG(("waveExtPixmapFreePeer"));
}

void* waveExtPixmapLockPeer(slim_vhandle in_handle)
{

    STATUS status   = ERROR;
    MEMORY_TAG tag  = (MEMORY_TAG) in_handle;
    void *base_addr = NULL;

    NF_ENTRY_DBG(("waveExtPixmapLockPeer"));

    if ((f_pixmap_memory_partition_tag != NULL) && (tag != NULL))
    {
        status = APIMemoryLockInPartition(f_pixmap_memory_partition_tag, tag, &base_addr);
    }
    else
    {
        NF_ERROR_DBG(("waveExtPixmapLockPeer: Invalid input or No Partition created"));
    }

    NF_EXIT_DBG(("waveExtPixmapLockPeer"));
    return base_addr;
}


void waveExtPixmapUnlockPeer(slim_vhandle in_handle)
{
    STATUS status  = ERROR;
    MEMORY_TAG tag = (MEMORY_TAG) in_handle;

    NF_ENTRY_DBG(("waveExtPixmapUnlockPeer"));

    if ((f_pixmap_memory_partition_tag != NULL) && (tag != NULL))
    {
        status = APIMemoryUnlockInPartition(f_pixmap_memory_partition_tag, tag);
    }
    else
    {
        NF_ERROR_DBG(("waveExtPixmapUnlockPeer: Invalid input or No Partition created"));
    }

    NF_EXIT_DBG(("waveExtPixmapUnlockPeer"));
}


void* waveExtPixmapLocatePeer(slim_vhandle in_handle)
{
    NF_ENTRY_DBG(("waveExtPixmapLocatePeer"));
    /* Currently this API is not used */
    NF_ERROR_DBG(("waveExtPixmapLocatePeer: Not Supported"));
    NF_EXIT_DBG(("waveExtPixmapLocatePeer"));
    return NULL;
}


void waveExtPixmapUnlocatePeer(slim_vhandle in_handle)
{
    NF_ENTRY_DBG(("waveExtPixmapUnlocatePeer"));
    /* Currently this API is not used */
    NF_ERROR_DBG(("waveExtPixmapReallocPeer: Not Supported"));
    NF_EXIT_DBG(("waveExtPixmapUnlocatePeer"));
}

#endif /* STB_EXT_PIXMAP */

