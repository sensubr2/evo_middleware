#include "XPSchedXCatalogConfig.h"

#include "ctlg.h"

static void XPSchedCatalog_SetTestConfigOneDisk();

static void XPSchedCatalog_SetTestConfigTwoDisks();


void XPSchedCatalog_SetTestConfig(XPSCHED_TEST_CATALOG_CONFIG eConfig)
{
	switch(eConfig)
	{
	case XPSCHED_TEST_CATALOG_CONFIG_TEST_ONE_DISK:
		XPSchedCatalog_SetTestConfigOneDisk();
		break;
	case XPSCHED_TEST_CATALOG_CONFIG_TEST_TWO_DISKS:
		XPSchedCatalog_SetTestConfigTwoDisks();
		break;
	}
}

void XPSchedCatalog_AddItem(XCATHANDLE hCatalog, 
							XCATALOG_RECORD_RES* pRecord,
							XPROGHANDLE* phProgram)
{
	void* pPos = XNULL;
	XCATALOG_RECORD_RES* pNewRecord = XNULL;

	XCATALOG_AddItem(hCatalog, phProgram,0,0,0,0);

	if(pRecord != XNULL)
	{
		pNewRecord = XCAT_RES_FindRecord(*phProgram, &pPos);
		if(pNewRecord != XNULL)
		{
			pNewRecord->m_bDeleted = pRecord->m_bDeleted;
			pNewRecord->m_bRBItem = pRecord->m_bRBItem;
		}
	}
	XCATALOG_SetPropNumber(hCatalog, *phProgram, E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_USER);
	XCATALOG_SetPropString(hCatalog, *phProgram, E_XCATALOG_PROP_DISK_LABEL, "INTERNAL.DSK");
	XCATALOG_SetPropBool(hCatalog, *phProgram, E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, XFALSE);
	XCATALOG_SetPropNumber(hCatalog, *phProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORD);
	XCATALOG_SetPropNumber(hCatalog, *phProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 0);
	XCATALOG_SetPropNumber(hCatalog, *phProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_TO_RECORD);
	XCATALOG_SetPropNumber(hCatalog, *phProgram, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL);
	XCATALOG_SetPropBool(hCatalog, *phProgram, E_XCATALOG_PROP_IS_QUOTA_RESERVED	, XFALSE);
	XCATALOG_SetPropBool(hCatalog, *phProgram, E_XCATALOG_PROP_IS_FAILED	, XFALSE);
	XCATALOG_SetPropBool(hCatalog, *phProgram, E_XCATALOG_PROP_RB_SIZE_COUNTED, XFALSE);
}

XCATALOG_RECORD_RES* XPSchedCatalog_GetItem(XCATHANDLE hCatalog, 
											XPROGHANDLE hProgram)
{
	void* pPos = XNULL;
	return XCAT_RES_FindRecord(hProgram, &pPos);
}

void XPSchedCatalog_ChangeItem(XCATHANDLE hCatalog, 
							   XPROGHANDLE hProgram,
							   XCATALOG_RECORD_RES* pRecord)
{
	void* pPos = XNULL;
	XCATALOG_RECORD_RES* pExistingRecord = XNULL;

	pExistingRecord = XCAT_RES_FindRecord(hProgram, &pPos);
	if(pExistingRecord != XNULL)
	{
		pExistingRecord->m_bDeleted = pRecord->m_bDeleted;
		pExistingRecord->m_bRBItem = pRecord->m_bRBItem;
		pExistingRecord->m_nProgramSize = pRecord->m_nProgramSize;
	}
}

void XPSchedCatalog_ClearTestConfig(void)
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


static void XPSchedCatalog_SetTestConfigOneDisk()
{
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
	XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;
	XCATALOG_RECORD_RES* pRecord = XNULL;
	char* disk_label="INTERNAL.DSK";

	CATALOG_OpenPSCCatalog (&hCatalog,XNULL,XNULL,"PSC");

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1250000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1100000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1980000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 840000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1480000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);

	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_NETWORK);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1078000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ILLEGAL);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED);
	
	XPSchedCatalog_AddItem(hCatalog, pRecord, &hProgram);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_RECORDED);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_SIZE_KB, 1520000);
	XCATALOG_SetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, E_XRECORD_BOOKING_STATUS_ENDED);
}

static void XPSchedCatalog_SetTestConfigTwoDisks()
{
	XPSchedCatalog_SetTestConfigOneDisk();
}

