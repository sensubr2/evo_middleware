/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :  app list unit test
*  File Name           :  applist_cut.c
*  Author              :  Venkata Narni
*  Originated          :
*
*  Description         :  unit test for app list releated functions.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
******************************************************************************/


#include <stdio.h>
#include "CUnit.h"
#include "Automated.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"

#include "api_cmm.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "appmgrevent.h"
#include"appmgrintent.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
/* For prototype of debugmessage() */
#include "applog.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "appinfo.h"
#include "applist.h"


uint8_t is_first = 110;
int8_t nodeget_count = 51;

void CUNIT_Test_AppMgrIntent( void );
static int CUnit_appmgrintent_init_suite( void );
static void Cunit_AppmgrIntent_TestSuite( void );


static STATUS IntentResponseCallBack(UBYTE *json, INTENT_STATUS status, void *extradata);
static void CUTest_APPMGRWebIntent_Init(void);
static void CUTest_APPMGRSendWebIntent(void);
static void CUTest_APPMGRSendWebIntentResponse(void);
static void CUTest_APPMGRGetIntentDataUsingHandle(void);
static void CUTest_APPMGRConvertApplicationMessageToWIResponse(void);
static void CUTest_APPMGRConvertApplicationMessageToWIRequest(void);



static int CUnit_appmgrintent_init_suite( void )
{
    return ( 0 );
}

static int CUnit_appmgrintent_clean_suite( void )
{
    return ( 0 );
}

void CUNIT_Test_AppMgrIntent( void )
{
    /*for console mode*/
	CU_initialize_registry();
    Cunit_AppmgrIntent_TestSuite();
	CU_set_output_filename("appmgrintent");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}


static void Cunit_AppmgrIntent_TestSuite( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;
	suite_handle = CU_add_suite( "AppMgrIntent-UT", CUnit_appmgrintent_init_suite, CUnit_appmgrintent_clean_suite );
    
    /* Order should be same, as the test results are dependent */
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRWebIntent_Init", CUTest_APPMGRWebIntent_Init );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRSendWebIntent", CUTest_APPMGRSendWebIntent );
	test_handle  = CU_add_test( suite_handle, "Test_APPMGRSendWebIntentResponse", CUTest_APPMGRSendWebIntentResponse );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRGetIntentDataUsingHandle", CUTest_APPMGRGetIntentDataUsingHandle );
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRConvertApplicationMessageToWIResponse", CUTest_APPMGRConvertApplicationMessageToWIResponse);
    test_handle  = CU_add_test( suite_handle, "Test_APPMGRConvertApplicationMessageToWIRequest", CUTest_APPMGRConvertApplicationMessageToWIRequest);
}

static void CUTest_APPMGRWebIntent_Init(void)
{
	STATUS status = ERROR;
	status = APPMGR_RestoreAppList();
	CU_ASSERT_EQUAL(status, OK);
	status = APPMGRWebIntent_Init();
	CU_ASSERT_EQUAL(status, OK);
	status = APPMGRWebIntent_Init();
	CU_ASSERT_EQUAL(status, ERROR);
}


static STATUS IntentResponseCallBack(UBYTE *json, INTENT_STATUS status, void *extradata)
{
	return OK;
}
static void CUTest_APPMGRSendWebIntent(void)
{
	STATUS status = ERROR;
	Intent intent = {(UBYTE *)"http://www.nds.com/checkpin", NULL, NULL};
	/*Valid*/
	status = APPMGRSendWebIntent(&intent, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, OK);
	
	/*Valid - Repeated*/
	status = APPMGRSendWebIntent(&intent, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, OK);
	
	/*Invalid - NULL param*/
	status = APPMGRSendWebIntent(NULL, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, ERROR);

	/*Invalid - NULL param*/
	status = APPMGRSendWebIntent(&intent, NULL,NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	/*Invalid - Non existent intent*/
	intent.intentAction = (UBYTE *)"http://www.nds.com/undefined";
	status = APPMGRSendWebIntent(&intent, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, ERROR);
}



static void CUTest_APPMGRSendWebIntentResponse(void)
{
	STATUS status = ERROR;
	char *result = "{\"data\":\"This is a sample return data\"}";
	Intent intent = {(UBYTE *)"http://www.nds.com/checkpin", NULL, NULL};

	status = APPMGRSendWebIntent(&intent, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, OK);

	/*Valid - Success*/
	status = APPMGRSendWebIntentResponse(result, 2, INTENT_STATUS_SUCCESS);
	CU_ASSERT_EQUAL(status, OK);

	/*Valid - FAILED*/
	status = APPMGRSendWebIntentResponse(result, 1, INTENT_STATUS_FAILED);
	CU_ASSERT_EQUAL(status, OK);

	/*Invalid - Repeated use with same handle*/
	status = APPMGRSendWebIntentResponse(result, 1, INTENT_STATUS_FAILED);
	CU_ASSERT_EQUAL(status, ERROR);
	
	/*Invalid - non existent handle*/
	status = APPMGRSendWebIntentResponse(result, 100, INTENT_STATUS_FAILED);
	CU_ASSERT_EQUAL(status, ERROR);

	/*Invalid - invalid handle*/
	status = APPMGRSendWebIntentResponse(result, 0, INTENT_STATUS_FAILED);
	CU_ASSERT_EQUAL(status, ERROR);

	/*Invalid - NULL result*/
	status = APPMGRSendWebIntentResponse(NULL, 0, INTENT_STATUS_FAILED);
	CU_ASSERT_EQUAL(status, ERROR);
	
}

static void CUTest_APPMGRGetIntentDataUsingHandle(void)
{
	APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;
	Intent intent = {(UBYTE *)"http://www.nds.com/checkpin", NULL, NULL};
	ULONG intent_handle = 0;
	UBYTE json_string[256] = {0};
	ULONG buffer_length = 256;

	status = APPMGRSendWebIntent(&intent, NULL,IntentResponseCallBack);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);

	/* Valid - Success */
	intent_handle = 2;
	status = APPMGRGetIntentDataUsingHandle(intent_handle, json_string, buffer_length);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);

	/* Valid - Repeated use with same handle */
	status = APPMGRGetIntentDataUsingHandle(intent_handle, json_string, buffer_length);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);

	/* Invalid - non existent handle */
	status = APPMGRGetIntentDataUsingHandle(100, json_string, buffer_length);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);

	/* Invalid - invalid handle */
	status = APPMGRGetIntentDataUsingHandle(0, json_string, buffer_length);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);

	/* Invalid - Buffer insufficient */
	status = APPMGRGetIntentDataUsingHandle(intent_handle, json_string, 5);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);

	/* Invalid - NULL Buffer */
	status = APPMGRGetIntentDataUsingHandle(intent_handle, NULL, buffer_length);
	CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);

}

/*Negative*/
static char *jsonresponse_1 = "";
static char *jsonresponse_2 = "{}";
static char *jsonresponse_3 = "{ \"intentResponse\" : \"Sample Response\", \"intentStatus\" : 0}";
static char *jsonresponse_4 = "{\"handle\":1,  \"intentStatus\" : 0}";
static char *jsonresponse_5 = "{\"handle\":1, \"intentResponse\" : \"Sample Response\"}";
/*positvie*/
static char *jsonresponse_6 = "{\"handle\":1, \"intentResponse\" : \"Sample Response\", \"intentStatus\" : 0}";
static char *jsonresponse_7 = "{\"handle\":1, \"intentResponse\" : {\"responsePayload\" : \"This is sample response data\"}, \"intentStatus\" : 0}";
#define FREE_MEM(param) do{if(param){APIFree(param);}}while(0)

static void CUTest_APPMGRConvertApplicationMessageToWIResponse(void)
{
        APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;
	ULONG handle = 0;
	UBYTE *response = NULL;
	INTENT_STATUS intent_stat = 0;

	status = APPMGRConvertApplicationMessageToWIResponse(NULL, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_6, NULL, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_6, &handle, NULL, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_6, &handle, &response, NULL);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(NULL, NULL, NULL, NULL);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_1, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_2, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_3, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_4, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_5, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_6, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);
	FREE_MEM(response);

	status = APPMGRConvertApplicationMessageToWIResponse(jsonresponse_7, &handle, &response, &intent_stat);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);
	FREE_MEM(response);
}
/*Negative*/
char *json_request_1 = "";
char *json_request_2 = "{}";
char *json_request_3 = "{\"intentType\" : \"sample type\", \"intentData\" : \"sample data\"}";
char *json_request_4 = "{\"intentAction\" : \"sample action\", \"intentData\" : \"sample data\"}";
char *json_request_5 = "{\"intentAction\" : \"sample action\",\"intentType\" : \"sample type\"}";
/*Positive*/
char *json_request_6 = "{\"intentAction\" : \"sample action\",\"intentType\" : \"sample type\", \"intentData\" : \"sample data\"}";
char *json_request_7 = "{\"intentAction\" : \"sample action\",\"intentType\" : \"sample type\", \"intentData\" : {\"payload\" : \"This is the payload\"}}";


static void CUTest_APPMGRConvertApplicationMessageToWIRequest(void)
{
        APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;
	ULONG handle = 0;
	Intent *intent = NULL;


	status =  APPMGRConvertApplicationMessageToWIRequest(NULL, NULL);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_6, NULL);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(NULL, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_1, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_2, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_3, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_4, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_5, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_ERROR);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_6, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);
	APPMGRDeleteIntent(intent);

	status =  APPMGRConvertApplicationMessageToWIRequest(json_request_7, &intent);
        CU_ASSERT_EQUAL(status, APPMGR_WI_STATUS_OK);
	APPMGRDeleteIntent(intent);
}




