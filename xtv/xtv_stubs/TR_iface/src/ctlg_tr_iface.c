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
  \Implementation details: Catalog Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "x37_ctlg.h"
#include "ctlg_tr_iface.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static void	*XCatalogSemaphore = XNULL;

static unsigned long CatalogSemaphoreLockingThreadID = 0xFFFFFFFF;

static unsigned long CatalogSemaphoreCount = 0;		

static TEST_RESOURCE_COMP_ID XCat_Res_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XCat_Res_ViewID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XCat_Res_RecordID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XCat_Res_DataID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XCAT_RES_GetCatalogCompID(void)
{
	return XCat_Res_CompID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetViewTypeID(void)
{
	return XCat_Res_ViewID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetRecordTypeID(void)
{
	return XCat_Res_RecordID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XCAT_RES_GetDataTypeID(void)
{
	return XCat_Res_DataID;
}

/*===========================================================================*/
PUBFUNC void XCAT_RES_TestsInitialize(void)
{
	X_NDS_OS_CreateSemaphore(&(XCatalogSemaphore), 1);

	XCat_Res_CompID=TEST_RESOURCE_AddComponent();

	XCat_Res_ViewID = TEST_RESOURCE_AddType(XCat_Res_CompID);
	XCat_Res_RecordID = TEST_RESOURCE_AddType(XCat_Res_CompID);
	XCat_Res_DataID = TEST_RESOURCE_AddType(XCat_Res_CompID);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_Lock()
{
	XSTATUS status = X_OK;

	int os_stat = X_NDS_OS_STATUS_OK;
	
	status = X_ERROR;

	if(XCatalogSemaphore!=XNULL)
	{
		if((CatalogSemaphoreCount==0) || (CatalogSemaphoreLockingThreadID != X_NDS_OS_Get_Task_Handle()))
		{
			os_stat = X_NDS_OS_RequestSemaphore(XCatalogSemaphore);
			if(X_NDS_OS_STATUS_OK == os_stat)
			{
				CatalogSemaphoreLockingThreadID = X_NDS_OS_Get_Task_Handle();
				CatalogSemaphoreCount++;
				status = X_OK;
			}
		}
		else /*if ((SemaphoreCount!=0) && (SemaphoreLockingThreadID == X_NDS_OS_Get_Task_Handle()))*/
		{
			CatalogSemaphoreCount++;
			status = X_OK;
		}
	}

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_Unlock()
{
	int os_stat = X_NDS_OS_STATUS_OK;
	XSTATUS status = X_OK;

	if(XCatalogSemaphore!=XNULL)
	{
		if(CatalogSemaphoreLockingThreadID != X_NDS_OS_Get_Task_Handle())
		{
			status = XDEVMAN_ERR_INVALID_PARAM;
		}
		else if(CatalogSemaphoreCount>0)
		{
			CatalogSemaphoreCount--;
			if(CatalogSemaphoreCount == 0)
			{
				CatalogSemaphoreLockingThreadID = 0xFFFFFFFF;
				os_stat = X_NDS_OS_ReleaseSemaphore(XCatalogSemaphore);

				if(X_NDS_OS_STATUS_OK == os_stat)
				{
					/* in case of additional unlocks we do not want release the semaphore one more time*/
					status = X_OK;
				}
			}
			else
			{
				status = X_OK;
			}
		}
		else
		{
			status = XDEVMAN_ERR_INVALID_PARAM;
		}
	}

	return status;
}


/*===========================================================================*/
PUBFUNC XCATALOG_VIEW_RES* XCAT_RES_FindCatalog(XCATHANDLE hCatalog, void** ppPos)
{
	XCATALOG_VIEW_RES* pCat = 0;
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), ppPos);
	while(pCat != 0)
	{
		if(hCatalog == pCat->m_hCatalog)
		{
			return pCat;
		}

		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XCATALOG_RECORD_RES* XCAT_RES_FindRecord(XPROGHANDLE hProgram, void** ppPos)
{
	XCATALOG_RECORD_RES* pCat = 0;
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), ppPos);
	while(pCat != 0)
	{
		if(hProgram == pCat->m_hProgram)
		{
			return pCat;
		}

		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XCATALOG_PROP_RES* XCAT_RES_FindProp(int nRow, XCATALOG_PROP nPropId, void** ppPos)
{
	XCATALOG_PROP_RES* pCat = 0;
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), nRow, ppPos);
	while(pCat != 0)
	{
		if(nPropId == pCat->m_nPropID)
		{
			return pCat;
		}

		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), nRow, ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XUCHAR* XCAT_RES_FindData(int nUniqueID, int* pSize, void** ppPos)
{
	return TEST_RESOURCE_GetEntryByID(XCAT_RES_GetCatalogCompID(), 
		XCAT_RES_GetDataTypeID(), nUniqueID, pSize, ppPos);
}

/*===========================================================================*/
PUBFUNC XBOOL XCAT_RES_FindProgHandle(XPROGHANDLE hProgram, int viewId, void** ppPos)
{	
	XPROGHANDLE* handle = 0;
	
	handle = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), viewId, ppPos);
	while(handle != 0)
	{
		if(hProgram == *handle)
		{
			return XTRUE;
		}
		handle = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), viewId, ppPos);
	}
	
	return XFALSE;
}

/*===========================================================================*/
PUBFUNC void XCAT_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID());
	TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID());
	TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID());

	if(!XCatalogSemaphore)
	{
		X_NDS_OS_ReleaseSemaphore(XCatalogSemaphore);
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS	XCAT_RES_SORT(XCATALOG_VIEW_RES* pCat)
{
	XSTATUS stat = X_OK;
	
	void* first_pos = 0;
	void* second_pos = 0;
	XPROGHANDLE* first_prog_handle = 0;
	XBOOL is_filtered = XFALSE;
	int i;
	
	if(pCat->m_sort != XNULL)
	{
		for(i = pCat->m_nItemsCount - 1; i > 0; i--)
		{
			int j;		
			first_prog_handle = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), pCat->m_nViewUniqueID, &first_pos);
			for(j = 0; j < i; j++)
			{
				XPROGHANDLE* second_prog_handle = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), 
					pCat->m_nViewUniqueID, &first_pos);
				if(second_prog_handle != 0)
				{
					XLONG ratio = pCat->m_sort(pCat->m_hCatalog, *first_prog_handle, *second_prog_handle);
					if(ratio > 0)
					{
						TEST_RESOURCE_SwapEntriesByPos(XCAT_RES_GetCatalogCompID(), pCat->m_nViewUniqueID, first_pos, second_pos);
					}
					else
					{
						first_prog_handle = second_prog_handle;
						first_pos = second_pos;
					}
				}
				else
				{
					XDEBUG_ASSERT(0);
					return X_ERROR;
				}
			}
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS	XCAT_RES_SORT_PROG(XCATALOG_VIEW_RES* pCat, XPROGHANDLE prog_handle)
{
	XSTATUS stat = X_OK;
	
	stat = XCAT_RES_SORT(pCat);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCAT_RES_REFRESH_VIEWS(XPROGHANDLE prog_handle)
{
	void* pCommonRecordsPos=0;
	void* pViewRecordsPos = 0;
	XCATALOG_VIEW_RES* pCat = 0;
	
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), &pCommonRecordsPos);
	
	while(pCat != 0)// && pCat->m_sort != XNULL && pCat->m_filter != XNULL)
	{	
		XBOOL is_in_filter = pCat->m_filter ? pCat->m_filter(pCat->m_hCatalog, prog_handle): XTRUE;
		XBOOL is_in_view = XCAT_RES_FindProgHandle(prog_handle, pCat->m_nViewUniqueID, &pViewRecordsPos);
		if(is_in_filter)
		{
			if(!is_in_view)
			{
				TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pCat->m_nViewUniqueID, &prog_handle, sizeof(prog_handle));
				pCat->m_nItemsCount++;
			}	
			if(pCat->m_sort != XNULL)
				XCAT_RES_SORT_PROG(pCat, prog_handle);
		}
		else
		{
			if(is_in_view)
			{
				TEST_RESOURCE_RemoveEntryByPos(XCAT_RES_GetCatalogCompID(), pCat->m_nViewUniqueID, pViewRecordsPos);
				pCat->m_nItemsCount--;
			}
		}
	
		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), &pCommonRecordsPos);
	}
	
	return X_OK;
}


