/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
 * implements memory allocation routines used by AVCU component,
 * for fusion product
 */

#include <string.h>

#ifdef AVCU_STANDALONE
#include "avcu_wrapper.h"
#else
#include "memman_api.h"
#endif

#include "avcu_common.h"
#include "avcu_server_common.h"
#include "avcu_config.h"
#include "avcu_mem.h"


#define AVCU_MEMALIGN_BYTES      (uint32_t)((uint32_t) 1U << 2U) /* Will result in 4 byte alignment */
/* for memman */
static MEMMAN_API_MemoryPoolHandle *pMemPool = NULL;

/*===========================================================================*/
SYSTEM_STATUS AVCU_MEM_Init(void)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;
    uint32_t            flags                 = 0U;
	uint32_t			poolSize			  = 0U;
    char               *poolName = NULL;

	DIAG_DECLARE_FUNCTION("AVCU_MEM_Init");

	stat = MEMMAN_API_Init();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to init FUSION MEMMAN component, stat=%#x", stat));

	/* Get memory pool patameters from config manager */
	stat = 	AVCU_CONFIG_GetMemPoolParams(&poolName, &flags, &poolSize);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to get memory pool parameters, stat=%#x", stat));

	/* configure memory pool */
	stat = MEMMAN_API_MemoryPoolCreateP(
		&pMemPool,						 /* Mem pool handle */
		poolName,						 /* name of memory pool */
		flags,							 /* flags (reserved for future use) */
		NULL,							 /* Let MemMan decide address */
		poolSize,						 /* chunk size is given size */
		MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* no need to grow */
		0U);							 /* given size is max size */
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to create memory pool, size=%d, stat=%#x", poolSize, stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_MEM_Term(void)
{
	SYSTEM_STATUS       stat = AVCU_API_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("AVCU_MEM_Term");

	stat = MEMMAN_API_Term();
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to terminate FUSION MEMMAN component, stat=%#x", stat));

	stat = AVCU_API_STATUS_OK;
	EXCEPTION_HANDLER;
	return stat;
}

/*===========================================================================*/
void* AVCU_MEM_malloc(unsigned int	size)
{
	void		   *item = NULL;

	DIAG_DECLARE_FUNCTION("AVCU_alloc");

	item = MEMMAN_API_AllocStaticP (pMemPool, size);
	COND_CHECK_ABORT_REPORT_ERR((item != NULL), ("failed to allocate mem block, size=%d", size));
	
	EXCEPTION_HANDLER;
	return (item);
}

void* AVCU_MEM_calloc(unsigned int    num_elements, unsigned int    size_each_element)
{
    void *item = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_MEM_calloc");

    item = MEMMAN_API_CallocStaticP (pMemPool, num_elements, size_each_element);
    COND_CHECK_ABORT_REPORT_ERR((item != NULL), ("failed to allocate mem block, size=%d", (num_elements * size_each_element) ));

    EXCEPTION_HANDLER;
    return (item);
}

void* AVCU_MEM_mallocAligned(unsigned int    size, unsigned int alignment)
{
    void *item = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_MEM_mallocAligned");

    item = MEMMAN_API_AllocStaticAlignP(pMemPool, size, alignment);
    COND_CHECK_ABORT_REPORT_ERR((item != NULL), ("failed to allocate aligned mem block, size=%d", size));

    EXCEPTION_HANDLER;
    return (item);
}


/*===========================================================================*/
void AVCU_MEM_free(void *ptr)
{
	SYSTEM_STATUS stat;

	DIAG_DECLARE_FUNCTION("AVCU_free");

	stat = MEMMAN_API_FreeStaticP(pMemPool, ptr);
	STAT_CHECK_ABORT_REPORT_ERR(stat, ("failed to free ptr, address=%#x, stat=%#x", ptr, stat));

	EXCEPTION_HANDLER;
	return;
}

/*===========================================================================*/
void* AVCU_MEM_realloc(void *ptr, unsigned int	size)
{
	return MEMMAN_API_ReallocStaticP(pMemPool, ptr, size);
}


