#include "XPSchedRecordConfig.h"

static int LastRecHandle = 1;

int XPSchedRecord_AddTestConfig(XCATHANDLE hCatalog,
								XPROGHANDLE hProgram,
								REC_RES_INFO* pRecInfo)
{
	XULONG prog_id = 0;

	XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
	pRecInfo->m_hRecord = LastRecHandle++;
	pRecInfo->m_nProgramID = prog_id;
	TEST_RESOURCE_AddEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), pRecInfo, sizeof(REC_RES_INFO));

	return pRecInfo->m_hRecord;
}

int XPSchedRecord_RemoveTestConfig(int hRecord)
{
	void* pPos = XNULL;
	REC_RES_INFO*  pRecord = XNULL;

	pRecord = REC_RES_FindEntry(hRecord, &pPos);
	if(pRecord != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(REC_RES_GetCompID(), REC_RES_GetTypeID(), pPos);
	}
}

void XPSchedRecord_ClearTestConfig(void)
{
	TEST_RESOURCE_ClearType(REC_RES_GetCompID(), REC_RES_GetTypeID());
}

/*
void REC_RES_SetTestConfig1(XCATHANDLE hCatalog,
							XPROGHANDLE hProgram)
{
	REC_RES_INFO rec;
	XULONG prog_id = 0;

	rec.m_hRecord = LastRecHandle++;

	XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
	rec.m_nProgramID = prog_id;
	TEST_RESOURCE_AddEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), &rec, sizeof(rec));
}

void REC_RES_StopRecording(XCATHANDLE hCatalog,
						   XPROGHANDLE hProgram)
{
	XULONG prog_id = 0;
	void* pos=0;
	REC_RES_INFO* pRec = 0;

	XCATALOG_GetPropNumber(hCatalog, hProgram, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);

	pRec = TEST_RESOURCE_GetFirstEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), &pos);
	while(pRec != 0)
	{
		if(prog_id == pRec->m_nProgramID)
		{
			TEST_RESOURCE_RemoveEntryByPos(REC_RES_GetCompID(), REC_RES_GetTypeID(), pos);

			return;
		}

		pRec = TEST_RESOURCE_GetNextEntry(REC_RES_GetCompID(), REC_RES_GetTypeID(), &pos);
	}

	return;
}
*/

