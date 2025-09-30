/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASMLIB_PLAYLIST_H_
#define _ASMLIB_PLAYLIST_H_

/**
@mainpage ASMLIB Playlist - ASMLIB Playlist ICD Main Page
*/

/** 
* @defgroup ASMLIB_Playlist Interface
* @addtogroup ASMLIB_Playlist
*		  This provides the ASMLIB Playlist Interface.
*		  The following component interface belongs to the Common Middleware Components, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_common.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/************************************************************************/
/*							ASMLIB Playlist APIs                                */
/************************************************************************/

/*===========================================================================*/
/**  @brief Initialize the interface.
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Terminate the interface.
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_Terminate(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Registers a callback functions to receive updates for the session
*
*  NOTE: the updates will be sent only for Live or Playback sessions.
*
*  @param[in] hSession ASM session handle.
*  @param[in] fn_playlistUpdate A callback function to be called when there is an update of a playlist 
*  /n related to this session.
*  @param[in] pUserData Contains a client specific data, which is opaque to ASM.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*  @pre
*  @post The listener function has been successfully registered with the ASMLIB.
*
*  @sa #ASM_COMMON_PLAYLIST_UPDATED_LISTENER
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
												ASM_COMMON_PLAYLIST_UPDATED_LISTENER fn_playlistUpdate/* \XRPC IN  */, 
												const void* pUserData/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Unregisters from updates in the session 
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns the starting SO entry ID for the given session
*
*	NOTE:	Starting means the entry, from which an external client starts to 
*			work with this specific Session. (For Live and Record it is the 
*			current entry, for playback it is the entry from which the playback starts).
*
*  @param[in] hSession ASM session handle.
*  @param[out] pnEntryId The starting Entry id in the playlist
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
												 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryId/* \XRPC OUT */);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns the next transition point to the client. It include all relevant items info and  
*    /n     transition info. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryId Entry id to search in the playlist.
*  @param[out] pbTrasitionIsValid If true the next transition exists, false if supplied 
*			entry is the last one. In this case the pNextTransition data is not defined
*  @param[out] pNextTransition Next transition info.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetNextTransition(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
												ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */,
												bool *pbTrasitionIsValid/* \XRPC OUT */,
												ASM_COMMON_TRANSITION_INFO *pNextTransition/* \XRPC OUT */);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns the previous transition point to the client. It include all relevant items info and  
*    /n     transition info. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryId Entry id to search in the playlist.
*  @param[out] pbTrasitionIsValid If true the previous transition exists, false if supplied 
*			entry is the first one. In this case the pPrevTransition data is not defined
*  @param[out] pPrevTransition Previous transition info.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetPrevTransition(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
												ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */,
												bool *pbTrasitionIsValid/* \XRPC OUT */,
												ASM_COMMON_TRANSITION_INFO *pPrevTransition/* \XRPC OUT */);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function frees an entry, when its viewing is finished 
*
*	NOTE:	If a supplied entry identifier is not found by the ASM, then no action 
*			will be done, and no error status will be returned
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryId Entry id to search in the playlist.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FreeEntry(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
										ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */);

/*===========================================================================*/
/**  @brief This function frees all entries until given entry id (inclusive)
*
*	NOTE:	If a supplied entry identifier is not found by ASM, then no action will be done
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryId Entry id in the playlist.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
											 ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */);
/*===========================================================================*/
		
/*===========================================================================*/
/**  @brief This function receives all the available information for a specific playlist entry
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryId Entry id to search in the playlist.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetEntryInfo(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
										   ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */,
										   ASM_COMMON_PLAYLIST_ENTRY_INFO* pInfo/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Deletes all playlist information and any stored splice and rules information
*
*     NOTE: The caller MUST stop any substitution playback before calling the function
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_Clear(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Reports playback of a playlist entry
*
*  @param[in] hSession -  ASM session handle
*  @param[in] nEntryID -  playlist entry identifier
*  @param[in] eEventType - Type of an occured event
*  @param[in] nViewingInfo - Information for the viewing event
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_ViewingReport(ASM_COMMON_SESSION_HANDLE hSession,
											ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
											ASM_COMMON_VIEWING_EVENT_TYPE eEventType,
											const ASM_COMMON_VIEWING_REPORT_INFO* pViewingInfo);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns the current entry id for the requested 
*	position if available or requests it from metadata if not available
*
*	NOTE: All the Fetch APIs (ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition, 
*	ASMLIB_PLAYLIST_FetchNextTransition, ASMLIB_PLAYLIST_FetchPrevTransition 
*   as well as look ahead APIs) must be called one-by-one. The client cannot call 
*   another fetch APIs for the same session before the previous Fetch call is completed.
*	If required the ASMLIB_PLAYLIST_FetchCancel API can be called (and async answer mus be received)
*	before calling another API from the Fetch series. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] nPositionOffset absolute shrec offset in milliseconds
*  @param[in] pfnCallback callback function for asynchronous completion
*  @param[in] pUserData  user data for the supplied callback function
*  @param[out] peFetchStatus current status of the entry
*  @param[out] pnEntryID Id for a current entry at the requested position. It will be valid 
*			only if peFetchStatus returns E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE value
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
															 xint64_t nPositionOffset,
															 ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
															 ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
															 ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID,
															 const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns status of next transition for the requested entry id .
*	If transition is not available, then the ASM tries to receive the information from metadata
*
*	NOTE: All the Fetch APIs (ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition, 
*	ASMLIB_PLAYLIST_FetchNextTransition, ASMLIB_PLAYLIST_FetchPrevTransition 
*   as well as look ahead APIs) must be called one-by-one. The client cannot call 
*   another fetch APIs for the same session before the previous Fetch call is completed.
*	If required the ASMLIB_PLAYLIST_FetchCancel API can be called (and async answer mus be received)
*	before calling another API from the Fetch series. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryID current entry ID
*  @param[in] pfnCallback callback function for asynchronous completion
*  @param[in] pUserData  user data for the supplied callback function
*  @param[out] pnFetchStatusFlags current status of the entry
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FetchNextTransition(ASM_COMMON_SESSION_HANDLE hSession,
												  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
												  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
												  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
												  const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function returns status of prev transition for the requested entry id  
*	If transition is not available, then the ASM tries to receive the information from metadata
*
*	NOTE: All the Fetch APIs (ASMLIB_PLAYLIST_FetchStartingEntryIDAtPosition, 
*	ASMLIB_PLAYLIST_FetchNextTransition, ASMLIB_PLAYLIST_FetchPrevTransition 
*   as well as look ahead APIs) must be called one-by-one. The client cannot call 
*   another fetch APIs for the same session before the previous Fetch call is completed.
*	If required the ASMLIB_PLAYLIST_FetchCancel API can be called (and async answer mus be received)
*	before calling another API from the Fetch series. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryID current entry ID
*  @param[in] pfnCallback callback function for asynchronous completion
*  @param[in] pUserData  user data for the supplied callback function
*  @param[out] pnFetchStatusFlags current status of the entry
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FetchPrevTransition(ASM_COMMON_SESSION_HANDLE hSession,
												  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
												  ASM_COMMON_PLAYLIST_FETCH_LISTENER pfnCallback,
												  ASM_COMMON_PLAYLIST_FETCH_STATUS* peFetchStatus,
												  const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function cancels the previous fetch request from ASM
*
*
*  @param[in] hSession ASM session handle.
*  @param[in] pfnFetchCancelled completion callback
*  @param[in] pUserData  user data for the supplied callback function
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
										  ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnFetchCancelled,
										  const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function instructs ASM to start/update automatic look ahead for splice information from metadata
*
*	NOTE: This API can be called to start a new LOOK AHEAD or to update an existing one. 
*	This API cannot be called if any asynchronous call to another FETCH function did not finish yet. 
*	Before any FETCH call the LOOK AHEAD must be stopped.
*
*  @param[in] hSession ASM session handle.
*  @param[in] nEntryID The entry from which the Look ahead should start.
*  @param[in] eDirection Direction of looking ahead
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_LookAhead(ASM_COMMON_SESSION_HANDLE hSession,
										ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,			
										ASM_COMMON_PLAYLIST_FETCH_DIRECTION eDirection);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function instructs ASM to stop automatic look ahead for splice information from metadata
*
*  @param[in] hSession ASM session handle.
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_LookAheadStop(ASM_COMMON_SESSION_HANDLE hSession,
											ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK pfnLookAheadCancelled,
											const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief This function searches for an existing playlist entry at given position
*
*  @param[in] hSession ASM session handle.
*  @param[in] nPosition position in milleseconds in Shrec
*  @param[out] pnEntryID points to an entry ID if found
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, 
*	ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND will be returned if no entry exists at the position in playlist
*	ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED will be returned if the function is called fo a NON-PLAYBACK session		
*	other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE hSession,
												   xint64_t nPosition, 
												   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID);

/*===========================================================================*/
/**  @brief This function searches for the playlist entry nearest to the requested
*           shrec position, that has a defined main-stream start point, which
*           is less than the requested position.
*
*  @param[in] hSession ASM session handle.
*  @param[in] nShrecPosition requested position in milleseconds in Shrec
*  @param[out] pnEntryID is the previous entry ID nearest to the requested position
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successful
* other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetPrevEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID);

/*===========================================================================*/
/**  @brief This function searches for the playlist entry nearest to the requested
*           shrec position, that has a defined main-stream start point, which is 
*           greater than the requested position.

*  @param[in] hSession ASM session handle.
*  @param[in] nShrecPosition position in milleseconds in Shrec
*  @param[out] pnEntryID is the next entry ID nearest to the requested position.
*                        If such entry not found, latest playlist entry will be returned.
*
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successful
*  other status value if an error occurred. 
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_GetNextEntryIDByNearestPosition(ASM_COMMON_SESSION_HANDLE hSession,
														   xint64_t   nShrecPosition, 
														   ASM_COMMON_PLAYLIST_ENTRY_ID* pnEntryID);


/*===========================================================================*/
/**  @brief Convert transition to the requested type
*
*  @param[in] hSession ASM session handle.
*  @param[in] bBeforeTransitionPoint If true - convert point before transition, 
*				otherwise - after transition 
*  @param[in] nConvertEntryID convert entry ID in the transition to this one.
*  @param[in] eConvertEntryType convert entry in the transition to this type.
*  @param[in/out] pTransition the resulting transition.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_ConvertTransition(ASM_COMMON_SESSION_HANDLE hSession,
												 bool bBeforeTransitionPoint,
												 ASM_COMMON_PLAYLIST_ENTRY_ID nConvertEntryID,
												 ASM_COMMON_PLAYLIST_ENTRY_TYPE eConvertEntryType,
												 ASM_COMMON_TRANSITION_INFO *pTransition);
/*===========================================================================*/

/**  @brief Trims entries from a session's playlist in the supplied range
*
*  @param[in] hSession ASM session handle.
*  @param[in] nStartOffset Start shrec offset, from which the entries must be deleted from the playlist. 
*				To delete all the entries from the beginning it should be set to ASM_COMMON_BOL_OFFSET
*  @param[in] nEndOffset End shrec offset, until which all the entries must be deleted from the playlist.
*				To delete all the entries until end of list it should be set to ASM_COMMON_EOL_OFFSET
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_TrimEntries(ASM_COMMON_SESSION_HANDLE hSession,
									   xint64_t nTrimStartOffset,
									   xint64_t nTrimEndOffset);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Supplies offset in a substitution asset at the moment of Live pause
*	NOTE: The supplied offset is used for setting the in point main time offset of the entry
*	      However, the time offset is not set as a result of the call if it is already set previous to the call
*	      Further, note that the packet number corresponding to the time offset is left unchanged
*
*   @param[in] hSession ASM session handle
*   @param[in] nEntryID Entry in which the Live pause occurred
*   @param[in] nSAOffset Offset in the substitution asset VFile, at which the Live pause occurred
*   @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred
*/
SYSTEM_STATUS ASMLIB_PLAYLIST_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE hSession,
													  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
													  xint64_t nSAOffset);

/*===========================================================================*/
/**  @brief Sets last viewed offset in a session
 *   NOTE: Further calls to this function for the same session or from a session shared with this one will override.
 *   NOTE: No constraints are assumed or checked for the type of the session.
 *
 *   @param[in] hSession ASM session handle
 *   @param[in] nEntryID - entry ID relative to hSession of last viewed point
 *   @param[in] nOffset - last viewed time offset within last viewed entry
 *   @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
 */
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_PLAYLIST_SetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	  xint64_t nOffset);

/*===========================================================================*/
/**  @brief Gets the last viewed offset
 *
 *   NOTE: The offset returned is the one that was previously set by calling ASM_PLAYLIST_SetLastViewedOffset()
 *   	   The offset could have been set in the context of hSession or in any shared session with it
 *   NOTE: There is no way for the client using any other API to associate or comparee between the entry ID given here and
 * 		   the one given in ASM_PLAYLIST_SetLastViewedOffset()
 *   NOTE: Not having offset available is not considered an error
 *
 *   @param[in] hSession ASM session handle
 *   @param[in] nEntryID - playlist entry ID relative to hSession for which the offset is required
 *   @param[out] nOffset - last viewed offset
 *   @param[out] bOffsetSet - true if nOffset was set, false otherwise
 *   @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS ASMLIB_PLAYLIST_GetLastViewedOffset(ASM_COMMON_SESSION_HANDLE hSession,
								 	 	 	   	  ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID,
								 	 	 	   	  xint64_t *nOffset,
								 	 	 	   	  bool *bOffsetSet);

/*===========================================================================*//* @} */

#endif      /* _ASMLIB_PLAYLIST_H_ */

