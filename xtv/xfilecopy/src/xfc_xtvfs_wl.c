/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L
  
	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.
	
	  ===========================================================================
	  \Purpose: Contains a wrapper to XTVFS component.
	  
		===========================================================================
		VSS file:    $Workfile: $    $Revision: $
		VSS last change:    $Author: $    $Date: $    $Modtime: $
		
\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "xdebug_ng.h"
#include "fsm.h"
#include "xfc_fsm.h"
#include "xfc_api.h"
#include "xfc_common.h"
#include "xporting.h"
#include "xfc_version.h"
#include "xfc_xtvfs_wl.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XFC)

/*****************************************************************************\
\Variables
\*****************************************************************************/

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
\Functions
\*****************************************************************************/


PKGFUNC XFC_STATUS XFC_XTVFSCreateFolder(XUCHAR *xtvfs_folder)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSCreateFolder)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_folder=%s", xtvfs_folder);
	
	fs_stat = XTVFS_MkDir(xtvfs_folder);

	switch(fs_stat) {
	case XTVFS_SUCCEED:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"Folder created successfully on XTVFS. xtvfs_folder=%s", xtvfs_folder);
		stat = XFC_STATUS_OK;
		break;
	case XTVFS_ERROR:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Folder creation on XTVFS failed!. xtvfs_folder=%s", xtvfs_folder);
		stat = XFC_STATUS_FOLDER_ERROR;
		break;
	case XTVFS_E_NOENT:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"The file is not found or the path for the file is not found. xtvfs_folder=%s", xtvfs_folder);
		stat = XFC_STATUS_FOLDER_ERROR;
		break;
	case XTVFS_E_EXIST:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"The filename given already exists. xtvfs_folder=%s", xtvfs_folder);
		stat = XFC_STATUS_FOLDER_EXISTS;
		break;
	case XTVFS_E_NOSPC:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"File I/O error. xtvfs_folder=%s", xtvfs_folder);
		stat = XFC_STATUS_FOLDER_ERROR;
		break;
	default:
		break;
	}

	return stat;
	
}

/*PKGFUNC XFC_STATUS XFC_XTVFSOpenFolder(XUCHAR *xtvfs_folder, FILE_OPEN_MODE mode)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSOpenFolder)
		
		XFC_STATUS stat = XFC_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_folder=%s", xtvfs_folder);
	
	return stat;
	
}*/

/*PKGFUNC XFC_STATUS XFC_XTVFSCloseFolder(XUCHAR *xtvfs_folder)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSCloseFolder)
		
		XFC_STATUS stat = XFC_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_folder=%s", xtvfs_folder);
	
	return stat;
}*/

PKGFUNC XFC_STATUS XFC_XTVFSGetFilesList(XUCHAR *xtvfs_folder, FILE_DATA *files_list, XI64 *total_size, int *file_count)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSGetFilesList)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	xtvfsStatusObject statobj;
	char pSearchCondition[XFC_MAX_FILE_NAME + 2];
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_folder=%s", xtvfs_folder);

	XI64SetLong(total_size, 0, 0);
	sprintf(pSearchCondition,"%s\\*",xtvfs_folder);

	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"search condition=%s", pSearchCondition);

	fs_stat = XTVFS_GFirst(&statobj,pSearchCondition);
	if (fs_stat != XTVFS_SUCCEED) {
		XTVFS_GDone(&statobj);
	}
	XERR_OK_GO(fs_stat);
	do {
		// fill the data into the fileslist
		// count total data size
		o_strcpy(files_list[*file_count].file_name, statobj.filename);
		files_list[*file_count].file_size = statobj.fsize;
		XI64Add(total_size, total_size, &(statobj.fsize));
		(*file_count)++;

	} while (XTVFS_GNext(&statobj) == XTVFS_SUCCEED);

	XTVFS_GDone(&statobj);

	XDEBUG_EXIT_POINT;

	return stat;
	
}

PKGFUNC XFC_STATUS XFC_XTVFSOpenFile(XUCHAR *xtvfs_file, FILE_OPEN_MODE mode, xtvfsFile	*xtvfs_file_handle)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSOpenFile)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	xtvfsMode	fs_mode;
	XI64 pfilesize;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_file=%s", xtvfs_file);
	
	XI64SetLong(&pfilesize, 0, 0);

	switch(mode) {
	case XFC_CREATE:
		fs_mode = (XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE);
		break;
	case XFC_READ:
		fs_mode = XFS_MODE_RD_ONLY;
		break;
	case XFC_WRITE:
		fs_mode = XFS_MODE_RDWR;
		break;
	default:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal mode=%d", mode);
		break;
	}

	fs_stat = XTVFS_Open(xtvfs_file, fs_mode, &pfilesize, xtvfs_file_handle);

	switch(fs_stat){
	case XTVFS_SUCCEED:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"File opened successfully on XTVFS. xtvfs_file=%s", xtvfs_file);
		stat = XFC_STATUS_OK;
		break;
	case XTVFS_ERROR:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Operation failed!. xtvfs_file=%s", xtvfs_file);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	case XTVFS_E_NOENT:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"File is not found or the path to file is not found. xtvfs_file=%s", xtvfs_file);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	case XTVFS_E_SHARE:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Sharing error. Already open exclusively, or attempting to open exclusively a file is already open. xtvfs_file=%s", xtvfs_file);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	case XTVFS_E_NOSPC:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"- File I/O error, possibly because the disk is full. xtvfs_file=%s", xtvfs_file);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	default:
		break;
	}

	return stat;

}

PKGFUNC XFC_STATUS XFC_XTVFSCloseFile(xtvfsFile	xtvfs_file_handle)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSCloseFile)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_file_handle=%d", xtvfs_file_handle);
	
	fs_stat = XTVFS_Close(xtvfs_file_handle);

	switch(fs_stat){
	case XTVFS_SUCCEED:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"File closed successfully on XTVFS. xtvfs_file_handle=%d", xtvfs_file_handle);
		stat = XFC_STATUS_OK;
		break;
	case XTVFS_E_HANDLE:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Invalid file handle. xtvfs_file_handle=%d", xtvfs_file_handle);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	case XTVFS_E_NOSPC:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"File I/O error. xtvfs_file_handle=%d", xtvfs_file_handle);
		stat = XFC_STATUS_XFS_ERROR;
		break;
	default:
		break;
	}
	return stat;

}

PKGFUNC XFC_STATUS XFC_XTVFSReadBuffer(xtvfsFile xtvfs_file_handle, char *buf, int buf_size, int *bytes_read)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSReadBuffer)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_file_handle=%s", xtvfs_file_handle);
	
	(*bytes_read) = XTVFS_Read(xtvfs_file_handle, buf, buf_size);

	if((*bytes_read) < 0)
	{
		fs_stat = XTVFS_GetLastError();
		switch(fs_stat)
		{
		case XTVFS_SUCCEED:
			stat = XFC_STATUS_OK;
			break;
		case XTVFS_E_HANDLE:
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Invalid file. xtvfs_file_handle=%d", xtvfs_file_handle);
			stat = XFC_STATUS_XFS_ERROR;
			break;
		case XTVFS_E_NOSPC:
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"- File I/O error. xtvfs_file_handle=%d", xtvfs_file_handle);
			stat = XFC_STATUS_XFS_ERROR;
			break;
		default:
			break;
		}
	}

	return stat;
}

PKGFUNC XFC_STATUS XFC_XTVFSWriteBuffer(xtvfsFile xtvfs_file_handle, char *buf, int buf_size, int *bytes_written)
{
	XDEBUG_DEFINE_FUNC(XFC_XTVFSWriteBuffer)
		
	XFC_STATUS stat = XFC_STATUS_OK;
	XTVFSSTATUS fs_stat = XTVFS_SUCCEED;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. xtvfs_file_handle=%s", xtvfs_file_handle);
	(*bytes_written) = XTVFS_Write(xtvfs_file_handle, buf, buf_size, -1);

	if((*bytes_written) < 0)
	{
		fs_stat = XTVFS_GetLastError();
		switch(fs_stat)
		{
		case XTVFS_SUCCEED:
			stat = XFC_STATUS_OK;
			break;
		case XTVFS_E_HANDLE:
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Invalid file. xtvfs_file_handle=%d", xtvfs_file_handle);
			stat = XFC_STATUS_XFS_ERROR;
			break;
		case XTVFS_E_NOSPC:
			XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"- File I/O error. xtvfs_file_handle=%d", xtvfs_file_handle);
			stat = XFC_STATUS_XFS_ERROR;
			break;
		default:
			break;
		}
	}
	
	return stat;
}

