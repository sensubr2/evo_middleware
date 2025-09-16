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
#include "xdebug_ng.h" 

/* project include files */
#include "ctlg_tr_stubs.h"
#include "ctlg_tr_iface.h"
#include "ppvman.h"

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

static int LastProgHandle = 999;

static int LastProgID = 1; 

static g_catHandle = (XCATHANDLE)1;

static XCATHANDLE Psc_catalog_handle = XCATHANDLE_ILLEGAL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
                                               
PRVFUNC XSTATUS XCATALOG_TR_STUB_OpenInternal(XCATHANDLE *cat_handle _out_,
											  filterFUNC filter _in_,
											  sortFUNC sort _in_,
											  const XUCHAR *cat_name _in_)
{
	void* pCommonRecordsPos=0;
	XCATALOG_VIEW_RES pCat;
	XCATALOG_RECORD_RES* record_pCat = 0;
	
	pCat.m_hCatalog = g_catHandle++;
	pCat.m_nItemsCount = 0;	
	pCat.m_filter = filter;
	pCat.m_sort = sort;
	pCat.m_nViewUniqueID = TEST_RESOURCE_AddType(XCAT_RES_GetCatalogCompID());		
	
	TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), &pCat, sizeof(pCat));

	*cat_handle=pCat.m_hCatalog;
	
	record_pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pCommonRecordsPos);
	
	while(record_pCat != 0)
	{
		if((filter == XNULL) || (filter(pCat.m_hCatalog, record_pCat->m_hProgram))){
			TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pCat.m_nViewUniqueID, 
				&record_pCat->m_hProgram, sizeof(record_pCat->m_hProgram));
			pCat.m_nItemsCount++;
		}
		record_pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pCommonRecordsPos);		
	}
	XCAT_RES_SORT(&pCat);
	
	return XSTATUS_OK;

}


PUBFUNC XSTATUS CATALOG_TR_STUB_OpenPSCCatalog (XCATHANDLE *cat_handle,
												filterFUNC filter,
												sortFUNC sort,
												XUCHAR *cat_name)
{
	XSTATUS status = X_OK;

	status = XCATALOG_TR_STUB_OpenInternal(cat_handle, filter, sort, cat_name);

	if(strcmp("PSC",cat_name) == 0)
	{
		Psc_catalog_handle = *cat_handle;
	}

	return status;
}

PUBFUNC XSTATUS XCATALOG_TR_STUB_Open ( _in_out_ XCATHANDLE *pCat_handle, 
									   _in_ const XUCHAR *cat_name)
{
	return XCATALOG_TR_STUB_OpenInternal(pCat_handle, XNULL, XNULL, cat_name);
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_GetHandle (XCATHANDLE *cat_handle)
{
	*cat_handle = XCATHANDLE_ILLEGAL;

	if(Psc_catalog_handle != XCATHANDLE_ILLEGAL)
	{
		*cat_handle=Psc_catalog_handle;
		return XSTATUS_OK;
	}

	XDEBUG_ASSERT(0);
	return X_ERROR;
}

/*===========================================================================*/
PUBFUNC  XBOOL CATALOG_TR_STUB_IsReviewBuffer (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_)
{
	void* pCommonRecordsPos = XNULL;
	XCATALOG_RECORD_RES *pRecord = 0;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		return pRecord->m_bRBItem;
	}
	XDEBUG_ASSERT(0);
	return XFALSE;
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_TR_STUB_IsDeletedItem (XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL *pIsDeleted)
{
	void* pCommonRecordsPos = XNULL;
	XCATALOG_RECORD_RES *pRecord = 0;

	*pIsDeleted=XFALSE;
	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		*pIsDeleted = pRecord->m_bDeleted;
		return X_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_TR_STUB_IsReviewBufferItem (XCATHANDLE cat_handle,
													 XPROGHANDLE prog_handle,
													 XBOOL *b_ReviewBuffer)
{
	void* pCommonRecordsPos = XNULL;
	XCATALOG_RECORD_RES *pRecord = 0;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	*b_ReviewBuffer = XFALSE;
	if(pRecord !=0)
	{
		*b_ReviewBuffer = pRecord->m_bRBItem;
		return XSTATUS_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_GetProgramSizeInKB (XCATHANDLE cat_handle,
													XPROGHANDLE prog_handle,
													XULONG *size)
{
	void* pCommonRecordsPos = XNULL;
	XCATALOG_RECORD_RES* pCat = 0;
	pCat = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pCat != 0)
	{
		*size = pCat->m_nProgramSize;
		return X_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_ComputeBitrates (XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XULONG *max_bitrate,
												 XULONG *ave_bitrate)
{
	/* Currently implement it only for SD stream */
	*max_bitrate = *ave_bitrate = (XULONG) (5.5 * BYTE_PER_MEGA);
	
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_Lock ( _in_ XCATHANDLE cat_handle)
{
	return XCAT_RES_Lock();
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_Unlock (_in_ XCATHANDLE cat_handle)
{
	return XCAT_RES_Unlock();
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetNumItems( _in_  XCATHANDLE cat_handle,
											 _out_ XULONG *pNumEntries)
{
	void* pCatalogViewsPos = XNULL;
	XCATALOG_VIEW_RES* pCat = 0;
	pCat = XCAT_RES_FindCatalog(cat_handle, &pCatalogViewsPos);
	if(pCat != 0)
	{
		*pNumEntries = pCat->m_nItemsCount;
		return X_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetItem( _in_  XCATHANDLE cat_handle,
										 _out_ XPROGHANDLE *pProg_handle,
										 _in_  XULONG item_index)
{
	XULONG i =0;
	void* pCommonRecordsPos=0;
	XCATALOG_RECORD_RES* pCat = 0;
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pCommonRecordsPos);
	if(item_index == 0)
	{
		if(pCat != 0)
		{
			*pProg_handle = pCat->m_hProgram;
			return X_OK;
		}
	}
	else
	{
		while((pCat != 0) && (i!=item_index))
		{
			pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pCommonRecordsPos);
			i++;
		}
		if((pCat !=0) && (i==item_index))
		{
			*pProg_handle = pCat->m_hProgram;
			return X_OK;
		}
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_AddItem (_in_  XCATHANDLE cat_handle,
										  _out_ XPROGHANDLE *pProg_handle,
										  _in_  XLOCATOR_EVENT *pEvent_ref,
										  _in_  XTIME *pTime,
										  _in_  XDURATION duration,
										  _in_  XBOOKING_STRATEGY strategy)
{
	XCATALOG_VIEW_RES* pCat = 0;
	XCATALOG_RECORD_RES xcat_record;
	int id = 0;
	TEST_RESOURCE_TYPE_ID row = 0;
	XCDATA data;
	void* pCatalogViewsPos = XNULL;

	pCat = XCAT_RES_FindCatalog(cat_handle,&pCatalogViewsPos);
	if(pCat != 0)
	{
		row = TEST_RESOURCE_AddType(XCAT_RES_GetCatalogCompID());
		xcat_record.m_hProgram=LastProgHandle--;
		if(LastProgHandle<=0)
		{
			LastProgHandle = 999;
		}
		xcat_record.m_bDeleted = XFALSE;
		xcat_record.m_bRBItem = XFALSE;
		xcat_record.m_nRowUniqueID = row;
		xcat_record.m_nProgramSize = 0;
		TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &xcat_record, sizeof(xcat_record));
		*pProg_handle = xcat_record.m_hProgram;

		CATALOG_SetPropNumberInternal(cat_handle, *pProg_handle,E_XCATALOG_PROP_PROGRAM_ID, LastProgID, XFALSE);
		LastProgID++;
		if(pEvent_ref!=0)
		{
			data.data=(XUCHAR*)pEvent_ref;
			data.length = sizeof(XLOCATOR_EVENT);
			CATALOG_SetPropDataInternal(cat_handle, *pProg_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data, XFALSE);
		}
		if(pTime != 0)
		{
			CATALOG_SetPropNumberInternal(cat_handle, *pProg_handle,E_XCATALOG_PROP_START_TIME, pTime->time, XFALSE);
		}

		CATALOG_SetPropNumberInternal(cat_handle, *pProg_handle,E_XCATALOG_PROP_DURATION, duration, XFALSE);

		if(F_XBOOKING_STRATEGY_RECORD&strategy)
		{
			CATALOG_SetPropBooleanInternal(cat_handle, *pProg_handle,E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE, XFALSE);
		}
		if(F_XBOOKING_STRATEGY_REMIND&strategy)
		{
			CATALOG_SetPropBooleanInternal(cat_handle, *pProg_handle,E_XCATALOG_PROP_STRATEGY_REMIND, XTRUE, XFALSE);
		}
		//add here other strategies if required....
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_FindById ( _in_  XCATHANDLE cat_handle,
										   _out_ XPROGHANDLE *pProg_handle,
										   _in_  XPROGRAM_ID id)
{
	XSTATUS status = X_OK;
	XULONG nItems = 0;
	XULONG i = 0;
	XULONG nProg_ID = 0;
	status = XCATALOG_GetNumItems(cat_handle, &nItems);
	for(i = 0; i< nItems && status == X_OK; i++)
	{
		status = XCATALOG_GetItem(cat_handle, pProg_handle, i);
		XCATALOG_GetPropNumber(cat_handle, *pProg_handle, E_XCATALOG_PROP_PROGRAM_ID, &nProg_ID);
		if(nProg_ID == id)
		{
			return X_OK;
		}
	}
	*pProg_handle = XPROGHANDLE_ILLEGAL;
	return XCATALOG_WARN_DIDNT_FIND_BY_ID;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_SetPropStringInternal(_in_ XCATHANDLE     cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XCATALOG_PROP  prop_num,
													  _in_ XUCHAR         *str,
													  XBOOL do_commit _in_)
{
	XCATALOG_RECORD_RES* pRecord =0;
	XCATALOG_PROP_RES* pProp = 0;
	XCATALOG_PROP_RES xcat_prop;
	void* pDataBuffersPos = 0;
	int id = 0;
	int size = 0;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp != 0)
		{
			TEST_RESOURCE_GetEntryByID(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), pProp->m_Value.m_nDataUniqueID, &size, &pDataBuffersPos);
			TEST_RESOURCE_RemoveEntryByPos(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), pDataBuffersPos);
			id= TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), str, strlen(str)+1);
			pProp->m_Value.m_nDataUniqueID=id;
		}
		else
		{
			id= TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), str, strlen(str)+1);
			xcat_prop.m_nPropID=prop_num;
			xcat_prop.m_ePropType=E_XCAT_RES_PROP_TYPE_DATA;
			xcat_prop.m_Value.m_nDataUniqueID=id;
			TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pRecord->m_nRowUniqueID, &xcat_prop, sizeof(xcat_prop));
		}
		if(do_commit == XTRUE)
			XCAT_RES_REFRESH_VIEWS(prog_handle);
		return X_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropString(_in_ XCATHANDLE     cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XCATALOG_PROP  prop_num,
											   _in_ XUCHAR         *str)
{	
	return CATALOG_TR_STUB_SetPropStringInternal(cat_handle, prog_handle, prop_num, str, XTRUE);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_SetPropDataInternal(_in_ XCATHANDLE     cat_handle,
											 _in_ XPROGHANDLE prog_handle,
											 _in_ XCATALOG_PROP prop_num,
													_in_out_ XCDATA *pData,
													XBOOL do_commit _in_)
{
	XCATALOG_RECORD_RES* pRecord =0;
	XCATALOG_PROP_RES* pProp = 0;
	XCATALOG_PROP_RES xcat_prop;
	void* pDataBuffersPos = 0;
	int id = 0;
	int size = 0;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp != 0)
		{
			TEST_RESOURCE_GetEntryByID(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), pProp->m_Value.m_nDataUniqueID, &size, &pDataBuffersPos);
			TEST_RESOURCE_RemoveEntryByPos(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), pDataBuffersPos);
			id= TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), (void*)(pData->data), pData->length);
			pProp->m_Value.m_nDataUniqueID=id;
		}
		else
		{
			id= TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID(), (void*)(pData->data), pData->length);
			xcat_prop.m_nPropID=prop_num;
			xcat_prop.m_ePropType=E_XCAT_RES_PROP_TYPE_DATA;
			xcat_prop.m_Value.m_nDataUniqueID=id;
			TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pRecord->m_nRowUniqueID, &xcat_prop, sizeof(xcat_prop));
		}
		if(do_commit == XTRUE)
			XCAT_RES_REFRESH_VIEWS(prog_handle);
		return X_OK;
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropData(_in_ XCATHANDLE     cat_handle,
											 _in_ XPROGHANDLE prog_handle,
											 _in_ XCATALOG_PROP prop_num,
											 _in_out_ XCDATA *pData)
{	
	return CATALOG_TR_STUB_SetPropDataInternal(cat_handle, prog_handle, prop_num, pData, XTRUE);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropString(_in_ XCATHANDLE     cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XCATALOG_PROP prop_num,
											   _out_ XUCHAR *str)  
{
	XCATALOG_RECORD_RES *pRecord = 0;
	XCATALOG_PROP_RES *pProp = 0;
	int size = 0;
	XUCHAR* data = 0;
	void* pCommonRecordsPos = XNULL;
	void* pDataBuffersPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp !=0)
		{
			 data = XCAT_RES_FindData(pProp->m_Value.m_nDataUniqueID, &size, &pDataBuffersPos);
			 if(data !=0)
			 {
				 strncpy(str, data, size);
				return XSTATUS_OK;
			 }
		}
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
} 

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropNumber(_in_ XCATHANDLE     cat_handle,
											   _in_ XPROGHANDLE prog_handle,
											   _in_ XCATALOG_PROP prop_num,
											   _in_ XULONG val)
{
	return CATALOG_SetPropNumberInternal(cat_handle, prog_handle, prop_num, val, XTRUE);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_SetPropBooleanInternal(XCATHANDLE cat_handle _in_,
													   XPROGHANDLE prog_handle _in_,
													   XCATALOG_PROP prop_num _in_,
													   XBOOL val _in_,
													   XBOOL do_commit _in_){
	XCATALOG_RECORD_RES* pRecord =0;
	XCATALOG_PROP_RES* pProp = 0; 
	XCATALOG_PROP_RES xcat_prop;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp != 0)
		{
			pProp->m_Value.m_bBool = val;
		}
		else
		{
			xcat_prop.m_nPropID=prop_num;
			xcat_prop.m_ePropType=E_XCAT_RES_PROP_TYPE_BOOL;
			xcat_prop.m_Value.m_bBool = val;
			TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pRecord->m_nRowUniqueID, &xcat_prop, sizeof(xcat_prop));
		}
		if(do_commit == XTRUE)
			XCAT_RES_REFRESH_VIEWS(prog_handle);
		return X_OK;
	}
	
	XDEBUG_ASSERT(0);
	
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropShort(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											  _in_ XCATALOG_PROP prop_num, _in_ XUSHORT val)
{
	XSTATUS status;
	XULONG	long_val;

	long_val = val;
	status = XCATALOG_TR_STUB_SetPropNumber(cat_handle, prog_handle, prop_num, long_val);
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropLong(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											 _in_ XCATALOG_PROP prop_num, _in_ XULONG val)
{
	return (XCATALOG_TR_STUB_SetPropNumber(cat_handle, prog_handle, prop_num, val));
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_SetPropBool (_in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _in_  XBOOL val)
{
	return CATALOG_TR_STUB_SetPropBooleanInternal(cat_handle, prog_handle, prop_num, val, XTRUE);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropData(_in_  XCATHANDLE     cat_handle,
											 _in_  XPROGHANDLE prog_handle,
											 _in_  XCATALOG_PROP prop_num,
											 _in_out_ XDATA *pData)
{
	XCATALOG_RECORD_RES *pRecord = 0;
	XCATALOG_PROP_RES *pProp = 0;
	int size = 0;
	XUCHAR* data = 0;
	void* pCommonRecordsPos = XNULL;
	void* pDataBuffersPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp !=0)
		{
			 data = XCAT_RES_FindData(pProp->m_Value.m_nDataUniqueID, &size, &pDataBuffersPos);
			 if(data !=0)
			 {
				memcpy(pData, data, size);
				return XSTATUS_OK;
			 }
		}
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropNumber(_in_  XCATHANDLE     cat_handle,
											   _in_  XPROGHANDLE prog_handle,
											   _in_  XCATALOG_PROP prop_num,
											   _out_ XULONG *pVal)
{
	XCATALOG_RECORD_RES *pRecord = 0;
	XCATALOG_PROP_RES *pProp = 0;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp !=0)
		{
			 *pVal = pProp->m_Value.m_nULong;
			return XSTATUS_OK;
		}
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropShort(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											  _in_ XCATALOG_PROP prop_num, _in_ XUSHORT *pVal)
{
	XSTATUS status;
	XULONG	long_val;

	status = XCATALOG_TR_STUB_GetPropNumber(cat_handle, prog_handle, prop_num, &long_val);
	*pVal = long_val;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropLong(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, 
											 _in_ XCATALOG_PROP prop_num, _in_ XULONG *pVal)
{
	return (XCATALOG_TR_STUB_GetPropNumber(cat_handle, prog_handle, prop_num, pVal));
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetPropBool (_in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XBOOL *pVal)
{
	XCATALOG_RECORD_RES *pRecord = 0;
	XCATALOG_PROP_RES *pProp = 0;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp !=0)
		{
			 *pVal = pProp->m_Value.m_nULong;
			return XSTATUS_OK;
		}
	}
	XDEBUG_ASSERT(0);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_SetPropNumberInternal (XCATHANDLE cat_handle _in_,
													   XPROGHANDLE prog_handle _in_,
													   XCATALOG_PROP prop_num _in_,
													   XULONG val _in_,
													   XBOOL do_commit _in_)
{
	
	XCATALOG_RECORD_RES* pRecord =0;
	XCATALOG_PROP_RES* pProp = 0; 
	XCATALOG_PROP_RES xcat_prop;
	void* pCommonRecordsPos = XNULL;
	void* pPropertiesPos = XNULL;
	
	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);
	
	if(pRecord !=0)
	{
		pProp = XCAT_RES_FindProp(pRecord->m_nRowUniqueID, prop_num, &pPropertiesPos);
		if(pProp != 0)
		{
			pProp->m_Value.m_nULong = val;
		}
		else
		{
			xcat_prop.m_nPropID=prop_num;
			xcat_prop.m_ePropType=E_XCAT_RES_PROP_TYPE_LONG;
			xcat_prop.m_Value.m_nULong = val;
			TEST_RESOURCE_AddEntry(XCAT_RES_GetCatalogCompID(), pRecord->m_nRowUniqueID, &xcat_prop, sizeof(xcat_prop));
		}
		if(do_commit == XTRUE){
			XCAT_RES_REFRESH_VIEWS(prog_handle);
		}
		return X_OK;
	}
	
	XDEBUG_ASSERT(0);
	
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_GetProgramId (XCATHANDLE cat_handle,
                                       XPROGHANDLE prog_handle,
                                       XPROGRAM_ID *prog_id)
{
	XSTATUS stat = X_OK; /*function status*/
	
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
	
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,
		prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) prog_id);
	
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TR_STUB_CommitDeleteItemInternal(XCATHANDLE cat_handle,
														 XPROGHANDLE prog_handle,
														 XULONG delete_strategy)
{
	XCATALOG_RECORD_RES* pRecord = 0;
	void* pCommonRecordsPos=0;
	void* pCatalogViewsPos=0;
	void* pViewRecordsPos=0;
	XCATALOG_VIEW_RES* pView = 0;
	XBOOL is_in_view = XFALSE;
	TEST_RESOURCE_TYPE_ID row = 0;

	pRecord = XCAT_RES_FindRecord(prog_handle, &pCommonRecordsPos);

	if((pRecord != 0) && (pRecord->m_hProgram == prog_handle))
	{
		pView = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), &pCatalogViewsPos);
		while(pView != 0)
		{	
			is_in_view = XCAT_RES_FindProgHandle(prog_handle, pView->m_nViewUniqueID, &pViewRecordsPos);
	
			if(is_in_view)
			{
				TEST_RESOURCE_RemoveEntryByPos(XCAT_RES_GetCatalogCompID(), pView->m_nViewUniqueID, pViewRecordsPos);
				pView->m_nItemsCount--;
			}

			pView = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID(), &pCatalogViewsPos);
		}

		row = pRecord->m_nRowUniqueID;
		TEST_RESOURCE_RemoveEntryByPos(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), pCommonRecordsPos);

		TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), row);
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,
												  _in_ XPROGHANDLE prog_handle)
{
	return CATALOG_TR_STUB_CommitDeleteItemInternal(cat_handle, prog_handle, 
		E_DEL_STRATEGY_CANCEL_SRB);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_TR_STUB_CalculateExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle)

{
	return X_OK;
}
