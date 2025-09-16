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

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

/*****************************************************************************\
  \Variables
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("xdbg_fs_linux.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/
/*===========================================================================*/
XSTATUS         XDBG_FS_Open(char *filename, XDBG_FS_OPEN_MODE mode, XDBG_FS_HANDLE * handle)
{
	XSTATUS         status;
	char            linux_mode[4];
	XDEBUG_DEFINE_FUNC(XDBG_FS_Open)
		;

	memset(linux_mode, 0, sizeof (linux_mode));

	if (mode & XDBG_FS_OPEN_MODE_READ) {
		sprintf(linux_mode, "r");
	}
	if (mode & XDBG_FS_OPEN_MODE_WRITE) {
		sprintf(linux_mode, "w");
	}
	if (mode & XDBG_FS_OPEN_MODE_RDWR) {
		sprintf(linux_mode, "r+");
	}
	if (mode & XDBG_FS_OPEN_MODE_APPEND) {
		sprintf(linux_mode, "a+");
	}
	if (mode & XDBG_FS_OPEN_MODE_CREATE) {
		sprintf(linux_mode, "w+");									 /* This may cause problems, but hopefully not */
	}

	XDEBUG_HIGH_REPORT_2(0u, "About to open %s with mode %s", filename, linux_mode);
	*handle = (FILE *) fopen(filename, linux_mode);

	if (*handle != NULL) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Error opening file (errno = %d)!", errno);
		status = XSTATUS_ERROR;
	}

	return status;
}

XSTATUS XDBG_FS_Seek(XDBG_FS_HANDLE handle, XI64 * offset, XDBG_FS_SEEK_MODE mode, XI64 * new_offset)
{
	int             linux_status;
	XSTATUS         status;
	int             seek_mode;
	XULONG          low;
	XLONG           high;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Seek)
		;

	XI64GetLong(offset, &high, &low);

	if (high != 0) {
		XDEBUG_ASSERT_ZERO("Cannot seek beyond 4G in Linux mode!");
		return XSTATUS_ERROR;
	}

	if (mode == XDBG_FS_SEEK_MODE_SET) {
		seek_mode = SEEK_SET;
	} else if (mode == XDBG_FS_SEEK_MODE_CUR) {
		seek_mode = SEEK_CUR;
	} else if (mode == XDBG_FS_SEEK_MODE_END) {
		seek_mode = SEEK_END;
	} else {
		XDEBUG_ERROR_1(0u, "Invalid mode %d", (int) mode);
		return XSTATUS_ERROR;
	}

	XDEBUG_HIGH_REPORT_4(0u, "Seeking file 0x%X to 0x%X_0x%X from %d", (int) handle, 0, low, seek_mode);
	linux_status = fseek((FILE *) handle, seek_mode, low);
	high = 0;
	low = (XULONG) ftell((FILE *) handle);
	XI64SetLong(new_offset, high, low);

	if (linux_status == 0) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", linux_status);
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Close(XDBG_FS_HANDLE handle)
{
	int             linux_status;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Close)
		;

	XDEBUG_HIGH_REPORT_1(0u, "Closing file 0x%X", (int) handle);
	linux_status = fclose((FILE *) handle);

	if (linux_status == 0) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", linux_status);
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Delete(char *filename)
{
	int             linux_status;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Delete)
		;

	XDEBUG_HIGH_REPORT_1(0u, "Deleting file %s", filename);
	linux_status = remove(filename);

	if (linux_status == 0) {
		status = XSTATUS_OK;
	} else {
		XDEBUG_ERROR_1(0u, "Failed! Status was %d", linux_status);
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_CheckExist(char *filename, XBOOL * exists)
{
	struct stat     info;

	if (stat(filename, &info) == 0) {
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
	/* TBD: Not implemented! */
	XI64SetLong(disk_size, 20u, 0);								 /* Assume 80 GB HD */
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XDBG_FS_GetFileSize(char *filename, XI64 * file_size)
{
	int             linux_status;
	struct stat     info;
	XSTATUS         status;

	linux_status = stat(filename, &info);

	if (linux_status == 0) {
		status = XSTATUS_OK;
		XI64SetLong(file_size, 0u, (XULONG) info.st_size);
	} else {
		status = XSTATUS_ERROR;
		XI64SetLong(file_size, 0, 0u);
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Write(XDBG_FS_HANDLE handle, char *p, int bytes, int *bytes_written)
{
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Write)
		;

	XDEBUG_HIGH_REPORT_4(0u, "About to write to file 0x%X (0x%X (%d) bytes from 0x%X)", (int) handle, bytes, bytes, (XULONG) p);
	*bytes_written = (int) fwrite(p, 1, bytes, (FILE *) handle);

	if (*bytes_written > 0) {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Read(XDBG_FS_HANDLE handle, char *p, int bytes, int *bytes_read)
{
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(XDBG_FS_Read)
		;

	XDEBUG_HIGH_REPORT_4(0u, "About to read from file 0x%X (0x%X (%d) bytes to 0x%X)", (int) handle, bytes, bytes, (XULONG) p);
	*bytes_read = (int) fread(p, 1, bytes, (FILE *) handle);

	if (*bytes_read > 0) {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

/*===========================================================================*/
XSTATUS XDBG_FS_Flush(XDBG_FS_HANDLE handle)
{
	int             linux_status;
	XSTATUS         status;

	linux_status = fflush((FILE *) handle);

	if (linux_status == 0) {
		status = XSTATUS_OK;
	} else {
		status = XSTATUS_ERROR;
	}

	return status;
}

#endif											 /* !XDEBUG_STANDALONE || XDEBUG_STANDALONE_WITH_FS */
