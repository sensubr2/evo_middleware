/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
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
#include "xtvtypes.h"
#include "xporting.h"

/* project include files */
#include "xtvfsapi.h"
#include "xtvfsapi_tr_stubs.h"
#include "XDevmanXtvfsTestCfg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEVMAN_XTVFS_COMMON_SetConfig(XTVFS_COMMON_INFO* pInfo)
{
	void* pos=0;
	XTVFS_COMMON_INFO* pStoredInfo = 0;
	pStoredInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pos);
	if(pStoredInfo != XNULL)
	{
		pStoredInfo->m_bBindSucceeds = pInfo->m_bBindSucceeds;
		pStoredInfo->m_bMountSucceeds = pInfo->m_bMountSucceeds;
		pStoredInfo->m_bFormatSucceeds = pInfo->m_bFormatSucceeds;
		pStoredInfo->m_bUnmountSucceeds = pInfo->m_bUnmountSucceeds;
		pStoredInfo->m_bUnbindSucceeds = pInfo->m_bUnbindSucceeds;
		strncpy(pStoredInfo->m_pcDiskLabel,pInfo->m_pcDiskLabel,13);
		strncpy(pStoredInfo->m_pcDeviceCfgFileName,pInfo->m_pcDeviceCfgFileName,20);
	}
	else
	{
		TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), pInfo, sizeof(XTVFS_COMMON_INFO));
	}
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_XTVFS_COMMON_FreeConfig()
{
	void* pos=0;
	XTVFS_COMMON_INFO* pStoredInfo = 0;
	pStoredInfo = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), &pos);

	if(pStoredInfo != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID(), pos);
	}
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_XTVFS_FILE_SetConfig(char* pFileName, char* pData, int nSize)
{
	XTVFS_FILE_INFO info;

	strncpy(info.m_pcFileName, pFileName, 128);
	info.eFileSupportType = E_XTVFS_FILE_INFO_TYPE_IN_MEMORY;
	info.m_nFilePointer = 0;
	info.m_pData = malloc(nSize);
	memcpy(info.m_pData, pData, nSize);
	info.m_nSize = nSize;

	TEST_RESOURCE_AddEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &info, sizeof(info));
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_XTVFS_FILE_FreeConfig(char* pFileName)
{
	XTVFS_TR_STUB_Delete(pFileName);
}
