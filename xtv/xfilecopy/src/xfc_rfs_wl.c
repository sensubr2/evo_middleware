/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Contains a wrapper to rFS component.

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
#include "xfc_rfs_wl.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XFC)

typedef int RFS_STATUS;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XFC_STATUS XfcRfsToXfcStatus(RFS_STATUS fs_stat);


/*****************************************************************************\
  \Functions
\*****************************************************************************/


PKGFUNC XFC_STATUS XFC_RFSCreateFolder(XUCHAR *rfs_folder)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSCreateFolder)
	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;
		
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_folder=%s", rfs_folder);
	
	fs_stat = RFS_MkDir(rfs_folder);
	
	if (fs_stat != RFS_STATUS_OK) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;
}

PKGFUNC XFC_STATUS XFC_RFSOpenFolder(XUCHAR *rfs_folder, FILE_OPEN_MODE mode, RFS_DIR *dirp)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSOpenFolder)

	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_folder=%s", rfs_folder);

	fs_stat = RFS_Opendir(rfs_folder, &dirp);

	if (fs_stat != RFS_STATUS_OK) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;

}

PKGFUNC XFC_STATUS XFC_RFSCloseFolder(RFS_DIR *dirp)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSCloseFolder)

	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;

	//XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_folder=%s", rfs_folder);

	fs_stat = RFS_Closedir(dirp);

	if (fs_stat != RFS_STATUS_OK) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;
}


PKGFUNC XFC_STATUS XFC_RFSGetFilesList(RFS_DIR *dirp, FILE_DATA *files_list, XI64 *total_size, int *file_count)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSGetFilesList)

	struct rfs_dirent entry;
	struct rfs_dirent *result = NULL;
	struct rfs_stat buf;
	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;

	//XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_folder=%s", rfs_folder);
	
	XI64SetLong(total_size, 0, 0);
	*file_count = 0;

	fs_stat =  RFS_Readdir_r(dirp, &entry, &result);
	XERR_OK_GO(fs_stat);
	while (result!=NULL) 
	{
		o_strcpy(files_list[*file_count].file_name, entry.d_name);

		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT,"start. file_name=%s", files_list[*file_count].file_name);
		
		fs_stat = RFS_Stat(files_list[*file_count].file_name, &buf);
		XERR_OK_GO(fs_stat);

		// set the file size
		XI64SetLong(&(files_list[*file_count].file_size), 0, buf.rfst_size);
		// update the total folder size
		XI64Add(total_size, total_size, &(files_list[*file_count].file_size));
		
		(*file_count)++;
		fs_stat =  RFS_Readdir_r(dirp, &entry, &result);
		XERR_OK_GO(fs_stat);
	}

	XDEBUG_EXIT_POINT;

	if (fs_stat != RFS_STATUS_OK) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;
	
}

PKGFUNC XFC_STATUS XFC_RFSOpenFile(XUCHAR *rfs_file, FILE_OPEN_MODE mode, rfsFile	*rfs_file_handle)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSOpenFile)

	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;
	int fs_mode;
	
	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_file=%s", rfs_file);

	switch(mode) {
	case XFC_CREATE:
		fs_mode = (RFS_O_RDWR | RFS_O_APPEND | RFS_O_CREAT | RFS_O_TRUNC);
		break;
	case XFC_READ:
		fs_mode = RFS_O_RDONLY;
		break;
	case XFC_WRITE:
		fs_mode = RFS_O_RDWR;
		break;
	default:
		XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_ERROR,"Illegal mode=%d", mode);
		break;
	}

	(*rfs_file_handle) = RFS_Open(rfs_file, fs_mode);
	
	if ((*rfs_file_handle) < 0) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;

}

PKGFUNC XFC_STATUS XFC_RFSCloseFile(rfsFile	rfs_file_handle)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSCloseFile)

	XFC_STATUS stat = XFC_STATUS_OK;
	RFS_STATUS fs_stat = RFS_STATUS_OK;

	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_file_handle=%d", rfs_file_handle);

	fs_stat = RFS_Close(rfs_file_handle);
	
	if (fs_stat != RFS_STATUS_OK) {
		stat = XfcRfsToXfcStatus(fs_stat);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;

}

PKGFUNC XFC_STATUS XFC_RFSReadBuffer(rfsFile rfs_file_handle, char *buf, int buf_size, int *bytes_read)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSReadBuffer)

	XFC_STATUS stat = XFC_STATUS_OK;

	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_file_handle=%d", rfs_file_handle);
	
	(*bytes_read) = RFS_Read(rfs_file_handle, buf, buf_size);
	
	if ((*bytes_read) < 0) {
		stat = XfcRfsToXfcStatus(*bytes_read);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;

}

PKGFUNC XFC_STATUS XFC_RFSWriteBuffer(rfsFile rfs_file_handle, char *buf, int buf_size, int *bytes_written)
{
	XDEBUG_DEFINE_FUNC(XFC_RFSWriteBuffer)

	XFC_STATUS stat = XFC_STATUS_OK;

	XDEBUG_LOW_REPORT_1(XDEBUG_LEVEL_LOW_REPORT,"start. rfs_file_handle=%d", rfs_file_handle);

	(*bytes_written) = RFS_Write(rfs_file_handle, buf, buf_size);

	if ((*bytes_written) < 0) {
		stat = XfcRfsToXfcStatus(*bytes_written);
	}
	else
		stat = XFC_STATUS_OK;
	
	return stat;
	
}

XFC_STATUS XfcRfsToXfcStatus(RFS_STATUS fs_stat)
{
	XDEBUG_DEFINE_FUNC(XfcRfsToXfcStatus)
	switch(fs_stat) {

	case RFS_STATUS_OK:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_LOW_REPORT,"Operation completed successfully on RFS");
		return XFC_STATUS_OK;
		
	case RFS_STATUS_ERR:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"Not enough kernel memory");
		return XFC_STATUS_XSB_ERROR;
		
	case RFS_STATUS_ERR_NOMEM:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"Not enough kernel memory");
		return XFC_STATUS_XSB_ERROR;
		
	case RFS_STATUS_ERR_NOTDIR:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"A component of the path prefix is not a directory");
		return XFC_STATUS_PARAM_ERROR;
		
	case RFS_STATUS_ERR_INTERNAL:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"Internal FS error");
		return XFC_STATUS_XSB_ERROR;
		
	case RFS_STATUS_ERR_BADF:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"The fd argument is not a valid file descriptor");
		return XFC_STATUS_PARAM_ERROR;
		
	case RFS_STATUS_ERR_EXIST:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"The file name already exists");
		return XFC_STATUS_FOLDER_EXISTS;
		
	case RFS_STATUS_ERR_NOENT:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"File I/O error. RFS_STATUS_ERR_NOENT");
		return XFC_STATUS_XSB_ERROR;
		
	case RFS_STATUS_ERR_ISDIR:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"File I/O error. RFS_STATUS_ERR_ISDIR");
		return XFC_STATUS_XSB_ERROR;
		
	case RFS_STATUS_ERR_NOTEMPTY:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"File I/O error. RFS_STATUS_ERR_NOTEMPTY");
		return XFC_STATUS_XSB_ERROR;
		
	default:
		XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_ERROR,"Uknown error.");
		return XFC_STATUS_XSB_ERROR;
	}
}
