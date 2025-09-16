/*===========================================================================*/ 
 /** @mainpage meta_transcode.h -- XTV Services (Metadata Indexer) public include file
 * 
 *   This file contains definitions for access to various functions provided by
 *   the XTV Services (Metadata) component, for use within XTV Services.
 *   This file suport transcoding of content on the disk.
 * 
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 */
/*===========================================================================*/

#ifndef _INC_META_TRANSCODE
#define _INC_META_TRANSCODE

#include "meta_def.h"

/******************** TYPE DEFINITIONS ****************************************/


/** @defgroup enums Enumerations
 *
 * @{
 */

/** @brief Define META_STATUS codes for use with functions defined here. 
 */

/** @} 
    * End of group belonging
    */

/** @defgroup structs Structs 
 *
 * @{
 */
		
/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Start Transcoding to disk
 *
 *	This function is called to open a context for write the transcoded content. 
 *	this function is called with a call to MetaStartPlayback of the original content. 
 *	both connections (playback and transcoding) share the same xConn.
 *
 *  @param[in]  directoryHandle		platform-specific handle, used to open all of the
 *									MDI files; NULL for memory-resident metadata
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *									destination of the transcoding
 *
 *  @param[in]  recordAppendOffset	number of packets in existing program to be appended
 *									to, or 0 if a new transcoding
 *
 *	@param[out] pWriteContextHandle	if META_SUCCESS, set to new Context Handle
 *
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStartTranscodeToDisk(	META_FILE_DIR				writeDirectoryHandle,
										XCONNECTION					connectionHandle,
										META_PACKET_NUM				recordAppendOffset,
										META_CONTEXT				*pWriteContextHandle);
										
/*===========================================================================*/
/** @brief Stop Metadata Transcoding
 *
 *	This function informs the MDI that a transcoding is to be stopped.
 *	this function is called with a call to MetaStopPlayback of the original content. 
 *	both connections (playback and transcoding) share the same xConn.
 *
 *	@param[in]	writeContextHandle		Handle of the trasncoding Context
 *	
 *	@return META_SUCCESS if successful
 *
 *	@return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStopTranscodeToDisk(META_CONTEXT	writeContextHandle);


/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_TRANSCODE */

