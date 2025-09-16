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
META_STATUS MetaManInit	(const STB_RECORD_PARAMS	   *pStbRecordParams,
						 const STB_PLAY_PARAMS		   *pStbPlayParams);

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
 *	@param[in]  contentEncryptionType	indicates whether content is DRM or CA encrypted
 *
 *   @param[out] pMasterConHandle	Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManStartRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_ACTION_TYPE				actionType,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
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
 *	@param[in]  contentEncryptionType	indicates whether content is DRM or CA encrypted
 *
 *   @param[out] pMasterConHandle	    Master Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManAppendRecord	(META_FILE_DIR					directoryHandle,
								 const STB_RECORD_PARAMS	   *pStbRecordParams,
								 META_PACKET_NUM				initialPacketNum,
								 META_ACTION_TYPE				actionType,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT				   *pMasterConHandle);

/*===========================================================================*/
/** @brief Open a Context for Playing
 *
 *   This function opens a new Meta Data Context to start Playing a program, or
 *   an existing Context that already is Recording it.
 *  
 *	 @param[in] src_url				    source of data
 *
 *   @param[in] dest_url				destination (use) for the data
 *
 *	 @param[in] pStbPlayParams			Set Top Box params for Play;
 *								if NULL, we use default minimal params
 *			indexWinWid			Index Entries in buffer for reading from file
 *			assignWinWid		Assignments in buffer for reading from file
 *			valueWinWid			bytes in buffer for reading from Values file
 *
 *	 @param[in]  bConvertOnly		indicates if the playback is opened to convert only
 *
 *	@param[in]  contentEncryptionType	indicates the encryption type of the content
 *
 *   @param[out] pPlayConHandle		Play Context Handle, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaManStartPlay	(META_FILE_DIR					src_url,
								 const char					   *dest_url,
								 const STB_PLAY_PARAMS		   *pStbPlayParams,
								 const XBOOL					bConvertOnly,
								 META_CONTENT_ENCRYPTION_TYPE contentEncryptionType,
								 META_CONTEXT				   *pPlayConHandle);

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
 *	 @param[in]  masterConHandle		Master Context handle
 *
 *   @return META_SUCCESS if data successfully written,
 *						   failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaManFlushRecord	(META_CONTEXT			masterConHandle);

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

/*===========================================================================*/
/** @brief Stop Recording in a Context
 *
 *   This function stops Recording in a Meta Data Context.
 *  
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *   @return META_SUCCESS if no errors occurred, else error status
 *
 */
/*===========================================================================*/
META_STATUS MetaManStopRecord	(META_CONTEXT			masterConHandle);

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

/** @} 
    * End of group belonging
    */
