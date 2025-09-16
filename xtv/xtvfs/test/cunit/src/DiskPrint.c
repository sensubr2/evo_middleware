/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: DiskPrint.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 1/05/04 12:35 $    $Modtime: 12/23/03 10:36 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xtvfsapi.h"

#include "fake_xdebug.h"
#include "fake_DiskPrint.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MEM_BUF_SIZE	(8 * 1024) /* memory buffer size for writing to memory or to disk */
#define BUF_DUMP_LIMIT	(2 * 1024) /* when the memory buffer is dumped to disk */

#define FILE_NAME_FORMAT	"XDBG_%d.log" /* sprintf format for log files names */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/



/* disk file details */
static int MaxLogFiles = 10;	/* max old log files to keep on a disk */

static char		LogDiskName[8]; /* current log disk name, e.g. "A:\", or an empty string */
static char		LogFileName[256]; /* current log file name */
static xtvfsFile	LogFile; /* log file handle */


/* messages cyclic memory buffer */
/* TODO - put the memory buffer in the memory section not initialized to 0 by
the C compiler so it can be printed after a crash */
static int		Head, Tail;
static char		MemBuf[MEM_BUF_SIZE];


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XDEBUG_STATUS CreateLogFileName(char * diskName, char * fileName);
static XDEBUG_STATUS FlushMemBuf(void);
static XDEBUG_STATUS PrintMemBuf(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_Init()
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_Init)

	XDEBUG_TRACE1_1("messages memory buffer size = %d", MEM_BUF_SIZE);

	/* check parameters range */


	/* clear memory buffers */
	Head = 0;
	Tail = 0;

	/* clear current output disk name */
	LogDiskName[0] = '\0';


#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT

	/* TBD - create a background task to dump log to the disk file */

#endif /*XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/


	return XDEBUG_OK;
}


/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_Shut(void)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_Shut)

	XDEBUG_TRACE1_0("");

	/* free resources */


	return XDEBUG_OK;
}


/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_SetOutputDisk(char * diskName)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_SetOutputDisk)

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
	XTVFSSTATUS		fsStat;
	xtvfsMode	fileMode;
#endif /*not XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/


	XDEBUG_TRACE1_1("diskName= %s", (diskName == NULL) ? "(none)" : diskName);

	if (LogDiskName[0] == '\0' && diskName == NULL) /* no change - no need to reopen the stream */
		return XDEBUG_OK;
	if (diskName != NULL && ! strcmp(LogDiskName, diskName)) /* no change - no need to reopen the stream */
		return XDEBUG_OK;


#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT

	if (LogDiskName[0] != '\0') /* we have a previous output file */
	{
		LogDiskName[0] = '\0'; /* prevent messages output while switching files */

		/* flush memory buffer */
		FlushMemBuf();

		/* close output file */
		fsStat = XTVFS_Close(LogFile);
		if(fsStat != XTVFS_SUCCEED)
			return fsStat;
	}

	if (diskName != NULL) /* we have a new ouput file */
	{
		/* open output file on the set disk */
		if (CreateLogFileName(diskName, LogFileName) != XDEBUG_OK)
			return XDEBUG_ERROR;

		fileMode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE;
		fsStat = XFS_Open(LogFileName, fileMode, NULL, & LogFile);
		if(fsStat != XTVFS_SUCCEED)
			return fsStat;

		/* save current drive name */
		strcpy(LogDiskName, diskName);
	}

#else /*not XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/

	if (diskName != NULL)
		return XDEBUG_ERROR;

#endif /*not XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/

	return XDEBUG_OK;
}


/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_OutputMsg(char * msg)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_OutputMsg)
	int msgLen;
	int bufSize;

	/* NOTE: do not XDEBUG_ASSERT here - if it fails it will cause a recursive call to itself forever */

	/* NOTE: for better performance this is not thread-safe - messages may be garbaged and overwritten from different tasks */

	msgLen = strlen(msg) + 1;  /* add 1 for the NULL terminator */

	if (msgLen >= MEM_BUF_SIZE) /* message too long */
		return XDEBUG_ERROR;

	/* TBD - check if there is space in memory buffer */
	if (Head >= Tail)
		bufSize = Head - Tail;
	else
		bufSize = (MEM_BUF_SIZE - Tail) + Head;

	/*** NOTE: currently we do not check if there is free space, but overwrite the old messages - new messages are more important
	if (bufSize + msgLen >= MEM_BUF_SIZE)
		return XDEBUG_ERROR_NO_SPACE;
	***/

	/* copy msg to memory */
	if (Head + msgLen >= MEM_BUF_SIZE) /* no space for the whole msg */
	{
		/* fill the memory buffer with nulls till its end to erase previous text */
		memset(& MemBuf[Head], '\0', MEM_BUF_SIZE - Head);

		Head = 0; /* wrap write position around buffer */
	}
	strcpy(& MemBuf[Head], msg);
	Head = Head + msgLen - 1; /* remove the last null char */


#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT

	/* dump messages to disk if we have an output file */
	if (LogDiskName[0] != '\0')
	{
		if (bufSize + msgLen > BUF_DUMP_LIMIT) /* if we have enough messages in the buffer */
		{
			FlushMemBuf();
		}
	}

#endif /*XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/

	return XDEBUG_OK;
}


/*===========================================================================*/
XDEBUG_STATUS DISKPRINT_DumpMemory(void)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_DumpMemory)

	/* NOTE: this function should NOT be called when print to memory OR to disk is enabled - or it can
	corrupt the printed memory */

	XDEBUG_TRACE1_1("                                XDEBUG MEMORY DUMP, memory size = %d", MEM_BUF_SIZE);

	PrintMemBuf();

	XDEBUG_TRACE1_0("                                XDEBUG MEMORY DUMP END");

	return XDEBUG_OK;
}


/*---------------------------------------------------------------------------*/
static XDEBUG_STATUS PrintMemBuf(void)
/*!<
  \Description: Print the memory buffer to the XDEBUG output stream
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_STATUS stat = XDEBUG_OK;
	char * temp;

	/* NOTE: we try to print ALL the memory, not only the part that was not flushed to a file - maybe
	the box crashed	during file flush and messages were lost there but they are still in memory. If the
	messages come out not in print order the user can sort them using their time stamps */

	/* print all the buf pieces that have non-null chars */
	MemBuf[MEM_BUF_SIZE - 1] = '\0'; /* make sure we have a null terminator - no matter what */
	temp = MemBuf;
	while (temp < & MemBuf[MEM_BUF_SIZE - 1])
	{
		if (*temp == '\0')
			temp ++;
		else
		{
			stat = XDEBUG_PrintText(temp);
			temp = strchr(temp, '\0') + 1;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
static XDEBUG_STATUS CreateLogFileName(char * diskName, char * fileName)
/*!<
  \Description:
  \Parameters:
      \- diskName :
      \- fileName :
  \Returns:
\*---------------------------------------------------------------------------*/
{

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT

	int i;
	int oldest;
    short date = -1;
    short time = -1;
	XTVFSSTATUS fsStat;
	XTVFSFileStatus info;

	/* copy the disk name prefix */
	strcpy(fileName, diskName);
	fileName[1] = ':'; /* make sure we have a : */
	fileName[2] = '\\'; /* make sure we have a \ */
	fileName[3] = '\0'; /* make sure we have a null terminator */

	/* search for the oldest log file */
	oldest = 0;
	for(i = 0; i < MaxLogFiles; i++)
	{

		sprintf(& fileName[3], FILE_NAME_FORMAT, i);
		fsStat = XTVFS_stat(fileName, & info);
		if(fsStat != XTVFS_SUCCEED) /* no file */
		{
			oldest = i;
			break;
		}

		/* file exists - check its date */
		if ( (date < 0 && time < 0) ||
			((info.st_atime.date < date) || ((info.st_atime.date == date) && (info.st_atime.time < time)) )) /* this file is older */
		{
			date = info.st_atime.date;
			time = info.st_atime.time;
			oldest = i;
		}
	}

	if(fsStat == XTVFS_E_INIT)
		return XDEBUG_ERROR;

	sprintf(& fileName[3], FILE_NAME_FORMAT, oldest);

#endif /*XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/

	return XDEBUG_OK;
}


/*---------------------------------------------------------------------------*/
static XDEBUG_STATUS FlushMemBuf(void)
/*!<
  \Description: flush the memory buffer to the log file
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	int tempHead;
	XDEBUG_STATUS stat = XDEBUG_OK;

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT

	XTVFSSTATUS fsStat;

	/* NOTE: this function may be called from a separate task */

	/* dump messages to log file */
	tempHead = Head; /* copy head - to make it a little more thread-safe if other threads change it */
	if (tempHead >= Tail)
	{
		fsStat = XTVFS_Write(LogFile, & MemBuf[Tail], tempHead - Tail, 0);
	}
	else
	{
		/* write in two blocks */
		fsStat = XTVFS_Write(LogFile, & MemBuf[Tail], MEM_BUF_SIZE - Tail, 0);
		if(fsStat == XTVFS_SUCCEED)
			fsStat = XTVFS_Write(LogFile, & MemBuf[0], tempHead, 0);
	}

	if (fsStat != XTVFS_SUCCEED)
		return fsStat;	/* if write failed there is nothing to do */

	/* advance tail only if write succeeded - if write failed leave messages in the memory buffer */
	Tail = tempHead;

#endif /*XDEBUG_CONFIG_SUPPORT_DISK_PRINT*/

	return stat;
}
