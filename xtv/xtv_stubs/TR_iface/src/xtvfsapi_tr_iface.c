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
  \Implementation details: Review buffer Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvfsapi_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID XTVFS_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XTVFS_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XTVFS_PpartInfoBag_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XTVFS_Common_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XTVFS_File_TypeID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XTVFS_RES_GetCompID(void)
{
	return XTVFS_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetTypeID(void)
{
	return XTVFS_TypeID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetPpartInfoBagTypeID(void)
{
	return XTVFS_PpartInfoBag_TypeID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetCommonTypeID(void)
{
	return XTVFS_Common_TypeID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XTVFS_RES_GetFileTypeID(void)
{
	return XTVFS_File_TypeID;
}

/*===========================================================================*/
PUBFUNC void XTVFS_RES_TestsInitialize(void)
{
	XTVFS_CompID=TEST_RESOURCE_AddComponent();

	XTVFS_TypeID = TEST_RESOURCE_AddType(XTVFS_CompID);

	XTVFS_PpartInfoBag_TypeID = TEST_RESOURCE_AddType(XTVFS_CompID);

	XTVFS_Common_TypeID = TEST_RESOURCE_AddType(XTVFS_CompID);

	XTVFS_File_TypeID = TEST_RESOURCE_AddType(XTVFS_CompID);
}

/*===========================================================================*/
PUBFUNC void XTVFS_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID());
	TEST_RESOURCE_FreeType(XTVFS_RES_GetCompID(), XTVFS_RES_GetCommonTypeID());
	TEST_RESOURCE_FreeType(XTVFS_RES_GetCompID(), XTVFS_RES_GetPpartInfoBagTypeID());
	TEST_RESOURCE_FreeType(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID());
}

/*===========================================================================*/
PUBFUNC XTVFS_DRIVE_INFO* XTVFS_RES_FindDrive(char* drvLetter, void** ppPos)
{
	XTVFS_DRIVE_INFO* pDrive = 0;
	pDrive = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID(), ppPos);
	while(pDrive != 0)
	{
		if(strncmp(drvLetter, pDrive->m_pcLetter, 4) == 0)
		{
			return pDrive;
		}

		pDrive = TEST_RESOURCE_GetNextEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XTVFS_PPART_INFO_BAG* XTVFS_RES_FindPpartInfoBag(int handle, void** ppPos)
{
	XTVFS_PPART_INFO_BAG* pPart = 0;
	pPart = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetPpartInfoBagTypeID(), ppPos);
	while(pPart != 0)
	{
		if(pPart->m_hPart == handle)
		{
			return pPart;
		}

		pPart = TEST_RESOURCE_GetNextEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetPpartInfoBagTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XTVFS_FILE_INFO* XTVFS_RES_FindFileInfo(char* filename, void** ppPos)
{
	XTVFS_FILE_INFO* pFile = 0;
	char* pMainName= XNULL;

	pMainName = strrchr(filename,'\\');
	if(pMainName == XNULL)
	{
		pMainName = filename;
	}
	else
	{
		pMainName = pMainName+1;
	}
	

	pFile = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), ppPos);
	while(pFile != 0)
	{
		if(strcmp(pFile->m_pcFileName, pMainName) == 0)
		{
			return pFile;
		}

		pFile = TEST_RESOURCE_GetNextEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XTVFS_FILE_INFO* XTVFS_RES_FindFileInfoByHandle(int handle)
{
	void* pos=0;
	XTVFS_FILE_INFO* pFile = 0;

	pFile = TEST_RESOURCE_GetFirstEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &pos);
	while(pFile != 0)
	{
		if(handle == pFile->m_hFile)
		{
			return pFile;
		}

		pFile = TEST_RESOURCE_GetNextEntry(XTVFS_RES_GetCompID(), XTVFS_RES_GetFileTypeID(), &pos);
	}

	return 0;
}

