/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/* Intermodule includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_libc.h"
#include "memman_api.h"
#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "mem_defs.h"


#define LONG_MAX ( 0x7FFFFFFF)

typedef int cmp_t(const void *, const void *);

/* Extern Function Decelerations */
extern void qsort(void *aa, size_t n, size_t es, int (*cmp)(const void *, const void *));

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
uint32_t MemGetMemorySize(MEMMAN_API_MemoryPoolHandle * pool,
                    MEMMAN_API_MemInfo infoType);
#endif

SYSTEM_STATUS LIBC_qSort(void *base,
                                    uint32_t nbelem,
                                        uint32_t width,
                                    SYSTEMUTIL_LIBC_qSortCompareFunc_t compare);

/* Changed from SYSTEMUTIL_LIBC_qSort =>  LIBC_qSort .
This need to be removed once this interface gets added to CMCF */

SYSTEM_STATUS LIBC_qSort(void *base,
                                    uint32_t nbelem,
                                        uint32_t width,
                                    SYSTEMUTIL_LIBC_qSortCompareFunc_t compare)
{
    if ((base == NULL) || (compare == NULL))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    qsort(base, (size_t) nbelem, (size_t) width, (cmp_t *) compare);

    return SYSTEMUTIL_STATUS_OK;
}


#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
/*===========================================================================*/
/**
 * \brief Returns the memory statistics for the partition as requestesd.
 *
 * \param[out] None
 * \return returns the statistics as requested. 0 if any error occurs
 *
 */
/*===========================================================================*/

/* Changed from MEMMAN_API_GetMemorySizeP =>  MEMMAN_GetMemorySizeP .
This need to be removed once this interface gets added to CMCF */

uint32_t MEMMAN_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle * pool, MEMMAN_API_MemInfo infoType)
{
    uint32_t result;

    if (pool != NULL)
    {
        if ((infoType <= MEMMAN_API_MemInfoUNDEF) || (infoType >= MEMMAN_API_MemInfoLastValue))
        {
            result = 0U;
        }
        else
        {
            result = MemGetMemorySize(pool, infoType);
        }
    }
    else
    {
        result = 0U;
    }

    return result;
}


/**   @brief Get memory size information
      @param[in] infoType type of the information requested
      @return returns a memory size

      Get memory size information.
*/
uint32_t MemGetMemorySize(MEMMAN_API_MemoryPoolHandle * pool, MEMMAN_API_MemInfo infoType)
{
    uint32_t result = 0U;
    CMM_STATS cmm_stats;

    do
    {
        if (pool == NULL)
        {
            result = 0U;
            break;
        }

        if ((infoType <= MEMMAN_API_MemInfoUNDEF) || (infoType >= MEMMAN_API_MemInfoLastValue))
        {
            return 0U;
            break;
        }

        if ( APIMemoryGetStatsInPartition((PARTITION_TAG)pool->partition_tag, &cmm_stats) != OK )
        {
            result = 0U;
            break;
        }


        switch (infoType)
        {
                case MEMMAN_API_MemInfoPoolTotalSize:
                    result =(uint32_t)(pool->maxSize);
                    break;

                case MEMMAN_API_MemInfoPoolFreeSize:
                    result = (uint32_t) cmm_stats.total_free_memory;
                    break;

                case MEMMAN_API_MemInfoBlockHeaderSize:
                    result = 0U; /* CMM doesn't expose the block size in Evolution */
                    break;
                case MEMMAN_API_MemInfoMaxAllocatedSize:
                    result = (uint32_t) (pool->maxSize - cmm_stats.total_free_memory);
                    break;
                default:
                    break;
        }
    } while ( 0 );

    return result;
}
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */
