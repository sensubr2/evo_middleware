#include "PcdbXCatalogConfig.h"
#include "sqlite_xcatalog_sim_test_support.h"

XDEBUG_DEFINE_FILE("PcdbXCatalogConfig.c", PCDB);

//1292976000	= time in seconds

void Pcdb_AddItem(XCATHANDLE hCatalog, 
							XCATALOG_RECORD_RES* pRecord,
							XPROGHANDLE* phProgram, XUSHORT UT_Index)
{
	XDEBUG_DEFINE_FUNC(Pcdb_AddItem)
	void* pPos = XNULL;
    CTLG_ENTRY ctlg_entry;

    memset((void*)&ctlg_entry,0,sizeof(CTLG_ENTRY));

    ctlg_entry.prog_handle = 1000 - UT_Index;
    ctlg_entry.prog_id = 1000 + UT_Index;    
    ctlg_entry.start_time = TestEntry[UT_Index].start_time;
    ctlg_entry.duration = TestEntry[UT_Index].duration;
	ctlg_entry.event_genre = TestEntry[UT_Index].genre;
    ctlg_entry.isIpAsset= TestEntry[UT_Index].IS_PDL;
    ctlg_entry.booking_type = TestEntry[UT_Index].booking_type;
    ctlg_entry.series_id= TestEntry[UT_Index].series_id;
    ctlg_entry.parental_rating= TestEntry[UT_Index].rating;
    ctlg_entry.stream_def= TestEntry[UT_Index].stream_def;
    ctlg_entry.prop_flags = 0x55;
    ctlg_entry.event_title = EvntNam_arr[UT_Index];
    ctlg_entry.event_synopsis = Synopsis_arr[UT_Index];

    if(F_XBOOKING_STRATEGY_RECORD & (TestEntry[UT_Index].Booking_Strategy))
    {
        ctlg_entry.strategy_recored = XTRUE;
    }
    if(F_XBOOKING_STRATEGY_REMIND & TestEntry[UT_Index].Booking_Strategy)
    {
        ctlg_entry.strategy_remind = XTRUE;
    }
    if(F_XBOOKING_STRATEGY_FOREGROUND_REC & TestEntry[UT_Index].Booking_Strategy)
    {
        ctlg_entry.strategy_foreground= XTRUE;
    }

    SQLITE_XCATALOG_SIM_SetEntry(&ctlg_entry);

    *phProgram = ctlg_entry.prog_handle;
    
	XDEBUG_LOW_REPORT_1(0u, "New Program Handle Inserted : %d", *phProgram);
}

void Pcdb_ClearTestConfig(void)
{
	void* pos=0;
	XCATALOG_RECORD_RES* pCat = 0;
	pCat = TEST_RESOURCE_GetFirstEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pos);
	while(pCat != 0)
	{
		TEST_RESOURCE_FreeType(XCAT_RES_GetCatalogCompID(), pCat->m_nRowUniqueID);
		pCat = TEST_RESOURCE_GetNextEntry(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID(), &pos);
	}
	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetDataTypeID());
	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetRecordTypeID());
	TEST_RESOURCE_ClearType(XCAT_RES_GetCatalogCompID(), XCAT_RES_GetViewTypeID());
}


XSTATUS	Pcdb_SetTestConfig(void)
{
	XDEBUG_DEFINE_FUNC("Pcdb_SetTestConfig")
	XSTATUS stat = XSTATUS_OK;
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
	XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;
	XCATALOG_RECORD_RES* pRecord = XNULL;
	XUSHORT itr = 0;
	
//	stat = CATALOG_OpenPCDBCatalog (&hCatalog,XNULL,XNULL,"PCDB_CATALOG");
//	stat = CATALOG_TR_STUB_OpenPCDBCatalog(&hCatalog,XNULL,XNULL,"PCDB_CATALOG");

	if(stat == XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_1(0u, "Valid Catalog Handle %d",(XULONG)hCatalog );
		for(itr = 0; itr < 349; itr++)
		{
			Pcdb_AddItem(hCatalog, pRecord, &hProgram, itr);
//			XCATALOG_FinishProcess(hCatalog,hProgram,XTRUE);
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "InValid Catalog Handle %d",(XLONG)hCatalog );
	}

	return stat;
}


