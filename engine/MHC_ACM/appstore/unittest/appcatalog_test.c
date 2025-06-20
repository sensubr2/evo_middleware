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
#include "api_ieng.h"

#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"

#define APPCATALOG_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }

static void Cunit_acm_test_suite_ParamValidate( void );
static void CUT_acm_ParamValid_AppCatalog_Create(void);
static void CUT_acm_ParamValid_AppCatalog_Destroy(void);
static void CUT_acm_ParamValid_AppCatalog_AddSource(void);
static void CUT_acm_ParamValid_AppCatalog_Open(void);
static void CUT_acm_ParamValid_AppCatalog_AcquireCurrentPage(void);
static void CUT_acm_ParamValid_AppCatalog_AcquireNextPage(void);
static void CUT_acm_ParamValid_AppCatalog_AcquirePrevPage(void);
static void CUT_acm_ParamValid_AppCatalog_SendEvent(void);
static void CUT_acm_ParamValid_AppCatalog_SetPageSize(void);
static void CUT_acm_ParamValid_AppCatalog_SetListener(void);
static void CUT_acm_ParamValid_AppCatalog_SetFilter(void);
static void CUT_acm_ParamValid_AppCatalog_Download(void);
static void CUT_acm_test_AppCatalog_EventCacheHandler(void);
static void CUT_acm_ParamValid_AppCatalog_GetDiagnosticsInfo(void);

static STATUS catalog_cacheEvent_testHandler(ULONG event, void *payload);


static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );


void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("appcatalog");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_Create", CUT_acm_ParamValid_AppCatalog_Create);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_Destroy", CUT_acm_ParamValid_AppCatalog_Destroy);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_AddSource", CUT_acm_ParamValid_AppCatalog_AddSource);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_Open", CUT_acm_ParamValid_AppCatalog_Open);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_AcquireCurrentPage", CUT_acm_ParamValid_AppCatalog_AcquireCurrentPage);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_AcquireNextPage", CUT_acm_ParamValid_AppCatalog_AcquireNextPage);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_AcquirePrevPage", CUT_acm_ParamValid_AppCatalog_AcquirePrevPage);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_SendEvent", CUT_acm_ParamValid_AppCatalog_SendEvent);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_SetPageSize", CUT_acm_ParamValid_AppCatalog_SetPageSize);
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_SetListener", CUT_acm_ParamValid_AppCatalog_SetListener);
    test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_SetFilter", CUT_acm_ParamValid_AppCatalog_SetFilter);
    test_handle  = CU_add_test(suite_handle, "ParamValid_AppCatalog_Download", CUT_acm_ParamValid_AppCatalog_Download);
	test_handle = CU_add_test(suite_handle,"ParamValid_test_EventCacheHandler",CUT_acm_test_AppCatalog_EventCacheHandler);
	test_handle = CU_add_test(suite_handle,"ParamValid_AppCatalog_GetDiagnosticsInfo",CUT_acm_ParamValid_AppCatalog_GetDiagnosticsInfo);
	
}


static void CUT_acm_ParamValid_AppCatalog_Create(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog* catalog = NULL;
	AppCatalog catalog_2;

	appcatalog_status = AppCatalog_Create(&catalog,1);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);

	appcatalog_status = AppCatalog_Create(&catalog, 0xFFFF);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
        APPCATALOG_FREE(catalog->sources);
        APPCATALOG_FREE(catalog);

	/*appcatalog_status = AppCatalog_Create(NULL,1);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/

	/*appcatalog_status = AppCatalog_Create(&catalog_2,1);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*//* error or not??*/

	/*appcatalog_status = AppCatalog_Create(&catalog_2,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/

	appcatalog_status = AppCatalog_Create(&catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/*appcatalog_status = AppCatalog_Create(&catalog, 0xFFFFFFFF);
	CU_ASSERT_EQUAL(appcatalog_status, OK);*/

	/*appcatalog_status = AppCatalog_Create(NULL, 0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/
	
}

static void CUT_acm_ParamValid_AppCatalog_GetDiagnosticsInfo(void)
{
	STATUS appcatalog_status = ERROR;
	UBYTE *diaginfo_buffer = NULL;
	
	diaginfo_buffer = (UBYTE*)APIMalloc(sizeof(UBYTE));
	memset(diaginfo_buffer, 0, sizeof(diaginfo_buffer));
	appcatalog_status = AppCatalog_GetDiagnosticsInfo(diaginfo_buffer,1);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
	APPCATALOG_FREE(diaginfo_buffer);

	diaginfo_buffer = (UBYTE*)APIMalloc(sizeof(UBYTE));
	memset(diaginfo_buffer, 0, sizeof(diaginfo_buffer));
	appcatalog_status = AppCatalog_GetDiagnosticsInfo(diaginfo_buffer,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);
	APPCATALOG_FREE(diaginfo_buffer);
	
	appcatalog_status = AppCatalog_GetDiagnosticsInfo(NULL,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);
}

static void CUT_acm_ParamValid_AppCatalog_Destroy(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
   	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));
	catalog->state = 0;
	catalog->numPageElements = 1;
	catalog->numSources = 3;

	catalog->sources = APIMalloc(3*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[1] = APIMalloc(sizeof(DataSource));
	catalog->sources[2] = APIMalloc(sizeof(DataSource));
	
	catalog->sources[0]->type = DATASOURCE_LOCAL;
	catalog->sources[1]->type = DATASOURCE_DSMCC;
	catalog->sources[2]->type = DATASOURCE_HTTP;

	catalog->currentPageData = APIMalloc(sizeof(ApplicationInfo*));
	catalog->currentPageData[0] = APIMalloc(sizeof(ApplicationInfo));
	
	appcatalog_status = AppCatalog_Destroy(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->state = 1;

	appcatalog_status = AppCatalog_Destroy(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	appcatalog_status = AppCatalog_Destroy(NULL);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

/*	if(catalog->currentPageData != NULL)
	{
		printf("\n free 1 0x%x",catalog->currentPageData[0]);
		APPCATALOG_FREE(catalog->currentPageData[0]);
	
		printf("\n free 2 0x%x",catalog->currentPageData);
		APPCATALOG_FREE(catalog->currentPageData);
	}
	
	if(catalog->sources != NULL)
	{
		printf("\n free 3 0x%x",catalog->sources[0]);
		APPCATALOG_FREE(catalog->sources[0]);
		printf("\n free 4 0x%x",catalog->sources[1]);
		APPCATALOG_FREE(catalog->sources[1]);
	}
	printf("\n free 5 0x%x",catalog->sources);
	APPCATALOG_FREE(catalog->sources);
	printf("\n free 6 0x%x",catalog);
	APPCATALOG_FREE(catalog);*/
}


static void CUT_acm_ParamValid_AppCatalog_AddSource(void)
{
	STATUS appcatalog_status = ERROR;

	AppCatalog *catalog = NULL;
	UBYTE uri[512] = "test";

	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	catalog->numSources = 0;
/*there is a bug in incrementing numSources. it gets incremented event if source type is invalid.*/
	catalog->sources = APIMalloc(5*sizeof(DataSource*));

	/* call to DSMCCDataSource_Create fails */
	printf("\nuri %s",uri);
	appcatalog_status = AppCatalog_AddSource(catalog,uri);	
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/* success scenario */
	memset(uri,0,sizeof(uri));
	strcpy(uri,"dvb://a.c.0/pait.xml");
	printf("\nuri %s",uri);
	appcatalog_status = AppCatalog_AddSource(catalog,uri);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/* success scenario */
	memset(uri,0,sizeof(uri));
        strcpy(uri,"dvb://0.0.0/pait.xml");
	printf("\nuri %s",uri);
	appcatalog_status = AppCatalog_AddSource(catalog,uri);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/* success scenario */
	memset(uri,0,sizeof(uri));
        strcpy(uri,"file:///");
	printf("\nuri %s",uri);
	appcatalog_status = AppCatalog_AddSource(catalog,uri);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
	
	/*appcatalog_status = AppCatalog_AddSource(NULL,uri,DATASOURCE_DSMCC);	
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/

	/* invalid uri is passed. call to DSMCCDataSource_Create should fail
	   and in turn this should fail */
	/*appcatalog_status = AppCatalog_AddSource(catalog,NULL,DATASOURCE_DSMCC);	
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/


	/* http source */
	memset(uri,0,sizeof(uri));
        strcpy(uri,"http://10.201.73.4/PAIT.xml");
	printf("\nuri %s\n",uri);

	// failure case - HTTPDataSource_Create fails
	appcatalog_status = AppCatalog_AddSource(catalog,uri);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	// success case
	appcatalog_status = AppCatalog_AddSource(catalog,uri);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
	
	//APPCATALOG_FREE(catalog->sources);
	//APPCATALOG_FREE(catalog);
}


static void CUT_acm_ParamValid_AppCatalog_Open(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[0]->catalog = catalog;

	catalog->sources[0]->type = DATASOURCE_DSMCC;
	
	/* DSMCCDataSource_Open returns OK */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/* DSMCCDataSource_Open returns ERROR */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	catalog->sources[0]->type = DATASOURCE_LOCAL;
	
	/* LocalDataSource_Open returns LOCAL_DATASOURCE_OK */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/* LocalDataSource_Open returns LOCAL_DATASOURCE_ALREADY_OPEN */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/* LocalDataSource_Open returns LOCAL_DATASOURCE_NO_APP_IN_DATABASE */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/* LocalDataSource_Open returns LOCAL_DATABASE_GENERAL_ERROR */
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	catalog->sources[0]->type = DATASOURCE_HTTP;

	printf("\n\nAppCatalog_Open -> HTTP\n");

	// HTTPDataSource_Open fails
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	// HTTPDataSource_Open success
	appcatalog_status = AppCatalog_Open(catalog,0);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/* invalid input */
	appcatalog_status = AppCatalog_Open(NULL,0);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	APPCATALOG_FREE(catalog->sources[0]);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);

	
}

static void CUT_acm_ParamValid_AppCatalog_AcquireCurrentPage(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	appcatalog_status =AppCatalog_AcquireCurrentPage(NULL);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);


	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[0]->catalog = catalog;

	catalog->sources[0]->type = DATASOURCE_DSMCC;

	/* DATASOURCE_DSMCC */
	appcatalog_status =AppCatalog_AcquireCurrentPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_LOCAL;

	/* DATASOURCE_LOCAL */
	appcatalog_status =AppCatalog_AcquireCurrentPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_HTTP;

	/* DATASOURCE_HTTP */
	appcatalog_status =AppCatalog_AcquireCurrentPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->currentPageData = APIMalloc(sizeof(ApplicationInfo*));

	/* valid currentPageData */
	appcatalog_status =AppCatalog_AcquireCurrentPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	APPCATALOG_FREE(catalog->sources[0]);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);
	
}


static void CUT_acm_ParamValid_AppCatalog_AcquireNextPage(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	appcatalog_status =AppCatalog_AcquireNextPage(NULL);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[0]->catalog = catalog;

	catalog->sources[0]->type = DATASOURCE_DSMCC;

	/* DATASOURCE_DSMCC */
	appcatalog_status =AppCatalog_AcquireNextPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_LOCAL;

	/* DATASOURCE_LOCAL */
	appcatalog_status =AppCatalog_AcquireNextPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_HTTP;

	/* DATASOURCE_HTTP */
	appcatalog_status =AppCatalog_AcquireNextPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	APPCATALOG_FREE(catalog->sources[0]);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);

	
}


static void CUT_acm_ParamValid_AppCatalog_AcquirePrevPage(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	appcatalog_status =AppCatalog_AcquirePrevPage(NULL);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[0]->catalog = catalog;

	catalog->sources[0]->type = DATASOURCE_DSMCC;

	/* DATASOURCE_DSMCC */
	appcatalog_status =AppCatalog_AcquirePrevPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_LOCAL;

	/* DATASOURCE_LOCAL */
	appcatalog_status =AppCatalog_AcquirePrevPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_HTTP;

	/* DATASOURCE_HTTP */
	appcatalog_status =AppCatalog_AcquirePrevPage(catalog);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	APPCATALOG_FREE(catalog->sources[0]);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);
}

static void CUT_acm_ParamValid_AppCatalog_SendEvent(void)
{
	STATUS appcatalog_status = ERROR;
	CatalogPageData pageData;
	
	appcatalog_status =AppCatalog_SendEvent(0x000B0201UL,pageData);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
}

static void CUT_acm_ParamValid_AppCatalog_SetPageSize(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	appcatalog_status = AppCatalog_SetPageSize(catalog, 1);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	appcatalog_status = AppCatalog_SetPageSize(catalog, -1);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	appcatalog_status = AppCatalog_SetPageSize(catalog, 0xFFFFFFFF);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	/*AppCatalog_SetPageSize(NULL, 1);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/
	
}

static void CUT_acm_ParamValid_AppCatalog_SetListener(void)
{
	STATUS appcatalog_status = ERROR;
}


static void CUT_acm_ParamValid_AppCatalog_SetFilter(void)
{
	STATUS appcatalog_status = ERROR;
	AppCatalog *catalog = NULL;
	appCatalogFilter* jni_appcatalog_filterparam = (appCatalogFilter*)APIMalloc(sizeof(appCatalogFilter));
	
	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));

	/* no filter set */
	appcatalog_status = AppCatalog_SetFilter(catalog,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, OK);
	
	jni_appcatalog_filterparam->searchFilter = 1;
	jni_appcatalog_filterparam->sortType =1;

	/* filter set. First time call */
	appcatalog_status = AppCatalog_SetFilter(catalog,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_DSMCC;
	
	/* filter set.second time/next call - DATASOURCE_DSMCC*/
	appcatalog_status = AppCatalog_SetFilter(catalog,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_LOCAL;
	
	/* filter set.second time/next call - DATASOURCE_LOCAL*/
	appcatalog_status = AppCatalog_SetFilter(catalog,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	catalog->sources[0]->type = DATASOURCE_HTTP;
	
	/* filter set.second time/next call - DATASOURCE_HTTP*/
	appcatalog_status = AppCatalog_SetFilter(catalog,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	appcatalog_status = AppCatalog_SetFilter(NULL,  jni_appcatalog_filterparam);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/*appcatalog_status = AppCatalog_SetFilter(catalog,  NULL);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);*/
}



static void CUT_acm_ParamValid_AppCatalog_Download(void)
{
	STATUS appcatalog_status = ERROR;
	UBYTE URI[100] = "http://10.201.73.4/PAIT.xml";
	AppCatalog* catalog = NULL;

	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	catalog->sources = APIMalloc(1*sizeof(DataSource*));
	catalog->sources[0] = APIMalloc(sizeof(DataSource));
	catalog->sources[0]->catalog = catalog;

	catalog->sources[0]->type = DATASOURCE_HTTP;

	printf("CUT_acm_ParamValid_AppCatalog_Download ----------- 1\n");

	/* HTTPDataSource_Create fails */
	appcatalog_status =  AppCatalog_Download(&catalog, URI, 1);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);

	/* HTTPDataSource_Create succeeds */
	appcatalog_status =  AppCatalog_Download(&catalog, URI, 1);
	CU_ASSERT_EQUAL(appcatalog_status, OK);

	printf("CUT_acm_ParamValid_AppCatalog_Download ----------- 2\n");
	
	appcatalog_status = AppCatalog_Download(&catalog, NULL, 1);
	CU_ASSERT_EQUAL(appcatalog_status, ERROR);


	APPCATALOG_FREE(catalog->sources[0]);
	APPCATALOG_FREE(catalog->sources);
	APPCATALOG_FREE(catalog);
}

static void CUT_acm_test_AppCatalog_EventCacheHandler(void)
{
	STATUS status;
	CatalogPageData pageData;
	DSMCCDataSource dsmccDS;
	HTTPDataSource httpDS;
	LocalDataSource localDS;
	AppCatalog catalog;
	ApplicationInfo *appInfoArr[20],appInfo;
	DataSource *dsArr[1];

	memset(&pageData,0,sizeof(CatalogPageData));
	memset(&catalog,0,sizeof(AppCatalog));
	memset(&dsmccDS,0,sizeof(DSMCCDataSource));
	memset(&httpDS,0,sizeof(HTTPDataSource));
	memset(&localDS,0,sizeof(LocalDataSource));
	memset(&appInfo,0,sizeof(ApplicationInfo));

	memset(appInfoArr,&appInfo,20*sizeof(ApplicationInfo*));

	AppCatalog_SetEventHandler(NULL);
	AppCatalog_SetEventCache((CATALOGEVENTHANDLER)catalog_cacheEvent_testHandler);

	/*CATALOG_STATE_WORKING*/

	/*EV_APPCATALOG_PAGE_START*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 1\n");
	pageData.catalog = &catalog;
	catalog.state = CATALOG_STATE_WORKING;
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_START, (void*)&pageData);

	/*EV_APPCATALOG_PAGE_NOT_ACQUIRED*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 2\n");
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_NOT_ACQUIRED, (void*)&pageData);

	/*EV_APPCATALOG_PAGE_ACQUIRED*/
	/*handler not set*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 3\n");
	AppCatalog_SetEventCache(NULL);
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);

	/*wrong event*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 4\n");
	AppCatalog_SetEventCache((CATALOGEVENTHANDLER)catalog_cacheEvent_testHandler);
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_END, (void*)&pageData);

	/*already updated*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 5\n");
	catalog.cacheUpdated = TRUE;
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);

	/*unknown ds type*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 6\n");
	catalog.cacheUpdated = FALSE;
	catalog.sources = dsArr;
	dsArr[0] = &dsmccDS;
	dsmccDS.type = 100; /*unknown type*/
	dsmccDS.numRecords = 20;
	pageData.length = 5;
	
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);
	CU_ASSERT_EQUAL(catalog.cacheUpdated, FALSE);

	/*dsmcc ds type*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 7\n");
	dsmccDS.type = DATASOURCE_DSMCC;
	
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);
	CU_ASSERT_EQUAL(catalog.cacheUpdated, TRUE);


	/*http ds type*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 8\n");
	catalog.cacheUpdated = FALSE;
	dsArr[0] = &httpDS;
	httpDS.type = DATASOURCE_HTTP;
	httpDS.numRecords = 20;
	pageData.length = 5;
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);
	CU_ASSERT_EQUAL(catalog.cacheUpdated, TRUE);


	/*local ds type*/
	printf("CUT_acm_test_AppCatalog_EventCacheHandler 9\n");
	catalog.cacheUpdated = FALSE;
	dsArr[0] = &localDS;
	localDS.type = DATASOURCE_LOCAL;
	pageData.length = 20;
	pageData.appInfo = appInfoArr;
	AppCatalog_PageEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, (void*)&pageData);
	CU_ASSERT_EQUAL(catalog.cacheUpdated, TRUE);
}

static STATUS catalog_cacheEvent_testHandler(ULONG event, void *payload)
{
	CatalogPageData* catalogPData = (CatalogPageData*)payload;
	ULONG index = 0U;

	printf("catalog_cacheEvent_testHandler [%u,%p]\n",event,payload);

	CU_ASSERT_EQUAL(event,EV_APPCATALOG_PAGE_ACQUIRED);
	CU_ASSERT_PTR_NOT_NULL(catalogPData);

	if(catalogPData)
	{
		CU_ASSERT_EQUAL(catalogPData->length, 20);
		CU_ASSERT_PTR_NOT_NULL(catalogPData->appInfo);
		if(catalogPData->length == 20){
			for(index = 0; index < 20; index++)
				CU_ASSERT_PTR_NOT_NULL(catalogPData->appInfo[index]);
		}
	}
}

static int Cunit_acm_init_suite( void )
{
    return ( 0 );
}



static int Cunit_acm_clean_suite( void )
{
    return ( 0 );
}
