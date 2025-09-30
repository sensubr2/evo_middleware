/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  MPF
*  Task/Module Name    :  IPC Util
*  File Name           :  ipcutil_msg.h
*  Author              :  Selvakumar V
*  Originated          :  04/02/2013
*
*  Description         :  Header file for the API functions related to
*                      :  Messages (payloads) used for IPC.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/
#ifndef _IPCUTIL_MEMMAN_H_
#define _IPCUTIL_MEMMAN_H_


/*! Max length of the pool name string */
#define IPCUTIL_MEMMAN_MAX_POOL_NAME_LENGTH             64U

/*! Default pool name string */
#define IPCUTIL_MEMORY_POOL_DEFAULT_NAME            ("IPCUTIL_MEMORY_POOL")

/*! Default initial value of memory pool */
#define IPCUTIL_MEMORY_POOL_DEFAULT_INITIAL_SIZE    (512u*1024u)

/*! Default chunk size */
#define IPCUTIL_MEMORY_POOL_DEFAULT_CHUNK_SIZE      (128u*1024u)


/** @brief Initialize memory pool.
  * Initialize memory pool based on value fetched from config file or else passed default value.
  * @param[in] configFileSectionName Section name of the config [ipc.cfg] file.
  * @param[in] defaultPoolName Default Pool name.
  * @param[in] defaultPoolSize Default Pool size.
  * @param[in] defaultChunkSize Chunk size to grow the pool. (for future use)
  * @retval #MEMMAN_API_STATUS_OK
  * @retval #MEMMAN_API_STATUS_FAILURE
  * @retval #MEMMAN_API_STATUS_UNINITIALIZED
  * @note There can be only one memory pool created for IPCUtil component.
  */
SYSTEM_STATUS IPCUtil_MEMMAN_InitMemoryPool(const char *configFileSectionName,
    char * defaultPoolName, uint32_t defaultPoolSize, uint32_t defaultChunkSize);

/** @brief Allocate Memory
  * Get the Memory pool handle.
  * @param[in] None
  * @retval NULL in case of failure
  * @retval Valid pointer
  */
MEMMAN_API_MemoryPoolHandle *IPCUtil_MEMMAN_GetMemoryPoolHandle(void);

/** @brief Allocate Memory
  * Allocate Memory from memory pool.
  * @param[in] size Size of the requested memory.
  * @retval NULL in case of failure
  * @retval Valid pointer
  */
void *IPCUtil_MEMMAN_AllocStaticP(uint32_t size);


/** @brief Free Memory
  * Free pool memory.
  * @param[in] ptr Pointer of the memory which needs to be free.
  * @retval #MEMMAN_API_STATUS_OK
  * @retval #MEMMAN_API_STATUS_FAILURE
  * @retval #MEMMAN_API_STATUS_INVALID_PARAMETER
  */
SYSTEM_STATUS IPCUtil_MEMMAN_FreeStaticP(void *ptr);


/** @brief Destroy Memory Pool.
  * Destroy the memory pool.
  * @retval #MEMMAN_API_STATUS_OK
  * @retval #MEMMAN_API_STATUS_FAILURE
  */
SYSTEM_STATUS IPCUtil_MEMMAN_TermMemoryPool(void);




#endif /*_IPCUTIL_MEMMAN_H_*/

