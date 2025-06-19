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
*  Task/Module Name    :  Dsmccdatasource
*  File Name           :  dsmccdatasource_test.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  unit test cases for dsmccdatasource.c API's.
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
#include "api_ieng.h"

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "dsmccdatasource_stubs.h"
#include "serviceaccesslayer.h"

static void Cunit_acm_test_suite_ParamValidate( void );
static void CUT_acm_ParamValid_DSMCCDataSource_Create(void);
static void CUT_acm_ParamValid_DSMCCDataSource_Open(void);
static void CUT_acm_ParamValid_DSMCCDataSource_Destroy(void);
static void CUT_acm_ParamValid_DSMCCDataSource_Size(void);
static void CUT_acm_ParamValid_DSMCCDataSource_Read(void);
static void CUT_acm_ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus(void);
static void CUT_acm_ParamValid_DSMCCDataSource_HandleDSMCCTimeOut(void);
static void CUT_acm_ParamValid_DSMCCDATASOurce_shutdown(void);
static void CUT_acm_ParamValid_DSMCCDataSource_HandleSALReply(void);

static void CUT_acm_ParamValid_DSMCCDataSource_GetCache(void);
static void CUT_acm_ParamValid_DSMCCDataSource_GetFilteredCache(void);
static void CUT_acm_ParamValid_DSMCCDataSource_DestroyFilteredCache(void);

static void freeDataSourceOpenQ();
static DataSourceList* initDataSourceOpenQueue();

void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("dsmccDS");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static int Cunit_acm_init_suite_dsmccDatasource( void )
{
	return 0;
}

static int Cunit_acm_clean_suite_dsmccDatasource(void)
{
	return 0;
}

static void Cunit_acm_test_suite_ParamValidate( void )
{
    	CU_pSuite   suite_handle = NULL;
	CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite_dsmccDatasource, Cunit_acm_clean_suite_dsmccDatasource);

	/*ParamValid_DSMCCDataSource_Create*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_Create", CUT_acm_ParamValid_DSMCCDataSource_Create);

	/*ParamValid_DSMCCDataSource_Open*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_Open", CUT_acm_ParamValid_DSMCCDataSource_Open);

	/*ParamValid_DSMCCDataSource_Destroy*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_Destroy", CUT_acm_ParamValid_DSMCCDataSource_Destroy);

	/*ParamValid_DSMCCDataSource_Size*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_Size", CUT_acm_ParamValid_DSMCCDataSource_Size);

	/*ParamValid_DSMCCDataSource_Read*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_Read", CUT_acm_ParamValid_DSMCCDataSource_Read);
	
	/*ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus", CUT_acm_ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus);

	/*ParamValid_DSMCCDataSource_HandleDSMCCTimeOut*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_HandleDSMCCTimeOut", CUT_acm_ParamValid_DSMCCDataSource_HandleDSMCCTimeOut);

	/*ParamValid_DSMCCDATASOurce_shutdown*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDATASOurce_shutdown", CUT_acm_ParamValid_DSMCCDATASOurce_shutdown);
	
	/*ParamValid_DSMCCDataSource_HandleSALReply*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_HandleSALReply", CUT_acm_ParamValid_DSMCCDataSource_HandleSALReply);

	/*ParamValid_DSMCCDataSource_GetCache*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_GetCache", CUT_acm_ParamValid_DSMCCDataSource_GetCache);

	/*ParamValid_DSMCCDataSource_GetFilteredCache*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_GetFilteredCache", CUT_acm_ParamValid_DSMCCDataSource_GetFilteredCache);

	/*ParamValid_DSMCCDataSource_DestroyFilteredCache*/
	test_handle  = CU_add_test(suite_handle, "ParamValid_DSMCCDataSource_DestroyFilteredCache", CUT_acm_ParamValid_DSMCCDataSource_DestroyFilteredCache);

}

static void CUT_acm_ParamValid_DSMCCDataSource_Create(void)
{
	DSMCCDataSource *dsmccDS = NULL;
	UBYTE *url = "dvb://1.b.c/pait.xml";

	/*NULL values*/
	/* un-comment after adding null check.
	DSMCCDataSource_Create(&dsmccDS,NULL);
	DSMCCDataSource_Create(NULL,url);
	DSMCCDataSource_Create(NULL,NULL);
*/
	/*valid dsmcc url*/
	CU_ASSERT_EQUAL(DSMCCDataSource_Create(&dsmccDS,url), OK);
	CU_ASSERT_PTR_NOT_NULL(dsmccDS);
	if(dsmccDS)
	{
		CU_ASSERT_NSTRING_EQUAL(url, dsmccDS->DVBURL, 12);
		CU_ASSERT_EQUAL(strlen(dsmccDS->DVBURL), 12);
		CU_ASSERT_STRING_EQUAL(dsmccDS->startFile, "pait.xml");
		APIFree(dsmccDS);
		dsmccDS = NULL;
	}
	
	url = "dvb://0.0.0/file:/STB_FFS/PAIT/pait.xml";
	CU_ASSERT_EQUAL(DSMCCDataSource_Create(&dsmccDS,url), OK);
	CU_ASSERT_PTR_NOT_NULL(dsmccDS);
	if(dsmccDS)
	{
		CU_ASSERT_NSTRING_EQUAL(url, dsmccDS->DVBURL, 12);
		CU_ASSERT_EQUAL(strlen(dsmccDS->DVBURL), 12);
		CU_ASSERT_STRING_EQUAL(dsmccDS->startFile, "file:/STB_FFS/PAIT/pait.xml");
		APIFree(dsmccDS);
		dsmccDS = NULL;
	}

	/*in-valid dsmcc url*/
	url = "dvb://a.b.c/";
	CU_ASSERT_EQUAL(DSMCCDataSource_Create(&dsmccDS,url), ERROR);
	CU_ASSERT_PTR_NULL(dsmccDS);
	if(dsmccDS)
	{
		APIFree(dsmccDS);
		dsmccDS = NULL;
	}

	url = "pait.xml";
	DSMCCDataSource_Create(&dsmccDS,url);
	CU_ASSERT_EQUAL(DSMCCDataSource_Create(&dsmccDS,url), ERROR);
	CU_ASSERT_PTR_NULL(dsmccDS);
	if(dsmccDS)
	{
		APIFree(dsmccDS);
		dsmccDS = NULL;
	}

	/*malloc failure*/
	
	printf("ParamValid_DSMCCDataSource_Create\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_Open(void)
{
	DataSourceList **openDS = NULL;
	DSMCCDataSource dsmccDS = {0};
	strcpy(dsmccDS.DVBURL,"dvb://a.b.c/");
	DSMCCDataSource dsmccDS2 = {0};
	strcpy(dsmccDS.DVBURL,"dvb://1.2.3/");
	/*stub the data source.*/

	/*NULL check not handled.*/
	
	/*malloc failure not handled.*/

	/*valid url*/

	CU_ASSERT_EQUAL(DSMCCDataSource_Open(&dsmccDS, 5), OK);
	openDS = Test_getDataSourceOpenQueue();
	CU_ASSERT_PTR_NOT_NULL(*openDS);
	if(*openDS)
	{
		CU_ASSERT_EQUAL((*openDS)->numRecordsToReturn, 5);
		CU_ASSERT_STRING_EQUAL((*openDS)->source->DVBURL, dsmccDS.DVBURL);
	}
	CU_ASSERT_EQUAL(*(Test_getOpenDataSource()), &dsmccDS);
	
	CU_ASSERT_EQUAL(DSMCCDataSource_Open(&dsmccDS2, 3), OK);
	
	CU_ASSERT_PTR_NOT_NULL(*openDS);
	if(*openDS)
	{
		CU_ASSERT_PTR_NOT_NULL((*openDS)->next);
		if((*openDS)->next)
		{
			CU_ASSERT_EQUAL((*openDS)->next->numRecordsToReturn, 3);
			CU_ASSERT_STRING_EQUAL((*openDS)->next->source->DVBURL, dsmccDS2.DVBURL);
		}
	}
	CU_ASSERT_EQUAL(*(Test_getOpenDataSource()), &dsmccDS); /*dsmcDS2 should not be the open ds at this 
																point as its only being added to Q.*/
	freeDataSourceOpenQ();
	printf("ParamValid_DSMCCDataSource_Open\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_Destroy(void)
{
	DSMCCDataSource *dsmccDS = NULL;
	/*NULL not handled*/

	/*state idle, zombi*/
	dsmccDS = APIMalloc(sizeof(DSMCCDataSource));
	memset(dsmccDS,0,sizeof(DSMCCDataSource));
	dsmccDS->state = DSMCC_DS_STATE_IDLE;
	
	DSMCCDataSource_Destroy(dsmccDS);

	dsmccDS = APIMalloc(sizeof(DSMCCDataSource));
	memset(dsmccDS,0,sizeof(DSMCCDataSource));
	dsmccDS->state = DSMCC_DS_STATE_TUNING;
	
	DSMCCDataSource_Destroy(dsmccDS);
	CU_ASSERT_EQUAL(dsmccDS->state, DSMCC_DS_STATE_ZOMBIE);
	printf("ParamValid_DSMCCDataSource_Destroy\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_Size(void)
{
	/*NULL DS*/
	DSMCCDataSource *dsmccDS = NULL;
	ULONG length = 0;
	DSMCCDataSource_Size(dsmccDS, &length);
	CU_ASSERT_EQUAL(length, 0);

	/*valid*/
	dsmccDS = APIMalloc(sizeof(DSMCCDataSource));
	memset(dsmccDS,0,sizeof(DSMCCDataSource));
	dsmccDS->numRecords = 6;
	
	DSMCCDataSource_Size(dsmccDS, &length);
	CU_ASSERT_EQUAL(length, 6);
	printf("ParamValid_DSMCCDataSource_Size\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_Read(void)
{
	DSMCCDataSource *dsmccDS = NULL;
	AppCatalog *appCatalog = NULL;
	AppInfoList *infoList = NULL;
	StubsCount sCount = {0};

	sCount.testID = TestID_Read;
	resetAllCounts(&sCount);

	dsmccDS = APIMalloc(sizeof(DSMCCDataSource));
	memset(dsmccDS,0,sizeof(DSMCCDataSource));
	dsmccDS->numRecords = 2;
	
	appCatalog = APIMalloc(sizeof(AppCatalog));
	memset(appCatalog,0,sizeof(AppCatalog));
	
	infoList = APIMalloc(sizeof(AppInfoList));
	memset(infoList,0,sizeof(AppInfoList));
	
	dsmccDS->catalog = appCatalog;
	dsmccDS->cache = infoList;

	/*NULL data source.*/
	CU_ASSERT_EQUAL(DSMCCDataSource_Read(NULL, 0, 5), ERROR);

	/*-ev start index*/
	DSMCCDataSource_Read(dsmccDS, -1, 5);

	/*no app infos*/
	sCount.failGetElementAtIndex = TRUE;
	resetAllCounts(&sCount);
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 1*/
	sCount.failGetElementAtIndex = FALSE;
	resetAllCounts(&sCount);
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 2*/
	resetAllCounts(&sCount);
	appCatalog->appCatalogFilterParam.filterSet = 1;
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 3*/
	sCount.filterElementsStatus = LIST_ERROR;
	resetAllCounts(&sCount);
	dsmccDS->filteredCache = NULL;
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 4*/
	sCount.filterElementsStatus = LIST_NULL;
	resetAllCounts(&sCount);
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 5*/
	sCount.filterElementsStatus = LIST_OK;
	resetAllCounts(&sCount);
	DSMCCDataSource_Read(dsmccDS, 0, 5);

	/*success 5*/
	dsmccDS->filteredCache = infoList;
	DSMCCDataSource_Read(dsmccDS, 0, 5);
	

	APIFree(infoList);
	APIFree(appCatalog);
	APIFree(dsmccDS);
	

	printf("ParamValid_DSMCCDataSource_Read\n");
}

static void CUT_acm_ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus(void)
{
	BOOLEAN delayStatus = FALSE;
	DSMCCDATASOurce_SetDelayeAcquisitionStatus(TRUE);
	DSMCCDATASOurce_GetDelayAcquisitionStatus(&delayStatus);

	CU_ASSERT_TRUE(delayStatus);

	DSMCCDATASOurce_SetDelayeAcquisitionStatus(FALSE);
	DSMCCDATASOurce_GetDelayAcquisitionStatus(&delayStatus);

	CU_ASSERT_FALSE(delayStatus);
	
	printf("ParamValid_DSMCCDATASOurce_DelayeAcquisitionStatus\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_HandleDSMCCTimeOut(void)
{
	DSMCCDataSource *dsmccDS = NULL;
	DataSourceList *dsOpenQ = NULL;
	StubsCount sCount;
	sCount.failMalloc = FALSE;
	sCount.testID = TestID_HandleDSMCCTimeout;
	resetAllCounts(&sCount);

	/*q is empty*/
	freeDataSourceOpenQ();
	
	DSMCCDataSource_HandleDSMCCTimeOut();
	
	dsOpenQ = initDataSourceOpenQueue();

	/*q does not have a source*/
	DSMCCDataSource_HandleDSMCCTimeOut();

	dsmccDS = APIMalloc(sizeof(DSMCCDataSource));
	memset(dsmccDS,0,sizeof(DSMCCDataSource));
	dsmccDS->state = DSMCC_DS_STATE_IDLE;
	dsOpenQ->source = dsmccDS;

	/*not in tuning state.*/
	DSMCCDataSource_HandleDSMCCTimeOut();

	/*valid*/
	dsmccDS->state = DSMCC_DS_STATE_TUNING;
	DSMCCDataSource_HandleDSMCCTimeOut();

	freeDataSourceOpenQ();

	printf("ParamValid_DSMCCDataSource_HandleDSMCCTimeOut\n");
	
}

static void CUT_acm_ParamValid_DSMCCDATASOurce_shutdown(void)
{
	DataSourceList *dsOpenQ = NULL;
	DSMCCDataSource *ds = NULL;
	AppCatalog *appCatalog = NULL;
	BOOLEAN delayStatus;

	freeDataSourceOpenQ();

	DSMCCDATASOurce_shutdown();

	DSMCCDATASOurce_SetDelayeAcquisitionStatus(TRUE);
	dsOpenQ = initDataSourceOpenQueue();
	
	ds = APIMalloc(sizeof(DSMCCDataSource));
	memset(ds,0,sizeof(DSMCCDataSource));
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;

	appCatalog = APIMalloc(sizeof(AppCatalog));
	memset(appCatalog,0,sizeof(AppCatalog));
	appCatalog->state = CATALOG_STATE_WORKING;
	ds ->catalog = appCatalog;

	dsOpenQ->source = ds;
	dsOpenQ->numRecordsToReturn =1;

	DSMCCDATASOurce_shutdown();

	DSMCCDATASOurce_GetDelayAcquisitionStatus(&delayStatus);
	CU_ASSERT_EQUAL(delayStatus,FALSE);

	CU_ASSERT_EQUAL(ds->state, DSMCC_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(appCatalog->state, CATALOG_STATE_IDLE);
	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	APIFree(ds);
	ds = NULL;
	APIFree(appCatalog);
	appCatalog = NULL;
	dsOpenQ = NULL;
	printf("ParamValid_DSMCCDATASOurce_shutdown\n");
}

static void CUT_acm_ParamValid_DSMCCDataSource_HandleSALReply(void)
{
	SalReplyData respData = {0};
	SalFileAcquireReplyData fileRepData = {0};
	StubsCount sCount = {0};
	DataSourceList *dsOpenQ = NULL;
	BOOLEAN delayStatus = FALSE;
	DSMCCDataSource *ds = NULL;
	AppCatalog appCatalog = {0};
	sCount.testID = TestID_HandleSALReply;

	resetAllCounts(&sCount);
	freeDataSourceOpenQ();

	/*Null reply with valid DS is not hendled*/

	/*ds open q is empty.*/
	dsOpenQ = initDataSourceOpenQueue();
	DSMCCDataSource_HandleSALReply(&respData);

	/*invalid request*/
	ds = APIMalloc(sizeof(DSMCCDataSource));
	memset(ds,0,sizeof(DSMCCDataSource));

	dsOpenQ->numRecordsToReturn = 6;
	ds->numRecords = 1;
	ds->catalog = &appCatalog;
	dsOpenQ->source = ds;

	ds->state = DSMCC_DS_STATE_TUNING;
	respData.type = REQUEST_ACQUIRE_DSMCC_FILELIST;

	DSMCCDataSource_HandleSALReply(&respData);
	CU_ASSERT_EQUAL(ds->state, DSMCC_DS_STATE_TUNING);

	/*REQUEST_SERVICE_TUNE*/
	respData.type =  REQUEST_SERVICE_TUNE;
	ds->state = DSMCC_DS_STATE_TUNING;
	respData.status = FALSE;
	DSMCCDataSource_HandleSALReply(&respData);

	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_TUNING;

	//srg not yet arrived.
	sCount.srgStatus = FALSE;
	resetAllCounts(&sCount);
	
	respData.status = TRUE;
	DSMCCDataSource_HandleSALReply(&respData);
	DSMCCDATASOurce_GetDelayAcquisitionStatus(&delayStatus);
	CU_ASSERT_EQUAL(delayStatus, TRUE);

	//srg arrived.
	sCount.srgStatus = TRUE;
	resetAllCounts(&sCount);
	strcpy(ds->startFile,"pait.xml");
	
	DSMCCDataSource_HandleSALReply(&respData);
	CU_ASSERT_EQUAL(ds->state, DSMCC_DS_STATE_ACQUIRING_FILE);

	//file is in ffs
	sCount.srgStatus = FALSE;
	resetAllCounts(&sCount);
	DSMCCDATASOurce_SetDelayeAcquisitionStatus(FALSE);
	strcpy(ds->startFile,"file:/STB_FFS/PAIT/pait.xml");

	DSMCCDataSource_HandleSALReply(&respData);
	CU_ASSERT_EQUAL(ds->state, DSMCC_DS_STATE_ACQUIRING_FILE);
	
	//DSMCC_DS_STATE_ZOMBIE
	ds->state = DSMCC_DS_STATE_ZOMBIE;
	strcpy(ds->startFile,"pait.xml");
	DSMCCDataSource_HandleSALReply(&respData);
	
	CU_ASSERT_EQUAL(ds->state, DSMCC_DS_STATE_IDLE);

	ds = APIMalloc(sizeof(DSMCCDataSource));
	memset(ds,0,sizeof(DSMCCDataSource));
	ds->numRecords = 1;
	ds->catalog = &appCatalog;
	
	/*REQUEST_ACQUIRE_DSMCC_FILE*/
	//DSMCC_DS_STATE_ACQUIRING_FILE
	freeDataSourceOpenQ();
	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;

	fileRepData.type =  REQUEST_ACQUIRE_DSMCC_FILE;
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;
	fileRepData.status = FALSE;
	fileRepData.fileName = "dsmcc://100/pait.xml";
	fileRepData.fileData = NULL;
	fileRepData.fileLength = 0;

	DSMCCDataSource_HandleSALReply(&fileRepData);

	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;
	strcpy(ds->DVBURL,"dvb://a.b.c/");

	fileRepData.status = TRUE;
	fileRepData.fileName = "dsmcc://100/pait.xml";
	fileRepData.fileData = "123456789";
	fileRepData.fileLength = 9;

	sCount.failMalloc = FALSE;
	sCount.srgStatus = FALSE;
	sCount.isPaitStored = TRUE;
	resetAllCounts(&sCount);

	DSMCCDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;
	
	sCount.isPaitStored = FALSE;
	resetAllCounts(&sCount);

	DSMCCDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_ACQUIRING_FILE;
	strcpy(ds->DVBURL, "dvb://0.0.0/");
	
	sCount.isPaitStored = FALSE;
	resetAllCounts(&sCount);

	DSMCCDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));

	//DSMCC_DS_STATE_ZOMBIE
	dsOpenQ = initDataSourceOpenQueue();
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_ZOMBIE;
	
	DSMCCDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_PTR_NULL(*(Test_getDataSourceOpenQueue()));
	//default

	dsOpenQ = initDataSourceOpenQueue();
	ds = APIMalloc(sizeof(DSMCCDataSource));
	memset(ds,0,sizeof(DSMCCDataSource));
	dsOpenQ->source = ds;
	ds->state = DSMCC_DS_STATE_IDLE;
	ds->catalog =& appCatalog;
	
	DSMCCDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_PTR_NOT_NULL(*(Test_getDataSourceOpenQueue()));

	freeDataSourceOpenQ();
	APIFree(ds);
	ds = NULL;
	printf("ParamValid_DSMCCDataSource_HandleSALReply\n");
	
}

static void CUT_acm_ParamValid_DSMCCDataSource_GetCache()
{
	DSMCCDataSource **openDS = NULL, openDSStub = {0};
	AppInfoList *appInfoList;

	appInfoList = APIMalloc(sizeof(DSMCCDataSource));
	openDSStub.cache = appInfoList;
	
	openDS = Test_getOpenDataSource();
	*openDS = &openDSStub;

	/*valid scenario*/
	CU_ASSERT_PTR_EQUAL(*(DSMCCDataSource_GetCache()), appInfoList);
	*openDS = NULL;
	APIFree(appInfoList);
	appInfoList = NULL;

	/*TODO: handle NULL scenario in code.*/
}

static void CUT_acm_ParamValid_DSMCCDataSource_GetFilteredCache()
{
	DSMCCDataSource **openDS = NULL, openDSStub = {0};
	AppInfoList *appInfoList;

	appInfoList = APIMalloc(sizeof(DSMCCDataSource));
	openDSStub.filteredCache= appInfoList;
	
	openDS = Test_getOpenDataSource();
	*openDS = &openDSStub;

	/*valid scenario*/
	CU_ASSERT_PTR_EQUAL(*(DSMCCDataSource_GetFilteredCache()), appInfoList);
	*openDS = NULL;
	APIFree(appInfoList);
	appInfoList = NULL;

	/*TODO: handle NULL scenario in code.*/
}

static void CUT_acm_ParamValid_DSMCCDataSource_DestroyFilteredCache()
{
	DSMCCDataSource ds;
	AppInfoList appInfoList;
	ds.filteredCache = &appInfoList;

	/*valid scenario*/
	CU_ASSERT_EQUAL(DSMCCDataSource_DestroyFilteredCache(&ds),OK);

	/*TODO: 1. handle NULL scenario in code. 2. return status based on list destroy status.*/
}

void freeDataSourceOpenQ()
{
	DataSourceList *tmpDSQ = NULL, **dsOpenQ = NULL;

	dsOpenQ = Test_getDataSourceOpenQueue();

	while(*dsOpenQ)
	{
		(*dsOpenQ)->numRecordsToReturn = 0;
		(*dsOpenQ)->source = NULL;
		tmpDSQ = (*dsOpenQ);
		(*dsOpenQ) = (*dsOpenQ)->next;
		APIFree(tmpDSQ);
	}
}

DataSourceList* initDataSourceOpenQueue()
{
	DataSourceList **dsOpenQ = NULL;

	dsOpenQ = Test_getDataSourceOpenQueue();
	if(!(*dsOpenQ))
	{
		*dsOpenQ = APIMalloc(sizeof(DataSourceList));
		memset(*dsOpenQ,0,sizeof(DataSourceList));
	}
	
	return (*dsOpenQ);
}

