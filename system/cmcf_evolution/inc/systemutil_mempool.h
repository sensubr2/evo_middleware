/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 */

#ifndef _SYSTEMUTIL_MEMPOOL_H_
#define _SYSTEMUTIL_MEMPOOL_H_

#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"

#include "systemutil_common.h"

#ifdef SYSTEMUTIL_TRUSTED_CLIENT
#define SYSTEMUTIL_THR_TRUSTED_CLIENT
#endif

#ifdef __cplusplus
extern  "C"
{
#endif

/**
 * @ingroup SYSTEMUTIL_THR 
 * 
 * @{
 */

/*****************************************************************************/
/*** D E F I N E S ***********************************************************/
/*****************************************************************************/

/**
 * @brief Maximum thread name length
 */
#define SYSTEMUTIL_MEMPOOL_PREFIX_MAX_NAME_SIZE    (16U)

/**
 * @brief Maximum length for a process name string
 */
#define SYSTEMUTIL_MEMPOOL_SECTION_NAME "SYSTEMUTIL_MEMORY"

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/** 
 * @brief Allows clients to create a memory pool with different pool sizes per process
 *
 *    @param[in/out] memoryPoolHandle	A pointer to a MEMMAN_API_MemoryPoolHandle, 
 *    					for a successful call, the memory pool handle 
 *					to be returned.
 *    @param[in] configFileName		A pointer to the config file name.
 *   					This must be a valid config file.
 *    @param[in] poolPrefix		The identifying of the memory pool required. 
 *    					This will be prefixed to the '_NAME', '_SIZE' and '_FLAGS' keywords.
 *    @param[in] appendProcessName	If true the process name will be concatenated to 'SYSTEMUTIL_MEMORY_' 
 *    					to provide the section name in the config file. 
 *					If false 'SYSTEMUTIL_MEMORY' will be used as is for the section name.
 *  
 *    @retval #SYSTEMUTIL_STATUS_OK		if request is successful, or if the pool already exists.
 *    @retval #SYSTEMUTIL_STATUS_NO_MORE_MEMORY	not enough memory was available to create the pool.
 *    @retval #SYSTEMUTIL_STATUS_FAILED		if the section requested does not exist, or
 *    @retval #SYSTEMUTIL_STATUS_FAILED		if the keyword 'my_pool_prefix_NAME' does not exist, or 
 *    @retval #SYSTEMUTIL_STATUS_FAILED		if the keyword 'my_pool_prefix_SIZE' does not exist, or
 *    @retval #SYSTEMUTIL_STATUS_FAILED		if the keyword 'my_pool_prefix_FLAGS' does not exist. 
 *
 *    @pre SYSTEMUTIL_THR_Init() must have been called beforehand.
 *    @pre MEMMAN_API_Init() must have been called beforehand.
 *    @pre SYSTEMCONFIG_Init() must have been called beforehand.
 *
 *    @pre If appendProcessName is true then a call to SYSTEMUTIL_THR_SetProcessName() must have been made
 *         beforehand. SystemUtil usually calls this function at process start-up.
 *
 *    @post If successful a memory pool with the parameters defined in the config file will be created, 
 *    @post SYSTEMUTIL_THR_DestroyMemoryPool() should be called afterwards.
 *
 *    @par	To create the memory pool the following values need to be in the config file whose name is passed 
 *		to this function.
 *    
 *    @par	Note that you will need one section for each process the pool needs to be created in.
 *
 *    @code
 *    ; my_comp.cfg
 *    [SYSTEMUTIL_MEMORY_a_process_name]
 *    my_pool_prefix_NAME="comp_pool_name"
 *    my_pool_prefix_SIZE=XXXXX
 *    my_pool_prefix_FLAGS=0
 *
 *    [SYSTEMUTIL_MEMORY_b_process_name]
 *    my_pool_prefix_NAME="comp_pool_name"
 *    my_pool_prefix_SIZE=YYYYY
 *    my_pool_prefix_FLAGS=0
 *
 *    @endcode
 *
 *    @par	Where:
 *		- my_pool_prefix_NAME is the name MEMMAN will give the pool, or the name of the pool already created.
 *	    	- my_pool_prefix_SIZE is the initial pool size in bytes.
 *	    	- my_pool_prefix_FLAGS are the flags required by MEMMAN.
 * 
 *    @deprecated SYSTEMUTIL_THR_CreateMemoryPool() is deprecated. Use SYSTEMUTIL_TBX_MPOOL_Create() instead.
 */

    extern SYSTEM_STATUS SYSTEMUTIL_THR_CreateMemoryPool(MEMMAN_API_MemoryPoolHandle **
                                                         memoryPoolHandle,
                                                         const char *configFileName,
                                                         const char *poolNamePrefix,
                                                         bool appendProcessName);

/** 
 * @brief Allows clients to destroy a memory pool created by calling SYSTEMUTIL_THR_CreateMemoryPool() function.
 *       
 *    @param[in] memoryPoolHandle A pointer to a valid MEMMAN_API_MemoryPoolHandle (returned by SYSTEMUTIL_THR_CreateMemoryPool() call).
 *
 *    @pre SYSTEMUTIL_THR_CreateMemoryPool() must have be called beforehand.
 *    
 *    @post SYSTEMUTIL_THR_Term() should be called afterwards.
 *    @post MEMMAN_API_Term() should be called afterwards.
 *    @post SYSTEMCONFIG_Term() should be called afterwards.
 *
 *    @retval #SYSTEMUTIL_STATUS_OK		if request is successful, memory pool is destroyed.
 *    @retval #SYSTEMUTIL_STATUS_FAILED 		if the memory pool is invalid.
 *
 *    @deprecated SYSTEMUTIL_THR_DestroyMemoryPool() is deprecated. Use SYSTEMUTIL_TBX_MPOOL_Destroy() instead.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_THR_DestroyMemoryPool(MEMMAN_API_MemoryPoolHandle *
                                                          memoryPoolHandle);

/** @} */

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_MEMPOOL_H_ */
