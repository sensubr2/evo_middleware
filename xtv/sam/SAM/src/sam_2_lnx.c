
/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\*****************************************************************************\
\Include files
\*****************************************************************************/
#define _GNU_SOURCE
#include "xdebug_ng.h"
#include "xtvtypes_new_xi64.h"
#include <errno.h>        /* errno */
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ftw.h>
#include <fnmatch.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/utsname.h>
#include "sam_2_lnx.h"



/*****************************************************************************\
\Definitions
\*****************************************************************************/


XDEBUG_DEFINE_FILE("sam_2_lnx.c",SAM)

/*
	Define casting to void, this casting will be used when function gets unused
	parameter. Calling this function will silence the compiler form warning
	about unused parameter.
*/
#define UNUSED_ARGUMENT(x) (void)x //needs to move to .h file


/*****************************************************************************\
\Constants
\*****************************************************************************/

void * s_FileSemaphore = NULL ;
XLONG filesize;
XLONG gmatch_flags;
XUCHAR * gmatch_pattern;
SAMENUMCB pcallback;


typedef struct _GREGORIAN_TD  {
	XUSHORT year;	/* 4 digit year (e.g 2002) */
	XUCHAR	month;	/* 1(Jan)-12(Dec) */
	XUCHAR	day;	/* 1-31 */
	XUCHAR	hours;	/* 0-23 */
	XUCHAR	mins;	/* 0-59 */
	XUCHAR	secs;	/* 0-59 */
	XUCHAR	wkday;	/* 0(Sun)-6(Sat) */
	XUSHORT milli;	/* 0-999 */
}GREGORIAN_TD;


PRVFUNC void convertTimeDate(const time_t posixTimeDate, XSHORT  *pFtime,XSHORT  *pFdate);
PRVFUNC void DoParentDirectoryFlush(XCHAR *filename);
PRVFUNC XBOOL checkTheKernlVersionAndSeeIfFsyncShouldbeUsed();
#ifdef IRIS_EXTERNAL_FS_SUPPORT
PRVFUNC XLONG remove_files_in_directory(char *dir_path);
#endif
/*****************************************************************************\
\C Function Bodies
\*****************************************************************************/
PRVFUNC void convertTimeDate(const time_t posixTimeDate, XSHORT  *pFtime,XSHORT  *pFdate)
 /*!<
 \Description: convert posix time and date info to xt_t042
 \Parameters:
 \- posixTimeDate: in, posix time and date info (seconds count since the epoch 1/1/1970)
 \- pFtime: out, 42 time info
 \- pFdate: out, 42 date info
 \*---------------------------------------------------------------------------*/
 {
	XDEBUG_DEFINE_FUNC(convertTimeDate)

	 struct tm  broken_time, *bt = NULL;
	 GREGORIAN_TD    gregorian;

	 memset(&gregorian,0,sizeof(GREGORIAN_TD));

	 bt = localtime_r(&posixTimeDate, &broken_time);

     if(!bt) {
         XDEBUG_LOW_REPORT_2(0u,"convertTimeDate: localtime_r failed: errno = %d error = %s",errno,strerror(errno) );
     }
     else{

		 /* We count years from 1980 according to xt_t042 */
         gregorian.year = broken_time.tm_year - 80;
         gregorian.month = (char)broken_time.tm_mon;
         gregorian.day = (char)broken_time.tm_mday - 1;
         gregorian.hours = broken_time.tm_hour;
         gregorian.mins = broken_time.tm_min;
         gregorian.secs = (char)broken_time.tm_sec;
         /*        gregorian.milli = 0; */
         /* gregorian.wkday = tm_wday; */
     }

     *pFtime = (XSHORT ) ( (gregorian.hours << 11) | (gregorian.mins << 5) | gregorian.secs);
     *pFdate = (XSHORT ) ( (gregorian.year << 9) | (gregorian.month << 5) | gregorian.day);

}

/*===========================================================================*/

PUBFUNC XLONG LnxToSamStatus( XLONG lnxStatus)
{
	XDEBUG_DEFINE_FUNC(LnxToSamStatus)
	switch(lnxStatus)
	{
		case EACCES :  		//The requested access to the file is not allowed, or search permission is denied for one of the directories in the path
		case EROFS 	: 		//  pathname refers to a file on a read-only filesystem and write access was requested.
		case EPERM  : 		//The  O_NOATIME  flag was specified, but the effective user ID of the caller did not match the owner of the file and the caller was not privileged (CAP_FOWNER).
			return SAM_ACCESS_FORBIDDEN;
		case EEXIST :		//pathname already exists and O_CREAT and O_EXCL were used.
			return SAM_ALREADY_EXIST;
		case ENODEV :		//pathname  refers  to a device special file and no corresponding device exists.
			return SAM_INVALID_DEVICE;
		case ENOENT : 		//O_CREAT is not set and the named file does not exist.
			return SAM_NOENT;
		case ENOTDIR : 		//A  component used as a directory in pathname is not, in fact, a directory, or O_DIRECTORY was specified and pathname was not a directory.
		case EOVERFLOW : 	//pathname refers to a regular file, too large to be opened; see O_LARGEFILE above.
		case ENOTEMPTY : 	//newpath is a non-empty directory, i.e., contains entries other than "." and "..".
		case ENAMETOOLONG : //pathname was too long.
			return SAM_INVALID_PATH;
		case EISDIR : 		//pathname refers to a directory and the access requested involved writing (that is, O_WRONLY or O_RDWR is set).
			return SAM_INVALID_FLAGS;
		case ENFILE : 		//The system limit on the total number of open files has been reached.
		case EMFILE : 		//The process already has the maximum number of files open.
			return SAM_MFILE;
		case ENOMEM : 		//Insufficient kernel memory was available.
		case ENOSPC : 		//pathname was to be created but the device containing pathname has no room for the new file.
			return SAM_NO_SPACE;
		case EBADF: 		//  fd isn't a valid open file descriptor.
			return SAM_INVALID_HANDLE;
		case EIO:   		//An I/O error occurred.
			return SAM_HW_ERROR;
		case EDQUOT	:		//The user's quota of disk blocks on the file system containing the file referred to by fd has been exhausted.
		case EAGAIN : 		//The file descriptor fd refers to a file other than a socket and has been marked nonblocking (O_NONBLOCK), and the write would block.
		case EFBIG	: 		//An attempt was made to write a file that exceeds the implementation-defined maximum file size or the process's file size limit, or to write at a position past the maximum allowed offset.
		case EINVAL :		//fd is attached to an object which is unsuitable for writing; or the file was opened with the O_DIRECT flag.
		case EPIPE 	: 		//fd is connected to a pipe or socket whose reading end is closed. When this happens the writing process will also receive a SIGPIPE signal. (Thus, the write return value is seen only if the program catches, blocks or ignores this signal.)
		case ELOOP  : 		//Too many symbolic links were encountered in resolving pathname, or O_NOFOLLOW was specified but pathname was a symbolic  link.
		case ENXIO	:		// O_NONBLOCK | O_WRONLY is set, the named file is a FIFO and no process has the file open for reading.
		case EFAULT :		//pathname or buf points outside your accessible address space.
		case EINTR	: 		// The close() call was interrupted by a signal.
		case EBUSY 	: 		//The rename fails because oldpath or newpath is a directory that is in use by some process
		case EXDEV	:		//  oldpath and newpath are not on the same mounted filesystem.
		case ETXTBSY :		//pathname refers to an executable image which is currently being executed and write access was requested.
		case EDESTADDRREQ : //fd refers to a datagram socket for which a peer address has not been set using connect(2).
			/*XDEBUG_ASSERT_ZERO(" Unexpected Error Scenario");*/
			return SAM_ERROR;
		default:
			XDEBUG_LOW_REPORT_0(0u,"Error not handled");
			return SAM_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XLONG SamLnxfsOpen(XCHAR *path, XLONG flags,XI64 *pfilesize, XLONG* fileHandle )
{
	XDEBUG_DEFINE_FUNC(SamLnxfsOpen)

	XLONG sam_status = SAM_OK;

	UNUSED_ARGUMENT(pfilesize);

	XDEBUG_LOW_REPORT_2(0u,"path = %s flag = %d ",path,flags);

	*fileHandle = open((char *)path,flags,0666);

	if(-1 == (*fileHandle))
	{
		XDEBUG_LOW_REPORT_2(0u,"error in opening file errno = %d error = %s",errno,strerror(errno) );
		sam_status =LnxToSamStatus(errno);
	}
	else
	{
		/*Flush the parent directory*/
		DoParentDirectoryFlush(path);
		/*Flush the file handle as well*/
		fsync(*fileHandle);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsClose(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsClose)

	XLONG sam_status = SAM_OK;
	XLONG status = -1;

	XDEBUG_LOW_REPORT_1(0u,"fd= %d ",fd);

	status  = close( fd );

	if(-1 == status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in closing file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;

}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_write)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsWrite)

	XLONG sam_status = SAM_OK;

	XDEBUG_LOW_REPORT_3(0u,"fd= %d Buff = %d Len = %d",fd,buffer,length_bytes);

	*bytes_write = write( fd,buffer,length_bytes);

	if(-1 == *bytes_write)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in writing file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsRead(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsRead)

	XLONG sam_status = SAM_OK;

	XDEBUG_LOW_REPORT_3(0u,"fd= %d Buff = %d Len = %d",fd,buffer,length_bytes);

	*bytes_read = read( fd, buffer, length_bytes);

	if((*bytes_read) < length_bytes)
	{
		XDEBUG_LOW_REPORT_1(0u,"Reach End of the file bytes_read = %d",*bytes_read );
#ifndef XTVSER_FEATURE_USE_TMPFS
		sam_status = SAM_EOF;
#endif
	}
	else if(0 == (*bytes_read))
	{
		XDEBUG_LOW_REPORT_0(0u,"Read Beyond end of File");
		sam_status = SAM_EOF; /* Need to check for more specific error*/
	}
	else if(-1 == (*bytes_read))
	{
		XDEBUG_LOW_REPORT_2(0u,"error in reading file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsSeek)

	XLONG sam_status = SAM_OK;
	XLONG off_high = 0;
	XULONG off_low = 0;
	XLONG ret_value = 0;

	XDEBUG_LOW_REPORT_3(0u,"fd= %d Offset= %d Origin= %d",fd,offset,seek_mode );

	XI64GetLong(offset, &off_high, &off_low);

	ret_value = lseek( fd,off_low,seek_mode);

	if(-1 == ret_value)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in seeking file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	XI64SetLong(new_offset,0,ret_value);


	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsRename(XCHAR *filename, XCHAR *newfile)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsRename)

	XLONG sam_status = SAM_OK;
	XLONG status = -1;


	XDEBUG_LOW_REPORT_2(0u,"FileName= %s NewFile= %s",filename,newfile );

	status = rename((char *)filename,(char *)newfile);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Rename file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}
	else
	{
		/*Flush the parent directory*/
		DoParentDirectoryFlush(filename);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsDelete(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsDelete)

	XLONG sam_status = SAM_OK;
	XLONG status = -1;

	XDEBUG_LOW_REPORT_1(0u,"path = %s",path );

	status = remove( (char *)path ); /* On success, zero is returned.  On error, -1 is returned, and errno is set appropriately.*/

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Delete file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}
	else
	{
		/*Flush the parent directory*/
		DoParentDirectoryFlush(path);
	}

	return sam_status;
}

#ifdef IRIS_EXTERNAL_FS_SUPPORT
PUBFUNC XLONG SamLnxfsDeleteAll(XCHAR *path)
{
    XDEBUG_DEFINE_FUNC(SamLnxfsDelete)

    XLONG sam_status = SAM_OK;
    XLONG status = -1;

    XDEBUG_LOW_REPORT_1(0u,"path = %s",path );

    status = remove_files_in_directory(path);

    /*if all files and folders deleted under dir then delete dir in the end*/
    if(!status)
    {
        status = remove( (char *)path );
    }

    if(0 != status)
    {
        sam_status = LnxToSamStatus(status);
    }
    else
    {
        /*Flush the parent directory*/
        DoParentDirectoryFlush(path);
    }

    return sam_status;
}

PRVFUNC XLONG remove_files_in_directory(char *dir_path)
{
    DIR *dir;
    struct dirent *entry;
    char path[1024];
    struct stat statbuf;
    XLONG result = 0; // To keep track of errors

    XDEBUG_DEFINE_FUNC(remove_files_in_directory)
    // Open the directory
    dir = opendir(dir_path);
    if (dir == NULL)
    {
        XDEBUG_LOW_REPORT_2(0u,"error in Delete file errno = %d error = %s",errno,strerror(errno));
        return -1;
    }

    // Iterate through each entry in the directory
    while ((entry = readdir(dir)) != NULL)
    {
        // Skip "." and ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        // Construct the full path
        snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);

        // Get the file status
        if (stat(path, &statbuf) != 0)
        {
            XDEBUG_LOW_REPORT_2(0u,"Error getting status of %s: %s\n", path, strerror(errno));
            result = -1;
            continue; // Continue with the next entry
        }

        if (S_ISDIR(statbuf.st_mode))
        {
            // If the entry is a directory, recursively call remove_files_in_directory
            if (remove_files_in_directory(path) != 0)
            {
                XDEBUG_LOW_REPORT_1(0u, "Error removing files in directory %s\n", path);
                result = -1;
            }
        }
        else if (S_ISREG(statbuf.st_mode))
        {
            // If the entry is a regular file, delete it
            if (remove(path) != 0)
            {
                XDEBUG_LOW_REPORT_2(0u,"Error removing file %s: %s\n", path, strerror(errno));
                result = -1;
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "Removed file: %s\n", path);
            }
        }
    }

    // Close the directory
    if (closedir(dir) != 0)
    {
        XDEBUG_LOW_REPORT_2(0u,"Error closing directory %s: %s\n", dir_path, strerror(errno));
        result = -1;
    }

    return result;
}
#endif
/*===========================================================================*/

PUBFUNC XLONG SamLnxfsMkdir(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsMkdir)

	XLONG sam_status = SAM_OK;
	XLONG status;
	/*To Do : Need to check appopriate permission*/
	mode_t mode = (S_IRWXU | S_IRWXG | S_IRWXO);

	XDEBUG_LOW_REPORT_1(0u,"Path = %s", path );

	status = mkdir( (char *)path,mode);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in MkDir errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsIsdir(  XCHAR * dir_path, XBOOL *is_dir)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsIsdir)

	XLONG sam_status = SAM_OK;
	struct stat file_stat_buffer;
	XLONG status;

	XDEBUG_LOW_REPORT_1(0u,"Path = %s",dir_path);

	status = stat((char *)dir_path,&file_stat_buffer);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Stat errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}
	else
	{
		(*is_dir) = S_ISDIR(file_stat_buffer.st_mode);
	}

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsGetSize(XLONG fd, XI64 *size)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsGetSize)

	XLONG sam_status = SAM_OK;
	struct stat file_stat_buffer;
	XLONG status;

	status = fstat(fd,&file_stat_buffer);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Get file size errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}
	else
	{
		XI64SetLong(size,0,file_stat_buffer.st_size);
	}

	return sam_status;
}

/*===========================================================================*/

PRVFUNC int AddFileSizeCB(const char *fpath, const struct stat *m_stat, int typeflag)
{
	/* FTW_D  	fpath is a directory.
           FTW_DNR	fpath is a directory which can't be read.
	    FTW_NS 	The stat(2) call failed on fpath, which is not a symbolic link..
   	    FTW_F 	 fpath is a normal file..
   	    Checking if teh type flag is normal file then adding the file size*/
	if(typeflag== FTW_F) {
		filesize += m_stat->st_size;
	}
	return 0;
}

PUBFUNC XLONG SamLnxfsGetDirSize(XCHAR *DirectoryPath,XI64 *DirSize)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsGetDirSize)

	XLONG sam_status = SAM_OK;
	XLONG status;

	IN("SamLnxfsGetDirSize")

	filesize = 0;

	status = ftw((char *)DirectoryPath,AddFileSizeCB,1);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Get Dir size errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	XI64SetLong(DirSize,0,filesize);

	OUT("SamLnxfsGetDirSize")

	return sam_status;
}

/*===========================================================================*/

PUBFUNC XLONG SamLnxfsFileFlush(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsFileFlush)

	XLONG sam_status = SAM_OK;
	XLONG status;
	XBOOL retVal = XTRUE;

	retVal = checkTheKernlVersionAndSeeIfFsyncShouldbeUsed();

	/*Call syncfs if the kernel version is newer than 2.6.39*/
	if( XTRUE == retVal )
	{
	status = fsync(fd );
	}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	else
	{
#ifndef SAM_CUNIT_SUPPORT
		/*TODO:We need to remove the below comments*/
	    /*status = syncfs(fd );*/
		status = fsync(fd );
#else
		XDEBUG_LOW_REPORT_0(0u,"syncfs Not supported" );
#endif
	}
#endif

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Flush file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;
}



/*===========================================================================*/

PRVFUNC int EnumerateCB(const char *fpath, const struct stat *m_stat, int typeflag)
{
XDEBUG_DEFINE_FUNC(EnumerateCB)
	XLONG ret_value = SAM_OK;
	SAMSTAT pstatobj;
	char *temp = NULL;
	char t_path[1024] = "";

	memset(&pstatobj,0,sizeof(SAMSTAT));

	XDEBUG_LOW_REPORT_3(0u,"fpath = %s, match flag = 0x%x pattern = %s",fpath,gmatch_flags,gmatch_pattern);


	//check if client set wrong flags. Return Error in this case.
	/* TO DO : Handle the (gmatch_flags & SAM_MATCH_DIR) && (gmatch_flags & SAM_MATCH_FILES) case in future if required
	((gmatch_flags & SAM_MATCH_DIR) && (gmatch_flags & SAM_MATCH_FILES)) */
	if( (gmatch_flags & SAM_MATCH_VOL) ||
		(gmatch_flags & SAM_MATCH_DOT) ||
		(gmatch_flags & SAM_MATCH_DOTDOT))
	{
		XDEBUG_LOW_REPORT_0(0u,"Invalid MATCH FLAGS");
		ret_value = SAM_ERROR;
	}

	//check if client required Pattern Matching or not. If not just return client the files and directory found
	else if(gmatch_flags == 0 && gmatch_pattern == NULL)
	{
		if(typeflag == FTW_D)
		{
			pstatobj.filename[0] = '\0';
			pstatobj.mtime.date = 0;
			pstatobj.mtime.time= 0;
			XI64SetLong(&pstatobj.fsize,0,0);
			strcpy(pstatobj.path,fpath);
			pstatobj.IsDir = 1;
			ret_value = pcallback(&pstatobj);
		}
		else if(typeflag == FTW_F)
		{
			strcpy(t_path,fpath);
			temp = strrchr(t_path, '//');
			if (temp != NULL)
			{
				strcpy(pstatobj.filename,(temp + 1));
				*temp= '\0';
			   	strncpy(pstatobj.path,t_path,strlen(t_path));
			}
			else
			{
				pstatobj.filename[0] = '\0';
				pstatobj.path[0] = '\0';
			}
			convertTimeDate(m_stat->st_mtime, &(pstatobj.mtime.time), &(pstatobj.mtime.date));
			XI64SetLong(&pstatobj.fsize,0,m_stat->st_size);
			pstatobj.IsDir = 0;
			ret_value = pcallback(&pstatobj);
		}
		else  //Ignore if it Symlink
		{
			ret_value = SAM_OK;
		}
	}

	//check if client wants to search the directory. Return Matched directory Pattern to the client.
	//Note : In this we are just returning the Matched directory path only
	else if((gmatch_flags & SAM_MATCH_DIR) && (typeflag== FTW_D))
	{

		ret_value = fnmatch(gmatch_pattern,fpath,0);
		if (0 == ret_value)
		{
			XDEBUG_LOW_REPORT_0(0u,"Directory PATTERN found\n");
			pstatobj.filename[0] = '\0';
			pstatobj.mtime.date = 0;
			pstatobj.mtime.time= 0;
			XI64SetLong(&pstatobj.fsize,0,0);
			strcpy(pstatobj.path,fpath);
			pstatobj.IsDir = 1;
			ret_value = pcallback(&pstatobj);
		}
		else if(FNM_NOMATCH == ret_value)
		{
			ret_value = SAM_OK;
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u,"Error in fnmatch errno = %d error = %s",errno,strerror(errno) );
			ret_value = SAM_ERROR;
		}
	}

	//check if the client want to search the files in the path
	else if((gmatch_flags & SAM_MATCH_FILES) && (typeflag== FTW_F))
	{
		ret_value = fnmatch(gmatch_pattern,fpath,0);

		if (0 == ret_value)
		{
			XDEBUG_LOW_REPORT_0(0u,"File PATTERN found\n");
			strcpy(t_path,fpath);
			temp = strrchr(t_path, '//');
			if (temp != NULL)
			{
				strcpy(pstatobj.filename,(temp + 1));
				*temp= '\0';
			   	strncpy(pstatobj.path,t_path,strlen(t_path));
			}
			else
			{
				pstatobj.filename[0] = '\0';
				pstatobj.path[0] = '\0';
			}
			convertTimeDate(m_stat->st_mtime, &(pstatobj.mtime.time), &(pstatobj.mtime.date));
			XI64SetLong(&pstatobj.fsize,0,m_stat->st_size);
			pstatobj.IsDir = 0;
			ret_value = pcallback(&pstatobj);
		}
		else if(FNM_NOMATCH == ret_value)
		{
			ret_value = SAM_OK;
		}
		else
		{
			XDEBUG_LOW_REPORT_2(0u,"Error in Fnmatch(file) errno = %d error = %s",errno,strerror(errno) );
			ret_value = SAM_ERROR;
		}
	}
	else
	{
		ret_value = SAM_OK;
	}

	XDEBUG_LOW_REPORT_1(0u," EnumrateEx Ret value %d",ret_value);
	return ret_value;
}
/*===========================================================================*/
XLONG SamLnxfsEnumerateEx(XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,SAMENUMCB psamenumcb )
{
	XDEBUG_DEFINE_FUNC(SamLnxfsEnumerateEx)

	XLONG sam_status = SAM_OK;
	XLONG status;

	IN("SamLnxfsEnumerateEx")

	/* Assign value to global variable as we do not have other mechanism to pass this variable */
	gmatch_flags = match_flags ;
	gmatch_pattern = (char *)match_pattern ;
	pcallback = psamenumcb;

	/*calling ftw*/
	status = ftw((char *)root_search,EnumerateCB,1);
	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in Get Dir size errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	OUT("SamLnxfsEnumerateEx")

	return sam_status;

}



/*===========================================================================*/

PUBFUNC XLONG SamLnxfsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsStat)

	XLONG sam_status = SAM_OK;
	XLONG status;
	struct stat file_stat_buffer;

	XDEBUG_LOW_REPORT_2(0u,"path = %s info = %d",path ,fileStat );

	status = stat((char *)path,&file_stat_buffer);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in opening file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}
	else
	{
		fileStat->st_blksize = file_stat_buffer.st_blksize;
		fileStat->st_blocks = file_stat_buffer.st_blocks;
		XI64SetLong(&fileStat->st_size,0,file_stat_buffer.st_size);
		convertTimeDate(file_stat_buffer.st_mtime, &(fileStat->st_x_mtime.time), &(fileStat->st_x_mtime.date));
	}

	return sam_status;

}

/*===========================================================================*/
PUBFUNC XLONG SamLnxfsTruncate( XLONG fd, XI64  * length)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsTruncate)

	XLONG sam_status = SAM_OK;
	XLONG status;
	XLONG off_high = 0;
	XULONG off_low = 0;


	XI64GetLong(length, &off_high, &off_low);

	status = ftruncate(fd, off_low);

	if(0 != status)
	{
		XDEBUG_LOW_REPORT_2(0u,"error in truncating file errno = %d error = %s",errno,strerror(errno) );
		sam_status = LnxToSamStatus(errno);
	}

	return sam_status;
}



/*===========================================================================*/

PUBFUNC XLONG SamLnxfsNotSupported(void *arg,...)
{
	XDEBUG_DEFINE_FUNC(SamLnxfsNotSupported)

	XDEBUG_LOW_REPORT_0(0u,"Not supported in LINUX");

	return SAM_NOT_SUPPORTED;

}

/*===========================================================================*/
PRVFUNC void DoParentDirectoryFlush(XCHAR *filename)
{

	XDEBUG_DEFINE_FUNC(DoParentDirectoryFlush)
	XCHAR dirName[255];
	XCHAR *ptr = NULL;
	DIR *dirPtr = NULL;
	int fd = 0;
	int retVal = 0;

	memset(dirName,'\0',255);

	/*Now let's first extract the directory name*/
	ptr = strrchr(filename,'/');

	if( NULL == ptr )
	{
		XDEBUG_LOW_REPORT_0(0u,"There is something wrong, didn't find / on path" );
	}
	else
	{
		if( (ptr - filename) >= sizeof(dirName))
		{
			XDEBUG_LOW_REPORT_0(0u,"The dirName is pretty big, not handling");
		}
		else
		{
			strncpy(dirName,filename,(ptr - filename));
			XDEBUG_LOW_REPORT_1(0u,"Dir name is %s",dirName);

			/*Now let's do the dirsync*/
			dirPtr = opendir (dirName);
			if( NULL != dirPtr )
			{
				/*Get the fd associated with directory*/
				fd = dirfd(dirPtr);
				if( fd > 0 )
				{
					retVal = fsync(fd);
					if( retVal < 0 )
					{
						XDEBUG_LOW_REPORT_0(0u,"Flushing the directory failed");
					}
					else
					{
						XDEBUG_LOW_REPORT_0(0u,"Finally dirsync is done");
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_0(0u,"The directory fd returned is 0");
				}
				closedir(dirPtr);
			}
			else
			{
				XDEBUG_LOW_REPORT_0(0u,"opendir failed");
			}
		}
	}
}

static int fsync_support = -1;

/*===========================================================================*/
/*The idea of this API is to check if kernel version is newer than 2.6.39.*/
PRVFUNC XBOOL checkTheKernlVersionAndSeeIfFsyncShouldbeUsed()
{
	XDEBUG_DEFINE_FUNC(checkTheKernlVersionAndSeeIfFsyncShouldbeUsed)

	struct utsname uName;
	XCHAR *releaseStr = NULL;
	XLONG numCompleted = 0;
	XLONG counter = 0;
	XLONG firstNum = -1;
	XLONG secondNum = -1;
	XLONG thirdNum = -1;
	XCHAR Num[32];
	static XBOOL shouldUseFsync = XTRUE;
	XBOOL Issupported= XFALSE;


	if ( fsync_support == -1 )
	{
		if ( -1 == firstNum )
	    {
			memset(Num,'\0',sizeof(Num));

			if( 0 == uname(&uName))
			{
				releaseStr = uName.release;
				while( *releaseStr != '\0' )
				{
					if( *releaseStr == '.')
					{
						if( 0 == numCompleted )
						{
							firstNum = atoi(Num);
						}
						else if( 1 == numCompleted )
						{
							secondNum = atoi(Num);
						}
						else if( 2 == numCompleted )
						{
							thirdNum = atoi(Num);
						}
						else
						{
							break;
						}
						counter = 0;
						numCompleted++;
						memset(Num,'\0',sizeof(Num));
					}
					else
					{
						Num[counter] = *releaseStr;
						counter++;
					}
					releaseStr++;
				}
			}
			else
			{
				/*Linux Kernel version acquisition has failed, by default use fsync*/
				Issupported = XTRUE;
			}

			if( numCompleted <= 2 )
			{
				thirdNum = atoi(Num);
			}
	    }
		else
		{
		   /*Do nothng*/
		}

		/*So now let's compare if the Kernel is newer than 2.6.39*/
		if( firstNum <= 2 )
		{
			if( secondNum < 6 )
			{
					Issupported = XTRUE;
			}
			else if( secondNum == 6 )
			{
				if( thirdNum <= 39 )
				{
					Issupported = XTRUE;
				}
				else
				{
					Issupported = XFALSE;
				}
			}
			else
			{
				Issupported = XFALSE;
			}
		}
		else
		{
			Issupported = XFALSE;
		}
		fsync_support = 0;
		shouldUseFsync = Issupported;
	}
	else
	{
		Issupported = shouldUseFsync;
	}
	return Issupported;
}

