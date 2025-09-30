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
#define O_CREAT 0x0100
#define O_EXCL 0x400
#else
#define O_CREAT 0x200
#define O_EXCL 0x800
#endif

#define FFS_MAX_FILENAME_LENGTH             (255) /*!< Maximum length of the FFS filename*/

#define FFS_INVALID_INDEX 0xFFFF        /*!<Invalid index of FFS  */
#define FFS_MAX_OPEN_FILE 20            /*!<Maximum number of open files */
#define FFS_INVALID_FILE_ID 0xFFFFFFFF  /*!< Invalid ID of FFS file*/

/*! \brief  Permission */
#define  S_IRUSR 0000400 /*!< read permission, owner */
#define  S_IWUSR 0000200 /*!< write permission, owner */
#define  S_IXUSR 0000100/*!< execute/search permission, owner */
#define S_IRWXU  (S_IRUSR | S_IWUSR | S_IXUSR)


/*! \brief  Seek Position  */
#define SEEK_SET	0	/*!< Seek from beginning of file.  */
#define SEEK_CUR	1	/*!< Seek from current position.  */
#define SEEK_END	2	/*!< Seek from end of file.  */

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
   	FFS_ERR_OK,   /*!< Successful */

	FFS_ERR_END_OF_FILE,  /*!< Attempt to write beyond end of file */

	FFS_ERR_FILE,  /*!< Corrupt file */

	FFS_ERR_OUT_OF_SPACE,  /*!< Out of storage space - write operation failed*/

	FFS_ERR_FILE_NOT_FOUND,  /*!< File not found in volume */

	FFS_ERR_FLASH_FAILED,  /*!<  Flash erase or program failure */

    FFS_ERR_PARAMETER,  /*!< Invalid parameter passed to function */

	FFS_ERR_FILE_EXISTS, /*!<  File already exists - on file creation */

    FFS_ERR_NOT_REQUIRED,  /*!< Requested consolidation process is not required*/

    FFS_ERR_TIMEOUT, /*!< Timeout */

    FFS_ERR_OK_CONSOLIDATED,  /*!< Completed OK with a consolidation process */

    FFS_ERR_OPEN_MODE, /*!< wrong open mode */

    FFS_ERR_NOT_SUPPORTED, /*!< FFS is not supported */

    FFS_ERR_MAX_OPEN_FILES_REACHED, /*!< Many files are opened */

    FFS_ERR_FILE_ALLREADY_OPENED /*!< File is allready opened */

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


/*! @} */

#endif


