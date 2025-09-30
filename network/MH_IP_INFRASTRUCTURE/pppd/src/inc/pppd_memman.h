/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd memman 
 * This file contains the internal structures and API's of memman for client and server. 
 *  
 *	 
 * @author Karim sayed 
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author Dinesh M. Bhoyar
 * @version 1.1.0
 * @date 21/10/2008
 */

#ifndef PPPD_MEMMAN_H_
#define PPPD_MEMMAN_H_

#include <memman_api.h>
#include <systemutil_dlist.h>

#define MAX_NUMBER_ELEMENTS 128 
#define ELEMENT_INCR 32 

MEMMAN_API_MemoryPoolHandle * PPPD_CLIENT_MemoryPool; /*!< @brief MEMMAN Pool handle for PPPD for Client*/
#define PPPD_CLIENT_ALLOC(SIZE)          MEMMAN_API_AllocStaticP(PPPD_CLIENT_MemoryPool, SIZE) /*!< @brief Allocate a static block, in non-default memory pool for PPPD Client*/
#define PPPD_CLIENT_FREE(HDL)            MEMMAN_API_FreeStaticP(PPPD_CLIENT_MemoryPool, HDL) /*!< @brief Free a static block, in non-default memory pool for PPPD Client*/
#define PPPD_CLIENT_REALLOC(HDL, SIZE)   MEMMAN_API_ReallocStaticP(PPPD_CLIENT_MemoryPool, HDL, SIZE); /*!< @brief  Change the size of a static block, in non-default memory pool for Client*/

/* Sysutil specific information*/
#define PPPD_CONFIG_FILE_NAME "pppd.cfg" /*!< @brief MEMMAN Configuration file SYSUTILS API*/
#define PPPD_MEMORY_POOL_SECTION_NAME "MEMORY_CONFIGURATION" 

#define PPPD_CLIENT_MEMORY_POOL_NAME "CLIENT_POOL_NAME"
#define PPPD_CLIENT_MEMORY_POOL_SIZE "CLIENT_POOL_SIZE"
#define PPPD_CLIENT_MEMORY_POOL_FLAGS "CLIENT_POOL_FLAGS"


MEMMAN_API_MemoryPoolHandle * PPPD_SERVER_MemoryPool; /*!< @brief MEMMAN Pool handle for PPPD for server*/

#define PPPD_SERVER_ALLOC(SIZE)          MEMMAN_API_AllocStaticP(PPPD_SERVER_MemoryPool, SIZE) /*!< @brief Allocate a static block, in non-default memory pool for PPPD Client*/
#define PPPD_SERVER_FREE(HDL)            MEMMAN_API_FreeStaticP(PPPD_SERVER_MemoryPool, HDL) /*!< @brief Free a static block, in non-default memory pool for PPPD Client*/
#define PPPD_SERVER_REALLOC(HDL, SIZE)   MEMMAN_API_ReallocStaticP(PPPD_SERVER_MemoryPool, HDL, SIZE); /*!< @brief  Change the size of a static block, in non-default memory pool for Client*/

/* Sysutil specific information*/
#define PPPD_CONFIG_FILE_NAME "pppd.cfg" /*!< @brief MEMMAN Configuration file SYSUTILS API*/
#define PPPD_MEMORY_POOL_SECTION_NAME "MEMORY_CONFIGURATION" 

#define PPPD_SERVER_MEMORY_POOL_NAME "SERVER_POOL_NAME"
#define PPPD_SERVER_MEMORY_POOL_SIZE "SERVER_POOL_SIZE"
#define PPPD_SERVER_MEMORY_POOL_FLAGS "SERVER_POOL_FLAGS"

#if PPPD_CLIENT
/*! @brief PPPD_readconfigfile Reads MEMMAN specific configuration and update corresponding
 * 							   data  structure.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_readconfigfile(void);

/*! @brief PPPD_client_memman_init Initializes MEMMAN component for PPPD Server and Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_memman_init(void);

/*! @brief PPPD_client_memman_term treminates MEMMAN Component for PPPD Server and Client.
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_client_memman_term(void);
#elif PPPD_SERVER
/*! @brief PPPD_server_memman_init Initializes MEMMAN component for PPPD Server .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_memman_init(void);

/*! @brief PPPD_server_memman_term treminates MEMMAN Component for PPPD Server .
 *  @retval #PPPD_STATUS_OK if successful.
 *  @retval #PPPD_STATUS_FAILURE for internal error.
 */
SYSTEM_STATUS PPPD_server_memman_term(void);
#endif
#endif 

/* ICD RULE - must have final whitespace at end of header (and source files) */
