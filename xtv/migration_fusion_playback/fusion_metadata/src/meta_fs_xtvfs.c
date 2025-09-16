#include <string.h>	/* For NULL decleration	*/
#include "meta_fs_xtvfs.h"
#include "xtvfsapi.h"
#include "meta_utl.h" /* for debug */
#include "meta_def_nds.h" /* for the return statuses */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_FS_XTVFS_FILE_ID, "META_FS_XTVFS");

/*
  Define XTVFS Access Modes values.
 */
#define XTVFS_MODES_CREATE	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE)
#define XTVFS_MODES_APPEND	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE )
#define XTVFS_MODES_READ	(XFS_MODE_READ | XFS_MODE_DFS)

static MetaFsEnumerateCb  EnumerateCb;

/*	return status:
		META_SUCCESS
		META_FAILURE	*/
META_STATUS MetaFsXtvfsIsDir (const char * path,int * b_dir)
{
    XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XFS_IsDir(path, b_dir);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_READ;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE)
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsMkDir (const char*		path)
{
    XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_MkDir(path);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_WRITE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsRmDir (const char*		path)
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_RmDir(path);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE)
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsFlush(FILE_HANDLE handle)
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_Flush(handle);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
			break;
		default:
			metaStatus = META_FAIL_FILE_SYSTEM;
			break;
	}
	return metaStatus;
}


static int xtfsEnumerateCb(char*					path,
							  xtvfsStatusObject*	pstat)
{
	EnumerateCb (path, pstat->lfname); /*lint !e534 ignoring the function return value */

	return 0;
}

/*	return status:
		META_SUCCESS
		META_FAILURE	*/
META_STATUS MetaFsXtvfsEnumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				MetaFsEnumerateCb	enumerateCb)		/* in, The user callback function*/
{
	META_DEBUG_DEFINE_FUNC("MetaFsXtvfsEnumerate");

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
	else if(xtvStatus == XTVFS_E_NOENT)
	{
		META_PRINT_WARN_1("XTFVS_Enumerate failed with NO ENTITY on directory '%s'", root_search);

		metaStatus = META_SUCCESS;
	}
	else
	{
		META_PRINT_ERROR_2("XTFVS_Enumerate failed with status code %d on directory '%s'", xtvStatus, root_search);

		metaStatus = META_FAILURE;
	}

	return metaStatus;
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsStat(
			char 	*filename,
		    XI64	*pFileSize,                     /* file size, in bytes */
    		long	*pClusterSize)                 /* blocks allocated for file */
{
	XTVFSSTATUS			fsStatus;
	XTVFSFileStatus		fileInfo;
	META_STATUS			metaStatus;
	XI64                fileSize;
	FILE_HANDLE         fileHandle;
    fsStatus = XTVFS_Open(filename, XTVFS_MODES_READ, &fileSize, &fileHandle);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
            fsStatus = XTVFS_stat(filename, &fileInfo);
			if (pFileSize != NULL)
			{
				*pFileSize = fileInfo.st_size;
			}
			if (pClusterSize != NULL)
			{
				*pClusterSize	= fileInfo.st_blksize;
			}
			metaStatus = META_SUCCESS;

			fsStatus = XTVFS_Close(fileHandle);
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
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
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsOpen(						/* Open file */
				char*				filename,	/* in, The name of the recorded file to open */
				META_ACCESS_MODE	mode,		/* in, mode of the file to open */
				XI64*				pfilesize,	/* for future use */
				FILE_HANDLE*		pHandle)		/* out, file handle of the opened file */
{
	META_DEBUG_DEFINE_FUNC("MetaFsXtvfsOpen");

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
			META_PRINT_FATAL_1( "unexpected access mode #%x", mode);
			metaStatus = META_FAILURE;
			break;
	}

	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_Open(filename, xtvfsAccessMode, pfilesize, pHandle); /*lint !e644 variable xtvfsAccessMode has been initialized */

		switch (fsStatus)
		{
			case XTVFS_SUCCEED:
				metaStatus = META_SUCCESS;
				break;
			case XTVFS_E_HARDWARE:
				/* since we don't know here if it is read or write, so convert it
				at higher level when we know if it is read or write */
				metaStatus = META_FAIL_FS_HARDWARE_ERROR;
				break;
			case XTVFS_E_NOSPC:
				metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsClose(					/* close the file */
				FILE_HANDLE		handle)		/* in, The file handle */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_Close(handle);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			/* since we don't know here if it is read or write, so convert it
			at higher level when we know if it is read or write */
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize)			/* in, the new file size */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_SetSize(handle, pSize);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsFileDivide(				/* cut head of the file and save it to the new file */
				FILE_HANDLE		handle,			/* in. handle of file to be devided */
				XULONG			size,			/* in, size of head of the file to be written to new file */
				const char*		newFileName)		/* in, the name of the new file, where to write the head of the file */
{
	XTVFSSTATUS 		fsStatus;
	META_STATUS 		metaStatus;

	fsStatus = XTVFS_FileDivide(handle, size, newFileName);

	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsDelete(							/* Deletes a file. */
				const char* 	fileName)				/* in, The name of the file to delete */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_Delete(fileName);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
			break;
		case XTVFS_E_NOENT:
			metaStatus = META_FAIL_FILE_NOT_FOUND;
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
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName)				/* in, The new name for the file */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_Rename(oldFileName, newFileName);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_FS_HARDWARE_ERROR;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsWrite(					/* Writes a designated number of bytes to file. Returns error state */
				FILE_HANDLE		handle,			/* in, The file handle */
				const char*		buffer,			/* in, data to be written into the file */
				int				numBytes,		/* in, number of bytes to be written into the file */
				int*			pbytesWritten)	/* out, actual number of written bytes */
{
	XTVFSSTATUS			fsStatus;
	META_STATUS			metaStatus;

	fsStatus = XTVFS_WriteEx(handle, buffer, numBytes, pbytesWritten);
	switch (fsStatus)
	{
		case XTVFS_SUCCEED:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_WRITE;
			break;
		case XTVFS_E_NOSPC:
			metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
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
		META_FAIL_DISK_READ
		META_WARN_AFTER_END
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsRead(					/* Reads a designated number of bytes from a file. Returns error state */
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
		case XTVFS_E_EOF:
			metaStatus = META_SUCCESS;
			break;
		case XTVFS_E_HARDWARE:
			metaStatus = META_FAIL_DISK_READ;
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
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsSeek(						/* move to a specific offset in the file */
				FILE_HANDLE		handle,		/* in, The file handle */
				const XI64*		offset,		/* in, position (relative to origin) to move to.
						                                   For stream file use absolute offset (relative to the original
												    file before any cut of divide action) */
				META_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset)	/* out, new offset relative to file start that was reached */
{
	META_DEBUG_DEFINE_FUNC("MetaFsXtvfsSeek");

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
			META_PRINT_FATAL_1( "unexpected seek mode #%x", origin);
			metaStatus = META_FAILURE;
			break;
	}

	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_Seek(handle, offset, xtvfsOrigin, newOffset); /*lint !e644 variable xtvfsOrigin has been initialized */
		switch (fsStatus)
		{
			case XTVFS_SUCCEED:
				metaStatus = META_SUCCESS;
				break;
			case XTVFS_E_HARDWARE:
				metaStatus = META_FAIL_FS_HARDWARE_ERROR;
				break;
			case XTVFS_E_NOSPC:
				metaStatus = META_FAIL_DISK_OUT_OF_SPACE;
				break;
			default:
				metaStatus = META_FAIL_FILE_SYSTEM;
				break;
		}
	}
	return metaStatus;
}


