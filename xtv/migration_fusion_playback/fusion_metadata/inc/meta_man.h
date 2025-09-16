/*===========================================================================*/
/** @mainpage  meta_man.h -- Meta Manager public include file
 *
 * This file contains all definitions required for access to the central source
 * file for the XTV Meta Manager
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#include "meta_var.h" 

/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Meta Manager initialization
 *
 *   This function initializes the Meta Manager.  This involves any required
 *   initialization of static data within this module, plus calling initialization
 *   functions in subsidiary Meta Manager files.
 *  
 *	 @param[in] pStbRecordParams	maximal Set Top Box params for Record
 *
 *	 @param[in] pStbPlayParams			maximal Set Top Box params for Play
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManInit	(const STB_RECORD_PARAMS	*pStbRecordParams,
							 const STB_PLAY_PARAMS 	*pStbPlayParams);

/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaManShutdown(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function calls initialization of meta_var, meta_ind, meta_var module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManSecondInit (void);

/*===========================================================================*/
/** @brief Start a new Context for Recording
 * 
 *   This function opens a new Meta Data Context to start recording a program.
 *  
 *	 @param[in] directoryHandle			handle passed to file open function;
 *
 *	 @param[in] pStbRecordParams		Set Top Box params for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			groupLevels			max levels of Groups that may be defined
 *			maxGroups			max Groups that may be defined
 *			maxVars				max Variables that may be defined
 *			nameBlockLen		length of block to store Group and Variable names
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *			versionId			version string to store in Metadata files
 *
 *	 @param[in]	actionType		action type for this recording
 *
 *   @param[out] pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS		*pStbRecordParams,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle);

/*===========================================================================*/
/** @brief Open a Context for Appending to a Recording
 *
 *   This function opens a new Meta Data Context to start Appending to a program,
 *   or an existing Context that already is Playing it.
 *  
 *	 @param[in]  directoryHandle		handle passed to file open function
 *
 *	 @param[in]  pStbRecordParams	Set Top Box params for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *
 *	 @param[in]	 initialPacketNum	    number of packets in existing program to be
 *								            appended to
 *
 *   @param[in]	 actionType				action type for this recording
 *
 *   @param[out] pMasterConHandle	    Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS		*pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle);

/*===========================================================================*/
/** @brief Truncate by packet                         
 *
 *   This function truncates mdi files by packet.  It is called during free to
 *   synchronize mdi with media streamer.
 *
 *	 @param[in]  masterConHandle	master context handle
 *	 @param[in]  lastPacket			packet at which truncate should begin
 *	 @param[in]  lastTime			time at which truncate should begin
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket,
									 META_TIME				lastTime);


/*===========================================================================*/
/** @brief Perform garbage collection                        
 *
 *   This function performs garbage collection on the given range.
 *
 *	 @param[in]  masterConHandle	master context handle
 *	 @param[in]  startGcPacket		First packet to be GCed
 *	 @param[in]  endGcPacket		First packet that remains after GC
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManGc	(META_CONTEXT			masterConHandle,
							 META_PACKET_NUM		startGcPacket,
							 META_PACKET_NUM		endGcPacket);


/*===========================================================================*/
/** @brief Open a Context for Playing
 *
 *   This function opens a new Meta Data Context to start Playing a program, or
 *   an existing Context that already is Recording it.
 *
 *   @param[in]  pConnectionHandle		-> Xconnection for the Playback,
 *											or NULL for a data-only Playback
 *
 *   @param[in] src_url				    source of data
 *
 *   @param[in] dest_url				destination (use) for the data
 *
 *   @param[in] pStbPlayParams			Set Top Box params for Play;
 *									if NULL, we use default minimal params
 *			indexWinWid			Index Entries in buffer for reading from file
 *			assignWinWid			Assignments in buffer for reading from file
 *			valueWinWid			bytes in buffer for reading from Values file
 *
 *   @param[in] actionType				play / clear play / genral (convert)
 *
 *   @param[out] pPlayConHandle		Play Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManStartPlay	(XCONNECTION				*pConnectionHandle,
								 META_FILE_DIR				src_url,
								 const char				  	*dest_url,
								 const STB_PLAY_PARAMS		*pStbPlayParams,
								 const META_ACTION_TYPE	    actionType,
								 META_CONTEXT			  	*pPlayConHandle);
 
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Divides a Recording Context in two
 *
 *   This function divides a Metadata Context that is open for recording,
 *   splitting off its beginning into a new Context.
 *  
 *	 @param[in]  srcMasterConHandle		currently recording Context
 *
 *   @param[in]  destDirectory			new recording directory specification
 *
 *	 @param[in]  sourcePacket			position, within srcMasterConHandle, of the Divide
 *
 *   @param[out] pDstMasterConHandle	set to new Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle);
#endif
#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Open a Context for Converting a Recording
 *
 *   This function opens a new Meta Data Context to start Appending to a program,
 *   or an existing Context that already is Playing it.
 *  
 *	 @param[in]  directoryHandle		handle passed to file open function
 *
 *   @param[in]  pStbRecordParams		Set Top Box params for Record
 *			indexWinWid			Index Entries in buffer for writing to file
 *			assignBufWid		Assignments in Record Assignments Buffer
 *			assignWinWid		Assignments in buffer for writing to file
 *			valueWinWid			bytes in buffer for writing to Values file
 *
 *   @param[out] pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManStartConversion	(META_FILE_DIR					directoryHandle,
									 const STB_RECORD_PARAMS	   *pStbRecordParams,
									 META_CONTEXT				   *pMasterConHandle);
#endif
/*===========================================================================*/
/** @brief Flush recording's data
 *
 *   This function may called, during a Record session, to flush the accumulated
 *   data to disk.  This probably would be done after adding important data, which
 *   should not be lost if there is a failure before the next periodic flush.
 *  
 *	 @param[in]  masterConHandle	Master Context handle
*	 @param[in]  bTickFlush         indicates if the flush is as a result of timer tick
 *
 *   @return META_SUCCESS if data successfully written,
 *						   failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaManFlushRecord	(META_CONTEXT			masterConHandle,
								 XBOOL				bTickFlush);

/*===========================================================================*/
/**
* MetaManFlushRecordSemAleradyAcquired -- flush the Recording data to disk
*
*	It is consider that the context semaphore already acquired by the caller
*
* This function is called periodically, during a Record session, to flush the
* Context's accumulated data to disk.  It call functions to flush the Index and
* Variables data, and then flushes the Descriptors File Buffer.
*
* INPUTS
*		masterConHandle		Master Context number
*		contextFile		This parameter is included for
*							compatibility with the META_FN_BUFFER_FULL type
*						AND for debug prints.
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*						failure status if an error occurred
*/
/*===========================================================================*/
META_STATUS MetaManFlushRecordSemAleradyAcquired	(META_CONTEXT			masterConHandle,
													 unsigned int			contextFile);

/*===========================================================================*/
/** @brief recover the descriptor and MIT files if exists
*
*   This function may called, during gc that is preformed as part of PFR recovery
*
*	 @param[in]  directoryHandle
*
*   @return META_SUCCESS 
*/
/*===========================================================================*/
META_STATUS	MetaManRecoverFiles(META_FILE_DIR	directoryHandle);

/*===========================================================================*/
/** @brief Copy the descriptor backup file to the descriptor file
*
*	This function acquires and releases the context semaphore!!
*
*	 @param[in]  masterConHandle	Master Context handle
*	 @param[in]  backupFileLength	descriptor backup file (XME) length
*
*   @return META_SUCCESS 
*/
/*===========================================================================*/
META_STATUS	MetaManCopyBackupFiles(META_CONTEXT		masterConHandle,
								   XI64				backupFileLength);

#if (!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Cut start of active recording
 *
 *   This function is called, during a Record session, to remove the Metadata
 *   associated with the beginning of the recording.
 *  
 *	 @param[in]  masterConHandle			Master Context handle
 *
 *	 @param[in]  packetNumber			point before which to remove Metadata
 *
 *   @return META_SUCCESS if no errors encountered,
 *						  failure status if there were
 *
 */
/*===========================================================================*/
META_STATUS MetaManCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);
#endif
/*===========================================================================*/
/** @brief Stop Recording in a Context
 *
 *   This function stops Recording in a Meta Data Context.
 *  
 *	 @param[in]  masterConHandle		Master Context Handle
 *	 @param[in]  bDeleteBackupFile		A flag determining whether or not to
 *										delete the descriptor backup file (XME)
 *
 *   @return META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle,
								 XBOOL					bDeleteBackupFile);

/*===========================================================================*/
/** @brief Stop Playing in a Context
 *
 *   This function stops Playing in a Meta Data Context.
 *  
 *	 @param[in]  playConHandle		Context Handle
 *
 *   @return META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManStopPlay	(META_CONTEXT			playConHandle);

#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Stop Converting a Context
 *
 *   This function stops Converting a Meta Data Context.
 *  
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *	 @param[in]  conversionStatus		completion status of the Conversion
 *
 *   @return		 META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManStopConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus);
#endif
/*===========================================================================*/
/** @brief Allocate resources for GC
 *
 *  
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *   @return		 META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManAllocateGcResources(META_CONTEXT    masterConHandle);


/*===========================================================================*/
/** @brief Free resources for GC allocated by MetaManAllocateGcResources
 *
 *  
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *   @return		 META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManFreeGcResources(META_CONTEXT    masterConHandle);

/*===========================================================================*/
/** @brief Delete the MDI files from the given directory
 * 
 *   This function deletes the MDI files from the given directory.
 *  
 *	 @param[in] directoryHandle	the handle of the directory which contains
 *								the MDI files to delete
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManDeleteFiles(META_FILE_DIR    directoryHandle);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status of Meta Manager context
 *
 *   This function is called, for test purposes, to show a master context's status.
 *  
 *	 @param[in]  masterConHandle		master context to be shown
 *   @param[in]  fullStat				indicates how much status info to print
 */
/*===========================================================================*/
META_STATUS MetaManRecordContextStat	(META_CONTEXT			masterConHandle,
										 int					fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status of Meta Manager context
 *
 *   This function is called, for test purposes, to show a play context's status.
 *  
 *	 @param[in]  playConHandle			play context to be shown
 *   @param[in]  fullStat				indicates how much status info to print
 */
/*===========================================================================*/
META_STATUS MetaManPlayContextStat	(META_CONTEXT			playConHandle,
									 int					fullStat);
#endif

/*===========================================================================*/
/** @brief Refresh the mblock
 *
 *   This function is called when the current mblock should be closed and a new one should be opened
 *  
 *	 @param[in]  masterConHandle			master context to refresh its mblocks
 *   @param[in]  assignWinWid				number of assignments in assignment buffer
 *   @param[in]  valueWinWid				length of values in values buffer
 *   @param[in]  indexWinWid				number of indexes in index buffer 
 */
/*===========================================================================*/
META_STATUS MetaManRefreshMblock	(META_CONTEXT		masterConHandle,
									 META_ASSIGNMENT	assignWinWid,
									 XULONG				valueWinWid,
									 XULONG			  	indexWinWid);

/*===========================================================================*/
/** @brief setting last mblock for append
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaManSetMblockPropertiesForAppend	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief updates the last recorded entry from the record context to the 
* last mblock properties.
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaManUpdateLastEntryToLastMblock(META_CONTEXT		masterConHandle);



/** @} 
    * End of group belonging
    */
