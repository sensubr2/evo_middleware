/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvfsapi_tr_stubs.h"
#include "xtvfsapi_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int NextPPartBagHandle = 1;

static int NextFileHandle = 1;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetTotalReleasedDiskSpace(char* drive,
													XTVFSHiddenSpaceInfo* hiddenSpaceInfo)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;

	pDrive = XTVFS_RES_FindDrive(drive, &pDrivesPos);

	if(pDrive != XNULL)
	{
		hiddenSpaceInfo->totalReleasedSpace.DontUseIt[0]=pDrive->totalReleasedSpace0;
		hiddenSpaceInfo->totalReleasedSpace.DontUseIt[1]=pDrive->totalReleasedSpace1;
		hiddenSpaceInfo->hiddenSpace.DontUseIt[0]=pDrive->hiddenSpace0;
		hiddenSpaceInfo->hiddenSpace.DontUseIt[1]=pDrive->hiddenSpace1;
		return XSTATUS_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_CreatePpartInfoBag(char *PpartPath,
													 int *handle)
{
	XTVFS_PPART_INFO_BAG part;

	part.m_hPart = NextPPartBagHandle;
	NextPPartBagHandle++;
	strncpy(part.m_pPartPath, PpartPath, 4);

	TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetPpartInfoBagTypeID(), &part, sizeof(part));

	*handle = part.m_hPart;

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_DestroyPpartInfoBag(int handle)
{
	void* pPartInfosPos=XNULL;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(XTVFS_RES_GetCompID(), XTVFS_RES_GetPpartInfoBagTypeID(), pPartInfosPos);
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoSectorSize(int handle,
												 XUSHORT sector_size)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		pPart->m_nSectorSize = sector_size;
		return XSTATUS_OK;
	}

	return X_ERROR;

}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoTotalSectors(int handle,
										   XI64 *xtotal_sectors)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		XI64Set(&(pPart->m_nTotalSectors), xtotal_sectors);
		return XSTATUS_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_TR_STUB_BindInfoDontUpdateModificationTime(int handle)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		return XSTATUS_OK;
	}

	return X_ERROR;

}

/*===========================================================================*/
XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoDontUpdateModificationTime(int handle)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		return XSTATUS_OK;
	}

	return X_ERROR;

}

/*===========================================================================*/
XTVFSSTATUS XTVFS_TR_STUB_SetPpartInfoPartitionType(int handle, XPARTITON_TYPE partition_type)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		return XSTATUS_OK;
	}

	return X_ERROR;
}


/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Bind (char *device_name, 
								char *partition_name, 
								char *drive_letter,
								int PpartInfoHandle)
{
	void* pCommonInfosPos=0;
	XTVFS_DRIVE_INFO drive;
	XTVFS_COMMON_INFO* pInfo = XNULL;

	pInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pCommonInfosPos);
	if((pInfo == XNULL) || (pInfo->m_bBindSucceeds == XTRUE))
	{
		strncpy(drive.m_pcLetter, drive_letter, 4);
		strncpy(drive.m_pcDeviceName, device_name, 64);
		strncpy(drive.m_pcPartitionName, partition_name, 64);
		drive.m_bMounted = XFALSE;
		TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID(), &drive, sizeof(drive));

		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Mount (char *PpartPath)
{
	void* pCommonInfosPos=0;
	void* pDrivesPos = 0;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	XTVFS_COMMON_INFO* pInfo = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		pInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pCommonInfosPos);
		if((pInfo == XNULL) || (pInfo->m_bMountSucceeds == XTRUE))
		{
			pDrive->m_bMounted = XTRUE;
			if((pInfo != XNULL) && (strcmp(pInfo->m_pcDiskLabel,"")!=0))
			{
				strncpy(pDrive->m_pcDiskLabel, pInfo->m_pcDiskLabel, 13);
			}
			else
			{
				strncpy(pDrive->m_pcDiskLabel, "", 13);
			}
			return X_OK;
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_SetPartitionLabel (char *PpartPath,char *label)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		strncpy(pDrive->m_pcDiskLabel, label, 13);
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetPartitionLabel(char *PpartPath,char *label)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		if(strcmp("", pDrive->m_pcDiskLabel)!=0)
		{
			strncpy(label, pDrive->m_pcDiskLabel, 13);
			return X_OK;
		}
		else
		{
			/* if label is empty, then it is considered as error*/
			strncpy(label, "", 13);
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XFS_TR_STUB_Open(char* filename,
							 xtvfsMode mode,
							 XI64* pfilesize,
							 xtvfsFile* handle)
{
	void* pFileInfosPos = XNULL;
	XTVFS_FILE_INFO* pFile = XNULL;
	XTVFS_FILE_INFO file;

	pFile = XTVFS_RES_FindFileInfo(filename, &pFileInfosPos);

	if(pFile != XNULL)
	{
		if((mode & XFS_MODE_CREATE) == 0)
		{
			if(pFile->eFileSupportType == E_XTVFS_FILE_INFO_TYPE_IN_MEMORY)
			{
				pFile->m_hFile = NextFileHandle++;
				pFile->m_Mode = mode;
				pFile->m_nFilePointer = 0;
				*handle = pFile->m_hFile;

				return X_OK;
			}
		}
	}
	else
	{
		if((mode & XFS_MODE_CREATE) != 0)
		{
			char* pMainName= XNULL;

			pMainName = strrchr(filename,'\\')+1;
			file.eFileSupportType = E_XTVFS_FILE_INFO_TYPE_IN_MEMORY;
			strncpy(file.m_pcFileName, pMainName, 128);
			file.m_pData = XNULL;
			file.m_nSize = 0;
			file.m_hFile = NextFileHandle++;
			file.m_Mode = mode;
			file.m_nFilePointer = 0;

			TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &file, sizeof(file));

			*handle = file.m_hFile;

			return X_OK;
		}
	}
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_ReadEx(xtvfsFile	handle,
								 char* buffer,			
								 int numbytes,		
								 int* pbytesRead)
{
	XTVFS_FILE_INFO* pFile = XNULL;
	int nSize = 0;

	pFile = XTVFS_RES_FindFileInfoByHandle(handle);

	if(pFile != XNULL)
	{
		if(pFile->eFileSupportType == E_XTVFS_FILE_INFO_TYPE_IN_MEMORY)
		{
			nSize = numbytes<(pFile->m_nSize-pFile->m_nFilePointer) ? numbytes : (pFile->m_nSize-pFile->m_nFilePointer);
			memcpy(buffer, pFile->m_pData+pFile->m_nFilePointer, nSize);
			pFile->m_nFilePointer += nSize;
			*pbytesRead = nSize;

			return X_OK;
		}
	}
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_WriteEx(xtvfsFile	handle,
								  char* buffer,
								  int numBytes,
								  int* pbytesWritten)
{
	XTVFS_FILE_INFO* pFile = XNULL;
	int nSize = 0;

	if(numBytes >0)
	{
		pFile = XTVFS_RES_FindFileInfoByHandle(handle);

		if(pFile != XNULL)
		{
			if(pFile->eFileSupportType == E_XTVFS_FILE_INFO_TYPE_IN_MEMORY)
			{
				if(pFile->m_pData == XNULL)
				{
					pFile->m_pData = malloc(numBytes);
					memcpy(pFile->m_pData, buffer, numBytes);
					*pbytesWritten = numBytes;
					pFile->m_nSize = numBytes;
					pFile->m_nFilePointer = pFile->m_nSize;
				}
				else
				{
					if((pFile->m_nSize - pFile->m_nFilePointer)<numBytes)
					{
						void* pNewData = malloc(pFile->m_nFilePointer + numBytes);
						if(pFile->m_nFilePointer > 0)
						{
							memcpy(pNewData, pFile->m_pData, pFile->m_nFilePointer);
							free(pFile->m_pData);
							pFile->m_pData = pNewData;
						}
						memcpy((pFile->m_pData+pFile->m_nFilePointer),buffer, numBytes);
						*pbytesWritten = numBytes;
						pFile->m_nSize = pFile->m_nFilePointer+numBytes;
						pFile->m_nFilePointer = pFile->m_nSize;
					}
					else
					{
						memcpy((pFile->m_pData+pFile->m_nFilePointer),buffer, numBytes);
						*pbytesWritten = numBytes;
						pFile->m_nFilePointer += numBytes;
					}
				}
				return X_OK;
			}
		}
	}
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Close(xtvfsFile handle)
{
	XTVFS_FILE_INFO* pFile = XNULL;
	int nSize = 0;

	pFile = XTVFS_RES_FindFileInfoByHandle(handle);

	if(pFile != XNULL)
	{
		if(pFile->eFileSupportType == E_XTVFS_FILE_INFO_TYPE_IN_MEMORY)
		{
			pFile->m_nFilePointer = 0;
			pFile->m_hFile = 0;

			return X_OK;
		}
	}
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XFS_TR_STUB_IsDir(char* path,
							  Nboolean*	b_dir)
{
	void* pFileInfosPos=XNULL;
	XTVFS_FILE_INFO* pFile = XNULL;

	pFile = XTVFS_RES_FindFileInfo(path, &pFileInfosPos);

	if(pFile != XNULL)
	{
		if(pFile->eFileSupportType == E_XTVFS_FILE_INFO_TYPE_IN_MEMORY)
		{
			*b_dir = XFALSE;
			return X_OK;
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Delete(char* fileName)
{
	void* pFileInfosPos=XNULL;
	XTVFS_FILE_INFO* pFile = XNULL;

	pFile = XTVFS_RES_FindFileInfo(fileName, &pFileInfosPos);

	if(pFile != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), pFileInfosPos);
		return X_OK;
	}

	return X_ERROR;

}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_UnMount (char *PpartPath,int b_DiskExtracted)
{
	void* pCommonInfosPos=XNULL;
	void* pDrivesPos = 0;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	XTVFS_COMMON_INFO* pInfo = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		pInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pCommonInfosPos);
		if((pInfo == XNULL) || (pInfo->m_bUnmountSucceeds == XTRUE))
		{
			pDrive->m_bMounted = XFALSE;
			strncpy(pDrive->m_pcDiskLabel, "", 13);
			return X_OK;
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_UnBind(char *PpartPath)
{
	void* pCommonInfosPos=XNULL;
	void* pDrivesPos = XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	XTVFS_COMMON_INFO* pInfo = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		pInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pCommonInfosPos);
		if((pInfo == XNULL) || (pInfo->m_bUnbindSucceeds == XTRUE))
		{
			TEST_RESOURCE_RemoveEntryByPos(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID(), pDrivesPos);
			return X_OK;
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Flush(xtvfsFile handle)
{
	XTVFS_FILE_INFO* pFile = XNULL;

	pFile = XTVFS_RES_FindFileInfoByHandle(handle);
	if(pFile != XNULL)
	{
		/*nothing to do here for now, just return ok*/
		return X_OK;
	}
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_Format(char *PpartPath)
{
	void* pCommonInfosPos=XNULL;
	void* pDrivesPos = XNULL;
	void* pFileInfosPos = XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	XTVFS_COMMON_INFO* pInfo = XNULL;
	XTVFS_FILE_INFO* pFile = XNULL;

	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		pInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pCommonInfosPos);

		/* NOTE!!!! Currently the function is ready to work only with one device, 
		so all the device stored information (like files or labels) are deleted */
		if(pInfo != NULL)
		{
			strncpy(pInfo->m_pcDiskLabel, "", 13);
			strncpy(pInfo->m_pcDeviceCfgFileName, "", 20);

			/* delete all the files on the drive */
			pFile = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &pFileInfosPos);
			while(pFile != 0)
			{
				TEST_RESOURCE_RemoveEntryByPos(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), pFileInfosPos);		
				pFile = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &pFileInfosPos);
			}
		}
		if((pInfo == XNULL) || (pInfo->m_bFormatSucceeds == XTRUE))
		{
			return X_OK;
		}
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_FormatEx(char *pPartPath, int handle)
{
	void* pPartInfosPos=0;
	XTVFS_PPART_INFO_BAG* pPart = XNULL;

	pPart = XTVFS_RES_FindPpartInfoBag(handle, &pPartInfosPos);

	if(pPart != XNULL)
	{
		/* currently there is nothing special in the stubs for FormatEx function */
		return XTVFS_TR_STUB_Format(pPartPath);
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetState(char *PpartPath,
								   XTVFS_STATE *pstate)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;

	*pstate = XTVFS_STATE_UNDEF;
	pDrive = XTVFS_RES_FindDrive(PpartPath, &pDrivesPos);

	if(pDrive != XNULL)
	{
		*pstate = XTVFS_STATE_WORKING;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetAvailablePowerStates(char *PpartPath,
												  int *powerStates)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	char pcDriveLetter[3];

	*powerStates = E_XTV_POWER_STATE_ERROR;

	strncpy(pcDriveLetter, PpartPath, 2);
	pcDriveLetter[2]='\0';

	pDrive = XTVFS_RES_FindDrive(pcDriveLetter, &pDrivesPos);

	if(pDrive != XNULL)
	{
		*powerStates = pDrive->m_flagsPowerStates;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC XTVFSSTATUS XTVFS_TR_STUB_GetPowerState(char *PpartPath,
										XTV_POWER_STATE *powerState)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	char pcDriveLetter[3];

	*powerState = E_XTV_POWER_STATE_ERROR;

	strncpy(pcDriveLetter, PpartPath, 2);
	pcDriveLetter[2]='\0';

	pDrive = XTVFS_RES_FindDrive(pcDriveLetter, &pDrivesPos);

	if(pDrive != XNULL)
	{
		*powerState = pDrive->m_ePowerState;
		return X_OK;
	}

	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC int XTVFS_TR_STUB_PowerReady(char *PpartPath,
							 XTV_POWER_STATE powerState)
{
	void* pDrivesPos=XNULL;
	XTVFS_DRIVE_INFO* pDrive = XNULL;
	char pcDriveLetter[3];

	strncpy(pcDriveLetter, PpartPath, 2);
	pcDriveLetter[2]='\0';

	pDrive = XTVFS_RES_FindDrive(pcDriveLetter, &pDrivesPos);

	if(pDrive != XNULL)
	{
		return ( E_XTV_POWER_STATE_ON == powerState );
	}

	return XFALSE;
}

