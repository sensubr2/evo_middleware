/*===========================================================================*/
/** @mainpage meta_utc.h -- Meta UTC cache include file
 *
 * This file contains definitions for access to Meta data UTC cache.
 *
 * Copyright (C) 2009 NDS.  All rights reserved.
 *
 * @author Ohad Tanami
 *
 * @date 11/02/09
 *
 *
 */
/*===========================================================================*/
#include "nds/xstd.h"
#include "systemtime.h"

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
 *
 */
/*===========================================================================*/
META_STATUS MetaUtcInit(void);


/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtcShutdown(void);

/*===========================================================================*/
/** @brief  Get UTC by shrec time
 *
 *   This function search for the given directory in cache,
 *   and if exists, search for given shrec time and convert it to UTC
 *  
 *	 @param[in]	directoryHandle	Full path of the directory.
 *
 *	 @param[in]	shrecTime		shrec time for convertion to UTC.
 *
 *	 @param[out] bHasFound		Is the directory AND time was found in cache.
 *  
 *	 @param[out]	pUtcTime			In bHasFound is XTRUE - UTC time cooresponding
 													  to the given shrec time.
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtcGetUtcByShrecTime(META_FILE_DIR			directoryHandle,
									 xint64_t				shrecTime,
									 XBOOL				   *bHasFound,
									 SYSTEMTIME_TIMEDATE	   *pUtcTime);





/*===========================================================================*/
/** @brief  Get UTC by shrec time
 *
 *   This function search for the given directory in cache,
 *   and if exists, search for given utc time and convert it to shrec time
 *  
 *	 @param[in]	directoryHandle	Full path of the directory.
 *
 *	 @param[in]	utcTime			UTC for convertion to shrec time.
 *
 *	 @param[out] bHasFound		Is the directory AND time was found in cache.
 *  
 *	 @param[out]	pUtcTime			In bHasFound is XTRUE - shrec time time cooresponding
 													  to the given UTC.
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtcGetShrecTimeByUtc(META_FILE_DIR			directoryHandle,
									 		SYSTEMTIME_TIMEDATE		utcTime,
									 		XBOOL				   *bHasFound,
									 		xint64_t			   *pShrecTime);

/** @} 
    * End of group belonging
    */



