/*===========================================================================*/ 
 /** @mainpage meta_rpl.h -- XTV Services (Metadata Indexer) public include file
 * 
 *  This file contains all definitions required for access to the XTV Services
 *  (Metadata Indexer, or in short MDI) component's interface to the Record and
 *  Play Drivers.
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
 * @author Eric Goldstein
 *
 * @date 20-01-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _INC_META_RPL
#define _INC_META_RPL
#include "meta_def.h"
/*
  Define identification string for the Hello message.
 */
#define _INC_META_RPL_HELLO	"$Workfile: Meta_rpl.h $"


/******************** TYPE DEFINITIONS ****************************************/

/*===========================================================================*/
/** @brief PMT callback function {ASYNC}
 *
 *   This callback is called during playback each time a new PMT goes into
 *	 effect.
 *   A pointer to this function is passed when MetaRegPlayPmtNotify is
 *   called
 *	  
 *	@param[in] contextHandle			Handle of the Playing Context
 *  @param[in] pPmtData					A pointer to a buffer holding the PMT. 
 *										The buffer is allocated only for the 
 *										duration of the call of fnPmtNotify.
 *										The Play Driver must copy this 
 *										information into its own buffer if it
 *	                                    intends to keep it for later use 
 *										{SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}	
 *  @param[in] dataLength				lenght in bytes of the PmtData
 *  @param[in] startPacketNumber		Number of the packet within the content
 *										from which the PMT is in effect
 */
/*===========================================================================*/
typedef void (*META_FN_PMT_NOTIFY)	(META_CONTEXT			contextHandle,
									 const void			   *pPmtData,
									 int					dataLength,
									 META_PACKET_NUM		startPacketNumber);

/*===========================================================================*/
/** @brief Range callback function{ASYNC}
 *
 *   This callback is called during playback each time there is a new allowed
 *	 range.
 *   A pointer to this function is passed when MetaRegPlayRangeNotify is 
 *   called
 *	  
 *	@param[in] contextHandle			Handle of the Playing Context
 *	@param[in] startPacketNumber		The smallest packet number in 
 *										the allowed range					
 *  @param[in] endPacketNumber			The largest packet number in 
 *										the allowed range	
 *  @param[in] currentPacketNumber		The number of the packet being playback
 *										in the broadcast stream.
 *  @param[in] currentTime				The time corresponding to 
 *										currentPacketNumber
 */
/*===========================================================================*/
typedef void (*META_FN_RANGE_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		startPacketNumber,
										 META_PACKET_NUM		endPacketNumber,
										 META_PACKET_NUM		currentPacketNumber,
										 META_TIME				currentTime);

/*===========================================================================*/
/** @brief Cut callback function {ASYNC}
 *
 *   This callback is called during playback only if this is a playback of
 *	 an active recording. This callback is called each time there is a cut to
 *   the recorded program.
 *   A pointer to this function is passed when MetaRegPlayCutNotify is
 *   called
 *	  
 *	@param[in] contextHandle			Handle of the Playing Context
 *  @param[in] cutPacketNumber			Packet number before which the program
 *										has been deleted
 *  @param[in] cutTime					The time corresponding to
 *										currentPacketNumber
 */
/*===========================================================================*/
typedef void (*META_FN_CUT_NOTIFY)	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		cutPacketNumber,
									 META_TIME				cutTime);
 
/*===========================================================================*/
/** @brief Error callback function. {ASYNC}
 *
 *   This function is called either during record or during playback whenever
 *   there is an error. 
 *   A pointer to this function is passed when either MetaRegRecordNotify or 
 *   MetaRegPlayErrorNotify are called 
 *	  
 *	@param[in] contextHandle		A handle for a metadata context
 *  @param[in] errorType			A type indicating the nature of the error	
 *  @param[in] errorStatus			A value indicating the specific error that
 *									occurred	
 *  @param[in] packetNumber			The packet number at which the error
 *									occured if known	
 *  @param[in] timeMilli			The time at which the error occured if
 *									known
 *
 */
/*===========================================================================*/
typedef void (*META_FN_ERROR_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_ERROR_TYPE		errorType,
										 META_STATUS			errorStatus,
										 META_PACKET_NUM		packetNumber,
										 META_TIME				timeMilli);

/*===========================================================================*/
/** @brief Start record callback function{ASYNC}
 *
 *   This function is called whenever the initialization of a recording has
 *   completed.
 *   A pointer to this function is passed when MetaRegRecordStartNotify is
 *   called 
 *
 *	@param[in] contextHandle		A handle of a recording context
 *     
 */
/*===========================================================================*/
typedef void (*META_FN_RECORD_START_NOTIFY)	(META_CONTEXT		contextHandle);

/*===========================================================================*/
/** @brief Stop record callback function{ASYNC}
 *
 *   This function is called whenever a record session is stopped and all 
 *   resources have been freed.	     
 *
 *	@param[in] contextHandle		A handle of a recording context						
 *    
 */
/*===========================================================================*/
typedef void (*META_FN_RECORD_STOP_NOTIFY)	(META_CONTEXT		contextHandle);

/** @brief Define possible values for time origin. Time origin defines the 
     position at which the calculation begins, i.e. the origin, and the
	 direction of the calculation, either forward of backward.
 */
typedef enum _META_ORIGIN
{ 
	META_ORIGIN_FILE_BEGIN,							/*!< @brief	Measure forward from
													      the current beginning
													      of the context, after any cut	*/								
	META_ORIGIN_BEGINNING = META_ORIGIN_FILE_BEGIN,	/*!< @brief	Same as 
														  META_ORIGIN_FILE_BEGIN		*/
	META_ORIGIN_END,								/*!< @brief	Measure backward from
														  the end of the context		*/
	META_ORIGIN_FORWARD,							/*!< @brief	Measure forward from
														  the current position of the
														  context						*/
	META_ORIGIN_BACKWARD,							/*!< @brief	Measure backward from
														  the current position of the
														  context						*/
	META_ORIGIN_RECORD_BEGIN						/*!< @brief	Measure forward from
													      the original beginning
													      of the context, after any cut	*/
}META_ORIGIN;

 /******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */


/*===========================================================================*/
/** @brief Register Play Driver PMT notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *  Play Driver's PMT notification function. Note that the same function is
 *  used for all Playing contexts.
 *
 *  @param[in]  fnPmtNotify notification function for changes to PMT data
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify);

/*===========================================================================*/
/** @brief Register Play Driver Range notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *  Play Driver's Range notification function. Note that the same function is
 *  used for all Playing contexts.
 *
 *  @param[in]  fnRangeNotify		notification function for changes to Range
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify);

/*===========================================================================*/
/** @brief Register Play Driver Cut notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *  Play Driver's Cut notification function. Note that the same function is
 *  used for all Playing contexts.
 *
 *  @param[in]  fnCutNotify		notification function for Record Driver Cuts
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify);

/*===========================================================================*/
/** @brief Register Record Driver error notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *	Record Driver's error notification function. Note that the same function is
 *	used for all Recording contexts.
 *
 *  @param[in]  fnErrorNotify		notification function for errors
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

/*===========================================================================*/
/** @brief  Register Record Driver start record notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *	Record Driver's record start notification function. Note that the same
 *  function is used for all Recording contexts.
 *
 *  @param[in]  fnRecordStartNotify		notification function for record start
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegRecordStartNotify	(META_FN_RECORD_START_NOTIFY	fnRecordStartNotify);

/*===========================================================================*/
/** @brief Register Record Driver stop record notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *	Record Driver's record stop notification function. Note that the same
 *  function is used for all Recording contexts.
 *
 *  @param[in]  fnRecordStopNotify		notification function for record stop
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegRecordStopNotify		(META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify);

/*===========================================================================*/
/** @brief Register Play Driver error notification function
 *
 *  This function is called at initialization time, to save a pointer to the
 *	Play Driver's error notification function. Note that the same function is
 *	used for all Playing contexts.
 *
 *  @param[in]  fnErrorNotify		notification function for errors
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify);

/*===========================================================================*/
/** @brief Start Recording metadata for a program
 *
 *  This function is called to open a context for the Record Driver to Record a
 *	new program's metadata, or to Append to an existing program's.
 *
 *  @param[in]  directoryHandle		platform-specific handle, used to open all of the
 *									MDI files; NULL for memory-resident metadata
 *
 *  @param[in]  appendOffset		number of packets in existing program to be appended
 *									to, or 0 if a new program
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *									destination of the recording
 *
 *  @param[in]  cycleTime			milliseconds of data that must be held, if metadata
 *									is to be stored in cyclic buffer; 0 if not cyclic
 *
 *  @param[in]  contentEncryptionType		is it required to know whether content is DRM or CA encrypted
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Context Handle
 *
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
							 META_CONTEXT		   *pContextHandle);

/*===========================================================================*/
/** @brief Start Playing metadata for a program
 *
 *  This function is called to open a context for the Play Driver to play back
 *  a recorded program.
 *
 *  @param[in]  directoryHandle		platform-specific handle, used to open all of the
 *									MDI files
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *									destination of the playback
 *  @param[in]  contentEncryptionType	content encryption type, identifying whether the content is DRM or CA encrypted
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Context Handle
 * 
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT		   *pContextHandle);

/*===========================================================================*/
/** @brief Start local/networked Playing metadata for a program
 *
 *  This function is called to open a context for the Play Driver to play back
 *  a recorded program which is either local or over network.
 *
 *  @param[in]  url					null terminated string with source and dest params
 *
 *  @param[in]  connectionHandle	XTV Connection handle, identifying the source and
 *									destination of the playback
 *
  *  @param[in]  contentEncryptionType	content encryption type, identifying whether the content is DRM or CA encrypted
 *
 *	@param[out] pContextHandle		if META_SUCCESS, set to new Context Handle
 * 
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStartPlaybackEx	(char					*url,
								 XCONNECTION			connectionHandle,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT		   *pContextHandle);

/*===========================================================================*/
/** @brief Save PMT data
 *
 *  This function is called by the Record Driver, to save PMT data for use by 
 *  the Play Driver during playback. The format of the data is not specified
 *  at this level.
 *
 *  @param[in]  contextHandle		Handle of the Recording Context
 *
 *  @param[in]  pPmtData			-> data to be saved 
 *									{SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *
 *  @param[in]  dataLength			number of bytes of data
 *
 *  @param[in]  startPacketNumber	packet number, within the content, from
 *									which the data is in effect
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber);

/*===========================================================================*/
/** @brief Get PMT data for a specific offset
 *
 *  This function is called by the Play Driver, to get PMT data relevant to a 
 *  specifc time offset.
 *
 *  @param[in]  contextHandle		Handle of the Playback Context
 *
 *  @param[in]  timeOrigin			the origin from where to calculate the offset
 *
 *  @param[in]  timeOffset			the time offset for which to get the PMT
 *
 *  
 *  @return META_SUCCESS or META_WARN_AFTER_END or META_WARN_BEFORE_BEGIN 
 *			if successful, failure status otherwise.
 *
 */
/*===========================================================================*/
META_STATUS MetaGetPmtByTime	(META_CONTEXT		contextHandle,
								 int				timeOrigin,
								 META_TIME			timeOffset);

/*===========================================================================*/
/** @brief Set playing program position to the specified packet number
 *
 *  This function is called by the Play Driver, to set the current position of a
 *	Playing program to the specified packet number.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]  packetNumber		new position in packet number
 *
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber);

/*===========================================================================*/
/** @brief Convert Playing program time
 *
 *  This function is called by the Play Driver to convert a time, relative to
 *  the specified origin, to an absolute (from the start of the recording) time
 *  and	packet number.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *  
 *	@param[in]	timeOrigin			The origin of the time to be converted.
 *									See META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset			Time offset in milliseconds, relative to
 *									timeOrigin
 *
 *	@param[out]	pNewTime			time (from start of recording) at new position,
 *									if META_SUCCESS
 *
 *	@param[out] pPacketNumber		packet number at new position,
 *									if META_SUCCESS
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber);

/*===========================================================================*/
/** @brief Convert Playing program packet
 *
 * This function is called by the Play Driver to convert a packet, to an
 * absolute (from the start of the recording) time and packet number.
 *
 *  @param[in]		contextHandle		Handle of the Playing Context
 *
 *  @param[in]		packetNumber		new position in packet number
 *
 *  @param[out]		pNewTime		  time (from start of recording) at new position,
 *								  if META_SUCCESS or META_WARN_AFTER_END
 *								  or META_WARN_BEFORE_BEGIN
 *
 *  @param[out]		pNewPacketNumber  packet number at new position,
 *									  if META_SUCCESS or META_WARN_AFTER_END
 *									  or META_WARN_BEFORE_BEGIN
 *
 *	@return 		META_SUCCESS if successful and a value for the given
 *						  packet has been returned;
 *
 *	@return			META_WARN_AFTER_END if the packet specified
 *						  passed the last packet
 *
 *	@return			META_WARN_BEFORE_BEGIN if the packet specified is before
 *						  the first packet
 *
*  @return			failure status if an error occurred
 *		
*/
/*===========================================================================*/
META_STATUS MetaConvertPacket (META_CONTEXT        contextHandle,
                               META_PACKET_NUM     packetNumber,
                               META_TIME          *pNewTime,
                               META_PACKET_NUM    *pNewPacketNumber);

/*===========================================================================*/
/** @brief Set playing program position to the specified time
 *
 *  This function is called by the Play Driver, to set the current position of a
 *	Playing program to the specified time, relative to the specified origin.
 *
 *	The return status returns the actual time at the new position, and also the
 *	corresponding packet number.  If the packet number is not yet available, a
 *	status of META_NOT_READY is returned; in this case, the Play Driver must wait
 *	for a call to fnRangeNotify to supply the value.
 *
 *	Note: The META_NOT_READY functionality is not yet implemented, as a value for
 *		  pPacketNumber always is available (so far).
 *		  For now, the function always returns META_SUCCESS or a failure status.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *	@param[in]	timeOrigin			The origin of the time.
 *									See META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset			Time offset in milliseconds, relative to
 *									timeOrigin
 *
 *	@param[out]	pNewTime			time (from start of recording) at new position,
 *									if META_SUCCESS or META_NOT_READY
 *
 *	@param[out] pPacketNumber		packet number at new position,
 *									if META_SUCCESS
 *
 *  @return META_SUCCESS if successful and a value for
 *						 pPacketNumber has been returned;
 *
 *  @return META_NOT_READY if successful and a value for
 *						   pPacketNumber is not yet available;
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber);

/*===========================================================================*/
/** @brief Set playing program position to the specified time and type
 *
 *  This function is called by the Play Driver, to set the current position of
 *  a Playing program to the specified entry type preceding the specified time.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *	@param[in]	timeOrigin			The origin of the time.
 *									See META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset			Time offset in milliseconds, relative to
 *									timeOrigin
 *
 *  @param[in]  type				the entry type(s)
 *
 *	@param[out]	pEntry			    the chosen entry if META_SUCCESS or
 *									META_WARN_AFTER_END or META_WARN_BEFORE_BEGIN
 *
 *  @return META_SUCCESS if successful and a value for the given 
 *						 time has been returned;
 *
 *  @return META_WARN_AFTER_END if the time specified passed the
 *								last entry
 *
 *  @return META_WARN_BEFORE_BEGIN if the time specified is before
 *								   the first entry
 *
 *  @return META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type
 *											was not found 
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			   *pEntry);

/*===========================================================================*/
/** @brief Get playing program position according to the specified time and type
 *
 *  This function is called by the Play Driver, to get the position of
 *  the specified entry type that precedes the specified time.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *	@param[in]	timeOrigin			The origin of the time.
 *									See META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset			Time offset in milliseconds, relative to
 *									timeOrigin
 *
 *  @param[in]  type				the entry type(s)
 *
 *	@param[out]	pEntry			    the chosen entry if META_SUCCESS or
 *									META_WARN_AFTER_END or META_WARN_BEFORE_BEGIN
 *
 *  @return META_SUCCESS if successful and a value for the given 
 *						 time has been returned;
 *
 *  @return META_WARN_AFTER_END if the time specified passed the
 *								last entry
 *
 *  @return META_WARN_BEFORE_BEGIN if the time specified is before
 *								   the first entry
 *
 *  @return META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type
 *											was not found 
 *
 *  @return failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaGetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			   *pEntry);

/*===========================================================================*/
/** @brief Request a range for Playback
 *
 *  This function is called by the Play Driver, to request that the MDI
 *	notify it of a Playback Range covering a specified portion of the recording.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]	rangeStart			the smallest packet number in the requested
 *									range
 *
 *  @param[in]	rangeLength			number of packets in requested range
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

/*===========================================================================*/
/** @brief Acquire minimal jump distance for advise mode
 *
 *  This function is called by the Play Driver, to request the min distance for
 *  jumping in between I frames during trick modes for which Advise Range mode
 *  should be used.If the value returned is less then the intended jump
 *  distances, advise mode is not necessary and should not be used.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 
 *  @param[out]	pMinJump			pointer to min jump value

 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaGetAdviseModeMinJump	(META_CONTEXT			contextHandle,
										 META_TIME			   *pMinJump);

/*===========================================================================*/
/** @brief Set playing program range mode
 *
 *  This function is called by the Play Driver, to set the mode for providing
 *  playback range. The new mode will remain in effect for this playback
 *  session until a new mode is set. 
 *  In home network, this function may only be called on the server.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]	mode				Playback range mode
 *
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaSetPlaybackRangeMode	(META_CONTEXT				contextHandle,
										 META_PLAYBACK_RANGE_MODE	mode);

/*===========================================================================*/
/** @brief Advise on upcoming distant position jump
 *
 *  This function is called by the Play Driver, to give advanced warning on an 
 *  upcoming jump to a distant position. It is to be used for very fast trick
 *  modes where frequent and distant jumps are expected.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]	rangeStart			the smallest packet number in distant
 *									range
 *
 *  @param[in]	rangeLength			number of packets in distant range
 *
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaAdviseRange				(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);

/*===========================================================================*/
/** @brief Support for getting the next entries of a given type
 *
 *  This function returns the entries following the specified time that have
 *  at least one of the specified types.
 *
 *  @param[in]  contextHandle		    Handle of the Playing Context
 *
 *  @param[in]	requestedEntryCount		The number of requested entries
 *
 *  @param[in]	type					The entry type(s)
 *
 *  @param[in]	pCondition              Additional conditions for the query
 *
 *	@param[in]	timeOrigin				The origin of the time. See
 *										META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset				Time offset in milliseconds, relative
 *										to timeOrigin
 *
 *	@param[out]	pEntryArray				if META_SUCCESS, entries array
 *
 *	@param[out] pReturnedEntryCount		if META_SUCCESS, number of entries
 *										returned
 *
 *  @return META_SUCCESS if successful
 *
 *	@return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION        *pCondition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount);

/*===========================================================================*/
/** @brief  Support for getting the previous entries of a given type
 *
 *  This function returns the entries at or preceding the specified time that
 *  have at least one of the specified types.
 *
 *  @param[in]  contextHandle		    Handle of the Playing Context
 *
 *  @param[in]	requestedEntryCount		The number of entries requested
 *
 *  @param[in]	type					The entry type(s)
 *
 *  @param[in]	pCondition              Additional conditions for the query
 *
 *	@param[in]	timeOrigin				The origin of the time. See
 *										META_ORIGIN for the possible values.
 *
 *  @param[in]	timeOffset				Time offset in milliseconds, relative
 *										to timeOrigin
 *
 *	@param[out]	pEntryArray				if META_SUCCESS, entries array
 *
 *	@param[out] pReturnedEntryCount		if META_SUCCESS, number of entries
 *										returned
 *
 *  @return META_SUCCESS if successful
 *
 *	@return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION        *pCondition,
										     int                    timeOrigin,
										     META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount);

/*===========================================================================*/
/** @brief Return current Playing program position
 *
 *  This function is called by the Play Driver, to get the current position of
 *  a Playing program.  Both the packet number and time may be returned; but if
 *  either is null, it won't be returned.
 *
 *
 *  @param[in]  contextHandle		        Handle of the Playing Context
 *
 *  @param[out] pCurrentPacketNumber		packet number at current position,
 *											if META_SUCCESS
 *
 *  @param[out]	pCurrentTime				time at current position,
 *											if META_SUCCESS
 *
 *  @return META_SUCCESS if successful
 *
 *	@return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime);

/*===========================================================================*/
/** @brief Report Playback speed and direction
 *
 *  This function is called by the Play Driver, to report that it will now
 *	start Playing the specified program at the specified speed.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *
 *  @param[in]	playbackSpeed		new speed, in multiples of 1/1000 normal
 *									speed, e.g. 1000 is normal speed;
 *									sign indicates direction
 *
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed);


/*===========================================================================*/
/** @brief Stop Recording Metadata for a program
 *
 *  This function informs the MDI that a recording is to be stopped. When this 
 *  function returns, is does not necessarily mean that the MDI freed all
 *  resources. 
 *  A confirmation of all resources being freed is delivered by
 *  fnRecordStopNotify.
 *
 *  @param[in]  contextHandle		Handle of the Recording Context
 *  
 *  @return META_SUCCESS if successful
 *
 *	@return	failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle);

/*===========================================================================*/
/** @brief Stop Playing Metadata for a program
 *
 *  This function informs the MDI that a playback is to be stopped.
 *
 *  @param[in]  contextHandle		Handle of the Playing Context
 *  
 *  @return META_SUCCESS if successful
 *
 *  @return failure status if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle);


/*===========================================================================*/
/** @brief Returns the latest error for the context
 *
 *  This function is called as the result of the call to fnErrorNotify, in 
 *  order to allow the record driver to know the exact nature of the error.
 *
 *  @param[in]  contextHandle		Context for which the information is
 *									required
 *
 *  @param[out] pErrorReason		The latest error for the requested context
 *									will be	returned
 *
 *  @return META_SUCCESS if successful
 *
 *  @return META_FAIL_INVALID_CONTEXT if the required context is
 *									  not valid
 *
 *  @return META_FAILURE if the pErrorReason is NULL.
 */
/*===========================================================================*/
META_STATUS MetaGetLastError (META_CONTEXT	contextHandle,
							META_ERROR_REASON *pErrorReason);

/*===========================================================================*/
/** @brief  Get a recording's duration, in msec
 *
 * This function returns the time and packet number of the last recorded index
 * of a recording, for a finished or an on-going recording.
 *
 * @param[in]	url             null term string with source and dest parameters
 *
 * @param[out]      pDuration       duration of file in milliseconds
 *
 * @param[out]      pPacketNum      last indexed packet number
 *
 * @return			META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaGetDuration (char              *url,
                             META_TIME         *pDuration,
                             META_PACKET_NUM   *pPacketNum);


/*===========================================================================*/
/** @brief Force buffers flush
*
* This function is called during recording to request that the temporary MDI
* information kept for the recording be saved.
*
* Saving the temporary information will improve recording integrity and robustness,
* and promises that all the information available for the playback at the point the
* function is called, will always be available for playback
*
*
* @param[in]	contextHandle		Handle of the Recording Context in effect
*
* @return		META_SUCCESS if successful, failure status if not
*
 */
/*===========================================================================*/
META_STATUS MetaRecordCommit (META_CONTEXT contextHandle);
 
/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_RPL */
