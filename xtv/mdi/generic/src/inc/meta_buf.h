/*============================================================================*/
/** @mainpage meta_buf.h -- Meta Manager Buffer Services include file
 * 
 *  This file contains all definitions required for access to the Meta Manager
 *  buffer services.  These functions are used to copy data to and from the Meta
 *  Manager buffers.
 *  
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 *	
 */
/*============================================================================*/

/******************** TYPE DEFINITIONS ****************************************/

/*============================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle				A handle for a metadata context
 *    @param[in] contextFile				type of Context File		
 *
 */
/*============================================================================*/
typedef META_STATUS (*META_FN_BUFFER_FULL)	(META_CONTEXT			contextHandle,
											 unsigned int			contextFile);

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
 *  @param[in]  fnBufferFull		-> Buffer Full Notification function, or NULL
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*============================================================================*/
META_STATUS MetaBuffersInit	(META_FN_BUFFER_FULL		fnBufferFull);

/*===========================================================================*/
/** @brief Create a Record Buffer
 *
 *   This function opens a Record Buffer, initializing it for use with a new
 *  Context.  File Services functions are called to create the file.
 *
 *  The function does not initialize the minimal play context, it assumes that if 
 *  needed, the function MetaOpenPlayBuffer is called later.
 *
 *  @param[in]  masterConHandle			Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  bufferWidth				number of bytes in the Buffer
 *
 *  @param[in]  bMaxWidth				is bufferWidth the max size of the file?
 *
 *  @param[in]  baseOffset				offset of first data in buffer
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *       already acquired.
 *
 */
/*============================================================================*/
META_STATUS MetaCreateRecordBuffer	(META_CONTEXT			masterConHandle,
									META_CONTEXT_FILE		contextBuffer,
									META_BUFFER_OFF 		bufferWidth,
									XBOOL					bMaxWidth,
									META_FILE_OFF			baseOffset);

/*===========================================================================*/
/** @brief Open a Record Buffer
 *
 *  This function opens a Record Buffer, initializing it for use with a new
 *  Context.  File Services functions are called to create the file.
 *
 *  The function does not initialize the minimal play context, it assumes that if 
 *  needed, the function MetaOpenPlayBuffer is called later.
 *
 *  @param[in]  masterConHandle		Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  bufferWidth				number of bytes in the Buffer
 *
 *  @param[in]  bMaxWidth				is bufferWidth the max size of the file?
 *
 *  @param[out] pBaseOffset			-> offset of first data in buffer, if not NULL
 *
 *  @param[out] pEndOffset				-> offset following last data, if not NULL
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*============================================================================*/
META_STATUS MetaOpenRecordBuffer (META_CONTEXT				masterConHandle,
											META_CONTEXT_FILE		contextBuffer,
									 		META_BUFFER_OFF			bufferWidth,
											XBOOL					bMaxWidth,
									 		META_FILE_OFF		   *pBaseOffset,
									 		META_FILE_OFF		   *pEndOffset);

/*===========================================================================*/
/** @brief Open a Playback Buffer
 *
 *  This function opens a Playback Buffer, initializing it for use with a new or
 * existing Context.  File Services functions are called to open the file and
 * get the segment size for reading data.
 *
 *  @param[in]  playConHandle			Play Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  bufferWidth				minimum number of bytes in the Buffer,
 *								            or 0 for a minimal Play Buffer
 *
 *  @param[in]  bMinPlay				is the buffer minimal play buffer?
 *
 *  @param[out] pBaseOffset			-> offset of first data in buffer, if not NULL
 *
 *  @param[out] pEndOffset				-> offset following last data, if not NULL
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*============================================================================*/
META_STATUS MetaOpenPlayBuffer	(META_CONTEXT			playConHandle,
										 META_CONTEXT_FILE		contextBuffer,
										 META_BUFFER_OFF		bufferWidth,
										 XBOOL					bMaxWidth,
										 META_FILE_OFF		   *pBaseOffset,
										 META_FILE_OFF		   *pEndOffset);

/*===========================================================================*/
/** @brief Truncate a Record Buffer
 *
 *  This function truncates a Record Buffer to a specified length.  File Services
 *  functions are called to truncate the associated files.
 *
 *  @param[in]  masterConHandle			Master Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  truncateOffset			offset at which to truncate the buffer
 *
 *  @return META_SUCCESS META_SUCCESS if successful, failure status if not
 *
 */
/*============================================================================*/
META_STATUS MetaTruncateRecordBuffer	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_FILE		contextBuffer,
										 META_FILE_OFF			truncateOffset);

/*===========================================================================*/
/** @brief Divide a Record Buffer in two
 *
 *  This function is called when a Metadata Context open for recording is divided
 *  in two, splitting off its beginning into a new Context.  The function splits
 *  a Record Buffer in the recording Context, moving the beginning of it into the
 *  new Content's Record Buffer.
 *
 *  For consistency, the source and destination Record Buffers each will have
 *  both a Previous File and a Current File following the Divide, unless the
 *  Previous would be empty.
 *
 *  On entry,
 *   - the source files must be open for write, and may also be for read.
 *
 *  On exit,
 *	 - the source files will be open in the same way(s) as on entry
 *
 *   - the destination files will be open for write.
 *
 *  @param[in]  srcMstrConHandle		currently recording Context
 *
 *  @param[in]  dstMstrConHandle		new recording Context
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  divideOffset			position, within srcMstrConHandle Buffer, to Divide
 *
 *  @param[out] pSourceBase				-> new base offset of source buffer, if not NULL
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*============================================================================*/
META_STATUS MetaDivideRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			divideOffset,
									 META_FILE_OFF		   *pSourceBase);

/*===========================================================================*/
/** @brief Write data into a Record Buffer
 *
 *  This function writes data from a user-specified buffer into a Record Buffer.
 *  If necessary, space for it is freed by flushing the Record Buffer into the
 *  associated file.  If the data is being written to a portion of the Record
 *  Buffer that already has been flushed to the file, the data is written
 *  directly to that file.
 *
 *  The Play Buffer is updated, if the new data overwrites data already in it.
 *
 *  @param[in]  masterConHandle		Master Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[in]  pData				buffer from which to write the data {SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *
 *  @param[in]  dataLength			number of bytes to write
 *   
 *  @param[in]  fileOffset			file offset of the start of the data,
 *							        or an invalid value to add at the end of the buffer
 *
 *  @return Files Descriptor
 *			            nextWriteStart		updated to include newly written data
 *
 *  @return Record Buffer descriptor
 *			            endOffset			updated to include newly written data
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaWriteRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 const void			   *pData,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			fileOffset);

/*===========================================================================*/
/** @brief Copy data within a Record Buffer
 *
 *  This function copies data to the end of a Record Buffer from another point
 *  within it (or in the corresponding or another Context's Play Buffer). If 
 *  necessary, the Record Buffer will first be flushed into the associated file.
 *
 *  @param[in]  srcMstrConHandle	Source Master Context Handle
 *
 *  @param[in]  dstMstrConHandle	Destination Master Context Handle
 *
 *  @param[in]  sourceBuffer		type of Source Context Buffer
 *
 *  @param[in]  destBuffer			type of Destination Context Buffer
 *   
 *  @param[in]  dataLength			number of bytes to write
 *
 *  @param[in] sourceOffset		Source file offset of the data to copy
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaCopyRecordBuffer	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_CONTEXT_FILE		sourceBuffer,
									 META_CONTEXT_FILE		destBuffer,
									 META_BUFFER_OFF		dataLength,
									 META_FILE_OFF			sourceOffset);

/*===========================================================================*/
/** @brief Set moving window into a Playback file
 *
 *  This function sets the range of a Play Buffer as requested by the caller.
 *  If the Play Buffer does not already cover the range, data may be read from
 *  the corresponding file and/or from the corresponding Record Buffer.
 *
 *  If the Play Buffer does not exist, the function simply returns success.  It
 *  is assumed that the corresponding file is open, so that a call to
 *  MetaReadPlayBuffer will return the required data.
 *
 *  @param[in]  playConHandle		Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[in]  windowStart			start of the window, as required by the caller
 *
 *  @param[in]  windowEnd			end of the window, as required by the caller
 *
 *  @return META_SUCCESS if the entire range is in the buffer or
 *						 there is no buffer,
 *						 failure status if not
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaWindowPlayBuffer	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			windowStart,
									 META_FILE_OFF			windowEnd);

/*===========================================================================*/
/** @brief Read from Playback buffer
 *
 *  This function returns data from a Playback buffer, copying it into a
 *  user-specified buffer.  The data must be 
 *	 1)	entirely within the Playback window; or
 *	 2)	entirely within the file and/or Record window.
 *
 *  @param[in]  playConHandle		Play Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[in]  pData				buffer into which to read the data {SIZEPARAM(dataLength) SIZECONST(UNDEFINED)}
 *
 *  @param[in]  dataLength			number of bytes to read
 *
 *  @param[in]  fileOffset			file offset of the start of the data
 *
 *  @return META_SUCCESS if data read, failure status if not
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaReadPlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 void				   *pData,
								 META_BUFFER_OFF		dataLength,
								 META_FILE_OFF			fileOffset);

/*===========================================================================*/
/** @brief Flush a Record Buffer
 *
 *  This function writes any data from the Record Buffer to its file.  It is
 *  called periodically, to ensure that most of the data has been written to
 *  disk, in case a failure unexpectedly interrupts recording.
 *
 *  @param[in]  masterConHandle		Master Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @return META_SUCCESS if data read, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaFlushRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer);

/*===========================================================================*/
/** @brief Cut a Buffer's file
 *
 *  This function cuts a Buffer's file.  This "cut" consists of closing the
 *  Current file (which then becomes the Previous) and opening a new one (which
 *  then becomes the Current).  The new Current overwrites any existing Previous.
 *
 *  If there is a Play Buffer whose range includes data that is being cut, that
 *  range is adjusted accordingly.
 *
 *  @param[in]  masterConHandle		Master Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[out] pBaseOffset			-> new base offset of buffer, if not NULL
 *
 *  @return META_SUCCESS if data read, failure status if not
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaCutBuffer	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextBuffer,
							 META_FILE_OFF		   *pBaseOffset);

/*===========================================================================*/
/** @brief Close a Record Buffer
 *
 *  This function writes any remaining data from the Record Buffer to its file,
 *  and then releases the buffer.  The file is closed for writing and, if there's
 *  no Play Buffer currently allocated, for reading.
 *
 *  @param[in]  masterConHandle		Master Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @return META_SUCCESS if data read, failure status if not
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 */
/*===========================================================================*/
META_STATUS MetaCloseRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer);

/*===========================================================================*/
/** @brief Close a Playback Buffer
 *
 *  This function releases the Playback Buffer's buffer
 *
 *  @param[in]  playConHandle		Play Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @return META_SUCCESS if data read, failure status if not
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaClosePlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer);

/*===========================================================================*/
/** @brief Print information about a Context's record buffers
 *
 *  This function print information about a Context's record buffers
 *
 *  @param[in]  masterConHandle		Master Context Handle
 *  @param[in]  fullStat				indicates how much status info to print
 */
/*===========================================================================*/
META_STATUS MetaBufRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);

/*===========================================================================*/
/** @brief Print information about a Context's play buffers
 *
 *  This function print information about a Context's play buffers
 *
 *  @param[in]  playConHandle		Play Context Handle
 *  @param[in]  fullStat				indicates how much status info to print
 */
/*===========================================================================*/
META_STATUS MetaBufPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat);

/*===========================================================================*/
/** @brief Check if Record resources (buffer / file)
 *         was allocated for a given context
 *
 *  This function checks if there are allocated resources (an open Record Buffer
 *  or / and file) for a given context, and returns accordingly
 *
 *	@param[in]	masterConHandle		Master Context Handle
 *	@param[in]	contextBuffer		type of Context Buffer
 *
 *	@param[out]	pBufferAllocated    XTRUE if a record buffer was allocated, XFALSE otherwise
 *
 *
 *  @return		META_SUCCESS if successful, failure status if not
 *
 */
/*===========================================================================*/ 
META_STATUS MetaBufIsRecordBufferAllocated   (META_CONTEXT           masterConHandle,
                                              META_CONTEXT_FILE      contextBuffer,
                                              XBOOL *pBufferAllocated);

/*===========================================================================*/
/** @brief Deletes the buffer of the given type
 *
 *   This function deletes the buffer of the given type using the file 
 *   services functions.
 *
 *  @param[in]  directoryHandle directory of Context Buffer
 *
 *  @param[in]  contextBuffer type of Context Buffer
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*============================================================================*/
META_STATUS MetaBufDeleteBuffer(META_FILE_DIR        directoryHandle,
								unsigned int    contextBuffer);
 /*===========================================================================*/
/** @brief Read a buffer's descriptor into a buffer
 *
 *  This function reads in the contents of a descriptor file into its corresponding buffer
 *
 *	@param[in]	masterConHandle		Master Context Handle
 *	@param[in]	contextBuffer		type of Context Buffer - Needs to be META_DESC_FILE
 *	@param[in]	startOffset			start offset in file from which to read data
 *	@param[in]	dataLength			length of data
 *
 *
 *  @return		META_SUCCESS if successful, failure status if not
 *
 */
/*===========================================================================*/ 
META_STATUS MetaReadDescIntoMemory	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF		    startOffset,
									 META_BUFFER_OFF		dataLength);

/*===========================================================================*/
/** @brief Backup the contents of record buffer to another file
 *
 *  This function is called by MetaBackupFile.  It copies the contents of one 
 *  file to another by copying the contents of the file's record buffer to another
 *  file.  Currently this is used for the descriptor file only.  The destination 
 *  file is a temporary file that is used in the backup process.
 *
 *	@param[in]	masterConHandle		Master Context Handle
 *	@param[in]	srcContextBuffer	Type of Context Buffer - Source
 *	@param[in]	dstContextBuffer	Type of Context Buffer - Destination
 *
 *  @return		META_SUCCESS if successful, failure status if not
 *
 */
/*===========================================================================*/ 
META_STATUS MetaBufBackupFile   (META_CONTEXT           masterConHandle,
								 META_CONTEXT_FILE		srcContextBuffer,
								 META_CONTEXT_FILE      dstContextBuffer);

/** @} 
    * End of group belonging
    */
