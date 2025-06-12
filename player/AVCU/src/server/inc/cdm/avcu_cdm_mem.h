/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_MEM_H_
#define _AVCU_CDM_MEM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "avcu_cdm_config.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU CDM memory pool
 *
 * This function initialized AVCU CDM component memory pool.
 *
 *   @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_Init(void);


/*===========================================================================*/
/** @brief  Terminate AVCU CDM memory pool
 *
 * This function terminates AVCU CDM component memory pool.
 *
 *   @return       AVCU_CDM_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_Term(void);


/*===========================================================================*/
/** @brief    allocate block of size bytes from AVCU CDM memory pool
 *
 * This function allocates size bytes of memory
 *
 * @param size Size in bytes for the memory block to be allocated.
 *
 * @return Pointer to the allocated block, NULL if the block cannot
 *           be allocated.
 */
/*===========================================================================*/
void* AVCU_CDM_MEM_malloc(unsigned int    size);

/*===========================================================================*/
/** @brief    allocate block of size bytes from AVCU CDM memory pool and initialize to zero
 *
 * This function allocates (num_elements * size_each_element) bytes of memory
 *
 * @param num_elements Number of elements
 *
 * @param size_each_element Size in bytes for each element
 *
 * @return Pointer to the allocated block, NULL if the block cannot
 *           be allocated.
 */
/*===========================================================================*/
void* AVCU_CDM_MEM_calloc(unsigned int    num_elements, unsigned int    size_each_element);

/*===========================================================================*/
/** @brief    allocate aligned block of size bytes from AVCU CDM memory pool
 *
 * This function allocates aligned size bytes of memory
 *
 * @param size Size in bytes for the memory block to be allocated.
 *
 * @return Pointer to the allocated block, NULL if the block cannot
 *           be allocated.
 */
/*===========================================================================*/
void* AVCU_CDM_MEM_mallocAligned(unsigned int    size);


/*===========================================================================*/
/** @brief    free block of memory allocated from AVCU CDM memory pool
 *
 * This function frees a memory block which has been allocated with AVCU_CDM_malloc(z)() or
 * AVCU_CDM_realloc().
 *
 * @param ptr Pointer to the memory block which should be freed.
 *               NOTE : ptr = NULL is explicitly allowed.
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_CDM_MEM_free(void *ptr);

/*===========================================================================*/
/** @brief    realloc block of memory allocated from AVCU CDM memory pool
 *
 * This function realloc a memory block which has been allocated with AVCU_CDM_malloc(),
 *     and realloc it with given size
 *
 * @param ptr Pointer to the memory block, and size for the new block required.
 */
/*===========================================================================*/
void* AVCU_CDM_MEM_realloc(void *ptr, unsigned int    size);

/* Malloc function is different for client and server, so define it here */
#define AVCU_CDM_Cvt_Bin2Hex(pp_buffout, buffin, buffin_length)   \
    AVCU_CDM_Cvt_Bin2Hex_X((pp_buffout), (buffin), (buffin_length), AVCU_CDM_MEM_malloc)

#ifdef __cplusplus
}
#endif

#endif /*_AVCU_CDM_MEM_H_*/

