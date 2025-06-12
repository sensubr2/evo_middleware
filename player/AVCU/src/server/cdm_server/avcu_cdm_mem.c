/*
  Copyright (c) NDS Limited 2016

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
 * implements memory allocation routines used by AVCU_CDM sub component,
 * for fusion product
 */

#include <string.h>
#include <stdlib.h>

#include "memman_api.h"

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_mem.h"

/* AVCU CDM segment ID for DIAG */
extern uint32_t                 gAvcuCdmSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmSegmentId

#define AVCU_CDM_MEMALIGN_BYTES      (uint32_t)((uint32_t) 1U << 2U) /* Will result in 4 byte alignment */

/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_Init(void)
{
    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_Init");

    return AVCU_CDM_API_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_Term(void)
{
    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_Term");

    return AVCU_CDM_API_STATUS_OK;
}

/*===========================================================================*/
void* AVCU_CDM_MEM_malloc(unsigned int    size)
{
    void *item = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_malloc");

    item = malloc(size);
    COND_CHECK_REPORT_ERR_CDM((item != NULL), ("failed to allocate mem block, size=%d", size));

    return (item);
}

void* AVCU_CDM_MEM_mallocAligned(unsigned int    size)
{
    void *item = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_mallocAligned");

    item = memalign(AVCU_CDM_MEMALIGN_BYTES, size);
    COND_CHECK_REPORT_ERR_CDM((item != NULL), ("failed to allocate mem block, size=%d", size));

    return (item);
}

/*===========================================================================*/
void* AVCU_CDM_MEM_calloc(unsigned int    num_elements, unsigned int    size_each_element)
{
    void *item = NULL;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_calloc");

    item = calloc(num_elements, size_each_element);
    COND_CHECK_REPORT_ERR_CDM((item != NULL), ("failed to allocate mem block, size=%d", (num_elements * size_each_element) ));

    return (item);
}

/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_free(void *ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_free");

    free(ptr);

    return status;
}

/*===========================================================================*/
void* AVCU_CDM_MEM_realloc(void *ptr, unsigned int    size)
{
    DIAG_DECLARE_FUNCTION("AVCU_CDM_MEM_realloc");

    return realloc(ptr, size);
}

