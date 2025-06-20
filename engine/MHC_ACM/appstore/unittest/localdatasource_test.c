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
*  File Name           :  appcatalog_test.c
*  Author              :  Briju Mohan
*  Originated          :
*
*  Description         :  unit test for Catalog management releated functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#include "apitype.h"
#include "string.h"
#include "api_cmm.h"

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"

extern int genericFlag;
extern int callCountCurrentElement;
extern int failurecaseFlag;

static void Cunit_acm_test_suite_ParamValidate( void );
static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );

extern USHORT getCount(int index);
extern void createAppInfoStubs();
extern void destroyAppInfoStubs();
extern void updateDownloadStatus(int index, DownLoadStatus status);
extern void updateDirDelErrorFlag(BOOLEAN value);
extern void updateMallocErrorFlag(BOOLEAN value);
extern void resetCount();
void set_theLocalDataSource(BOOLEAN val);
void set_isInitialised(BOOLEAN val);
LocalDataSource* Test_getTheLocalDataSource();
UBYTE* Test_getIsInitialised();

void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("localdatasource");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}

static void CUT_acm_ParamValid_LocalDataSource_GetMetaData(void)
{
	UBYTE activeFlag = 0;
	USHORT versionNo = 0;
	STATUS status = ERROR;

	set_isInitialised(FALSE);
	status = LocalDataSource_GetMetaData(&activeFlag, &versionNo);
	CU_ASSERT_EQUAL(status, ERROR);

	set_isInitialised(TRUE);
	status = LocalDataSource_GetMetaData(&activeFlag, NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	status = LocalDataSource_GetMetaData(NULL, &versionNo);
	CU_ASSERT_EQUAL(status, ERROR);

	status = LocalDataSource_GetMetaData(&activeFlag, &versionNo);
	CU_ASSERT_EQUAL(status, OK);
	set_isInitialised(FALSE);

}


static void CUT_acm_ParamValid_LocalDataSource_UpdateDownloadTime(void)
{
	STATUS status = ERROR;

	status = LocalDataSource_UpdateDownloadTime();
	CU_ASSERT_EQUAL(status, OK);


	set_theLocalDataSource(TRUE);
	status = LocalDataSource_UpdateDownloadTime();
	CU_ASSERT_EQUAL(status, OK);


	genericFlag = 1;
	set_theLocalDataSource(TRUE);
	status = LocalDataSource_UpdateDownloadTime();
	CU_ASSERT_EQUAL(status, ERROR);
	genericFlag = 0;

}


static void CUT_acm_ParamValid_LocalDataSource_Close(void)
{
	STATUS status = ERROR;

	status = LocalDataSource_Close();
	CU_ASSERT_EQUAL(status, ERROR);

	genericFlag = 100; /* To create list */
	callCountCurrentElement = 1;
	set_isInitialised(TRUE);
	status = LocalDataSource_Close();
	CU_ASSERT_EQUAL(status, ERROR);
	genericFlag = 0;
}

static void CUT_acm_ParamValid_LocalDataSource_Save(void)
{
	STATUS status = ERROR;


	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	set_isInitialised(FALSE);
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	set_theLocalDataSource(FALSE);
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, OK);


	set_theLocalDataSource(TRUE);
	updateMallocErrorFlag(TRUE);
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);
	updateMallocErrorFlag(FALSE);


	set_isInitialised(TRUE);
	failurecaseFlag	=1;
	set_theLocalDataSource(TRUE);
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, OK);


	set_isInitialised(TRUE);
	failurecaseFlag	=0;
	set_theLocalDataSource(TRUE);
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);


	set_theLocalDataSource(TRUE);
	failurecaseFlag	= 1;
	genericFlag = 10;
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);


	set_theLocalDataSource(TRUE);
	genericFlag = 11;
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);


	set_theLocalDataSource(TRUE);
	genericFlag = 12;
	status = LocalDataSource_Save();
	CU_ASSERT_EQUAL(status, ERROR);
	failurecaseFlag = 0;

}


static void CUT_acm_ParamValid_LocalDataSource_Add(void)
{
	STATUS status = ERROR;
	ApplicationInfo* appInfo = NULL;


	set_isInitialised(FALSE);
	status = LocalDataSource_Add(NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	status = LocalDataSource_Add(NULL);
	/* After modification in the localdatasource.c file replace OK with ERROR*/
	CU_ASSERT_EQUAL(status, OK);


	appInfo = (ApplicationInfo *)APIMalloc(sizeof(ApplicationInfo));
	set_isInitialised(TRUE);
	status = LocalDataSource_Add(appInfo);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	APIFree(appInfo);
}

static void CUT_acm_ParamValid_LocalDataSource_FindbyID(void)
{
	ULONG providerID = 0;
	ULONG appID = 0;
	ApplicationInfo* aInfo = NULL;
	STATUS status = ERROR;


	set_isInitialised(FALSE);
	status = LocalDataSource_FindbyID(providerID, appID, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	/* Enable this TC after adding fix for aInfo = NULL in localdatasource.c file
	genericFlag = 100;
	callCountCurrentElement = 1;
	set_isInitialised(TRUE);
	status = LocalDataSource_FindbyID(providerID, appID, NULL);
	CU_ASSERT_EQUAL(status, ERROR);
	callCountCurrentElement = 5;
	genericFlag = 0;
	*/

	providerID = 1;
	appID = 2;
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 1;
	set_isInitialised(TRUE);
	aInfo = (ApplicationInfo *)APIMalloc(sizeof(ApplicationInfo));
	status = LocalDataSource_FindbyID(providerID, appID, &aInfo);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	providerID = 1;
	appID = 100;
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 1;
	status = LocalDataSource_FindbyID(providerID, appID, &aInfo);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	callCountCurrentElement = 5;
	genericFlag = 0;


	APIFree(aInfo);
}

static void CUT_acm_ParamValid_LocalDataSource_RemovebyID(void)
{
	ULONG providerID = 0;
	ULONG appID = 0;
	UBYTE *version = NULL;
	STATUS status = ERROR;

	/* Enable this TC after adding fix for version = NULL in localdatasource.c file
	set_isInitialised(TRUE);
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, ERROR);
	*/


	set_isInitialised(FALSE);
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, ERROR);
	set_isInitialised(TRUE);


	providerID = 1;
	appID = 3;
	genericFlag = 4;
	version = (UBYTE *)APIMalloc(sizeof(char) * 5);
	strcpy((char *)version, (char*)"1.0");
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	set_theLocalDataSource(FALSE);
	appID = 4;
	genericFlag = 5;
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	genericFlag = 6;
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	set_theLocalDataSource(FALSE);
	appID = 100;
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 1;
	status = LocalDataSource_RemovebyID(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	APIFree(version);
}


static void CUT_acm_ParamValid_Localdatasource_Clean(void)
{
	/*1. empty LDS*/
	/*2. all DOWNLOAD_COMPLETE apps*/
	/*3. all invalid apps*/
	/*4. DOWNLOAD_COMPLETE and invalid apps*/
	/*5. error case: dir name creation fails*/
	/*6. error case: APIFFS_DeleteDir returns error.*/

	STATUS status = ERROR;
	LocalDataSource* theLocalDataSource = NULL;
	UBYTE* isInitialized = 0;
	UBYTE isModified = 0;
	ULONG count = 0;

	theLocalDataSource = Test_getTheLocalDataSource();
	isInitialized = Test_getIsInitialised();

	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;


	/*1. LocalDataSource not open*/
	resetCount();
	*isInitialized = 0;
	theLocalDataSource->isModified = FALSE;
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, ERROR);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, FALSE);

	/*2. empty LDS*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, FALSE);


	/*3. all DOWNLOAD_COMPLETE apps*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	updateDownloadStatus(0,DOWNLOAD_FINISHED);
	updateDownloadStatus(1,DOWNLOAD_FINISHED);
	updateDownloadStatus(2,DOWNLOAD_FINISHED);
	updateDownloadStatus(3,DOWNLOAD_FINISHED);
	updateDownloadStatus(4,DOWNLOAD_FINISHED);
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, FALSE);
	count = getCount(5);
	CU_ASSERT_EQUAL(count, 5);

	/*3. all invalid apps*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	theLocalDataSource->numRecords = 5;
	updateDownloadStatus(0,DOWNLOAD_STATUS_INVALID);
	updateDownloadStatus(1,DOWNLOAD_STARTED);
	updateDownloadStatus(2,DOWNLOAD_MARK_FOR_DELETE);
	updateDownloadStatus(3,DOWNLOAD_STARTED);
	updateDownloadStatus(4,DOWNLOAD_MARK_FOR_DELETE);
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, TRUE);
	count = theLocalDataSource->numRecords;
	CU_ASSERT_EQUAL(count, 0);
	count = getCount(3);
	CU_ASSERT_EQUAL(count, 5);


	/*4. DOWNLOAD_COMPLETE and invalid apps*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	theLocalDataSource->numRecords = 5;
	updateDownloadStatus(0,DOWNLOAD_STATUS_INVALID);
	updateDownloadStatus(1,DOWNLOAD_FINISHED);
	updateDownloadStatus(2,DOWNLOAD_MARK_FOR_DELETE);
	updateDownloadStatus(3,DOWNLOAD_FINISHED);
	updateDownloadStatus(4,DOWNLOAD_STARTED);
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, TRUE);
	count = theLocalDataSource->numRecords;
	CU_ASSERT_EQUAL(count, 2);
	count = getCount(3);
	CU_ASSERT_EQUAL(count, 3);
	count = getCount(5);
	CU_ASSERT_EQUAL(count, 8);


	/*5. error case: dir name creation fails*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	theLocalDataSource->numRecords = 5;
	updateMallocErrorFlag(TRUE);
	updateDirDelErrorFlag(FALSE);
	updateDownloadStatus(0,DOWNLOAD_STATUS_INVALID);
	updateDownloadStatus(1,DOWNLOAD_FINISHED);
	updateDownloadStatus(2,DOWNLOAD_MARK_FOR_DELETE);
	updateDownloadStatus(3,DOWNLOAD_FINISHED);
	updateDownloadStatus(4,DOWNLOAD_STARTED);
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, ERROR);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, FALSE);
	count = theLocalDataSource->numRecords;
	CU_ASSERT_EQUAL(count, 5);
	count = getCount(5);
	CU_ASSERT_EQUAL(count, 5);

	/*6. error case: APIFFS_DeleteDir returns error.*/
	resetCount();
	*isInitialized = 1;
	theLocalDataSource->isModified = FALSE;
	theLocalDataSource->numRecords = 5;
	updateDirDelErrorFlag(TRUE);
	updateMallocErrorFlag(FALSE);
	updateDownloadStatus(0,DOWNLOAD_STATUS_INVALID);
	updateDownloadStatus(1,DOWNLOAD_FINISHED);
	updateDownloadStatus(2,DOWNLOAD_MARK_FOR_DELETE);
	updateDownloadStatus(3,DOWNLOAD_FINISHED);
	updateDownloadStatus(4,DOWNLOAD_STARTED);
	status = LocalDataSource_Clean();
	CU_ASSERT_EQUAL(status, ERROR);
	isModified = theLocalDataSource->isModified;
	CU_ASSERT_EQUAL(isModified, FALSE);
	count = theLocalDataSource->numRecords;
	CU_ASSERT_EQUAL(count, 5);
	count = getCount(5);
	CU_ASSERT_EQUAL(count, 5);
}



static void CUT_acm_ParamValid_LocalDataSource_DeleteOrphanFiles(void)
{
	STATUS status = ERROR;


	set_isInitialised(FALSE);
	status = LocalDataSource_DeleteOrphanFiles();
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	updateMallocErrorFlag(TRUE);
	status = LocalDataSource_DeleteOrphanFiles();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	updateMallocErrorFlag(FALSE);


	/* 	Yet to complete.
	 	Below static API will also be covered through this
		static USHORT identifyAppStoreDirectories(DirNames *head)
	*/
}


static void CUT_acm_ParamValid_LocalDataSource_DeleteAll(void)
{
	STATUS status = ERROR;

	status = LocalDataSource_DeleteAll();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	genericFlag = 10;
	updateDirDelErrorFlag(TRUE);
	status = LocalDataSource_DeleteAll();
	CU_ASSERT_EQUAL(status, ERROR);
	genericFlag = 0;

}

static void CUT_acm_ParamValid_LocalDataSource_Delete(void)
{
	ApplicationInfo* appInfo = NULL;
	STATUS status = ERROR;

	status = LocalDataSource_Delete(appInfo);
	CU_ASSERT_EQUAL(status, ERROR);


	appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	appInfo->appID = 1;
	appInfo->providerID = 2;
	appInfo->version = (UBYTE*)APIMalloc(sizeof(char)*5);
	strcpy((char *)appInfo->version,"2.0");
	status = LocalDataSource_Delete(appInfo);
	CU_ASSERT_EQUAL(status, ERROR);


	updateDirDelErrorFlag(FALSE);
	status = LocalDataSource_Delete(appInfo);
	CU_ASSERT_EQUAL(status, OK);


	APIFree(appInfo->version);
	APIFree(appInfo);
}

static void CUT_acm_ParamValid_LocalDataSource_GetLastDownloadTime(void)
{
	ULONG* lastDownloadTime = NULL;
	STATUS status = ERROR;


	status = LocalDataSource_GetLastDownloadTime(lastDownloadTime);
	CU_ASSERT_EQUAL(status, ERROR);


	set_theLocalDataSource(TRUE);
	status = LocalDataSource_GetLastDownloadTime(lastDownloadTime);
	CU_ASSERT_EQUAL(status, OK);

}


static void CUT_acm_ParamValid_LocalDataSource_UpdateDownLoadStatus(void)
{
	ULONG providerID = 0;
	ULONG appID = 0;
	UBYTE *version = NULL;
	STATUS status = ERROR;

	/* Enable this after fixing version = NULL case in localdatasource.c file
	set_isInitialised(TRUE);
	status = LocalDataSource_UpdateDownLoadStatus(providerID, appID, version);
	CU_ASSERT_EQUAL(status, ERROR);
	*/

	set_isInitialised(FALSE);
	status = LocalDataSource_UpdateDownLoadStatus(providerID, appID, version);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	providerID = 1;
	appID = 4;
	version = (UBYTE *)APIMalloc(sizeof(char) * 5);
	strcpy((char *)version, (char *)"1.0");
	status = LocalDataSource_UpdateDownLoadStatus(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	status = LocalDataSource_UpdateDownLoadStatus(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	strcpy((char *)version, (char*)"2.0");
	status = LocalDataSource_UpdateDownLoadStatus(providerID, appID, version);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	APIFree(version);

}



static void CUT_acm_ParamValid_LocalDataSource_MarkOldApplicationInvalid(void)
{
	ApplicationInfo* applicationInfo = NULL;
	STATUS status = 0;


	set_isInitialised(TRUE);
	status = LocalDataSource_MarkOldApplicationInvalid(applicationInfo);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(FALSE);
	status = LocalDataSource_MarkOldApplicationInvalid(applicationInfo);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	applicationInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	/* Enable this after fixing version = NULL case in laocaldatasource.c file
	applicationInfo->version = NULL;
	status = LocalDataSource_MarkOldApplicationInvalid(applicationInfo);
	CU_ASSERT_EQUAL(status, ERROR);
	*/

	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	applicationInfo->providerID = 1;
	applicationInfo->appID = 2;
	applicationInfo->version = (UBYTE *)APIMalloc(sizeof(char) * 5);
	strcpy((char *)applicationInfo->version, (char*)"1.0");
	status = LocalDataSource_MarkOldApplicationInvalid(applicationInfo);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);


	strcpy((char *)applicationInfo->version, (char*)"2.0");
	status = LocalDataSource_MarkOldApplicationInvalid(applicationInfo);
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_OK);
	genericFlag = 0;


	APIFree(applicationInfo->version);
	APIFree(applicationInfo);

}


static void CUT_acm_ParamValid_LocalDataSource_GetTotalConsumedSize(void)
{
	STATUS status = ERROR;
	ULONG totalSize = 0;
	ApplicationInfo *appInfoList = NULL;
	ApplicationInfo **appInfoList2 = NULL;
	ULONG numberOfAppInfos = 0;
	int appInfo_index = 0;


	set_isInitialised(FALSE);
	status = LocalDataSource_GetTotalConsumedSize(&totalSize, &appInfoList,numberOfAppInfos);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	genericFlag = 6;
	status = LocalDataSource_GetTotalConsumedSize(&totalSize, &appInfoList,numberOfAppInfos);
	CU_ASSERT_EQUAL(status, OK);
	genericFlag = 0;


	numberOfAppInfos = 3;
	appInfoList2 = APIMalloc(numberOfAppInfos * sizeof(ApplicationInfo *));
	for(appInfo_index = 0; appInfo_index < numberOfAppInfos; appInfo_index++)
	{
		appInfoList2[appInfo_index] = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
		appInfoList2[appInfo_index]->providerID = 1;
		appInfoList2[appInfo_index]->appID = appInfo_index+1;
	}
	set_isInitialised(TRUE);
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	status = LocalDataSource_GetTotalConsumedSize(&totalSize, appInfoList2,numberOfAppInfos);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(totalSize, 20);


	callCountCurrentElement = 0;
	totalSize = 0;
	appInfoList2[0]->appID = 10;
	appInfoList2[1]->appID = 11;
	appInfoList2[2]->appID = 12;
	status = LocalDataSource_GetTotalConsumedSize(&totalSize, appInfoList2,numberOfAppInfos);
	CU_ASSERT_EQUAL(status, OK);
	CU_ASSERT_EQUAL(totalSize, 50);
	genericFlag = 0;


	APIFree(appInfoList2);
	for(appInfo_index = 0; appInfo_index < numberOfAppInfos; appInfo_index++)
	{
		APIFree(appInfoList2[appInfo_index]);
	}

}

static void CUT_acm_ParamValid_LocalDataSource_UpdateFileNameForDownloadProgress(void)
{
	ULONG providerID = 0;
	ULONG appID = 0;
	UBYTE *version = NULL;
	UBYTE *fileName = NULL;
	STATUS status = ERROR;

	set_isInitialised(FALSE);
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, ERROR);


	/* Enable this after fixing vesrion = NULL case in localdatasource.c file
	set_isInitialised(TRUE);
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, ERROR);
	*/

	version = (UBYTE *)APIMalloc(sizeof(char) * 5);
	strcpy((char *)version, "1.0");
	/* Enable this after fixing fileName = NULL case in localdatasource.c file
	set_isInitialised(TRUE);
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, ERROR);
	*/

	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	set_isInitialised(TRUE);
	updateDownloadStatus(2, DOWNLOAD_STARTED);
	providerID = 1;
	appID = 3;
	fileName = (UBYTE *)APIMalloc(sizeof(char) * 10);
	strcpy((char *)fileName, "testname");
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, OK);


	updateDownloadStatus(4, DOWNLOAD_STARTED);
	appID = 5;
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, OK);


	updateDownloadStatus(4, DOWNLOAD_FINISHED);
	appID = 5;
	status = LocalDataSource_UpdateFileNameForDownloadProgress(providerID, appID, version, fileName);
	CU_ASSERT_EQUAL(status, OK);
	genericFlag = 0;


	APIFree(version);
	APIFree(fileName);

}

static void CUT_acm_ParamValid_LocalDataSource_Read(void)
{
	STATUS status = ERROR;
	AppCatalog* catalog = NULL;
	LONG startRecordIndex = 0;
	ULONG numRecords = 0;
	ULONG numInvalidApps = 0;


	/* Enable this TC after taking care of NULL scenarios for catalog in Localdatasource.c file
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);
	*/

	set_isInitialised(FALSE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	catalog = (AppCatalog* )APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	numRecords = 2;
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	catalog->appCatalogFilterParam.filterSet = 1;
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	set_isInitialised(TRUE);
	failurecaseFlag = 1;
	numRecords = 2;
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);
	failurecaseFlag = 0;


	set_theLocalDataSource(TRUE);
	set_isInitialised(TRUE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	set_theLocalDataSource(TRUE);
	set_isInitialised(TRUE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);


	genericFlag = 100;
	callCountCurrentElement = 0;
	failurecaseFlag = 2;
	updateDownloadStatus(2,DOWNLOAD_FINISHED);
	set_theLocalDataSource(TRUE);
	set_isInitialised(TRUE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, OK);


	set_isInitialised(TRUE);
	updateMallocErrorFlag(TRUE);
	set_theLocalDataSource(TRUE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);
	updateMallocErrorFlag(FALSE);


	updateDownloadStatus(2,DOWNLOAD_STARTED);
	set_isInitialised(TRUE);
	updateMallocErrorFlag(TRUE);
	set_theLocalDataSource(TRUE);
	status = LocalDataSource_Read(catalog, startRecordIndex, numRecords, &numInvalidApps);
	CU_ASSERT_EQUAL(status, ERROR);
	updateMallocErrorFlag(FALSE);

	genericFlag = 0;

	APIFree(catalog);
}


static void CUT_acm_ParamValid_LocalDataSource_GetCache(void)
{
	/* Only NULL scenario is verified here. List is not simulated */
	CU_ASSERT_PTR_EQUAL(*(LocalDataSource_GetCache()), NULL);
}


static void CUT_acm_ParamValid_LocalDataSource_GetFilteredCache(void)
{
	/* Only NULL scenario is verified here. Filtered list is not simulated */
	CU_ASSERT_PTR_EQUAL(*(LocalDataSource_GetFilteredCache()), NULL);
}



static void CUT_acm_ParamValid_LocalDataSource_DestroyFilteredCache(void)
{
	LocalDataSource* source = NULL;
	STATUS status = ERROR;

	status = LocalDataSource_DestroyFilteredCache(source);
	CU_ASSERT_EQUAL(status, OK);

	genericFlag = 2;
	status = LocalDataSource_DestroyFilteredCache(source);
	/* Replace OK with ERROR after fixing the ERROR scenario in localdatasource.c file*/
	CU_ASSERT_EQUAL(status, OK);
	genericFlag = 0;

}

static void CUT_acm_ParamValid_LocalDataSource_UpdateAppInfoDetails(void)
{
	STATUS status = ERROR;
	ULONG providerID = 0;
	ULONG appID = 0;
	UBYTE *version = NULL;
	UBYTE *uri = NULL;
	UBYTE *rootDirName = NULL;


	set_isInitialised(FALSE);
	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	status = LocalDataSource_UpdateAppInfoDetails(providerID, appID, version, uri, rootDirName);
	CU_ASSERT_EQUAL(status, ERROR);


	/* Fix null cases for below and add TC for them
		version, uri, rootDirName
	*/

	set_isInitialised(TRUE);
	providerID = 1;
	appID = 3;
	version = (UBYTE*)APIMalloc(sizeof(char)*5);
	strcpy((char *)version,"2.0");
	uri = (UBYTE*)APIMalloc(sizeof(char)*10);
	strcpy((char *)uri,"testuri");
	rootDirName = (UBYTE*)APIMalloc(sizeof(char)*10);
	strcpy((char *)rootDirName,"testdir");
	status = LocalDataSource_UpdateAppInfoDetails(providerID, appID, version, uri, rootDirName);
	CU_ASSERT_EQUAL(status, OK);


	strcpy((char *)version,"1.0");
	status = LocalDataSource_UpdateAppInfoDetails(providerID, appID, version, uri, rootDirName);
	CU_ASSERT_EQUAL(status, OK);
	genericFlag = 0;


	APIFree(version);
	APIFree(uri);
	APIFree(rootDirName);

}

static void CUT_acm_ParamValid_LocalDataSource_Datasource_Utility_createDirName(void)
{
	ApplicationInfo* appInfo = (ApplicationInfo*)APIMalloc(sizeof(ApplicationInfo));
	UBYTE isNewDirPath = 0;
	UBYTE *rval = NULL;

	genericFlag = 100; /* To create list */
	callCountCurrentElement = 0;
	appInfo->appID = 1;
	appInfo->providerID = 2;
	appInfo->version = (UBYTE*)APIMalloc(sizeof(char)*5);
	strcpy((char *)appInfo->version,"2.0");
	rval = Datasource_Utility_createDirName(appInfo, isNewDirPath);
	CU_ASSERT_PTR_NOT_NULL(rval);
	genericFlag = 0;


	APIFree(appInfo->version);
	APIFree(appInfo);
}

static void CUT_acm_ParamValid_LocalDataSource_Open(void)
{
	STATUS status = ERROR;


	genericFlag = 12;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_NO_APP_IN_DATABASE);


	set_isInitialised(TRUE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_ALREADY_OPEN);


	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_NO_APP_IN_DATABASE);


	updateMallocErrorFlag(TRUE);
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_NO_APP_IN_DATABASE);
	updateMallocErrorFlag(FALSE);


	genericFlag = 11;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_ERROR_READING_FILE);


	genericFlag = 13;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_ERROR_READING_FILE);


	genericFlag = 15;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_NO_APP_IN_DATABASE);


	genericFlag = 14;
	failurecaseFlag = 3;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_ERROR_WRITING_FILE);
	failurecaseFlag = 0;


	genericFlag = 14;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATASOURCE_NO_APP_IN_DATABASE);


	updateMallocErrorFlag(TRUE);
	genericFlag = 14;
	set_isInitialised(FALSE);
	status = LocalDataSource_Open();
	CU_ASSERT_EQUAL(status, LOCAL_DATABASE_GENERAL_ERROR);
	updateMallocErrorFlag(FALSE);

	genericFlag = 0;

}



static int Cunit_acm_init_suite( void )
{
	createAppInfoStubs();
	return ( 0 );
}

static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_GetMetaData", CUT_acm_ParamValid_LocalDataSource_GetMetaData);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_UpdateDownloadTime", CUT_acm_ParamValid_LocalDataSource_UpdateDownloadTime);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_Close", CUT_acm_ParamValid_LocalDataSource_Close);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_Save", CUT_acm_ParamValid_LocalDataSource_Save);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_Add", CUT_acm_ParamValid_LocalDataSource_Add);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_FindbyID", CUT_acm_ParamValid_LocalDataSource_FindbyID);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_RemovebyID", CUT_acm_ParamValid_LocalDataSource_RemovebyID);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_Clean", CUT_acm_ParamValid_Localdatasource_Clean);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_DeleteOrphanFiles", CUT_acm_ParamValid_LocalDataSource_DeleteOrphanFiles);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_DeleteAll", CUT_acm_ParamValid_LocalDataSource_DeleteAll);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_Delete", CUT_acm_ParamValid_LocalDataSource_Delete);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_GetLastDownloadTime", CUT_acm_ParamValid_LocalDataSource_GetLastDownloadTime);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_UpdateDownLoadStatus", CUT_acm_ParamValid_LocalDataSource_UpdateDownLoadStatus);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_MarkOldApplicationInvalid", CUT_acm_ParamValid_LocalDataSource_MarkOldApplicationInvalid);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_GetTotalConsumedSize", CUT_acm_ParamValid_LocalDataSource_GetTotalConsumedSize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_UpdateFileNameForDownloadProgress", CUT_acm_ParamValid_LocalDataSource_UpdateFileNameForDownloadProgress);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_Read", CUT_acm_ParamValid_LocalDataSource_Read);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_GetCache", CUT_acm_ParamValid_LocalDataSource_GetCache);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_GetFilteredCache", CUT_acm_ParamValid_LocalDataSource_GetFilteredCache);
	test_handle  = CU_add_test(suite_handle, "ParamValid_Localdatasource_DestroyFilteredCache", CUT_acm_ParamValid_LocalDataSource_DestroyFilteredCache);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_UpdateAppInfoDetails", CUT_acm_ParamValid_LocalDataSource_UpdateAppInfoDetails);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_Datasource_Utility_createDirName", CUT_acm_ParamValid_LocalDataSource_Datasource_Utility_createDirName);
	test_handle  = CU_add_test(suite_handle, "ParamValid_LocalDataSource_Open", CUT_acm_ParamValid_LocalDataSource_Open);

}


static int Cunit_acm_clean_suite( void )
{
	destroyAppInfoStubs();
	return ( 0 );
}


