/*===========================================================================*/
/** @mainpage meta_fil.h -- Meta Manager File Services include file
 *
 * This file contains all definitions required for access to the XTV Meta
 * Manager platform-specific File Services.  While a different services source
 * file is required for each platform, this include file is platform-independent.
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

#define IS_BUFFER_OLD_FORMAT(contextBuffer) \
	(   ((contextBuffer) == META_DESC_FILE) \
	 || ((contextBuffer) == META_DESC2_FILE) \
	 || ((contextBuffer) == META_DESC3_FILE) \
	 || ((contextBuffer) == META_MIT_INDEX_FILE) \
	 || ((contextBuffer) == META_MIT_ASSIGN_FILE) \
	 || ((contextBuffer) == META_MIT_INDEX2_FILE) \
	 || ((contextBuffer) == META_MIT_INDEX3_FILE) \
	 || ((contextBuffer) == META_MIT_ASSIGN2_FILE) \
	 || ((contextBuffer) == META_MIT_ASSIGN3_FILE) \
	)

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
META_STATUS MetaFilesSecondInit(void);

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
/** @brief create directory by path
 *
 *  @param[in]  directoryHandle		directory specification
 *
 *
 *  @return META_SUCCESS if file structure initialized,
 *		   META_FAIL_ALREADY_EXIST if folder already exist
 *						 failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaFileCreateDir	(META_FILE_DIR			directoryHandle);

/*===========================================================================*/
/** @brief remove directory by path
 *
 *  @param[in]  directoryHandle		directory specification
 *
 *
 *  @return META_SUCCESS if file structure initialized,
 *						 failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaFileRemoveDir	(META_FILE_DIR			directoryHandle);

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
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if file structure initialized,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCreateFileWrite	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile);

/*===========================================================================*/
/** @brief Open file for Writing
 *
 *  This function opens an existing file for Writing, for use in Append.
 *
 *  @param[in]  masterConHandle		Master Context number
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaOpenFileWrite	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux);

/*===========================================================================*/
/** @brief Open existing file for Reading
 *
 *  This function opens an existing file for reading, for use in Playback.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Play Context number
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaOpenFileRead	(META_CONTEXT		  playConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux);

/*===========================================================================*/
/** @brief Truncate a file that is open for Writing
 *
 *  This function truncates a file that has been opened for Writing.
 *
 *  @param[in]  masterConHandle		Context number
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *
 *	@param[in]	truncateOffset		offset within the file at which to truncate
 *
 *  @return META_SUCCESS if file opened,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaTruncateWriteFile	(META_CONTEXT		  masterConHandle,
								     META_CONTEXT_FILE    contextBuffer,
									 unsigned int		  contextFile,
									 META_FILE_OFF		  truncateOffset);

#ifdef META_BUILD_LEGACY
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
#endif
/*===========================================================================*/
/** @brief Get length of file
 *
 *  This function returns the length of the specified file.
 *
 *  @param[in]  masterConHandle		Master Context number
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *
 *	@param[out]	pFileLength			-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 META_FILE_OFF	       *pFileLength);

/*===========================================================================*/
/** @brief get length of file by a directory
 *
 * This function returns the length of the specified file in a specified
 * directory.
 *
 *  *** It is assumed that this function is ONLY called for the new format ***
 *
 *  @param[in] directoryHandle	the directory to check in
 *  @param[in] contextBuffer	type of Context Buffer
 *  @param[in] contextFile		type of Context File
 *
 *	@param[out] pFileLength			-> file length
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not	
 */
/*===========================================================================*/
META_STATUS MetaGetFileLengthByDir	(META_FILE_DIR		  directoryHandle,
									 META_CONTEXT_FILE    contextBuffer,
									 unsigned int		  contextFile,
									 META_FILE_OFF		 *pFileLength);

/*===========================================================================*/
/** @brief get length of file by it's name
 *
 * This function gets the length of a file, using an FS function.
 *
 *  @param[in] fileSpec			full file specification
 *
 *	@param[out] pFileLength			-> file length  if META_SUCCESS
 *													otherwise, Invalid
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not	
 */
/*===========================================================================*/
META_STATUS MetaGetFileLengthByName (char				*fileSpec,
									 META_FILE_OFF		*pFileLength);

/*===========================================================================*/
/** @brief Get the modes of the file that is currently 
 *										   active
 *
 *  This function returns the modes of the file that is currently active, i.e the 
 * modes for which there is a valid file handle.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  masterConHandle		Master Context number
 *  @param[in]  contextBuffer		type of Context Buffer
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
											META_CONTEXT_FILE   contextBuffer,
								            unsigned int		contextFile,
											META_FILE_MODES	   *pFileModes);

/*===========================================================================*/
/** @brief Get the modes of the file that is currently 
 *								         active
 *
 *  This function returns the modes of the file that is currently active, i.e the 
 * modes for which there is a valid file handle.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Play Context number
 *  @param[in]  contextBuffer		type of Context Buffer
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
										  META_CONTEXT_FILE     contextBuffer,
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
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *  @param[in]  pData				buffer from which to read the data
 *  @param[in]  fileOffset			file offset at which to write the data,
 *							            or META_MAX_FILE_OFF to write at end of file
 *	@param[in]	dataLength			number of bytes to write
 *  @param[in]  moreToCome			True if additional write(s) will follow this one,
 *							            False if not
 *
 *  @return META_SUCCESS if data written,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaWriteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE      contextBuffer,
							 unsigned int			contextFile,
							 XBOOL					bIsAux,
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
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *  @param[in]  pData				buffer from which to read the data
 *  @param[in]  fileOffset			file offset of the start of the data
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
							 META_CONTEXT_FILE      contextBuffer,
							 unsigned int			contextFile,
							 XBOOL					bIsAux,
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
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *
 *  @return META_SUCCESS if file closed,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCloseWriteFile	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux);

/*===========================================================================*/
/** @brief Close a file
 *
 *  This function closes a file that was open for Reading.
 *
 *** This function assumes that it is called with the Master context semaphore 
 *** already acquired.
 *
 *  @param[in]  playConHandle		Context number
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *
 *  @return META_SUCCESS if file closed,
 *						 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 XBOOL					bIsAux);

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
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if length returned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaDeleteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextBuffer,
							 unsigned int			contextFile);

#ifdef META_BUILD_LEGACY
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
#endif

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
/** @brief Delete a file located in the given directory, if it exists
 *
 *  This function deletes a file.  If the file does not exist, the function
 *  returns the appropriate status, but does not print an error message.
 *
 *  @param[in]  directoryHandle		directory of the files to delete
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  contextFile			type of Context File
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaDeleteFileByDir(META_FILE_DIR			directoryHandle,
								META_CONTEXT_FILE		contextBuffer,
								unsigned int			contextFile);

/*===========================================================================*/
/** @brief Delete a file located in the given directory, if it exists
*	
*  This function delete the new format, and delete all the files in the
*  specified directory according to the contextBuffer.
*  This function deletes a file.  If the file does not exist, the function
*  returns the appropriate status, but does not print an error message.
*
*  @param[in]  directoryHandle		directory of the files to delete
*  @param[in]  contextBuffer		type of Context Buffer
*
*  @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaDeleteNewFileByDir(META_FILE_DIR   directoryHandle,
								   unsigned int    contextBuffer);

/*===========================================================================*/
/** @brief seeks within a file
 *
 *  This function shows the current status of the Context's files.
 *
 *  @param[in]  playConHandle		Context number
 *  @param[in]  contextFile			type of Context File
 *  @param[in]  contextBuffer		type of Context Buffer
 *  @param[in]  fileOffset			offset within the file at which to seek to
 *  @param[in]  bIsAux				whether this file is an auxiliary file
 *
 *  @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaSeekFile(META_CONTEXT			playConHandle,
						 META_CONTEXT_FILE		contextBuffer,
						 unsigned int			contextFile,
						 META_FILE_OFF			fileOffset,
						 XBOOL					bIsAux);

/*===========================================================================*/
/** @brief backup a file
 *
 * This function performs backup of the given file, while deleting the previous backup.
 * The backup file created will be the contents of the buffer at the time of call.
 * The original file will be empty as the result of the call.
 *
 *  @param[in] masterConHandle 	The context of the recording.
 *  @param[in] srcContextBuffer	context buffer to back up 
 *  @param[in] srcContextFile	context file to back up 
 *  @param[in] dstContextBuffer context buffer to back up to
 *  @param[in] dstContextFile   context file to back up to
 *
 *  @return META_SUCCESS on success,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file
 *  @return	META_FAILURE otherwise
 */
/*===========================================================================*/
META_STATUS MetaBackupFile(META_CONTEXT			masterConHandle,
						   META_CONTEXT_FILE    srcContextBuffer,
						   unsigned int			srcContextFile,
						   META_CONTEXT_FILE    dstContextBuffer,
						   unsigned int			dstContextFile);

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
 *
 *  @param[in] directoryHandle	The directory of the recording.
 *  @param[in] srcContextBuffer	context buffer to copy from (the backup file)
 *  @param[in] srcContextFile	context file to copy from (the backup file)
 *  @param[in] dstContextBuffer context buffer to copy to (the orig file)
 *  @param[in] dstContextFile   context file to copy to (the orig file)
 *
 *  @return	META_SUCCESS on success,
 *  @return	META_FAIL_FILE_SYSTEM if cannot create a main or backup file	,
 *  @return	META_FAILURE otherwise
 */
/*===========================================================================*/
META_STATUS MetaRecoverFileByDir(META_FILE_DIR			directoryHandle,
								 META_CONTEXT_FILE		srcContextBuffer,
							     unsigned int			srcContextFile,
							     META_CONTEXT_FILE		dstContextBuffer,
							     unsigned int			dstContextFile);

/*===========================================================================*/
/** @brief checks if a given file exists
 *
 *  @param[in]  masterConHandle		Context number
 *  @param[in]  contextBuffer			type of Context Buffer
 *  @param[in]  contextFile				type of Context File
 *  @param[out] pbFileExists   Boolean which tells if the file exists or not
 *
 *  @return	META_SUCCESS on success,
 */
/*===========================================================================*/
META_STATUS MetaValidateFile(	META_CONTEXT			masterConHandle,
							 	META_CONTEXT_FILE		contextBuffer,
							 	unsigned int			contextFile,
								XBOOL					*pbFileExists);


/*===========================================================================*/
/** @brief returns full path for given masterConHandle
 *
 *  This function returns full path related to the given masterConHandle
 *
 *  @param[in]  masterConHandle	Context number
 *  @param[out]  shrecPath			string allocated for full path of shrec
 *
 *  @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaGetShrecPath(META_CONTEXT			masterConHandle,
							 	char				   *shrecPath);

/*===========================================================================*/
/** @brief return true if the file is multiple files format
*
*  This function shows return if the file is multiple files format (MIT enabled)
*  or it is in old files format.
*
*  @param[in]   masterConHandle	        Context number
*  @param[out]  bIsMultipleFileFormat	indicates if the file is multiple or old
*
*  @return META_SUCCESS 
*
*/
/*===========================================================================*/
META_STATUS MetaFilIsMultipleFileFormat(META_CONTEXT			masterConHandle,
										XBOOL				   *bIsMultipleFileFormat);

/*===========================================================================*/
/** @brief returns file name
*
*
*  @param[in]   masterConHandle		context number
*  @param[in]  	contextBuffer			type of Context Buffer
*  @param[in]  	contextFile			The contextFile is used for new buffer  
									format, i.e for mblock number
*  @param[out]	pFileName			A pointer to file's name
*
*  @return META_SUCCESS  if successfull, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaGetFileName(META_CONTEXT		masterConHandle,
							META_CONTEXT_FILE	contextBuffer,
							unsigned int		contextFile,
							char				*pFileName);


/*===========================================================================*/
/** @brief copy a file to a new file
 *
 *
 *	copy file to new file the dest file will be created. the write and the read are done by a buffer that suppiled by
 *	the client
 *
 *  @param[in]  srcFilePathAndName		src file
 *  @param[in]  destFilePathAndName		destination file
 *  @param[in]  pCopyBuffer				buffer to make the copy by it
 *  @param[in]  bufferLen				buffer len
 *
 *
 *  @return META_SUCCESS if file structure initialized,
 *		   META_FAIL_ALREADY_EXIST if folder already exist
 *						 failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaFileCopyFile(
					char		*srcFilePathAndName,
					char		*destFilePathAndName,
					void		*pCopyBuffer,
					XULONG		bufferLen);

/*===========================================================================*/
/** @brief returns file name
*
*
*  @param[in]   	pDirPath				directory path
*  @param[in]  	contextFile			The contextFile is used for new buffer  
									format, i.e for mblock number
*  @param[out]	pFileName			A pointer to file's name
*
*  @return META_SUCCESS  if successfull, and file exits, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaFileGetLegacyFileName(	char				*pDirPath,
									unsigned int		contextFile,
									char				*pFileName);

#ifndef META_NON_DEBUG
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
#endif

#ifndef META_NON_DEBUG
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
#endif

/** @} 
    * End of group belonging
    */
