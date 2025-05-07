/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffscache.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  31/08/2005
*
*  Description         :  FFS Write Cache Support
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.1  $$Author:   mohammedn  $$Date:   Jun 22 2007 16:16:52  $
*
*****************************************************************************/

#ifdef FFS_USED

/* ANSI includes */
#include <string.h> /* for memcpy */

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_cfg.h"



/******************************************
 *
 * Constants
 *
 ******************************************/

/* The number of system ticks before a write cache timeout occurs. */
#define FFS_WRITE_CACHE_TIMEOUT (100 * 10)

/* The cache counters must be mutex protected as they are changed from two
 * different tasks. */
#define LOCK_CACHE_COUNTERS()   { UBYTE ubError; OSSemPend(f_cache_mutex, OS_NO_TIMEOUT, &ubError); }
#define UNLOCK_CACHE_COUNTERS() (void)OSSemPost(f_cache_mutex)


/******************************************
 *
 * Global Variables
 *
 ******************************************/

/******************************************
 *
 * Local Variables
 *
 ******************************************/

/* The write cache buffer */
static UBYTE f_cache[FFS_CACHE_SIZE];
static ULONG f_write_p = 0;
static ULONG f_read_p = 0;
static ULONG f_rw_count = 0;

static OS_EVENT *f_cache_full_sema4 = 0;
static OS_EVENT *f_cache_mutex = 0;


/******************************************
 *
 * Local Functions
 *
 ******************************************/

static FFS_ERROR f_GetCacheBlock(UBYTE **ptr_p, ULONG *length_p);
static ULONG f_GetCacheSpace(void);



/****************************************************************************
 *
 *  Function Name : ffs_InitWriteCache
 *  Description   : Initialises the write cache sub-component.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_InitWriteCache(void)
{
    /* Ensure the one-time initialisation of the write cache full
     * semaphore object. */

    if (f_cache_full_sema4 == 0)
    {
        f_cache_full_sema4 = OSSemCreate(1);
    }

    if (f_cache_mutex == 0)
    {
        f_cache_mutex = OSSemCreate(1);
    }
}


/****************************************************************************
 *
 *  Function Name : ffs_WriteCache
 *  Description   : Copies a block of data to the write cache and then posts
 *                  the write operation event to the FFS task.
 *
 *                  This ensures that writes are asynchronous.
 *
 *                  If the write cache is full, this function will block for
 *                  some time (?) waiting for space to appear.
 *
 *                  This function is called by the public API function
 *                  FFS_WriteFile().
 *
 *  Arguments In  : file_id         File identifier.
 *                  offset          The byte offset into the file
 *                  length          The length of the block.
 *                  data            File data.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Cache/task queue full after
 *                                         timed wait.
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteCache(const USHORT file_id, const ULONG offset,
                         const UBYTE *data, const ULONG length)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG length_remaining = length;
    UBYTE *src_ptr = (UBYTE*)data;
    ULONG this_offset = offset;
    FFS_ERROR err=FFS_ERR_OK;
    FFS_EVENT_STRUCT_WRITE write_event;

    FFS_APIENTER(("ffs_WriteCache(file_id=%d, offset=%d, data=0x%08x, length=%d)", file_id, offset, data, length));

    while (length_remaining > 0)
    {
        UBYTE *cache_dest;
        ULONG cache_len;

        /* Get the largest cache block available */
        ret = f_GetCacheBlock(&cache_dest, &cache_len);
        if (ret == FFS_ERR_OK)
        {
            /* Limit the cache write */
            if (cache_len > length_remaining)
            {
                cache_len = length_remaining;
            }

            (void)memcpy(cache_dest, src_ptr, cache_len);

            /* Notify that 'n' bytes have been placed in cache */
            ffs_AdvanceCacheWritePos(cache_len);

            /* Create write operation event and post to FFS task. */
            write_event.operation = eFFS_WRITE;
            write_event.file_id = file_id;
            write_event.buffer = cache_dest;
            write_event.offset = this_offset;
            write_event.length = cache_len;
            write_event.ret=&err;
            ret = ffs_SyncPostOperation(&write_event, sizeof(write_event));
            /* Nazeel : The FFS being higher priority will deschedule the current task
                    and write happens synchronously */
            if (ret != FFS_ERR_OK)
            {
                ret = FFS_ERR_OUT_OF_SPACE;
                break;
            }

            if(err != FFS_ERR_OK) /* added by nazeel to check write happened ok */
            {
                ret=err;
                break;
            }

            /* Update the source length and pointer */
            length_remaining -= cache_len;
            src_ptr += cache_len;
            this_offset += cache_len;
        }
        else
        {
            ret = FFS_ERR_OUT_OF_SPACE;
            break;
        }
    }

    FFS_APIEXIT(("ffs_WriteCache ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : f_GetCacheSpace
 *  Description   : Gets the number of free bytes available in the cache.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The free bytes in the cache.
 *
 ******************************************************************************/
ULONG f_GetCacheSpace(void)
{
    ULONG ret;

    LOCK_CACHE_COUNTERS();

    if (f_rw_count == 0)
    {
        /* Cache is empty */
        ret = FFS_CACHE_SIZE;
    }
    else
    {
        /* Calculate size allowing for ring buffer pointer wraps. */
        ret = ((f_read_p + FFS_CACHE_SIZE) - f_write_p) % FFS_CACHE_SIZE;
    }

    UNLOCK_CACHE_COUNTERS();

    return ret;
}


/****************************************************************************
 *
 *  Function Name : f_GetCacheBlock
 *  Description   : Gets a free block of memory from the cache buffer.
 *
 *  Arguments In  : ptr_p       Pointer to pointer which receives the
 *                              address of the cache block.
 *                  length_p    Receives the length of the cache block.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - No cache block became available within
 *                                    the write cache timeout period.
 *
 ******************************************************************************/
FFS_ERROR f_GetCacheBlock(UBYTE **ptr_p, ULONG *length_p)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG cache_space;

    cache_space = f_GetCacheSpace();

    /* Cache full? */
    while (cache_space == 0)
    {
        UBYTE ubError;

        FFS_LOG(("Blocking on full cache write"));

        /* Acquire the semaphore now the cache is full.  */
        OSSemPend(f_cache_full_sema4, FFS_WRITE_CACHE_TIMEOUT, &ubError);
        if (ubError == OS_TIMEOUT)
        {
            ret = FFS_ERR_TIMEOUT;
            break;
        }

        cache_space = f_GetCacheSpace();
    }

    if (ret == FFS_ERR_OK)
    {
         ULONG wrap_point = FFS_CACHE_SIZE - f_write_p;
        USHORT align;                            /*nazeel : added for cache alignment */
        align=( f_write_p)%FFS_DATA_ALIGNMENT;    /* there was a problem when writing odd no of data
                                            to FFS.It was an allign ment issue. Align the cache to multiple of DWORD. */
        if(align)
        {
            align=FFS_DATA_ALIGNMENT-align;
        }
        *ptr_p = f_cache + f_write_p+align;
        f_write_p+=align;/* Write pointer align*/
        f_read_p+=align;/* read pointer align.. careful.. for async writing code need to modified */
        if (wrap_point < cache_space)
        {
            *length_p = (wrap_point-align);
        }
        else
        {
            *length_p = cache_space;
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_AdvanceCacheWritePos
 *  Description   : Advances the cache write position by a number of
 *                  bytes.  Wraps in the cache buffer are handled automatically.
 *
 *                  This function is called after data has been written into
 *                  the cache.
 *
 *  Arguments In  : byte_length     The number of bytes to advance.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_AdvanceCacheWritePos(ULONG byte_length)
{
    FFS_LOG(("Advancing cache write pos by %d bytes", byte_length));

    LOCK_CACHE_COUNTERS();
    f_rw_count++;
    f_write_p = (f_write_p + byte_length) % FFS_CACHE_SIZE;
    UNLOCK_CACHE_COUNTERS();
}


/****************************************************************************
 *
 *  Function Name : ffs_AdvanceCacheReadPos
 *  Description   : Advances the cache read position by a number of
 *                  bytes.  Wraps in the cache buffer are handled automatically.
 *
 *                  This function is called after data has been read from
 *                  the cache.
 *
 *  Arguments In  : byte_length     The number of bytes to advance.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_AdvanceCacheReadPos(ULONG byte_length)
{
    FFS_LOG(("Advancing cache read pos by %d bytes", byte_length));

    LOCK_CACHE_COUNTERS();
    f_read_p = (f_read_p + byte_length) % FFS_CACHE_SIZE;
    f_rw_count--;
    UNLOCK_CACHE_COUNTERS();

    /* Release any task waiting to write to cache. */
    (void)OSSemPost(f_cache_full_sema4);
}

#endif /*FFS_USED*/

