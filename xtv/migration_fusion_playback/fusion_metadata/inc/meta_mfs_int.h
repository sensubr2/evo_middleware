/*
    Copyright (c) NDS Limited 2006
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef META_MFS_INT_H_
#define META_MFS_INT_H_

#ifdef META_BUILD_FUSION
#include "mfs_low.h"
#include "meta_export.h"
#endif

/******************************************************************************\
  \Include files
\******************************************************************************/
META_STATUS MetaMfsInit(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMfsSecondInit	(void);

#ifdef META_BUILD_FUSION
META_STATUS	MetaMfsGetDirPathByLocator(SYSTEMLOCATOR_Handle  locator,
									   META_MFS_FILE_PATH    dirPath,
									   META_MFS_FILE_NAME	 name);
#endif

#ifdef META_BUILD_FUSION
META_STATUS MetaMfsOpenRecord(META_CONTEXT		 masterConHandle,
							  XCONNECTION		 connectionHandle,
							  const META_MFS_FILE_NAME	name);
#endif

#ifdef META_BUILD_FUSION
/*===========================================================================*/
/** @brief Closes a playback session with the mfs and frees the descriptor
 *
 *  This function does exactly the same thing as MetaMfsReportPlayStopped but
 *  takes different parameters in case we don't have the play context.        
 *  This function is used only for "kipul" in a case that 
 *	MetaMfsOpenPlaybackSession was successful and must be "undone", but there 
 *	is no play context
 *
 *   @param[in] connectionHandle	XCONNECTION
 *
 *	 @param[in] name				
 *
 *   @return META_SUCCESS if successful,
 *					      failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMfsOpenPlayback(META_CONTEXT				playConHandle,
								XCONNECTION					connectionHandle,
								SYSTEMLOCATOR_Handle		sourceLocator,
								const META_MFS_FILE_NAME	name);
#endif

#ifdef META_BUILD_FUSION
META_STATUS MetaMfsCloseRecord(META_CONTEXT		masterConHandle);
#endif

#ifdef META_BUILD_FUSION
META_STATUS MetaMfsClosePlayback (META_CONTEXT playConHandle);
#endif

#ifdef META_BUILD_FUSION
/*===========================================================================*/
/** @brief Check with MFS if the recording is legacy or not.
 * 
 *  This function return a boolean indicates if the recording is
 *  legacy or not
 *  
 *
 *   @param[in]	playConHandle
 *	 @param[in] *pIsLegacy				
 *
 *   @return META_SUCCESS if successful,
 *					      failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMfsIsLegacyRecording(META_CONTEXT				playConHandle,
									 XBOOL					   *pIsLegacy);
#endif

/*===========================================================================*/
/** @brief	Getting the playback boundaries according do either playback Position or
*			according to a given packet or given time (can't be both packet ant time)
*
*   @param[in]	playConHandle
*	@param[in]	bSearchFromCurrentPosition:
*									If XTRUE:	Both pSearchPkt and pSearchTime should be NULL. 
*												It will search from current playback position.
*									If XFLASE:	Only pSearchPkt or pSearchTime should be initialized.
*												It will search from given packet or time
*	@param[in]	*pSearchPkt
*	@param[in]	*pSearchTime
*	@param[out]	*pStartPkt
*	@param[out]	*pStartTime
*	@param[out]	*pEndPkt
*	@param[out]	*pEndTime
*
*   @return META_SUCCESS if successful,
*			failure status if not
*/
/*===========================================================================*/
META_STATUS MetaMfsGetPlaybackBoundaries (META_CONTEXT				playConHandle,
										  XBOOL						bSearchFromCurrPos,
										  META_PACKET_NUM			*pSearchPkt,
										  META_TIME					*pSearchTime,
										  META_PACKET_NUM			*pStartPkt,
										  META_TIME					*pStartTime,
										  META_PACKET_NUM			*pEndPkt,
										  META_TIME					*pEndTime);


/*===========================================================================*/
/** @brief	mba - update Getting the playback boundaries according do either playback Position or
*			according to a given packet or given time (can't be both packet ant time)
*
*   @param[in]	playConHandle
*	@param[in]	bSearchFromCurrentPosition:
*									If XTRUE:	Both pSearchPkt and pSearchTime should be NULL. 
*												It will search from current playback position.
*									If XFLASE:	Only pSearchPkt or pSearchTime should be initialized.
*												It will search from given packet or time
*	@param[in]	*pSearchPkt
*	@param[in]	*pSearchTime
*	@param[out]	*pStartPkt
*	@param[out]	*pStartTime
*	@param[out]	*pEndPkt
*	@param[out]	*pEndTime
*
*   @return META_SUCCESS if successful,
*			failure status if not
*/
/*===========================================================================*/

META_STATUS MetaMfsGetPlaySpan(	META_CONTEXT			playConHandle,
								META_PACKET_NUM 		requestedPkt,
								XBOOL					*pbIsGc,
								META_PACKET_NUM			*pStartPkt,
								META_TIME				*pStartTime,
								META_PACKET_NUM			*pEndPkt,
								META_TIME				*pEndTime,
								XBOOL					*pIsStartBOF,
								XBOOL					*pIsEndEOF);

#ifdef META_BUILD_FUSION
/* get boundaries by vflie handle, used for non played vfiles */
META_STATUS MetaMfsGetVfileBoundaries (
				META_FILE_DIR			directoryHandle,
				SYSTEMLOCATOR_Handle	vfileLocator,
				XI64					*pBytesLength,
				META_TIME				*pStartTime,
				META_TIME				*pTimeLength);
#endif

#ifdef META_BUILD_FUSION
/* get the root path of the disk, in this path mdi create a filder for PFR (used for export) */
META_STATUS MetaMfsGetRootDir (char*	rootDir);
#endif

#endif

