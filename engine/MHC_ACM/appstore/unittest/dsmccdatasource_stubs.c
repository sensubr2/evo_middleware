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
*  Task/Module Name    :  dsmcc datasource unit test
*  File Name           :  dsmccdatasource_stubs.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  stubs for API calls made outside dsmccdatasource.c.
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
#include <stdlib.h>
#include <string.h>
#include "CUnit.h"


#include "type.h"
#include "apitype.h"
#include "api_ieng.h"


#include "api_ffs.h"
#include "appinfo.h"
#include "appcatalog.h"
#include "datasource.h"
#include "dsmccdatasource_stubs.h"
#include "serviceaccesslayer.h"

static BOOLEAN failMalloc = FALSE;
static TestID currentTestID = TestID_None;
static BOOLEAN srgStatus = FALSE;
static BOOLEAN isPaitStored = FALSE;
static BOOLEAN failGetElementAtIndex = FALSE;
static ListError filterElementsStatus = LIST_OK;
static ApplicationInfo appInfoArr[2] = {0};

void* APIMalloc(unsigned int size);
void APIFree(void *ptr);

/*essential*/
void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	if(failMalloc)
	{
		printf("\nstub:: not allocating memory\n");
	}
	else
	{
		ptr = (void *)malloc(size);
		printf("\nstub:: allocated 0x%x\n",ptr);
	}
	return ptr;
}
void APIFree(void *ptr)
{
	printf("\nstub:: freeing 0x%x\n",ptr);
	free(ptr);
}

void resetAllCounts(StubsCount *stubsCount)
{
	currentTestID = TestID_None;
	failMalloc = FALSE;
	srgStatus = FALSE;
	isPaitStored = FALSE;
	failGetElementAtIndex = FALSE;
	filterElementsStatus = LIST_OK;
	if(stubsCount)
	{
		currentTestID = stubsCount->testID;
		failMalloc = stubsCount->failMalloc;
		srgStatus = stubsCount->srgStatus;
		isPaitStored = stubsCount->isPaitStored;
		failGetElementAtIndex = stubsCount->failGetElementAtIndex;
		filterElementsStatus = stubsCount->filterElementsStatus;
	}

}

ListError AppInfoList_Destroy(AppInfoList** list)
{
	return LIST_OK;
}

STATUS AppCatalog_SendEvent(ULONG event, CatalogPageData pageData)
{
	printf("AppCatalog_SendEvent, event %d\n",(event - EV_APPCATALOG_PAGE_ACQUIRED));
	switch(event)
	{
		case EV_APPCATALOG_PAGE_START:
		case EV_APPCATALOG_PAGE_NOT_ACQUIRED:
		case EV_APPCATALOG_PAGE_END:
			printf("1.AppCatalog_SendEvent pageData.length %d, pageData.appInfo %x\n",pageData.length,pageData.appInfo);
			CU_ASSERT_EQUAL(pageData.length, 0);
			CU_ASSERT_PTR_NULL(pageData.appInfo);
			break;
		case EV_APPCATALOG_PAGE_ACQUIRED:
			printf("2.AppCatalog_SendEvent pageData.length %d, pageData.appInfo %x\n",pageData.length,pageData.appInfo);
			CU_ASSERT_EQUAL(pageData.length, 2);
			CU_ASSERT_PTR_NOT_NULL(pageData.appInfo);
			break;
	}
	return OK;
}

ListError AppInfoList_Create(AppInfoList** list)
{
	return LIST_OK;
}

ListError AppInfoList_FilterElements(AppDataSource dataSource, appCatalogFilter* appCatalogFilterParam)
{
	return filterElementsStatus;
}

ListError AppInfoList_GetElementAtIndex(AppInfoList* list, LONG idx, ApplicationInfo** appInfo)
{
	printf("AppInfoList_GetElementAtIndex\n");
	if(failGetElementAtIndex || idx>=3)
	{
		printf("returning NULL, failGetElementAtIndex %d, idx %d\n",failGetElementAtIndex,idx);
		*appInfo = NULL;
	}
	else
	{
		printf("idx %d\n",idx);
		if(idx < 3)
		{
			*appInfo = &(appInfoArr[idx-1]);
			printf("*appInfo %x\n",*appInfo);
		}
	}
	return LIST_OK;
}

ListError AppInfoList_SetCurrentPointerIndex(AppInfoList* list, ULONG idx)
{
	return LIST_OK;
}

ListError AppInfoList_GetCurrentElement(AppInfoList* list, ApplicationInfo** appInfo)
{
	return LIST_OK;
}

ListError AppInfoList_IncrementCurrentPointer(AppInfoList* list)
{
	return LIST_OK;
}

STATUS SAL_RequestService(SalRequestData* reqData)
{
	STATUS status = OK;
	SalTuneRequestData *tReqData = NULL;
	SalFileAcquireRequestData *fAcquireReqData = NULL;
	/*asserts for tune requests here.*/
	if(TestID_Open == currentTestID)
	{
		status = ERROR;
		if(reqData)
		{
			status = OK;
			tReqData = (SalTuneRequestData*)reqData;
			CU_ASSERT_STRING_EQUAL(tReqData->dvbUrl, "dvb://a.b.c/");
			CU_ASSERT_EQUAL(tReqData->client, CLIENT_DSMCC_DATASOURCE);
			CU_ASSERT_EQUAL(tReqData->type, REQUEST_SERVICE_TUNE);
		}
	}
	else if(TestID_HandleSALReply == currentTestID)
	{
		fAcquireReqData = (SalFileAcquireRequestData*) reqData;
		CU_ASSERT_EQUAL(fAcquireReqData->client, CLIENT_DSMCC_DATASOURCE);
		CU_ASSERT_EQUAL(fAcquireReqData->type, REQUEST_ACQUIRE_DSMCC_FILE);
		if(strstr(fAcquireReqData->fileName,"file:/"))
		{
			CU_ASSERT_STRING_EQUAL(fAcquireReqData->fileName, "file:/STB_FFS/PAIT/pait.xml");
		}
		else
		{
			CU_ASSERT_STRING_EQUAL(fAcquireReqData->fileName, "pait.xml");
		}
	}
	return status;
}

STATUS SAL_GetSRGStatus(BOOLEAN *status)
{
	*status = srgStatus;
	return OK;
}

BOOLEAN PAIT_checkVersion(UBYTE* paitData)
{
	return isPaitStored;
}

void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength)
{
	return;
}

STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData)
{
	return OK;
}

ListError AppInfoList_GetNumElements(AppInfoList* list,ULONG* data)
{
	return LIST_OK;
}

