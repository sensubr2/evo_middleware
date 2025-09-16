/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
/* project include files */
#include "sam.h" 
#include "xtvfsapi.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*

*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC SAM_STATUS SAM_GetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * sam_size)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Open(_in_ XLONG client_id,_in_   XCHAR * samname,_in_  XLONG flags,_out_ XI64 * pfileSize, _out_ XLONG * sam_handle)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XFS_Open(samname,flags,pfileSize,sam_handle);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Close(_in_ XLONG client_id,_in_  XLONG  sam_handle)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_Close(sam_handle);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Read(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_out_ XLONG * bytes_read)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_ReadEx(sam_handle,readbuffer,length_bytes ,bytes_read);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Write(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer,_in_  XLONG length_bytes,_out_ XLONG * bytes_written)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_WriteEx(sam_handle,writebuffer,length_bytes ,bytes_written);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_Delete(samname);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Rename(_in_ XLONG client_id, _in_  XCHAR * old_samname, _in_ XCHAR * new_samname)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_Rename(old_samname,new_samname);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Flush(_in_ XLONG client_id,_in_ XLONG sam_handle)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_Flush(sam_handle);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Seek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_Seek(sam_handle, offset, seek_mode, new_offset);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_Stat(_in_ XLONG client_id, _in_  XCHAR * samName,_out_ SAMXTVFSFileStatus * fileStat)
{
	SAM_STATUS ret_status;
	XTVFSFileStatus 	pinfo;
	ret_status = SAM_OK;
	ret_status = XTVFS_stat(samName, &pinfo);
	if(!ret_status)
	{
		fileStat->st_blksize = pinfo.st_blksize;
		fileStat->st_blocks = pinfo.st_blocks;
		//fileStat->st_size = pinfo.st_size;
		XI64Set(&fileStat->st_size,&pinfo.st_size);
		fileStat->st_x_mtime.date = pinfo.st_x_mtime.date;
		fileStat->st_x_mtime.time = pinfo.st_x_mtime.time;		
	}
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_IsDir(_in_ XLONG client_id,_in_   XCHAR * directory_name,_out_  XBOOL * IsDir)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_IsDir( directory_name, IsDir);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_GetDirSize(_in_ XLONG client_id,_in_  XCHAR * directory_name, _out_ XI64 * dir_size)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_GetDirSize(directory_name, dir_size);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_RmDir(_in_ XLONG client_id,_in_   XCHAR * directory_name)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_RmDir(directory_name);
	return ret_status;
}
/*===========================================================================*/
PUBFUNC SAM_STATUS SAM_MkDir(_in_ XLONG client_id,_in_   XCHAR * directory_name)
{
	SAM_STATUS ret_status;
	ret_status = SAM_OK;
	ret_status = XTVFS_MkDir(directory_name);
	return ret_status;
}
/*===========================================================================*/


XLONG SAM_SetDevicePowerState(void)
{
	return SAM_OK;
}


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
