/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"RaspDbUtl.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "raspDbUtl.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

unsigned long reverseUlongOrderOfBytes(unsigned long x);


/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS openRaspDb(DIR_PATH		dbName,
					   xtvfsFile	*pFileHandle)
{	
	META_STATUS			metaStatus;
	XTVFSSTATUS			fsStatus;
	XI64				fileLength64;
	xtvfsMode			accessMode;

	metaStatus = META_SUCCESS;
	accessMode = XFS_MODE_RD_ONLY;

	/*	If the file's already open, report an error and return.	*/
	if (*pFileHandle != NULL_XTVFS_FILE_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, 
					   "openRaspDb(%s, modes 0x%08x): File already open!",
					   dbName,
					   accessMode);
		metaStatus = META_FAIL_FILE_ALREADY_OPEN;
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&fileLength64, 0, 0);
		/*	Open the file, returning error status on failure	*/
		fsStatus = XTVFS_Open(dbName, accessMode, &fileLength64, pFileHandle);

		if (fsStatus != XTVFS_SUCCEED)
		{
			META_PRINT_3  (META_MESSAGE_FATAL, 
						   "openRaspDb(%s, modes 0x%08x): XTVFSSTATUS = 0x%08x!",
						   dbName,
						   accessMode,
						   fsStatus);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		else
		{
			META_PRINT_2(moduleDebug, 
						"openRaspDb(%s, modes 0x%08x): File opened.",
						dbName,
						accessMode);
		}
	}
	
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS closeRaspDb(DIR_PATH		dbName,
						xtvfsFile		*pFileHandle)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				fsStatus;

	metaStatus = META_SUCCESS;

	/*	If the file isn't open, report an error and return	*/
	if (*pFileHandle == NULL_XTVFS_FILE_HANDLE)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, 
					   "closeRaspDb(%s): File isn't open!",
					   dbName);
		metaStatus = META_FAIL_FILE_NOT_OPEN;
	}

	/*	The file is open, so try to close it.	*/
	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_Close(*pFileHandle);
		if (fsStatus == XTVFS_SUCCEED)
		{
			META_PRINT_1  (moduleDebug, 
						   "closeRaspDb(%s): File closed.",
						   dbName);
			metaStatus = META_SUCCESS;
		}
		else
		{
			META_PRINT_2  (META_MESSAGE_FATAL, 
					       "closeRaspDb(%s): XTVFSSTATUS = 0x%08x!",
						   dbName,
						   fsStatus);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
	}

	/*	Clear the file handle, whether or not we closed successfully.	*/
	*pFileHandle = NULL_XTVFS_FILE_HANDLE;

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS readEntryFromRaspDb(DIR_PATH			dbName,
								xtvfsFile			fileHandle,
								RASP_EVENT_FORMAT	*pRaspEvent)
{
	META_STATUS			metaStatus;
	XTVFSSTATUS			fsStatus;
	int					bytesRead;

	metaStatus = META_SUCCESS;

	/*	If the file isn't open, report an error and return	*/
	if (fileHandle == NULL_XTVFS_FILE_HANDLE)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, 
					  "readEntryFromRaspDb(%s): File isn't open!",
						dbName);
		metaStatus = META_FAIL_FILE_NOT_OPEN;
	}

	if (metaStatus == META_SUCCESS)
	{
		fsStatus = XTVFS_ReadEx(fileHandle, pRaspEvent, sizeof(RASP_EVENT_FORMAT), &bytesRead);

		if (	(fsStatus != XTVFS_SUCCEED)
			&&	(fsStatus != XTVFS_E_EOF)
			)
		{
			META_PRINT_2  (META_MESSAGE_FATAL, 
				"readEntryFromRaspDb: XTVFS_ReadEx from %s failed, XTVFSSTATUS = 0x%08x!",
				dbName,
				fsStatus);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}

		if (metaStatus == META_SUCCESS)
		{
			if (bytesRead < sizeof(RASP_EVENT_FORMAT))
			{
				META_PRINT_3  (META_MESSAGE_FATAL, 
					"readEntryFromRaspDb: only 0x%04x/0x%04x from %s!",
					bytesRead,
					sizeof(RASP_EVENT_FORMAT),
					dbName);
				metaStatus = META_FAIL_OUT_OF_FILE_RANGE;
			}
			else
			{
				pRaspEvent->picType = reverseUlongOrderOfBytes(pRaspEvent->picType);
				pRaspEvent->pid = reverseUlongOrderOfBytes(pRaspEvent->pid);
				pRaspEvent->packetNumHigh = reverseUlongOrderOfBytes(pRaspEvent->packetNumHigh);
				pRaspEvent->packetNumLow = reverseUlongOrderOfBytes(pRaspEvent->packetNumLow);
				pRaspEvent->ptsHigh = reverseUlongOrderOfBytes(pRaspEvent->ptsHigh);
				pRaspEvent->ptsLow = reverseUlongOrderOfBytes(pRaspEvent->ptsLow);
			}
		}
	}
	
	return(metaStatus);
}

/*===========================================================================*/
unsigned long reverseUlongOrderOfBytes(unsigned long x)
{
	char *tmp;
	char num[sizeof(unsigned long)];
	int i;
	int len;

	tmp = (char *)&x;
	len = sizeof(unsigned long);

	for(i=0; i<len; i++)
		num[i] = tmp[(len-1)-i];

	return *((unsigned long *)num);
}