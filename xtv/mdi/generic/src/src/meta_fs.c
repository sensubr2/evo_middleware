#include "meta_fs.h"
#include "meta_fs_low.h"
#include "meta_utl.h"		/* for debug */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_fs.c"
static META_MESSAGE_LEVEL	moduleDebug = META_MESSAGE_DEBUG;
#endif

#ifdef META_SHARED_PLANNER
#include "meta_export.h" 	/* for META_MFS_FILE_PATH */

typedef struct _SYMLINK
{
	META_MFS_FILE_PATH realPath;
	META_MFS_FILE_PATH virtualPath;

} SYMLINK;


/* used for managing the folder symlinks */
#define MAX_FOLDER_SYMLINKS	1U
static XULONG	NumUsedSymlinkFolders = 0U;
static SYMLINK	SymlinkFolderList[MAX_FOLDER_SYMLINKS];

/* used for managing the opened symlink files */
#define MAX_OPEN_SYMLINKS_FILES	70U /* assuing max recording length is 23Hours, there are 3 file per mblock (mblok = hour). 
										TBD this calculation should be dynamic (according max recording, max export, mblock length  */
static XULONG	NumUsedSymlinkFiles = 0U;
static FILE_HANDLE SymlinkFilesList[MAX_OPEN_SYMLINKS_FILES];
static const char	Slash = '\\';

static void deleteFileSymlinkIfneeded(FILE_HANDLE handle);

static META_STATUS getFolderNameByFileName(
					const char 	*fileFullName,
					char 		*folderName,
					char 		*fileName);

static META_STATUS getFolderSymlinkByVirtualPath(
				const char 	*folderName,
				char 		*realFolderName, /* out */
				XULONG 	*pIndex);

static META_STATUS getFolderSymlinkByRealPath(
				const char 	*realFolderName,
				char 		*virtualfolderName, /* out */
				XULONG 	*pIndex);

static META_STATUS getFileSymlink(FILE_HANDLE handle,XULONG *pIndex);

static META_STATUS createFileSymlink(FILE_HANDLE handle);

static META_STATUS getFileSymlinkNameByName(const char 	*fullFileName,
											char 		*realFullFileName);
#endif

/*********************************************************************************/

#ifdef META_SHARED_PLANNER
META_STATUS MetaFsCreateFolderSymlink(const char * realPath, const char * virtualPath)
{
	META_DEBUG_DEFINE_FUNC("MetaFsCreateFolderSymlink");

	META_STATUS 		metaStatus;
	META_MFS_FILE_PATH	realExistingPath;

	META_PRINT_DEBUG_2 ( "creating symlink of %s to %s", virtualPath, realPath);

	metaStatus = getFolderSymlinkByVirtualPath(
					virtualPath,
					(char*)realExistingPath,
					NULL);

	/* the symlink already exist. verify that it is the right one */
	if (metaStatus == META_SUCCESS)
	{
		if (strcmp((char*)realExistingPath, realPath) == 0)
		{
			META_PRINT_DEBUG_2 ( "symlink of %s to %s, is already exist", 
				virtualPath,
				realPath);
		}
		else
		{
			metaStatus = META_FAILURE;
			META_PRINT_FATAL_3 ( "the folder %s is pointing to %s, but it should point %s", 
				virtualPath,
				realExistingPath,
				realPath);
		}
	}
	/* there is no symlink so need to create one */
	else
	{
		if (NumUsedSymlinkFolders<MAX_FOLDER_SYMLINKS)
		{
			strcpy((char*)SymlinkFolderList[NumUsedSymlinkFolders].realPath, (char*)realPath);
			strcpy((char*)SymlinkFolderList[NumUsedSymlinkFolders].virtualPath, (char*)virtualPath);
			NumUsedSymlinkFolders++;

			/* fixing the status */
			metaStatus = META_SUCCESS;
		}
		else
		{
			META_PRINT_FATAL_4 ( "faile to create symlink of %s to %s. MAX_FOLDER_SYMLINKS>=NumUsedSymlinkFolders [%d>=%d]", 
				virtualPath,
				realPath,
				MAX_FOLDER_SYMLINKS,
				NumUsedSymlinkFolders);
			
			metaStatus = META_FAILURE;
		}
	}
	return metaStatus;
}
#endif /* META_SHARED_PLANNER */

#ifdef META_SHARED_PLANNER
META_STATUS MetaFsDeleteFolderSymlink(const char * realPath)
{
	META_DEBUG_DEFINE_FUNC("MetaFsDeleteFolderSymlink");

	META_STATUS 		metaStatus;
	XULONG			i;

	META_PRINT_DEBUG_1 ( "deleteing symlink %s", realPath);


	metaStatus = getFolderSymlinkByRealPath(
					realPath,
					NULL,
					&i);

	if (metaStatus == META_SUCCESS)
	{
		/* copy the last symlink to be in the deleted entry (in order to avoid gaps in the list) */
		if (i != (NumUsedSymlinkFolders-1)) /* need to copy only if it is not the last */
		{
			strcpy((char*)SymlinkFolderList[i].realPath ,(char*)SymlinkFolderList[NumUsedSymlinkFolders-1u].realPath);
			strcpy((char*)SymlinkFolderList[i].virtualPath, (char*)SymlinkFolderList[NumUsedSymlinkFolders-1u].virtualPath);
		}
		NumUsedSymlinkFolders--;
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_2 ( "faile to find the symlink %s. NumUsedSymlinkFolders = %d", 
			realPath,
			NumUsedSymlinkFolders);
	}
	
	return metaStatus;
}
#endif /* META_SHARED_PLANNER */

/*	return status:
		META_SUCCESS
		META_FAILURE	
		network statuses - SAM only 	*/
META_STATUS MetaFsIsDir (const char * path, XBOOL*			pbDir)
{
	return MetaFsLowIsDir(path, pbDir);
	
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsMkDir (const char*		path)
{
	return MetaFsLowMkDir(path);
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRmDir (const char*		path)
{
	return MetaFsLowRmDir(path);
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsFlush(FILE_HANDLE handle)
{
	return MetaFsLowFlush(handle);
}

/*	return status:
		META_SUCCESS
		META_FAILURE	
		network statuses - SAM only 	*/
META_STATUS MetaFsEnumerate(						/* Enumerates directory and allows a callback routine to process each file */
				char*				root_search,	/* in, Directory to enumerate */
				int					match_flags,	/* in, ORed criteria flags for matching files: XTVFS_MATCH_DIR, XTVFS_MATCH_FILES, ... */
				char*				match_pattern,	/* in, Standard wildcard pattern for matching*/
				int					maxdepth,		/* in, Maximum depth of the traversal. Set to 1 to scan only one level.*/
				MetaFsEnumerateCb	metaEnumCb)		/* in, The user callback function*/
{
	return MetaFsLowEnumerate(
					root_search,
					match_flags,
					match_pattern,
					maxdepth,
					metaEnumCb);
}


/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsStat(	
					char	*fileFullName,
					XI64	*pFileSize,					   /* file size, in bytes */
					long	*pClusterSize)				   /* blocks allocated for file */
{
	META_STATUS			metaStatus;
#ifdef META_SHARED_PLANNER
	META_STATUS			symlinkStatus;
	META_MFS_FILE_NAME	realFileFullName;
#endif

	metaStatus = MetaFsLowStat(	fileFullName,
									pFileSize,  
									pClusterSize);

#ifdef META_SHARED_PLANNER
	/* if stat failed, check if there is a symlink */
	if (metaStatus != META_SUCCESS)
	{
		symlinkStatus = getFileSymlinkNameByName((const char*)fileFullName, (char*)realFileFullName);
		if (symlinkStatus == META_SUCCESS)
		{
			/* tring to with the real file */
			symlinkStatus = MetaFsLowStat((char*)realFileFullName,
											pFileSize,	
											pClusterSize);			
		}

		if (symlinkStatus == META_SUCCESS)
		{
			metaStatus = META_SUCCESS;
		}
	}
#endif
	
	return metaStatus;	
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsOpen(						/* Open file */
				char*				fileFullName,	/* in, The name of the recorded file to open */
				META_ACCESS_MODE	mode,		/* in, mode of the file to open */
				XI64*				pfilesize,	/* for future use */
				FILE_HANDLE*		pHandle)		/* out, file handle of the opened file */
{
	META_STATUS			metaStatus;
#ifdef META_SHARED_PLANNER
	META_STATUS			symlinkStatus;
	META_MFS_FILE_NAME	realFileFullName;
#endif

	metaStatus = MetaFsLowOpen (	fileFullName,
									mode,	
									pfilesize,
									pHandle);

#ifdef META_SHARED_PLANNER
	/* if open failed, check if there is a symlink */
	if (metaStatus != META_SUCCESS)
	{
		symlinkStatus = getFileSymlinkNameByName((const char*)fileFullName, (char*)realFileFullName);
		if (symlinkStatus == META_SUCCESS)
		{
			/* tring to open the real file */
			symlinkStatus = MetaFsLowOpen ((char*)realFileFullName,
									mode,	
									pfilesize,
									pHandle);
			
			/* storing the symlink handle */
			if (symlinkStatus == META_SUCCESS)
			{
				symlinkStatus = createFileSymlink(*pHandle);
				
				META_PRINT_DEBUG_3 ("creating symlink [handle = %d]. realFile=%s, virtual file=%s", *pHandle, realFileFullName, fileFullName);
			}
		}

		if (symlinkStatus == META_SUCCESS)
		{
			metaStatus = META_SUCCESS;
		}
	}
#endif
	
	return metaStatus;	
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsClose(					/* close the file */
				FILE_HANDLE		handle)		/* in, The file handle */
{
#ifdef META_SHARED_PLANNER
	deleteFileSymlinkIfneeded(handle);
#endif
	return MetaFsLowClose(handle);
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsSetSize(					/* Changes the size of a file */
				FILE_HANDLE		handle,			/* in, The file handle */
				const XI64*		pSize)			/* in, the new file size */
{
		return MetaFsLowSetSize (handle, pSize);
}

#ifdef META_BUILD_LEGACY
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
				const char*		newFileName)		/* in, the name of the new file, where to write the head of the file */
{
	return MetaFsLowFileDivide(	handle,
									size,
									newFileName);
}
#endif

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FILE_NOT_FOUND
		META_FAIL_DISK_WRITE
		META_FAIL_DISK_OUT_OF_SPACE
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsDelete(							/* Deletes a file. */
				const char* 	fileFullName)				/* in, The name of the file to delete */
{
	META_STATUS 		metaStatus;
#ifdef META_SHARED_PLANNER
	META_MFS_FILE_PATH	folderName;
#endif

	META_PRINT_1 (moduleDebug, "deleteing %s", fileFullName);
	metaStatus = MetaFsLowDelete(fileFullName);

#ifdef META_SHARED_PLANNER
	/* the delete may fail if it symlink - it is legitimate, since if it a symlink we don't want to delete the real file */
	if (metaStatus != META_SUCCESS)
	{
		metaStatus = getFolderNameByFileName(fileFullName, (char*)folderName, NULL);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = getFolderSymlinkByVirtualPath((const char*)folderName, NULL, NULL);
		}
	}
#endif

	return metaStatus;
}

/*	return status:
		META_SUCCESS
		META_FAILURE
		META_FAIL_FS_HARDWARE_ERROR
		META_FAIL_DISK_OUT_OF_SPACE	
		META_FAIL_FILE_SYSTEM	
		network statuses - SAM only 	*/
META_STATUS MetaFsRename(							/* Renames a file with a new name */
				const char*		oldFileName,			/* in, The name of the file to be renamed */
				const char*		newFileName)				/* in, The new name for the file */
{
	 return MetaFsLowRename(oldFileName, newFileName);
}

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
				int*			pbytesWritten)	/* out, actual number of written bytes */
{
	META_STATUS 		metaStatus;

	metaStatus = META_SUCCESS;

#ifdef META_SHARED_PLANNER
	/* verifing that it is not a symlink */
	metaStatus = getFileSymlink(handle, NULL);
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_FATAL_1 ( "writing to symlink is not allowed. handle=%d", handle);
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	in case getFileSymlink returned (metaStatus != META_SUCCESS), it means this is NOT
			a symlink handle and thus it is allowed to write	*/
		metaStatus = META_SUCCESS;
	}
#endif	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaFsLowWrite(handle, buffer, numBytes, pbytesWritten);
	}
	
	return 	metaStatus;
}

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
				int			numBytes,		/* in, number of bytes to be written into the file */
				int*		pBytesRead)		/* out, actual number of readen bytes */
{
	return MetaFsLowRead(handle, buffer, numBytes, pBytesRead);
}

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
				XI64*			newOffset)	/* out, new offset relative to file start that was reached */
{
	return MetaFsLowSeek(handle, offset, origin, newOffset);
}

#ifdef META_SHARED_PLANNER
static void deleteFileSymlinkIfneeded(FILE_HANDLE handle)
{
	META_DEBUG_DEFINE_FUNC("deleteFileSymlinkIfneeded");

	META_STATUS		metaStatus;
	XULONG		i;

	metaStatus = getFileSymlink(handle, &i);
	if (metaStatus == META_SUCCESS) /* symlink was found */
	{
		/* copy the last symlink to be in the deleted entry (in order to avoid gaps in the list) */
		if (i != (NumUsedSymlinkFiles-1u)) /* need to copy only if it is not the last */
		{
			SymlinkFilesList[i] = SymlinkFilesList[NumUsedSymlinkFiles-1u];
		}
		NumUsedSymlinkFiles --;

		META_PRINT_DEBUG_2 ( "symlinkFile %d was deleted. NumUsedSymlinkFiles = %d", 
			handle,
			NumUsedSymlinkFiles);
	}
}
#endif

#ifdef META_SHARED_PLANNER
static META_STATUS getFolderNameByFileName(
					const char 	*fileFullName,
					char 		*folderName,
					char 		*fileName)
{
	META_DEBUG_DEFINE_FUNC("getFolderNameByFileName");

	META_STATUS 		metaStatus;
	int					fileFullNameLen;
	int					i;

	metaStatus = META_FAILURE;

	fileFullNameLen = (int)strlen(fileFullName);

	for (i = (fileFullNameLen-1) ; i >= 0 ; i--)
	{
		if (fileFullName[i] == Slash)
		{
			if ((i==(fileFullNameLen-1)) || (i == 0))
			{
				META_PRINT_FATAL_2 ( "the '/' was found in unreasonable position [%d] of '%s'", i, fileFullName);
			}
			else
			{
				if (folderName != NULL)
				{
					strncpy(folderName, fileFullName, (XULONG)i+1u); /* "+1" since it zero base */
					folderName[i+2] = 0;
					META_PRINT_DEBUG_2 ( "full name is: %s, folder path is: %s", fileFullName, folderName);
				}

				if (fileName != NULL)
				{
					strcpy(fileName, &fileFullName[i+1]); /* "+1" since it zero base */
					META_PRINT_DEBUG_2 ( "full name is: %s, file name is: %s", fileFullName, fileName);
				}

				metaStatus = META_SUCCESS;
			}
			break;
		}
	}

	
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1 ( "failed to parse '%s'", fileFullName);
	}

	return metaStatus;
}
#endif

#ifdef META_SHARED_PLANNER
static META_STATUS getFolderSymlinkByVirtualPath(
				const char 	*folderName,
				char 		*realFolderName, /* out */
				XULONG 	*pIndex)
{
	META_DEBUG_DEFINE_FUNC("getFolderSymlinkByVirtualPath");

	META_STATUS 		metaStatus;
	XULONG			i;


	metaStatus = META_FAILURE;
	for (i=0u; i<NumUsedSymlinkFolders; i++)
	{
		if ((strcmp((char*)(SymlinkFolderList[i].virtualPath), folderName) == 0))
		{
			if (realFolderName != NULL)
			{
				strcpy(realFolderName, (char*)(SymlinkFolderList[i].realPath) );
			}
			if (pIndex != NULL)
			{
				*pIndex = i;
			}
			metaStatus = META_SUCCESS;
			break;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_3 ( "the virtualfolder folder of %s is %s (index = %d)", folderName, SymlinkFolderList[i].realPath, i); /*lint !e662 accessing data in boundaries */
	}
	else
	{
		META_PRINT_DEBUG_1 ( "symlink for dir %s was NOT found", folderName);
	}

	return metaStatus;	
}
#endif

#ifdef META_SHARED_PLANNER
static META_STATUS getFolderSymlinkByRealPath(
				const char 	*realFolderName,
				char 		*virtualfolderName, /* out */
				XULONG 	*pIndex)
{
	META_DEBUG_DEFINE_FUNC("getFolderSymlinkByRealPath");

	META_STATUS 		metaStatus;
	XULONG			i;


	metaStatus = META_FAILURE;
	for (i=0u; i<NumUsedSymlinkFolders; i++)
	{
		if ((strcmp((char*)(SymlinkFolderList[i].realPath), realFolderName) == 0))
		{
			if (virtualfolderName != NULL)
			{
				strcpy(virtualfolderName, (char*)(SymlinkFolderList[i].virtualPath) );
			}
			if (pIndex != NULL)
			{
				*pIndex = i;
			}
			metaStatus = META_SUCCESS;
			break;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_3 ( "the virtualfolder of %s is %s (index = %d)", realFolderName, SymlinkFolderList[i].virtualPath, i); /*lint !e662 accessing data in boundaries */
	}
	else
	{
		META_PRINT_DEBUG_1 ( "symlink for dir %s was NOT found", realFolderName);
	}

	return metaStatus;	
}
#endif

#ifdef META_SHARED_PLANNER
static META_STATUS getFileSymlink(FILE_HANDLE handle,XULONG *pIndex)
{
	META_DEBUG_DEFINE_FUNC("getFileSymlink");

	META_STATUS 		metaStatus;
	XULONG			i;

	metaStatus = META_FAILURE;

	for (i=0u; i<NumUsedSymlinkFiles; i++)
	{
		if (SymlinkFilesList[i] == handle)
		{
			if (pIndex != NULL)
			{
				*pIndex = i;
			}
			metaStatus = META_SUCCESS;
			break;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_2 ( "symlink of handle %d was found at position %d", handle, i);
	}
	else
	{
		META_PRINT_DEBUG_1 ( "symlink of handle %d was NOT found", handle);
	}
	return metaStatus;
}
#endif

#ifdef META_SHARED_PLANNER
static META_STATUS createFileSymlink(FILE_HANDLE handle)
{
	META_DEBUG_DEFINE_FUNC("createFileSymlink");

	META_STATUS 		metaStatus;

	if (NumUsedSymlinkFiles < MAX_OPEN_SYMLINKS_FILES)
	{
		SymlinkFilesList[NumUsedSymlinkFiles] = handle;
		NumUsedSymlinkFiles++;

		metaStatus = META_SUCCESS;
	}
	else
	{
		META_PRINT_FATAL_3("failed for handle [%d]. the list is full, NumUsedSymlinkFiles>=MAX_OPEN_SYMLINKS_FILES [%d>=%d]", 
			handle,
			NumUsedSymlinkFiles,
			MAX_OPEN_SYMLINKS_FILES);
		
		metaStatus = META_FAILURE;
	}
	return metaStatus;
}
#endif

#ifdef META_SHARED_PLANNER
/*
	return 
	META_SUCCESS if found
	META_FAILURE otherwise
*/
static META_STATUS getFileSymlinkNameByName(const char 	*fullFileName,
											char 		*realFullFileName)
{
	META_MFS_FILE_PATH		fileName;
	META_MFS_FILE_PATH		folderName;
	META_MFS_FILE_PATH		realFolderName;
	META_STATUS 			metaStatus;

	metaStatus = getFolderNameByFileName((const char*)fullFileName, (char*)folderName, (char*)fileName);
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFolderSymlinkByVirtualPath((const char*)folderName, (char*)realFolderName, NULL);
		if ((metaStatus == META_SUCCESS) && (realFullFileName != NULL))
		{
			/* finding the real file path */
			strcpy (realFullFileName, (char*)realFolderName);
			strcat (realFullFileName, (char*)fileName);
		}
	}
	return metaStatus;
}
#endif /* META_SHARED_PLANNER */


