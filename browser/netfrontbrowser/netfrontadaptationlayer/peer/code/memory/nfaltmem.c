/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :
*  File Name           :  nfaltmem.c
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

#include "type.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "api_cmm.h"

#include "nfengine.h"
#include "netappdef.h"
#include "nfmem.h"
#include "../code/memory/dlm/nfdlheap.h"

#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEMORY_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER

#ifdef NF_CMM_PARTITION_USED
PARTITION_TAG f_parition_tag;
#endif

void *slimMemoryAltMallocPeer(slim_int in_size)
{
    void * ret = slim_nil;

#ifdef NF_DLM_HEAP_USED
    if(NFMEM_IsMemoryPoolCreated())
    {
        ret = NFDLHEAP_CustomMalloc(in_size);
    }
    else
    {
        NF_ERROR_DBG(("slimMemoryAltMallocPeer: Memory Pool is not created"));
    }
#endif /* NF_DLM_HEAP_USED */

#ifdef NF_CMM_PARTITION_USED
    if (f_parition_tag == NULL)
    {
        APIPartitionRequest(&f_parition_tag, NF_MAX_MEMORY_SIZE, f_memory_base_ptr);
    }
    ret = APIPseudoMallocInPartition(f_parition_tag, in_size);
#endif /* NF_CMM_PARTITION_USED */

#ifdef NF_MEM_BOUNDARY_CHECK /* debug only */
    if ((ret != NULL) && ((ret < NFMEM_GetMemoryBasePtr()) ||
        (ret > (NFMEM_GetMemoryBasePtr() + NF_MAX_MEMORY_SIZE))))
    {
        printf("---------------------------------------------------------------\n");
        printf("                            Wrong address \n");
        printf("---------------------------------------------------------------\n");
    }
#endif /* NF_MEM_BOUNDARY_CHECK */

    return ret;
}


void slimMemoryAltFreePeer(void *in_p)
{
#ifdef NF_DLM_HEAP_USED
    if(NFMEM_IsMemoryPoolCreated())
    {
        NFDLHEAP_CustomFree(in_p);
    }
    else
    {
        NF_ERROR_DBG(("slimMemoryAltFreePeer: Memory Pool is not created"));
    }
#endif /* NF_DLM_HEAP_USED */

#ifdef NF_CMM_PARTITION_USED
    APIPseudoFreeInPartition(f_parition_tag, in_p);
#endif
}


void *slimMemoryAltReallocPeer(void *in_p, slim_int in_size)
{
    void *realloc_address = slim_nil;

#ifdef NF_DLM_HEAP_USED
    if(NFMEM_IsMemoryPoolCreated())
    {
        realloc_address = NFDLHEAP_CustomRealloc(in_p, in_size);
    }
    else
    {
        NF_ERROR_DBG(("slimMemoryAltReallocPeer: Memory Pool is not created"));
    }
#endif /* NF_DLM_HEAP_USED */

#ifdef NF_CMM_PARTITION_USED
    realloc_address = APIPseudoReallocInPartition(f_parition_tag, in_p, in_size);
#endif

#ifdef NF_MEM_BOUNDARY_CHECK /* debug only */
    if ((realloc_address != NULL) && ((realloc_address < NFMEM_GetMemoryBasePtr()) ||
        (realloc_address > (NFMEM_GetMemoryBasePtr() + NF_MAX_MEMORY_SIZE))))
    {
        printf("---------------------------------------------------------------\n");
        printf("                            Wrong address \n");
        printf("---------------------------------------------------------------\n");
    }
#endif /* NF_MEM_BOUNDARY_CHECK */

    return realloc_address;
}

void NFALTMEM_GetMemStats(ULONG* free_mem, ULONG* largest_block)
{
    if(NFMEM_IsMemoryPoolCreated())
    {
        NFDLHEAP_CustomStats(free_mem, largest_block);
    }
    else
    {
        NF_ERROR_DBG(("NFALTMEM_GetMemStats: Memory Pool is not created"));
    }
}

STATUS NFALTMEM_Configure(void* ptr, ULONG size)
{
    STATUS status = ERROR;

#ifdef NF_DLM_HEAP_USED
    status = NFDLHEAP_ConfigureMemory(ptr, size);
    if (status == OK)
    {
        NF_DBG(("NFALTMEM_Configure: DLM Memory Manager Configured"));
    }
    else
    {
        NF_ERROR_DBG(("NFALTMEM_Configure: Failed to configure DLM Memory Manger"));
    }
#endif /* NF_DLM_HEAP_USED */

    return status;
}

void NFALTMEM_Destroy(void)
{
#ifdef NF_DLM_HEAP_USED
    if(NFMEM_IsMemoryPoolCreated())
    {
        NFDLHEAP_DestroyMemory();
    }
    else
    {
        NF_ERROR_DBG(("NFALTMEM_Destroy: Memory Pool is not created"));
    }
#endif /* NF_DLM_HEAP_USED */
}

#endif /* SLIM_CONFIG_USE_ALT_MEMORY_PEER */
#endif /* SLIM_CONFIG_MEMORY_ALTERNATIVE */

