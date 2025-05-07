/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciHEAP.c,v 1.3 2004/12/13 14:52:19 steve Exp $

*************************************************************************** */

#define DAVINCI_BREAK_ON_ERROR
#include "string.h"
#include "type.h"
#if API>=40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "api_cmm.h"
#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinciheap.h"
#include "davinci2d.h"
#include "davinci_canvascache.h"
#include "davincidebug.h"
#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
#include "blit_init.h"
#endif
#ifdef GRAPHICS_CMM_PARTITION_USED
static PARTITION_TAG davinci_cmm_partition_tag = NULL;
#endif
#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
extern uint32_t g_bitmapBufferBaseAlignment;
#endif

static void *scratchHeap = NULL;
static uint32_t g_scratchSize = 0;

/* ***************************************************************************

    API

*************************************************************************** */

void daVinciHEAP_start(void *heapMemory, uint32_t heapSize, uint32_t scratchSize)
{

    g_scratchSize = scratchSize;

    scratchHeap = daVinciHEAP_allocate(scratchSize+8, DAVINCI_HEAP_USER_SCRATCH);

       /* Aligning memory to 8Bytes boundary */
    if((int)scratchHeap%8)
    {
        int32_t align_offset = (8-(int)scratchHeap%8);
        scratchHeap = (UBYTE *)scratchHeap + align_offset;
    }
}

void daVinciHEAP_destroy(void)
{
    daVinciHEAP_free(scratchHeap);
    scratchHeap = NULL;

}

void daVinciHEAP_getScratchSpace(void **pbuffer, int *psize)
{
    if (pbuffer != NULL)
        pbuffer[0] = scratchHeap;
    if (psize != NULL)
        psize[0] = g_scratchSize;
}

uint16_t *daVinciHEAP_copyUnicodeString(uint16_t *source)
{
    uint16_t *rc = NULL;

    if (source != NULL)
    {
        int i = 0;
        while (source[i] != '\0') i++;
            i++;
        rc = daVinciHEAP_allocate(sizeof(uint16_t)*i, DAVINCI_HEAP_USER_UNICODE_BUFFER);

        if (rc != NULL)
        {
            i = 0;
            while (source[i] != '\0')
            {
                rc[i] = source[i];
                i++;
            }
            rc[i] = '\0';
        }
    }
    return rc;
}

#undef daVinciHEAP_allocate
#undef daVinciHEAP_reallocate
#undef daVinciHEAP_allocateMoveableBlock
#undef daVinciHEAP_releaseMoveableBlock
#undef daVinciHEAP_free
#undef daVinciHEAP_lock

void *daVinciHEAP_allocate(int size, int user)
{
    long *mem;
    mem=(long*)APIMalloc(size);
    return mem;
}

void *daVinciHEAP_reallocate(void *base, int newsize)
{
    long *mem;
   mem=(long*) APIRealloc(base, newsize);
   return mem;
}

void daVinciHEAP_free(void *p)
{
   APIFree((long *)p);
}

#ifdef GRAPHICS_DEBUG
/* this matches the start of struct block_log from cmm_int.h */
static void printDiagnostics(int size)
{
    uint32_t total_mem = 0, unfrag_mem = 0, free_mem = 0;
    daVinciHEAP_GetTotalCMM_Memory(&total_mem);
    daVinciHEAP_GetUnfragCMM_Memory(&unfrag_mem);
    daVinciHEAP_GetFreeCMM_Memory(&free_mem);
    DBG((CVR_MJR, MOD_MEM, "DV3 Requested Mem:%d, Unfrag:%d, Free:%d, Total:%d (in bytes)", size, unfrag_mem, free_mem, total_mem));
}
#endif

STATUS daVinciHEAP_isCMMAvailable(int size)
{
    uint32_t unfrag_mem;
    daVinciHEAP_GetUnfragCMM_Memory(&unfrag_mem);
    if (unfrag_mem >= size)
    {
        return TRUE;
    }
    else
    {
        DBG((CVR_WRN, MOD_MEM, "CMM Memory not available (required:%d, unfrag_mem:%d\n", size, unfrag_mem));
        return FALSE;
    }
}

#ifdef GRAPHICS_CMM_PARTITION_USED
void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h)
{
    void *ret = NULL;

    if(APIMemoryLockInPartition(davinci_cmm_partition_tag, (MEMORY_TAG) h, &ret) != OK)
    {
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_lock failed"));
    }

    return ret;

}

STATUS daVinciHEAP_unlock(DAVINCI_MEM_HANDLE h)
{
    STATUS status = OK;

   if(APIMemoryUnlockInPartition(davinci_cmm_partition_tag, (MEMORY_TAG) h) != OK)
   {
        status = NOT_OK;
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_unlock failed"));
    }
   return status;
}

void daVinciHEAP_RequestPartition(int size, void *base_addr)
{
    COMPACTION_CONTROL_INFO compaction_control_info = { 0 };
    COMPACTION_THRESHOLD comp_ctrl_threshold = { 0 };
#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
    if(APIPartitionRequestWithBaseAlignment(&davinci_cmm_partition_tag, (size_t)size, base_addr, g_bitmapBufferBaseAlignment) != OK )
#else
    if(APIPartitionRequest(&davinci_cmm_partition_tag, (size_t)size, base_addr) != OK)
#endif
    {
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_RequestPartition failed"));
    }

    compaction_control_info.compaction_control_type = COMPACTION_CONTROL_TYPE_ENABLE_WITH_THRESHOLD;
    comp_ctrl_threshold.threshold = 50;
    compaction_control_info.compaction_control_params.comp_ctrl_threshold = &comp_ctrl_threshold;

    /*Enable the compaction only when the total free memory reached 50% of the total memory*/
    if(APIPartitionBackgroundCompactionControl (davinci_cmm_partition_tag, compaction_control_info) != OK)
    {
        DBG((CVR_ERR, MOD_MEM, "APIPartitionBackgroundCompactionControl failed"));
    }
#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
    /*Override memmove function for compaction with client memmove function*/
    if(APIPartitionOverrideMemmove(davinci_cmm_partition_tag,getBlitterMemmoveFunction()) != OK )
    {
        DBG((CVR_ERR, MOD_MEM, "APIPartitionOverrideMemmove failed"));
    }
#endif
}

void daVinciHEAP_ReleasePartition(void)
{
    if (davinci_cmm_partition_tag != NULL)
    {
        if(APIPartitionRelease(davinci_cmm_partition_tag) != OK)
        {
            DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_ReleasePartition failed"));
        }
        davinci_cmm_partition_tag = NULL;
    }
    else
    {
          DBG((CVR_MJR, MOD_MEM, " Graphics memory already in  released state"));
    }
}

int32_t daVinciHEAP_GetFreeCMM_Memory(uint32_t *free_mem)
{
    STATUS status = NOT_OK;
    CMM_STATS stats = { 0 };
    if(free_mem!=NULL && davinci_cmm_partition_tag!=NULL)
    {
        APIMemoryGetStatsInPartition(davinci_cmm_partition_tag, &stats);
        *free_mem=stats.total_free_memory;
        status = OK;
    }
    return status;
}
int32_t daVinciHEAP_GetTotalCMM_Memory(uint32_t *total_mem)
{

    STATUS status = NOT_OK;
    if(total_mem!=NULL)
    {
        *total_mem = getGraphicsCMMPartitionSize();
        status = OK;
    }
    return status;


}
int32_t daVinciHEAP_GetUnfragCMM_Memory(uint32_t * unfrag_mem)
{

    STATUS status = NOT_OK;
    CMM_STATS stats={ 0 };
    if(davinci_cmm_partition_tag!=NULL && unfrag_mem!=NULL)
    {
        APIMemoryGetStatsInPartition(davinci_cmm_partition_tag, &stats);
        * unfrag_mem=stats.unfrag_memory;
        status = OK;
    }
    return status;
}

DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size,  int user)
{
    MEMORY_TAG tag = 0;
    STATUS status = ERROR;

#ifdef GRAPHICS_ALIGNMENT_PAGESIZE
    int alignment_factor = 2; /* leading + trailing alignment */
#if 0  /* NOT YET TESTED */
    // TODO: Test this and enable to save page alignment errors
    if (size % GRAPHICS_ALIGNMENT_PAGESIZE == 0)
        alignment_factor = 1;
#endif
    size += alignment_factor * GRAPHICS_ALIGNMENT_PAGESIZE; /* wastage could be a maxium of 2 * PAGESIZE - TODO: See if CMI (CORE) can change */
#endif
     status = APIMemoryRequestInPartition(davinci_cmm_partition_tag, &tag, NO_DISCARD, size); /* first attempt */
    if(status != OK)
    {
#ifdef GRAPHICS_DEBUG
        DBG((CVR_CTN, MOD_MEM, " daVinciHEAP_allocateMoveableBlock Failed \nBEFORE PURGING CACHE"));
        printDiagnostics(size);
#endif
        davinciHeap_ensureCMMMemory((uint32_t)size);

#ifdef GRAPHICS_DEBUG
        DBG((CVR_MJR, MOD_MEM, " AFTER  PURGING CACHE printDiagnostics in davinciheap.c for more diagnostics\n"));
        printDiagnostics(size);
#endif
        status = APIMemoryRequestInPartition(davinci_cmm_partition_tag, &tag, NO_DISCARD, size); /* second attempt */
#ifdef GRAPHICS_DEBUG
        DBG((CVR_MJR, MOD_MEM, " AFTER RETRY \n"));
        printDiagnostics(size);
#endif
    }

    if (status != OK)
    {
        tag = INVALID_DAVINCI_MEM_HANDLE;
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_allocateMoveableBlock(%d) failed even after 2nd attempt, Requesting Module:%d", size, user));
#ifdef GRAPHICS_DEBUG
        printDiagnostics(size);
#endif
    }

    return (DAVINCI_MEM_HANDLE) tag;
}

uint32_t daVinciHEAP_availableMoveableBlock(int size)
{
    MEMORY_TAG tag = 0;
    STATUS status = ERROR;

    DBG((CVR_API, MOD_MEM, "daVinciHEAP_availableMoveableBlock size = %d",size ));
#ifdef GRAPHICS_ALIGNMENT_PAGESIZE
    int alignment_factor = 2; /* leading + trailing alignment */
    size += alignment_factor * GRAPHICS_ALIGNMENT_PAGESIZE; /* wastage could be a maxium of 2 * PAGESIZE - TODO: See if CMI (CORE) can change */
#endif
    status = APIMemoryRequestInPartition(davinci_cmm_partition_tag, &tag, NO_DISCARD, size); /* first attempt */
    if(status != OK)
    {
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_availableMoveableBlock memory allocation failed status = %d",status ));
        /* Required memory is not available */
        status = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_MEM, "daVinciHEAP_availableMoveableBlock memory allocation success status = %d",status ));
        /* Required memory is available , release it and return TRUE */
        daVinciHEAP_releaseMoveableBlock((DAVINCI_MEM_HANDLE) tag);
        status = TRUE;
    }
    DBG((CVR_API, MOD_MEM, "daVinciHEAP_availableMoveableBlock Exit status = %d",status));
    return status;
}
 STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h)
{
    STATUS status = OK;
    if (APIMemoryReleaseInPartition(davinci_cmm_partition_tag,(MEMORY_TAG *) &h) != OK)
    {
        status = NOT_OK;
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_releaseMoveableBlock failed"));
    }
    return status;
}

#else
/* Compile this if Graphics doesn't use a dedicated CMM Partition - This is not recommended usage  - janakiramr@nds.com 28th Aug 2008 */

void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h)
{
    void *ret = NULL;
   APIMemoryLock((MEMORY_TAG) h, &ret);

    return ret;

}
STATUS daVinciHEAP_unlock(DAVINCI_MEM_HANDLE h)
{
    STATUS status;

    status = APIMemoryUnlock((MEMORY_TAG) h);
    return status;
}
int32_t daVinciHEAP_GetFreeCMM_Memory(uint32_t *free_mem)
{
    STATUS status = NOT_OK;

    MODULE_MEM_STATS module_mem_stats ={ 0 };
    MEMORY_MODULE module = APP_AND_ENG_MODULE;

    if (free_mem!=NULL )
    {
        APIModuleMemoryGetStats(module, &module_mem_stats);
        *free_mem = module_mem_stats.free_module_memory;
        status = OK;
    }
    return status;
}
int32_t daVinciHEAP_GetTotalCMM_Memory(uint32_t *total_mem)
{

    STATUS status = NOT_OK;
    MODULE_MEM_STATS module_mem_stats ={ 0 } ;
    MEMORY_MODULE module = APP_AND_ENG_MODULE;
    if(total_mem!=NULL)
    {
        APIModuleMemoryGetStats(module, &module_mem_stats);
        *total_mem=module_mem_stats.total_module_memory;
        status = OK;
    }
    return status;


}
int32_t daVinciHEAP_GetUnfragCMM_Memory(uint32_t  *unfrag_mem)
{

    STATUS status = NOT_OK;
    CMM_STATS stats = { 0 };

    if(  unfrag_mem!=NULL)
    {
        APIMemoryGetStats(&stats);
        *unfrag_mem=stats.unfrag_memory;
        status = OK;
    }

    return status;
}

DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size, int user)
{
    MEMORY_TAG tag = INVALID_DAVINCI_MEM_HANDLE;
    STATUS status = ERROR;

    status = APIMemoryRequest(&tag, NO_DISCARD, size);

    if (status != OK)
    {
        davinciHeap_ensureCMMMemory((uint32_t)size);
        status = APIMemoryRequest(&tag, NO_DISCARD, size);
    }

    if (status != OK)
    {
       DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_allocateMoveableBlock(%d) failed",size));
       tag = INVALID_DAVINCI_MEM_HANDLE;
    }

    return (DAVINCI_MEM_HANDLE) tag;
}

uint32_t daVinciHEAP_availableMoveableBlock(int size)
{
    MEMORY_TAG tag = 0;
    STATUS status = ERROR;
#ifdef GRAPHICS_ALIGNMENT_PAGESIZE
    int alignment_factor = 2; /* leading + trailing alignment */
    size += alignment_factor * GRAPHICS_ALIGNMENT_PAGESIZE; /* wastage could be a maxium of 2 * PAGESIZE - TODO: See if CMI (CORE) can change */
#endif
    DBG((CVR_API, MOD_MEM, "daVinciHEAP_availableMoveableBlock size = %d",size ));
    status = APIMemoryRequest(&tag, NO_DISCARD, size); /* first attempt */

    if(status != OK)
    {
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_availableMoveableBlock memory allocation failed status = %d",status ));
        /* Required memory is not available */
        status = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_MEM, "daVinciHEAP_availableMoveableBlock memory allocation success status = %d",status ));
        /* Required memory is available , release it and return TRUE */
        daVinciHEAP_releaseMoveableBlock((DAVINCI_MEM_HANDLE) tag);
        status = TRUE;
    }
    DBG((CVR_API, MOD_MEM, "daVinciHEAP_availableMoveableBlock Exit status = %d",status));
    return status;
}

STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h)
{
    STATUS status = OK;

    if( APIMemoryRelease((MEMORY_TAG *) &h) != OK)
    {
        status = NOT_OK;
        DBG((CVR_ERR, MOD_MEM, "daVinciHEAP_releaseMoveableBlock failed"));
    }
    return status;
}
#endif /* GRAPHICS_CMM_PARTITION_USED */

uint32_t davinciHeap_ensureCMMMemory(uint32_t size)
{
    /* Notify all the cache managers to free up some space */

    DBG((CVR_MJR, MOD_MEM, "davinciHeap_ensureCMMMemory(%d)", size));
    return DavinciCanvasCache_purgeUnused(size);
}


