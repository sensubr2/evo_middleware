#ifndef META_FS_XTVFS
#define META_FS_XTVFS

#include "meta_fs.h"

/*	return status:
		META_SUCCESS
		META_FAILURE	*/
META_STATUS MetaFsXtvfsIsDir (const char * path,int * b_dir);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE)
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsMkDir (const char*		path);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsRmDir (const char*		path);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE)
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsFlush(FILE_HANDLE handle);

/*	return status:
		META_SUCCESS
		META_FAILURE	*/
META_STATUS MetaFsXtvfsEnumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				MetaFsEnumerateCb	enumerateCb);		/* in, The user callback function*/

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
    		long	*pClusterSize);                 /* blocks allocated for file */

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
				FILE_HANDLE*		pHandle);		/* out, file handle of the opened file */

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsClose(					/* close the file */
				FILE_HANDLE		handle);		/* in, The file handle */

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize);			/* in, the new file size */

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
				const char*		newFileName);		/* in, the name of the new file, where to write the head of the file */
#endif

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsDelete(							/* Deletes a file. */
				const char* 	fileName);				/* in, The name of the file to delete */

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	*/
META_STATUS MetaFsXtvfsRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName);				/* in, The new name for the file */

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
				int*			pbytesWritten);	/* out, actual number of written bytes */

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
				int*		pBytesRead);		/* out, actual number of readen bytes */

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
				XI64*			newOffset);	/* out, new offset relative to file start that was reached */

#endif

