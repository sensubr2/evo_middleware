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

#ifndef _AVCU_MEM_H_
#define _AVCU_MEM_H_

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief  Initialize AVCU memory pool
 *
 * This function initialized AVCU component memory pool.
 *
 *   @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_MEM_Init(void);


/*===========================================================================*/
/** @brief  Terminate AVCU memory pool
 *
 * This function terminates AVCU component memory pool.
 *
 *   @return       AVCU_API_STATUS_OK if successful, other value in failure
 */
/*===========================================================================*/
SYSTEM_STATUS AVCU_MEM_Term(void);


/*===========================================================================*/
/** @brief	allocate block of size bytes from AVCU memory pool
 *
 * This function allocates size bytes of memory
 *
 * @param size Size in bytes for the memory block to be allocated.
 *
 * @return Pointer to the allocated block, NULL if the block cannot
 * 		  be allocated.
 */
/*===========================================================================*/
void* AVCU_MEM_malloc(unsigned int	size);

/*===========================================================================*/
/** @brief	allocate aligned block of size bytes from AVCU memory pool
 *
 * This function allocates size bytes of memory
 *
 * @param size Size in bytes for the memory block to be allocated.
 * @param alignment Required alignment of the memory block
 *
 * @return Pointer to the allocated block, NULL if the block cannot
 * 		  be allocated.
 */
/*===========================================================================*/
void* AVCU_MEM_mallocAligned(unsigned int    size, unsigned int alignment);

/** @brief    allocate block of size bytes from AVCU memory pool and initialize to zero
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
void* AVCU_MEM_calloc(unsigned int    num_elements, unsigned int    size_each_element);

/*===========================================================================*/
/** @brief	free block of memory allocated from AVCU memory pool
 *
 * This function frees a memory block which has been allocated with AVCU_malloc(z)() or
 * AVCU_realloc().
 *
 * @param ptr Pointer to the memory block which should be freed.
 * 			  NOTE : ptr = NULL is explicitly allowed.
 */
/*===========================================================================*/
void AVCU_MEM_free(void *ptr);

/*===========================================================================*/
/** @brief	realloc block of memory allocated from AVCU memory pool
 *
 * This function realloc a memory block which has been allocated with AVCU_malloc(),
 * 	and realloc it with given size
 *
 * @param ptr Pointer to the memory block, and size for the new block required.
 */
/*===========================================================================*/
void* AVCU_MEM_realloc(void *ptr, unsigned int	size);


#ifdef __cplusplus
}

/**
 * The derived class is dynamically allocatable and new and delete operations
 * for the class will be provided by this public base class.
*/
class AVCUAllocation
{
    public:
        /**
         * Allocator for this class.
         * @param s The size of the allocation.
         */
        void *operator new(size_t size)
        {
            return AVCU_MEM_malloc(size);
        }

        /**
         * Array allocator for this class.
         * @param s The size of the allocation.
         */
        void *operator new[](size_t size)
        {
            return AVCU_MEM_malloc(size);
        }

        /**
         * Placement allocator for this class.
         * @param s The size of the allocation.
         */
        void *operator new(size_t size, char*& allocatedMem)
        {
            return allocatedMem;
        }

        /**
         * Deallocator for this class.
         * @param p A pointer to the parameter to free.
         */
        void operator delete(void *ptr)
        {
            AVCU_MEM_free(ptr);
        }

        /**
         * Array deallocator for this class.
         * @param p A pointer to the parameter to free.
         */
        void operator delete[](void *ptr)
        {
            AVCU_MEM_free(ptr);
        }

        /**
         * Placement deallocator for this class.
         * @param p A pointer to the parameter to free.
         */
        void operator delete(void *ptr, char*& allocatedMem)
        {
            AVCU_MEM_free(allocatedMem);
        }

    protected:
        /**
         * A protected non-virtual destructor.
         * Caller cannot destroy object from this base class directly.
         */
        ~AVCUAllocation() {}
};

#endif

#endif /*_AVCU_MEM_H_*/

