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
*  File Name           :  serviceaccesslayer_test.c
*  Author              :  Briju Mohan, Anusha raykar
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
#include <stdio.h>
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#include "apitype.h"
#include "string.h"
#include "api_cmm.h"

#include "apiofs.h"
#include "apievent.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "api_ieng.h"

#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"

/************************************************/
#define SALUT_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/
#define INVALID_COMPONENT_TAG (0xFF)

extern int malloc_flag;
extern int generic_flag;
extern int objName_flag;

static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );
static void Cunit_acm_test_suite_ParamValidate( void );
void CUNIT_Test_ACM( void );

static void copyString(UBYTE **dest, UBYTE *src);
void set_valid_uri(void);
void set_invalid_uri(void);



void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("serviceaccesslayer");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static int Cunit_acm_init_suite( void )
{
    return ( 0 );
}

static int Cunit_acm_clean_suite( void )
{
    return ( 0 );
}


static void CUT_acm_ParamValid_ParseHex(void)
{
	STATUS status = ERROR;
	int expected = 0;
	UBYTE *uri = NULL;


	copyString(&uri, (UBYTE *)"EFAB");
	status = TestSAL_ParseHex(&uri);
	expected = 239;
	CU_ASSERT_EQUAL(status, expected);


	copyString(&uri, (UBYTE *)"Nonhex");	
	status = TestSAL_ParseHex(&uri);
	expected = 0;
	CU_ASSERT_EQUAL(status, expected);

	SALUT_FREE(uri);
}


static void CUT_acm_ParamValid_UpdateCachedComponentTag(void)
{
	UBYTE cached_comp_tag = 0;
	int expected = 0;
	UBYTE *uri = NULL;


	cached_comp_tag = TestSAL_UpdateCachedComponentTag(uri);
	expected = INVALID_COMPONENT_TAG;
	CU_ASSERT_EQUAL(cached_comp_tag, expected);


	copyString(&uri, (UBYTE *)"dvb://a018.d8.bc5.3");	
	cached_comp_tag = TestSAL_UpdateCachedComponentTag(uri);
	expected = 3;
	CU_ASSERT_EQUAL(cached_comp_tag, expected);


	copyString(&uri, (UBYTE *)"dvb://a018.d8.bc5");	
	cached_comp_tag = TestSAL_UpdateCachedComponentTag(uri);
	expected = INVALID_COMPONENT_TAG;
	CU_ASSERT_EQUAL(cached_comp_tag, expected);

	SALUT_FREE(uri);

}


static void CUT_acm_ParamValid_GetSRGStatus(void)
{
	BOOLEAN status = TRUE;

	set_f_ofs_url();
	SAL_GetSRGStatus(&status);
	CU_ASSERT_EQUAL(status, TRUE);


	set_f_ofs_url_Invalid();
	SAL_GetSRGStatus(&status);
	CU_ASSERT_EQUAL(status, FALSE);
}


static void CUT_acm_ParamValid_RequestService(void)
{
	BOOLEAN status = TRUE;
	SalRequestData* reqData1 = NULL;
	SalTuneRequestData* reqData2 = NULL;
	SalFileAcquireRequestData* reqData3 = NULL;
	SalDSMCCFileListAcquireRequestData* reqData4 = NULL;


	status = SAL_RequestService(reqData1);	
	CU_ASSERT_EQUAL(status, ERROR);


	reqData2 = (SalTuneRequestData *)APIMalloc(sizeof(SalTuneRequestData)); 
	reqData2->type = REQUEST_SERVICE_TUNE;
	reqData2->dvbUrl = NULL;	
	status = SAL_RequestService((SalRequestData*)reqData2);
	CU_ASSERT_EQUAL(status, ERROR);


	copyString(&reqData2->dvbUrl, (UBYTE *)"dvb://a018.d8.bc5.3");	
	status = SAL_RequestService((SalRequestData*)reqData2);
	CU_ASSERT_EQUAL(status, OK);


	reqData1 = (SalRequestData *)APIMalloc(sizeof(SalRequestData)); 
	reqData1->type = REQUEST_SERVICE_TUNE;	
	status = SAL_RequestService(reqData1);
	CU_ASSERT_EQUAL(status, ERROR);


	reqData3 = (SalFileAcquireRequestData *)APIMalloc(sizeof(SalFileAcquireRequestData)); 
	copyString(&reqData3->fileName, (UBYTE *)"test.bin");
	reqData3->type = REQUEST_ACQUIRE_DSMCC_FILE;	
	status = SAL_RequestService((SalRequestData*)reqData3);
	CU_ASSERT_EQUAL(status, OK);


	reqData3->fileName = NULL;
	status = SAL_RequestService((SalRequestData*)reqData3);
	CU_ASSERT_EQUAL(status, ERROR);


	reqData1->type = REQUEST_ACQUIRE_DSMCC_FILE;
	status = SAL_RequestService(reqData1);
	CU_ASSERT_EQUAL(status, ERROR);


	reqData4 = (SalDSMCCFileListAcquireRequestData *)APIMalloc(sizeof(SalDSMCCFileListAcquireRequestData)); 
	reqData4->type = REQUEST_ACQUIRE_DSMCC_FILELIST;
	status = SAL_RequestService((SalRequestData*)reqData4);
	CU_ASSERT_EQUAL(status, OK);
	

	reqData3->type = REQUEST_ACQUIRE_HTTP_FILE;
	status = SAL_RequestService((SalRequestData*)reqData3);
	CU_ASSERT_EQUAL(status, ERROR);


	copyString(&reqData3->fileName, (UBYTE *)"test.bin");
	status = SAL_RequestService((SalRequestData*)reqData3);
	CU_ASSERT_EQUAL(status, OK);


	SALUT_FREE(reqData2->dvbUrl);
	SALUT_FREE(reqData2);
	SALUT_FREE(reqData1);
	SALUT_FREE(reqData4);
	SALUT_FREE(reqData3->fileName);
	SALUT_FREE(reqData3);

}


static void CUT_acm_ParamValid_ComponentStatusHandler(void)
{
	STATUS status = ERROR;
	PL_COMPONENT_STATUS *pl = NULL;
	RequestClient client;


	status = SAL_ComponentStatusHandler(0, NULL);
	CU_ASSERT_EQUAL(status, STATUS_CONTINUE);


	client = CLIENT_DSMCC_DATASOURCE;
	set_f_lastRequestingClient(client);
	pl = (PL_COMPONENT_STATUS *)APIMalloc(sizeof(PL_COMPONENT_STATUS)); 
	pl->component = CT_DSMCC;
	pl->status = CS_RUNNING_TIMEOUT;	
	status = SAL_ComponentStatusHandler(0, pl);
	CU_ASSERT_EQUAL(status, STATUS_CONTINUE);


	client = CLIENT_DOWNLOADMANAGER;
	set_f_lastRequestingClient(client);
	status = SAL_ComponentStatusHandler(0, pl);
	CU_ASSERT_EQUAL(status, STATUS_CONTINUE);

	
	pl->component = CT_VIDEO;
	pl->status = CS_WAITING_RUNNING;
	status = SAL_ComponentStatusHandler(0, pl);
	CU_ASSERT_EQUAL(status, STATUS_CONTINUE);


	SALUT_FREE(pl);

}


static void CUT_acm_ParamValid_ServiceRequestHandler(void)
{
	STATUS status = ERROR;
	SalTuneRequestData strd = {0};
	SalFileAcquireRequestData sfard = {0};
	SalDSMCCFileListAcquireRequestData sdflard = {0};
	SalSelectComponentRequestData sscrd = {0};

	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_SERVICE_TUNE, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	copyString(&strd.dvbUrl, (UBYTE *)"dvb://A.B.C/");
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_SERVICE_TUNE, &strd);
	CU_ASSERT_EQUAL(status, OK);


	copyString(&strd.dvbUrl,(UBYTE *)"dvb://0.0.0/");
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_SERVICE_TUNE, &strd);
	CU_ASSERT_EQUAL(status, OK);


	sfard.type = REQUEST_ACQUIRE_HTTP_FILE;	
	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	set_valid_uri();	
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);


	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	set_f_ofs_url();
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);


	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	malloc_flag = 1;
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, ERROR);
	malloc_flag = 0;


	copyString(&sfard.fileName,(UBYTE *)"file:/STB_FFS/");
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);


	generic_flag = 3;
	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, ERROR);
	generic_flag = 0;


	generic_flag = 4;
	copyString(&sfard.fileName,(UBYTE *)"file:/STB_FFS/");
	set_f_lastRequestingClient(CLIENT_DSMCC_DATASOURCE);
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);
	generic_flag = 0;


	copyString(&sdflard.rootPath,(UBYTE *)"dsmcc:/junk/");	
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION, &sdflard);
	CU_ASSERT_EQUAL(status, OK);


	generic_flag = 2;
	copyString(&sdflard.rootPath,(UBYTE *)"dsmcc:/junk/");	
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION, &sdflard);
	CU_ASSERT_EQUAL(status, OK);
	generic_flag = 0;


	generic_flag = 2;
	objName_flag = 1;
	copyString(&sdflard.rootPath,(UBYTE *)"dsmcc:/junk/");	
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION, &sdflard);
	CU_ASSERT_EQUAL(status, OK);
	generic_flag = 0;
	objName_flag = 0;


	set_f_ofs_url_Invalid();
	sdflard.rootPath = NULL;
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION, &sdflard);
	CU_ASSERT_EQUAL(status, OK);


	sfard.type = REQUEST_ACQUIRE_HTTP_FILE;
	sfard.client = CLIENT_HTTP_DATASOURCE;
	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_HTTP_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);


	copyString(&sfard.fileName,(UBYTE *)"file:/STB_FFS/");
	set_f_lastRequestingClient(CLIENT_HTTP_DATASOURCE);	
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_HTTP_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, OK);


	copyString(&sfard.fileName,(UBYTE *)"http://10.201.73.4/PAIT.xml");
	set_invalid_uri();
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_HTTP_FILE_ACQUISITION, &sfard);
	CU_ASSERT_EQUAL(status, ERROR);


	sscrd.component_tag = 1;
	status = TestSAL_ServiceRequestHandler(EV_SAL_REQUEST_SELECT_COMPONENT, &sscrd);
	CU_ASSERT_EQUAL(status, OK);


	SALUT_FREE(strd.dvbUrl);
	SALUT_FREE(sfard.fileName);
	SALUT_FREE(sdflard.rootPath);

}



static void CUT_acm_ParamValid_SRGRespHandler(void)
{
	STATUS status = ERROR;
	PL_OFS_SRG_ACQUIRED pl = {0};
	UBYTE str[20] = "dsmcc:/testurl";


	status = SAL_SRGRespHandler(2, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	set_f_cached_component_tag(3);
	pl.component_tag = 5;
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_EQUAL(status, OK);


	set_f_cached_component_tag(3);
	set_f_DownLoadReqdForNullRootPath(TRUE);
	pl.component_tag = 3;
	*(pl.ofs_url) = *str;
	generic_flag = 2;
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_EQUAL(status, OK);
	generic_flag = 0;


	set_f_DownLoadReqdForNullRootPath(TRUE);
	generic_flag = 2;
	objName_flag = 1;	
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_EQUAL(status, ERROR);	
	objName_flag = 0;
	generic_flag = 0;


	set_f_DownLoadReqdForNullRootPath(TRUE);
	malloc_flag = 1;
	generic_flag = 2;
	objName_flag = 1;	
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_EQUAL(status, ERROR);	
	objName_flag = 0;
	generic_flag = 0;
	malloc_flag = 0;


	set_f_DownLoadReqdForNullRootPath(TRUE);
	objName_flag = 1;
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_EQUAL(status, ERROR);	
	objName_flag = 0;
	

	set_f_cached_component_tag(INVALID_COMPONENT_TAG);
	pl.component_tag = 3;
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_EQUAL(status, ERROR);


	set_f_rootPath(1);
	generic_flag = 2;	
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_EQUAL(status, OK);
	generic_flag = 0;


	set_f_rootPath(1);
	generic_flag = 2;	
	malloc_flag = 1;
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_EQUAL(status, ERROR);
	generic_flag = 0;
	malloc_flag = 0;


	set_f_rootPath(1);
	generic_flag = 2;	
	objName_flag = 1;
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_EQUAL(status, ERROR);
	generic_flag = 0;
	objName_flag = 0;

    set_f_cached_component_tag(INVALID_COMPONENT_TAG);
    set_f_rootPath(1);
    *(pl.ofs_url) = *str;
    objName_flag = 1;
	status = SAL_SRGRespHandler(2, &pl);
	CU_ASSERT_PTR_NULL(TestSAL_get_f_rootPath());
	generic_flag = 0;
	objName_flag = 0;

    set_f_cached_component_tag(INVALID_COMPONENT_TAG);
    set_f_rootPath(1);
    *(pl.ofs_url) = *str;
    generic_flag = 2;
    objName_flag = 1;
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_PTR_NULL(TestSAL_get_f_rootPath());
	generic_flag = 0;
	objName_flag = 0;



	set_f_rootPath(1);
	status = SAL_SRGRespHandler(0, &pl);
	CU_ASSERT_EQUAL(status, ERROR);

	set_f_rootPath(0);

}


static void CUT_acm_ParamValid_OFSResponseHandler(void)
{
	STATUS status = ERROR;
	PL_OFS_OBJECT_ACQUIRED* payload = (PL_OFS_OBJECT_ACQUIRED*)APIMalloc(sizeof(PL_OFS_OBJECT_ACQUIRED));
	payload->object_size = 10;
	payload->obj_ptr = APIMalloc(10);


	status = TestOFSResponseHandler(EV_OFS_OBJECT_ACQUIRED, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	set_f_salOfsRequestData_nonXML();
	status = TestOFSResponseHandler(EV_OFS_OBJECT_ACQUIRED, payload);
	CU_ASSERT_EQUAL(status, OK);


	status = TestOFSResponseHandler(0XFFFFFFFF, payload);
	CU_ASSERT_EQUAL(status, OK);


	set_f_salOfsRequestData();
	set_f_lastRequestingClient(CLIENT_HTTP_DATASOURCE);
	status = TestOFSResponseHandler(EV_OFS_OBJECT_ACQUIRED, payload);
	CU_ASSERT_EQUAL(status, OK);


	set_f_salOfsRequestData();
	set_f_lastRequestingClient(CLIENT_DOWNLOADMANAGER);
	status = TestOFSResponseHandler(EV_OFS_OBJECT_ACQUIRED, payload);
	CU_ASSERT_EQUAL(status, OK);


	set_f_salOfsRequestData();
	set_f_lastRequestingClient(CLIENT_HTTP_DATASOURCE);
	status = TestOFSResponseHandler(EV_OFS_OBJECT_NOT_ACQUIRED, payload);
	CU_ASSERT_EQUAL(status, OK);


	set_f_salOfsRequestData();
	set_f_lastRequestingClient(CLIENT_DOWNLOADMANAGER);
	status = TestOFSResponseHandler(EV_OFS_OBJECT_ACQUIRED, payload);
	CU_ASSERT_EQUAL(status, OK);

	
	SALUT_FREE(payload->obj_ptr);
	SALUT_FREE(payload);
	
	
}


static void CUT_acm_ParamValid_GetFileObjectTag(void)
{
	SAL_GetFileObjectTag();
}


static void CUT_acm_ParamValid_NotifyDownloadStatus(void)
{
	AppDownloadList *appdlist = NULL;
	ApplicationInfo *apinfo = NULL;


	SAL_NotifyDownloadStatus(0, appdlist);
	CU_ASSERT_EQUAL(OK, OK);


	appdlist = (AppDownloadList *)APIMalloc(sizeof(AppDownloadList));
	appdlist->numApps = 0;
	SAL_NotifyDownloadStatus(0, appdlist);
	CU_ASSERT_EQUAL(OK, OK);


	SAL_NotifyDownloadStatus(1, appdlist);
	CU_ASSERT_EQUAL(OK, OK);


	appdlist->appInfos = NULL;
	SAL_NotifyDownloadStatus(2, appdlist);
	CU_ASSERT_EQUAL(OK, OK);


	apinfo = (ApplicationInfo *)APIMalloc(sizeof(ApplicationInfo));
	memset(apinfo, 0, sizeof(ApplicationInfo));
	appdlist->numApps = 1;
	appdlist->appInfos = &apinfo;	
	SAL_NotifyDownloadStatus(2, appdlist);
	CU_ASSERT_EQUAL(OK, OK);


	SALUT_FREE(appdlist);
	SALUT_FREE(apinfo);

}

static void CUT_acm_ParamValid_shutdown(void)
{
	SAL_shutdown();
}


#ifdef FEATURE_APPSTORE_HTTPDOWNLOAD
static void CUT_acm_ParamValid_isURIValid(void)
{
	BOOLEAN status = FALSE;
	UBYTE URI[40] = "http://10.201.73.4/PAIT.xml";


	set_valid_uri();	
	status = SAL_isURIValid(URI);
	CU_ASSERT_EQUAL(status, TRUE);


	set_invalid_uri();
	status = SAL_isURIValid(URI);
	CU_ASSERT_EQUAL(status, FALSE);


	generic_flag = 1;
	status = SAL_isURIValid(URI);
	CU_ASSERT_EQUAL(status, TRUE);
	generic_flag = 0;

}
#endif /* FEATURE_APPSTORE_HTTPDOWNLOAD */


static void CUT_acm_ParamValid_AppStoreEventHandler(void)
{
	STATUS status = ERROR;
	PL_OFS_OBJECT_ACQUIRED payload;
	payload.object_size = 10;
	payload.obj_ptr = APIMalloc(10);


	set_f_salOfsRequestData();	
	status = AppStoreEventHandler(EV_APPCATALOG_PAGE_ACQUIRED, &payload);
	CU_ASSERT_EQUAL(status, OK);


	status = AppStoreEventHandler(EV_SAL_REPLY_SERVICE_TUNE, &payload);
	CU_ASSERT_EQUAL(status, OK);


	status = AppStoreEventHandler(EV_SAL_REQUEST_DSMCC_FILELIST_ACQUISITION, &payload);
	CU_ASSERT_EQUAL(status, OK);


	status = AppStoreEventHandler(EV_APPDOWNLOAD_FAILED, &payload);
	CU_ASSERT_EQUAL(status, OK);


	status = AppStoreEventHandler(EV_OFS_OBJECT_ACQUIRED, &payload);
	CU_ASSERT_EQUAL(status, OK);


	malloc_flag = 1;
	status = AppStoreEventHandler(EV_OFS_OBJECT_ACQUIRED, &payload);
	CU_ASSERT_EQUAL(status, OK);
	malloc_flag = 0;

	
	SALUT_FREE(payload.obj_ptr);
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	printf("Cunit_acm_test_suite_ParamValidate\n");

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );
	test_handle  = CU_add_test(suite_handle, "ParamValid_ParseHex", CUT_acm_ParamValid_ParseHex);	
	test_handle  = CU_add_test(suite_handle, "ParamValid_UpdateCachedComponentTag", CUT_acm_ParamValid_UpdateCachedComponentTag);
	test_handle  = CU_add_test(suite_handle, "ParamValid_GetSRGStatus", CUT_acm_ParamValid_GetSRGStatus);	
	test_handle  = CU_add_test(suite_handle, "ParamValid_RequestService", CUT_acm_ParamValid_RequestService);
	test_handle  = CU_add_test(suite_handle, "ComponentStatusHandler", CUT_acm_ParamValid_ComponentStatusHandler);	
	test_handle  = CU_add_test(suite_handle, "ParamValid_ServiceRequestHandler", CUT_acm_ParamValid_ServiceRequestHandler); 	
	test_handle  = CU_add_test(suite_handle, "ParamValid_SRGRespHandler", CUT_acm_ParamValid_SRGRespHandler); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_OFSResponseHandler", CUT_acm_ParamValid_OFSResponseHandler); 	
	test_handle  = CU_add_test(suite_handle, "ParamValid_GetFileObjectTag", CUT_acm_ParamValid_GetFileObjectTag); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_NotifyDownloadStatus", CUT_acm_ParamValid_NotifyDownloadStatus); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_shutdown", CUT_acm_ParamValid_shutdown); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_isURIValid", CUT_acm_ParamValid_isURIValid); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_AppStoreEventHandler", CUT_acm_ParamValid_AppStoreEventHandler);


}

static void copyString(UBYTE **dest, UBYTE *src)
{
	unsigned int len = strlen((char*)src)+1;
	
	*dest = APIMalloc(len * sizeof(char));
	memset(*dest,0,len);
	memcpy(*dest,src,len);
}

