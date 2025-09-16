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
#ifdef WIN32
#include "../test/cunit/inc/ara_stubs.h"
#else
#include "xtvfs_2_ara_api.h"
#endif
#include "xtvtypes_new_xi64.h"
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include "sam.h"
#include "sam_2_ara.h"



/*****************************************************************************\
\Definitions
\*****************************************************************************/


XDEBUG_DEFINE_FILE("sam_2_ara.c",SAM)

/*****************************************************************************\
\Constants
\*****************************************************************************/
#if 0
PRVFUNC XLONG AraToSamStatus( XLONG araStatus);
#endif /* 0 */


/*****************************************************************************\
\C Function Bodies
\*****************************************************************************/


PUBFUNC XLONG AraToSamStatus( XLONG araStatus)
{
	switch(araStatus)
	{
		case ARA_ACCESS_FORBIDDEN: 
			return SAM_ACCESS_FORBIDDEN;
		case ARA_SERVER_BUSY: 
		        return SAM_MAX_SESSION_REACHED;
		case ARA_SERVER_NOT_AVAILABLE: 
			return SAM_SERVER_NOT_AVAILAVBLE;
		
		case ARA_NETWORK_DOWN: 
			return SAM_IP_NETWORK_DOWN;
		case ARA_REQUEST_TIMEOUT: 
			return  SAM_IP_REQUEST_TIMEOUT;
		case ARA_CONNECT_REQ_FAILED: 
			return SAM_IP_CONNECT_REQ_FAILED;
		default: 
							return araStatus;
	}
}
/*TODO:Need to modify the mode as a common one*/
PUBFUNC XLONG SamArafsOpen(XCHAR *path, XLONG flags,XI64 *pfilesize, XLONG* fileHandle )
{
	XDEBUG_DEFINE_FUNC(SamArafsOpen)

 	XLONG return_status = SAM_OK;

	XDEBUG_LOW_REPORT_2(0u,"path = %s flag = %d ",path,flags);
	
	return_status  = ARAC_Open (path,flags,pfilesize,fileHandle );

	return AraToSamStatus(return_status);

}

PUBFUNC XLONG SamArafsClose(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(SamArafsClose)

	XLONG return_status;

	XDEBUG_LOW_REPORT_1(0u,"fd= %d ",fd);

	return_status  = ARAC_Close( fd );

	return AraToSamStatus(return_status);

}


PUBFUNC XLONG SamArafsWrite(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_write)
{
	XDEBUG_DEFINE_FUNC(SamArafsWrite)

	XLONG return_status;
	
	XDEBUG_LOW_REPORT_3(0u,"fd= %d Buff = %d Len = %d",fd,buffer,length_bytes);

	return_status = ARAC_Write( fd,buffer,length_bytes,bytes_write);

	return AraToSamStatus(return_status);
	
}

PUBFUNC XLONG SamArafsRead(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read)
{
	XDEBUG_DEFINE_FUNC(SamArafsRead)

	XLONG return_status;

	XDEBUG_LOW_REPORT_3(0u,"fd= %d Buff = %d Len = %d",fd,buffer,length_bytes);

	return_status = ARAC_Read( fd, buffer, length_bytes,bytes_read);

	return AraToSamStatus(return_status);

}
PUBFUNC XLONG SamArafsSeek(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset)
{
	XDEBUG_DEFINE_FUNC(SamArafsSeek)

	XLONG return_status;

	XDEBUG_LOW_REPORT_4(0u,"fd= %d Offset= %d Origin= %d NewOffset=%d",fd,offset,seek_mode,new_offset );

	return_status = ARAC_Seek( fd, offset,seek_mode, new_offset);
	
	return AraToSamStatus(return_status);

}

PUBFUNC XLONG SamArafsRename(XCHAR *filename, XCHAR *newfile)
{
	XDEBUG_DEFINE_FUNC(SamArafsRename)

	XLONG return_status;

	XDEBUG_LOW_REPORT_2(0u,"FileName= %s NewFile= %s",filename,newfile );

	return_status = ARAC_Rename(filename,newfile);

	return AraToSamStatus(return_status);

}

PUBFUNC XLONG SamArafsDelete(XCHAR *filename)
{
	XDEBUG_DEFINE_FUNC(SamArafsDelete)

	XLONG return_status;

	XDEBUG_LOW_REPORT_1(0u,"fileName = %s",filename );

	return_status = ARAC_Delete( filename );
	
	return AraToSamStatus(return_status);
}


PUBFUNC XLONG SamArafsMkdir(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(SamArafsMkdir)

	XLONG return_status;
	
	XDEBUG_LOW_REPORT_1(0u,"Path = %s", path );

	return_status = ARAC_MkDir( path );

	return AraToSamStatus(return_status);
}

PUBFUNC XLONG SamArafsRmdir(XCHAR *path)
{
	XDEBUG_DEFINE_FUNC(SamArafsRmdir)

	XLONG return_status;

	XDEBUG_LOW_REPORT_1(0u,"Path = %s",path );

	return_status = ARAC_RmDir( path );

	return AraToSamStatus(return_status);
}

PUBFUNC XLONG SamArafsIsdir(  XCHAR * dir_path, XBOOL *is_dir)
{
	XDEBUG_DEFINE_FUNC(SamArafsIsdir)

	XLONG return_status;

	XDEBUG_LOW_REPORT_2(0u,"Path = %s b_dir = %d",dir_path,is_dir );

	return_status = ARAC_IsDir( dir_path,(XLONG *)is_dir);

	return AraToSamStatus(return_status);
}

PUBFUNC XLONG SamArafsGetSize(XLONG fd, XI64 *size)
{
	XDEBUG_DEFINE_FUNC(SamArafsGetSize)

	XLONG return_status;

	XDEBUG_LOW_REPORT_2(0u,"fd = %d size = %d",fd,size );

	return_status =	ARAC_GetSize(fd,size);

	return AraToSamStatus(return_status);

}

PUBFUNC XLONG SamArafsGetDirSize(XCHAR *DirectoryPath,XI64 *DirSize)
{
	XDEBUG_DEFINE_FUNC(SamArafsGetDirSize)

	XLONG return_status;

	XDEBUG_LOW_REPORT_2(0u,"DirPath = %s size = %d",DirectoryPath,DirSize );

	return_status =	ARAC_GetDirSize( DirectoryPath,DirSize);
	
	return AraToSamStatus(return_status);
}

PUBFUNC XLONG SamArafsSetOffset( XLONG OpenMode)
{
	XDEBUG_DEFINE_FUNC(SamArafsSetOffset)

	return SAM_NOT_SUPPORTED;
}

PUBFUNC XLONG SamArafsStat( XCHAR * path, SAMXTVFSFileStatus * fileStat)
{
	XDEBUG_DEFINE_FUNC(SamArafsStat)

	XLONG return_status;
	XTVFSFileStatus 	pinfo = {0};

	XDEBUG_LOW_REPORT_2(0u,"path = %s info = %d",path ,fileStat );

	return_status = ARAC_GetStat(path,&pinfo);

	if(!return_status )
	{
		fileStat->st_blksize = pinfo.st_blksize;
		fileStat->st_blocks = pinfo.st_blocks;
		fileStat->st_size = pinfo.st_size;
		fileStat->st_x_mtime.date = pinfo.st_x_mtime.date;
		fileStat->st_x_mtime.time = pinfo.st_x_mtime.time;
	}
	
	return AraToSamStatus(return_status);

}

PUBFUNC XLONG SamArafsNotSupported(void *arg,...)
{
	XDEBUG_DEFINE_FUNC(SamArafsNotSupported)

	XDEBUG_LOW_REPORT_0(0u,"Not supported in ARA");

	return SAM_NOT_SUPPORTED;

}
/*===========================================================================*/

