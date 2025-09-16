#include <stdio.h>	/* For NULL decleration	*/
#include "sam.h"
#include "meta_def_nds.h" /* for the return statuses */
#include "meta_utl.h" /* for debug */
#include "meta_fs_low.h"

/*Adding MDI client id macro for SAM*/
#ifdef XTVSER_FEATURE_USE_TMPFS
#define SAM_MDI_CLIENT_ID       (1)
#else
#define SAM_MDI_CLIENT_ID       (2)
#endif

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_fs_sam.c"
static META_MESSAGE_LEVEL	moduleDebug = META_MESSAGE_DEBUG;
#endif


/*
  Define SAM Access Modes values.
 */
#define SAM_MODES_CREATE	(SAM_MODE_RDWR | SAM_MODE_DFS | SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_TRUNCATE)
#define SAM_MODES_APPEND	(SAM_MODE_RDWR | SAM_MODE_DFS | SAM_MODE_WRITE )
#define SAM_MODES_READ		(SAM_MODE_READ | SAM_MODE_DFS)

static MetaFsEnumerateCb  EnumerateCb;
static META_STATUS convertSAMStatusToMetaStatus(SAM_STATUS		samStatus);


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR
		*/
META_STATUS MetaFsLowIsDir (const char * path,XBOOL*	pbDir)
{
    SAM_STATUS			samStatus;
	META_STATUS			metaStatus;
	
	samStatus = SAM_IsDir(SAM_MDI_CLIENT_ID, (XCHAR*)path, pbDir);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
	
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowMkDir (const char*		path)
{
    SAM_STATUS			samStatus;
	META_STATUS			metaStatus;
	
	samStatus = SAM_MkDir(SAM_MDI_CLIENT_ID, (XCHAR *)path);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE 	*/
META_STATUS MetaFsLowRmDir (const char*		path)
{
	return META_FAILURE; /* not required for Evolution */
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowFlush(FILE_HANDLE handle)
{
	SAM_STATUS 		samStatus;
	META_STATUS 	metaStatus;

	samStatus = SAM_Flush(SAM_MDI_CLIENT_ID,(XLONG)handle);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}


/*	return status:
		META_SUCCESS
		META_FAILURE	*/
META_STATUS MetaFsLowEnumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				MetaFsEnumerateCb	enumerateCb)		/* in, The user callback function*/
{
	return META_FAILURE; /* not required for Evolution */
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowStat(	
			char 	*filename,
		    XI64	*pFileSize,                     /* file size, in bytes */
    		long	*pClusterSize)                 /* blocks allocated for file */
{
	SAM_STATUS			samStatus;
	SAMXTVFSFileStatus	fileInfo;
	META_STATUS			metaStatus;

	samStatus = SAM_Stat(SAM_MDI_CLIENT_ID, (XCHAR *)filename, &fileInfo);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);

	if (samStatus == SAM_OK)
	{
		if (pFileSize != NULL)
		{
			*pFileSize = fileInfo.st_size;
		}
		if (pClusterSize != NULL)
		{
			*pClusterSize	= fileInfo.st_blksize;
		}
	}
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowOpen(						/* Open file */
				char*				filename,	/* in, The name of the recorded file to open */
				META_ACCESS_MODE	mode,		/* in, mode of the file to open */
				XI64*				pfilesize,	/* for future use */
				FILE_HANDLE*		pHandle)		/* out, file handle of the opened file */
{
	SAM_STATUS 		samStatus;
	META_STATUS 	metaStatus;
	XLONG			samAccessMode;
#ifdef ENABLE_LP64_SUPPORT	
	XLONG sam_handle;
#endif	

	metaStatus = META_SUCCESS;
	
	switch (mode)
	{
		case META_ACCESS_MODE_CREATE:
			samAccessMode = SAM_MODES_CREATE;
			break;
		case META_ACCESS_MODE_APPEND:
			samAccessMode = SAM_MODES_APPEND;
			break;
		case META_ACCESS_MODE_READ:
			samAccessMode = SAM_MODES_READ;
			break;
		default:
			META_PRINT_1(META_MESSAGE_FATAL, "unexpected access mode #%x", mode);
			/* this is MDI internal error but this status is returned in order to be consistent */
			metaStatus = META_FAIL_FILE_SYSTEM;

			break;
	}

	if (metaStatus == META_SUCCESS)
	{
#ifdef ENABLE_LP64_SUPPORT
		samStatus = SAM_Open(SAM_MDI_CLIENT_ID, (XCHAR *)filename, samAccessMode, pfilesize, &sam_handle);
		*pHandle = (FILE_HANDLE)sam_handle;
#else		
		samStatus = SAM_Open(SAM_MDI_CLIENT_ID, (XCHAR *)filename, samAccessMode, pfilesize, pHandle);
#endif
		metaStatus = convertSAMStatusToMetaStatus(samStatus);
	}
	
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowClose(					/* close the file */
				FILE_HANDLE		handle)		/* in, The file handle */
{
	SAM_STATUS 		samStatus;
	META_STATUS 	metaStatus;

	samStatus = SAM_Close(SAM_MDI_CLIENT_ID, handle);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize)			/* in, the new file size */
{
	SAM_STATUS 		samStatus;
	META_STATUS 	metaStatus;

	samStatus = SAM_SetSize(SAM_MDI_CLIENT_ID, (XLONG)handle, (XI64*)pSize);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowFileDivide(				/* cut head of the file and save it to the new file */
				FILE_HANDLE		handle,			/* in. handle of file to be devided */
				XULONG			size,			/* in, size of head of the file to be written to new file */
				const char*		newFileName)	/* in, the name of the new file, where to write the head of the file */
{
	SAM_STATUS 		samStatus;
	META_STATUS 	metaStatus;

	samStatus = SAM_FileDivide(SAM_MDI_CLIENT_ID, (XLONG)handle, size, (XCHAR *)newFileName);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowDelete(							/* Deletes a file. */
				const char* 	fileName)				/* in, The name of the file to delete */
{
	SAM_STATUS			samStatus;
	META_STATUS			metaStatus;

	samStatus = SAM_Delete(SAM_MDI_CLIENT_ID, (XCHAR *)fileName);
	if (samStatus == SAM_NOENT)
	{
		metaStatus = META_FAIL_FILE_NOT_FOUND;
	}
	else
	{
		metaStatus = convertSAMStatusToMetaStatus(samStatus);
	}
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName)				/* in, The new name for the file */
{
	SAM_STATUS			samStatus;
	META_STATUS			metaStatus;

	samStatus = SAM_Rename(SAM_MDI_CLIENT_ID, (XCHAR *)oldFileName, (XCHAR *)newFileName);
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowWrite(					/* Writes a designated number of bytes to file. Returns error state */
				FILE_HANDLE		handle,			/* in, The file handle */
				const char*		buffer,			/* in, data to be written into the file */
				int				numBytes,		/* in, number of bytes to be written into the file */
				int*			pbytesWritten)	/* out, actual number of written bytes */
{
	SAM_STATUS			samStatus;
	META_STATUS			metaStatus;
#ifdef ENABLE_LP64_SUPPORT	
	XLONG sam_pbytesWritten;
	samStatus = SAM_Write(SAM_MDI_CLIENT_ID, (XLONG)handle, (XCHAR *)buffer, (XLONG)numBytes, &sam_pbytesWritten);
	*pbytesWritten = (int)sam_pbytesWritten;
#else
	samStatus = SAM_Write(SAM_MDI_CLIENT_ID, (XLONG)handle, (XCHAR *)buffer, (XLONG)numBytes, (XLONG *)pbytesWritten);
#endif
	metaStatus = convertSAMStatusToMetaStatus(samStatus);
			
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_READ - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowRead(					/* Reads a designated number of bytes from a file. Returns error state */
				FILE_HANDLE	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				int*		pBytesRead)		/* out, actual number of readen bytes */
{
	SAM_STATUS			samStatus;
	META_STATUS			metaStatus;
#ifdef ENABLE_LP64_SUPPORT	
	XLONG sam_pBytesRead;
	samStatus = SAM_Read(SAM_MDI_CLIENT_ID, handle, buffer, (XLONG)numBytes, &sam_pBytesRead);
	*pBytesRead = (int)sam_pBytesRead;
#else	
	samStatus = SAM_Read(SAM_MDI_CLIENT_ID, handle, buffer, (XLONG)numBytes, pBytesRead);
#endif
	if (samStatus == SAM_EOF)
	{
		metaStatus = META_SUCCESS;
	}
	else
	{
		metaStatus = convertSAMStatusToMetaStatus(samStatus);
	}
	
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM
		META_FAIL_IP_ACCESS_DENIED,
		META_FAIL_IP_MAX_SESSION_REACHED,
		META_FAIL_IP_SERVER_ERROR,
		META_FAIL_IP_NETWORK_DOWN,
		META_FAIL_IP_REQUEST_TIMEOUT,
		META_FAIL_IP_CONNECTION_ERROR	*/
META_STATUS MetaFsLowSeek(						/* move to a specific offset in the file */
				FILE_HANDLE		handle,		/* in, The file handle */
				const XI64*		offset,		/* in, position (relative to origin) to move to.
						                                   For stream file use absolute offset (relative to the original
												    file before any cut of divide action) */
				META_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset)	/* out, new offset relative to file start that was reached */
{
	SAM_STATUS			samStatus;
	META_STATUS			metaStatus;
	SAM_SEEK_MODE		samOrigin;

	metaStatus = META_SUCCESS;

	switch (origin)
	{
		case META_SEEK_MODE_SET: 
			samOrigin = SAM_SEEK_MODE_SET;
			break;
		case META_SEEK_MODE_CURRENT: 
			samOrigin = SAM_SEEK_MODE_CUR;
			break;
		case META_SEEK_MODE_END: 
			samOrigin = SAM_SEEK_MODE_END;
			break;
		default:
			META_PRINT_1(META_MESSAGE_FATAL, "unexpected seek mode #%x", origin);
			/* this is MDI internal error but this status is returned in order to be consistent */
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}

	if (metaStatus == META_SUCCESS)
	{
		samStatus = SAM_Seek(SAM_MDI_CLIENT_ID, (XLONG)handle, (XI64 *)offset, samOrigin, newOffset);
		metaStatus = convertSAMStatusToMetaStatus(samStatus);
	}
	
	return metaStatus;
}

static META_STATUS convertSAMStatusToMetaStatus(SAM_STATUS		samStatus)
{
	META_STATUS		metaStatus;

	switch (samStatus)
	{
		case SAM_OK: 
			metaStatus = META_SUCCESS;
			break;
		case SAM_ACCESS_FORBIDDEN: 
			metaStatus = META_FAIL_IP_ACCESS_DENIED;
			break;
		case SAM_MAX_SESSION_REACHED: 
			metaStatus = META_FAIL_IP_MAX_SESSION_REACHED;
			break;
		case SAM_SERVER_NOT_AVAILAVBLE: 
			metaStatus = META_FAIL_IP_SERVER_ERROR;
			break;
		case SAM_IP_NETWORK_DOWN: 
			metaStatus = META_FAIL_IP_NETWORK_DOWN;
			break;			
		case SAM_IP_REQUEST_TIMEOUT: 
			metaStatus = META_FAIL_IP_REQUEST_TIMEOUT;
			break;			
		case SAM_IP_CONNECT_REQ_FAILED: 
			metaStatus = META_FAIL_IP_CONNECTION_ERROR;
			break;				
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}

	return (metaStatus);
}


