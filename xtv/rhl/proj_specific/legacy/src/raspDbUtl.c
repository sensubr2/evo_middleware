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
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif
/*
#include "CUnit.h"
#include "Automated.h"
*/
#include "ndstypes.h"
#include "meta_def.h"
/*#include "meta_utl.h"*/
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "raspDbUtl.h"
#include "rasp_com_int.h"
#include "rasp_hil.h"
#include "rsph_inc.h"

#ifndef META_NON_DEBUG
static RHI_NOTIFY_ID			moduleDebug = RHI_DEBUG_MSG;
#endif

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

unsigned long reverseUlongOrderOfBytes(unsigned long x);


/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS openRaspDb(DIR_PATH		dbName,
					   int	*pFileHandle)
{	
	META_STATUS			metaStatus;
	XI64				fileLength64;
	xtvfsMode			accessMode;

	metaStatus = META_SUCCESS;
	accessMode = XFS_MODE_RD_ONLY;

	/*	If the file's already open, report an error and return.	*/
	if (*pFileHandle != NULL_XTVFS_FILE_HANDLE)
	{
		sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
					   "openRaspDb(%s, modes 0x%08x): File already open!",
					   dbName,
					   accessMode);
		metaStatus = META_FAIL_FILE_SYSTEM;
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&fileLength64, 0, 0);
		/*	Open the file, returning error status on failure	*/
		/*fsStatus = XTVFS_Open(dbName, accessMode, &fileLength64, pFileHandle); */
		*pFileHandle = open(dbName, 0); 

		if (*pFileHandle < 0)
		{
			sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
						   "openRaspDb(%s): *pFileHandle = 0x%08x!",
						   dbName,
						   *pFileHandle);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		else
		{
			sendMsgHighLevel(moduleDebug, RASP_NULL_HANDLE,
						"openRaspDb(%s, modes 0x%08x): File opened.",
						dbName,
						accessMode);
		}
	}
	
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS closeRaspDb(DIR_PATH		dbName,
						int		*pFileHandle)
{
	META_STATUS				metaStatus;
	int					fsStatus;

	metaStatus = META_SUCCESS;

	/*	If the file isn't open, report an error and return	*/
	if (*pFileHandle < 0)
	{
		sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
					   "closeRaspDb(%s): File isn't open!",
					   dbName);
		metaStatus = META_FAIL_FILE_SYSTEM;
	}

	/*	The file is open, so try to close it.	*/
	if (metaStatus == META_SUCCESS)
	{
		fsStatus = close(*pFileHandle);
		if (fsStatus >= 0)
		{
			sendMsgHighLevel  (moduleDebug, RASP_NULL_HANDLE,
						   "closeRaspDb(%s): File closed.",
						   dbName);
			metaStatus = META_SUCCESS;
		}
		else
		{
			sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE, 
					       "closeRaspDb(%s): fsstatus = 0x%08x!",
						   dbName,
						   fsStatus);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
	}

	/*	Clear the file handle, whether or not we closed successfully.	*/
	*pFileHandle = -1;

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS readEntryFromRaspDb(DIR_PATH			dbName,
								int			fileHandle,
								RASP_EVENT_FORMAT	*pRaspEvent)
{
	META_STATUS			metaStatus;
	int					bytesRead;

	metaStatus = META_SUCCESS;

	/*	If the file isn't open, report an error and return	*/
	if (fileHandle < 0)
	{
		sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
					  "readEntryFromRaspDb(%s): File isn't open!",
						dbName);
		metaStatus = META_FAIL_FILE_SYSTEM;
	}

	if (metaStatus == META_SUCCESS)
	{
		bytesRead = read(fileHandle, (char *)pRaspEvent, sizeof(RASP_EVENT_FORMAT));
		if (bytesRead < 0)
		{
			sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
				"readEntryFromRaspDb: read from %s failed, bytesRead = %d",
				dbName,
				bytesRead);
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		if (bytesRead < sizeof(RASP_EVENT_FORMAT))
		{
			sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
				"readEntryFromRaspDb: got to EOF");
			metaStatus = META_FAIL_FILE_SYSTEM;
		}


		if (metaStatus == META_SUCCESS)
		{
			if (bytesRead < sizeof(RASP_EVENT_FORMAT))
			{
				sendMsgHighLevel  (RHI_FATAL_MSG, RASP_NULL_HANDLE,
					"readEntryFromRaspDb: only 0x%04x/0x%04x from %s!",
					bytesRead,
					sizeof(RASP_EVENT_FORMAT),
					dbName);
				metaStatus = META_FAIL_FILE_SYSTEM;
			}
			else
			{
				pRaspEvent->picType = reverseUlongOrderOfBytes(pRaspEvent->picType);
				pRaspEvent->pid = reverseUlongOrderOfBytes(pRaspEvent->pid);
				pRaspEvent->packetNumHigh = reverseUlongOrderOfBytes(pRaspEvent->packetNumHigh);
				pRaspEvent->packetNumLow = reverseUlongOrderOfBytes(pRaspEvent->packetNumLow);
				pRaspEvent->ptsHigh = reverseUlongOrderOfBytes(pRaspEvent->ptsHigh);
				pRaspEvent->ptsLow = reverseUlongOrderOfBytes(pRaspEvent->ptsLow);

				sendMsgHighLevel  (RHI_DEBUG_MSG, RASP_NULL_HANDLE,
					"readEntryFromRaspDb: picType=%#x, pid=%#x, pkt=%#x_%#x, pts=%#x_%#x",
					pRaspEvent->picType,
					pRaspEvent->pid,
					pRaspEvent->packetNumHigh,
					pRaspEvent->packetNumLow,
					pRaspEvent->ptsHigh,
					pRaspEvent->ptsLow);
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
