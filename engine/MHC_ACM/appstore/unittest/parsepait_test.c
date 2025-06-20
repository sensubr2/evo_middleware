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
*  File Name           :  parsepait_test.c
*  Author              :  Briju Mohan, Anusha Raykar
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

#include "apiofs.h"
#include "apievent.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"
#include "api_ieng.h"
#include "ixml.h"

extern int malloc_flag;
extern int node_flag;
extern int nodeName_flag;
extern int parse_flag;
extern int child_flag;
extern int common_flag;
/* 
common_flag = 1 -list flag
common_flag = 2 -ver flag
*/

extern IXML_NamedNodeMap *gp_xmlnode;
extern UBYTE *gp_str;
extern IXML_NodeList *gp_list;
extern AppInfoList* gp_applist;


/************************************************/
#define PPUT_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/

static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );
static void Cunit_acm_test_suite_ParamValidate( void );
void CUNIT_Test_ACM( void );

STATUS ProcessApplicationList(IXML_Node* node, AppInfoList** appList);
STATUS ProcessApplicationDesc(IXML_Node* node, ApplicationDescriptor* appDesc);
STATUS ProcessApplicationEditorialDesc(IXML_Node* node, AppEditorialDesc* appEditDesc);
STATUS ProcessApplicationSignallingDesc(IXML_Node* node, AppSignallingDesc* appSigDesc);
STATUS ProcessApplicationServiceSpecificDesc(IXML_Node* node, AppServiceSpecificDesc* appSSDesc);
STATUS ProcessAppPrivateDataDesc(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc);
STATUS ProcessApplicationTransportDesc(IXML_Node* node,AppTransportDesc* appTransDesc);
STATUS ProcessApplicationStorageDesc(IXML_Node* node, AppStorageDesc* appStorageDesc);
STATUS ProcessApplicationProfileDesc(IXML_Node* node, AppProfileDesc* appProfileDesc);
STATUS ProcessXMLData(AppInfoList** appList,UBYTE* xmlData);
STATUS ProcessNameValuePair(IXML_Node* node, AppPrivateDataDesc* appPrivateDesc, ULONG num_bytes);
STATUS ProcessPAITXMLVersion(UBYTE* xmlData, UBYTE* version);
STATUS GetStoredPAITVersion(UBYTE* version);
STATUS ProcessApplicationFileList(IXML_Node* node, AppFileList* appFileList);
void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status);
BOOLEAN PAIT_checkVersion(UBYTE* paitData);
void PAIT_storePAITXml(UBYTE* fileData, ULONG fileLength);


void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("parsepait");
	CU_automated_run_tests();  
	CU_list_tests_to_file();
}

static int Cunit_acm_init_suite( void )
{
    return ( 0 );
}


static void CUT_acm_ParamValid_ProcessApplicationList(void)
{
	IXML_Node *node = (IXML_Node *)0x10;
	AppInfoList* applist = NULL;
	STATUS status = ERROR;

		
	common_flag = 1;
	status = ProcessApplicationList(node, &applist);
	CU_ASSERT_EQUAL(status, ERROR);
	common_flag = 0;


	node = (IXML_Node *)0x09;
	status = ProcessApplicationList(node, &applist);
	CU_ASSERT_EQUAL(status, ERROR);
	node = (IXML_Node *)0x10;


	status = ProcessApplicationList(node, &applist);
	CU_ASSERT_EQUAL(status, OK);


	node_flag = 6;
	status = ProcessApplicationList(node, &applist);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;


	malloc_flag = 1;
	node_flag = 6;
	status = ProcessApplicationList(node, &applist);
	CU_ASSERT_EQUAL(status, ERROR);
	node_flag = 0;
	malloc_flag = 0;
}


static void CUT_acm_ParamValid_ProcessApplicationDesc(void)
{
	ApplicationDescriptor appDesc = {0};
	STATUS status = ERROR;
	IXML_Node *node;


	node = (IXML_Node *)0x12;
	status = ProcessApplicationDesc(node, &appDesc);
	CU_ASSERT_EQUAL(status, OK);

		
	node_flag = 2;
	node = (IXML_Node *)0x12;
	status = ProcessApplicationDesc(node, &appDesc);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;
}


	
static void CUT_acm_ParamValid_ProcessApplicationEditorialDesc(void)
{
	STATUS status = ERROR;
	AppEditorialDesc* appEditDesc = (AppEditorialDesc *)APIMalloc(sizeof(AppEditorialDesc));
	IXML_Node *node = NULL;


	status = ProcessApplicationEditorialDesc(NULL, NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);


	nodeName_flag = 10;
	node = (IXML_Node *)0x10;
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;


	nodeName_flag = 11;
	node = (IXML_Node *)0x10;
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;


	nodeName_flag = 12;
	node = (IXML_Node *)0x10;
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;


	node_flag = 1;
	nodeName_flag = 12;
	node = (IXML_Node *)0x10;
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;
	node_flag = 0;


	node_flag = 5;
	nodeName_flag = 12;
	node = (IXML_Node *)0x10;
	status = ProcessApplicationEditorialDesc(node, appEditDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;
	node_flag = 0;

	PPUT_FREE(appEditDesc);

}


static void CUT_acm_ParamValid_ProcessApplicationSignallingDesc(void)
{
	IXML_Node* node = NULL;
	AppSignallingDesc* appSigDesc = NULL;	
	STATUS status = ERROR;


	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, ERROR);


	appSigDesc = (AppSignallingDesc*)APIMalloc(sizeof(AppSignallingDesc));
	nodeName_flag = 6;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);


	nodeName_flag = 7;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);


	nodeName_flag = 8;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);


	child_flag = 2;
	nodeName_flag = 8;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);
	child_flag = 0;


	nodeName_flag = 9;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);


	child_flag = 2;
	nodeName_flag = 9;
	status = ProcessApplicationSignallingDesc(node, appSigDesc);
	CU_ASSERT_EQUAL(status, OK);
	nodeName_flag = 0;
	child_flag = 0;

	PPUT_FREE(appSigDesc);

}

static void CUT_acm_ParamValid_ProcessAppPrivateDataDesc(void)
{
	STATUS status = ERROR;
	IXML_Node* node = NULL;
	AppPrivateDataDesc *appPrivateDesc = NULL;


	status = ProcessAppPrivateDataDesc(NULL, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	appPrivateDesc = (AppPrivateDataDesc *)APIMalloc(sizeof(AppPrivateDataDesc));
	status = ProcessAppPrivateDataDesc(node, appPrivateDesc);
	CU_ASSERT_EQUAL(status, ERROR);


	node_flag = 1;
	status = ProcessAppPrivateDataDesc(node, appPrivateDesc);
	CU_ASSERT_EQUAL(status, ERROR);
	node_flag = 0;


	child_flag = 2; 
	node_flag = 1;
	status = ProcessAppPrivateDataDesc(node, appPrivateDesc);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;
	child_flag = 0;

 
	PPUT_FREE(appPrivateDesc);

}

static void CUT_acm_ParamValid_ProcessNameValuePair(void)
{
	IXML_Node* node = NULL;
	AppPrivateDataDesc* appPrivateDesc = NULL;
	ULONG num_bytes = 0;
	STATUS status = ERROR;


	status = ProcessNameValuePair(NULL, NULL, num_bytes);
	CU_ASSERT_EQUAL(status, ERROR);


	appPrivateDesc = (AppPrivateDataDesc *)APIMalloc(sizeof(AppPrivateDataDesc));
	status = ProcessNameValuePair(node, appPrivateDesc, num_bytes);
	CU_ASSERT_EQUAL(status, OK);


	PPUT_FREE(appPrivateDesc);

}

static void CUT_acm_ParamValid_ProcessApplicationServiceSpecificDesc(void)
{
	IXML_Node *node = NULL;
	AppServiceSpecificDesc *appSSDesc = NULL;
	STATUS status = ERROR;


	status = ProcessApplicationServiceSpecificDesc(NULL, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	appSSDesc = (AppServiceSpecificDesc *)APIMalloc(sizeof(AppServiceSpecificDesc));
	status = ProcessApplicationServiceSpecificDesc(node, appSSDesc);
	CU_ASSERT_EQUAL(status, OK);


	PPUT_FREE(appSSDesc);
}


	
static void CUT_acm_ParamValid_ProcessApplicationTransportDesc(void)
{
	STATUS status = ERROR;
	IXML_Node* node = NULL; 
	AppTransportDesc* appTransDesc = NULL;


	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, ERROR);	


	appTransDesc = (AppTransportDesc *)APIMalloc(sizeof(AppTransportDesc));	
	node_flag = 3;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK);	
	node_flag = 0;


	node_flag = 4;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK);	
	node_flag = 0;


	nodeName_flag = 2;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK); 
	nodeName_flag = 0;


	nodeName_flag = 3;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK); 
	nodeName_flag = 0;


	nodeName_flag = 4;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK); 
	nodeName_flag = 0;


	nodeName_flag = 5;
	status = ProcessApplicationTransportDesc(node, appTransDesc);
	CU_ASSERT_EQUAL(status, OK); 
	nodeName_flag = 0;


	PPUT_FREE(appTransDesc);

}

static void CUT_acm_ParamValid_ProcessApplicationFileList(void)
{
	STATUS status = ERROR;
	IXML_Node* node = NULL; 
	AppFileList* appFileList = (AppFileList *)APIMalloc(sizeof(AppFileList));


	status = ProcessApplicationFileList(NULL, NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	node_flag = 6;
	status = ProcessApplicationFileList(node, appFileList);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;


	node = (IXML_Node*)0X10;
	node_flag = 6;
	status = ProcessApplicationFileList(node, appFileList);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;


	node = (IXML_Node*)0X10;
	nodeName_flag = 13;
	node_flag = 6;
	status = ProcessApplicationFileList(node, appFileList);
	CU_ASSERT_EQUAL(status, OK);
	node_flag = 0;
	nodeName_flag = 0;


	malloc_flag = 1;
	status = ProcessApplicationFileList(node, appFileList);
	CU_ASSERT_EQUAL(status, ERROR);
	malloc_flag = 0;
	

	PPUT_FREE(appFileList);

}

static void CUT_acm_ParamValid_ProcessXMLData(void)
{
	STATUS status = ERROR;
	AppInfoList *appInfo = NULL;
	UBYTE xmlData = 0;

		
	status = ProcessXMLData(&appInfo, &xmlData);
	CU_ASSERT_EQUAL(status, ERROR);


	parse_flag = 1;		
	status = ProcessXMLData(&appInfo, &xmlData);
	CU_ASSERT_EQUAL(status, ERROR);


	parse_flag = 2;		
	status = ProcessXMLData(&appInfo, &xmlData);
	CU_ASSERT_EQUAL(status, ERROR);

	
	parse_flag = 0;	
	status = ProcessXMLData(&appInfo, &xmlData);
	CU_ASSERT_EQUAL(status, ERROR);


	child_flag = 1;
	status = ProcessXMLData(&appInfo, &xmlData);
	CU_ASSERT_EQUAL(status, ERROR);
	child_flag = 0;

}	


static void CUT_acm_ParamValid_ProcessPAITXMLVersion(void)
{
	STATUS status = ERROR;
	UBYTE temp = 0;

	
	parse_flag = 1;
	status = ProcessPAITXMLVersion(&temp, &temp);
	CU_ASSERT_EQUAL(status, ERROR);


	parse_flag = 2;
	status = ProcessPAITXMLVersion(&temp, &temp);
	CU_ASSERT_EQUAL(status, ERROR);

	
	parse_flag = 3;
	status = ProcessPAITXMLVersion(&temp, &temp);
	CU_ASSERT_EQUAL(status, ERROR);
	parse_flag = 0;


	nodeName_flag = 4;
	status = ProcessPAITXMLVersion(&temp, &temp);
	CU_ASSERT_EQUAL(status, ERROR);
	nodeName_flag = 0;

}

static void CUT_acm_ParamValid_GetStoredPAITVersion(void)
{
	STATUS status = ERROR;
	UBYTE Ver = 10;


	status = GetStoredPAITVersion(NULL);
	CU_ASSERT_EQUAL(status, ERROR);


	malloc_flag = 1;
	status = GetStoredPAITVersion(&Ver);
	CU_ASSERT_EQUAL(status, ERROR);
	malloc_flag = 0;
	
}
static void CUT_acm_ParamValid_PAIT_checkVersion(void)
{
	BOOLEAN status = FALSE;
	UBYTE paitData[20];


	PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_EQUAL);
	status = PAIT_checkVersion(paitData);
	CU_ASSERT_EQUAL(status, TRUE);


	PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_NOT_EQUAL);
	status = PAIT_checkVersion(paitData);
	CU_ASSERT_EQUAL(status, FALSE);


	PAIT_updatePaitVersionCheckStatus(CHECKSTATUS_INVALID);
	status = PAIT_checkVersion(paitData);
	CU_ASSERT_EQUAL(status, FALSE);


	PAIT_updatePaitVersionCheckStatus(3);
	common_flag = 2;
	node_flag = 1;
	status = PAIT_checkVersion(paitData);
	CU_ASSERT_EQUAL(status, TRUE);
	node_flag = 0;
	common_flag = 0;
	
}

static void CUT_acm_ParamValid_PAIT_storePAITXml(void)
{

	UBYTE* data = (UBYTE*)APIMalloc(10*sizeof(UBYTE));

	
	memcpy(data, "1234567890", 10);
	PAIT_storePAITXml(data, 10);
	CU_ASSERT_EQUAL(TRUE, TRUE);


	PAIT_storePAITXml(NULL, 10);
	CU_ASSERT_EQUAL(TRUE, TRUE);


	malloc_flag = 1;
	PAIT_storePAITXml(NULL, 10);
	CU_ASSERT_EQUAL(TRUE, TRUE);
	malloc_flag = 0;

	PPUT_FREE(data);

}


static int Cunit_acm_clean_suite( void )
{
	/* Free all memory allocations done in stub file*/
	PPUT_FREE(gp_xmlnode);
	PPUT_FREE(gp_str);
	PPUT_FREE(gp_list->nodeItem);
	PPUT_FREE(gp_list);
	PPUT_FREE(gp_applist);
    return ( 0 );
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	printf("Cunit_acm_test_suite_ParamValidate\n");

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );		
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationList", CUT_acm_ParamValid_ProcessApplicationList); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationDesc", CUT_acm_ParamValid_ProcessApplicationDesc); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationEditorialDesc", CUT_acm_ParamValid_ProcessApplicationEditorialDesc); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationSignallingDesc", CUT_acm_ParamValid_ProcessApplicationSignallingDesc); 		
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessAppPrivateDataDesc", CUT_acm_ParamValid_ProcessAppPrivateDataDesc); 		
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessNameValuePair", CUT_acm_ParamValid_ProcessNameValuePair); 		
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationServiceSpecificDesc", CUT_acm_ParamValid_ProcessApplicationServiceSpecificDesc);			
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationTransportDesc", CUT_acm_ParamValid_ProcessApplicationTransportDesc);			
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessApplicationFileList", CUT_acm_ParamValid_ProcessApplicationFileList); 			
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessXMLData", CUT_acm_ParamValid_ProcessXMLData); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_ProcessPAITXMLVersion", CUT_acm_ParamValid_ProcessPAITXMLVersion); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_GetStoredPAITVersion", CUT_acm_ParamValid_GetStoredPAITVersion); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_PAIT_checkVersion", CUT_acm_ParamValid_PAIT_checkVersion); 
	test_handle  = CU_add_test(suite_handle, "ParamValid_PAIT_storePAITXml", CUT_acm_ParamValid_PAIT_storePAITXml);
}

