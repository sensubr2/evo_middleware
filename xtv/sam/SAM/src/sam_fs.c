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
#include "xdebug_ng.h"
#include "xtvfsapi.h"
#include "sam_fs.h"
#include "sam_task.h"
#include "sam.h"
#include <string.h>
#include <fcntl.h>
#include <stdio.h>

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("sam_fs.c",SAM)

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*=========================================================================*/
XLONG SamXtvfsOpen(XCHAR *path, XLONG flags,XI64 *filesize, XLONG* fileHandle )
{
	XDEBUG_DEFINE_FUNC(SamXtvfsOpen)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_1(0u,"path = %s ",path);


	return XFS_Open((char*)path,flags,filesize,(xtvfsFile*)fileHandle );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif

}
/*=========================================================================*/

XLONG SamXtvfsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsStat)
#ifndef XTVSER_DISABLE_XTVFS
	XLONG 				status;
	XTVFSFileStatus 	pinfo;
	status = XTVFS_stat((char*)path, &pinfo);
	if(!status)
	{
		fileStat->st_blksize = pinfo.st_blksize;
		fileStat->st_blocks = pinfo.st_blocks;
		XI64Set(&fileStat->st_size,&pinfo.st_size);
		fileStat->st_x_mtime.date = pinfo.st_x_mtime.date;
		fileStat->st_x_mtime.time = pinfo.st_x_mtime.time;
	}
	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsDelete( XCHAR * path)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsDelete)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_1(0u,"path = %s ",path);
	return XTVFS_Delete((char*)path);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/
XLONG SamXtvfsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes, XLONG * bytes_written)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsWrite)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_WriteEx(fd, (char*)buffer,length_bytes,(int*)bytes_written);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*=========================================================================*/
XLONG SamXtvfsRead(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read)
{

	XDEBUG_DEFINE_FUNC(SamXtvfsRead)
#ifndef XTVSER_DISABLE_XTVFS
	XLONG status;
	XDEBUG_LOW_REPORT_3(0u,"SamXtvfsRead handle = %d length_bytes = %d , bytes_read_add = %d \n",fd,length_bytes, bytes_read);
	status = XTVFS_ReadEx(fd, (char*)buffer,length_bytes, (int*)bytes_read);
	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsRename ( XCHAR *old_name,  XCHAR * new_name)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsRename)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_2(0u,"OLD_NAME = %s NEW_NAME = %s",old_name, new_name);
	return XTVFS_Rename((char*)old_name,(char*)new_name);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif

}
/*=========================================================================*/

XLONG SamXtvfsMkdir( XCHAR * dir_path)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsMkdir)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_1(0u,"directory path = %s",dir_path);
	return XTVFS_MkDir((char*)dir_path);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsRmdir( XCHAR * dir_path)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsRmdir)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_1(0u,"directory path = %s",dir_path);
	return XTVFS_RmDir((char*)dir_path);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/
XLONG SamXtvfsIsdir(  XCHAR * dir_path, XBOOL *is_dir)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsIsdir)
#ifndef XTVSER_DISABLE_XTVFS
	XDEBUG_LOW_REPORT_1(0u,"directory path = %s",dir_path);
	return XFS_IsDir((char*)dir_path,(Nboolean*) is_dir);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsClose(XLONG fd )
{
	XDEBUG_DEFINE_FUNC(SamXtvfsClose)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_Close( fd );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsGetSize(XLONG sam_handle, XI64 * size)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGetSize)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_GetSize(sam_handle,size);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsSeek)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_Seek(fd,offset,seek_mode,new_offset);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsTruncate(XLONG sam_handle, XI64 * new_size)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsTruncate)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_SetMaxOffset(sam_handle,new_size);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*=========================================================================*/

XLONG SamXtvfsSetsize(XLONG fd, XI64 * new_size)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsSetsize)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_SetSize(fd,new_size);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*=========================================================================*/

XLONG SamXtvfsFileDivide(XLONG fd, XULONG size,XCHAR *filename)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsFileDivide)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_FileDivide(fd,size,(char*)filename );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*=========================================================================*/
XLONG SamXtvfsFileFlush(XLONG fd )
{
	XDEBUG_DEFINE_FUNC(SamXtvfsFileFlush)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_Flush( fd );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/

XLONG SamXtvfsGetDirSize( XCHAR * path, XI64 * dir_size)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGetDirSize)
#ifndef XTVSER_DISABLE_XTVFS
	return XTVFS_GetDirSize((char*)path, dir_size);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*=========================================================================*/
#if 0
XLONG SamXtvfsGetDirSize( XCHAR * path, XI64 * dir_size)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGetDirSize)
	char					buffer[80];
	XI64 					totalSize;
	XI64 					dirSize;
	XLONG 				   status;
	xtvfsStatusObject		statObj;
	XBOOL 				is_dir;

	strcpy ( buffer,(char*)path);
	strcat( buffer,"\\*");

	status = XTVFS_GFirst(&statObj,buffer);

	if(status != XTVFS_SUCCEED)
	{
		return status;
	}

	SamXtvfsIsdir( (XCHAR *)statObj.filename,&is_dir);

	if(!is_dir)
	{
		strcpy (buffer,statObj.filename);
		strcat(buffer,"\\*");
		status = SamXtvfsGetDirSize((XCHAR*)buffer,&dirSize);
		if(status != XTVFS_SUCCEED)
		{
			return status;
		}
	}
	else
	{
		XI64Add(&dirSize,&dirSize,&statObj.fsize);
	}

	while (XTVFS_SUCCEED == status) {

		/* Add the files size to the accumulate directory size DirSize */
		XI64Add(&totalSize,&totalSize,&dirSize);
		/* Get stats on the next file in the directory */
		status = XTVFS_GNext(&statObj);
		SamXtvfsIsdir((XCHAR*)statObj.filename,&is_dir);
		if(!is_dir)
		{
			strcpy (buffer,statObj.filename);
			strcat(buffer,"\\*");
			status = SamXtvfsGetDirSize((XCHAR*)buffer,&dirSize);
			if(status != XTVFS_SUCCEED)
			{
				return status;
			}
		}
		else
		{
			XI64Add(&dirSize,&dirSize,&statObj.fsize);
		}
	}
    /* Free resources used by XTVFS_GFirst amd XTVFS_GNext */
	status = XTVFS_GDone(&statObj);
	if (status)
	{
		XDEBUG_LOW_REPORT_0(0u,"failed");
	}
	XDEBUG_LOW_REPORT_1(0u,"DirSize=%s",XI64ToChar(&dirSize));
	return status;
}
#endif

XLONG SamXtvfsEnumerate(XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,XLONG context,XTVENUMCB pxtvenumcb )
{

	XDEBUG_DEFINE_FUNC(SamXtvfsEnumerate)
#ifndef XTVSER_DISABLE_XTVFS

	XTVFSSTATUS  status;

	status = XTVFS_EnumerateEx((char*)root_search, match_flags ,(char*) match_pattern,maxdepth, context,pxtvenumcb );

	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

XLONG SamXtvfsGetMinOffset(  XLONG fd, XI64*	pnumbytes)
{

	XDEBUG_DEFINE_FUNC(SamXtvfsGetMinOffset)
#ifndef XTVSER_DISABLE_XTVFS

	XTVFSSTATUS  status;

	status = XTVFS_GetMinOffset(fd, pnumbytes );

	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}


XLONG SamXtvfsGetDPtnSize( char *pPartPath,XTVFSSpaceInfo *diskInfo, XLONG* pAadditionalConstSize )
{

	XDEBUG_DEFINE_FUNC(SamXtvfsGetDPartitionSize)
#ifndef XTVSER_DISABLE_XTVFS
	XTVFSSTATUS  status;

	status = XTVFS_DiskDataFreeSpace(	pPartPath,
										diskInfo, /* total + free */
										(unsigned long*)pAadditionalConstSize
										);
	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

XLONG SamXtvfsGfirst( xtvfsStatusObject*	statobj,XCHAR *pattern )
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGfirst)
#ifndef XTVSER_DISABLE_XTVFS

	return XTVFS_GFirst(statobj, (char*)pattern);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

XLONG SamXtvfsGnext(xtvfsStatusObject*	statobj)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGnext)
#ifndef XTVSER_DISABLE_XTVFS

	return XTVFS_GNext(statobj );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}


XLONG SamXtvfsGdone(xtvfsStatusObject*	statobj)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGdone)
#ifndef XTVSER_DISABLE_XTVFS

	return XTVFS_GDone(statobj );
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}
/*===========================================================================*/
	PUBFUNC XLONG SamXtvfsDiskFreeSpace(char * pPartPath,XTVFSSpaceInfo * diskInfo)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsDiskFreeSpace)
#ifndef XTVSER_DISABLE_XTVFS

	return XTVFS_DiskFreeSpace(pPartPath,diskInfo);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*===========================================================================*/
	PUBFUNC XLONG SamXtvfsFreeContiguousBlocks(XLONG sam_handle,XI64 * pnumbytes,LBA * lba,XTVFSDMACB pdmacompletecb)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsFreeContiguousBlocks)
#ifndef XTVSER_DISABLE_XTVFS

	return XTVFS_GetFreeContiguousBlocks(sam_handle,pnumbytes,lba, pdmacompletecb);
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*===========================================================================*/


PUBFUNC XLONG SamXtvfsNotSupported(void *arg,...)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsNotSupported)
#ifndef XTVSER_DISABLE_XTVFS

	XDEBUG_LOW_REPORT_0(0u,"Not supported in XTVFS");

	return SAM_NOT_SUPPORTED;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif

}

/*===========================================================================*/

PUBFUNC XLONG SamXtvfsGetDirSizeRecursive( XCHAR *DirectoryPath,XI64 * DirSize)
{
	XDEBUG_DEFINE_FUNC(SamXtvfsGetDirSizeRecursive)
#ifndef XTVSER_DISABLE_XTVFS
	XTVFSSTATUS  status;

/*Need to remove the below comment once they moved to the latest filesystem*/
/*	status = XTVFS_GetDirSizeRecursive( ( char *)DirectoryPath,DirSize);*/

	if( status )
		XDEBUG_LOW_REPORT_1(0u,"SamXtvfsGetDirSizeRecursive failed %d",status );

	return status;
#else
    XDEBUG_ERROR_0(0u,"XTVFS not supported");
    return XTVFS_ERROR;
#endif
}

/*===========================================================================*/


