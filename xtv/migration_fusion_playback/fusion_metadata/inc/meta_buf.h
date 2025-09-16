/*============================================================================*/
/** @mainpage meta_buf.h -- Meta Manager Buffer Services include file
 *
 * This file contains all definitions required for access to the Meta Manager
 * buffer services.  These functions are used to copy data to and from the Meta
 * Manager buffers.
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

/*============================================================================*/
/** @brief callback for a change of the buffer window {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle			A handle for a metadata context
 *	  @param[in] contextBuffer			type of Context File
 *
 */
/*============================================================================*/
typedef void (*META_FN_BUF_WINDOW_CHANGED)	(META_CONTEXT			contextHandle,
											 META_CONTEXT_FILE		contextBuffer);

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
META_STATUS  MetaBuffersSecondInit(void);

/*===========================================================================*/
/** @brief Get play file segment length
 *
 *  This function returns the segment length, the unit of access to be used
 *  (when possible) for file operations.  The calling function passes the minimum
 *  width of its buffer, which may be used to help compute the optimal segment
 *  length.
 *
 *  For optimal buffer XTVFS performance, the segment length should be a power of
 *  2.  To allow a buffer whose size is not too much greater than bufferWidth, we
 *  return the largest multiple of 2 that is no greater than (bufferWidth/2).
 *
 *  @param[in]  bufferWidth			minimum number of bytes in buffer
 *
 *  @param[out] pSegmentLength		-> segment length to be used
 *
 */
/*===========================================================================*/
void MetaGetPlaySegmentLength  (META_BUFFER_OFF			bufferWidth,
							 	XULONG					*pSegmentLength);

/*===========================================================================*/
/** @brief calculate the reocrd buffer size 
 *
 *  Calculate the record buffer size according to the client request.
 *	If it is the xmd buffer, the file size won't be bigger than the demand, 
 *  so there is no need to take into consideration the alignment issue, 
 *  since the file is already aligned and the demand includes the entire file.
 *
 *  @param[in]    demand			the needed buffer size 
 *
 *  @param[in]    bMaxPossibleLen	indicate if the demand is the maximum size of the file that represented by the buffer 
 *
 *  @param[out]  pBufferSize		-> the real buffer size, consider alignment issue
 *
 *  @return void
 *
 */
/*============================================================================*/
void MetaBufCalcRecBufSize(META_BUFFER_OFF demand, XBOOL bMaxPossibleLen, META_BUFFER_OFF *pBufferSize);

/*===========================================================================*/
/** @brief calculate the playback buffer size 
 *
 *   calculate the palyabck buffer size according to the client request
 *   and the segment width according to buffer size. keeping proportion 
 *   between the request and the segment with.
 *
 *   NOTE: the segment is not necessarily the real disk (XTVFS) segment, 
 *   but the buffer segment.
 *
 *  @param[in]    demand		the needed buffer size 
 *
 *  @param[out]  pBufferSize	-> the real buffer size, consider alignment issue
 *
 *  @param[out]  pSegmentSize	-> the segment size
 *
 *  @return void
 *
 */
/*============================================================================*/
void MetaBufCalcPlayBufSize(META_BUFFER_OFF demand, META_BUFFER_OFF *pAllocationSize, META_BUFFER_OFF *pSegmentSize);

/*===========================================================================*/
/** @brief Create a Record Buffer
 *
 *   This function opens a Record Buffer, initializing it for use with a new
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
 *  @param[in]  baseOffset				offset of first data in buffer
 *
 *  @param[in]    bMaxPossibleLen		indicate if the bufferWidth is the 
 * 										maximum size of the file that represented 
 *										by the buffer (ie XMD)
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
									 META_BUFFER_OFF		bufferWidth,
									 META_FILE_OFF			baseOffset,
									 XBOOL 					bMaxPossibleLen);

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
 *  @param[in]    bMaxPossibleLen		indicate if the bufferWidth is the 
 * 										maximum size of the file that represented 
 * 										by the buffer 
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
META_STATUS MetaOpenRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_BUFFER_OFF		bufferWidth,
									 XBOOL 					bMaxPossibleLen,
									 META_FILE_OFF		   *pBaseOffset,
									 META_FILE_OFF		   *pEndOffset);

/*===========================================================================*/
/** @brief Reads the descriptor file to the buffer
 *
 *
 *  @param[in]  masterConHandle		Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer where the
 *									descriptor file is
 *
 *  @param[in]  startOffset			file offset of the start of the data
 *
 *  @param[in]  dataLength			number of bytes to read
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore
 *  already acquired.
 *
 */
/*============================================================================*/
META_STATUS MetaReadFileIntoMemory	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF		    startOffset,
									 META_BUFFER_OFF		dataLength);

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
 *  @param[out] pBaseOffset				-> offset of first data in buffer, if not NULL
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
								 META_FILE_OFF		   *pBaseOffset,
								 META_FILE_OFF		   *pEndOffset);

/*===========================================================================*/
/** @brief Registers a buffer window listener
 *
 *  This function registers a listener to be called when the playback buffer
 * window changes, specifically in MetaWindowPlayBuffer (currently the only
 * possibility).
 *
 *  @param[in]  playConHandle			Play Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @param[in]  bufWindowListener		The listener to be called when the
 *								            playback buffer window changes
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 *  @pre This function shouldn't be called again before MetaBufUnRegisterWindowListener.
 *
 *  @pre This function will succeed only if a play buffer exists.
 *
 */
/*============================================================================*/
META_STATUS MetaBufRegisterWindowListener	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer,
											 META_FN_BUF_WINDOW_CHANGED	bufWindowListener);

/*===========================================================================*/
/** @brief Unregisters the buffer window listener
 *
 *  This function unregisters the listener of the playback buffer window changes.
 * No callback will be called when the window changes.
 *
 *  @param[in]  playConHandle			Play Context Handle
 *
 *  @param[in]  contextBuffer			type of Context Buffer
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 *  @pre MetaBufRegisterWindowListener should have been called before calling this
 *	function. This function shouldn't be called again until another listener is
 *	registered. MEANING: Do not call this function, or MetaBufRegisterWindowListener
 *	two or more times in a row.
 *
 */
/*============================================================================*/
META_STATUS MetaBufUnRegisterWindowListener	(META_CONTEXT				playConHandle,
											 META_CONTEXT_FILE			contextBuffer);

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

#ifdef META_BUILD_LEGACY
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
#endif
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
/** @brief Check if the data is fully included in the play or record buffers
 *
 * This function checks the range of the data passed to it, against the limits of the Play Buffer. 
 * If the play buffer does not cover the range, the function check if the play and record buffer
 * are adjacent, if so the function check if the record buffer covers the range.
 *
 * If the Play Buffer does not exist, the function fails.
 * Calling MetaReadPlayBuffer (for the checked range) after verifying that the range is buffered should
 * cause retrieval from the buffer only, without reading from files. The only exception is when the 
 * range is split between the play and record buffer.
 *
 *  @param[in]  playConHandle		Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[in]  dataStart			start of the range of data to check for
 *
 *  @param[in]  dataEnd				end of the range of data to check for
 *
 *  @return META_SUCCESS if the entire range is in the buffer
 *		   META_FAIL_DATA_NOT_IN_BUFFER if data not in buffer
 *						 failure status if error occurred
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaBufCheckIfDataIsBuffered	(META_CONTEXT			playConHandle,
									         META_CONTEXT_FILE		contextBuffer,
									         META_FILE_OFF			dataStart,
									         META_FILE_OFF			dataEnd);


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
/** @brief Sets the end of a Play Buffer if it is beyond the given end
 *
 *  *** This function should ONLY be called as a result of late assignment
 *		arrival ***
 *
 *  @param[in]  playConHandle		Play Context Handle
 *
 *  @param[in]  contextBuffer		type of Context Buffer
 *
 *  @param[in]  endOffset			offset at which to end the buffer
 *
 *  @return META_SUCCESS META_SUCCESS if successful, failure status if not
 *
 */
/*============================================================================*/
META_STATUS MetaSetEndPlayBuffer	(META_CONTEXT			playConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 META_FILE_OFF			endOffset);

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
 *  @param[out] pBufferFlushed		Will only be initialized if 
 *									pBufferFlushed != NULL.
 *									It will	be XTRUE, if buffer was flushed 
 *									and XFALSE if buffer wasn't flushed.  
 *									Even upon failure status, this will
 *									contain a valid value representing 
 *									what really occurred.
 *
 *  @return META_SUCCESS if data read, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaFlushRecordBuffer	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextBuffer,
									 XBOOL				    *pBufferFlushed);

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
META_STATUS MetaBufIsRecordBufferAllocated   (
										META_CONTEXT         masterConHandle,
                                        META_CONTEXT_FILE    contextBuffer,
                                        XBOOL				*pBufferAllocated);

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
META_STATUS MetaBufDeleteBufferByDir(META_FILE_DIR      directoryHandle,
				     META_CONTEXT_FILE 	contextBuffer);

/*===========================================================================*/
/** @brief Deletes the primary file of the given type
 *
 *   This function deletes the file of the given type using the file
 *   services functions.
 *
 *  @param[in]  masterConHandle master context handle
 *
 *  @param[in]  contextBuffer type of Context Buffer
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*============================================================================*/
META_STATUS MetaBufDeleteFile(META_CONTEXT		masterConHandle,
							  META_CONTEXT_FILE		contextBuffer);



/*===========================================================================*/
/** @brief Deletes the primary file of the given type
*
*   This function deletes the file of the given type using the file
*   services functions.
*
*  @param[in]  masterConHandle	master context handle
*
*  @param[in]  contextBuffer	type of Context Buffer
*
*  @param[in]  startGcMblock	first mblock to be deleted
*
*  @param[in]  endGcMblock		last mblock to be deleted inclusive
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*============================================================================*/
META_STATUS MetaBufDeleteGcFiles(META_CONTEXT		masterConHandle,
								 META_CONTEXT_FILE  contextBuffer,
								 META_MBLOCK_NUM	startGcMblock,
								 META_MBLOCK_NUM	endGcMblock);

/*===========================================================================*/
/** @brief update current\prev files after Gc at end of file
*
*  @param[in]  masterConHandle	master context handle
*
*  @param[in]  contextBuffer	type of Context Buffer
*
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*============================================================================*/
META_STATUS MetaBufUpdateMstrFilesAfterGcEndFile(META_CONTEXT		masterConHandle,
												 META_CONTEXT_FILE  contextBuffer);

/*===========================================================================*/
/** @brief backup a file
 *
 * This function performs backup of the given file, while deleting the previous backup.
 * The backup file created will be the contents of the buffer at the time of call.
 * The original file will be empty as the result of the call.
 *
 * This function should currently be only used for OLD file formats
 *
 * This function should currently be only used for descriptors’ file (META_DESC_FILE).
 *
 *  @param[in] masterConHandle 	The context of the recording.
 *  @param[in] srcContextBuffer	context buffer to back up
 *  @param[in] dstContextBuffer context buffer to back up to
 *  @param[in] tmpContextBuffer tmp context buffer to use during backup
 *
 *  @return META_SUCCESS on success,
 *  @return	META_FAILURE if the contextBuffer is not META_DESC_FILE,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file
 */
/*===========================================================================*/
META_STATUS MetaBufBackupFile(META_CONTEXT			masterConHandle,
						      META_CONTEXT_FILE		srcContextBuffer,
						      META_CONTEXT_FILE		dstContextBuffer,
							  META_CONTEXT_FILE		tmpContextBuffer);

/*===========================================================================*/
/** @brief recover a file in a given directory
 *
 * This function performs recovery of the given file, using the previous backup.
 * The backup file won’t exist as the result of the call, and the original file
 * will be overwritten by the backup.
 *
 * This function should currently be only used for OLD file formats
 *
 *
 *  @param[in] directoryHandle		The directory of the recording.
 *  @param[in] srcContextBuffer		context buffer to copy from (the backup file)
 *  @param[in] dstContextBuffer		context buffer to copy to (the orig file)
 *
 *  @return	META_SUCCESS on success,
 *  @return	META_FAILURE if the contextBuffer is not META_DESC2_FILE,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file	,
 */
/*===========================================================================*/
META_STATUS MetaBufRecoverFileByDir(META_FILE_DIR		directoryHandle,
								    META_CONTEXT_FILE	srcContextBuffer,
									META_CONTEXT_FILE	dstContextBuffer);

/*===========================================================================*/
/** @brief Copy a file in a given context
*
** This function should currently be only used for OLD file formats
*  It can be used to copy from primary file to secondary file and vise versa
*  but not to copy from secondary file to secondary file.
*
*  @param[in] directoryHandle		The directory of the recording.
*  @param[in] srcContextBuffer		context buffer to copy from
*  @param[in] dstContextBuffer		context buffer to copy to
*  @param[in] srcContextFile		context file to copy from
*  @param[in] dstContextFile		context file to copy to
*  @param[in] bSrcPrimary			XTRUE = srcContext is primary, XFALSE = dstContext is primary
*  @param[in] srcFileLength			source file leangth
*
*  @return	META_SUCCESS on success, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaBufCopyFile(META_CONTEXT			masterConHandle,
							META_CONTEXT_FILE		srcContextBuffer,
							META_CONTEXT_FILE		dstContextBuffer,
							unsigned int			srcContextFile,
							unsigned int			dstContextFile,
							XBOOL					bSrcPrimary,
							XULONG					srcFileLength);

/*===========================================================================*/
/** @brief updates the play buffers before doing GC so the buffers will not 
*		   contain information that was GC'ed 
*
*
*  @param[in]  playConHandle	play context handle
*
*  @param[in]  masterConHandle	master context handle
*
*  @param[in]  contextBuffer	type of Context Buffer
*
*  @param[in]  startGcMblock	first Mblock that is GCed
*
*  @param[in]  endGcMblock		end Mblock that is GCed
*
*  @param[in]  startGcOffset	first offset that is GCed
*
*  @param[in]  endGcOffset		last offset that is GCed (Inclusive)
*
*  @param[in]  gcPlayPosition	is the play position is before or after the GC hole
*
*  @param[in]  validOffset		a valid offset in the file that not GCed
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*============================================================================*/
META_STATUS MetaBufUpdatePlayBeforeGc(META_CONTEXT			playConHandle, 
									  META_CONTEXT			masterConHandle,
									  META_CONTEXT_FILE		contextBuffer,
									  META_MBLOCK_NUM		startGcMblock,
									  META_MBLOCK_NUM		endGcMblock,
									  META_FILE_OFF			startGcOffset,
									  META_FILE_OFF			endGcOffset,
									  META_GC_PLAY_POSITION	gcPlayPosition,
									  META_FILE_OFF			validOffset);


/*===========================================================================*/
/** @brief get length of file by a directory
 *
 * This function returns the length of the specified file in a specified
 * directory.
 *
 * This function should currently be only used for OLD file formats
 *
 *  @param[in] directoryHandle	the directory to check in
 *  @param[in] contextBuffer	type of Context Buffer
 *
 *	@param[out] pFileLength			-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not	
 */
/*===========================================================================*/
META_STATUS MetaBufGetFileLengthByDir (META_FILE_DIR		directoryHandle,
									   META_CONTEXT_FILE	contextBuffer,
									   META_FILE_OFF	   *pFileLength);

/*===========================================================================*/
/** @brief updates the current file base.  
*
* This function used to update current base offset in case it was changed during 
* the recording currently it is used for late assignment only.
*
*
*  @param[in] masterConHandle 	The context of the recording.
*  @param[in] contextBuffer	type of Context Buffer
*
*
*  @return META_SUCCESS if successful, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaBufUpdateCurrentBase (META_CONTEXT		masterConHandle,
									  META_CONTEXT_FILE	contextBuffer);

#ifndef META_NON_DEBUG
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
#endif

#ifndef META_NON_DEBUG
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
#endif

/** @} 
    * End of group belonging
    */
