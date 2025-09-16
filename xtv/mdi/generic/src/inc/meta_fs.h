#ifndef META_FS
#define META_FS

#include "meta_def.h" /* for XI64 */

/*
  Define XTVFS Access Modes values.
 */
typedef enum _META_ACCESS_MODE
{
	META_ACCESS_MODE_INVALID = 0,
	META_ACCESS_MODE_CREATE,
	META_ACCESS_MODE_APPEND,		
	META_ACCESS_MODE_READ,	
	META_ACCESS_MODE_LAST
} META_ACCESS_MODE;

typedef enum _META_SEEK_MODE
{
	META_SEEK_MODE_INVALID = 0,
	META_SEEK_MODE_SET,		/* offset from begining of file */
	META_SEEK_MODE_CURRENT,		/* offset from current file pointer */
	META_SEEK_MODE_END,			/* offset from end of file */
	META_SEEK_MODE_LAST
} META_SEEK_MODE;


typedef int			FILE_HANDLE;
#define NULL_FILE_HANDLE	(-1)

/* currently only match files is define
	the value is the XTFS value, in the futer it should behaive as META_ACCESS_MODE and META_SEEK_MODE */
#define META_FS_MATCH_FILES	0x00000004U      /* Select file names        */


META_STATUS MetaFsCreateFolderSymlink(const char * realPath, const char * virtualPath);

META_STATUS MetaFsDeleteFolderSymlink(const char * realPath);

/*	return status:
		META_SUCCESS
		META_FAILURE	
		network statuses - SAM only */
META_STATUS MetaFsIsDir(						/* Tests if a path is a directory */
					const char* 	path,		/* in, The path to be tested */
					XBOOL*			pbDir		/* out, XTRUE if it is a directory; otherwise XFALSE */
					);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsMkDir (const char*		path);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRmDir (const char*		path);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsFlush(FILE_HANDLE handle);


typedef int (*MetaFsEnumerateCb)(					/* XTVFS_Enumerate callback function. If it returns non-zero, Enumeration stops with XTVFS_ERROR error state */
				char*				path,	/* in, path of found file */
				char*				fileName	/* in, found file status */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE	
		network statuses - SAM only 	*/
META_STATUS MetaFsEnumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				MetaFsEnumerateCb	metaEnumCb		/* in, The user callback function*/
				);


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsStat(	
				char	*filename,
				XI64	*pFileSize, 				   /* file size, in bytes */
				long	*pClusterSize);				   /* blocks allocated for file */

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsOpen(						/* Open file */
				char*				filename,	/* in, The name of the recorded file to open */
				META_ACCESS_MODE	mode,		/* in, mode of the file to open */
				XI64*				pfilesize,	/* for future use */
				FILE_HANDLE*		pHandle);		/* out, file handle of the opened file */

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsClose(					/* close the file */
				FILE_HANDLE		handle		/* in, The file handle */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize			/* in, the new file size */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsFileDivide(				/* cut head of the file and save it to the new file */
				FILE_HANDLE		handle,			/* in. handle of file to be devided */
				XULONG			size,			/* in, size of head of the file to be written to new file */
				const char*		newFileName		/* in, the name of the new file, where to write the head of the file */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsDelete(							/* Deletes a file. */
				const char* 	fileName				/* in, The name of the file to delete */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName				/* in, The new name for the file */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName				/* in, The new name for the file */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsWrite(					/* Writes a designated number of bytes to file. Returns error state */
				FILE_HANDLE		handle,			/* in, The file handle */
				const char*		buffer,			/* in, data to be written into the file */
				int				numBytes,		/* in, number of bytes to be written into the file */
				int*			pbytesWritten	/* out, actual number of written bytes */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_READ
		META_WARN_AFTER_END
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRead(					/* Reads a designated number of bytes from a file. Returns error state */
				FILE_HANDLE	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes,		/* in, number of bytes to be written into the file */
				int*		pBytesRead		/* out, actual number of readen bytes */
				);

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsSeek(						/* move to a specific offset in the file */
				FILE_HANDLE		handle,		/* in, The file handle */
				const XI64*		offset,		/* in, position (relative to origin) to move to.
						                                   For stream file use absolute offset (relative to the original
												    file before any cut of divide action) */
				META_SEEK_MODE	origin,		/* in, origin from which to search for the offset */
				XI64*			newOffset	/* out, new offset relative to file start that was reached */
				);
#endif

