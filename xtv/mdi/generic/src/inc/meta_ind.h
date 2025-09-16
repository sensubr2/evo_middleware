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
 *	 @param[in] eventOffset			Offset within the Content, from same start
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
 *						            0 if Entry does not mark start of a frame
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
/** @brief Get the last recorded packet and time                 
 *
 *   This function gets the last recorded packet and time.             
 *
 *	@param[in]	playConHandle		Play Context number
 *	@param[out]	pLastPacket			The last packet that was part of the recording.  
 *	@param[out]	pLastTime			The time of the last packet.
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTime(
									META_CONTEXT		playConHandle,
									META_PACKET_NUM		*pLastPacket,
									META_TIME			*pLastTime);

/*===========================================================================*/
/** @brief Get the last recorded packet and time by master context    
 *
 *   This function gets the last recorded packet and time.             
 *
 *	@param[in]	masterConHandle		Master Context number
 *	@param[out]	pLastPacket			The last packet that was part of the recording.  
 *	@param[out]	pLastTime			The time of the last packet.
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeByMaster(
									META_CONTEXT		masterConHandle,
									META_PACKET_NUM		*pLastPacket,
									META_TIME			*pLastTime);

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

/*===========================================================================*/
/** @brief get Absolute Index Time for Offset (ignoring Index Time Base)
*
* Calls MetaIndexGetTime and adds back in the Index Time Base
*  There is an assumption that the basetime will not change between the call to MetaIndexGetTime
*    and when we add back the timebase. This is currently true.
*
* 
*	@param[in]	playConHandle		Context number
*	@param[in]	offset				Offset within the Content, or 'Invalid Value' to indicate its end
*	@param[out]	pTime			-> Time corresponding to the specified Offset
*
*   @return		META_SUCCESS if Time returned,
*		        META_WARN_AFTER_END if the requested offset was	greater than the last entry.
*						META_WARN_BEFORE_BEGIN if the requested offset was smaller than the first entry.
*						failure status if not
*/
/*===========================================================================*/
META_STATUS MetaIndexGetAbsoluteTime	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 META_TIME			   *pTime);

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
 *	 @param[in]  timeMilli			    Time within the Content,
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
										 META_TIME				timeMilli,
										 META_PACKET_NUM	   *pOffset);

/*===========================================================================*/
/** @brief Get Index Offset for corresponding Time
 *
 *   The algorithm assumes that on entry to and exit from the function, the
 *   lastPlayDsc entries are adjacent.  Either may be the lower
 *   of the two.
 *
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[in]  timeMilli			Time within the Content,
 *						            or InvalidUI64 to indicate its end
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
								 META_TIME				timeMilli,
								 META_PACKET_NUM	   *pOffset);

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

/*===========================================================================*/
/** @brief	Convert a given PTS to Time and Packet                                 
*
*  This function is called by the Media Streamer during playback to convert PTS to time/packet.
* 
*	@param[in] playConHandle			Handle of the Context (play handle)
*	@param[in] pPts						Pointer to the PTS value to convert
*	@param[in] startSearchPkt			Packet number from where to begin the search.  
*	@param[in] isSearchForward			XTRUE=search forwards (towards higher packet numbers), 
*										XFALSE=search backward (towards lower packet numbers).  
*										Currently only XFALSE is supported.
*	@param[in] maxSearchTime			Limit (in milli) for how far from the startSearchPkt 
*										the search for the PTS will be conducted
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
 *	 @param[in]  timeMilli		Time within the Content,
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
										 META_TIME				timeMilli,
										 META_ENTRY_TYPE        type,
    									 META_ENTRY		       *pEntry);

/*===========================================================================*/
/** @brief Check if all the first NUM_OF_INDEX_ENTRIES entries are time base
 *     
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[out] pbNotAllTimeBase	->
 *						XFALSE - if no other type than time base was found
 *						XTRUE - if other type than time base was found
 *
 *   @return META_SUCCESS	if check was made,
 *							failure status if not
 */
/*===========================================================================*/
META_STATUS MetaIndexCheckIfAllTimeBase	(META_CONTEXT		playConHandle,
										 XBOOL			   *pbNotAllTimeBase);

/*===========================================================================*/
/** @brief get a bitmask if the entries types of a specific recording
*
*  @param[in] playConHandle play Context number
*
*  @param[out]       pEntryTypeMask       Bitmask of all the X 1st entries types
*
*  @returns          META_SUCCESS if successful, 
*                          failure status if an error occurred
*/
/*===========================================================================*/
META_STATUS MetaIndexGetRecordedEntryTypes (META_CONTEXT             playConHandle,
											META_ENTRY_TYPE         *pEntryTypeMask);

/*===========================================================================*/
/** @brief Initialize typeAllEnts field in the INDEX_MASTER_CONTEXT
 *  according to the entry type sent. In case the type is undefined, a 
 *	heuristic code will decide the type of all entries.
 *	It is called from meta_sup at the end of startPlayback.
 *     
 *   @param[in]  playConHandle		Play Context number
 *
 *	 @param[in]	 typeAllEnts		entry type of all entries (bit mask)
 *
 *	 @return META_SUCCESS	if typeAllEnts was initialized,
 *							failure status if not
 */
/*===========================================================================*/
META_STATUS MetaIndexInitTypeAllEnts (
							META_CONTEXT			playConHandle,
							META_ENTRY_TYPE			typeAllEnts);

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

/*===========================================================================*/
/** @brief Gets packet number of record intial point
 *
 *   Gets packet number of record intial point
 *
 *	 This function returns the packet number and Time of the last record initiation
 *
 *   @param[in]  masterConHandle	Record Context number
 *	 @param[out] pOffset			-> Offset returned
 *   @param[out] pTime				-> Time returned
 *   @return 	META_SUCCESS if Offset returned,
 *						     failure status if not
 *		
 */
/*===========================================================================*/
META_STATUS MetaIndexGetRecordInitialPktAndTime	(META_CONTEXT		masterConHandle,
												 META_PACKET_NUM	*pOffset,
												 META_TIME			*pTime);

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
/** @} 
    * End of group belonging
    */
