/*===========================================================================*/

/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
  \Purpose: SAM API

 ===========================================================================

 \*****************************************************************************/

#ifndef _SAM_H_
#define _SAM_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/

#include "xtvfsapi.h"
#include "deviceman.h"

#include "xtvtypes_new_xi64.h"
#include "xtvtypes.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define SAM_MODE_FIRST           0x00000000
#define SAM_MODE_READ            0x00000001      /*!< @brief  Set read only permissions to the file upon creation. */
#define SAM_MODE_WRITE           0x00000002      /*!< @brief  Set read/write permissions to the file upon creation. */
#define SAM_MODE_CREATE          0x00000004      /*!< @brief  Create the file if it does not exist.*/
#define SAM_MODE_APPEND          0x00000008      /*!< @brief  Open the file for appending;
										          all subsequent write operations shall write to the end of the file.
											  This is true even after a seek operation. */
#define SAM_MODE_WR_ONLY         0x00000010      /*!< @brief  Open the file for write only. */
#define SAM_MODE_RD_ONLY         0x00000020      /*!< @brief  Open the file for read only. */
#define SAM_MODE_RDWR            0x00000080      /*!< @brief  Allow read and write access to this file. */
/*Added to make it work with MDI*/
#define SAM_MODE_VFS             0x00000200      /*!< @brief  Create the file as a stream file. Ignored if #XFS_MODE_CREATE is not set.*/
#define SAM_MODE_DFS             0x00000400      /*!< @brief  Create the file as a data file. Ignored if #XFS_MODE_CREATE is not set. */
#define SAM_MODE_TRUNCATE        0x00001000      /*!< @brief  Erase the contents of the file upon open. */
#define SAM_MODE_TEMPORARY       0x00002000      /*!< @brief  Create a temporary file.
                                                              If filename is not passed, temporary file
                                                              gets deleted when close api is called.
                                                              Currently only supported on ext2 FS.
                                                              for quota clients.*/
#define SAM_MODE_LAST            0x00004000


#define SAM_PVR_MODE  1
#define SAM_LIVE_MODE 0
#define SAM_LIMITED_INIT_MODE 2

#define MAX_CLIENTS_SUPPORTED 10  /*Based on the clients*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define SAM_DEVICE_PATH_LENGTH 128
#else
#define SAM_DEVICE_PATH_LENGTH 15
#endif
#define SAM_INVALID_FILE_HANDLE 	-1
#define XTVFS_DEVICE_HANDLE 1

#define FUSION_FSN_DATA_ROOT        "\\FSN_DATA"
#define PCAT_DB_NAME                "PCAT.DB"
#define MFS_DB_NAME                 "MFS.DB"
#define FUSION_BACKUP_FOLDER        "BCK"
#define BACKUP_PCAT_DB_NAME         "PCATB.DB"
#define BACKUP_MFS_DB_NAME          "MFSB.DB"
#define BACKSLASH_DELIMITER         "\\"
#define MAX_FUSION_DB_PATH_LENGTH   (64)
#define SAM_TEMP_STRING_LENGTH_1B   (1)
#define SAM_TEMP_STRING_LENGTH_16B  (16)

typedef enum sam_seek_mode
{
	SAM_SEEK_MODE_SET = 0,  /*!< @brief  Offset from the beginning of the file */
	SAM_SEEK_MODE_CUR = 1,  /*!< @brief  Offset from the current file position */
	SAM_SEEK_MODE_END = 2,	/*!< @brief  Offset from the end of the file */
	SAM_SEEK_MODE_SET_AFTER_END_NO_ALLOC = 3,/*!< @brief  Offset is used to copy chopped & saved file  */
	SAM_SEEK_MODE_INVALID = 4
} SAM_SEEK_MODE;

typedef XLONG SAM_STATUS;

#if 0
#define SAM_MODULE_NUMBER (65)
#define SAM_ERR(num)		(num ? ((num == -1) ? SAM_ERROR : ((int) X_ERR_CREATE(SAM_MODULE_NUMBER, num, txt))) : SAM_OK )
#endif


#define SAM_OK							XSTATUS_OK
#define SAM_ERROR						XTVFS_ERROR	/*Error*/

#define SAM_NOT_INITIALISED  			XTVFS_ERR(201)			/*!< @brief   Sam component is not initialised*/
#define SAM_QUOTA_EXCEEDED  			XTVFS_ERR(202)			/*!< @brief   Client has exceeded quota limit*/
#define SAM_OPERATION_EXCEEDS_QUOTA 	XTVFS_ERR(203)			/*!< @brief   Current operation exceeds allocated quota*/
#define SAM_INVALID_PATH 				XTVFS_ERR(204)			/*!< @brief   Path is not valid*/
#define SAM_NO_FREE_SESSIONS 			XTVFS_ERR(205)			/*!< @brief   No free SAM handles*/
#define SAM_INIT_FAILED 				XTVFS_ERR(206)			/*!< @brief   SAM Initialisation failed*/
#define SAM_OP_NOT_ALLOWED				XTVFS_ERR(207)			/*!< @brief   Current operation is not allowed*/
#define SAM_INVALID_CLIENT				XTVFS_ERR(208)			/*!< @brief   The client id specified does not exist*/
#define SAM_INVALID_MODE				XTVFS_ERR(209)			/*!< @brief   Invalide mode of operation*/
#define SAM_INVALID_FLAGS				XTVFS_ERR(210)			/*!< @brief   Inavlid flags*/
#define SAM_NOT_SUPPORTED 				XTVFS_ERR(211)			/*!< @brief   Not supported apis*/
#define SAM_ACCESS_FORBIDDEN			XTVFS_ERR(212)			/*!< @brief   Acess denied*/
#define SAM_MAX_SESSION_REACHED 		XTVFS_ERR(213)			/*!< @brief   Server in busystate*/
#define SAM_SERVER_NOT_AVAILAVBLE 		XTVFS_ERR(214)			/*!< @brief   Currently server not available*/
#define SAM_IP_NETWORK_DOWN 			XTVFS_ERR(215)			/*!< @brief   lost our nw connection*/
#define SAM_IP_REQUEST_TIMEOUT 			XTVFS_ERR(216)			/*!< @brief   request timeout*/
#define SAM_IP_CONNECT_REQ_FAILED 		XTVFS_ERR(217)			/*!< @brief   connection gets failed*/


#define SAM_INVALID_PARAMETERS 			XTVFS_E_ARGUMENT	/*!< @brief   Invalid arguments*/
#define SAM_INVALID_HANDLE 				XTVFS_E_HANDLE		/*!< @brief   Invalid SAM handle*/
#define SAM_BOF							XTVFS_E_BOF 		/*!< @brief   Beginning of file was reached */
#define SAM_NOENT						XTVFS_E_NOENT       /*!< @brief   File not found or path to file not found */
#define SAM_EOF							XTVFS_E_EOF			/*!< @brief   End of file was reached */
#define SAM_NO_MEMORY					XTVFS_E_NO_MEM 		/*!< @brief   Out of static memory */
#define SAM_INVALID_ACCESS				XTVFS_E_ACCESS 		/*!< @brief   Attempted to open a 'read only' file for write or a special directory */
#define SAM_ALREADY_EXIST				XTVFS_E_EXIST 		/*!< @brief   File or directory creation was requested, but it already exists */
#define SAM_INVALID						XTVFS_E_INVAL 		/*!< @brief   Attempted seek to negative file pointer or append to video file not on cluster boundary. */
#define SAM_MFILE						XTVFS_E_MFILE 		/*!< @brief   No file descriptors available (too many files open) */
#define SAM_NO_SPACE					XTVFS_E_NOSPC		/*!< @brief   Write failed. Presumably because of no space */
#define SAM_ERROR_SHARE    				XTVFS_E_SHARE 		/*!< @brief   Sharing error. File already open exclusively, or attempting to exclusively open a file that is already open */
#define SAM_INVALID_DEVICE    			XTVFS_E_DEVICE 		/*!< @brief   Wrong drive or no valid disk present */
#define SAM_BAD_DIR    					XTVFS_E_BADDIR		/*!< @brief   Directory structure corrupt */
#define SAM_HW_ERROR    				XTVFS_E_HARDWARE 	/*!< @brief   Hardware error */
#define SAM_PARTITION_ERROR				XTVFS_E_PARTITION 	/*!< @brief   Partition table error */
#define SAM_DATA_LOST    				XTVFS_DATA_LOST 	/*!< @brief   Possible data lost */
#define SAM_DISK_FORMATTED    			XTVFS_FORMATED 		/*!< @brief   The only way to mount the partition was to reformat it */
#define SAM_INSUFFICIENT_POWER    		XTVFS_E_POWER 		/*!< @brief   Disk I/O operations are prohibited in the current power state */
#define SAM_ZOMBIE_ERROR  				XTVFS_E_ZOMBIE      /*!< @brief Handle became invalid because media is no longer accessible. Client must release handle */


/* sam Enumerate Flags*/
#define SAM_MATCH_DIR     0x00000001      /* Select directory entries */
#define SAM_MATCH_VOL     0x00000002      /* Select volume labels     */
#define SAM_MATCH_FILES   0x00000004      /* Select file names        */
#define SAM_MATCH_DOT     0x00000008      /* Select then entry ".". SAM_MATCH_DIR must be true also. */
#define SAM_MATCH_DOTDOT  0x00000010      /* Select then entry "..". SAM_MATCH_DIR must be true also.*/

typedef  void ( *SAM_NotifyEventCB)(XLONG events, void *payload);

#define SAM_EVENT_TYPE_QUOTA_INIT_COMPLETE (0x00000001U)

typedef struct _SAMRmDirPL {
	XCHAR dirPath[256];
} SAMRmDirPL;

typedef  void ( *Sam_RmDirCb)( SAM_STATUS status, SAMRmDirPL* payload ); /*Callback structure for asynchronous directory deletion*/


typedef int samFileHandle;
typedef XLONG  samfsMode;        /*!< @brief  Mode flags for open file */



typedef XLONG (*psamwritecb)(
				XLONG bytes_written,
				SAM_STATUS status);

typedef XLONG (*psamreadcb)(
				XLONG bytes_read,
				SAM_STATUS status);

/*! @brief Date and Time representation.
This current version of below definiton is taken from xtvfsapi.h*/
typedef struct _SAM_DATESTR {

		short date;		/*!< @brief Year, Month and Day packed into 16 bits in the following manner:
									(year - 1980) << 9) | (month << 5) | day
									Bits 1-5 contain day in the month.
									Bits 6-9 contain month.
									Bits 10-16 contain year from 1980.
									*/

        short time;			/*!< @brief Hours, Minutes, Seconds packed into 16 bits in the following manner:
									( (hour << 11) | (minute << 5) | (sec / 2))
									Bits 1-5 contain number of seconds divided by 2
									Bits 6-11 contain number of minutes.
									Bits 12-16 contain the hour.
									*/
} SAM_DATESTR;
typedef struct _SAMXTVFSFileStatus
{
	XI64   st_size;/*!<  File size in bytes*/
	SAM_DATESTR  st_x_mtime;
	/*!< Last modification. Modification includes
		- Creation of a file.
		- Write performed to the file.
		- Truncate, set size and set max offset of the file.
		- Cut and Divide operations on a file.
		- Garbage collection operations (calling XTVFS_FreeRange)
	*/
	XLONG st_blksize; /*!< cluster size. */
    XULONG st_blocks; /*!<   Allocated Size (in blocks) */
} SAMXTVFSFileStatus;


typedef struct _SAMSTAT {
        char    filename[255];       /* Null terminated file.ext */
		char 	path[1024];
        XBOOL	IsDir;
        XI64    fsize;              /* File size */
		SAM_DATESTR  mtime;
} SAMSTAT;


typedef int (*SAMENUMCB)( SAMSTAT *pstat);

typedef struct _SAM_QUOTA_LIST_
{
	XCHAR  					mountPath[256];	/*!< @brief  */
	XLONG 					quota_percent;	/*!< @brief  */
	XI64  					MaxPatritionSize;
	XI64  					MaxPartitionAdditionalSize; /*In bytes*/
	XI64  					TotalUserQuoataAllocated;  /*Declared by the users*/
	XI64  					TotalUserAdditionalQuoataAllocated; /*In bytes*/
}SAM_QUOTA_LIST;


typedef enum _SAM_QUOTA_TYPE_
{
	XTVFS_QUOTA = 0x00000001, 		/*!< @brief   File system : XTVFS*/
	EXT2_QUOTA 	= 0x00000002,		/*!< @brief   File system : EXT2*/
	TMPFS_QUOTA 	= 0x00000004,		/*!< @brief   File system : RAM*/
}SAM_QUOTA_TYPE;

typedef enum _SAM_QUOTA_PATITION_
{
	XTVFS_PARTITION, 		/*!< @brief   File system : XTVFS*/
	EXT2_PARTITION,		/*!< @brief   File system : EXT4,EXT3,EXT2,EXT1 and FAT32*/
	TMPFS_PARTITION,	/*!< @brief   File system : RAM*/
	MAX_QUOTA_PARTITION  /*!< @brief   Invalid Filesystem*/
}SAM_QUOTA_PARTITION;


typedef struct _SAM_CONFIGURATION_DATA
{
	XLONG allocate_method;
	XLONG supported_clients;
	XLONG quota_type;
	XLONG quota_percent; /*Need to be moved into quota based*/
}SAM_CONFIGURATION_DATA;


/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/


	/*=========================================================================*/
/**	@brief The Sam init function
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return XSTATUS. Status of the api call.
**/

PUBFUNC XLONG SAM_InternalInit( XLONG InitMode );

/*=========================================================================*/

/*=========================================================================*/
/**	@brief The Sam SAM_IsInitialised function. This is used to check if sam has been initialised.
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments There are 2 modes of init. Check in what mode it has been initialised.
**/
PUBFUNC SAM_STATUS SAM_IsInitialised(void);
/*=========================================================================*/
/**	@brief The SAM_Terminate function. This is used to uninitialise sam.
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments check for modes to uninit to. do we need states.
**/
PUBFUNC XSTATUS SAM_Terminate(void);
/*=========================================================================*/

/**	@brief The SAM_Open function. This is used to open a sam.
*	@param[in] Client_id This gives the id of the client making the open request.
*	@param[in] samname This is the name of the sam to be opened. It resolves to a file on the disk.
*	@param[in] flags. Specify the mode to open the file in. CREAT is used if the sam does not exist.
*	@param[out] sam_handle. A handle to the opened file.
*	@param[in,out]
*	@return SAM_STATUS.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Open(_in_ XLONG client_id,_in_   XCHAR * samname,_in_  XLONG flags,_out_ XI64 * pfileSize, _out_ XLONG * sam_handle);
/*=========================================================================*/
/**	@brief The SAM_Close function. This is used to close an open sam.
*	@param[in] Client_id This gives the id of the client making the request.
*	@param[in] sam_handle A handle to an opened sam.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Close(_in_ XLONG client_id,_in_  XLONG  sam_handle);
/*=========================================================================*/
/**	@brief used to rename a sam.
*	@param[in] Client_id This gives the id of the client making the request.
*	@param[in] old_samname Name of an existing sam
*	@param[in] new_samname
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Rename(_in_ XLONG client_id, _in_  XCHAR * old_samname, _in_ XCHAR * new_samname);
/*check how long it takes.
Implement a time out for pseudo sync calls
*/
/*=========================================================================*/
/**	@brief used to write to an open file asynchronously.
*	@param[in]client_id This gives the id of the client making the request.
*	@param[in]sam_handle A handle to the opened file.
*	@param[in]writebuffer pointer to the buffer containing data.
*	@param[in]length_bytes bytes to write
*	@param[in]writecb Callback after write
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
#if 0
PUBFUNC SAM_STATUS SAM_WriteAsync(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer, _in_ XLONG length_bytes,_in_  psamwritecb writecb);
#endif
/*=========================================================================*/
/**	@brief used to write to an open file synchronously.
*	@param[in]client_id This gives the id of the client making the request.
*	@param[in]sam_handle A handle to the opened file.
*	@param[in]writebuffer pointer to the buffer containing data.
*	@param[in]length_bytes bytes to write
*	@param[out]bytes_written Amount of bytes sucessfully written to file.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Write(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer,_in_  XLONG length_bytes,_out_ XLONG * bytes_written);
/*=========================================================================*/

/**	@brief used to read from an opened file asynchronously.
*	@param[in]client_id This gives the id of the client making the request.
*	@param[in]sam_handle A handle to the opened file.
*	@param[in]readbuffer pointer to the buffer containing data.
*	@param[in]length_bytes bytes to read
*	@param[in]readcb Callback after read
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
#if 0
PUBFUNC SAM_STATUS SAM_ReadAsync(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_in_ psamreadcb readcb);
#endif
/*=========================================================================*/

/**	@brief used to read from an opened file synchronously.
*	@param[in]client_id This gives the id of the client making the request.
*	@param[in]sam_handle A handle to the opened file.
*	@param[in]readbuffer pointer to the buffer containing data.
*	@param[in]length_bytes bytes to read
*	@param[out]bytes_read Amount of vytes sucessfully read from the file.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Read(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_out_ XLONG * bytes_read);
/*=========================================================================*/

/**	@brief This creates a directory in the specified location
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name This is the path for the directory to be created.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/

PUBFUNC SAM_STATUS SAM_MkDir(_in_ XLONG client_id,_in_   XCHAR * directory_name);
/*=========================================================================*/

/**	@brief Removes an existing directory for an existing client.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory to be removed.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_RmDir(_in_ XLONG client_id,_in_   XCHAR * directory_name);
/*=========================================================================*/

/**     @brief Removes an existing directory for an existing client without enumerate.
 *      @param[in] client_id This gives the id of the client making the request.
 *      @param[in] directory_name Name of the directory to be removed.
 *
 *      @return SAM_STATUS. Status of the api call.
 *      @comments
 **/
PUBFUNC SAM_STATUS SAM_RmDirOnly(_in_ XLONG client_id,_in_ XCHAR * directory_name);

/*=========================================================================*/

#if 0
/**	@brief Removes an existing directory for an existing client in asynchronously.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory to be removed.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/


PUBFUNC SAM_STATUS SAM_RmDirAsync(_in_ XLONG client_id,_in_  XCHAR * directory_name);
#endif /* 0 */

/**	@brief Removes an existing directory for an existing client in asynchronously.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory to be removed.
*	@param[in] callback callback function t be called when the directory removal operations ends
*	@param[in] payload This structure will be passed along with the callback. Memory for this should be allocated by the client.
				A client can pass a null and the same will be passed as part of the callback.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_RmDirAsync(
_in_ 	XLONG 			client_id,
_in_ 	XCHAR *			directory_name,
_in_	Sam_RmDirCb		callback,
_in_	SAMRmDirPL*			payload);

/*=========================================================================*/

/** @brief Checks if a directory exists for a particular client.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory whose existance has to be checked.
*	@param[out] IsDir Boolean expression which gives whether the directory was found or not.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/


PUBFUNC SAM_STATUS SAM_IsDir(_in_ XLONG client_id,_in_   XCHAR * directory_name,_out_  XBOOL * IsDir);
/*=========================================================================*/
/**	@brief Returns the sum total of the size of each file in a directory.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory whose existance has to be checked.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_GetDirSize(_in_ XLONG client_id,_in_  XCHAR * directory_name, _out_ XI64 * dir_size);
/*=========================================================================*/
/**	@brief Returns the sum total of the size of each file in a directory recursively.
*	@param[in] client_id This gives the id of the client making the request.
*	@param[in] directory_name Name of the directory whose existance has to be checked.
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/

PUBFUNC SAM_STATUS SAM_GetDirSizeRecursive(_in_ XLONG client_id,_in_  XCHAR * directory_name, _out_ XI64 * dir_size);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
#if 0
PUBFUNC SAM_STATUS SAM_Enumerate();
#endif /* 0 */
/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_GetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * sam_size);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Seek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_PSeek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset);

/*=========================================================================*/
/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/

PUBFUNC SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_DeleteAll(_in_ XLONG client_id);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Tell(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * new_offset);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_GetQuota(_in_ XLONG client_id,_out_  XI64 * quota);

/*=========================================================================*/
/**	@brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_GetUsedSize(_in_ XLONG client_id,_out_  XI64 * used_size);

/*=========================================================================*/
/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Stat(_in_ XLONG client_id, _in_  XCHAR * samName,_out_ SAMXTVFSFileStatus * fileStat);

/*=========================================================================*/
/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_WriteStart(XLONG clientId, XLONG sam_handle,XI64 reserveBytes);

/*=========================================================================*/

/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_WriteNext(XLONG clientId, XULONG buffer, XULONG bytesToWrite,XULONG * bytesWritten);

/*=========================================================================*/

/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_WriteDone(XLONG clientId);

/*=========================================================================*/

/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/
PUBFUNC SAM_STATUS SAM_Truncate(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * new_size);

/*=========================================================================*/

/** @brief
*	@param[in]
*	@param[out]
*	@param[in,out]
*	@return SAM_STATUS. Status of the api call.
*	@comments
**/


/*New API support required from MDI from SAM--Added by Rahul*/

/*=========================================================================*/
/**   @brief Sets the size of opened file
      @param[in] client_id This gives the id of the client making the request.
      @param[in] sam_handle A handle to the opened file.
      @param[in] new_size 	pointer to the value of new size
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_SetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_ XI64 * new_size);

/*=========================================================================*/
/**   @brief Cuts the file from the beginning of the file and saves this
			 content to the new file.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] sam_handle A handle to the opened file.
      @param[in] size 	The number of sectors to move from the beginning of
      					the old file to the new one. The size is relative
      					to the beginning of the file, and not the recording
      					start
	  @param[in] newFileName Name of the new file, into which the beginning of
	  						 the old file should be written
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_FileDivide(_in_ XLONG client_id,_in_ XLONG sam_handle,
							      _in_ XULONG size, _in_ XCHAR *newFileName);


/*=========================================================================*/
/**   @brief flush the contents of the file
      @param[in] client_id This gives the id of the client making the request.
      @param[in] sam_handle A handle to the opened file.
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_Flush(_in_ XLONG client_id,_in_ XLONG sam_handle);
/*=========================================================================*/
/**   @brief used to get the last error.
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

PUBFUNC SAM_STATUS SAM_GetLastError(void);
/*=========================================================================*/
/**   @brief RegisterEvents function was used to register the required events.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] callbackfunction
      @param[in] events in which the client is interested
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

XSTATUS SAM_RegisterEvents(XLONG client_id, SAM_NotifyEventCB CBfunc,XLONG events);
/*=========================================================================*/
/**   @brief used to remove the register events.
      @param[in] client_id This gives the id of the client making the request.
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

XSTATUS SAM_UnRegisterEvents( XLONG client_id );
/*=========================================================================*/
/**   @brief
      @param[in] client_id This gives the id of the client making the request.
      @param[in] root_search
      @param[in] match_flags
      @param[in] match_pattern
      @param[in] maxdepth
      @param[in] context
      @param[in] pxtvenumcb
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

PUBFUNC SAM_STATUS SAM_Enumerate( _in_  XLONG client_id,_in_  XCHAR * root_search, _in_ XLONG match_flags,_in_  XCHAR * match_pattern,_in_  XLONG maxdepth,_in_  XLONG context,_in_	XTVENUMCB pxtvenumcb );

/*=========================================================================*/
/**   @brief
      @param[in] client_id This gives the id of the client making the request.
      @param[in] root_search
      @param[in] match_flags
      @param[in] match_pattern
      @param[in] psamenumcb
      @return SAM_STATUS. Status of the api call.
*	  @comments Only for Linux
**/

PUBFUNC SAM_STATUS Sam_EnumerateEx(XLONG client_id, _in_ XCHAR * root_search, _in_ XLONG match_flags,_in_ XCHAR * match_pattern,_in_  XLONG maxdepth,_in_out_ SAMENUMCB psamenumcb);

/*=========================================================================*/
/**   @brief used to get the first element as match with the pattern.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] xtvfsStatusObject corresponding object details
      @param[in] pattern
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_GFirst( _in_  XLONG client_id,xtvfsStatusObject *statobj,XCHAR *pattern);
/*=========================================================================*/
/**   @brief used to get the next element as match with the pattern.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] xtvfsStatusObject corresponding object details
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_GNext( _in_  XLONG client_id,xtvfsStatusObject *statobj);
/*=========================================================================*/
/**   @brief used to get the first element as match with the pattern.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] xtvfsStatusObject corresponding object details
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_GDone( _in_  XLONG client_id,xtvfsStatusObject *statobj);

PUBFUNC SAM_STATUS SAM_GetMinOffset(_in_ XLONG client_id,_in_ XLONG sam_handle,XI64*	pnumbytes);

/*=========================================================================*/
/**   @brief used to get the free space in the XTVFS partition.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] pPartPath physical partition path.
      @param[in] XTVFSSpaceInfo corresponding space details
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

PUBFUNC SAM_STATUS SAM_DiskFreeSpace(XLONG client_id,
				char*			pPartPath,
				XTVFSSpaceInfo*	diskInfo
				);
/*=========================================================================*/
/**   @brief used to get free contiguous blocks for stream files.
      @param[in] client_id This gives the id of the client making the request.
      @param[in] SAM_Handle handle to an open file
      @param[in] pnumbytes number of bytes requested in blocks
      @param[in] pdmacompletecb cb
     @param[in] lba starting number of the lba
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

PUBFUNC SAM_STATUS SAM_XFSGetFreeContiguousBlocks (
				XLONG 			client_id,
				XLONG 			sam_handle,
				XI64*			pnumbytes,
				LBA*			lba,
				XTVFSDMACB		pdmacompletecb
				);
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
PUBFUNC XLONG GetFusionFullFileName(_in_ XCHAR * file_name,_out_ XCHAR * full_file_name);
#endif

/*=========================================================================*/
/**   @brief Gets the recording duration.
      @param[in] recName Name of the recording.
      @param[out] Duration of recording, in milliseconds.
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/
PUBFUNC SAM_STATUS SAM_GetRecDuration (_in_ XLONG client_id, char *recName, unsigned long *recDuration);

XLONG SAM_SetDevicePowerState(void);

#endif

