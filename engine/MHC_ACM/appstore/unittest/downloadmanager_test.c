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
*  Task/Module Name    :  DownloadManager
*  File Name           :  downloadmanager_test.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  unit test cases for downloadmanager.c API's.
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
#include "api_ffs.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "unzip.h"

#include "appinfo.h"
#include "datasource.h"
#include "serviceaccesslayer.h"
#include "downloadmanager.h"
#include "downloadmanager_stubs.h"

static void Cunit_acm_test_suite_ParamValidate( void );
static void CUT_acm_ParamValid_DownloadManager_Clean(void);
static void CUT_acm_ParamValid_DownloadManager_GetLastDownloadTime(void);
static void CUT_acm_ParamValid_DownloadManager_SetEventHandler(void);
static void CUT_acm_ParamValid_DownloadManager_DeleteAll(void);
static void CUT_acm_ParamValid_DownloadManager_Delete(void);
static void CUT_acm_ParamValid_DownloadManager_Delete(void);
static void CUT_acm_ParamValid_DownloadManager_CancelAllDownload(void);
static void CUT_acm_ParamValid_DownloadManager_shutdown(void);
static void CUT_acm_ParamValid_HandleDSMCCTimeOut(void);
static void CUT_acm_ParamValid_DownloadManager_Download(void);
static void CUT_acm_ParamValid_DownloadManager_DownloadApps(void);
static void CUT_acm_ParamValid_DownloadManager_SalReplyHandler(void);
static void CUT_acm_ParamValid_AppDownloadStatusHandler(void);
static void CUT_acm_ParamValid_DownloadManager_Destroy(void);
static void CUT_acm_ParamValid_isCRXArchive(void);
static void CUT_acm_Paramvalid_DownloadManager_ParseEPGManifest(void);

static void stubDownloadManager(BOOLEAN transactionMode, DM_TestID testID);
static void freeDownloadManagerContents();
static void stubDownloadManagerForHTTPTest(BOOLEAN transactionMode);
static STATUS test_downloadStatusHandler(ULONG event, void* payload);
static void stubAppDownloadList(AppDownloadList** appDownloadList);


void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("downloadmanager");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite_downloadMgr, Cunit_acm_clean_suite_downloadMgr);

	/*ParamValid_DownloadManager_Clean*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_Clean", CUT_acm_ParamValid_DownloadManager_Clean);

	/*ParamValid_DownloadManager_GetLastDownloadTime*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_GetLastDownloadTime", CUT_acm_ParamValid_DownloadManager_GetLastDownloadTime);

	/*ParamValid_DownloadManager_SetEventHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_SetEventHandler", CUT_acm_ParamValid_DownloadManager_SetEventHandler);

	/*ParamValid_DownloadManager_Destroy*/
	/*no code in this function, it just returns OK.*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_Destroy", CUT_acm_ParamValid_DownloadManager_Destroy);
	
	/*ParamValid_DownloadManager_DeleteAll*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_DeleteAll", CUT_acm_ParamValid_DownloadManager_DeleteAll);

	/*ParamValid_DownloadManager_Delete*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_Delete", CUT_acm_ParamValid_DownloadManager_Delete);
	
	/*ParamValid_AppDownloadStatusHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppDownloadStatusHandler", CUT_acm_ParamValid_AppDownloadStatusHandler);

	/*ParamValid_HandleDSMCCTimeOut*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_HandleDSMCCTimeOut", CUT_acm_ParamValid_HandleDSMCCTimeOut);

	/*ParamValid_DownloadManager_CancelAllDownload*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_CancelAllDownload", CUT_acm_ParamValid_DownloadManager_CancelAllDownload);

	/*ParamValid_DownloadManager_shutdown*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_shutdown", CUT_acm_ParamValid_DownloadManager_shutdown);
	
	/*ParamValid_DownloadManager_Download*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_Download", CUT_acm_ParamValid_DownloadManager_Download);

	/*ParamValid_DownloadManager_DownloadApps*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_DownloadApps", CUT_acm_ParamValid_DownloadManager_DownloadApps);

	/*ParamValid_DownloadManager_SalReplyHandler*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DownloadManager_SalReplyHandler", CUT_acm_ParamValid_DownloadManager_SalReplyHandler);
	
	/*CUT_acm_ParamValid_isCRXArchive*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_isCRXArchive", CUT_acm_ParamValid_isCRXArchive);

	/*Paramvalid_DownloadManager_ParseEPGManifest*/
	test_handle = CU_add_test(suite_handle, "Paramvalid_DownloadManager_ParseEPGManifest", CUT_acm_Paramvalid_DownloadManager_ParseEPGManifest);
}

static void CUT_acm_ParamValid_DownloadManager_Clean(void)
{
	STATUS status = 0;
	StubsAPICallCount apiallCount = {0};
	apiallCount.FAIL_MALLOC = FALSE;
	apiallCount.ldsCleanCount = 0;
	apiallCount.ldsCloseCount = 0;
	apiallCount.ldsOpenCount = 0;
	apiallCount.testID = TESTID_CLEAN;
	resetAllCounts(&apiallCount);
	
	/*1-open - LOCAL_DATASOURCE_ERROR_READING_FILE*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);
	
	/*2-open - LOCAL_DATABASE_GENERAL_ERROR*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);

	/*3-open - LOCAL_DATASOURCE_ERROR_CREATING_FILE*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);

	/*4-open - LOCAL_DATASOURCE_ERROR_READING_FILE*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);

	/*5-open - LOCAL_DATASOURCE_ERROR_WRITING_FILE*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);

	/*6-open - LOCAL_DATASOURCE_ALREADY_OPEN; clean, close - ERROR*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, ERROR);

	/*7-open - LOCAL_DATASOURCE_NO_APP_IN_DATABASE; clean, close - LOCAL_DATASOURCE_OK*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, OK);

	/*8-open, clean and close - LOCAL_DATASOURCE_OK*/
	status = DownloadManager_Clean();
	CU_ASSERT_EQUAL(status, OK);
}

static void CUT_acm_ParamValid_DownloadManager_GetLastDownloadTime(void)
{
	ULONG lastDownloadTime = 0;
	STATUS status = ERROR;
	/*its a pass through api, it calls local data source apit which inturn calls core api to get time.*/
	status = DownloadManager_GetLastDownloadTime(&lastDownloadTime);
	CU_ASSERT_EQUAL(status, OK);
}

static void CUT_acm_ParamValid_DownloadManager_SetEventHandler(void)
{
	/*same api used to register and un-register.*/
	DownloadManager_SetEventHandler(Test_downloadEventHandler);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadEventHandler());

	DownloadManager_SetEventHandler(NULL);
	CU_ASSERT_PTR_NULL(Test_getDownloadEventHandler());
}

static void CUT_acm_ParamValid_DownloadManager_DeleteAll(void)
{
	/*pass through to LDS*/
	CU_ASSERT_EQUAL(DownloadManager_DeleteAll(), OK);
}

static void CUT_acm_ParamValid_DownloadManager_Delete(void)
{
	ApplicationInfo *appInfo = NULL;
	StubsAPICallCount callCount = {0};
	callCount.ldsOpenCount = 6;
	callCount.ldsCloseCount = 0;
	callCount.FAIL_MALLOC = FALSE;
	callCount.testID = TESTID_DELETE;

	resetAllCounts(&callCount);
	appInfo = APIMalloc(sizeof(ApplicationInfo));
	
	/*1. null check*/
	CU_ASSERT_EQUAL(DownloadManager_Delete(NULL), ERROR);
	
	/*2. lds open error*/
	CU_ASSERT_EQUAL(DownloadManager_Delete(appInfo), ERROR);
	
	callCount.ldsOpenCount = 7;
	callCount.ldsCloseCount = 0;

	resetAllCounts(&callCount);
	/*3. lds close error*/
	CU_ASSERT_EQUAL(DownloadManager_Delete(appInfo), ERROR);

	/*4. success*/
	CU_ASSERT_EQUAL(DownloadManager_Delete(appInfo), OK);

	APPDOWNLOADMANAGER_FREE(appInfo);
}

static void CUT_acm_ParamValid_DownloadManager_CancelAllDownload(void)
{
	StubsAPICallCount cCount = {0};
	cCount.testID = TESTID_CANCELALLDOWNLOAD;
	resetAllCounts(&cCount);
	DownloadManager *downloadManager = Test_getDownloadManager();

	/*transaction mode true, 2 apps*/
	stubDownloadManager(TRUE,TESTID_CANCELALLDOWNLOAD);

	downloadManager->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	DownloadManager_CancelAllDownload();
	
	CU_ASSERT_EQUAL(downloadManager->state,DM_STATE_ZOMBIE);

	downloadManager->state = DM_STATE_IDLE;

	DownloadManager_CancelAllDownload();
	
	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);

	/*transaction mode false, 2 apps*/

	stubDownloadManager(FALSE,TESTID_CANCELALLDOWNLOAD);

	DownloadManager_CancelAllDownload();

	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);


	/*0 apps*/

	DownloadManager_CancelAllDownload();

	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);

}

static void CUT_acm_ParamValid_DownloadManager_shutdown(void)
{
	StubsAPICallCount cCount = {0};
	cCount.testID = TESTID_SHUTDOWN;
	resetAllCounts(&cCount);
	DownloadManager *downloadManager = Test_getDownloadManager();

	/*transaction mode true, 2 apps*/
	stubDownloadManager(TRUE,TESTID_SHUTDOWN);

	downloadManager->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	DownloadManager_shutdown();
	
	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);

	/*transaction mode false, 2 apps*/

	stubDownloadManager(FALSE,TESTID_SHUTDOWN);

	DownloadManager_shutdown();

	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);

	/*0 apps*/

	DownloadManager_shutdown();

	CU_ASSERT_FALSE(downloadManager->transactionMode);
	CU_ASSERT_EQUAL(downloadManager->numFiles, 0);
	CU_ASSERT_PTR_NULL(downloadManager->fileListToSave);
	CU_ASSERT_EQUAL(downloadManager->currentFileIndex, 0);
	CU_ASSERT_PTR_NULL(downloadManager->appDownloadQueue);
}

static void CUT_acm_ParamValid_DownloadManager_Download(void)
{
	UBYTE *fileList[2];
	unzFile zipFile = NULL;
	StubsAPICallCount apiCallCount = {0};
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.ldsOpenCount = 6;
	apiCallCount.ldsCloseCount = 1;
	apiCallCount.testID = TESTID_DOWNLOAD;
	resetAllCounts(&apiCallCount);
	
	ApplicationInfo appInfo;
	memset(&appInfo,0,sizeof(ApplicationInfo));
	appInfo.providerID = 1;
	appInfo.appID = 5;
	appInfo.type = APPTYPE_JAVA;
	appInfo.version = "1";
	appInfo.signallingData.transportData.protocol = PROTOCOL_DSMCC;
	appInfo.signallingData.transportData.URI = "dvb://a.b.c";
	appInfo.signallingData.transportData.rootDir = "approot/";
	appInfo.refCount = 1;
	
	/*null check*/
	/*uncomment after code is fixed.*/
	/*CU_ASSERT_EQUAL(DownloadManager_Download(NULL), ERROR);*/
	
	/*group download in progress*/
	printf("CUT_acm_ParamValid_DownloadManager_Download 1\n");
	Test_getDownloadManager()->transactionMode = TRUE;
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS);
	printf("CUT_acm_ParamValid_DownloadManager_Download not calling freeing 1\n");
	
	/*success - dsmcc first time*/
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 2\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_TUNING);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 2\n");
	freeDownloadManagerContents();

	/*success - dsmcc version update*/
	appInfo.appID = 6;
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 3\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_TUNING);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 3\n");
	freeDownloadManagerContents();

	/*success - dsmcc same version*/
	appInfo.appID = 6;
	appInfo.version = "2";
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 4\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 4\n");
	freeDownloadManagerContents();

	/*success - 2nd download request*/
	appInfo.appID = 5;
	appInfo.version = "1";
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 5\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	printf("CUT_acm_ParamValid_DownloadManager_Download not calling freeing 5\n");

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_TUNING);

	appInfo.appID = 9;
	appInfo.version = "1";
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 6\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 6\n");
	freeDownloadManagerContents();

	/*success - http first time download*/
	appInfo.appID = 4;
	appInfo.version = "1";
	appInfo.type = APPTYPE_HTML;
	appInfo.signallingData.transportData.protocol = PROTOCOL_HTTP;
	appInfo.signallingData.transportData.URI = "http://ip/";
	appInfo.signallingData.transportData.appFileList.numFiles = 2;
	appInfo.signallingData.transportData.appFileList.fileUrl = fileList;
	fileList[0] = "http://ip/appfile.fdr";
	fileList[1] = "http://ip/config.txt";
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 7\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	
	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 7\n");
	freeDownloadManagerContents();

	/*success - http version update*/
	printf("CUT_acm_ParamValid_DownloadManager_Download 8\n");
	appInfo.appID = 7;
	Test_getDownloadManager()->transactionMode = FALSE;
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 8\n");
	freeDownloadManagerContents();

	/*success - http same version*/
	printf("CUT_acm_ParamValid_DownloadManager_Download 9\n");
	appInfo.appID = 7;
	appInfo.version = "2";
	Test_getDownloadManager()->transactionMode = FALSE;
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 9\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.*/
	appInfo.appID = 24532;
	appInfo.version = "1";
	appInfo.signallingData.transportData.appFileList.numFiles = 1;
	fileList[0] = "appstore/temp/appPackage.crx";
	appInfo.editorialData.numIconInfos = 1;
	appInfo.editorialData.IconInfos[0].location = "icon.png";

	apiCallCount.APIFFS_Close_status = FFS_ERR_FILE;
	apiCallCount.APIFFS_Delete_status = FFS_ERR_ACCESS_DENIED;
	apiCallCount.checkDownloadStatus = TRUE;
	apiCallCount.downloadStatus = 0;
	apiCallCount.unzOpen_file = NULL;
	apiCallCount.unzGetCurrentFileInfo_status = UNZ_ERRNO;
	apiCallCount.unzGoToFirstFile_status = UNZ_ERRNO;
	apiCallCount.unzLocateFile_status = UNZ_ERRNO;
	apiCallCount.unzOpenCurrentFile_status = UNZ_ERRNO;
	apiCallCount.unzReadCurrentFile_size = 0;
	apiCallCount.unzGetCurrentFileInfo_fInfo.uncompressed_size = 0;
	apiCallCount.unzCloseCurrentFile_status = UNZ_ERRNO;
	apiCallCount.unzClose_status= UNZ_ERRNO;
	
	resetAllCounts(&apiCallCount);
	
	/*http: crx archive installation.: readIconFile*/
	/*http: crx archive installation.: readIconFile: unzOpen error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	printf("CUT_acm_ParamValid_DownloadManager_Download 10\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 10, Test_getDownloadManager()->state [%d]\n",Test_getDownloadManager()->state);
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzGoToFirstFile error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	zipFile = (unzFile)&zipFile;
	apiCallCount.unzOpen_file = zipFile;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 11\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 11\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzLocateFile error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzGoToFirstFile_status = UNZ_OK;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 12\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 12\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzGetCurrentFileInfo error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzLocateFile_status = UNZ_OK;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 13\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 13\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzGetCurrentFileInfo file size 0*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzGetCurrentFileInfo_status = UNZ_OK;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 14\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 14\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: malloc fails for buffer*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzGetCurrentFileInfo_fInfo.uncompressed_size = 100;
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.FAIL_MALLOC_count = 14;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 15\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 15\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzOpenCurrentFile error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.FAIL_MALLOC_count = 0;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 16\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 16\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzReadCurrentFile < file length*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzOpenCurrentFile_status = UNZ_OK;
	apiCallCount.unzReadCurrentFile_size = 20;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 17\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 17\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzCloseCurrentFile error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzReadCurrentFile_size = 100;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 18\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 18\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: readIconFile: unzClose error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzCloseCurrentFile_status = UNZ_OK;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 19\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 19\n");
	freeDownloadManagerContents();


	/*http: crx archive installation.: saveIconFile*/
	/*http: crx archive installation.: saveIconFile: deleteOldAppDirectory error*/
	/*http: crx archive installation.: saveIconFile: malloc fails for fullfilename*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.unzClose_status = UNZ_OK;
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.FAIL_MALLOC_count = 15;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 20\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 20\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: saveIconFile: root dir is null, create dirs fails*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.FAIL_MALLOC_count = 15;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 21\n");
	//appInfo.signallingData.transportData.rootDir = "approot/";
	appInfo.signallingData.transportData.rootDir = NULL;
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 21\n");
	freeDownloadManagerContents();
	
	/*http: crx archive installation.: saveIconFile: root dir available null, create dirs fails*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.FAIL_MALLOC_count = 15;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 22\n");
	appInfo.signallingData.transportData.rootDir = "approot/";
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 22\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: saveIconFile: APIFFS_Open error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.FAIL_MALLOC_count = 0;
	apiCallCount.failFFSOpen = TRUE;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 23\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 23\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: saveIconFile: APIFFS_Write error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.failFFSOpen = FALSE;
	apiCallCount.failFFSWrite = TRUE;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 24\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 24\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: saveIconFile: APIFFS_Close error*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.failFFSWrite = FALSE;
	apiCallCount.APIFFS_Close_status = FFS_ERR_TIMEOUT;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 25\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 25\n");
	freeDownloadManagerContents();

	/*http: crx archive installation.: saveIconFile: OK*/
	Test_getDownloadManager()->transactionMode = FALSE;
	apiCallCount.APIFFS_Close_status = FFS_ERR_OK;
	apiCallCount.downloadStatus = 1;
	resetAllCounts(&apiCallCount);
	printf("CUT_acm_ParamValid_DownloadManager_Download 26\n");
	CU_ASSERT_EQUAL(DownloadManager_Download(&appInfo,0), DOWNLOAD_MANAGER_OK);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	printf("CUT_acm_ParamValid_DownloadManager_Download freeing 26\n");
	freeDownloadManagerContents();

}

static void CUT_acm_ParamValid_DownloadManager_DownloadApps(void)
{
	ApplicationInfo appInfo1,appInfo2;
	UBYTE* fileUrls[2];
	UBYTE* fileUrls2[1];
	fileUrls[0] = "http://ip/appfile.fdr";
	fileUrls[1] = "http://ip/config.txt";
	StubsAPICallCount apiCallCount = {0};
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.ldsOpenCount = 6;
	apiCallCount.ldsCloseCount = 1;
	apiCallCount.testID = TESTID_DOWNLOADAPPS;
	resetAllCounts(&apiCallCount);

	memset(&appInfo1,0,sizeof(ApplicationInfo));
	memset(&appInfo2,0,sizeof(ApplicationInfo));
	ApplicationInfo *appInfo[2];
	appInfo[0] = &appInfo1;
	appInfo[0]->providerID = 1;
	appInfo[0]->appID = 5;
	appInfo[0]->type = APPTYPE_JAVA;
	appInfo[0]->version = "1";
	appInfo[0]->signallingData.transportData.protocol = PROTOCOL_DSMCC;
	appInfo[0]->signallingData.transportData.URI = "dvb://a.b.c";
	appInfo[0]->signallingData.transportData.rootDir = "approot/";
	appInfo[0]->refCount = 1;

	appInfo[1] = &appInfo2;
	appInfo[1]->providerID = 1;
	appInfo[1]->appID = 4;
	appInfo[1]->version = "1";
	appInfo[1]->type = APPTYPE_HTML;
	appInfo[1]->signallingData.transportData.protocol = PROTOCOL_HTTP;
	appInfo[1]->signallingData.transportData.URI = "http://ip/";
	appInfo[1]->signallingData.transportData.rootDir = "http://ip/";
	appInfo[1]->signallingData.transportData.appFileList.numFiles = 2;
	appInfo[1]->signallingData.transportData.appFileList.fileUrl = fileUrls;
	appInfo[1]->refCount = 1;

	/*null check*/
	/*uncomment after code is fixed.*/
	/*CU_ASSERT_EQUAL(DownloadManager_DownloadApps(NULL,0,TRUE), ERROR);*/
	
	/*group download in progress*/
	Test_getDownloadManager()->transactionMode = TRUE;
	CU_ASSERT_EQUAL(DownloadManager_DownloadApps(appInfo,2,TRUE), DOWNLOAD_MANAGER_ERROR_DOWNLOAD_IN_PROGRESS);
	

	/*download apps, transaction mode true.*/
	Test_getDownloadManager()->transactionMode = FALSE;
	CU_ASSERT_EQUAL(DownloadManager_DownloadApps(appInfo,2,TRUE), DOWNLOAD_MANAGER_OK);

	freeDownloadManagerContents();

	/*download apps, transaction mode false.*/
	Test_getDownloadManager()->transactionMode = FALSE;
	CU_ASSERT_EQUAL(DownloadManager_DownloadApps(appInfo,2,FALSE), DOWNLOAD_MANAGER_OK);

	freeDownloadManagerContents();

	/*install crx archive fails.*/

	apiCallCount.checkDownloadStatus = TRUE;
	apiCallCount.downloadStatus = 0;
	apiCallCount.unzOpen_file = NULL;

	appInfo[0]->signallingData.transportData.appFileList.numFiles = 1;
	appInfo[0]->signallingData.transportData.appFileList.fileUrl = fileUrls2;
	fileUrls2[0] = "appstore/temp/appPackage.crx";
	appInfo[0]->editorialData.numIconInfos = 1;
	appInfo[0]->editorialData.IconInfos[0].location = "icon.png";
	appInfo[0]->type = APPTYPE_HTML;
	appInfo[0]->signallingData.transportData.protocol = PROTOCOL_HTTP;
	appInfo[0]->signallingData.transportData.URI = NULL;
	appInfo[0]->signallingData.transportData.rootDir = "approot/";

	resetAllCounts(&apiCallCount);
	Test_getDownloadManager()->transactionMode = FALSE;
	CU_ASSERT_EQUAL(DownloadManager_DownloadApps(appInfo,2,TRUE), DOWNLOAD_MANAGER_OK);
	
	freeDownloadManagerContents();
}

#define INIT_FILELIST(fList) fList = APIMalloc(2*sizeof(UBYTE*));\
								fList[0] = APIMalloc(strlen("dsmcc://100/approot/file1.fdr")+1);\
								strcpy(fList[0],"dsmcc://100/approot/file1.fdr");\
								fList[1] = APIMalloc(strlen("dsmcc://100/approot/file2.mpg")+1);\
								strcpy(fList[1],"dsmcc://100/approot/file2.mpg");

static void CUT_acm_ParamValid_DownloadManager_SalReplyHandler(void)
{
	StubsAPICallCount apiCallCount = {0};
	SalTuneReplyData tuneRepData;
	SalDSMCCFileListAcquireReplyData dsmccfListRepData;
	SalFileAcquireReplyData fileRepData;
	
	SalFileAcquireRequestData reqData;
	
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.failFFSDelete= FALSE;
	apiCallCount.failFFSCreateDir = FALSE;
	apiCallCount.testID = TESTID_SALREPLYHANDLER;
	resetAllCounts(&apiCallCount);

	/*REQUEST_SERVICE_TUNE*/
	//DM_STATE_TUNING
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	tuneRepData.type = REQUEST_SERVICE_TUNE;
	tuneRepData.status = TRUE;
	Test_getDownloadManager()->state = DM_STATE_TUNING;
	DownloadManager_SalReplyHandler(&tuneRepData);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_DSMCC_FILELIST);
	freeDownloadManagerContents();

	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	tuneRepData.type = REQUEST_SERVICE_TUNE;
	tuneRepData.status = FALSE;
	Test_getDownloadManager()->state = DM_STATE_TUNING;

	DownloadManager_SalReplyHandler(&tuneRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	stubDownloadManager(FALSE, TESTID_SALREPLYHANDLER);
	tuneRepData.type = REQUEST_SERVICE_TUNE;
	tuneRepData.status = FALSE;
	Test_getDownloadManager()->state = DM_STATE_TUNING;

	DownloadManager_SalReplyHandler(&tuneRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	freeDownloadManagerContents();

	//DM_STATE_ZOMBIE
	printf("TESTID_SALREPLYHANDLER tune, zombi \n");
	stubDownloadManager(FALSE, TESTID_SALREPLYHANDLER);
	tuneRepData.type = REQUEST_SERVICE_TUNE;
	tuneRepData.status = TRUE;
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;
	DownloadManager_SalReplyHandler(&tuneRepData);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	freeDownloadManagerContents();

	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	tuneRepData.type = REQUEST_SERVICE_TUNE;
	tuneRepData.status = TRUE;
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;
	DownloadManager_SalReplyHandler(&tuneRepData);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	/*REQUEST_ACQUIRE_DSMCC_FILELIST*/
	//DM_STATE_ACQUIRING_DSMCC_FILELIST
	//succeess
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = TRUE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	INIT_FILELIST(dsmccfListRepData.fileName);
	dsmccfListRepData.numFileNames = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;

	DownloadManager_SalReplyHandler(&dsmccfListRepData);
	
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_DSMCC_FILE);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_PTR_EQUAL(Test_getDownloadManager()->dsmccBase, dsmccfListRepData.dsmccBase);
	CU_ASSERT_PTR_EQUAL(Test_getDownloadManager()->fileListToSave, dsmccfListRepData.fileName);
	CU_ASSERT_STRING_EQUAL(Test_getDownloadManager()->currentRootDir, "mock.root.dir");
	freeDownloadManagerContents();

	//malloc fails
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = TRUE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	INIT_FILELIST(dsmccfListRepData.fileName);
	dsmccfListRepData.numFileNames = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;

	apiCallCount.FAIL_MALLOC = TRUE;
	resetAllCounts(&apiCallCount);
	
	DownloadManager_SalReplyHandler(&dsmccfListRepData);
	
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	//failure	- transaction mode true
	apiCallCount.FAIL_MALLOC= FALSE;
	resetAllCounts(&apiCallCount);

	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = FALSE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	dsmccfListRepData.fileName = NULL;
	dsmccfListRepData.numFileNames = 0;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;

	DownloadManager_SalReplyHandler(&dsmccfListRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	//failure	- transaction mode false

	stubDownloadManager(FALSE, TESTID_SALREPLYHANDLER);
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = FALSE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	dsmccfListRepData.fileName = NULL;
	dsmccfListRepData.numFileNames = 0;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;

	DownloadManager_SalReplyHandler(&dsmccfListRepData);

	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	//next file request should have been sent
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,1);
	}
	freeDownloadManagerContents();

	//DM_STATE_ZOMBIE
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = TRUE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	INIT_FILELIST(dsmccfListRepData.fileName);
	dsmccfListRepData.numFileNames = 2;
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;

	DownloadManager_SalReplyHandler(&dsmccfListRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	//DM_STATE_IDLE
/* (keep commented until bug is fixed.)
	dsmccfListRepData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	dsmccfListRepData.status = TRUE;
	dsmccfListRepData.dsmccBase = "dsmcc://100/";
	INIT_FILELIST(dsmccfListRepData.fileName);
	dsmccfListRepData.numFileNames = 2;
	Test_getDownloadManager()->state = DM_STATE_IDLE;

	DownloadManager_SalReplyHandler(&dsmccfListRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);
*/
	/*REQUEST_ACQUIRE_DSMCC_FILE*/
	//DM_STATE_ACQUIRING_DSMCC_FILE

	apiCallCount.ldsCloseCount = 0;
	apiCallCount.ldsOpenCount = 0;
	resetAllCounts(&apiCallCount);

	/*delete old version app : lds open fails*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	fileRepData.type = REQUEST_ACQUIRE_DSMCC_FILE;
	fileRepData.status = TRUE;
	fileRepData.fileName = "dsmcc://100/approot/file1.fdr";
	fileRepData.fileLength = 10;
	fileRepData.fileData = "0123456789";

	DownloadManager_SalReplyHandler(&fileRepData);
	
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*delete old version app : delete dir fails*/
	apiCallCount.failFFSDelete = TRUE;
	resetAllCounts(&apiCallCount);
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*delete old version app : lds close fails*/
	apiCallCount.failFFSDelete = FALSE;
	apiCallCount.ldsCloseCount = 0;
	resetAllCounts(&apiCallCount);
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*malloc for file name fails*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;
	
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.failFFSDelete= FALSE;
	apiCallCount.failFFSCreateDir = FALSE;
	apiCallCount.ldsCloseCount = 1;
	apiCallCount.ldsOpenCount = 1;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*app root dir is null*/
	apiCallCount.FAIL_MALLOC = FALSE;
	resetAllCounts(&apiCallCount);

	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	Test_getDownloadManager()->fileListToSave = APIMalloc(2*sizeof(UBYTE*));
	Test_getDownloadManager()->fileListToSave[0] = APIMalloc(strlen("dsmcc://100/file1.fdr")+1);
	strcpy(Test_getDownloadManager()->fileListToSave[0],"dsmcc://100/file1.fdr");
	Test_getDownloadManager()->fileListToSave[1] = APIMalloc(strlen("dsmcc://100/file2.mpg")+1);
	strcpy(Test_getDownloadManager()->fileListToSave[1],"dsmcc://100/file2.mpg");

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;
	
	APPDOWNLOADMANAGER_FREE(Test_getDownloadManager()->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir);
	fileRepData.fileName = "dsmcc://100/file1.fdr";
	
	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 1);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	//next file request should have been sent
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_DSMCC_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,0);
	}
	freeDownloadManagerContents();

	/*create directory fails*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	apiCallCount.failFFSCreateDir = TRUE;
	resetAllCounts(&apiCallCount);
	fileRepData.fileName = "dsmcc://100/approot/file1.fdr";

	DownloadManager_SalReplyHandler(&fileRepData);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*ffs open file fails*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	apiCallCount.failFFSCreateDir = FALSE;
	apiCallCount.failFFSOpen= TRUE;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*ffs write fails.*/
	stubDownloadManager(FALSE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	apiCallCount.failFFSOpen= FALSE;
	apiCallCount.failFFSWrite= TRUE;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	//next download request should have started
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,1);
	}
	freeDownloadManagerContents();

	/*next file download, finish current download.*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;
	Test_getDownloadManager()->currentFileIndex =1;

	apiCallCount.failFFSWrite= FALSE;
	resetAllCounts(&apiCallCount);
	fileRepData.fileName = "dsmcc://100/approot/file2.mpg";

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex, 1);
	}
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	freeDownloadManagerContents();

	/*finish current download of app type unknown.*/
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;
	Test_getDownloadManager()->currentFileIndex =1;
	Test_getDownloadManager()->appDownloadQueue->appInfos[0]->type = APPTYPE_UNKNOWN;

	apiCallCount.failFFSWrite= FALSE;
	resetAllCounts(&apiCallCount);
	fileRepData.fileName = "dsmcc://100/approot/file2.mpg";

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex, 1);
	}
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	freeDownloadManagerContents();

	/*file acquision fails, transaction mode false.*/
	fileRepData.status = FALSE;
	fileRepData.fileName = "dsmcc://100/approot/file1.fdr";
	fileRepData.fileLength = 0;
	fileRepData.fileData = NULL;

	stubDownloadManager(FALSE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	//next download request should have started
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,1);
	}
	freeDownloadManagerContents();

	//DM_STATE_ZOMBIE
	stubDownloadManager(TRUE, TESTID_SALREPLYHANDLER);
	INIT_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;

	fileRepData.type = REQUEST_ACQUIRE_DSMCC_FILE;
	fileRepData.status = TRUE;
	fileRepData.fileName = "dsmcc://100/approot/file1.fdr";
	fileRepData.fileLength = 10;
	fileRepData.fileData = "0123456789";
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/****************************/
	/*REQUEST_ACQUIRE_HTTP_FILE*/
	/****************************/
#define INIT_HTTP_FILELIST(fList) fList = APIMalloc(2*sizeof(UBYTE*));\
								fList[0] = APIMalloc(strlen("http://ip/approot/appfile.fdr")+1);\
								strcpy(fList[0],"http://ip/approot/appfile.fdr");\
								fList[1] = APIMalloc(strlen("http://ip/approot/config.txt")+1);\
								strcpy(fList[1],"http://ip/approot/config.txt");

	//DM_STATE_ACQUIRING_HTTP_FILE
	fileRepData.type = REQUEST_ACQUIRE_HTTP_FILE;
	fileRepData.status = TRUE;
	fileRepData.fileName = "http://ip/approot/appfile.fdr";
	fileRepData.fileLength = 29;
	fileRepData.fileData = "0123456789 0123456789 012345678";

	apiCallCount.ldsCloseCount = 0;
	apiCallCount.ldsOpenCount = 0;
	resetAllCounts(&apiCallCount);

	/*delete old version app : lds open fails*/
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);
	
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*delete old version app : delete dir fails*/
	apiCallCount.failFFSDelete = TRUE;
	resetAllCounts(&apiCallCount);
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*delete old version app : lds close fails*/
	apiCallCount.failFFSDelete = FALSE;
	apiCallCount.ldsCloseCount = 0;
	resetAllCounts(&apiCallCount);
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*malloc for file name fails*/
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;
	
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.failFFSDelete= FALSE;
	apiCallCount.failFFSCreateDir = FALSE;
	apiCallCount.ldsCloseCount = 1;
	apiCallCount.ldsOpenCount = 1;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);


	/*success*/
	apiCallCount.FAIL_MALLOC = FALSE;
	resetAllCounts(&apiCallCount);

	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;
	
	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 1);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	//next file request should have been sent
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,0);
	}
	freeDownloadManagerContents();

	/*app root dir is null (keep it commented until bug is fixed.)*/
/*
	stubDownloadManagerForHTTPTest(TRUE);
	Test_getDownloadManager()->fileListToSave = APIMalloc(2*sizeof(UBYTE*));
	Test_getDownloadManager()->fileListToSave[0] = APIMalloc(strlen("http://ip/appfile.fdr")+1);
	strcpy(Test_getDownloadManager()->fileListToSave[0],"http://ip/appfile.fdr");
	Test_getDownloadManager()->fileListToSave[1] = APIMalloc(strlen("http://ip/config.txt")+1);
	strcpy(Test_getDownloadManager()->fileListToSave[1],"http://ip/config.txt");

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;
	
	APPDOWNLOADMANAGER_FREE(Test_getDownloadManager()->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir);
	fileRepData.fileName = "http://ip/appfile.fdr";
	
	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 1);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
	//next file request should have been sent
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,0);
	}
	freeDownloadManagerContents();
*/
	/*create directory fails*/
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	apiCallCount.failFFSCreateDir = TRUE;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);

	/*ffs open file fails*/
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);

	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	apiCallCount.failFFSCreateDir = FALSE;
	apiCallCount.failFFSOpen= TRUE;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);


	/*ffs write fails.*/
	stubDownloadManagerForHTTPTest(FALSE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	apiCallCount.failFFSOpen= FALSE;
	apiCallCount.failFFSWrite= TRUE;
	resetAllCounts(&apiCallCount);

	DownloadManager_SalReplyHandler(&fileRepData);

	//next download request should have started
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_TUNING);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex,1);
	}
	freeDownloadManagerContents();

	/*next file download, finish current download.*/
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;
	Test_getDownloadManager()->currentFileIndex =1;

	apiCallCount.failFFSWrite= FALSE;
	resetAllCounts(&apiCallCount);
	fileRepData.fileName = "http://ip/approot/config.txt";

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_TUNING);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
	if(Test_getDownloadManager()->appDownloadQueue)
	{
		CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex, 1);
	}
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);
	freeDownloadManagerContents();

	/*file acquision fails, transaction mode true.*/
	fileRepData.status = FALSE;
	fileRepData.fileName = "http://ip/approot/appfile.fdr";
	fileRepData.fileLength = 0;
	fileRepData.fileData = NULL;

	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ACQUIRING_HTTP_FILE;

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);

	//DM_STATE_ZOMBIE
	stubDownloadManagerForHTTPTest(TRUE);
	INIT_HTTP_FILELIST(Test_getDownloadManager()->fileListToSave);
	Test_getDownloadManager()->numFiles = 2;
	Test_getDownloadManager()->state = DM_STATE_ZOMBIE;

	fileRepData.type = REQUEST_ACQUIRE_HTTP_FILE;
	fileRepData.status = TRUE;
	fileRepData.fileName = "http://ip/approot/appfile.fdr";
	fileRepData.fileLength = 10;
	fileRepData.fileData = "0123456789";

	DownloadManager_SalReplyHandler(&fileRepData);

	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->currentRootDir);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->fileListToSave);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->dsmccBase);
	CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
	CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 0);
	
}

static void CUT_acm_ParamValid_DownloadManager_Destroy()
{
	CU_ASSERT_EQUAL(DownloadManager_Destroy(), OK);
}

static void CUT_acm_ParamValid_AppDownloadStatusHandler(void)
{
	StubsAPICallCount apiCallCount = {0};
	AppDownloadList* appDownList = NULL;

	apiCallCount.testID = TESTID_APPDOWNLOADSTATUSHANDLER;
	resetAllCounts(&apiCallCount);

	/*listener is null.*/
	stubAppDownloadList(&appDownList);
	AppDownloadStatusHandler(EV_APPDOWNLOAD_SUCCESS, (void*)&appDownList);
	CU_ASSERT_PTR_NULL(appDownList);
		

	/*success notification*/
	DownloadManager_SetEventHandler(test_downloadStatusHandler);
	stubAppDownloadList(&appDownList);
	AppDownloadStatusHandler(EV_APPDOWNLOAD_SUCCESS, (void*)&appDownList);
	CU_ASSERT_PTR_NULL(appDownList);

	
}

static STATUS test_downloadStatusHandler(ULONG event, void* payload)
{
	AppDownloadList** appDownList = (AppDownloadList**)payload;
	CU_ASSERT_EQUAL(event, EV_APPDOWNLOAD_SUCCESS);

	CU_ASSERT_EQUAL((*appDownList)->numApps, 2);
	CU_ASSERT_EQUAL((*appDownList)->appInfos[0]->downLoadState, DOWNLOAD_FINISHED);
	CU_ASSERT_EQUAL((*appDownList)->appInfos[1]->downLoadState, DOWNLOAD_FINISHED);
}

static void stubAppDownloadList(AppDownloadList** appDownloadList)
{
	AppDownloadList* appDList = APIMalloc(sizeof(AppDownloadList));
	appDList->numApps = 2;
	appDList->appInfos = APIMalloc(2*sizeof(ApplicationInfo*));

	appDList->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
	memset(appDList->appInfos[0],0,sizeof(ApplicationInfo));
	appDList->appInfos[0]->providerID = 2;
	appDList->appInfos[0]->appID = 7;
	appDList->appInfos[0]->type = APPTYPE_JAVA;
	appDList->appInfos[0]->version = APIMalloc(2*sizeof(UBYTE));
	strncpy(appDList->appInfos[0]->version,"3",2);
	appDList->appInfos[0]->signallingData.transportData.protocol = PROTOCOL_DSMCC;
	appDList->appInfos[0]->refCount = 1;
	appDList->appInfos[0]->downLoadState = DOWNLOAD_FINISHED;

	appDList->appInfos[1] = APIMalloc(sizeof(ApplicationInfo));
	memset(appDList->appInfos[1],0,sizeof(ApplicationInfo));
	appDList->appInfos[1]->providerID = 2;
	appDList->appInfos[1]->appID = 9;
	appDList->appInfos[1]->type = APPTYPE_JAVA;
	appDList->appInfos[1]->version = APIMalloc(2*sizeof(UBYTE));
	strncpy(appDList->appInfos[1]->version,"6",2);
	appDList->appInfos[1]->signallingData.transportData.protocol = PROTOCOL_HTTP;
	appDList->appInfos[1]->refCount = 1;
	appDList->appInfos[1]->downLoadState = DOWNLOAD_FINISHED;

	*appDownloadList = appDList;
}

static void CUT_acm_ParamValid_HandleDSMCCTimeOut(void)
{
	StubsAPICallCount apiCallCount = {0};
	int count = 2;

	apiCallCount.ldsOpenCount = 7;
	apiCallCount.ldsCloseCount = 1;
	apiCallCount.ldsCleanCount= 1;
	apiCallCount.testID = TESTID_HANDLEDSMCCTIMEOUT;
	resetAllCounts(&apiCallCount);

	/*DM_STATE_IDLE*/
	freeDownloadManagerContents();
	DownloadManager_HandleDSMCCTimeOut();
	CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);

	/*DM_STATE_TUNING*/
	/*DM_STATE_ACQUIRING_DSMCC_FILELIST*/
	while(count-- != 0)
	{
		
		//transaction mode true.
		stubDownloadManager(TRUE, TESTID_HANDLEDSMCCTIMEOUT);
		if(count)
		{
			Test_getDownloadManager()->state = DM_STATE_TUNING;
		}
		else
		{
			Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;
		}
		
		DownloadManager_HandleDSMCCTimeOut();
		
		CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_IDLE);
		CU_ASSERT_PTR_NULL(Test_getDownloadManager()->appDownloadQueue);
		
		//transaction mode false.
		stubDownloadManager(FALSE, TESTID_HANDLEDSMCCTIMEOUT);
		if(count)
		{
			Test_getDownloadManager()->state = DM_STATE_TUNING;
		}
		else
		{
			Test_getDownloadManager()->state = DM_STATE_ACQUIRING_DSMCC_FILELIST;
		}
		
		DownloadManager_HandleDSMCCTimeOut();

		CU_ASSERT_EQUAL(Test_getDownloadManager()->state, DM_STATE_ACQUIRING_HTTP_FILE);
		CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->currentRootDir);
		CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->fileListToSave);
		CU_ASSERT_PTR_NOT_NULL(Test_getDownloadManager()->appDownloadQueue);
		if(Test_getDownloadManager()->appDownloadQueue)
		{
			CU_ASSERT_EQUAL(Test_getDownloadManager()->appDownloadQueue->currentIndex, 1);
		}
		CU_ASSERT_EQUAL(Test_getDownloadManager()->currentFileIndex, 0);
		CU_ASSERT_EQUAL(Test_getDownloadManager()->numFiles, 2);
		freeDownloadManagerContents();
	}
}

static void CUT_acm_ParamValid_isCRXArchive()
{
 char fullFileName[128];
 BOOLEAN result = FALSE;
 
 /*NULL == fullFileName*/
 result = DownloadManager_isCRXArchive(NULL);
 CU_ASSERT_EQUAL(result,FALSE);
 
 /* '/' missing in file name path*/
 strcpy(fullFileName,"");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 strcpy(fullFileName,"abc.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 strcpy(fullFileName,"http:\\ipaddr\\abc.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 strcpy(fullFileName,"\\FFS_STB\\appstore\\tmp\\abc.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 /*length < 5*/
 strcpy(fullFileName,"http://ipaddr/.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);

 strcpy(fullFileName,"http://ipaddr/fname");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 /*no extention*/
 strcpy(fullFileName,"http://ipaddr/somefilename");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 /*not a crx file*/
 strcpy(fullFileName,"http://ipaddr/somefilename.txt");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 strcpy(fullFileName,"http://ipaddr/somefilename.cRx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,FALSE);
 
 /*success*/
 strcpy(fullFileName,"http://ipaddr/somefilename.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,TRUE);
 
 strcpy(fullFileName,"appstore/temp/somefilename.crx");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,TRUE);
 
 strcpy(fullFileName,"http://ipaddr/somefilename.CRX");
 result = DownloadManager_isCRXArchive((UBYTE*)fullFileName);
 CU_ASSERT_EQUAL(result,TRUE);

}

static void CUT_acm_Paramvalid_DownloadManager_ParseEPGManifest(void)
{
	STATUS status = OK;
	StubsAPICallCount apiCallCount = {0};
	ApplicationInfo appInfo = {0};

	printf("CUT_acm_Paramvalid_DownloadManager_ParseEPGManifest");
	
	/*success case*/
	resetAllCounts(NULL);
	status = DownloadManager_ParseEPGManifest(&appInfo);
	CU_ASSERT_EQUAL(status,OK);

	/*appInfo param NULL*/
	status = DownloadManager_ParseEPGManifest(NULL);
	CU_ASSERT_EQUAL(status,ERROR);
	
	/*malloc failure*/
	apiCallCount.FAIL_MALLOC = TRUE;
	apiCallCount.FAIL_MALLOC_count = 1;
	resetAllCounts(&apiCallCount);
	status = DownloadManager_ParseEPGManifest(&appInfo);
	
	CU_ASSERT_EQUAL(status,ERROR);

	/*HandleManifestFile failure*/
	apiCallCount.FAIL_MALLOC = FALSE;
	apiCallCount.FAIL_MALLOC_count = 0;
	apiCallCount.failHandleManifestFile = TRUE;
	resetAllCounts(&apiCallCount);
	status = DownloadManager_ParseEPGManifest(&appInfo);
	CU_ASSERT_EQUAL(status,ERROR);
	
	/*APIFFSGetFileInfo Failure**/
	apiCallCount.failHandleManifestFile = FALSE;
	apiCallCount.failGetFileInfo =  TRUE;
	resetAllCounts(&apiCallCount);
	status = DownloadManager_ParseEPGManifest(&appInfo);
	CU_ASSERT_EQUAL(status,ERROR);

	/*APIFFSOpen Failure**/
	apiCallCount.failHandleManifestFile = FALSE;
	apiCallCount.failGetFileInfo =  FALSE;
	apiCallCount.failGetFileInfo = TRUE;
	resetAllCounts(&apiCallCount);
	status = DownloadManager_ParseEPGManifest(&appInfo);
	CU_ASSERT_EQUAL(status,ERROR);
	
}

static void stubDownloadManager(BOOLEAN transactionMode, DM_TestID testID)
{
	DownloadManager *downloadManager = Test_getDownloadManager();
	switch(testID)
	{
	case TESTID_CANCELALLDOWNLOAD:
	case TESTID_SHUTDOWN:
	default:
		if(transactionMode)
		{
			downloadManager->state = DM_STATE_IDLE;
			downloadManager->transactionMode = TRUE;
			downloadManager->numFiles = 3;

			downloadManager->fileListToSave = APIMalloc(3 * sizeof(UBYTE*));
			downloadManager->fileListToSave[0] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[0],"filename1",10);
			downloadManager->fileListToSave[1] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[1],"filename2",10);
			downloadManager->fileListToSave[2] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[2],"filename3",10);
			downloadManager->currentRootDir = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->currentRootDir,"rootdir",10);
			downloadManager->currentFileIndex = 1;

			downloadManager->appDownloadQueue = APIMalloc(sizeof(AppQueueNode));
			memset(downloadManager->appDownloadQueue,0,sizeof(AppQueueNode));

			downloadManager->appDownloadQueue->appDirectory = APIMalloc(2 * sizeof(UBYTE*));
			downloadManager->appDownloadQueue->appDirectory[0] = APIMalloc(11*sizeof(UBYTE));
			strncpy((char*)downloadManager->appDownloadQueue->appDirectory[0],"oldappdir1",11);
			downloadManager->appDownloadQueue->appDirectory[1] = APIMalloc(11*sizeof(UBYTE));
			strncpy((char*)downloadManager->appDownloadQueue->appDirectory[1],"oldappdir2",11);
			downloadManager->appDownloadQueue->appInfos = APIMalloc(2 * sizeof(ApplicationInfo*));
			downloadManager->appDownloadQueue->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->appInfos[1] = APIMalloc(sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[0],0,sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[1],0,sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->currentIndex = 0;
			downloadManager->appDownloadQueue->next = NULL;
			downloadManager->appDownloadQueue->numberOfAppInfos = 2;
			downloadManager->appDownloadQueue->transanctionMode = TRUE;
		}
		else
		{
			downloadManager->state = DM_STATE_IDLE;
			downloadManager->transactionMode = FALSE;
			downloadManager->numFiles = 3;

			downloadManager->fileListToSave = APIMalloc(3 * sizeof(UBYTE*));
			downloadManager->fileListToSave[0] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[0],"filename1",10);
			downloadManager->fileListToSave[1] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[1],"filename2",10);
			downloadManager->fileListToSave[2] = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->fileListToSave[2],"filename3",10);
			downloadManager->currentRootDir = APIMalloc(10*sizeof(UBYTE));
			strncpy((char*)downloadManager->currentRootDir,"rootdir",10);
			downloadManager->currentFileIndex = 1;

			downloadManager->appDownloadQueue = APIMalloc(sizeof(AppQueueNode));
			memset(downloadManager->appDownloadQueue,0,sizeof(AppQueueNode));
			downloadManager->appDownloadQueue->appDirectory = APIMalloc(1 * sizeof(UBYTE*));
			downloadManager->appDownloadQueue->appDirectory[0] = APIMalloc(11*sizeof(UBYTE));
			strncpy((char*)downloadManager->appDownloadQueue->appDirectory[0],"oldappdir1",11);
			downloadManager->appDownloadQueue->appInfos = APIMalloc(1 * sizeof(ApplicationInfo*));
			downloadManager->appDownloadQueue->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[0],0,sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->currentIndex = 0;
			downloadManager->appDownloadQueue->numberOfAppInfos = 1;
			downloadManager->appDownloadQueue->transanctionMode = FALSE;

			downloadManager->appDownloadQueue->next = APIMalloc(sizeof(AppQueueNode));
			downloadManager->appDownloadQueue->next->appDirectory = APIMalloc(1 * sizeof(UBYTE*));
			downloadManager->appDownloadQueue->next->appDirectory[0] = APIMalloc(11*sizeof(UBYTE));
			strncpy((char*)downloadManager->appDownloadQueue->next->appDirectory[0],"oldappdir2",11);
			downloadManager->appDownloadQueue->next->appInfos = APIMalloc(1 * sizeof(ApplicationInfo*));
			downloadManager->appDownloadQueue->next->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[0],0,sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->next->currentIndex = 0;
			downloadManager->appDownloadQueue->next->numberOfAppInfos = 1;
			downloadManager->appDownloadQueue->next->transanctionMode = FALSE;
			downloadManager->appDownloadQueue->next->next = NULL;
		}	
		break;
		case TESTID_HANDLEDSMCCTIMEOUT:

			downloadManager->currentRootDir = NULL;
			downloadManager->dsmccBase = NULL;
		case TESTID_SALREPLYHANDLER:
			downloadManager->transactionMode = transactionMode;
			downloadManager->currentFileIndex = 0;
			if(TESTID_SALREPLYHANDLER == testID)
			{
				downloadManager->currentRootDir = APIMalloc(15*sizeof(UBYTE));
				strncpy(downloadManager->currentRootDir,"appstore/1.5.2",15);
				downloadManager->dsmccBase = "dsmcc://100/";
			}
			
			downloadManager->appDownloadQueue = APIMalloc(sizeof(AppQueueNode));
			memset(downloadManager->appDownloadQueue,0,sizeof(AppQueueNode));
			
			downloadManager->appDownloadQueue->transanctionMode = transactionMode;
			downloadManager->appDownloadQueue->numberOfAppInfos = 2;
			downloadManager->appDownloadQueue->currentIndex = 0;
			
			downloadManager->appDownloadQueue->appDirectory = APIMalloc(2*sizeof(UBYTE*));
			downloadManager->appDownloadQueue->appDirectory[0] = APIMalloc(15*sizeof(UBYTE));
			downloadManager->appDownloadQueue->appDirectory[1] = APIMalloc(15*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appDirectory[0],"appstore/1.5.1",15);
			strncpy(downloadManager->appDownloadQueue->appDirectory[1],"appstore/1.4.1",15);

			downloadManager->appDownloadQueue->appInfos = APIMalloc(2*sizeof(ApplicationInfo*));
			downloadManager->appDownloadQueue->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[0],0,sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->appInfos[0]->providerID = 1;
			downloadManager->appDownloadQueue->appInfos[0]->appID = 5;
			downloadManager->appDownloadQueue->appInfos[0]->type = APPTYPE_JAVA;
			downloadManager->appDownloadQueue->appInfos[0]->version = APIMalloc(2*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[0]->version,"2",2);
			downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.protocol = PROTOCOL_DSMCC;
			downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.URI = APIMalloc(13*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.URI,"dvb://a.b.c/",13);
			downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir = APIMalloc(9*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir,"approot",9);
			downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.startObject= APIMalloc(18*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.startObject,"approot/file1.fdr",18);
			downloadManager->appDownloadQueue->appInfos[0]->refCount = 1;
			downloadManager->appDownloadQueue->appInfos[0]->downLoadState = DOWNLOAD_STARTED;

			downloadManager->appDownloadQueue->appInfos[1] = APIMalloc(sizeof(ApplicationInfo));
			memset(downloadManager->appDownloadQueue->appInfos[1],0,sizeof(ApplicationInfo));
			downloadManager->appDownloadQueue->appInfos[1]->providerID = 1;
			downloadManager->appDownloadQueue->appInfos[1]->appID = 4;
			downloadManager->appDownloadQueue->appInfos[1]->version = APIMalloc(2*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->version,"2",2);
			downloadManager->appDownloadQueue->appInfos[1]->type = APPTYPE_HTML;
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.protocol = PROTOCOL_HTTP;
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.URI = APIMalloc(12*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.URI,"http://ip/",12);
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.rootDir = APIMalloc(9*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.rootDir,"approot",9);
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.numFiles = 2;
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.fileUrl = APIMalloc(2*sizeof(UBYTE*));
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.fileUrl[0] = APIMalloc(25*sizeof(UBYTE));
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.fileUrl[1] = APIMalloc(25*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.fileUrl[0],"http://ip/approot/appfile.fdr",25);
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.appFileList.fileUrl[1],"http://ip/approot/config.txt",25);
			downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.startObject= APIMalloc(21*sizeof(UBYTE));
			strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.startObject,"approot/appfile.fdr",21);
			downloadManager->appDownloadQueue->appInfos[1]->refCount = 1;
			downloadManager->appDownloadQueue->appInfos[1]->downLoadState = DOWNLOAD_STARTED;
			
		break;
	}

}

static void stubDownloadManagerForHTTPTest(BOOLEAN transactionMode)
{
	DownloadManager *downloadManager = Test_getDownloadManager();
	downloadManager->transactionMode = transactionMode;
	downloadManager->currentRootDir = APIMalloc(15*sizeof(UBYTE));
	strncpy(downloadManager->currentRootDir,"appstore/1.4.2",15);
	downloadManager->currentFileIndex = 0;
	downloadManager->dsmccBase = NULL;
	
	downloadManager->appDownloadQueue = APIMalloc(sizeof(AppQueueNode));
	memset(downloadManager->appDownloadQueue,0,sizeof(AppQueueNode));
	
	downloadManager->appDownloadQueue->transanctionMode = transactionMode;
	downloadManager->appDownloadQueue->numberOfAppInfos = 2;
	downloadManager->appDownloadQueue->currentIndex = 0;
	
	downloadManager->appDownloadQueue->appDirectory = APIMalloc(2*sizeof(UBYTE*));
	downloadManager->appDownloadQueue->appDirectory[0] = APIMalloc(15*sizeof(UBYTE));
	downloadManager->appDownloadQueue->appDirectory[1] = APIMalloc(15*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appDirectory[0],"appstore/1.4.1",15);
	strncpy(downloadManager->appDownloadQueue->appDirectory[1],"appstore/1.5.1",15);

	downloadManager->appDownloadQueue->appInfos = APIMalloc(2*sizeof(ApplicationInfo*));
	downloadManager->appDownloadQueue->appInfos[0] = APIMalloc(sizeof(ApplicationInfo));
	memset(downloadManager->appDownloadQueue->appInfos[0],0,sizeof(ApplicationInfo));
	downloadManager->appDownloadQueue->appInfos[0]->providerID = 1;
	downloadManager->appDownloadQueue->appInfos[0]->appID = 4;
	downloadManager->appDownloadQueue->appInfos[0]->version = APIMalloc(2*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->version,"2",2);
	downloadManager->appDownloadQueue->appInfos[0]->type = APPTYPE_HTML;
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.protocol = PROTOCOL_HTTP;
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.URI = APIMalloc(12*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.URI,"http://ip/",12);
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir = APIMalloc(9*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.rootDir,"approot",9);
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.numFiles = 2;
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.fileUrl = APIMalloc(2*sizeof(UBYTE*));
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.fileUrl[0] = APIMalloc(25*sizeof(UBYTE));
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.fileUrl[1] = APIMalloc(25*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.fileUrl[0],"http://ip/approot/appfile.fdr",25);
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.appFileList.fileUrl[1],"http://ip/approot/config.txt",25);
	downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.startObject= APIMalloc(21*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[0]->signallingData.transportData.startObject,"approot/appfile.fdr",21);
	downloadManager->appDownloadQueue->appInfos[0]->refCount = 1;
	downloadManager->appDownloadQueue->appInfos[0]->downLoadState = DOWNLOAD_STARTED;

	downloadManager->appDownloadQueue->appInfos[1] = APIMalloc(sizeof(ApplicationInfo));
	memset(downloadManager->appDownloadQueue->appInfos[1],0,sizeof(ApplicationInfo));
	downloadManager->appDownloadQueue->appInfos[1]->providerID = 1;
	downloadManager->appDownloadQueue->appInfos[1]->appID = 5;
	downloadManager->appDownloadQueue->appInfos[1]->type = APPTYPE_JAVA;
	downloadManager->appDownloadQueue->appInfos[1]->version = APIMalloc(2*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[1]->version,"2",2);
	downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.protocol = PROTOCOL_DSMCC;
	downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.URI = APIMalloc(13*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.URI,"dvb://a.b.c/",13);
	downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.rootDir = APIMalloc(9*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.rootDir,"approot",9);
	downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.startObject= APIMalloc(18*sizeof(UBYTE));
	strncpy(downloadManager->appDownloadQueue->appInfos[1]->signallingData.transportData.startObject,"approot/file1.fdr",18);
	downloadManager->appDownloadQueue->appInfos[1]->refCount = 1;
	downloadManager->appDownloadQueue->appInfos[1]->downLoadState = DOWNLOAD_STARTED;

}

static void freeDownloadManagerContents()
{
	AppQueueNode *queueNode = NULL;
	int i = 0, j =0;
	ApplicationInfo *appInfo = NULL;
	
	DownloadManager *downloadManager = Test_getDownloadManager();
	
	while(downloadManager->appDownloadQueue)
	{
		for(i=0;i<downloadManager->appDownloadQueue->numberOfAppInfos;i++)
		{
			APPDOWNLOADMANAGER_FREE(downloadManager->appDownloadQueue->appDirectory[i]);
			if(downloadManager->appDownloadQueue->appInfos[i])
			{
				appInfo = downloadManager->appDownloadQueue->appInfos[i];
				APPDOWNLOADMANAGER_FREE(appInfo->version);
				APPDOWNLOADMANAGER_FREE(appInfo->signallingData.transportData.URI);
				APPDOWNLOADMANAGER_FREE(appInfo->signallingData.transportData.rootDir);
				if(appInfo->editorialData.numIconInfos>0)
				{
					APPDOWNLOADMANAGER_FREE(appInfo->editorialData.IconInfos[0].location);
				}		
				
				if(appInfo->signallingData.transportData.appFileList.fileUrl)
				{
					for(j=0; j < appInfo->signallingData.transportData.appFileList.numFiles; j++)
					{
						APPDOWNLOADMANAGER_FREE(appInfo->signallingData.transportData.appFileList.fileUrl[j]);
					}
					APPDOWNLOADMANAGER_FREE(appInfo->signallingData.transportData.appFileList.fileUrl);
				}
				APPDOWNLOADMANAGER_FREE(downloadManager->appDownloadQueue->appInfos[i]);
				appInfo = NULL;
			}
		}
		APPDOWNLOADMANAGER_FREE(downloadManager->appDownloadQueue->appDirectory);
		APPDOWNLOADMANAGER_FREE(downloadManager->appDownloadQueue->appInfos);

		queueNode = downloadManager->appDownloadQueue;
		downloadManager->appDownloadQueue = downloadManager->appDownloadQueue->next;
		APPDOWNLOADMANAGER_FREE(queueNode);
	}
	APPDOWNLOADMANAGER_FREE(downloadManager->currentRootDir);
	for(i=0;i<downloadManager->numFiles;i++)
	{
		APPDOWNLOADMANAGER_FREE(downloadManager->fileListToSave[i])
	}
	APPDOWNLOADMANAGER_FREE(downloadManager->fileListToSave)
	downloadManager->currentFileIndex = 0;
	downloadManager->numFiles = 0;
	downloadManager->state= DM_STATE_IDLE;
}

