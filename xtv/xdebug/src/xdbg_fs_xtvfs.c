/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xdbg_fs.h"

#if !defined(XDEBUG_STANDALONE) || defined(XDEBUG_STANDALONE_WITH_FS)

#include "xtvfsapi.h"
#ifdef XTVSER_FEATURE_SAM
#include "sam.h"
#endif

#ifndef XDEBUG_STANDALONE
#include "x37_xdevman.h"
#endif

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

/*****************************************************************************\
  \Variables
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("xdbg_fs_xtvfs.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif

#ifndef XDEBUG_STANDALONE
char            XDEBUG_CONFIG_FS_ROOT[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] = "";
#else
char            XDEBUG_CONFIG_FS_ROOT[3] = "A:";
#endif

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/
/*===========================================================================*/
XSTATUS         XDBG_FS_Open(char *filename, XDBG_FS_OPEN_MODE mode, XDBG_FS_HANDLE * handle)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
	XSTATUS         status;
	int             xtvfs_mode = 0;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Open)
		;

	/*lint -save -e960 *//*XTVFS Macros are signed */
	if (mode & XDBG_FS_OPEN_MODE_CREATE) {
		xtvfs_mode |= SAM_MODE_CREATE;
	}
	if (mode & XDBG_FS_OPEN_MODE_RDWR) {
		xtvfs_mode |= SAM_MODE_RDWR;
	}
	if (mode & XDBG_FS_OPEN_MODE_READ) {
		xtvfs_mode |= SAM_MODE_READ;
	}
	if (mode & XDBG_FS_OPEN_MODE_WRITE) {
		xtvfs_mode |= SAM_MODE_WRITE;
	}
	if (mode & XDBG_FS_OPEN_MODE_APPEND) {
		xtvfs_mode |= SAM_MODE_APPEND;
	}

	XDEBUG_HIGH_REPORT_3(0u, "About to open %s with mode 0x%X (%d)", filename, xtvfs_mode, xtvfs_mode);
	samstatus = SAM_Open(XDEBUG_SAM_CLIENT_ID,filename, xtvfs_mode, NULL,(samFileHandle *)(void *) handle);
	/*lint -restore */

	if (samstatus == SAM_OK) {
#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_2(0u, "Handle is 0x%X (%d)", (const char *) (samFileHandle *) * handle, (const char *) (samFileHandle *) * handle);
#else
	XDEBUG_HIGH_REPORT_2(0u, "Handle is 0x%X (%d)", (int) (samFileHandle *) * handle, (int) (samFileHandle *) * handle);
#endif
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Error opening file status = 0x%X)!", samstatus);
		status = XSTATUS_ERROR;
	}
#else
	XTVFSSTATUS     xtvfsstatus;
	XSTATUS         status;
	int             xtvfs_mode = 0;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Open)
		;

	/*lint -save -e960 *//*XTVFS Macros are signed */
	if (mode & XDBG_FS_OPEN_MODE_CREATE) {
		xtvfs_mode |= XFS_MODE_CREATE;
	}
	if (mode & XDBG_FS_OPEN_MODE_RDWR) {
		xtvfs_mode |= XFS_MODE_RDWR;
	}
	if (mode & XDBG_FS_OPEN_MODE_READ) {
		xtvfs_mode |= XFS_MODE_READ;
	}
	if (mode & XDBG_FS_OPEN_MODE_WRITE) {
		xtvfs_mode |= XFS_MODE_WRITE;
	}
	if (mode & XDBG_FS_OPEN_MODE_APPEND) {
		xtvfs_mode |= XFS_MODE_APPEND;
	}

	XDEBUG_HIGH_REPORT_3(0u, "About to open %s with mode 0x%X (%d)", filename, xtvfs_mode, xtvfs_mode);
	xtvfsstatus = XFS_Open(filename, xtvfs_mode, NULL, (xtvfsFile *) (void *) handle);
	/*lint -restore */

	if (xtvfsstatus == XTVFS_SUCCEED) {
		XDEBUG_HIGH_REPORT_2(0u, "Handle is 0x%X (%d)", (int) (xtvfsFile *) * handle, (int) (xtvfsFile *) * handle);
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Error opening file status = 0x%X)!", xtvfsstatus);
		status = XSTATUS_ERROR;
	}
#endif

	return status;
}

XSTATUS XDBG_FS_Seek(XDBG_FS_HANDLE handle, XI64 * offset, XDBG_FS_SEEK_MODE mode, XI64 * new_offset)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      sam_status;
	XSTATUS         status;
	SAM_SEEK_MODE   sam_mode;
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	XULONG          low;
	XLONG           high;
#endif
	XDEBUG_DEFINE_FUNC(XDBG_FS_Seek)
		;

	if (mode == XDBG_FS_SEEK_MODE_SET) {
		sam_mode = SAM_SEEK_MODE_SET;
	} else if (mode == XDBG_FS_SEEK_MODE_CUR) {
		sam_mode = SAM_SEEK_MODE_CUR;
	} else if (mode == XDBG_FS_SEEK_MODE_END) {
		sam_mode = SAM_SEEK_MODE_END;
	} else {
		XDEBUG_ERROR_1(0u, "Invalid mode %d", (int) mode);
		return XSTATUS_ERROR;
	}

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	XI64GetLong(offset, &high, &low);
#endif

#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_4(0u, "Seeking file 0x%X to 0x%lX_0x%lX from %d", (const char *) handle, high, low, sam_mode);
	sam_status  = SAM_Seek(XDEBUG_SAM_CLIENT_ID,(XLONG) handle, offset, sam_mode,new_offset);
#else
	XDEBUG_HIGH_REPORT_4(0u, "Seeking file 0x%X to 0x%lX_0x%lX from %d", (int) handle, high, low, sam_mode);
	sam_status  = SAM_Seek(XDEBUG_SAM_CLIENT_ID,(samFileHandle) handle, offset, sam_mode,new_offset);
#endif

	if (sam_status == SAM_OK) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", sam_status);
		status = XSTATUS_ERROR;
	}
#else
	XTVFSSTATUS     xtvfsstatus;
	XSTATUS         status;
	XFS_SEEK_MODE   xtvfs_mode;
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	XULONG          low;
	XLONG           high;
#endif
	XDEBUG_DEFINE_FUNC(XDBG_FS_Seek)
		;

	if (mode == XDBG_FS_SEEK_MODE_SET) {
		xtvfs_mode = XFS_SEEK_MODE_SET;
	} else if (mode == XDBG_FS_SEEK_MODE_CUR) {
		xtvfs_mode = XFS_SEEK_MODE_CUR;
	} else if (mode == XDBG_FS_SEEK_MODE_END) {
		xtvfs_mode = XFS_SEEK_MODE_END;
	} else {
		XDEBUG_ERROR_1(0u, "Invalid mode %d", (int) mode);
		return XSTATUS_ERROR;
	}

#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	XI64GetLong(offset, &high, &low);
#endif

#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_4(0u, "Seeking file 0x%X to 0x%lX_0x%lX from %d", (const char *) handle, high, low, xtvfs_mode);
#else
	XDEBUG_HIGH_REPORT_4(0u, "Seeking file 0x%X to 0x%lX_0x%lX from %d", (int) handle, high, low, xtvfs_mode);
#endif
	xtvfsstatus = XTVFS_Seek((xtvfsFile) handle, offset, xtvfs_mode, new_offset);

	if (xtvfsstatus == XTVFS_SUCCEED) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", xtvfsstatus);
		status = XSTATUS_ERROR;
	}
#endif

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Close(XDBG_FS_HANDLE handle)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Close)
		;

#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_1(0u, "Closing file 0x%X", (const char *) handle);
	samstatus = SAM_Close(XDEBUG_SAM_CLIENT_ID,(XLONG) handle);
#else
	XDEBUG_HIGH_REPORT_1(0u, "Closing file 0x%X", (int) handle);
	samstatus = SAM_Close(XDEBUG_SAM_CLIENT_ID,(samFileHandle) handle);
#endif

	if (samstatus == SAM_OK) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", samstatus);
		status = XSTATUS_ERROR;
	}
#else
	XTVFSSTATUS     xtvfsstatus;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Close)
		;

	XDEBUG_HIGH_REPORT_1(0u, "Closing file 0x%X", (int) handle);
	xtvfsstatus = XTVFS_Close((xtvfsFile) handle);

	if (xtvfsstatus == XTVFS_SUCCEED) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", xtvfsstatus);
		status = XSTATUS_ERROR;
	}
#endif

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Delete(char *filename)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Delete)
		;

	XDEBUG_HIGH_REPORT_1(0u, "Deleting file %s", filename);
	samstatus = SAM_Delete(XDEBUG_SAM_CLIENT_ID, filename);

	if (samstatus == SAM_OK) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", samstatus);
		status = XSTATUS_ERROR;
	}
#else
	XTVFSSTATUS     xtvfsstatus;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Delete)
		;

	XDEBUG_HIGH_REPORT_1(0u, "Deleting file %s", filename);
	xtvfsstatus = XTVFS_Delete(filename);

	if (xtvfsstatus == XTVFS_SUCCEED) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", xtvfsstatus);
		status = XSTATUS_ERROR;
	}
#endif

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_CheckExist(char *filename, XBOOL * exists)
{
#ifdef XTVSER_FEATURE_SAM
        SAMXTVFSFileStatus  info;
    
	if (SAM_Stat(XDEBUG_SAM_CLIENT_ID,filename, &info) == SAM_OK)
#else
	XTVFSFileStatus info;

	if (XTVFS_stat(filename, &info) == XTVFS_SUCCEED) 
#endif
        {
		*exists = XTRUE;
	} else {
		*exists = XFALSE;
	}

	/* We don't need this value */
	(void) info;

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XDBG_FS_GetTotalSpace(const char *path, XI64 * disk_size)
{
	XTVFSSTATUS     xtvfsstatus;
	XSTATUS         status;
	XTVFSSpaceInfo  disk_info;
	char            disk_name[3];

	strncpy(disk_name, path, sizeof (disk_name));

#ifdef XTVSER_FEATURE_SAM

    xtvfsstatus = SAM_DiskFreeSpace(XDEBUG_SAM_CLIENT_ID,disk_name,&disk_info);
#else
	xtvfsstatus = XTVFS_DiskFreeSpace(disk_name, &disk_info);
#endif

	if (xtvfsstatus == XTVFS_SUCCEED) {
		status = XSTATUS_OK;
		XI64Set(disk_size, &disk_info.disktotalspace);
	} else {
		status = XSTATUS_ERROR;
		XI64SetLong(disk_size, 0, 0u);
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_GetFileSize(char *filename, XI64 * file_size)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
	SAMXTVFSFileStatus info;
#else
	XTVFSSTATUS     xtvfsstatus;
	XTVFSFileStatus info;
#endif
	XSTATUS         status;

#ifdef XTVSER_FEATURE_SAM
       samstatus = SAM_Stat( XDEBUG_SAM_CLIENT_ID, filename, &info);

	if (samstatus == SAM_OK)
#else
	xtvfsstatus = XTVFS_stat(filename, &info);

	if (xtvfsstatus == XTVFS_SUCCEED) 
#endif
        {
		status = XSTATUS_OK;
		XI64Set(file_size, &info.st_size);
	} else {
		status = XSTATUS_ERROR;
		XI64SetLong(file_size, 0, 0u);
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Write(XDBG_FS_HANDLE handle, char *p, int bytes, int *bytes_written)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
#else
	XTVFSSTATUS     xtvfsstatus;
#endif
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Write)
		;
#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_4(0u, "About to write to file 0x%X (0x%X (%d) bytes from 0x%lX)", (const char *) handle, bytes, bytes, (XULONG) p);
#else
	XDEBUG_HIGH_REPORT_4(0u, "About to write to file 0x%X (0x%X (%d) bytes from 0x%lX)", (int) handle, bytes, bytes, (XULONG) p);
#endif
#ifdef XTVSER_FEATURE_SAM
#ifdef ENABLE_LP64_SUPPORT
        samstatus = SAM_Write(XDEBUG_SAM_CLIENT_ID,(XLONG)handle, p, bytes,bytes_written);
#else
        samstatus = SAM_Write(XDEBUG_SAM_CLIENT_ID,(samFileHandle)handle, p, bytes,bytes_written);
#endif
        if (samstatus == SAM_OK)
#else
	xtvfsstatus = XTVFS_WriteEx((xtvfsFile) handle, p, bytes, bytes_written);

	if (xtvfsstatus == XTVFS_SUCCEED) 
#endif
        {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Read(XDBG_FS_HANDLE handle, char *p, int bytes, int *bytes_read)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
#else
	XTVFSSTATUS     xtvfsstatus;
#endif
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Read)
		;
#ifdef XTVSER_FEATURE_SAM
#ifdef ENABLE_LP64_SUPPORT
        samstatus = SAM_Read(XDEBUG_SAM_CLIENT_ID,(XLONG)handle, p, bytes, bytes_read);
#else
        samstatus = SAM_Read(XDEBUG_SAM_CLIENT_ID,(samFileHandle)handle, p, bytes, bytes_read);
#endif
#else
	xtvfsstatus = XTVFS_ReadEx((xtvfsFile) handle, p, bytes, bytes_read);
#endif
#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_HIGH_REPORT_4(0u, "About to read from file 0x%X (0x%X (%d) bytes two 0x%lX)", (const char *) handle, bytes, bytes, (XULONG) p);
#else
	XDEBUG_HIGH_REPORT_4(0u, "About to read from file 0x%X (0x%X (%d) bytes two 0x%lX)", (int) handle, bytes, bytes, (XULONG) p);
#endif
#ifdef XTVSER_FEATURE_SAM
        if (samstatus == SAM_OK)
#else
	if (xtvfsstatus == XTVFS_SUCCEED)
#endif
        {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Flush(XDBG_FS_HANDLE handle)
{
#ifdef XTVSER_FEATURE_SAM
        SAM_STATUS      samstatus;
#else
	XTVFSSTATUS     xtvfsstatus;
#endif
	XSTATUS         status;

#ifdef XTVSER_FEATURE_SAM
#ifdef ENABLE_LP64_SUPPORT
        samstatus = SAM_Flush( XDEBUG_SAM_CLIENT_ID,(XLONG)handle);
#else
        samstatus = SAM_Flush( XDEBUG_SAM_CLIENT_ID,(samFileHandle)handle);
#endif
#else
	xtvfsstatus = XTVFS_Flush((xtvfsFile) handle);
#endif

#ifdef XTVSER_FEATURE_SAM
        if (samstatus == SAM_OK)
#else
	if (xtvfsstatus == XTVFS_SUCCEED) 
#endif
        {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

#else
char            XDEBUG_CONFIG_FS_ROOT[3] = "A:";
#endif											 /* !XDEBUG_STANDALONE || XDEBUG_STANDALONE_WITH_FS */
