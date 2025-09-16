#include "XPSchedRBConfig.h"

static RB_HANDLE hLastHandle = 1;

RB_HANDLE XPSchedRB_AddTestConfig(RB_RES_INFO* pInfo)
{
	pInfo->handle = hLastHandle++;

	TEST_RESOURCE_AddEntry(RB_RES_GetCompID(), RB_RES_GetTypeID(), pInfo, sizeof(RB_RES_INFO));

	return pInfo->handle;
}

void XPSchedRB_SetTestConfig(RB_RES_INFO* pInfo)
{
	void* pPos = XNULL;
	RB_RES_INFO* pExistingRB = XNULL;

	pExistingRB = RB_RES_FindEntry(pInfo->handle, &pPos);
	
	if(pExistingRB != XNULL)
	{
		pExistingRB->m_nTotalSize = pInfo->m_nTotalSize;
		strncpy(pExistingRB->m_pcDisklabel, pInfo->m_pcDisklabel, 14);
	}
}

RB_RES_INFO*  XPSchedRB_GetTestConfig(RB_HANDLE hRB)
{
	void* pPos = XNULL;

	return RB_RES_FindEntry(hRB, &pPos);
}

void XPSchedRB_RemoveTestConfig(RB_HANDLE hRB)
{
	void* pPos = XNULL;
	RB_RES_INFO* pExistingRB = XNULL;

	pExistingRB = RB_RES_FindEntry(hRB, &pPos);
	
	if(pExistingRB != XNULL)
	{
		TEST_RESOURCE_RemoveEntryByPos(RB_RES_GetCompID(), RB_RES_GetTypeID(), pPos);
	}
}

void XPSchedRB_ClearTestConfig(void)
{
	TEST_RESOURCE_ClearType(RB_RES_GetCompID(), RB_RES_GetTypeID());
}

