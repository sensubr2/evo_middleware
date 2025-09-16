#include <stdio.h>	/* For NULL decleration	*/

#include "xtvfsapi.h"
#include "meta_def_nds.h" /* for the return statuses */
#include "meta_utl.h" /* for debug */
#include "meta_fs_low.h"

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_fs_xtvfs.c"
static META_MESSAGE_LEVEL	moduleDebug = META_MESSAGE_DEBUG;
#endif

/*
  Define XTVFS Access Modes values.
 */
#define XTVFS_MODES_CREATE	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE)
#define XTVFS_MODES_APPEND	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE )
#define XTVFS_MODES_READ	(XFS_MODE_READ | XFS_MODE_DFS)

static MetaFsEnumerateCb  EnumerateCb;
static META_STATUS convertFsStatusToMetaStatus(XTVFSSTATUS		fsStatus);


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND - Fusion only
		META_FAIL_FILE_SYSTEM */
META_STATUS MetaFsLowIsDir (const char * path,XBOOL*	pbDir)
{
    XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;
	Nboolean			bDir = 0;
	
	fsStatus = XTVFS_IsDir((char*)path, &bDir);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_READ;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif
			break;
		/* returning META_FAIL_FILE_SYSTEM also in case of XTVFS_E_NOENT */
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	*pbDir = bDir? XTRUE: XFALSE;
	
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowMkDir (const char*		path)
{
    XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;
	
	fsStatus = XTVFS_MkDir((char*)path);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif			
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowRmDir (const char*		path)
{
#ifdef META_BUILD_FUSION
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;
	
	fsStatus = XTVFS_RmDir((char*)path);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif				
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
#else
	return META_FAILURE; /* not required for Evolution */
#endif
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowFlush(FILE_HANDLE handle)
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_Flush(handle);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif				
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}


static int xtfsEnumerateCb(char*				path,
						   xtvfsStatusObject*	pstat)
{
	EnumerateCb (path, pstat->lfname); /*lint !e534 ignoring the function return value */
	
	return 0;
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
#ifdef META_BUILD_FUSION
	XTVFSSTATUS 		xtvStatus;
	META_STATUS			metaStatus;

	EnumerateCb = enumerateCb;

	xtvStatus = XTVFS_Enumerate(
		root_search,
		match_flags,
		match_pattern,
		maxdepth,
		xtfsEnumerateCb);

	if (xtvStatus == XTVFS_SUCCEED)
	{
		metaStatus = META_SUCCESS;
	}
	else
	{
		metaStatus = META_FAILURE;
	}

	return metaStatus;
#else
	return META_FAILURE; /* not required for Evolution */
#endif
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND - Fusion only
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowStat(	
			char 	*filename,
		    XI64	*pFileSize,                     /* file size, in bytes */
    		long	*pClusterSize)                 /* blocks allocated for file */
{
	XTVFSSTATUS			fsStatus;
	XTVFSFileStatus		fileInfo;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_stat(filename, &fileInfo);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
			if (pFileSize != NULL)
			{
				*pFileSize = fileInfo.st_size;
			}
			if (pClusterSize != NULL)
			{
				*pClusterSize	= fileInfo.st_blksize;
			}
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif				
			break;
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_NOENT:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_FILE_NOT_FOUND;
#else
			metaStatus = META_FAIL_FILE_SYSTEM;		
#endif
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowOpen(						/* Open file */
				char*				filename,	/* in, The name of the recorded file to open */
				META_ACCESS_MODE	mode,		/* in, mode of the file to open */
				XI64*				pfilesize,	/* for future use */
				FILE_HANDLE*		pHandle)		/* out, file handle of the opened file */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;
	xtvfsMode			xtvfsAccessMode;

	metaStatus = META_SUCCESS;
	
	switch (mode)
	{
		case META_ACCESS_MODE_CREATE:
			xtvfsAccessMode = XTVFS_MODES_CREATE;
			break;
		case META_ACCESS_MODE_APPEND:
			xtvfsAccessMode = XTVFS_MODES_APPEND;
			break;
		case META_ACCESS_MODE_READ:
			xtvfsAccessMode = XTVFS_MODES_READ;
			break;
		default:
			META_PRINT_1(META_MESSAGE_FATAL, "unexpected access mode #%x", mode);
			/* this is MDI internal error but this status is returned in order to be consistent */
			metaStatus = META_FAIL_FILE_SYSTEM; 
			break;
	}

	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_Open(filename, xtvfsAccessMode, pfilesize, pHandle); /*lint !e644 variable xtvfsAccessMode has been initialized */

		switch (fsStatus)
		{
			case XTVFS_SUCCEED: 
			case XTVFS_E_NOSPC:
				metaStatus = convertFsStatusToMetaStatus(fsStatus);
				break;
			case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION	
				/* since we don't know here if it is read or write, so convert it
			   	  at higher level when we know if it is read or write */
				metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
				metaStatus = META_FAIL_FILE_SYSTEM;		
#endif				
				break;
			default:
				metaStatus = META_FAIL_FILE_SYSTEM;
				break;
		}
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowClose(					/* close the file */
				FILE_HANDLE		handle)		/* in, The file handle */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_Close(handle);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE: 
#ifdef META_BUILD_FUSION	
			/* since we don't know here if it is read or write, so convert it
			  at higher level when we know if it is read or write */
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif	

			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize)			/* in, the new file size */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_SetSize(handle, (XI64*)pSize);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE: 
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif	
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

#ifdef META_BUILD_LEGACY
/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowFileDivide(				/* cut head of the file and save it to the new file */
				FILE_HANDLE		handle,			/* in. handle of file to be devided */
				XULONG			size,			/* in, size of head of the file to be written to new file */
				const char*		newFileName)		/* in, the name of the new file, where to write the head of the file */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_FileDivide(handle, size, (char*)newFileName);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE: 
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif				
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}
#endif

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowDelete(							/* Deletes a file. */
				const char* 	fileName)				/* in, The name of the file to delete */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_Delete((char*)fileName);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
			break;
		case XTVFS_E_HARDWARE: 
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif	
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName)				/* in, The new name for the file */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_Rename((char*)oldFileName, (char*)newFileName);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif				
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowWrite(					/* Writes a designated number of bytes to file. Returns error state */
				FILE_HANDLE		handle,			/* in, The file handle */
				const char*		buffer,			/* in, data to be written into the file */
				int				numBytes,		/* in, number of bytes to be written into the file */
				int*			pbytesWritten)	/* out, actual number of written bytes */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_WriteEx(handle, (char*)buffer, numBytes, pbytesWritten);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
		case XTVFS_E_NOSPC:
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_WRITE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif	
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_READ - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowRead(					/* Reads a designated number of bytes from a file. Returns error state */
				FILE_HANDLE	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				int*		pBytesRead)		/* out, actual number of readen bytes */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_ReadEx(handle, buffer, numBytes, pBytesRead);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
			metaStatus = convertFsStatusToMetaStatus(fsStatus);
			break;
		case XTVFS_E_EOF: 
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_READ;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif				
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR - Fusion only
		META_FAIL_DISK_OUT_OF_SPACE - Fusion only
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsLowSeek(						/* move to a specific offset in the file */
				FILE_HANDLE		handle,		/* in, The file handle */
				const XI64*		offset,		/* in, position (relative to origin) to move to.
						                                   For stream file use absolute offset (relative to the original
												    file before any cut of divide action) */
				META_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset)	/* out, new offset relative to file start that was reached */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;
	XFS_SEEK_MODE		xtvfsOrigin;

	metaStatus = META_SUCCESS;

	switch (origin)
	{
		case META_SEEK_MODE_SET: 
			xtvfsOrigin = XFS_SEEK_MODE_SET;
			break;
		case META_SEEK_MODE_CURRENT: 
			xtvfsOrigin = XFS_SEEK_MODE_CUR;
			break;
		case META_SEEK_MODE_END: 
			xtvfsOrigin = XFS_SEEK_MODE_END;
			break;
		default:
			META_PRINT_1(META_MESSAGE_FATAL, "unexpected seek mode #%x", origin);
			/* this is MDI internal error but this status is returned in order to be consistent */
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}

	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_Seek(handle, (XI64*)offset, xtvfsOrigin, newOffset); /*lint !e644 variable xtvfsOrigin has been initialized */
		switch (fsStatus)
		{
			case XTVFS_SUCCEED: 
			case XTVFS_E_NOSPC:
				metaStatus = convertFsStatusToMetaStatus(fsStatus);
				break;
			case XTVFS_E_HARDWARE:
#ifdef META_BUILD_FUSION			
				metaStatus = META_FAIL_FS_HARDWARE_ERROR;
#else
				metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif					
				break;
			default:
				metaStatus = META_FAIL_FILE_SYSTEM;
				break;
		}
	}
	return metaStatus;
}

/*
	Only the below statuses are supported
*/
static META_STATUS convertFsStatusToMetaStatus(XTVFSSTATUS		fsStatus)
{
	META_STATUS		metaStatus;

	switch (fsStatus)
	{
		case XTVFS_SUCCEED: 
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_NOSPC:
#ifdef META_BUILD_FUSION			
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
#else
			metaStatus = META_FAIL_FILE_SYSTEM; 	
#endif			
			break;
		default:
			metaStatus = META_FAIL_INTERNAL;
			break;
	}
	return (metaStatus);
}


