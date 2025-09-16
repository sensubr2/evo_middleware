/*
    Copyright (c) NDS Limited 2008
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/** 
 

<h2>File operation interface </h2>
 
*/

#ifndef RFS_H_
#define RFS_H_




/**
 @defgroup RFS_Func  File operation interface
 @{
*/


#define RFS_STATUS_OK				0	/*!< @brief Status is OK */
#define RFS_STATUS_ERR_NOMEM		1	/*!< @brief Not enough kernel memory */
#define RFS_STATUS_ERR_NOTDIR		2	/*!< @brief A component of the path prefix is not a directory */
#define RFS_STATUS_ERR_INTERNAL		3	/*!< @brief Internal FS error  */
#define RFS_STATUS_ERR_EBADF		4	/*!< @brief the fd argument is not a valid file descriptor */
#define RFS_STATUS_ERR_EEXIST		5	/*!< @brief the file name already exists */

typedef uint32_t	RFS_STATUS;

/**  @brief Open a file in a mounted filesystem.
  *  @param[in] filePath path of the file to open.
  *  @param[in] flags open flags. O_RDONLY, O_RDWR, O_CREAT is mandatory
  *  @return file descriptor if OK
  *  @return -1 if failed.
  *  @post If successful, the functions returns a file descriptor.
  *  @see @link RFS_Close RFS_Close @endlink 
  */
int RFS_Open(char *filePath, 
					int flags);

/**  @brief Close a file which has been previously opened by RFS_Open.
  *  @param[in] fd file descriptor of the file to be closed.
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @post If successful, RFS_STATUS_OK.
  *  @pre file descriptor must have been created by the function RFS_Open
  *  @see @link RFS_Open RFS_Open @endlink 
  */
RFS_STATUS RFS_Close(int fd);

/**  @brief Read data from an open file into application buffer.
  *  @param[in] fd file descriptor of the file to be read.
  *  @param[in] buf address of the application buffer.
  *  @param[in] count Number of byte to copy in the application buffer.
  *  @return returns the number of byte actually read if OK
  *  @return -1 if failed
  *  @pre file descriptor must have been created by the function RFS_Open
  *  @see @link RFS_Open RFS_Open  @endlink 
  */
ssize_t RFS_Read(int fd, 
					void *buf, 
					int count);


/**  @brief Write data from into open file from application buffer.
  *  @param[in] fd file descriptor of the file to be read.
  *  @param[in] buf address of the application buffer.
  *  @param[in] count Number of byte to write in file.
  *  @return returns the number of byte actually written if OK
  *  @return -1 if failed
  *  @pre file descriptor must have been created by the function RFS_Open
  *  @see @link RFS_Open RFS_Open  @endlink 
  */
ssize_t RFS_Write(int fd, 
					void *buf, 
					int count);


/**  @brief Set the file pointer associated with the file descriptor fd.
  *  @param[in] fd file descriptor returned by a previous call to RFS_Open.
  *  @param[in] offset file offset relative to the origin defined by whence.
  *  @param[in] whence specifies the origin used for measuring the offset (SEEK_SET, SEEK_CUR, SEEK_END).
  *  @return returns the offset in bytes from the beginning of the file if OK
  *  @return -1 if failed
  *  @pre file descriptor must have been created by the function RFS_Open
  *  @see @link RFS_Open RFS_Open @endlink 
  */
off_t RFS_Lseek(int fd, 
					off_t offset, 
					int whence);

/**  @brief FDM directory handle.
*/
typedef uint32_t	RFS_DIR;

/**  @brief Open a directory in a mounted filesystem.
  *  @param[in] dirPath filePath path of the directory to open.
  *  @return returns a pointer to a RFS_DIR that can be used for further access to the directory if OK 
  *  @return returns a NULL pointer if failed
  *  @post RFS_Closedir has to be called to close the directory.
  *  @see @link RFS_Closedir RFS_Closedir @endlink 
  */
RFS_DIR* RFS_Opendir(char *dirPath);


/**  @brief Close a directory that has been previously open by a previous call to RFS_Opendir.
  *  @param[in] dirp pointer to a RFS_DIR object.
  *  @return returns RFS_CORE_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @post If successful, RFS_CORE_STATUS_OK.
  *  @pre directory pointer must have been created by the function RFS_Opendir
  *  @see @link RFS_Opendir RFS_Opendir @endlink 
  */
RFS_STATUS RFS_Closedir(RFS_DIR *dirp);

/**  @brief Return information about the current entry in the directory specified by dirp and position the directory stream to the next entry.
  *  @param[in] dirp pointer to a RFS_DIR object.
  *  @return returns a dirent structure if OK. The dirent structure is defined in the POSIX standard.
  *  @return returns a null pointer upon reaching the end of the directory. 
  *  @pre directory pointer must have been created by the function RFS_Opendir
  *  @see @link RFS_Opendir RFS_Opendir @endlink 
  */
struct dirent *RFS_Readdir(RFS_DIR *dirp);

/**  @brief Set the position of a directory to its first entry.
  *  @param[in] dirp pointer to a RFS_DIR object.
  *  @return none.
  *  @pre directory pointer must have been created by the function RFS_Opendir
  *  @see @link RFS_Opendir RFS_Opendir @endlink 
  */
void RFS_Rewinddir(RFS_DIR *dirp);



/**  @brief Return information about an open file known by its file descriptor.
  *  @param[in] fd file descriptor
  *  @param[out] buf pointer to a stat structure where the information about the file will be copied. The stat structure is defined in the POSIX standard.
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @post If successful, RFS_CORE_STATUS_OK.
  *  @see @link RFS_Open RFS_Open  @endlink 
  */
RFS_STATUS RFS_Fstat(int fd, 
					struct stat *buf);

/**  @brief Return information about a file referenced by its path name.
  *  @param[in] path path name of the file
  *  @param[out] buf pointer to a stat structure where the information about the file will be copied. The stat structure is defined in the POSIX standard.
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @post If successful, RFS_CORE_STATUS_OK.
  *  @see @link RFS_Fstat RFS_Fstat @endlink 
  */
RFS_STATUS RFS_Stat(char *path, 
					struct stat *buf);

/**  @brief Create a new directory 
  *  @param[in] path path where the directory has to be created
  *  @param[in] dirName name of the directory to create
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EEXIST if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @post RFS_RmDir has to be called to remove the directory
  *  @see @link RFS_RmDir RFS_RmDir @endlink
  */
RFS_STATUS RFS_MkDir(char *path, char *dirName);

/**  @brief Remove a directory created by a previous call to RFS_MkDir
  *  @param[in] path path where the directory is located.
  *  @param[in] dirName name of the directory to remove.
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  */
RFS_STATUS RFS_RmDir(char *path, char *dirName);

/**  @brief Remove a file
  *  @param[in] pathname path name of the file
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  */
RFS_STATUS RFS_Unlink(char *pathname);

/**  @brief Rename a file
  *  @param[in] oldFilename initial file name
  *  @param[in] newFilename new file name
  *  @return RFS_STATUS_OK if OK. See @link RFS_Func RFS_STATUS @endlink for return status values.
  *  @return RFS_STATUS_ERR_EBADF if failed. See @link RFS_Func RFS_STATUS @endlink for return status values.
  */
RFS_STATUS RFS_Rename(char *oldFilename, char *newFilename);

/** @} */ 
/***************************************************************************************************/



#endif /* RFS_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
