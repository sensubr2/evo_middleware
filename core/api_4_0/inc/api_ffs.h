/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Flash Filing System
*  Task/Module Name    :    FFS
*  File Name           :    APIFFS.H
*  Author              :    Mohammed Nazeel
*  Originated          :
*
*  Description         :    The application header file for the FFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:40:26  $
*
******************************************************************************/


#ifndef FFS_API_HEADER_INC
#define FFS_API_HEADER_INC

/*! \file api_ffs.h
 *  \brief API for Flash File System (FFS).
 *
 * The FFS allows the persistent storage of files in the flash memory.
 *
 */
/**************
 *  Defines   *
 **************/

/*! \ingroup api_ffs_defines
 * @{
 */

#ifndef STBS
#ifndef O_CREAT
#define O_CREAT 0x0100
#endif
#ifndef O_EXCL
#define O_EXCL 0x400
#endif
#else
#ifndef O_CREAT
#define O_CREAT 0x200
#endif
#ifndef O_EXCL
#define O_EXCL 0x800
#endif
#endif

#define FFS_MAX_FILENAME_LENGTH             (255) /*!< Maximum length of the FFS filename*/

#define FFS_INVALID_INDEX 0xFFFF        /*!<Invalid index of FFS  */
#define FFS_MAX_OPEN_FILE 20            /*!<Maximum number of open files */
#define FFS_INVALID_FILE_ID 0xFFFFFFFF  /*!< Invalid ID of FFS file*/

/*! \brief  Permission */
#ifndef S_IRUSR
#define  S_IRUSR 0000400 /*!< read permission, owner */
#endif
#ifndef S_IWUSR
#define  S_IWUSR 0000200 /*!< write permission, owner */
#endif
#ifndef S_IXUSR
#define  S_IXUSR 0000100 /*!< execute/search permission, owner */
#endif
#ifndef S_IRWXU
#define S_IRWXU  (S_IRUSR | S_IWUSR | S_IXUSR)
#endif


/*! \brief  Seek Position  */
#ifndef SEEK_SET
#define SEEK_SET	0	/*!< Seek from beginning of file.  */
#endif
#ifndef SEEK_CUR
#define SEEK_CUR	1	/*!< Seek from current position.  */
#endif
#ifndef SEEK_END
#define SEEK_END	2	/*!< Seek from end of file.  */
#endif

/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup api_ffs_typedefs
 * @{
 */
/*! \brief   Activities when file is in open mode */
typedef enum
{
   O_RDONLY = 0,
   O_WRONLY ,
   O_RDWR,
   O_NONE
 }OPEN_MODE;


/*! \brief   Error return codes */
typedef enum
{
    FFS_ERR_OK = 0,   /*!< Successful */

    FFS_ERR_END_OF_FILE = 1,  /*!< Attempt to write beyond end of file */

    FFS_ERR_FILE = 2,  /*!< Corrupt file */

    FFS_ERR_OUT_OF_SPACE = 3,  /*!< Out of storage space - write operation failed*/

    FFS_ERR_FILE_NOT_FOUND = 4,  /*!< File not found in volume */

    FFS_ERR_FLASH_FAILED = 5,  /*!<  Flash erase or program failure */

    FFS_ERR_PARAMETER = 6,  /*!< Invalid parameter passed to function */

    FFS_ERR_FILE_EXISTS = 7, /*!<  File already exists - on file creation */

    FFS_ERR_NOT_REQUIRED = 8,  /*!< Requested consolidation process is not required*/

    FFS_ERR_TIMEOUT = 9, /*!< Timeout */

    FFS_ERR_OK_CONSOLIDATED = 10,  /*!< Completed OK with a consolidation process */

    FFS_ERR_OPEN_MODE = 11, /*!< wrong open mode */

    FFS_ERR_NOT_SUPPORTED = 12, /*!< FFS is not supported */

    FFS_ERR_MAX_OPEN_FILES_REACHED = 13, /*!< Many files are opened */

    FFS_ERR_FILE_ALLREADY_OPENED = 14, /*!< File is allready opened */

    FFS_ERR_DIR_ALREADY_EXISTS = 15,  /*!< Directory already exists for the requested path */

    FFS_ERR_ACCESS_DENIED = 16,  /* !<  if there is no enough permission given to application to create the directory.*/

    FFS_ERR_DIR_PATH_NOT_FOUND = 17,  /* !< One of the directory / subdirectory in the given path name - is not found */

    FFS_ERR_NOT_A_DIR = 18, /* !< given pathname is not a directory */

    FFS_ERR_DIR_IS_NOT_EMPTY = 19, /* !< One or more files in the directory are not yet deleted */

    FFS_ERR_DIR_BUSY = 20 /* !< Directory is in use by application or system */


} FFS_ERROR;

/*! @} */

/**************
 *  structs   *
 **************/

/*! \ingroup api_ffs_structs
  * @{
  */

/*! \brief  Configuration of FFS file:file ID,name and mode*/
typedef struct ffs_config
{
    ULONG file_id;
    UBYTE filename[FFS_MAX_FILENAME_LENGTH];
   OPEN_MODE mode;
} FFS_CONFIG;



typedef struct ffs_active_file_names_
{
	UBYTE file_name[FFS_MAX_FILENAME_LENGTH];
} FFS_ACTIVE_FILE_NAMES;

typedef struct ffs_active_files_info_
{
	ULONG no_of_active_files;
	FFS_ACTIVE_FILE_NAMES *p_active_file_names;
} FFS_ACTIVE_FILES_INFO;



/*! @} */

/****************************STRUCTURES SECLARATIONS END***********************************/

/**************
 *  Functions   *
 **************/

/*! \ingroup api_ffs_functions
 * @{
 */
/****************************************************************************
 *
 *  Function Name : APIFFS_Open
 *
 ******************************************************************************/
/*!
 *  \brief              This opens an existing file or creates a new file within the FFS.
 *
 *  \param[in]      *filename                Pointer to a null terminated filename
 *  \param[in]      open_mode             The mode flag determining how the file is to be opened
 *  \param[in]      file_size                  The size of the file when the mode is to create a new file
 *  \param[in]      create                     Create flag
 *  \param[out]    *file_id                    Returns a unique file id
 *  \param[in]      open_flag                For Future use

 *  \return            FFS_ERROR
 *                        FFS_ERR_OK                          Successful return
 *                        FFS_ERR_OUT_OF_SPACE       Out of storage space
 *                        FFS_ERR_FILE_NOT_FOUND     File not found in volume
 *                        FFS_ERR_FLASH_FAILED         Flash erase or program failure
 *                        FFS_ERR_FILE_EXISTS            File already exists - on file creation
 *                        FFS_ERR_PARAMETER             Invalid parameter passed to function
 *
 *  \sa                 api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create, ULONG *file_id, const ULONG open_flag);
/****************************************************************************
 *
 *  Function Name : APIFFS_Close
 *
 ******************************************************************************/
/*!
 *  \brief            This closes an existing file.
 *
 *  \param[in]      file_id          File identifier
 *
 *  \return         FFS_ERROR
 *                     FFS_ERR_OK                          Successful return
 *
 *  \sa              api_ffs_typedefs
 *
 ******************************************************************************/
extern  FFS_ERROR APIFFS_Close(const ULONG file_id);

/****************************************************************************
 *
 *  Function Name : APIFFS_Write
 *
 ******************************************************************************/
/*!
 *  \brief               This function writes a file data entry to the file system.
 *
 *  \param[in]      file_id            Identifies the file
 *  \param[in]      offset             Byte offset into file
 *  \param[in]      *data             Pointer to the data buffer to be written
 *  \param[in]      length            No of bytes to be written
 *  \param[in]      write_flag       For Future use
 *
 *  \return           FFS_ERROR
 *                       FFS_ERR_OK                       Successful return
 *                       FFS_ERR_END_OF_FILE        Write beyond the end of file attempted.
 *                       FFS_ERR_FLASH_FAILED        Flash device fail
 *
 *  \sa                 api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,ULONG write_flag);


/****************************************************************************
 *
 *  Function Name : APIFFS_Read
 *
 ******************************************************************************/
/*!
 *  \brief                  This function reads file data into a buffer..
 *
 *  \param[in]           file_id              File identifier
 *  \param[in]           offset              Byte offset into file
 *  \param[in]           *data              Pointer to the data buffer receiving.
 *  \param[in,out]      *length            Bytes to read / actual bytes read
 *
 *  \return                 FFS_ERROR
 *                             FFS_ERR_OK                Successful return
 *                             FFS_ERR_FILE_ERROR  Corrupt file.
 *                             FFS_ERR_PARAMETER   Invalid parameter passed to function
 *
 *  \sa                       api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
                        UBYTE *data,  ULONG * length);


/****************************************************************************
 *
 *  Function Name : APIFFS_Delete
 *
 ******************************************************************************/
/*!
 *  \brief                 This requests the FFS to delete a file.
 *
 *  \param[in]        *filename      Pointer to null terminated name of file to be removed
 *
 *  \return              FFS_ERROR
 *                          FFS_ERR_OK                          Successful return
 *                          FFS_ERR_FILE_NOT_FOUND     No matching file is found
 *                          FFS_ERR_FLASH_FAILED          Flash device failure
 *
 *  \sa                   api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_Delete(const UBYTE *filename);


/****************************************************************************
 *
 *  Function Name : APIFFS_GetFileInfo
 *
 ******************************************************************************/
/*!
 *  \brief                  This requests the FFS to get information regarding a file.
 *
 *  \param[in]          *filename           Pointer to null terminated name of file to be removed
 *  \param[out]        *file_id               File identifier
 *  \param[out]        *file_size            File size of requested file
 *
 *  \return                FFS_ERROR
 *                            FFS_ERR_OK                            Successful return
 *                            FFS_ERR_FILE_NOT_FOUND       No matching file is found
 *                            FFS_ERR_PARAMETER               Invalid parameter specified.
 *
 *  \sa                     api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size);

/****************************************************************************
 *
 *  Function Name : APIFFS_GetFileSize
 *
 ******************************************************************************/
/*!
 *  \brief              This requests the FFS to get size of a file.
 *
 *  \param[in]      file_id             File identifier
 *  \param[out]   *file_size         File size of requested file
 *
 *  \return            FFS_ERROR
 *                        FFS_ERR_OK                              Successful return
 *                        FFS_ERR_FILE_NOT_FOUND        no matching file is found
 *                        FFS_ERR_PARAMETER                 Invalid parameter specified.
 *
 *  \sa                 api_ffs_typedefs
 *
 ******************************************************************************/
extern FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size);


/****************************************************************************
 *  Function Name : APIFFS_CreateDirectory
 *
 ***************************************************************************/
/*!  \brief    Creates a new directory in the flash file system.
 *  \param[in]  : dir_name    Name of the directory to be created.
 *
 *  \return         FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_DIR_ALREADY_EXISTS - if directory already exists for the requested path
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_OUT_OF_SPACE - Not enough flash memory space to create directory for the given path
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name);

/****************************************************************************
 *  Function Name : APIFFS_DeleteDirectory
 *
 ***************************************************************************/
/*! \brief   : Deletes a directory in the flash file system.
 *  \param [in]  : dir_name : Name of the directory to be given.
 *
 *  \return         FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name);

/****************************************************************************
 *  Function Name : APIFFS_GetNoOfActiveFileNames
 *
 ***************************************************************************/
/*! \brief   : This is used to get all the no of active files that are
 *                       matching with given dir name
 *
 *  \param [in]  : dir_name - Name of the dir that need to be look for.
 *                          If dir name is specified it will look for the given directory name.
 *                          If dir name is passed as NULL, it will look for the entire FFS volume.
 *             [Out] : no_of_active_files - update the no of active files that are matching
 *                                                            with the given dir name.
 *  \return      FFS_ERR_OK          Success
 *  FFS_ERR_FILE	  If Mem lock fails
 ******************************************************************************/

FFS_ERROR APIFFS_GetNoOfActiveFileNames (UBYTE *dir_name, ULONG *no_of_active_files);

/****************************************************************************
 *  Function Name : APIFFS_GetAllActiveFileNames
 *
 ***************************************************************************/
/*! \brief   : This is used to get all the no of active files and its file names that are
 *                       matching with given dir name
 *
 *  \param [in]  : dir_name - Name of the dir that need to be look for.
 *                           ffs_active_file_info->p_active_file_names->no_of_active_files -
 *                             No of active files that need to look for.
 *                          If dir name is specified it will look for the given directory name.
 *                          If dir name is passed as NULL, it will look for the entire FFS volume.
 *            [Out] : ffs_active_file_info->p_active_file_names->file_name - Contains the name fo the files
 *                          that are matching with the dir name.
 *  \return      FFS_ERR_OK          Success
 *  FFS_ERR_FILE	  If Mem lock fails
 ******************************************************************************/

FFS_ERROR APIFFS_GetAllActiveFileNames( UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info);

#ifdef  JFFS_USED

/****************************************************************************
 *  Function Name : ConvertOpenFlags
 *
 ***************************************************************************/
/*!  \brief    Converts open flags from apiffs.h to corresponding values in fcntl.h
 *  \param[in]  : open_mode   open falg value.
 *
 *  \return         open_mode based on the fcntl.h
 ******************************************************************************/

int ConvertOpenFlags(int open_mode);

#endif

/*! @} */

#endif


