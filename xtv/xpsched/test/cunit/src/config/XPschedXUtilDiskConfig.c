#include "XPSchedXUtilDiskConfig.h"

void XPSchedXUtilDisk_SetConfig(XUD_DISK* pDisk)
{
	void* pPos = XNULL;
	XUD_DISK* pExistingDisk = XNULL;

	pExistingDisk = XUD_RES_FindEntry(pDisk->drvString, &pPos);
	if(pExistingDisk != XNULL)
	{
		strncpy(pExistingDisk->drvString, pDisk->drvString, 20);
		pExistingDisk->DiskSize = pDisk->DiskSize;
		pExistingDisk->FreeSize = pDisk->FreeSize;
	}
	else
	{
		TEST_RESOURCE_AddEntry(XUD_RES_GetCompID(), XUD_RES_GetDiskTypeID(), pDisk, sizeof(XUD_DISK));
	}
}

XUD_DISK* XPSchedXUtilDisk_GetConfig(char* pDriveLetter)
{
	void* pPos = XNULL;

	return XUD_RES_FindEntry(pDriveLetter, &pPos);
}
void XPSchedXUtilDisk_ClearTestConfig(void)
{
	TEST_RESOURCE_ClearType(XUD_RES_GetCompID(), XUD_RES_GetDiskTypeID());
}



