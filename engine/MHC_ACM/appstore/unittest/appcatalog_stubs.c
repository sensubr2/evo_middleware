/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  Catalog management unit test
*  File Name           :  appcatalog_stubs.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  stubs to functions accessed by appcatalog.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>

#include "type.h"
#include "apitype.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"



/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	ptr = malloc(size);
	printf("\nstub:: allocated 0x%x\n",ptr);
	return ptr;
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing 0x%x\n",ptr);
	free(ptr);
}

/*following have been added to resolve linking errors.*/
STATUS DSMCCDataSource_DestroyFilteredCache(DSMCCDataSource* ds)
{
	return 0;
}
STATUS DSMCCDataSource_Read(DSMCCDataSource* ds, LONG startRecordIndex, ULONG numRecords)
{
	static int test_return_ok = 1;
	if(test_return_ok)
	{
		test_return_ok = 0;
		return 0;
	}
	else
	{
		test_return_ok = 1;
		return 1;
	}
}

STATUS DSMCCDataSource_Create(DSMCCDataSource** ds, UBYTE* uri)
{
	printf("\nstub:: DSMCCDataSource_Create\n");
	*ds = APIMalloc(sizeof(unsigned short));
	if(!(*ds))
	{
		*ds = NULL;
		return 1;
	}
	else
	{
		return 0;
	}
}

STATUS DSMCCDataSource_Open(DSMCCDataSource* ds, ULONG numRecordsToReturn)
{
	static int test_return_ok = 1;
	if(test_return_ok)
	{
		test_return_ok = 0;
		return OK;
	}
	else
	{
		test_return_ok = 1;
		return ERROR;
	}
}
STATUS DSMCCDataSource_Destroy(DSMCCDataSource* ds)
{

	printf("\nstub:: DSMCCDataSource_Destroy\n");
        APIFree(ds);
        return 0;

}
/*void DSMCCDATASource_updatePaitVersionCheckStatus(unsigned short status)
{
}*/

STATUS LocalDataSource_Open()
{
	static int test_return_ok = 0;
	STATUS status = 1;

	switch(test_return_ok)
		{
		case 0:
			status = 0;
			break;
		case 1:
			status = 5;
			break;
		case 2:
			status = 4;
			break;
		case 3:
			status = 6;
			break;
		}

	test_return_ok++;
	if(test_return_ok == 5)
		 test_return_ok = 0;

	return status;
}
STATUS LocalDataSource_Close()
{
	return 0;
}
STATUS LocalDataSource_Read(AppCatalog* catalog,LONG startRecordIndex,ULONG numRecords, ULONG* numInvalidApps)
{
	static int test_return_ok = 1;
	if(test_return_ok)
	{
		test_return_ok = 0;
		return 0;
	}
	else
	{
		test_return_ok = 1;
		return 1;
	}
}
STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps)
{
	static int test_return_ok = 1;
	if(test_return_ok)
	{
		test_return_ok = 0;
		return 0;
	}
	else
	{
		test_return_ok = 1;
		return 1;
	}
}
STATUS CreatePaitXMLbuffer(ApplicationInfo **appInfo, UBYTE paitVersion, UBYTE * diaginfo_buffer, USHORT buffer_size, USHORT count)
{
	static int test_return_ok = 1;
	if(test_return_ok)
	{
		test_return_ok = 0;
		return 0;
	}
	else
	{
		test_return_ok = 1;
		return 1;
	}
}

STATUS GetStoredPAITVersion(unsigned char* version)
{
	return 0;
}

STATUS AppInfo_Destroy(ApplicationInfo* appInfo)
{
	printf("\nstub:: AppInfo_Destroy\n");
	APIFree(appInfo);
	return 0;
}

STATUS APPMGRInvokeOperation(unsigned long opId, void *data)
{
	return 0;
}

STATUS APISendSelfEvent (unsigned long event, void *payload, int payload_length)
{
	return 0;
}

STATUS LocalDataSource_DestroyFilteredCache(LocalDataSource* source)
{
	return 0;
}

STATUS LocalDataSource_DeleteOrphanFiles()
{
	return 0;
}

STATUS DownloadManager_Clean(void)
{
	return 0;
}

STATUS DownloadManager_DownloadApps(ApplicationInfo **appInfoList, ULONG numberOfAppInfos, BOOLEAN transanctionMode)
{
	return 0;
}

STATUS HTTPDataSource_Open(HTTPDataSource* ds, ULONG numRecordsToReturn, ULONG requestID)
{
	static x = 1;
	if(x)
	{
		printf("HTTPDataSource_Open fails\n");
		x = 0;
		return ERROR;
	}
	else
	{
		printf("HTTPDataSource_Open succeeds\n");
		return OK;
	}
}

void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status)
{
}

STATUS HTTPDataSource_Create(HTTPDataSource** ds, UBYTE* uri)
{
	static int i = 1;
	if(i)
	{
		i = 0;
		printf("HTTPDataSource_Create fails\n");
		return ERROR;
	}
	else
	{
		*ds = APIMalloc(sizeof(HTTPDataSource));
		printf("HTTPDataSource_Create succeeds\n");
		return OK;
	}
}

STATUS HTTPDataSource_Destroy(HTTPDataSource* ds)
{
}

ListError AppInfoList_GetElementAtIndex(AppInfoList * list, LONG idx, ApplicationInfo **appInfo)
{
	ApplicationInfo tmpAppInfo;
	memset(&tmpAppInfo,0,sizeof(ApplicationInfo));
	tmpAppInfo.providerID = 0xFFFF;
	tmpAppInfo.appID = 100;
	tmpAppInfo.version = "2.1";

	if(appInfo)
	{
		*appInfo = &tmpAppInfo;
		printf("AppInfoList_GetElementAtIndex [%p]\n",*appInfo);
	}
	
	return LIST_OK;
}