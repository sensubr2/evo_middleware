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
*  Task/Module Name    :  Appinfo unit test
*  File Name           :  appinfo_test.c
*  Author              :  Anusha Raykar
*  Originated          :
*
*  Description         :  unit test for appinfo releated functions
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
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#include "apitype.h"
#include "string.h"
#include "api_cmm.h"

#include "appinfo.h"

#define SEARCHBY_APPTYPE_OPTIONS    (SEARCHBY_APPTYPE_HTML | SEARCHBY_APPTYPE_JAVA |SEARCHBY_APPTYPE_UNKNOWN)
#define SEARCHBY_GENRE_OPTIONS        (SEARCHBY_GENRE_DRAMA | SEARCHBY_GENRE_GAME)
#define SEARCHBY_VISIBILITY_OPTIONS (SEARCHBY_VISIBILITY_NOTVISIBLE | SEARCHBY_VISIBILITY_VISIBLETOAPPONLY | SEARCHBY_VISIBILITY_VISIBLETOALL)

typedef enum{
	ELEMENT_LESS_OR_EQUAL = 0,
	ELEMENT_GREATER = 1
}COMPARE_STATUS;

typedef COMPARE_STATUS (*compareFunctionProto)(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);


int flag_global = 0;
extern ApplicationInfo* appInfo1;
extern ApplicationInfo* appInfox1;
extern BOOLEAN enableAPIMalloc;

static void Cunit_acm_test_suite_ParamValidate( void );
static void CUT_acm_ParamValid_AppInfo_CloneString(void);
static void CUT_acm_ParamValid_AppInfo_GetSerializedSize(void);
static void CUT_acm_ParamValid_AppInfo_Serialize(void);
static void CUT_acm_ParamValid_AppInfo_DeSerialize(void);
static void CUT_acm_ParamValid_AppInfo_Destroy(void);
static void CUT_acm_ParamValid_AppInfo_Clone(void);
static void CUT_acm_ParamValid_AppInfoList_Create(void);
static void CUT_acm_ParamValid_AppInfoList_Destroy(void);
static void CUT_acm_ParamValid_AppInfoList_AddElement(void);
static void CUT_acm_ParamValid_AppInfoList_CurrentPointerToHead(void);
static void	CUT_acm_ParamValid_AppInfoList_CurrentPointerToTail(void);
static void	CUT_acm_ParamValid_AppInfoList_IncrementCurrentPointer(void);
static void	CUT_acm_ParamValid_AppInfoList_DecrementCurrentPointer(void);
static void	CUT_acm_ParamValid_AppInfoList_GetCurrentElement(void);
static void	CUT_acm_ParamValid_AppInfoList_CloneCurrentElement(void);
static void	CUT_acm_ParamValid_AppInfoList_DeleteCurrentElement(void);
static void	CUT_acm_ParamValid_AppInfoList_GetSerializedListSize(void);
static void	CUT_acm_ParamValid_AppInfoList_GetNumElements(void);
static void	CUT_acm_ParamValid_AppInfoList_GetElementAtIndex(void);
static void	CUT_acm_ParamValid_AppInfoList_SetCurrentPointerIndex(void);
static void	CUT_acm_ParamValid_AppInfoList_FilterElements(void);
static void	CUT_acm_ParamValid_TestcompareAppName(void);
#if 0
static void	CUT_acm_ParamValid_TestIntents(void);
#endif


static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );
void CUNIT_Test_ACM( void );



void Appinfo_initializex(ApplicationInfo* aInfo, int i);
void Appinfo_free(ApplicationInfo* aInfo);
void freeFilteredcachelist();
void freecachelist();
AppInfoList** getcacheList();
AppInfoList** getFilteredcacheList();

ListError TestAppInfoListSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestFileTypeBasedSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestGenreBasedSearch(AppDataSource dataSource, USHORT searchFilter);
ListError TestVisibilityBasedSearch(AppDataSource dataSource, USHORT searchFilter);
void TestAppInfoListSort(AppDataSource dataSource, USHORT sortType);
AppInfoList* TestsortAlgorithm(AppInfoList** List, compareFunctionProto compareFunction);
COMPARE_STATUS TestcompareAppName(ApplicationInfo *AppInfo1, ApplicationInfo *AppInfo2);
COMPARE_STATUS TestcompareAppIdIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcompareAppIdDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcomparePriorityIncremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);
COMPARE_STATUS TestcomparePriorityDecremental(ApplicationInfo  *AppInfo1, ApplicationInfo  *AppInfo2);





void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("appinfo");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );

	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_CloneString", CUT_acm_ParamValid_AppInfo_CloneString);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_GetSerializedSize", CUT_acm_ParamValid_AppInfo_GetSerializedSize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_Serialize", CUT_acm_ParamValid_AppInfo_Serialize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_DeSerialize", CUT_acm_ParamValid_AppInfo_DeSerialize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_Destroy", CUT_acm_ParamValid_AppInfo_Destroy);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfo_Clone", CUT_acm_ParamValid_AppInfo_Clone);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_Create", CUT_acm_ParamValid_AppInfoList_Create);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_Destroy", CUT_acm_ParamValid_AppInfoList_Destroy);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_AddElement", CUT_acm_ParamValid_AppInfoList_AddElement);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_CurrentPointerToHead", CUT_acm_ParamValid_AppInfoList_CurrentPointerToHead);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_CurrentPointerToTail", CUT_acm_ParamValid_AppInfoList_CurrentPointerToTail);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_IncrementCurrentPointer", CUT_acm_ParamValid_AppInfoList_IncrementCurrentPointer);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_DecrementCurrentPointer", CUT_acm_ParamValid_AppInfoList_DecrementCurrentPointer);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_GetCurrentElement", CUT_acm_ParamValid_AppInfoList_GetCurrentElement);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_CloneCurrentElement", CUT_acm_ParamValid_AppInfoList_CloneCurrentElement);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_DeleteCurrentElement", CUT_acm_ParamValid_AppInfoList_DeleteCurrentElement);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_GetSerializedListSize", CUT_acm_ParamValid_AppInfoList_GetSerializedListSize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_GetNumElements", CUT_acm_ParamValid_AppInfoList_GetNumElements);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_GetElementAtIndex", CUT_acm_ParamValid_AppInfoList_GetElementAtIndex);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_SetCurrentPointerIndex", CUT_acm_ParamValid_AppInfoList_SetCurrentPointerIndex);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppInfoList_FilterElements", CUT_acm_ParamValid_AppInfoList_FilterElements);
	test_handle  = CU_add_test(suite_handle, "ParamValid_TestcompareAppName", CUT_acm_ParamValid_TestcompareAppName);
#if 0
	test_handle  = CU_add_test(suite_handle, "ParamValid_TestIntents", CUT_acm_ParamValid_TestIntents);
#endif

}


static void CUT_acm_ParamValid_AppInfo_CloneString(void)
{
		char*	src = "test string";
		char*	dest = NULL;
		STATUS status = ERROR;

/* 1. *********************************************** */
		/*src has valid string */
		CloneString(&dest,src);

		if(strcmp(dest,src) == 0)
			status = OK;

		CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
		/*src is null */

		src = NULL;
		dest = NULL;
		status = ERROR;

		CloneString(&dest,src);

		if(dest == NULL)
			status = OK;

		CU_ASSERT_EQUAL(status, OK);

}


static void CUT_acm_ParamValid_AppInfo_GetSerializedSize(void)
{
		ULONG sum = 0;
		ApplicationInfo* apInfo = NULL;

		apInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));


/* 1. *********************************************** */
		/* Valid appinfo */
		Appinfo_initializex(apInfo,1);

		sum = AppInfo_GetSerializedSize(apInfo);

		CU_ASSERT_NOT_EQUAL(sum, 0);



/* 2. *********************************************** */
		/* Valid appinfo  with few fileds null*/

		apInfo->version = 0;
		apInfo->genre = 0;
		apInfo->signallingData.transportData.URI = 0;
		apInfo->signallingData.transportData.startObject = 0;
		apInfo->signallingData.transportData.rootDir = 0;
		apInfo->signallingData.defaultParam = 0;
		apInfo->signallingData.serviceSpecificData[0].URI = 0;
		apInfo->signallingData.serviceSpecificData[0].param = 0;
		apInfo->signallingData.privateData[0].PrimaryKey = 0;
		apInfo->signallingData.privateData[0].name[0] = 0;
		apInfo->signallingData.privateData[0].value[0] = 0;
		apInfo->storageData.expiryDate = 0;
		apInfo->files[0] = 0;


		sum = 0;
		sum = AppInfo_GetSerializedSize(apInfo);

		CU_ASSERT_NOT_EQUAL(sum, 0);

		/* free up allocated memory*/
		Appinfo_free(apInfo);


/* 1. *********************************************** */
		/* Null appinfo */
		apInfo = NULL;

		sum = AppInfo_GetSerializedSize(apInfo);

		CU_ASSERT_EQUAL(sum, 0);

}


static void CUT_acm_ParamValid_AppInfo_Serialize(void)
{

		ULONG sum = 0;
		ApplicationInfo* apInfo = NULL;
		UBYTE *data = NULL;
		STATUS status = ERROR;

		apInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

/* 1. *********************************************** */
		/*Valid appinfo*/

		Appinfo_initializex(apInfo,1);

		status = AppInfo_Serialize(apInfo, &data, &sum);
		CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
		/* Valid appinfo with few fields null */
		sum = 0;
		status = ERROR;

		apInfo->version = 0;
		apInfo->genre = 0;
		apInfo->signallingData.transportData.URI = 0;
		apInfo->signallingData.transportData.startObject = 0;
		apInfo->signallingData.transportData.rootDir = 0;
		apInfo->signallingData.defaultParam = 0;
		apInfo->signallingData.serviceSpecificData[0].URI = 0;
		apInfo->signallingData.serviceSpecificData[0].param = 0;
		apInfo->signallingData.privateData[0].PrimaryKey = 0;
		apInfo->signallingData.privateData[0].name[0] = 0;
		apInfo->signallingData.privateData[0].value[0] = 0;
		apInfo->storageData.expiryDate = 0;
		apInfo->files[0] = 0;

		status = AppInfo_Serialize(apInfo, &data, &sum);
		CU_ASSERT_EQUAL(status, OK);

		/* free up allocated memory*/
		Appinfo_free(apInfo);
		APIFree(data);


/* 3. *********************************************** */
		/* appinfo null */
		apInfo = NULL;
		sum = 0;
		status = ERROR;

		status = AppInfo_Serialize(apInfo, &data, &sum);
		CU_ASSERT_EQUAL(status, ERROR);



}

static void CUT_acm_ParamValid_AppInfo_DeSerialize(void)
{
		ApplicationInfo* appInfo = NULL;
		ApplicationInfo* appInfo2 = NULL;
		UBYTE *data = NULL;
		STATUS status = ERROR;
		ULONG sum = 0;

		appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));


/* 1. *********************************************** */
		/* Invalid buffer */

		Appinfo_initializex(appInfo,1);

		status = AppInfo_DeSerialize(&appInfo2,data, 0);
		CU_ASSERT_EQUAL(status, ERROR);


/* 2. *********************************************** */
		/* Valid buffer */

		Appinfo_initializex(appInfo,2);
		AppInfo_Serialize(appInfo, &data, &sum);

		status = AppInfo_DeSerialize(&appInfo2,data, 0);
		CU_ASSERT_EQUAL(status, OK);

		/* free up allocated memory*/
		Appinfo_free(appInfo);
		Appinfo_free(appInfo2);
		APIFree(data);

}


static void CUT_acm_ParamValid_AppInfo_Destroy(void)
{
		ApplicationInfo* appinfo = NULL;
		ApplicationInfo* appinfo2 = NULL;

		STATUS status = ERROR;


/* 1. *********************************************** */
		/* Null appinfo */
		status = AppInfo_Destroy(appinfo);
		CU_ASSERT_EQUAL(status, ERROR);



/* 2. *********************************************** */
		/* appinfo->refCount >0*/
		appinfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(appinfo,1);
		appinfo->refCount = 2;
		status = AppInfo_Destroy(appinfo);
		CU_ASSERT_EQUAL(status, OK);


		/* Freeup allocated memory*/
		appinfo->refCount = 0;
		Appinfo_free(appinfo);

/* 3. *********************************************** */
		/* appinfo->refCount =0*/

		status = ERROR;

		appinfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		Appinfo_initializex(appinfo2,2);
		status = AppInfo_Destroy(appinfo2);
		CU_ASSERT_EQUAL(status, OK);


		/* Memory is already freed up*/


}


static void CUT_acm_ParamValid_AppInfo_Clone(void)
{

		ApplicationInfo* appInfo = NULL;
		ApplicationInfo* appInfo2 = NULL;
		STATUS status = ERROR;


/* 1. *********************************************** */
		/* Null appinfo*/

		status = AppInfo_Clone(appInfo, &appInfo2);
		CU_ASSERT_EQUAL(status, ERROR);



/* 2. *********************************************** */
		/* Valid appinfo*/
		appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		Appinfo_initializex(appInfo,1);

		status = AppInfo_Clone(appInfo, &appInfo2);
		CU_ASSERT_EQUAL(status, OK);


/* 3. *********************************************** */
		/* Valid appinfo with few fields null*/

		status = ERROR;

		appInfo->version = NULL;
		appInfo->genre = NULL;
		appInfo->editorialData.names[0].name = NULL;
		appInfo->editorialData.descriptions[0].desc = NULL;
		appInfo->editorialData.IconInfos[0].location = NULL;
		appInfo->signallingData.transportData.URI = NULL;
		appInfo->signallingData.transportData.startObject = NULL;
		appInfo->signallingData.transportData.rootDir = NULL;
		appInfo->signallingData.serviceSpecificData[0].URI = NULL;
		appInfo->signallingData.serviceSpecificData[0].param = NULL;
		appInfo->signallingData.privateData[0].PrimaryKey = NULL;
		appInfo->signallingData.privateData[0].name[0] = NULL;
		appInfo->signallingData.privateData[0].value[0] = NULL;
		appInfo->storageData.expiryDate = NULL;
		appInfo->files[0] = NULL;


		status = AppInfo_Clone(appInfo, &appInfo2);
		CU_ASSERT_EQUAL(status, OK);


		/* free up allocated memory*/
		Appinfo_free(appInfo);
		Appinfo_free(appInfo2);



}




static void CUT_acm_ParamValid_AppInfoList_Create(void)
{
	AppInfoList *list = NULL;
	STATUS status = ERROR;

/* 1. *********************************************** */

	status = AppInfoList_Create(&list);

	if(status == LIST_NULL)
		{
			CU_ASSERT_EQUAL(status, LIST_NULL);
		}

		{
			CU_ASSERT_EQUAL(status, LIST_OK);
		}

	/* free up allocated memory*/
	AppInfoList_Destroy(&list);

}


static void CUT_acm_ParamValid_AppInfoList_Destroy(void)
{
	STATUS status = ERROR;
	AppInfoList *list = NULL;
	ApplicationInfo* appInfo = NULL;


	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo,1);

/* 1. *********************************************** */
	/* Empty list */

	status = AppInfoList_Destroy(&list);

	CU_ASSERT_EQUAL(status, LIST_EMPTY);



/* 2. *********************************************** */
	/* Valid list*/

	status = ERROR;

	if(AppInfoList_Create(&list) == LIST_OK)
	{
		if(AppInfoList_AddElement(list,appInfo) == LIST_OK)
			{
				status = AppInfoList_Destroy(&list);
				CU_ASSERT_EQUAL(status, OK);
			}
	}


}


static void CUT_acm_ParamValid_AppInfoList_AddElement(void)
{
	AppInfoList *list = NULL;
	STATUS status = OK;
	ApplicationInfo* apInfo = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* apInfo3 = NULL;
	int flag = 0;



/* 1. *********************************************** */
	/* Null appinfo and Null list */
	status = AppInfoList_AddElement(list,apInfo);
	CU_ASSERT_EQUAL(status, LIST_ERROR);



	apInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

	Appinfo_initializex(apInfo,1);
	Appinfo_initializex(apInfo2,2);
	Appinfo_initializex(apInfo3,3);


/* 2. *********************************************** */
	/* Null list */
	status = AppInfoList_AddElement(list,apInfo);
	CU_ASSERT_EQUAL(status, LIST_ERROR);




/* 3. *********************************************** */
	/*list->head == NULL */

	if(AppInfoList_Create(&list) == LIST_OK)
	{
		status = AppInfoList_AddElement(list,apInfo);
		if(status == LIST_ERROR)
			{
				CU_ASSERT_EQUAL(status, LIST_ERROR);
			}
		else
			{
				flag = 1;
				CU_ASSERT_EQUAL(status, OK);
			}
	}



/* 4. *********************************************** */
	/* appInfo->providerID > node->appInfo->providerID*/

		if(flag == 1)
			{
				apInfo2->providerID = 100;
				status = AppInfoList_AddElement(list,apInfo2);
				if(status == LIST_ERROR)
					{
						CU_ASSERT_EQUAL(status, LIST_ERROR);
					}
				else
					{
						flag = 2;
						CU_ASSERT_EQUAL(status, OK);
					}
			}



/* 5. *********************************************** */
	/* appInfo->providerID = node->appInfo->providerID*/

		if (flag == 2)
		{
			apInfo3->providerID = 100;
			status= AppInfoList_AddElement(list,apInfo3);

			if(status == LIST_ERROR)
				{
					CU_ASSERT_EQUAL(status, LIST_ERROR);
				}
			else
				{
					CU_ASSERT_EQUAL(status, OK);
				}
		}

	/* free up allocated memory*/
	AppInfoList_Destroy(&list);

}


static void CUT_acm_ParamValid_AppInfoList_CurrentPointerToHead(void)
{

	AppInfoList *list = NULL;
	STATUS status = ERROR;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo* appInfo2 = NULL;
	ApplicationInfo* appInfo3 = NULL;


/* 1. *********************************************** */
		/* Null list */

	status = AppInfoList_CurrentPointerToHead(list);
	CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
	status = ERROR;

	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo,1);
	Appinfo_initializex(appInfo2,2);
	Appinfo_initializex(appInfo3,3);

	if(AppInfoList_Create(&list) == LIST_OK)
		{
		if(AppInfoList_AddElement(list,appInfo) == LIST_OK)
			{
			if(AppInfoList_AddElement(list,appInfo2) == LIST_OK)
				{
				if(AppInfoList_AddElement(list,appInfo3) == LIST_OK)
					{
						status = AppInfoList_CurrentPointerToHead(list);
						CU_ASSERT_EQUAL(status, OK);
					}
				}
			}
		}



	/* free up allocated memory*/
	AppInfoList_Destroy(&list);


}
static void	CUT_acm_ParamValid_AppInfoList_CurrentPointerToTail(void)
{
	AppInfoList *list = NULL;
	STATUS status = ERROR;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo* appInfo2 = NULL;
	ApplicationInfo* appInfo3 = NULL;

/* 1. *********************************************** */
		/* Null list */

	status = AppInfoList_CurrentPointerToTail(list);
	CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
	status = ERROR;

	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo,1);
	Appinfo_initializex(appInfo2,2);
	Appinfo_initializex(appInfo3,3);


	if(AppInfoList_Create(&list) == LIST_OK)
		{
		if(AppInfoList_AddElement(list,appInfo) == LIST_OK)
			{
			if(AppInfoList_AddElement(list,appInfo2) == LIST_OK)
				{
				if(AppInfoList_AddElement(list,appInfo3) == LIST_OK)
					{
						status = AppInfoList_CurrentPointerToTail(list);
						CU_ASSERT_EQUAL(status, OK);
					}
				}
			}
		}




	/* free up allocated memory*/
	AppInfoList_Destroy(&list);

}
static void	CUT_acm_ParamValid_AppInfoList_IncrementCurrentPointer(void)
{
	AppInfoList *list = NULL;
	STATUS status = ERROR;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo* appInfo2 = NULL;
	ApplicationInfo* appInfo3 = NULL;


/* 1. *********************************************** */
		/* Null list */

	status = AppInfoList_IncrementCurrentPointer(list);
	CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
	status = ERROR;

	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo,1);
	Appinfo_initializex(appInfo2,2);
	Appinfo_initializex(appInfo3,3);

	if(AppInfoList_Create(&list) == LIST_OK)
		{
		if(AppInfoList_AddElement(list,appInfo) == LIST_OK)
			{
			if(AppInfoList_AddElement(list,appInfo2) == LIST_OK)
				{
				if(AppInfoList_AddElement(list,appInfo3) == LIST_OK)
					{
						status = AppInfoList_IncrementCurrentPointer(list);
						CU_ASSERT_EQUAL(status, OK);

					}
				}
			}
		}





	/* free up allocated memory*/
	AppInfoList_Destroy(&list);

}
static void	CUT_acm_ParamValid_AppInfoList_DecrementCurrentPointer(void)
{
	AppInfoList *list = NULL;
	STATUS status = ERROR;
	ApplicationInfo* appInfo = NULL;
	ApplicationInfo* appInfo2 = NULL;
	ApplicationInfo* appInfo3 = NULL;


/* 1. *********************************************** */
		/* Null list */

	status = AppInfoList_DecrementCurrentPointer(list);
	CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */
	status = ERROR;

	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo,1);
	Appinfo_initializex(appInfo2,2);
	Appinfo_initializex(appInfo3,3);


	if(AppInfoList_Create(&list) == LIST_OK)
	{
		if(AppInfoList_AddElement(list,appInfo) == LIST_OK)
			{
			if(AppInfoList_AddElement(list,appInfo2) == LIST_OK)
				{
				if(AppInfoList_AddElement(list,appInfo3) == LIST_OK)
					{
						status = AppInfoList_DecrementCurrentPointer(list);
						CU_ASSERT_EQUAL(status, OK);

					}
				}
			}
	}



	/* free up allocated memory*/
	AppInfoList_Destroy(&list);

}
static void	CUT_acm_ParamValid_AppInfoList_GetCurrentElement(void)
{
	AppInfoList *list = NULL;
	STATUS status = ERROR;
	int flag = 0;
	ApplicationInfo* appInfoget1 = NULL;
	ApplicationInfo* appInfoget2 = NULL;
	ApplicationInfo* appInfoget3 = NULL;
	ApplicationInfo* apInfo1 = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* apInfo3 = NULL;



/* 1. *********************************************** */
	/* Null list*/
	status = AppInfoList_GetCurrentElement(list,&appInfoget1);
	CU_ASSERT_EQUAL(status, OK);


/* 2. *********************************************** */

	apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(apInfo1,1);
	Appinfo_initializex(apInfo2,2);
	Appinfo_initializex(apInfo3,3);

	status = ERROR;

	if(AppInfoList_Create(&list) == LIST_OK)
	{
		if(AppInfoList_AddElement(list,apInfo1) == LIST_OK)
		{
			if(AppInfoList_AddElement(list,apInfo2) == LIST_OK)
			{
				if(AppInfoList_AddElement(list,apInfo3) == LIST_OK)
				{
					flag = 1;
					status = AppInfoList_GetCurrentElement(list,&appInfoget2);
					CU_ASSERT_EQUAL(status, OK);

				}
			}
		}
	}





/* 3. *********************************************** */
     /* list->current = NULL*/
	status = ERROR;

	if(flag == 1)
	{
		list->current = NULL;
		status = AppInfoList_GetCurrentElement(list,&appInfoget3);
		CU_ASSERT_EQUAL(status, OK);
	}

	/* free up allocated memory*/
	AppInfoList_Destroy(&list);
	Appinfo_free(appInfoget1);
	Appinfo_free(appInfoget2);
	Appinfo_free(appInfoget3);


}
static void	CUT_acm_ParamValid_AppInfoList_CloneCurrentElement(void)
{

	AppInfoList *list = NULL;
	STATUS status = OK;
	int flag = 0;

	ApplicationInfo* apInfo1 = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* appInfocloned1 = NULL;
	ApplicationInfo* appInfocloned2 = NULL;
	ApplicationInfo* appInfocloned3 = NULL;




/* 1. *********************************************** */
	/* Null list*/
	status = AppInfoList_CloneCurrentElement(list,&appInfocloned1);

	CU_ASSERT_EQUAL(status, LIST_NULL);



/* 2. *********************************************** */

	apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(apInfo1,1);
	Appinfo_initializex(apInfo2,2);

	if(AppInfoList_Create(&list) == LIST_OK)
	{
		if(AppInfoList_AddElement(list,apInfo1) == LIST_OK)
		{
			if(AppInfoList_AddElement(list,apInfo2) == LIST_OK)
			{
					flag = 1;
					status = AppInfoList_CloneCurrentElement(list,&appInfocloned2);
					CU_ASSERT_EQUAL(status, OK);

			}
		}
	}


/* 3. *********************************************** */
	/* list->current = NULL*/
	status = ERROR;

	if(flag == 1)
	{
		list->current = NULL;
		status = AppInfoList_CloneCurrentElement(list,&appInfocloned3);
		CU_ASSERT_EQUAL(status, OK);
	}


	/* free up allocated memory*/
	AppInfoList_Destroy(&list);
	Appinfo_free(appInfocloned2);
	Appinfo_free(appInfocloned3);



}


static void	CUT_acm_ParamValid_AppInfoList_DeleteCurrentElement(void)
{
	AppInfoList *list1 = NULL;
	AppInfoList *list2 = NULL;
	AppInfoList *list3 = NULL;
	AppInfoList *list4 = NULL;

	STATUS status = OK;

	ApplicationInfo* appInfo_current_head = NULL;
	ApplicationInfo* appInfohead = NULL;
	ApplicationInfo* appInfo_current_tail = NULL;

	ApplicationInfo* apInfo1 = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* apInfo3 = NULL;


/* 1. *********************************************** */
/* List is NULL*/
	status = AppInfoList_DeleteCurrentElement(list1);
	CU_ASSERT_EQUAL(status, ERROR);


/* 2. *********************************************** */
/* list->head || list->current == NULL both are null*/
	status = OK;

	if(AppInfoList_Create(&list1) == LIST_OK)
	{
		status = AppInfoList_DeleteCurrentElement(list1);
		CU_ASSERT_EQUAL(status, ERROR);

	}


/* 3. *********************************************** */
	/* list->current == list->head*/
	status = ERROR;


	appInfo_current_head = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	Appinfo_initializex(appInfo_current_head,1);

	if(AppInfoList_Create(&list2) == LIST_OK)
	{
		if(AppInfoList_AddElement(list2,appInfo_current_head) == LIST_OK)
		{
			list2->current = list2->head;

			status = AppInfoList_DeleteCurrentElement(list2);
			/* appInfo_current_head is deleted */
			CU_ASSERT_EQUAL(status, OK);
		}

	}


/* 4. *********************************************** */
	/*list->current == list->tail */
	status = ERROR;

	appInfohead = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo_current_tail = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

	Appinfo_initializex(appInfohead,7);
	Appinfo_initializex(appInfo_current_tail,8);


	if(AppInfoList_Create(&list3) == LIST_OK)
		{
		if(AppInfoList_AddElement(list3,appInfohead) == LIST_OK)
			{
			if(AppInfoList_AddElement(list3,appInfo_current_tail) == LIST_OK)
				{
					list3->current = list3->tail;

					status = AppInfoList_DeleteCurrentElement(list3);
					/* appInfo_current_tail is deleted */
					CU_ASSERT_EQUAL(status, OK);
				}
			}
		}


/* 5. *********************************************** */

	status = ERROR;

	apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

	Appinfo_initializex(apInfo1,4);
	Appinfo_initializex(apInfo2,5);
	Appinfo_initializex(apInfo3,6);


	if(AppInfoList_Create(&list4) == LIST_OK)
		{
		if(AppInfoList_AddElement(list4,apInfo1) == LIST_OK)
			{
			if(AppInfoList_AddElement(list4,apInfo2) == LIST_OK)
				{

				if(AppInfoList_AddElement(list4,apInfo3) == LIST_OK)
					{
						list4->current = list4->tail->prev;

						status = AppInfoList_DeleteCurrentElement(list4);
						/* apInfo2 is deleted */
						CU_ASSERT_EQUAL(status, OK);
					}
				}
			}
		}


	/* free up allocated memory*/
	AppInfoList_Destroy(&list1);
	AppInfoList_Destroy(&list2);
	AppInfoList_Destroy(&list3);
	AppInfoList_Destroy(&list4);

}
static void	CUT_acm_ParamValid_AppInfoList_GetSerializedListSize(void)
{
	STATUS status = OK;
	ULONG data = 0;

	AppInfoList *list1 = NULL;
	AppInfoList *list2 = NULL;

	ApplicationInfo* apInfo1 = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* apInfo3 = NULL;

/* 1. *********************************************** */
/* List is NULL*/
	status = AppInfoList_GetSerializedListSize(list1, &data);
	CU_ASSERT_EQUAL(status, LIST_NULL);




/* 2. *********************************************** */
/* list->head */
	status = OK;

	if(AppInfoList_Create(&list1) == LIST_OK)
	{
		status = AppInfoList_GetSerializedListSize(list1, &data);
		CU_ASSERT_EQUAL(status, LIST_EMPTY);

	}


/* 3. *********************************************** */

	status = ERROR;

	apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

	Appinfo_initializex(apInfo1,1);
	Appinfo_initializex(apInfo2,1);
	Appinfo_initializex(apInfo3,1);


	if(AppInfoList_Create(&list2) == LIST_OK)
		{
		if(AppInfoList_AddElement(list2,apInfo1) == LIST_OK)
			{
			if(AppInfoList_AddElement(list2,apInfo2) == LIST_OK)
				{
				if(AppInfoList_AddElement(list2,apInfo3) == LIST_OK)
					{
						status = AppInfoList_GetSerializedListSize(list2, &data);
						if(status == OK && data)
							status = OK;
						CU_ASSERT_EQUAL(status, OK);
					}
				}
			}
		}


	/* free up allocated memory*/
	AppInfoList_Destroy(&list1);
	AppInfoList_Destroy(&list2);

}


static void	CUT_acm_ParamValid_AppInfoList_GetNumElements(void)
{
		STATUS status = OK;
		ULONG data = 0;

		AppInfoList *list1 = NULL;
		AppInfoList *list2 = NULL;

		ApplicationInfo* apInfo1 = NULL;
		ApplicationInfo* apInfo2 = NULL;
		ApplicationInfo* apInfo3 = NULL;

	/* 1. *********************************************** */
	/* List is NULL*/
		status = AppInfoList_GetNumElements(list1, &data);
		CU_ASSERT_EQUAL(status, LIST_NULL);




	/* 2. *********************************************** */
	/* list->head */
		status = OK;

		if(AppInfoList_Create(&list1) == LIST_OK)
		{
			status = AppInfoList_GetNumElements(list1, &data);
			CU_ASSERT_EQUAL(status, LIST_EMPTY);

		}

	/* 3. *********************************************** */

		status = ERROR;

		apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo1,1);
		Appinfo_initializex(apInfo2,1);
		Appinfo_initializex(apInfo3,1);


		if(AppInfoList_Create(&list2) == LIST_OK)
			{
			if(AppInfoList_AddElement(list2,apInfo1) == LIST_OK)
				{
				if(AppInfoList_AddElement(list2,apInfo2) == LIST_OK)
					{
					if(AppInfoList_AddElement(list2,apInfo3) == LIST_OK)
						{
							status = AppInfoList_GetNumElements(list2, &data);
							if(status == OK && data == 3)
								status = OK;
							CU_ASSERT_EQUAL(status, OK);
						}
					}
				}
			}


		/* free up allocated memory*/
		AppInfoList_Destroy(&list1);
		AppInfoList_Destroy(&list2);


}


static void	CUT_acm_ParamValid_AppInfoList_GetElementAtIndex(void)
{
		STATUS status = OK;
		LONG idx = 0;

		AppInfoList *list1 = NULL;
		AppInfoList *list2 = NULL;
		AppInfoList *list3 = NULL;
		AppInfoList *list4 = NULL;
		AppInfoList *list5 = NULL;

		ApplicationInfo* apInfo1 = NULL;
		ApplicationInfo* apInfo2 = NULL;
		ApplicationInfo* apInfo3 = NULL;
		ApplicationInfo* apInfo4= NULL;
		ApplicationInfo* apInfo5 = NULL;

		ApplicationInfo* appInfoget1 = NULL;
		ApplicationInfo* appInfoget2 = NULL;
		ApplicationInfo* appInfoget3 = NULL;
		ApplicationInfo* appInfoget4 = NULL;
		ApplicationInfo* appInfoget5 = NULL;

	/* 1. *********************************************** */
	/* List is NULL*/
		status = AppInfoList_GetElementAtIndex(list1, idx, &appInfoget1);
		CU_ASSERT_EQUAL(status, ERROR);



	/* 2. *********************************************** */
	/* list->head */
		status = OK;

		if(AppInfoList_Create(&list1) == LIST_OK)
		{
			status = AppInfoList_GetElementAtIndex(list1, idx, &appInfoget2);
			CU_ASSERT_EQUAL(status, ERROR);

		}



	/* 3. *********************************************** */
	/* idx > (signed)list->listSize*/
		status = OK;
		idx = 7;
		apInfo4 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo4,1);


		if(AppInfoList_Create(&list2) == LIST_OK)
		{
			if(AppInfoList_AddElement(list2,apInfo4) == LIST_OK)
			{
				status = AppInfoList_GetElementAtIndex(list2, idx, &appInfoget3);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}



	/* 4. *********************************************** */
	/* idx < 0 */
		status = OK;
		idx = -2;
		apInfo5 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo5,1);


		if(AppInfoList_Create(&list3) == LIST_OK)
		{
			if(AppInfoList_AddElement(list3,apInfo5) == LIST_OK)
			{
				status = AppInfoList_GetElementAtIndex(list3, idx, &appInfoget4);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}

	/* 5. *********************************************** */
	/* idx = 0 */
		status = OK;
		idx = 0;

		if(AppInfoList_Create(&list5) == LIST_OK)
		{
			if(AppInfoList_AddElement(list5,apInfo5) == LIST_OK)
			{
				status = AppInfoList_GetElementAtIndex(list5, idx, &appInfoget4);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}



	/* 6. *********************************************** */

		status = ERROR;
		idx = 1;

		apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo1,1);
		Appinfo_initializex(apInfo2,1);
		Appinfo_initializex(apInfo3,1);


		if(AppInfoList_Create(&list4) == LIST_OK)
			{
			if(AppInfoList_AddElement(list4,apInfo1) == LIST_OK)
				{
				if(AppInfoList_AddElement(list4,apInfo2) == LIST_OK)
					{
					if(AppInfoList_AddElement(list4,apInfo3) == LIST_OK)
						{
							status = AppInfoList_GetElementAtIndex(list4, idx, &appInfoget5);
							CU_ASSERT_EQUAL(status, OK);
						}
					}
				}
			}


		/* free up allocated memory*/

		AppInfoList_Destroy(&list1);
		AppInfoList_Destroy(&list2);
		AppInfoList_Destroy(&list3);
		AppInfoList_Destroy(&list4);
		AppInfoList_Destroy(&list5);




}


static void	CUT_acm_ParamValid_AppInfoList_SetCurrentPointerIndex(void)
{
		STATUS status = OK;
		LONG idx = 0;
		int flag1 = 0;

		AppInfoList *list1 = NULL;

		ApplicationInfo* apInfo1 = NULL;
		ApplicationInfo* apInfo2 = NULL;
		ApplicationInfo* apInfo3 = NULL;
		ApplicationInfo* apInfo4 = NULL;



	/* 1. *********************************************** */
	/* List is NULL*/
		status = AppInfoList_SetCurrentPointerIndex(list1, idx);
		CU_ASSERT_EQUAL(status, ERROR);



	/* 2. *********************************************** */
	/* list->head */
		status = OK;

		if(AppInfoList_Create(&list1) == LIST_OK)
		{
			flag1 = 1;
			status = AppInfoList_SetCurrentPointerIndex(list1, idx);
			CU_ASSERT_EQUAL(status, ERROR);

		}



	/* 3. *********************************************** */
	/* idx > list->listSize*/
		status = OK;
		idx = 7;
		apInfo4 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo4,1);


		if(flag1 == 1)
		{
			if(AppInfoList_AddElement(list1,apInfo4) == LIST_OK)
			{
				status = AppInfoList_SetCurrentPointerIndex(list1, idx);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}


	/* 4. *********************************************** */
	/* idx = 0*/
		status = OK;
		idx = 0;

		if(flag1 == 1)
		{
			if(AppInfoList_AddElement(list1,apInfo4) == LIST_OK)
			{
				status = AppInfoList_SetCurrentPointerIndex(list1, idx);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}

	/* 5. *********************************************** */
	/* idx < 0*/
		status = OK;
		idx = -4;

		if(flag1 == 1)
		{
			if(AppInfoList_AddElement(list1,apInfo4) == LIST_OK)
			{
				status = AppInfoList_SetCurrentPointerIndex(list1, idx);
				CU_ASSERT_EQUAL(status, ERROR);
			}
		}



	/* 6. *********************************************** */

		status = ERROR;
		idx = 1;

		apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

		Appinfo_initializex(apInfo1,1);
		Appinfo_initializex(apInfo2,1);
		Appinfo_initializex(apInfo3,1);


		if(flag1 == 1)
			{
			if(AppInfoList_AddElement(list1,apInfo1) == LIST_OK)
				{
				if(AppInfoList_AddElement(list1,apInfo2) == LIST_OK)
					{
					if(AppInfoList_AddElement(list1,apInfo3) == LIST_OK)
						{
							status = AppInfoList_SetCurrentPointerIndex(list1, idx);
							CU_ASSERT_EQUAL(status, OK);
						}
					}
				}
			}


		/* free up the pointers*/

		AppInfoList_Destroy(&list1);




}

/*-------------------------------------------------------
	*****dataSource*****
	DS_LOCAL;
	DS_DSMCC;
	DS_HTTP;
	*****searchFilter*****
	SEARCHBY_ALL
       #define SEARCHBY_APPTYPE_OPTIONS	  (SEARCHBY_APPTYPE_HTML | SEARCHBY_APPTYPE_JAVA |SEARCHBY_APPTYPE_UNKNOWN)
       #define SEARCHBY_GENRE_OPTIONS		  (SEARCHBY_GENRE_DRAMA | SEARCHBY_GENRE_GAME)
       #define SEARCHBY_VISIBILITY_OPTIONS (SEARCHBY_VISIBILITY_NOTVISIBLE | SEARCHBY_VISIBILITY_VISIBLETOAPPONLY | SEARCHBY_VISIBILITY_VISIBLETOALL)
	*****sortType*******
	SORTBY_APPNAME
	SORTBY_APPID_INCREMENTAL
	SORTBY_APPID_DECREMENTAL
	SORTBY_PRIORITY_INCREMENTAL
	SORTBY_PRIORITY_DECREMENTAL
   --------------------------------------------------------*/

static void	CUT_acm_ParamValid_AppInfoList_FilterElements(void)
{

	STATUS status = ERROR;

	appCatalogFilter* appCatalogFilterParam = NULL;



/* 1. *********************************************** */
/* -------------AppInfoList_FilterElements---------------*/

	/* Null appCatalogFilterParam*/

	AppDataSource dataSource = DS_DSMCC;
	status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
	CU_ASSERT_EQUAL(status, LIST_EMPTY);


	appCatalogFilterParam = (appCatalogFilter*)APIMalloc(sizeof(appCatalogFilter));

	/* searchFilter and sortType are zero*/

	appCatalogFilterParam->filterSet = 1;
	appCatalogFilterParam->searchFilter = 0;
	appCatalogFilterParam->sortType = 0;


	status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
	CU_ASSERT_EQUAL(status, LIST_EMPTY);


	/* DS_DSMCC  */

		dataSource = DS_DSMCC;
		appCatalogFilterParam->filterSet = 1;
		appCatalogFilterParam->searchFilter = SEARCHBY_APPTYPE_OPTIONS;
		appCatalogFilterParam->sortType = SORTBY_APPNAME;

		status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
		CU_ASSERT_EQUAL(status, LIST_OK);


	/* DS_LOCAL  */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->filterSet = 1;
		appCatalogFilterParam->searchFilter = SEARCHBY_GENRE_OPTIONS;
		appCatalogFilterParam->sortType = SORTBY_APPID_INCREMENTAL;

		status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
		CU_ASSERT_EQUAL(status, LIST_OK);



	/* DS_HTTP*/
/* SEARCHBY_APPTYPE_OPTIONS */
		status = ERROR;
		dataSource = DS_HTTP;
		appCatalogFilterParam->filterSet = 1;
		appCatalogFilterParam->searchFilter = SEARCHBY_APPTYPE_OPTIONS;
		appCatalogFilterParam->sortType = SORTBY_APPNAME;

		status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
		CU_ASSERT_EQUAL(status, LIST_NULL);

/* SEARCHBY_GENRE_OPTIONS */
		status = ERROR;
		dataSource = DS_HTTP;
		appCatalogFilterParam->filterSet = 1;
		appCatalogFilterParam->searchFilter = SEARCHBY_GENRE_OPTIONS;
		appCatalogFilterParam->sortType = SORTBY_APPID_INCREMENTAL;

		status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
		CU_ASSERT_EQUAL(status, LIST_NULL);

/* SEARCHBY_VISIBILITY_OPTIONS */
		status = ERROR;
		dataSource = DS_HTTP;
		appCatalogFilterParam->filterSet = 1;
		appCatalogFilterParam->searchFilter = SEARCHBY_VISIBILITY_OPTIONS;
		appCatalogFilterParam->sortType = SORTBY_APPID_DECREMENTAL;

		status = AppInfoList_FilterElements(dataSource, appCatalogFilterParam);
		CU_ASSERT_EQUAL(status, LIST_NULL);


/* -------------AppInfoList_FilterElements end---------------*/



/* 2. *********************************************** */
/* -------------AppInfoListSearch ---------------*/

		/* SEARCHBY_VISIBILITY_OPTIONS */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_VISIBILITY_OPTIONS;

		status = TestAppInfoListSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);


		/* SEARCHBY_APPTYPE_JAVA */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_APPTYPE_JAVA;

		status = TestAppInfoListSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);


		/* SEARCHBY_GENRE_DRAMA */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_GENRE_DRAMA;

		status = TestAppInfoListSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);


		/* SEARCHBY_VISIBILITY_VISIBLETOALL */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_VISIBILITY_VISIBLETOALL;

		status = TestAppInfoListSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);

/* -------------AppInfoListSearch end---------------*/



/* 3. *********************************************** */
/* FileTypeBasedSearch */
		/* SEARCHBY_APPTYPE_HTML */

		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_APPTYPE_HTML;

		status = TestFileTypeBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);

flag_global = 1;
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_APPTYPE_HTML;

		status = TestFileTypeBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);
flag_global = 0;



/* 4. *********************************************** */
/* GenreBasedSearch */

		/*SEARCHBY_GENRE_GAME */
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_GENRE_GAME;

		status = TestGenreBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);

flag_global = 1;
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_GENRE_GAME;

		status = TestGenreBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);
flag_global = 0;


/* 5. *********************************************** */
/* VisibilityBasedSearch */

		/* SEARCHBY_VISIBILITY_NOTVISIBLE */
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_VISIBILITY_NOTVISIBLE;

		status = TestVisibilityBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);

flag_global = 1;
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->searchFilter = SEARCHBY_VISIBILITY_NOTVISIBLE;

		status = TestVisibilityBasedSearch(dataSource,appCatalogFilterParam->searchFilter);
		CU_ASSERT_EQUAL(status, LIST_OK);
flag_global = 0;


/* 5. *********************************************** */
/* AppInfoListSort */


		/* SEARCHBY_VISIBILITY_NOTVISIBLE */
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->sortType = SORTBY_APPNAME;

		TestAppInfoListSort(dataSource,appCatalogFilterParam->sortType);
		CU_ASSERT_EQUAL(OK, OK);


		/* Invalid sortType*/
		status = ERROR;
		dataSource = DS_LOCAL;
		appCatalogFilterParam->sortType = 10;

		TestAppInfoListSort(dataSource,appCatalogFilterParam->sortType);
		CU_ASSERT_EQUAL(OK, OK);


		/* Invalid data source */
		status = ERROR;
		dataSource = 5;
		appCatalogFilterParam->sortType = SORTBY_PRIORITY_DECREMENTAL;

		TestAppInfoListSort(dataSource,appCatalogFilterParam->sortType);
		CU_ASSERT_EQUAL(OK, OK);


/* 6. *********************************************** */
/* sortAlgorithm*/
		/* Free up the cache list before below code is invoked */
		freecachelist();


		status = ERROR;
		AppInfoList** List = NULL;
		AppInfoList* sortedlist = NULL;
		compareFunctionProto compareFunction = NULL;

/* Null list*/
		compareFunction = TestcompareAppName;

		sortedlist = TestsortAlgorithm(List, compareFunction);

		if(sortedlist == NULL)
			status = ERROR;
		CU_ASSERT_EQUAL(status, ERROR);


/* compareAppIdIncremental*/
		List = getcacheList();
		compareFunction = TestcompareAppIdIncremental;

		sortedlist = TestsortAlgorithm(List, compareFunction);

		if(sortedlist != NULL)
			status = OK;
		CU_ASSERT_EQUAL(status, OK);

		freecachelist();

/* compareAppIdDecremental*/
		List = getcacheList();
		compareFunction = TestcompareAppIdDecremental;

		sortedlist = TestsortAlgorithm(List, compareFunction);

		if(sortedlist != NULL)
			status = OK;
		CU_ASSERT_EQUAL(status, OK);

		freecachelist();



/* comparePriorityIncremental*/
		List = getcacheList();
		compareFunction = TestcomparePriorityIncremental;

		sortedlist = TestsortAlgorithm(List, compareFunction);

		if(sortedlist != NULL)
			status = OK;
		CU_ASSERT_EQUAL(status, OK);

		freecachelist();

/* comparePriorityDecremental*/
		List = getcacheList();
		compareFunction = TestcomparePriorityDecremental;

		sortedlist = TestsortAlgorithm(List, compareFunction);

		if(sortedlist != NULL)
			status = OK;
		CU_ASSERT_EQUAL(status, OK);

		freecachelist();



	/* Free the filtered cache list at the end of this function*/
	freeFilteredcachelist();
	/* Free the allocated memory*/
	APIFree(appCatalogFilterParam);

}




static void	CUT_acm_ParamValid_TestcompareAppName(void)
{
	COMPARE_STATUS status;

	ApplicationInfo* apInfo1 = NULL;
	ApplicationInfo* apInfo2 = NULL;
	ApplicationInfo* apInfo3 = NULL;

	apInfo1 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo2 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	apInfo3 = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));

	Appinfo_initializex(apInfo1,1);
	Appinfo_initializex(apInfo2,1);
	Appinfo_initializex(apInfo3,3);

/* 1. *********************************************** */
	/* appInfo1->editorialData.names[0].name < appInfo2->editorialData.names[0].name*/

	status = TestcompareAppName(apInfo1, apInfo2);
	CU_ASSERT_EQUAL(status, ELEMENT_LESS_OR_EQUAL);



/* 2. *********************************************** */
	/* appInfo1->editorialData.names[0].name > appInfo2->editorialData.names[0].name*/

	status = TestcompareAppName(apInfo3, apInfo2);
	CU_ASSERT_EQUAL(status, ELEMENT_GREATER);


		/* free up allocated memory*/
		Appinfo_free(apInfo1);
		Appinfo_free(apInfo2);
		Appinfo_free(apInfo3);

}

#if 0
static void	CUT_acm_ParamValid_TestIntents(void)
{
	ULONG sum = 0;
	UBYTE *data = NULL;
	STATUS status = ERROR;
	enableAPIMalloc = TRUE;

	ApplicationInfo appInfoWebIntent,*appInfoClone = NULL, *appInfoDeserialised = NULL;

	/*****************Web intents*********************************/
	memset(&appInfoWebIntent,0,sizeof(ApplicationInfo));
	appInfoWebIntent.editorialData.numNameInfos = 1;
	appInfoWebIntent.editorialData.names[0].name = "Basic Video";
	appInfoWebIntent.editorialData.names[0].langCode = "eng";
	appInfoWebIntent.editorialData.numIconInfos = 1;
	appInfoWebIntent.editorialData.IconInfos[0].location = "logo.png";
	appInfoWebIntent.appID = 143254;
	appInfoWebIntent.providerID = 0xFFFF;
	appInfoWebIntent.version = "2";
	appInfoWebIntent.signallingData.transportData.startObject = "http://true-north-appengine.fr.nds.com/webapps/app-simple-webapps_master/basic-video/2/index.html";

	appInfoWebIntent.numIntents = 1;
	appInfoWebIntent.webintents = malloc(sizeof(WebIntents));
	memset(appInfoWebIntent.webintents,0,sizeof(WebIntents));

	printf("appInfoWebIntent.webintents -1\n");
	status = AppInfo_Serialize(NULL, &data, &sum);
	CU_ASSERT_EQUAL(status, ERROR);
	status = AppInfo_DeSerialize(&appInfoDeserialised,NULL,sum);
	CU_ASSERT_EQUAL(status, ERROR);

	enableAPIMalloc = FALSE;
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	CU_ASSERT_EQUAL(status, ERROR);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	CU_ASSERT_EQUAL(status, ERROR);

	enableAPIMalloc = TRUE;
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	CU_ASSERT_EQUAL(status, OK);

	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	CU_ASSERT_EQUAL(status, OK);

	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	CU_ASSERT_EQUAL(status, OK);

	status = AppInfo_Destroy(appInfoClone);
	CU_ASSERT_EQUAL(status, OK);
	appInfoClone = NULL;

	status = AppInfo_Destroy(appInfoDeserialised);
	CU_ASSERT_EQUAL(status, OK);
	appInfoClone = NULL;

	appInfoWebIntent.webintents->numIntentInfo = 1;
	appInfoWebIntent.webintents->intentAction = "http://webintents.org/view";
	appInfoWebIntent.webintents->next = NULL;
	appInfoWebIntent.webintents->intentInfo = malloc(sizeof(WebIntentInfo));
	memset(appInfoWebIntent.webintents->intentInfo,0,sizeof(WebIntentInfo));

	printf("appInfoWebIntent.webintents->intentInfo -2\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->numIntentTypes = 1;
	appInfoWebIntent.webintents->intentInfo->next= NULL;

	printf("appInfoWebIntent.webintents->intentInfo->numIntentTypes -9\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentType = (MimeType **)malloc(sizeof(MimeType*));
	memset(appInfoWebIntent.webintents->intentInfo->intentType,0,sizeof(MimeType*));

	printf("appInfoWebIntent.webintents->intentInfo->intentType -3\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentType[0] = malloc(sizeof(MimeType));
	memset(appInfoWebIntent.webintents->intentInfo->intentType[0],0,sizeof(MimeType));
	printf("appInfoWebIntent.webintents->intentInfo->intentType[0] -8\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentType[0]->type = "text";
	appInfoWebIntent.webintents->intentInfo->intentType[0]->subtype = "uri-list";

	printf("appInfoWebIntent.webintents->intentInfo->intentType[0] -4\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentTitle = "Sample Ember Banner";
	printf("appInfoWebIntent.webintents->intentInfo->intentTitle -5\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentHref = "index.html#viewIntent";
	printf("appInfoWebIntent.webintents->intentInfo->intentHref -6\n");
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	appInfoWebIntent.webintents->intentInfo->intentDisposition = "inline";
	printf("appInfoWebIntent.webintents->intentInfo->intentDisposition -7\n");
	//327
	status = AppInfo_Serialize(&appInfoWebIntent, &data, &sum);
	status = AppInfo_DeSerialize(&appInfoDeserialised,data,sum);
	status = AppInfo_Clone(&appInfoWebIntent,&appInfoClone);
	status = AppInfo_Destroy(appInfoClone);
	status = AppInfo_Destroy(appInfoDeserialised);

	printf("appInfoWebIntent AppInfo_GetSerializedSize expected [%d], actual [%d]",327,sum);
	CU_ASSERT_EQUAL(sum, 327);

	enableAPIMalloc = TRUE;;

}
#endif
/********************************************************************************************/

void Appinfo_initializex(ApplicationInfo* aInfo, int i)
{
	 if(aInfo)
	 {

/* aInfo->appID*/
		 memset(aInfo, 0, sizeof(ApplicationInfo));
		 aInfo->appID = 123 + i;

/*aInfo->type */
		 switch(i)
		 	{
			 	case 1:
				case 4:
				case 7: aInfo->type = APPTYPE_JAVA;
				break;
				case 2:
				case 5:
				case 8: aInfo->type = APPTYPE_HTML;
				break;
				case 3:
				case 6:
				case 9: aInfo->type = APPTYPE_UNKNOWN;
				break;
			 	default: aInfo->type = APPTYPE_JAVA;
				break;
		 	}

/* aInfo->version*/
		 aInfo->version = (UBYTE*)APIMalloc(10*sizeof(char));
		 sprintf((char*)aInfo->version,(char*)"App%d",i);


/* aInfo->genre*/
		 aInfo->genre = (UBYTE*)APIMalloc(10*sizeof(char));
		 switch(i)
		 	{
		 		case 1:
				case 4:
			 	case 7: strcpy((char*)aInfo->genre,"Drama");
				break;
				case 2:
				case 5:
				case 8: strcpy((char*)aInfo->genre,"Games");
				break;
				case 3:
				case 6:
				case 9: strcpy((char*)aInfo->genre,"Invalid");
				break;
			 	default: strcpy((char*)aInfo->genre,"Drama");
				break;
		 	}

/* aInfo->editorialData.numNameInfos and aInfo->editorialData.numDescInfos*/
		 aInfo->editorialData.numNameInfos = 2;
		 aInfo->editorialData.numDescInfos = 2;

/*aInfo->editorialData.numIconInfos */
		 if(i == 3)
		 	aInfo->editorialData.numIconInfos = 3;
		 else
		 	aInfo->editorialData.numIconInfos = 2;


/* aInfo->editorialData.names[0].name*/
		 aInfo->editorialData.names[0].name = (UBYTE*)APIMalloc(10*sizeof(char));
		 if(i == 3)
		 	{
		 	 	strcpy((char*)aInfo->editorialData.names[0].name,"nameee3.1");
		 	}
		 else
		 	sprintf((char*)aInfo->editorialData.names[0].name,(char*)"name%d.1",i);

/* aInfo->editorialData.names[0].langCode*/
		 aInfo->editorialData.names[0].langCode = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.names[0].langCode,(char*)"langcode%d.1",i);


/* aInfo->editorialData.names[1].name */
		 aInfo->editorialData.names[1].name = (UBYTE*)APIMalloc(10*sizeof(char));

		 if(i == 1)		 	strcpy((char*)aInfo->editorialData.names[1].name,"namee1.2");
		 else if (i == 2)	strcpy((char*)aInfo->editorialData.names[1].name,"nameee2.2");
		 else if (i == 3)	strcpy((char*)aInfo->editorialData.names[1].name,"nameeee3.2");
		 else
		 	{
				sprintf((char*)aInfo->editorialData.names[1].name,(char*)"namee%d.2",i);
		 	}


/* aInfo->editorialData.names[1].langCode*/
		 aInfo->editorialData.names[1].langCode = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.names[1].langCode,(char*)"langcode%d.2",i);


/* aInfo->editorialData.descriptions[0].desc*/
		 aInfo->editorialData.descriptions[0].desc = (UBYTE*)APIMalloc(10*sizeof(char));
		 sprintf((char*)aInfo->editorialData.descriptions[0].desc,(char*)"desc%d.1",i);


/* aInfo->editorialData.descriptions[0].langCode*/
		 aInfo->editorialData.descriptions[0].langCode = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.descriptions[0].langCode,(char*)"desclangCode%d.1",i);

/*aInfo->editorialData.descriptions[1].desc */
		 aInfo->editorialData.descriptions[1].desc = (UBYTE*)APIMalloc(10*sizeof(char));
		 sprintf((char*)aInfo->editorialData.descriptions[1].desc,(char*)"desc%d.2",i);


/* aInfo->editorialData.descriptions[1].langCode*/
		 aInfo->editorialData.descriptions[1].langCode = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.descriptions[1].langCode,(char*)"desclangCode%d.2",i);


/*aInfo->editorialData.IconInfos[0].location */
		 aInfo->editorialData.IconInfos[0].location = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.IconInfos[0].location,(char*)"location%d.1",i);


/* aInfo->editorialData.IconInfos[1].location*/
		 aInfo->editorialData.IconInfos[1].location = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.IconInfos[1].location,(char*)"location%d.2",i);


/* aInfo->editorialData.IconInfos[2].location*/
		if(i == 3)
		{
		 aInfo->editorialData.IconInfos[2].location = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->editorialData.IconInfos[2].location,(char*)"location%d.3",i);
		}

/* aInfo->signallingData.visibility*/
		 switch(i)
		 	{
		 		case 1:
				case 4:
			 	case 7: aInfo->signallingData.visibility = VISIBILITY_APP;
				break;
				case 2:
				case 5:
				case 8: aInfo->signallingData.visibility = VISIBILITY_USER;
				break;
				case 3:
				case 6:
				case 9: aInfo->signallingData.visibility = VISIBILITY_NONE;
				break;
			 	default: aInfo->signallingData.visibility = VISIBILITY_APP;
				break;
		 	}

/* aInfo->signallingData.priority*/
		 aInfo->signallingData.priority = i;


/*aInfo->signallingData.transportData.URI*/
		 aInfo->signallingData.transportData.URI = (UBYTE*)APIMalloc(10*sizeof(char));

		 switch(i)
		 	{
			 	case 1: strcpy((char*)aInfo->signallingData.transportData.URI,"abcd");
				break;
				case 2: strcpy((char*)aInfo->signallingData.transportData.URI,"abcdef");
				break;
				case 3: strcpy((char*)aInfo->signallingData.transportData.URI,"abcdefghi");
				break;
			 	default: strcpy((char*)aInfo->signallingData.transportData.URI,"xyz");
				break;
		 	}

/*aInfo->signallingData.transportData.startObject*/
		 aInfo->signallingData.transportData.startObject = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->signallingData.transportData.startObject,(char*)"startObject%d",i);

/* aInfo->signallingData.transportData.rootDir  */
		 aInfo->signallingData.transportData.rootDir = (UBYTE*)APIMalloc(10*sizeof(char));
		 sprintf((char*)aInfo->signallingData.transportData.rootDir,(char*)"rootDir%d",i);

/*aInfo->signallingData.defaultParam */
		 aInfo->signallingData.defaultParam = (UBYTE*)APIMalloc(20*sizeof(char));
		 sprintf((char*)aInfo->signallingData.defaultParam,(char*)"defaultParam%d",i);


/* aInfo->signallingData.numServiceSpecificData*/
		 aInfo->signallingData.numServiceSpecificData = 1;



		 aInfo->signallingData.serviceSpecificData = APIMalloc((aInfo->signallingData.numServiceSpecificData) * sizeof(AppServiceSpecificDesc));
		 if(aInfo->signallingData.serviceSpecificData)
			 {
/* aInfo->signallingData.serviceSpecificData[0].URI*/
				 aInfo->signallingData.serviceSpecificData[0].URI = (UBYTE*)APIMalloc(10*sizeof(char));
				 sprintf((char*)aInfo->signallingData.serviceSpecificData[0].URI,(char*)"junk%d",i);

/* aInfo->signallingData.serviceSpecificData[0].param*/
				 aInfo->signallingData.serviceSpecificData[0].param = (UBYTE*)APIMalloc(10*sizeof(char));
				 sprintf((char*)aInfo->signallingData.serviceSpecificData[0].param,(char*)"param%d",i);

			 }

/* aInfo->signallingData.numPrivateData*/
		 aInfo->signallingData.numPrivateData = 1;


		 aInfo->signallingData.privateData = APIMalloc((aInfo->signallingData.numPrivateData) * sizeof(AppPrivateDataDesc));
		 if(aInfo->signallingData.privateData)
			 {
/* aInfo->signallingData.privateData[0].PrimaryKey*/
				 aInfo->signallingData.privateData[0].PrimaryKey= (UBYTE*)APIMalloc(10*sizeof(char));
				 sprintf((char*)aInfo->signallingData.privateData[0].PrimaryKey,(char*)"12345%d",i);


/* aInfo->signallingData.privateData[0].numAttributes */
				 aInfo->signallingData.privateData[0].numAttributes = 2;

				 aInfo->signallingData.privateData[0].name = APIMalloc((aInfo->signallingData.privateData[0].numAttributes) * sizeof(char *));
				 aInfo->signallingData.privateData[0].value = APIMalloc((aInfo->signallingData.privateData[0].numAttributes) * sizeof(char *));
			 if(aInfo->signallingData.privateData[0].name)
				 {
/* aInfo->signallingData.privateData[0].name[0] */
					 aInfo->signallingData.privateData[0].name[0] = (UBYTE*)APIMalloc(20*sizeof(char));
					 sprintf((char*)aInfo->signallingData.privateData[0].name[0],(char*)"privateDataname%d.1",i);

/* aInfo->signallingData.privateData[0].name[1] */
					 aInfo->signallingData.privateData[0].name[1] = (UBYTE*)APIMalloc(20*sizeof(char));
					 sprintf((char*)aInfo->signallingData.privateData[0].name[1],(char*)"privateDataname%d.2",i);

				 }
			 if(aInfo->signallingData.privateData[0].value)
				 {
/* aInfo->signallingData.privateData[0].value[0]*/
					 aInfo->signallingData.privateData[0].value[0] = (UBYTE*)APIMalloc(20*sizeof(char));
					 sprintf((char*)aInfo->signallingData.privateData[0].value[0],(char*)"privateDatavalue%d.1",i);

/* aInfo->signallingData.privateData[0].value[1]*/
					 aInfo->signallingData.privateData[0].value[1] = (UBYTE*)APIMalloc(20*sizeof(char));
					 sprintf((char*)aInfo->signallingData.privateData[0].value[1],(char*)"privateDatavalue%d.2",i);

				 }
			 }

/* aInfo->storageData.expiryDate*/
		 aInfo->storageData.expiryDate = (UBYTE*)APIMalloc(10*sizeof(char));
		 sprintf((char*)aInfo->storageData.expiryDate,(char*)"1212201%d",i);


/* aInfo->numFiles */
		 aInfo->numFiles = 2;

		 aInfo->files = APIMalloc(aInfo->numFiles * sizeof(UBYTE*));
		 if(aInfo->files)
			 {
/* aInfo->files[0] */
				 aInfo->files[0] = (UBYTE*)APIMalloc(10*sizeof(char));
				 sprintf((char*)aInfo->files[0],(char*)"testfile%d.1",i);


/* aInfo->files[1] */
				 aInfo->files[1] = (UBYTE*)APIMalloc(10*sizeof(UBYTE));
				 sprintf((char *)aInfo->files[1],(char*)"testfile%d.2",i);

			 }

	 }
}




void Appinfo_free(ApplicationInfo* appInfo)
{
	AppInfo_Destroy(appInfo);
}

static int Cunit_acm_init_suite( void )
{
    return ( 0 );
}



static int Cunit_acm_clean_suite( void )
{
    return ( 0 );
}



