/*===========================================================================*/
/** @mainpage meta_fil.h -- Meta Manager File Services include file
 * 
 *  This file contains all definitions required for access to the XTV Meta
 *  Manager platform-specific File Services.  While a different services source
 *  file is required for each platform, this include file is platform-independent.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 2-10-03
 *
 * @image html nds_color.jpg
 *
 *
 */
/*===========================================================================*/

/******************** TYPE DEFINITIONS ****************************************/

typedef	XULONG				META_FILE_RW_LENGTH;	/*!< @brief  length to read/write to file {SIZECONST(META_FILE_RW_LENGTH)} */

/** @defgroup enums Enumerations 
 *
 * @{
 */

/** @brief Define file active modes as a bit mask, since a file may be active in more than
  one of these modes at a time. */
typedef enum _META_FILE_MODES
{
	META_FILE_MODE_NULL		= 0,   /*!< @brief file not active in any mode */
	META_FILE_MODE_WRITE	= 1,   /*!< @brief file in mode write */
	META_FILE_MODE_READ		= 2	   /*!< @brief file in mode read */
} META_FILE_MODES;

/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Meta Manager File Services initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within this module.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesInit	(void);

/*===========================================================================*/
/** @brief Initialize structure for new files
 *
 *   This function prepares for the creation of new files, for Recording a program.
 *
 *  The caller may specify the name of an existing file or directory, or the name
 *  of a new directory to be created.
 *	 - If the name is of a file, the Metadata creates its files with the same
 *	   name, but different types.
 *	 - If the name is of a directory, the Metadata creates its files within that
 *	   directory.
 *  Either way, the function saves the name of the file or directory for later
 *  use.
 *
 *  The function does not initialize the minimal play context, it assumes that the
 *  function MetaFilesPlayOpenOld is called later.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  directoryHandle		directory specification
 *
 *
 *  @return META_SUCCESS if file structure initialized,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesCreateNew	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle);

/*===========================================================================*/
/** @brief Initialize a master structure for existing files
 *
 *   This function prepares for the opening of existing files, for Appending to or
 *  Playing a program.
 *
 *  The caller may specify the name of an existing file or directory.
 *	 - If the name is of a file, the Metadata creates its files with the same
 *	   name, but different types.
 *	 - If the name is of a directory, the Metadata creates its files within that
 *	   directory.
 *  Either way, the function saves the name of the file or directory for later
 *  use.
 *
 *  The function does not initialize the minimal play context, it assumes that the
 *  function MetaFilesPlayOpenOld is called later.
 *
 *
 *  The function does not initialize the minimal play context, it assumes that the
 *  function MetaFilesPlayOpenOld is called later.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  directoryHandle		directory specification
 *
 *  @return META_SUCCESS if file structure initialized,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesMasterOpenOld	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle);

/*===========================================================================*/
/** @brief Initialize a play structure for existing files
 *
 *  This function prepares for the opening of existing files, for Playing a program.
 *
 *  @param[in]  playConHandle		Play Context number
 *
 *  @return META_SUCCESS if file structure initialized,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesPlayOpenOld	(META_CONTEXT			playConHandle);

/*===========================================================================*/
/** @brief Create file and open for Writing
 *
 *  This function opens a new file for Writing, for use in Record.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file structure initialized,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCreateFileWrite	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Open file for Writing
 *
 *  This function opens an existing file for Writing, for use in Append.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaOpenFileWrite	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Open existing file for Reading
 *
 *  This function opens an existing file for reading, for use in Playback.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Play Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaOpenFileRead	(META_CONTEXT			playConHandle,
								 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Truncate a file that is open for Writing
 *
 *  This function truncates a file that has been opened for Writing.
 *
 *  @param[in]  masterConHandle		Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *	@param[in]	truncateOffset		offset within the file at which to truncate
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaTruncateWriteFile	(META_CONTEXT			masterConHandle,
									 unsigned int			contextFile,
									 META_FILE_OFF			truncateOffset);

/*===========================================================================*/
/** @brief Divide a file across two Contexts
 *
 *  This function divides a Context File, moving the beginning of it to a new
 * file in a different Context.  The source and destination files may overlap,
 * with some data remaining in both following the Divide.
 * 
 * The source cut point must be "rounded" down, based on the granularity imposed
 * by XTVFS; the overlap is copied from the source file to the destination one.
 *
 * On entry, only the source file MUST be only open for write.
 * On exit, both the source and destination files
 *
 *  @param[in]  srcMstrConHandle		Master Context to move from
 *
 *  @param[in]  dstMstrConHandle		Master Context to move to
 *
 *	@param[in]	contextFile				type of Context File
 *
 *	@param[in]	requestSourceCut		requested bytes to cut from start of source file
 *
 *	@param[in]	destLength				bytes to move from start to destination file
 *
 *	@param[out]	pActualSourceCut		-> actual position at which the source file was
 *								            cut, if META_SUCCESS
 *
 *  @return META_SUCCESS if length returned,
 *							failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaDivideFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile,
							 META_FILE_OFF			requestSourceCut,
							 META_FILE_OFF			destLength,
							 META_FILE_OFF		   *pActualSourceCut);

/*===========================================================================*/
/** @brief Get length of file
 *
 *  This function returns the length of the specified file.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @param[in]  bShouldPrint		if the file length should be printed
 *
 *	@param[out]	pFileLength			-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile,
								 XBOOL					bShouldPrint,
								 META_FILE_OFF		   *pFileLength);

/*===========================================================================*/
/** @brief get length of file by a directory
 *
 * This function returns the length of the specified file in a specified
 * directory.  This function always prints the file length.
 *
 *  @param[in] contextFile		type of Context File
 *  @param[in] directoryHandle	the directory to check in
 *
 *	@param[out] pFileLength			-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not	
 */
/*===========================================================================*/
META_STATUS MetaGetFileLengthByDir	(unsigned int			contextFile,
									 META_FILE_DIR			directoryHandle,
								 	 META_FILE_OFF		   *pFileLength);

/*===========================================================================*/
/** @brief Get length of file by its name
 *
 *  This function returns the length of the specified file.
 *
 *  @param[in]  fileSpec		the file name
 *
 *  @param[in]  bShouldPrint	if the file length should be printed
 *
 *	@param[out]	pFileLength		-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFileLengthByName (char				*fileSpec,
									 XBOOL				 bShouldPrint,
									 META_FILE_OFF		*pFileLength);

/*===========================================================================*/
/** @brief Get the modes of the file that is currently 
 *										   active
 *
 *  This function returns the modes of the file that is currently active, i.e the 
 * modes for which there is a valid file handle.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *	@param[out]	pFileModes      -> the active modes, either META_FILE_MODE_NULL or 
 *						            META_FILE_MODE_WRITE
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFileMasterActiveModes   (META_CONTEXT		masterConHandle,
								            unsigned int		contextFile,
											META_FILE_MODES	   *pFileModes);

/*===========================================================================*/
/** @brief Get the modes of the file that is currently 
 *								         active
 *
 *  This function returns the modes of the file that is currently active, i.e the 
 * modes for which there is a valid file handle.
 *
 *  @param[in]  playConHandle		Play Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *	@param[out]	pFileModes          -> the active modes, either META_FILE_MODE_NULL or 
 *						                META_FILE_MODE_WRITE
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFilePlayActiveModes   (META_CONTEXT			playConHandle,
								          unsigned int			contextFile,
										  META_FILE_MODES	   *pFileModes);

/*===========================================================================*/
/** @brief Write to file
 *
 *  This function writes contiguous data from a user-supplied buffer into a
 *  file.  The data is flushed to the disk file, unless there will be another
 *  write to the file immediately after this one.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @param[in]  pData				buffer from which to read the data
 *
 *  @param[in]  fileOffset			file offset at which to write the data,
 *							            or META_MAX_FILE_OFF to write at end of file
 *
 *	@param[in]	dataLength			number of bytes to write
 *
 *  @param[in]  moreToCome			True if additional write(s) will follow this one,
 *							            False if not
 *
 *  @return META_SUCCESS if data written,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaWriteFile	(META_CONTEXT			masterConHandle,
							 unsigned int			contextFile,
							 const void			   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	dataLength,
							 int					moreToCome);

/*===========================================================================*/
/** @brief Read from file by a Play Context
 *
 *  This function reads contiguous data from a file into a user-supplied buffer.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Play Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @param[in]  pData				buffer from which to read the data
 *
 *  @param[in]  fileOffset			file offset of the start of the data
 *
 *	@param[in]	requestedLength		(maximum) number of bytes to read
 *
 *	@param[out]	pActualLength		-> number of bytes actually read, if META_SUCCESS;
 *							            if NULL, META_SUCCESS returned only if
 *							            requestedLength bytes read
 *
 *  @return META_SUCCESS if data read,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaReadFile	(META_CONTEXT			playConHandle,
							 unsigned int			contextFile,
							 void				   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	requestedLength,
							 META_FILE_RW_LENGTH   *pActualLength);

/*===========================================================================*/
/** @brief Close a file
 *
 *  This function closes a file that was open for Writing.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file closed,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCloseWriteFile	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Close a file
 *
 *  This function closes a file that was open for Reading.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file closed,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Verifies that there are no open write handles
 *
 *  This function verifies that there are no open write handles 
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @return META_SUCCESS if file structure closed,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesRecordClose	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Close master structure if it is not used
 *
 *  This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 *  @param[in]  masterConHandle		Master Context number
 *
 *  @return META_SUCCESS if file structure closed,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesMasterClose	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief  Close play structure for files
 *
 *  This function verifies that there are no open read handles and closes the 
 *  play structure
 *
 *  @param[in]  playConHandle		Play Context number
 *
 *  @return META_SUCCESS if file structure closed,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesPlayClose	(META_CONTEXT		playConHandle);

/*===========================================================================*/
/** @brief Delete a file, if it exists
 *
 *  This function deletes a file.  If the file does not exist, the function
 *  returns the appropriate status, but does not print an error message.
 *
 *  @param[in]  masterConHandle		Context number
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaDeleteFile	(META_CONTEXT			masterConHandle,
							 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Move a file from one Context to another
 *
 *  This function moves a file from one Context to another, using the
 *  XTVFS_Rename function.
 *	 --	 If the file is open, it is closed and reopened in the same mode.
 *	 --	 If a file of that name already exists in the Destination Context, it is
 *		 deleted.
 *
 *  On entry, the source file MUST be only open for write.
 *
 *  @param[in]  srcMstrConHandle		Master Context to move from
 *
 *  @param[in]  dstMstrConHandle		Master Context to move to
 *
 *  @param[in]  contextFile				type of Context File
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMoveFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile);

/*===========================================================================*/
/** @brief Get Master Context Handle of open files
 *
 *  This function returns the Handle of the Context for which the specified
 *  files (directory) are in use.  An error status is returned if no Context
 *  currently is using the specified files.
 *
 *  On entry, the source file MUST be only open for write.
 *
 *  @param[in]  directoryHandle		directory specification
 *
 *  @param[out] pMasterConHandle		Context Handle, if META_SUCCESS
 *
 *  @return META_SUCCESS if directoryHandle's Context found,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaFilesGetMasterContext	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle);

/*===========================================================================*/
/** @brief Get Directory Handle according to a given context
 *
 *  This function returns the Directory Handle of the given Context 
 *
 *	This function assumes that the start/stop semaphore is already acquired!!
 *
 *  @param[in]	masterConHandle		Master Context handle
 *  @param[out] pDirectoryHandle	directory Handle
 *
 *  @return META_SUCCESS if directoryHandle found, failure status if not
 */
/*===========================================================================*/
META_STATUS MetaFilGetDirHandle	(META_CONTEXT		masterConHandle,
								 META_FILE_DIR		*pDirectoryHandle);

/*===========================================================================*/
/** @brief Get file segment length
 *
 *  This function returns the segment length, the unit of access to be used
 *  (when possible) for file operations.  The calling function passes the minimum
 *  width of its buffer, which may be used to help compute the optimal segment
 *  length.
 *
 *  For optimal buffer XTVFS performance, the segment length should be a power of
 *  2.  To allow a buffer whose size is not too much greater than bufferWidth, we
 *  return the largest value of 2 that is no greater than (bufferWidth/2).
 *
 *  @param[in]  bufferWidth			minimum number of bytes in buffer
 *
 *  @param[out] pSegmentLength		-> segment length to be used
 *
 *  @return META_SUCCESS if length returned,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetSegmentLength	(META_BUFFER_OFF		bufferWidth,
									 META_FILE_RW_LENGTH   *pSegmentLength);

/*===========================================================================*/
/** @brief Delete a file located in the given directory, if it exists
 *
 *  This function deletes a file.  If the file does not exist, the function
 *  returns the appropriate status, but does not print an error message.
 *
 *  @param[in]  directoryHandle		directory of the files to delete
 *
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaDeleteFileByDir(META_FILE_DIR        directoryHandle,
								unsigned int    contextFile); 

/*===========================================================================*/
/** @brief seeks within a file
 *
 *  This function perfors seek within a file according to the given offset.
 *
 *  @param[in]  playConHandle		Context number
 *	
 *  @param[in]  contextFile			type of Context File
 *
 *  @param[in]  fileOffset			offset within the file at which to seek to		
 *
 *  @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaSeekFile(META_CONTEXT			playConHandle,
						 unsigned int			contextFile,
						 META_FILE_OFF			fileOffset);
/*===========================================================================*/
/** @brief backup a file
 *
 * This function performs backup of the given file, while deleting the previous backup.
 * The backup file created will be the contents of the buffer at the time of call.
 * A temporary file is created during the backup process which is later deleted
 *
 * This function should currently be only used for descriptors’ file (META_DESC_FILE).
 *
 *  @param[in] masterConHandle 	: The context of the recording.
 *  @param[in] srcContextBuffer	: File to back up (has to be META_DESC_FILE)
 *  @param[in] backupContextBuffer : File to back up to (META_DESC2_FILE)
 *
 *  @return META_SUCCESS on success,
 *  @return	META_FAILURE if the contextBuffer is not META_DESC_FILE,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file
 */
/*===========================================================================*/
META_STATUS MetaBackupFile(META_CONTEXT			masterConHandle,
						   META_CONTEXT_FILE	srcContextFile,
						   META_CONTEXT_FILE	backupContextFile);

/*===========================================================================*/
/** @brief recover a file in a given directory
 *
 * This function performs recovery of the given file, using the previous backup.
 * This function should currently be only used for descriptors’ file 
 * (META_DESC2_FILE).
 * The backup file won’t exist as the result of the call, and the original file
 * will be overwritten by the backup.
 *
 * This function should currently be only used for descriptors’ file 
 * (META_DESC2_FILE).
 *
 *  @param[in] directoryHandle	: The directory of the recording.
 *  @param[in] srcContextBuffer	: File to back up (has to be META_DESC2_FILE).
 *  @param[in] backupContextBuffer : File to back up to (has to be META_DESC_FILE)
 *
 *  @return	META_SUCCESS on success,
 *  @return	META_FAILURE if the contextBuffer is not META_DESC2_FILE,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file	,
 */
/*===========================================================================*/
META_STATUS MetaRecoverFileByDir(META_FILE_DIR		directoryHandle,
								 unsigned int		backupContextFile,
								 unsigned int		origContextFile);

/*===========================================================================*/
/** @brief Print information about the Record Context's files
 *
 *  This function shows the current status of the Context's files.
 *
 *  @param[in]  masterConHandle		Context number
 *  @param[in]  fullStat			indicates how much status info to print
 *  @return META_SUCCESS 
 *
 *  @pre This function assumes that it is called with the Master context semaphore 
 *  already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaFilRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);

/*===========================================================================*/
/** @brief Print information about the Play Context's files
 *
 *  This function shows the current status of the Context's files.
 *
 *  @param[in]  playConHandle		Context number
 *  @param[in]  fullStat			indicates how much status info to print
 *
 *  @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
								 int				fullStat);


/** @} 
    * End of group belonging
    */
