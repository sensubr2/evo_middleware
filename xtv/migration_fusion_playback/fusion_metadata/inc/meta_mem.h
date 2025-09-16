/*===========================================================================*/
/** @mainpage meta_mem.h -- Meta memory management include file
 *
 * This file contains definitions for access to Meta data memory management.
 *
 * Copyright (C) 2011 NDS.  All rights reserved.
 *
 * @author Moshe Ben-Ami
 *
 * @date 17/01/2011
 *
 *
 */
/*===========================================================================*/
#ifndef META_MEM_H
#define META_MEM_H

#include "meta_def.h"
#include "meta_utl.h"

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMemoryInit(void);
/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *	 @return META_SUCCESS if successful, failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMemoryShutdown(void);

/*===========================================================================*/
/** @brief Get request to "save" memory for connection type
 *
 *	 
 *	during the init of the stb, all the memory client (of mdi) request all the 
 *	memory that they will need for all the connection types.
 *	This mechanism let as to know during the init of the stb the memory needs.
 *	this module also knows the number of connection per type (recording/play).
  *
 *	 @param[in]  memoryConnectionType		memory connection type
 *						
 *	 @param[in] allocSize					the needed allocation size
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemRequest	(META_MEMORY_CONNECTION_TYPE memoryConnectionType, XULONG allocSize);

/*===========================================================================*/
/** @brief Allocate a block of memory
 *
 *	 This function allocates a block of memory of the specified size.  A block is
 *	 taken from the free list of blocks of that size; if none is available, a new
 *	 one is allocated by calling MetaMwMemAlloc.  If there is no header for blocks
 *	 of that size, one is allocated.
 *
 *	 @param[in]  minAlloc				minimum number of bytes in the block
 *						
 *	 @param[out] ppBuffer				-> allocated block, if META_SUCCESS
 *
 *	 @return META_SUCCESS if block allocated,failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemAlloc	(XULONG					allocSize,
							 META_CONTEXT			metaContext,
							 void				  **ppBuffer);

#ifdef META_MEMORY_DEBUG
/*===========================================================================*/
/** @brief calling MetaMemAlloc and adding debug informantion
 */
/*===========================================================================*/
META_STATUS MetaMemAllocDebug(	XULONG					allocSize,
								META_CONTEXT			metaContext,
								void					**ppBuffer,
								const char 				*fileName,
								const char				*functionName,
								const int 				lineNum);
#endif

/*===========================================================================*/
/** @brief free a block of memory
 *
 *	 This function frees a block of memory allocated by MetaMemAlloc, returning it
 *	 to the free list for its size.  The function also clears the user pointer to
 *	 the block, to help prevent erroneous use of the block later on.
 *
 *	 @param[in]  metaContext			the meta connection that used this memory
 *
 *	 @param[in]  ppBuffer				-> location of pointer to block
 *						
 *	 @param[out] ppBuffer				NULL
 *
 *	 @return META_SUCCESS if memory freed,failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemFree		(META_CONTEXT			metaContext,
							void				  **ppBuffer);

#ifdef META_MEMORY_DEBUG
/*===========================================================================*/
/** @brief calling MetaMemFree and adding debug informantion
 */
/*===========================================================================*/
META_STATUS MetaMemFreeDebug(	META_CONTEXT	metaContext,
								void			**ppBuffer,
								const char		*fileName,
								const char		*functionName,
								const int		lineNum);
#endif

#ifndef META_MEMORY_DEBUG
#define META_MEM_ALLOC(allocSize, metaContext, ppBuffer) MetaMemAlloc((allocSize), (metaContext), (ppBuffer))
#define META_MEM_FREE(metaContext, ppBuffer) MetaMemFree((metaContext), (ppBuffer))
#else
#define META_MEM_ALLOC(allocSize, metaContext, ppBuffer) MetaMemAllocDebug(allocSize, metaContext, ppBuffer, __FILE__,__FUNCTION__,__LINE__)
#define META_MEM_FREE(metaContext, ppBuffer) MetaMemFreeDebug(metaContext, ppBuffer,__FILE__,__FUNCTION__,__LINE__)
#endif


/*===========================================================================*/
/** @brief Allocate All the memory an dsplite it to the needed sizes
 *
 *	 calculate the memory needs according to the requests that received 
 *	 earlier and to the number of connection (per type - record/play etc).
 *	 allocate a big memory chunk and split it to many buffers in the needed sizes.
 *	 all the buffers will be "free" and ready to be allocated
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemAllocAllBuffers	(void);

/*===========================================================================*/
/** @brief Allocate a context for the module
 *
 *	Allocate a context for this module, the connection type is used to know the memory limits (max number of connection,
 *	memory needs)
 *
 *	 @param[in]  metaContext					metadata context
 *						
 *	 @param[in]  memoryConnectionType			memory connection type
 *
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemAllocateContext (META_CONTEXT metaContext, META_MEMORY_CONNECTION_TYPE memoryConnectionType);

/*===========================================================================*/
/** @brief Deallocate a context for the module
 *
 *	 @param[in]  metaContext					metadata context
 *						
 *	 @return META_SUCCESS if successful, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMemDeallocateContext (META_CONTEXT metaContext);


/*===========================================================================*/
/** @brief Update memory connection type according to current action type
*	of an already open context
*
*	Assumption: Context Semaphore is already acquired.
*
*	 @param[in]  metaContext			metadata context
*						
*	 @param[in]  actionType				
*
*	 @return META_SUCCESS if successful, failure status if not
*/
/*===========================================================================*/
META_STATUS MetaMemUpdateMemoryConnectionType (META_CONTEXT			metaContext, 
											   META_ACTION_TYPE		actionType);

/*===========================================================================*/
/** @brief update to max buffer of the recording descriptor
 *
 *	we need to know the size of the biggest descriptor size (there are two: mti & mta)
 *	during writing (record / gc / pdl), since in case of flush, a backup of the descriptor may
 *	have occurred, and a memory of the size of the buffer will allocated.
 *	to avoid fragmantation, and saving the need to allocate a buffer for each of the descriptor
 *	We ignor the xmd since it exist complitey in its buffer, so there is no need in new buffer for flush
 *
 *	 @param[in]  bufferSize				size of descriptor buffer
 */
/*===========================================================================*/
void MetaMemUpdateMaxRecordDescriptorSize (XULONG bufferSize);

/*===========================================================================*/
/** @brief retriving to max buffer of the recording descriptor
 *
 *	pls see the documentation of MetaMemUpdateMaxRecordDescriptorSize.
 *
 *	 @param[out] pBufferSize			-> size of descriptor buffer
 */
/*===========================================================================*/
void MetaMemGetMaxRecordDescriptorSize (XULONG *bufferSize);

/*===========================================================================*/
/** @brief Show status of Meta memory
 *
 *  This function is called, for test purposes, to show the memory status.
 */
/*===========================================================================*/
void MetaMemStat (void);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert memory connection to a string
 *
 *	 @param[in]		memoryConnection			
 *
 *   @return		the memoryConnection, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaMemConnectionTypeToString(META_MEMORY_CONNECTION_TYPE memoryConnectionType);
#endif

#endif

