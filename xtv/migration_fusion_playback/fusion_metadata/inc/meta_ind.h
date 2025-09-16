/*===========================================================================*/
/** @mainpage meta_ind.h -- Meta Manager Indexing include file
 *
 * This file contains definitions for access to the Meta Manager's Content
 * Indexing facility, from within the Meta Manager.
 *
 * Access to the facility from outside the Meta Manager is defined in file
 * meta_man.h.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 12/27/04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef _H_META_IND
#define _H_META_IND

/******************** TYPE DEFINITIONS ****************************************/

typedef	XULONG				META_INDEX_NUM;		/*!< @brief Index Entry number*/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *
 *   @param[out] pDescLength 	-> length of data that will be written to
 *								Descriptors file by MetaIndexOpenRecord {SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexInit	(unsigned int		   *pDescLength);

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
META_STATUS MetaIndexSecondInit	(void);

/*===========================================================================*/
/** @brief Open Content Index for Recording
 *
 *   This function starts a new Content Index for a program that is about to be
 *  recorded.
 *
 *  The function initializes the Master Context Descriptor and writes header 
 *  information at the beginning of the Descriptors File.  The format of this 
 *  information must match that read by readContextDesc below!
 *
 *   @param[in] masterConHandle		Context number
 *
 *	 @param[in] descFileOffset		where to write data into Descriptors File
 *
 *	 @param[in] bufferEntries		max Index Entries in buffer
 *
 *   @return META_SUCCESS if Content Index created,
 *					      failure status if not
 *
 *   @return Context Descriptor	fields have been initialized:
 *			     descVersion
 *			     entryMsbLen
 *			     firstEntryOff
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexOpenRecord	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_INDEX_NUM			bufferEntries);

/*===========================================================================*/
/** @brief Open Content Index for Appending to a Recording
 *
 *   This function opens an existing Content Index for a program that is about to
 *   be appended to.
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *	 @param[in] descFileOffset		where to read data from Descriptors File
 *
 *	 @param[in] descFileEnd			end of Descriptors File
 *
 *	 @param[in] bufferEntries		max Index Entries in Record buffer,
 *										or 0 if no Entries will be added
 *
 *   @param[in] initialPacketNum	number of packets in existing program to be appended to
 *						             	
 *
 *   @return META_SUCCESS if Content Index opened,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries,
								 META_PACKET_NUM		initialPacketNum);

#ifdef META_BUILD_FUSION
/*===========================================================================*/
/** @brief Sets the number of packets to add to the append point
 *
 *   This function sets the number of packets to be added to the append point
 *   so the rasp events of the append will be given the proper offset.  This 
 *   function is called as a result of a call from mediastreamer which adds
 *   null packets to the stream and calls metadata to notify how many null
 *	 packets were added. 
 *
 *   @param[in] masterConHandle			Master Context number
 *	 @param[in] lastOrigRecordedPkt		The last packet that was part of the 
 *										original recording.  The number of null
 *										packets will be added to this value.
 *	 @param[in] numPktsAdded			The number of null packets added to the
 *										stream file before the append.
 *	 @param[out] pLastPktBeforePadding	The last packet before the NULL padding.
 *	 @param[out] pLastPktAfterPadding	The last packet after the NULL padding.
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexSetNumPacketsToAdd		(META_CONTEXT		masterConHandle,
											META_PACKET_NUM		lastOrigRecordedPkt,
											META_PACKET_NUM     numPktsAdded,
											META_PACKET_NUM    *pLastPktBeforePadding,
											META_PACKET_NUM    *pLastPktAfterPadding);
#endif /* META_BUILD_FUSION */

#ifdef META_BUILD_MHA
/******************************************************************************
*
* MetaIndexUpdateRecInitialPktAndTime -- updates record Initial packet and time
* 
* This API is for supporting PDL append in MHA:
*
* In case of PDL append, the appendOffset is invalid when calling 
* MetaSupOpenRecord. As a result, appPacketOff in meta_var will be set to invalid 
* and recordInitial in meta_ind will be set to lastRecordedEntry.
* Thus we need to update the append packet in meta_var and in meta_ind to be 
* ZERO after calling MetaSupOpenRecord...
* 
* It is the caller responsibility to make sure the indexing is 
* continuous for PDL append. Meaning, after PDL append the packets given 
* to MDI will be absolute and will not start again from zero, 
* thus initialPacketNum should be zero.
*
* INPUTS
*		masterConHandle		Metadata Context for the recording
*		recInitialPkt
*		recInitialTime	
*
* OUTPUTS
*		returns		
*
******************************************************************************/
META_STATUS MetaIndexUpdateRecInitialPktAndTime(META_CONTEXT		masterConHandle,
												META_PACKET_NUM		recInitialPkt,
												META_TIME			recInitialTime);
#endif /* META_BUILD_MHA */

/*===========================================================================*/
/** @brief get the last recorded packet and time                 
 *
 *   This function gets the last recorded packet and time.  It is used for   
 *   synchronization with the media streamer during free.             
 *
 *   @param[in] masterConHandle		Master Context handle
 *	 @param[out] pLastPacket		The last packet that was part of the 
 *									recording.  
 *	 @param[out] pLastTime			The time of the last packet.
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeByMaster(META_CONTEXT		masterConHandle,
												 META_PACKET_NUM	*pLastPacket,
												 META_TIME			*pLastTime);

#ifdef META_BUILD_UNUSED
/*===========================================================================*/
/** @brief get the last recorded packet and time including NULL padding                
*
*   This function gets the last recorded packet and time.  It is used for   
*   get last time & packet.             
*
*   @param[in] masterConHandle		Master Context handle
*	 @param[out] pLastPacket		The last packet that was part of the 
*									recording.  
*	 @param[out] pLastTime			The time of the last packet.
*
*   @return META_SUCCESS if successful,
*						  failure status if couldn't get context
*
*/
/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeWithPaddingByMaster(
										META_CONTEXT		masterConHandle,
										META_PACKET_NUM		*pLastPacket,
										META_TIME			*pLastTime);
#endif /* META_BUILD_FUSION */
												 
/*===========================================================================*/
/** @brief Truncate index files by packet number             
 *
 *   This function truncates the index files during free for synchronization
 *   with the media streamer.
 *
 *   @param[in] masterConHandle	   Master Context number
 *	 @param[in] lastPacketNum	   The packet at which the truncate should start
 *	 @param[in] lastTime		   The time at which the truncate should start
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexTruncateByPacket(META_CONTEXT			masterConHandle,
									  META_PACKET_NUM		lastPacketNum,
									  META_TIME				lastTime);

/*===========================================================================*/
/** @brief Returns if index entry has been saved for this recording
 *
 *   This function checks if an index entries have been saved for this recording
 *
 *   @param[in] masterConHandle		   Master Context number
 *   @param[out] pbEntryHasBeenSaved	   indicates if an index entry has been saved
 *
 *   @return META_SUCCESS		   if successful,
 *					   failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexIsEntrySaved(META_CONTEXT	masterConHandle, 
								  XBOOL	       *pbEntryHasBeenSaved);

/*===========================================================================*/
/** @brief Open a Content Index for Playback
 *
 *   This function opens an existing Content Index for a program that is about to
 *   be played, or allows an already open Index to be read.
 *
 *   @param[in] playConHandle		Play Context number
 *
 *	 @param[in] descFileOffset		where to read data from Index File (if zero)
 *										or Descriptors File (if non-zero)
 *
 *	 @param[in] descFileEnd			end of Descriptors File
 *
 *	 @param[in] bufferEntries		max Index Entries in buffer
 *
 *   @return META_SUCCESS if Content Index opened,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexOpenPlay	(META_CONTEXT			playConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Divides a Recording's Index File in two
 *
 *   This function is called when a Metadata Context open for recording is divided
 *   in two, splitting off its beginning into a new Context.  The function splits
 *   the Index File as required, setting up a new Content Index.
 *
 *   @param[in] srcMstrConHandle		currently recording Context
 *
 *	 @param[in] dstMstrConHandle		new recording Context
 *
 *	 @param[in] descFileOffset			The offset within the descriptors file of the 
 *								            index context
 *
 *	 @param[in] sourcePacket			position, within srcMstrConHandle, of the Divide
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexDivideRecord	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_PACKET_NUM		sourcePacket);
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief  Reset Time Base for a recording
 *
 *   This function sets a recording's Time Base, the point at which its time is 0,
 *   to the current start of the recording.  Any portion that has been Cut is
 *   considered to have happened before then.
 *
 *   @param[in] masterConHandle		Master Context open for recording
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexResetTimeBase	(META_CONTEXT			masterConHandle);
#endif

/*===========================================================================*/
/** @brief Process a RASP Event
 *
 *   This function is called at Record time, whenever an Event has been received
 *   from the RASP.  If it is time to generate an Access Point, based on the
 *   information received, it calls a function to do so.
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *	 @param[in] eventTime			Time of the Entry, from start of Record or Append
 *
 *	 @param[in] eventOffset				Offset within the Content, from same start
 *
 *
 *   @return META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexRaspEvent	(META_CONTEXT			masterConHandle,
								 META_TIME				eventTime,
								 META_PACKET_NUM		eventOffset,
								 META_PTS				pts);

/*===========================================================================*/
/** @brief Records an index access point entry
 *
 *   This function is called at Record time, whenever an access point is to be
 *   written to the index file. This function is a wrapper function for recordEntry
 *   for other Metadata components (for ex. the I-Frame detection module)
 *
 *   The given time and packet are according to the RASP and the append point
 *   is added to the given values
 *
 *   @param[in] masterConHandle	    Context number
 *
 *	 @param[in] entryTime			Time of the Entry, from start of Record or Append
 *
 *	 @param[in] entryOffset			Offset within the Content, from same start
 *
 *	 @param[in] entryType			type of Entry (if any)
 *
 *	 @param[in] frameLength			length of frame starting at this position;
 *						            	0 if Entry does not mark start of a frame
 *
 *   @return META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexRecordEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				entryTime,
									 META_PACKET_NUM		entryOffset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength,
									 META_PTS				pts);

/*===========================================================================*/
/** @brief Records an unique absolute index access point entry
 *			This function just stores the entry in cache (in ascending order
 *			by packet), and then when recordEntry is called, it records the
 *			entries from the cache that are less than the entry for which
 *			recordEntry was called.
 *
 *   The given time and packet are absolute, the append point is NOT added to
 *   the given values
 *
 *   @param[in] masterConHandle	    Context number
 *
 *	 @param[in] entryTime			Time of the Entry, from start of Record or Append
 *
 *	 @param[in] entryOffset			Offset within the Content, from same start
 *
 *	 @param[in] entryType			type of Entry (if any)
 *
 *	 @param[in] frameLength			length of frame starting at this position;
 *						            	0 if Entry does not mark start of a frame
 *
 *   @return META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *   @return META_FAIL_INVALID_PACKET_NUM if there is an index entry 
 *						with packet number greater than offset.  This does not
 *						indicate error, but rather tells the calling function
 *						that its data is outdated. 
 *	 @return failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexRecordUniqueAbsEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				entryTime,
									 META_PACKET_NUM		entryOffset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength);

/*===========================================================================*/
/** @brief Get Index Time for corresponding Offset by a Master
 *							           Context
 *
 *   The algorithm assumes that on entry to and exit from the function, the
 *   lastPlayDsc entries are adjacent.  Either may be the lower
 *   of the two.
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *	 @param[in] offset				Offset within the Content,
 *							        or 'Invalid Value' to indicate its end
 *
 *	 @param[out] pTime				-> Time corresponding to the specified Offset
 *
 *   @return 	META_SUCCESS if Time returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetTimeByMaster	(META_CONTEXT			masterConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime);

/*===========================================================================*/
/** @brief Get Index Time for corresponding Offset
 *
 *   The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 *
 *   @param[in] playConHandle		Play Context number
 *
 *	 @param[in] offset				Offset within the Content,
 *							            or 'Invalid Value' to indicate its end
 *
 *	 @param[out] pTime				-> Time corresponding to the specified Offset
 *
 *   @return 	META_SUCCESS if the requested time is returned,
 *
 *	 @return    META_WARN_AFTER_END if the requested offset was
 *						            greater than the last entry.
 *
 *	 @return	META_WARN_BEFORE_BEGIN if the requested offset was
 *									   smaller than the first entry.
 *									   failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetTime	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime);
#ifdef META_BUILD_UNUSED
/*===========================================================================*/
/** @brief Get Index Offset for corresponding Time by 
 *							             a Master Context
 *  
 *   The algorithm assumes that on entry to and exit from the function, the
 *   lastPlayDsc entries are adjacent.  Either may be the lower
 *   of the two.
 *
 *   @param[in]  masterConHandle		Master Context number
 *
 *	 @param[in]  entryTime			    Time within the Content,
 *							            or InvalidUI64 to indicate its end
 *
 *	 @param[out] pOffset				-> Offset returned
 *
 *   @return 	META_SUCCESS if Offset returned,
 *						     failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetOffsetByMaster	(META_CONTEXT			masterConHandle,
								 META_TIME				entryTime,
								 META_PACKET_NUM	   *pOffset);
#endif
/*===========================================================================*/
/** @brief Get Index Offset for corresponding Time
 *
 *   The algorithm assumes that on entry to and exit from the function, the
 *   lastPlayDsc entries are adjacent.  Either may be the lower
 *   of the two.
 *
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[in]  entryTime				Time within the Content,
 *							            or InvalidUI64 to indicate its end
 *
 *	 @param[out] pOffset			-> Offset returned
 *
 *   @return 	META_SUCCESS if the Offset which correspond to the 
 *						     requested time is returned,
 *
 *	 @return    META_WARN_AFTER_END if the requested time was
 *						            greater than the last entry.
 *
 *	 @return	META_WARN_BEFORE_BEGIN if the requested time was
 *						               smaller than the first entry.	
 *						               failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetOffset	(META_CONTEXT			playConHandle,
								 META_TIME				entryTime,
								 META_PACKET_NUM	   *pOffset);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Get Index Entry for corresponding Time and type
 *
 *   The algorithm assumes that on entry to and exit from the function, the
 *	 lastPlayDsc entries are adjacent.  Either may be the lower
 *	 of the two.
 *	 If a suitable entry is not found lastPlayDsc are not changed
 *	 InvalidUI64 is always bigger than the last recorded time so it is handled 
 *	 at the same way a given time which is after the last time is handled.
 *
 *   @param[in]  playConHandle	Play Context number
 *
 *	 @param[in]  entryTime		Time within the Content,
 *						        or InvalidUI64 to indicate its end
 *
 *	 @param[in]	 type           The type of the entry
 *
 *	 @param[out] pEntry	    -> Entry returned if META_SUCCESS, META_WARN_BEFORE_BEGIN or
 *					            META_FAIL_INDEX_ENTRY_NOT_FOUND
 *
 *   @return 	META_SUCCESS if entry for the given time is returned,
 *
 *	 @return    META_WARN_BEFORE_BEGIN if entry is returned but the given time
 *					                   is before the first entry or before the cut point, or the
 *					                   first suitable entry is after the given time.
 *
 *	 @return	META_WARN_AFTER_END if entry is returned but the given time
 *					                is after the last suitable entry
 *
 *   @return	META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type was not found
 *                                              failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetEntryByTimeType	(META_CONTEXT			playConHandle, 
										 META_TIME				entryTime,
										 META_ENTRY_TYPE        type,
    									 META_ENTRY		       *pEntry);
#endif
/*===========================================================================*/
/** @brief Get the next Index entries for a specified Offset
 *
 *   This function gets the next Index entries for a specified Offset
 *
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[in]  offset				Offset within the Content,
 *
 *	 @param[in]  requestedCount		Requested entries
 *
 *	 @param[in]  type               the type of the required entries
 *
 *	 @param[out] pEntryArray		-> Array of the returned entries
 *
 *	 @param[out] pReturnedCount		-> The number of returned entries {SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if entries returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetNextEntries		(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount);

/*===========================================================================*/
/** @brief Get the previous Index entries for a specified 
 *								          Offset
 *
 *   The given offset may be included if it corresponds to an entry  
 *
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[in]  offset				Offset within the Content,
 *
 *	 @param[in]  requestedCount		Requested entries
 *
 *	 @param[in]  type               the type of the required entries
 *
 *	 @param[out] pEntryArray		-> Array of the returned entries
 *
 *	 @param[out] pReturnedCount		-> The number of returned entries {SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if entries returned,
 *						failure status if not
 *
 *   @note The function sets the lastPlayDsc entries so that they bracket the specified offset.
 */
/*===========================================================================*/
META_STATUS MetaIndexGetPreviousEntries	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount);
#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
/** @brief	Convert a given PTS to Time and Packet                                 
 *
 *  This function is called by the Media Streamer during playback to convert PTS to time/packet.
 * 
 *	@param[in] playConHandle			Handle of the Context (play handle)
 *	@param[in] pPts					Pointer to the PTS value to convert
 *	@param[in] startSearchPkt			Packet number from where to begin the search.  
 *	@param[in] isSearchForward			XTRUE=search forwards (towards higher packet numbers), 
 *									XFALSE=search backward (towards lower packet numbers).  
 *									Currently only XFALSE is supported.
 *	@param[in] maxSearchTime			Limit (in milli) for how far from the startSearchPkt the search for the PTS
 *									will be conducted
 *	@param[out] pOutTime				The time (in milli) corresponding to pPts
 *	@param[out] pOutPacketNumber		The packet number corresponding to pPts
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexConvertPtsToTimeAndPacket (
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PACKET_NUM     	startSearchPkt,					   
					   	XBOOL               	isSearchForward, 
					   	XULONG					maxSearchTime,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber);
#endif
/*===========================================================================*/
/** @brief Checks if an entry was recorded after recording started or 
*	after append
*
*	This function returns XTRUE/XFALSE - if an entry was recorded after
*	startRecord or append
*
*   @param[in]  masterConHandle	Record		Context number
*	@param[out] bFirstEntryWasRecorded
*
*   @return 	META_SUCCESS bFirstRelEntryRecorded was initialized,
*						     failure status if not
*		
*/
/*===========================================================================*/
META_STATUS MetaIndexWasFirstEntryRecordedAfterStart(
						META_CONTEXT	masterConHandle,
						XBOOL			*bFirstEntryWasRecorded);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Perform Review Buffer cut
 *
 *   This function may be called, during a Record session, to cut the recording
 *   as part of Review Buffer maintenance.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *	 @param[in]  packetNumber			point at which to cut
 *
 *   @return 	META_SUCCESS if files were cut,
 *
 *   @return	META_STATUS_FILES_NOT_CUT if params OK,
 *										  but files didn't have to be cut yet
 *										  failure status if error occurred
 */
/*===========================================================================*/
META_STATUS MetaIndexCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);
#endif
/*===========================================================================*/
/** @brief Flush recording's Index data
 *
 *   This function is called periodically, during a Record session, to flush the
 *   accumulated data to disk.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @return 	META_SUCCESS if data successfully written,
 *						     failure status if not
 */
/*===========================================================================*/
META_STATUS MetaIndexFlushRecord	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Close a Content Index for Record
 *
 *   This function closes an Content Index for a program that was being recorded.
 *   We close the Record Buffer and (unless we're also playing) the Play Buffer.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @return 	META_SUCCESS if Content Index closed,
 *						     failure status if not
 */  
/*===========================================================================*/
META_STATUS MetaIndexCloseRecord	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Close a Content Index for Playback
 *
 *   This function closes an Content Index for a program that was being played.
 *   If we're also recording, we replace the Play Buffer with a minimal one.
 *   Otherwise, we simply close the buffer.
 *
 *   @param[in]  playConHandle	Play Context number
 *
 *   @return META_SUCCESS if Content Index closed,
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaIndexClosePlay	(META_CONTEXT			playConHandle);

/*===========================================================================*/
/** @brief Gets the of record intial point
 *
 *   Gets the record intial point
 *
 *   @param[in]  masterConHandle	Record Context number
 *	 @param[out] pOffset			-> Offset returned
 *	 @param[out] pTimeOffset		-> Time returned
 *   @return 	META_SUCCESS if Offset returned,
 *						     failure status if not
 *		
 */
/*===========================================================================*/
META_STATUS MetaIndexGetRecordInitialPosByMaster	(
										META_CONTEXT		masterConHandle,
										META_PACKET_NUM	   *pOffset,
										META_TIME		   *pTimeOffset);
#ifdef META_BUILD_FUSION
/*===========================================================================*/
/** @brief Gets of the append point before the null padding
*
*   @param[in]  masterConHandle	Record Context number
*	@param[out] pOffset			-> Offset returned
*	@param[out] pTimeOffset		-> Time returned
*   @return 	META_SUCCESS if Offset returned,
*						     failure status if not
*		
*/
/*===========================================================================*/
META_STATUS MetaIndexGetRecordAppendPointBeforePaddingByMaster	(
											META_CONTEXT		masterConHandle,
											META_PACKET_NUM	   *pOffset,
											META_TIME		   *pTimeOffset);
#endif

/*===========================================================================*/
/** @brief Delete the index file
 *
 *   This function deletes the index file from the given directory.
 *
 *	 @param[in]   directoryHandle    the handle of the directory which 
 *									 contains the MDI files to delete
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaIndexDeleteFiles(META_FILE_DIR    directoryHandle);

/*===========================================================================*/
/** @brief Refresh the Index Mblocks - update the last entry of the current 
 *         Mblock and create a new Mblock.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  indexWinWid		number of index entry in the index play buffer
 *   @return META_SUCCESS - If refresh succeeded
 *	     failure status - Otherwise.
 */
/*===========================================================================*/
META_STATUS MetaIndexRefreshMblock(	META_CONTEXT  	masterConHandle,
									XULONG			indexWinWid);

/*===========================================================================*/
/** @brief Converts index entry to offset in the index file
 *
 *   This function either acquires and releases the semaphore or it is already
 *   acquired before the call
 *
 *   @param[in]  masterConHandle	Context number
 *   @param[in]  bShouldAcquireSem	should the function acquire the semaphore
 *									or it is already acquired
 *   @param[in]  indexEntry     	The entry to convert
 *   @param[out] pFileOffsetStart   Start offset of the entry
 *   @param[out] pFileOffsetEnd     End offset of the entry (inclusive)
 *   @return META_SUCCESS - If refresh succeeded
 *	     failure status - Otherwise.
 */
/*===========================================================================*/
META_STATUS MetaIndexConvertEntryToFileOffset(
										META_CONTEXT      masterConHandle,
										XBOOL			  bShouldAcquireSem,
									    META_INDEX_NUM    indexEntry,
									    META_FILE_OFF    *pFileOffsetStart,
									    META_FILE_OFF    *pFileOffsetEnd);

/*===========================================================================*/
/** @brief Get the time in milli for last mblock recorded
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[out] pLastMblockTimeMilli   Returned time
 *   @return META_SUCCESS - If refresh succeeded
 *	     failure status - Otherwise.
 */
/*===========================================================================*/
META_STATUS MetaIndexGetLastMblockDuration(META_CONTEXT   masterConHandle,
					   XULONG        *pLastMblockDuration);

/*===========================================================================*/
/** @brief perform GC on index files
*
*
*   @param[in]  masterConHandle		master Context number
*   @param[in]  gcStartPacket		the gc hole start packet
*   @param[in]  gcStartPacket		the gc hole end packet inclusive
*   @return META_SUCCESS 
*		
*/
/*===========================================================================*/
META_STATUS MetaIndexGc	(META_CONTEXT		masterConHandle,
						 META_PACKET_NUM	gcStartPacket,
						 META_PACKET_NUM	gcEndPacket);


/*===========================================================================*/
/** @brief check if GC is needed in index files given truncate point and may delete
*		   last mblock as part of PFR recovery
*
*
*   @param[in]  masterConHandle		master Context number
*   @param[in]  truncatePoint		truncate point
*   @param[out] pBGcNeeded			is GC needed
*
*   @return META_SUCCESS 
*		
*/
/*===========================================================================*/
META_STATUS MetaIndTruncatePreGcHandling(META_CONTEXT		masterConHandle, 
										 META_PACKET_NUM	truncatePoint,
										 XBOOL				*pBGcNeeded);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a play context
 *
 *   Print information about a play context
 *   
 *	 This function shows the current status of a context.
 *
 *   @param[in]  playConHandle	Play Context number
 *   @param[in]  fullStat		indicates how much status info to print
 *   @return META_SUCCESS 
 *		
 */
/*===========================================================================*/
META_STATUS MetaIndexPlayContextStat	(META_CONTEXT		playConHandle,
					 int				fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a record context
 *
 *   Print information about a record context
 *
 *	 This function shows the current status of a context.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  fullStat			indicates how much status info to print
 *   @return META_SUCCESS 
 *		
 */
/*===========================================================================*/
META_STATUS MetaIndexRecordContextStat	(META_CONTEXT		masterConHandle,
					 int				fullStat);
#endif

/*===========================================================================*/
/** @brief setting last mblock for append
*
*   This function acquires and releases the context semaphore 
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaIndexSetMblockPropertiesForAppend	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief updates the last recorded entry from the record context to the 
* last mblock properties.
*
* This function acquires and releases the context semaphore 
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaIndexUpdateLastEntryToLastMblock(META_CONTEXT   masterConHandle);


/*===========================================================================*/
/** @brief returns the last cached time and packet.
*
* This function returns the last cached time and packet
*
*   @param[in]  masterConHandle	Record Context number
*   @param[out]  pTime				Last cahced time
*   @param[out]  pPacketNumber		Last cahced packet
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaIndexGetLastCachedEntry	(META_CONTEXT   masterConHandle,
										 META_TIME		   *pTime,
										 META_PACKET_NUM   *pPacketNumber);

#ifdef META_BUILD_UNUSED
/*===========================================================================*/
/** @brief returns the first time and packet.
*
* This function returns the first time and packet
*
*   @param[in]	 playConHandle		play Context number
*   @param[out]  pTime				Last cahced time
*   @param[out]  pPacketNumber		Last cahced packet
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaIndexGetFirstEntry	(META_CONTEXT   	playConHandle,
									 META_TIME		   *pTime,
									 META_PACKET_NUM   *pPacket);
#endif
/*===========================================================================*/
/** @brief performs an interpolation algorithm between 2 endpoints
*
* This function performs an interpolation algorithm to obtain a result yDes
* where points (xBeg, yBeg), (xDes, yDes), (xEnd, yEnd) are all on a linear
* line.
*
*  @param[in]		xBeg			start value for 'x'
*  @param[in]		xEnd			end value for 'x'
*  @param[in]		xDes			desired value of 'x' between xBeg and xEnd
*  @param[in]		yBeg			start value for 'y'
*  @param[in]		yEnd			end value for 'y'
*
*  @param[out]	yDes 			desired interpolated value for 'y' between yBeg and yEnd
*
*  @returns		META_SUCCESS if successful, 
*				failure status if an error occurred
*/
/*===========================================================================*/
META_STATUS MetaIndexGetInterpolation (XI64		xBeg,
									   XI64		xEnd,
									   XI64		xDes,
									   XI64		yBeg,
									   XI64		yEnd, 
							           XI64	   *yDes);

/*===========================================================================*/
/** @brief get a bitmask if the entries types of a specific recording
*
*  @param[in]	playConHandle	play Context number
*
*  @param[out]	pEntryTypeMask 	Bitmask of all the X 1st entries types
*
*  @returns		META_SUCCESS if successful, 
*				failure status if an error occurred
*/
/*===========================================================================*/
META_STATUS MetaIndexGetRecordedEntryTypes (META_CONTEXT		playConHandle,
											META_ENTRY_TYPE		*pEntryTypeMask);

/** @} 
    * End of group belonging
    */			

#endif

