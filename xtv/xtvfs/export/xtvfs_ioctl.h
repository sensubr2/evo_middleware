/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef _XTVFS_IOCTL_H_
#define _XTVFS_IOCTL_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef __KERNEL__
 #include <linux/ioctl.h>
#else
 #ifdef FUSION_POSIX_SUBSET
  #include <ioctl_magic.h>
 #else
  #include <linux/ioctl.h>
 #endif
#endif


/**
 * @mainpage XTVFS_IOCTL - ioctl Definitions for the XTV File System
 *
 *  ====================== ignored by Doxygen ==========================
 *
 * The XTV File System ICD is divided into 2 parts:
 * 1. Supporting subset of the standard VFS POSIX APIs (see list of supported functions below).
 * 2. Supporting non-standard APIs, which are required for the PVR functionality, which are implemented by IOCTLs, and described in this document.
 *
 * The following POSIX subset calls are supported (see POSIX subset or POSIX specification documents for the description of the functions):<br>
 * -# open - open file
 * -# close - close file
 * -# read - read data from file
 * -# write - write data to file
 * -# stat, fstat - get file statistics (size, dates, etc.). Size is limited up to 2Gbytes.
 * -# rename - rename file
 * -# unlink - delete file
 * -# truncate,ftruncate - truncate file
 * -# lseek - seek position in a file, offset is limited to 32 signed bits (i.e. up to 2Gbytes)
 * -# llseek - seek position in a file, offset is 64 bits (by using 2 separate long numbers: offset_high,
 * offset_low). Not standard POSIX, but exists in Linux and in NDS POSIX subset).
 * -# xseek - seek position in a file. Not POSIX API, but exists in NDS POSIX subset. Supports offset in one variable of 64 bits.
 * -# ioctl - see below
 * -# mkdir - create new dir
 * -# rmdir - delete dir
 * -# opendir - start search in directories
 * -# closedir - stop search in directories
 * -# readdir - search the next item
 * -# rewinddir - restart the search
 * -# statvfs, fstatvfs - returns partition information (partition size, free size, block size)
 * -# mount - mount the file system
 * -# unmount - unmount the file system
 * -# mkfs.xtvfs - create XTVFS file system
 *
 * This H file contains the description of various ioctl definitions that are provided by the XTVFS module.
 * It should be used by the standatd ioctl call:<br>
 * int ioctl(int fildes, int request, ...  args );
 *
 * XTVFS ioctls are used for non-standard functionality required for stream files.
 * One of this functionality is related to supporting review buffer, and actions on review buffer,
 * such as cutting its head, cutting and saving its head and making holes in the stream file.
 * When dealing with stream files, there are 2 scales of offsets: absolute and relative.
 * Absolute offset is the offset of the file as if it was never cut or divided - see example below.
 * Relative offset is the offset related to the current state of the file - see example below.
 * Before any cut or divide actions, the absolute offset and the relative offset are the same.
 * The difference starts after the first cut or divide action.
 * For example, let's assume that a new stream file has been recorded. The size of the file is 10MBytes.
 * The minimum offset of the file (the offset of the beginning of the file) is 0.
 * The maximum offset of the file (the offset of the end of the file) is 10MBytes.
 * The size of the file is 10Mbytes.
 * Now we cut from the head of the file 3MBytes.
 * The size of the file is now 7MBytes, between the absolute offsets of 3MBytes-10MBytes.
 * Note that part of the non-standard XTVFS actions work on absolute offsets.
 *
 * In addition, XTVFS partition on the disk can be divided into disk space for stream files and disk space
 * for data files. The two types of disk space can be managed differnetly by the XTVFS, and may have
 * different attributes, such as different cluster size.
 *
 *
 * @author XTVFS Owner
 * @version 1.0.0 Draft B
 *
*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/




/******************************************************************************/

/**
 * @defgroup XTVFS_SupportingStructures Supporting Structures
 *
 * @{
 */

/** @brief File Seek Return Codes */
typedef enum XTVFS_IOCTL_SeekReturnCodesTag
{
  XTVFS_IOCTL_Seek_OK = 0,          /*!< @brief  OK. */
  XTVFS_IOCTL_Seek_BOF = 1,         /*!< @brief  BOF Error: required position is before beginning of file. */
  XTVFS_IOCTL_Seek_EOF,             /*!< @brief  EOF Error: required position is after end of file. */
  XTVFS_IOCTL_Seek_ARGUMENT         /*!< @brief  ARGUMENT Error: required position is not sector aligned. */
} XTVFS_IOCTL_SeekReturnCodes;

/** @brief File Seek parameters */
typedef struct XTVFS_IOCTL_SeekParamsTag
{
  xoff_t Offset;                    /*!< @brief[in]  Position relative to the origin to be searched for, in bytes.
                                          For stream files this number must be an integer multiple of the sector size. */
  int    Origin;                    /*!< @brief[in]  The origin from which to search for the offset, like in POSIX lseek. */
    xoff_t ResultingOffset;         /*!< @brief[out] The new offset that was reached, in bytes.  */
    XTVFS_IOCTL_SeekReturnCodes  RetCode; /*!< @brief[out] The return code of the seek */
} XTVFS_IOCTL_SeekParams;



/** @brief File Divide parameters */
typedef struct XTVFS_IOCTL_DivideParamsTag
{
    unsigned long   Size;   /*!< @brief[in]  The number of sectors to move from the beginning 
                                              of the file to the new file. Should be multiple of cluster size! */
    char*   NewFileName;    /*!< @brief[in]  The name of the new file, into which the beginning of the file should be written. */
} XTVFS_IOCTL_DivideParams;

/** @brief Stream space information on the XTVFS partition.
  * This information pertains to the stream files only. It indicates the total amount of disk space available
  * for stream files, and how much disk space is currently free for stream files.
  */
typedef struct XTVFS_IOCTL_StreamSpaceInfoTag
{
  xoff_t DiskFreeSpace;         /*!< @brief[out] Free stream disk space in the XTVFS partition, in bytes. */
  xoff_t DiskTotalSpace;        /*!< @brief[out] Total stream disk space in the XTVFS partition, in bytes. */
} XTVFS_IOCTL_StreamSpaceInfo;


/** @brief Free range (Stream file garbage collection) parameters */
typedef struct XTVFS_IOCTL_FreeRangeParamsTag
{
    xoff_t curOffset;           /*!< @brief[in]  Offset of the current Range. */
    xoff_t curNumBytes;         /*!< @brief[in]  Number of bytes to delete. */
    xoff_t totalOffset;         /*!< @brief[in]  Offset of the so far known range to delete (including current). */
    xoff_t totalNumBytes;       /*!< @brief[in]  So far known number of bytes to delete (including current). */
} XTVFS_IOCTL_FreeRangeParams;

/** @brief Print parameters */
typedef struct XTVFS_IOCTL_PrintParamsTag
{
    unsigned long   Size;   /*!< @brief[in]  The size of the string including the null termination*/
    char*   		String; /*!< @brief[in]  A null terminated string to print. */
} XTVFS_IOCTL_PrintParams;


/** @cond INTERNAL_API */
/** @brief XTVFS ioctl internal numbers */
typedef enum XTVFS_IOCTL_NumTag
{
 XTVFS_IOCTL_CutNum,                            /*!< @brief */
 XTVFS_IOCTL_DivideNum,                         /*!< @brief */
 XTVFS_IOCTL_FreeRangeNum,                      /*!< @brief */
 XTVFS_IOCTL_MinOffsetGetNum,                   /*!< @brief */
 XTVFS_IOCTL_MaxOffsetGetNum,                   /*!< @brief */
 XTVFS_IOCTL_ClusterSizeNum,                    /*!< @brief */
 XTVFS_IOCTL_SetMaxOffsetNum,                   /*!< @brief */
 XTVFS_IOCTL_StreamSpaceInfoNum,                /*!< @brief */
 XTVFS_IOCTL_SeekNum,                           /*!< @brief */
 XTVFS_IOCTL_WaitFreeSpaceTaskEndNum,           /*!< @brief */
 XTVFS_IOCTL_GetSizeNum,                        /*!< @brief */
 XTVFS_IOCTL_PrintNum,	                        /*!< @brief */
} XTVFS_IOCTL_Num;
/** @endcond */
/** @} */
/**
 * @defgroup XTVFS_IOCTL ioctl Definitions
 *
 * @{
 */
/** @} */

/** @addtogroup XTVFS_IOCTL
  *  @{
  */
/** @brief Description of XTVFS ioctl definitions */

/*===========================================================================*/
/**  @brief Erases the beginning of a file.
  *  Notes:
  * -# Cutting a data file can be done only when there is a single open instance of the file.
  * -# Number of bytes to erase for stream files. Should be the absolute offset related to the beginning of
  * the stream file, i.e.: including sectors which were previously chopped.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_CUT
  *  @param[in] args - The number of sectors to erase from the beginning of the file (see note above regarding stream files)
  *                     Should be an integer number of cluster size.
  *  @return Returns POSIX ioctl standard error code
  *
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_CUT     _IOW('x', XTVFS_IOCTL_CutNum, unsigned long)
/*===========================================================================*/
/**  @brief Cuts the file from the beginning of the file and saves this content to the new file (file divide).
  *  Note: Dividing a data file can be done only when there is a single open instance of the file.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_DIVIDE
  *  @param[in] args - Pointer to XTVFS_IOCTL_DIVIDE_PARAM
  *  @return Returns POSIX ioctl standard error code
  *
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_DIVIDE      _IOW('x', XTVFS_IOCTL_DivideNum, XTVFS_IOCTL_DivideParams)

/*===========================================================================*/
/**  @brief Garbage Collection: Erases part of a (stream) file from any location in the file.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_FREE_RANGE
  *  @param[in] args - Pointer to XTVFS_IOCTL_FreeRangeParams
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_FREE_RANGE      _IOW('x', XTVFS_IOCTL_FreeRangeNum, XTVFS_IOCTL_FreeRangeParams *)

/*===========================================================================*/
/**  @brief Gets the absolute minimum file read position of a stream file.
  * (I.e, gets the absolute offset of the beginning of the stream file. )
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_MIN_OFFSET_GET
  *  @param[out] args - Pointer to xoff_t to store the minimum absolute read offset, in bytes
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_MIN_OFFSET_GET      _IOR('x', XTVFS_IOCTL_MinOffsetGetNum, xoff_t)
/*===========================================================================*/
/**  @brief Gets the absolute maximum file read position of a stream file.
  * (I.e, gets the absolute offset of the end of the stream file. )
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_MAX_OFFSET_GET
  *  @param[out] args - Pointer to xoff_t to store the maximum absolute read offset, in bytes
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_MAX_OFFSET_GET      _IOR('x', XTVFS_IOCTL_MaxOffsetGetNum, xoff_t)
/*===========================================================================*/
/**  @brief Gets the cluster size of the file whose file descriptor is specified.
  * Note: Cluster size of stream files can be different than cluster size of data files.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_CLUSTER_SIZE
  *  @param[out] args -  Pointer to unsigned long to store the cluster size of the file, in bytes
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_CLUSTER_SIZE        _IOR('x', XTVFS_IOCTL_ClusterSizeNum, unsigned long)
/*===========================================================================*/
/**  @brief Seeks for a specific offset in the stream file.
  *  The functionality is similar to POSIX lseek, with the following differences:
  * -# When origin is SEEK_SET, the offset is an absolute offset.
  * -# It returns states of the seek (ioctl allows to return other positive numbers than 0 which is the standard OK):
  *  XTVFS_IOCTL_SEEK_BOF state when trying to move the file pointer below the file's offset region.
  *  XTVFS_IOCTL_SEEK_EOF state when trying to move the file pointer above the file's offset region.
  *  XTVFS_IOCTL_SEEK_ARGUMENT state when the required offset is not sector aligned.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_SEEK
  *  @param[in] args - Pointer to XTVFS_IOCTL_SEEK_PARAM
  *  @return Returns: Returns POSIX ioctl standard error code
  *
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_SEEK        _IOWR('x', XTVFS_IOCTL_SeekNum, XTVFS_IOCTL_SeekParams)
/*===========================================================================*/
/**  @brief Sets the maximal absolute offset of a stream file.
  * This function should be used to set the maximal offset of the stream file.
  * It is usually done once when the recording is finished. It is important to keep the maximal
  * absolute offset as an integer multiple of the least common denominator of sector size
  * and packet size.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_SET_MAX_OFFSET
  *  @param[in] args - Pointer to xoff_t, which contains the maximal absolute offset, in bytes
  *  @return Returns POSIX ioctl standard error code
  *
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_SET_MAX_OFFSET          _IOW('x', XTVFS_IOCTL_SetMaxOffsetNum, xoff_t)
/*===========================================================================*/
/**  @brief Returns the amount of free stream space and total stream space in the XTVFS partition.
  * XTVFS partition can be divided into space for stream files and space for data files.
  * This ioctl returns information regarding the stream space in the XTVFS partition where the
  * file whose file descriptor is specified is stored.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_STREAM_SPACE_INFO
  *  @param[in] args - Pointer to XTVFS_IOCTL_STREAM_SPACE_INFO, [out] Free stream space and total stream space in XTVFS partition, in bytes
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define XTVFS_IOCTL_STREAM_SPACE_INFO       _IOR('x', XTVFS_IOCTL_StreamSpaceInfoNum, XTVFS_IOCTL_StreamSpaceInfo)
/*===========================================================================*/
/**  @brief Gets the size of file.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_MAX_OFFSET_GET
  *  @param[out] args - Pointer to xoff_t to store the maximum absolute read offset, in bytes
  *  @return Returns POSIX ioctl standard error code
  *  ___________________________________________________________
  */
#define  XTVFS_IOCTL_GET_SIZE     _IOR('x', XTVFS_IOCTL_GetSizeNum, xoff_t)

/** @cond INTERNAL_API */
/*===========================================================================*/
/**  @brief Waits for deletion task to finish freeing all stream clusters before returns to the caller.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_WAIT_FREE_SPACE_TASK_END
  *  @return Returns POSIX ioctl standard error code
  *
  */
#define XTVFS_IOCTL_WAIT_FREE_SPACE_TASK_END        _IO('x', XTVFS_IOCTL_WaitFreeSpaceTaskEndNum)

/*===========================================================================*/
/**  @brief Prints a string.
  *
  *  @param[in] fildes - File descriptor (standard POSIX ioctl input)
  *  @param[in] request = XTVFS_IOCTL_PRINT
  *  @return Returns POSIX ioctl standard error code
  *
  */
#define XTVFS_IOCTL_PRINT        _IOR('x', XTVFS_IOCTL_PrintNum, XTVFS_IOCTL_PrintParams)

/** @endcond */

/** @} */
/* @} */

#endif /* _XTVFS_IOCTL_H_ */
