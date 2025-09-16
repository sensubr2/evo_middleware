//#include "xdiagXCatalogConfig.h"
//
//XDEBUG_DEFINE_FILE("xdiagXCatalogConfig.c", XDIAG)
//
////1292976000	= time in seconds
//
//void Xdiag_AddItem(XCATHANDLE hCatalog, 
//							XCATALOG_RECORD_RES* pRecord,
//							XPROGHANDLE* phProgram, XUSHORT UT_Index)
//{
//	XDEBUG_DEFINE_FUNC("Xdiag_AddItem")
//	void* pPos = XNULL;
//	XCATALOG_RECORD_RES* pNewRecord = XNULL;
//
//	XCATALOG_AddItem(hCatalog, phProgram,&(TestEntry[UT_Index].Locator), 
//		&(TestEntry[UT_Index].start_time), TestEntry[UT_Index].duration,
//		TestEntry[UT_Index].Booking_Strategy);
//
//	if(pRecord != XNULL){
//		pNewRecord = XCAT_RES_FindRecord(*phProgram, &pPos);
//		if(pNewRecord != XNULL)	{
//			pNewRecord->m_bDeleted = pRecord->m_bDeleted;
//			pNewRecord->m_bRBItem = pRecord->m_bRBItem;
//		}
//	}
//	XDEBUG_HIGH_REPORT_1(0u, "New Program Handle Inserted : %d", *phProgram);
//	
//	XCATALOG_SetPropString(hCatalog, *phProgram, 
//							E_XCATALOG_PROP_EVENT_NAME, EvntNam_arr[UT_Index]);
//	XCATALOG_SetPropString(hCatalog, *phProgram, 
//							E_XCATALOG_PROP_EXT_EVENT_DESCR, Synopsis_arr[UT_Index]);
//	XCATALOG_SetPropChar(hCatalog, *phProgram, 
//							E_XCATALOG_PROP_GENRE, TestEntry[UT_Index].genre);
///*	XCATALOG_SetPropChar(hCatalog, *phProgram, 
//							E_XCATALOG_PROP_SUBGENRE,TestEntry[UT_Index].subgenre);*/
//							
//	XCATALOG_SetPropChar(hCatalog, *phProgram,
//								E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, TestEntry[UT_Index].IS_PDL);
//	XCATALOG_SetPropNumber(hCatalog, *phProgram,
//							E_XCATALOG_PROP_BOOKING_TYPE, TestEntry[UT_Index].booking_type);
//	XCATALOG_SetPropNumber(hCatalog, *phProgram,
//							E_XCATALOG_PROP_SERIES_ID, TestEntry[UT_Index].series_id);
//	XCATALOG_SetPropNumber(hCatalog, *phProgram,
//							E_XCATALOG_PROP_RATING, TestEntry[UT_Index].rating);
//	XCATALOG_SetPropChar(hCatalog, *phProgram, 
//							E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,TestEntry[UT_Index].stream_def);
//
//							
//}
//
//void Xdiag_ClearTestConfig(void)
//{
//	void* pos=0;
//	XCATALOG_RECORD_RES* pCat = 0;
//	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pos);
//	while(pCat != 0){
//		TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), pCat->m_nRowUniqueID);
//		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pos);
//	}
//	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID());
//	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID());
//	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID());
//}
//
//
//XSTATUS	Xdiag_SetTestConfig(void)
//{
//	XDEBUG_DEFINE_FUNC("Xdiag_SetTestConfig")
//	XSTATUS stat = XSTATUS_OK;
//	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
//	XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;
//	XCATALOG_RECORD_RES* pRecord = XNULL;
//	XUSHORT itr = 0;
//	
////	stat = CATALOG_OpenXDIAGCatalog (&hCatalog,XNULL,XNULL,"XDIAG_CATALOG");
//	stat = CATALOG_TR_STUB_OpenXDIAGCatalog(&hCatalog,XNULL,XNULL,"XDIAG_CATALOG");
//
//	if(stat == XSTATUS_OK)
//	{
//		XDEBUG_LOW_REPORT_1(0u, "Valid Catalog Handle %d",(XULONG)hCatalog );
//		for(itr = 0; itr < 349; itr++)
//		{
//			Xdiag_AddItem(hCatalog, pRecord, &hProgram, itr);
////			XCATALOG_FinishProcess(hCatalog,hProgram,XTRUE);
//		}
//	}
//	else
//	{
//		XDEBUG_LOW_REPORT_1(0u, "InValid Catalog Handle %d",(XLONG)hCatalog );
//	}
//
//	return stat;
//}