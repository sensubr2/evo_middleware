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
*  File Name           :  httpdatasource_test.c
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
#include "apiofs.h"
#include "unzip.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json_int.h"
#include "systemutil_json.h"
#include "api_ffs.h"
#include "api_ieng.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "serviceaccesslayer.h"

/************************************************/
#define HTTPDSUNIT_FREE(ptr) if(ptr != NULL) \
			  { \
			  	APIFree(ptr); \
			  	ptr = NULL; \
			  }
/************************************************/
/*values to be retured by the stubed api's*/
extern BOOLEAN isCRXArchive_bool;
extern ULONG AppCatalog_SendEvent_event;
extern char unzGetCurrentFileInfo_fName[128];
extern unz_file_info unzGetCurrentFileInfo_fInfo;
extern int unzReadCurrentFile_size;
extern SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse_item;
extern BOOLEAN AppCatalog_SendEvent_event_received;
extern BOOLEAN createDirecoryRecursively_bool;
extern FFS_ERROR APIFFS_Delete_ffsStatus;
extern FFS_ERROR APIFFS_Close_ffsStatus;
extern FFS_ERROR APIFFS_Write_ffsStatus;
extern FFS_ERROR APIFFS_Open_ffsStatus;
extern int unzGoToFirstFile_status;
extern int unzGoToNextFile_status;
extern int unzGetCurrentFileInfo_status;
extern unzFile unzOpen_file;
extern int unzOpenCurrentFile_status;
extern BOOLEAN APIMalloc_allow;
extern SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate_status;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_name;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_name;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_intents;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_intents;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_title;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_title;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_href;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_href;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_disposition;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_disposition;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_type;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_type;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_icons;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_icons;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_icon_url;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_icon_url;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_128;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_128;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_app;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_app;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_launch;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_launch;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_web_url;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_web_url;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_item_version;
extern BOOLEAN SYSTEMUTIL_JSON_Object_GetItem_allow_type_version;
extern int APIMalloc_failAfterCount;
extern int SYSTEMUTIL_JSON_Array_GetSize_count;
extern uint32_t SYSTEMUTIL_JSON_Array_GetSize_nbIntents;
extern uint32_t SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo;
extern uint32_t SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes;

extern BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent;
extern BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_type_arrayIntent;
extern BOOLEAN SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime;
extern char* SYSTEMUTIL_JSON_Array_GetItem_arrayMime_string;
extern char* SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent_name;
extern int SYSTEMUTIL_JSON_Array_GetItem_count;
extern SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete_status;
extern SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy_status;
extern STATUS AppInfoList_AddElement_status;
extern STATUS AppInfoList_Create_status;
static int Cunit_acm_init_suite( void );
static int Cunit_acm_clean_suite( void );

static void Cunit_acm_test_suite_ParamValidate( void );


void CUNIT_Test_ACM( void )
{
    /*for console mode*/
	CU_initialize_registry();
	Cunit_acm_test_suite_ParamValidate();
	CU_set_output_filename("httpdatasource");
	CU_automated_run_tests();
	CU_list_tests_to_file();
}





static void CUT_acm_ParamValid_HTTPDataSource_Create(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;
	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";

	// http uri
	status = HTTPDataSource_Create(&httpsource,URI);
	CU_ASSERT_EQUAL(status, OK);

	HTTPDSUNIT_FREE(httpsource);

	// file uri
	//URI = "file:/PAIT.xml"
	strcpy(URI, "file:/PAIT.xml");
	status = HTTPDataSource_Create(&httpsource,URI);
	CU_ASSERT_EQUAL(status, ERROR);

	HTTPDSUNIT_FREE(httpsource);

	/* not a http uri */
	strcpy(URI, "dsmcc:/1.2.3.4");
	status = HTTPDataSource_Create(&httpsource,URI);
	CU_ASSERT_EQUAL(status, ERROR);

	HTTPDSUNIT_FREE(httpsource);


}


static void  CUT_acm_ParamValid_HTTPDataSource_Open(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;
	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";

	status = HTTPDataSource_Create(&httpsource,URI);

	// test 1 - HttpDataSourceOpenQueue is NULL
	status = HTTPDataSource_Open(httpsource, 5, 0);
	CU_ASSERT_EQUAL(status, OK);

	// test 2 - HttpDataSourceOpenQueue not NULL
	status = HTTPDataSource_Open(httpsource, 5, 0);
	CU_ASSERT_EQUAL(status, OK);

	status = HTTPDATASource_shutdown();

	HTTPDSUNIT_FREE(httpsource);
}

static void CUT_acm_ParamValid_HTTPDataSource_Destroy(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;
	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";

	status = HTTPDataSource_Create(&httpsource,URI);

	// vaild case - HTTP_DS_STATE_IDLE
	httpsource->state = HTTP_DS_STATE_IDLE;
	status = HTTPDataSource_Destroy(httpsource);
	CU_ASSERT_EQUAL(status, OK);

	// vaild case - HTTP_DS_STATE_ZOMBIE
	httpsource->state = HTTP_DS_STATE_ZOMBIE;
	status = HTTPDataSource_Destroy(httpsource);
	CU_ASSERT_EQUAL(status, OK);

	// invalid case
	status = HTTPDataSource_Destroy(NULL);
	CU_ASSERT_EQUAL(status, ERROR);

	status = HTTPDATASource_shutdown();

	//HTTPDSUNIT_FREE(httpsource);

}


static void CUT_acm_ParamValid_HTTPDataSource_Read(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;
	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";
	AppCatalog *catalog = NULL;

	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	status = HTTPDataSource_Create(&httpsource,URI);
	httpsource->catalog = catalog;

	status = HTTPDataSource_Open(httpsource, 5, 0);

	//invalid ds
	status = HTTPDataSource_Read(NULL, 0, 5);
	CU_ASSERT_EQUAL(status, ERROR);

	//start index less than 0
	status = HTTPDataSource_Read(httpsource, -1, 5);
	CU_ASSERT_EQUAL(status, OK);

	// filter not set
	status = HTTPDataSource_Read(httpsource, 0, 5);
	CU_ASSERT_EQUAL(status, OK);

	status = HTTPDATASource_shutdown();

}


static void CUT_acm_ParamValid_HTTPDataSource_HandleSALReply(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;
	HTTPDataSource* httpsource1 = NULL;
	HTTPDataSource httpDSMocked;
	AppCatalog appCatalogMocked;
	SalFileAcquireReplyData fileRepData;
	cJSON jsonRoot;
	int bundleFile = NULL;

	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";
	AppCatalog *catalog = NULL;

//	SalReplyData data = {0};
	memset(&fileRepData,0,sizeof(SalFileAcquireReplyData));

	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	status = HTTPDataSource_Create(&httpsource,URI);
	httpsource->catalog = catalog;

	status = HTTPDataSource_Open(httpsource, 5, 0);

//	data.type = REQUEST_ACQUIRE_HTTP_FILE;
	fileRepData.type = REQUEST_ACQUIRE_HTTP_FILE;
	fileRepData.fileName = URI;

	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply --- test 1\n");

	// HTTP_DS_STATE_ACQUIRING_FILE
	status = HTTPDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_EQUAL(status, OK);



	status = HTTPDataSource_Destroy(httpsource);

	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply --- test 2\n");

	status = HTTPDataSource_Open(httpsource, 5, 0);

	status = HTTPDataSource_Destroy(httpsource);

	status = HTTPDataSource_Create(&httpsource1,URI);
	httpsource->catalog = catalog;
	status = HTTPDataSource_Open(httpsource1, 5, 0);


	// HTTP_DS_STATE_ZOMBIE
	status = HTTPDataSource_HandleSALReply(&fileRepData);
	CU_ASSERT_EQUAL(status, OK);

	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply --- test 3\n");
	// null value
	status = HTTPDataSource_HandleSALReply(NULL);
	CU_ASSERT_EQUAL(status, ERROR);
#if 0
	/*True north - .crx file handling*/
	memset(&appCatalogMocked,0,sizeof(AppCatalog));
	memset(&httpDSMocked,0,sizeof(HTTPDataSource));
	memset(&fileRepData,0,sizeof(SalFileAcquireReplyData));
	memset(&jsonRoot,0,sizeof(cJSON));
	memset(&unzGetCurrentFileInfo_fInfo,0,sizeof(unz_file_info));

	httpDSMocked.type = DATASOURCE_HTTP;
	httpDSMocked.catalog = &appCatalogMocked;
	httpDSMocked.numRecords = 5;
	appCatalogMocked.pageSize = 5;
	strcpy(httpDSMocked.httpURL,"http://ipaddr/app.crx");

	fileRepData.fileData = "mock file data!!";
	fileRepData.fileLength = 16;
	fileRepData.fileName = "http://ipaddr/app.crx";
	fileRepData.type = REQUEST_ACQUIRE_HTTP_FILE;
	fileRepData.status = TRUE;

	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_NOT_ACQUIRED;
	AppCatalog_SendEvent_event_received = FALSE;
	unzOpen_file = NULL;

	isCRXArchive_bool = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 4\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	createDirecoryRecursively_bool = FALSE;
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	isCRXArchive_bool = TRUE;
	/*storeFileInTempLocation fails*/
	/**storeFileInTempLocation: createDirecoryRecursively false*/
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 4\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	createDirecoryRecursively_bool = FALSE;
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**storeFileInTempLocation: APIFFS_Delete error*/
	createDirecoryRecursively_bool = TRUE;
	APIFFS_Delete_ffsStatus = FFS_ERR_ACCESS_DENIED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 5\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**storeFileInTempLocation: APIFFS_Open error*/
	APIFFS_Delete_ffsStatus = FFS_ERR_FILE_NOT_FOUND;
	APIFFS_Open_ffsStatus = FFS_ERR_ACCESS_DENIED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 6\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**storeFileInTempLocation: APIFFS_Write error*/
	APIFFS_Open_ffsStatus = FFS_ERR_OK;
	APIFFS_Write_ffsStatus = FFS_ERR_OUT_OF_SPACE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 7\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**storeFileInTempLocation: APIFFS_Close error*/
	APIFFS_Write_ffsStatus = FFS_ERR_OK;
	APIFFS_Close_ffsStatus = FFS_ERR_TIMEOUT;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 8\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*readBundleFileToBuffer fails*/
	/**readBundleFileToBuffer: unzOpen error*/
	APIFFS_Close_ffsStatus = FFS_ERR_OK;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 9\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile not ok*/
	/**readBundleFileToBuffer: findJsonFile: unzGoToFirstFile not UNZ_OK*/
	unzOpen_file = (unzFile)&bundleFile;
	unzGoToFirstFile_status = UNZ_OK+1;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 10\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile: current file info fails*/
	unzGoToFirstFile_status = UNZ_OK;
	unzGetCurrentFileInfo_status = UNZ_OK+1;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 11\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile: file without extention*/
	unzGetCurrentFileInfo_status = UNZ_OK;
	strcpy(unzGetCurrentFileInfo_fName,"abcd");
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	unzGoToNextFile_status = UNZ_END_OF_LIST_OF_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 12\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile: not a .json file*/
	strcpy(unzGetCurrentFileInfo_fName,"a.txt");
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 13\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile: reached end of archive*/
	strcpy(unzGetCurrentFileInfo_fName,"c.txt");
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 14\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: findJsonFile: .json file found*/
	strcpy(unzGetCurrentFileInfo_fName,"manifest.json");
 	unzGetCurrentFileInfo_fInfo.uncompressed_size = 100;
	unzGoToNextFile_status = UNZ_OK;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 15\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: APIMalloc fails*/
	APIMalloc_allow = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 16\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: unzOpenCurrentFile not UNZ_OK*/
	unzOpenCurrentFile_status = UNZ_OK+1;
	APIMalloc_allow = TRUE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 17\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: unzReadCurrentFile number of bytes read < 0*/
	unzOpenCurrentFile_status = UNZ_OK;
	unzReadCurrentFile_size = -1;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 18\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**readBundleFileToBuffer: unzReadCurrentFile file not read completely*/
	unzReadCurrentFile_size = 10;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 19\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;


	/*createWebAppFromJson fails*/
	/*createWebAppFromJson: ContextCreate error*/
	unzReadCurrentFile_size = 100;
	SYSTEMUTIL_CTX_ContextCreate_status = SYSTEMUTIL_STATUS_FAILED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 20\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: JSON_Parse null*/
	SYSTEMUTIL_CTX_ContextCreate_status = SYSTEMUTIL_STATUS_OK;
	SYSTEMUTIL_JSON_Parse_item = NULL;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 21\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: JSON_Item_GetType invalid*/
	SYSTEMUTIL_JSON_Parse_item = &jsonRoot;
	jsonRoot.type = SYSTEMUTIL_JSON_ITEM_TYPE_UNDEF;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 22\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: appName == NULL*/
	jsonRoot.type = SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_name = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 23\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_name = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_name = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 24\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: appWebUrl == NULL*/
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_name = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_app = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 25\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_app = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_app = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 26\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_type_app = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_launch = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 27\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_launch = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_launch = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 28\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_type_launch = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_web_url = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 29\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_web_url = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_web_url = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 30\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: appIconUrl == NULL*/
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_web_url = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_icons = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 31\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_icons = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_icons = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 32\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_type_icons = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_128= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 33\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_item_128= TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_128= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 34\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;
	APIMalloc_failAfterCount = 1;
	APIMalloc_allow = FALSE;

	SYSTEMUTIL_JSON_Object_GetItem_allow_type_128= TRUE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 35\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_128 = FALSE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_icon_url = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_icon_url = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 36\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: APIMalloc for application info null*/
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_icon_url = TRUE;
	APIMalloc_failAfterCount = 1;
	APIMalloc_allow = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 37\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: APIMalloc fileurl null*/
	APIMalloc_failAfterCount = 2;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 38\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: readIntents*/
	/**createWebAppFromJson: readIntents:intentArrayJsonItem == NULL*/
	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_intents= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_ACQUIRED;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 39\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:JSON_Item_GetType invalid*/
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_intents= TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_intents= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 40\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:JSON_Array_GetSize 0*/
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_intents= TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_nbIntents = 0;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 41\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:JSON_Array_GetItem invalid type*/
	SYSTEMUTIL_JSON_Array_GetSize_nbIntents = 2;
	SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent = TRUE;
	SYSTEMUTIL_JSON_Array_GetItem_type_arrayIntent = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_NOT_ACQUIRED;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 42\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:intent action is NULL.*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_type_arrayIntent= TRUE;
	SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent_name = NULL;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 43\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:JSON_Array_GetSize 0*/
	SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo = 0;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_item_arrayIntent_name = "intentAction";
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 44\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:malloc fails for webintents*/
	APIMalloc_failAfterCount = 3;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo = 2;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 45\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:malloc fails for webintentinfo*/
	APIMalloc_failAfterCount = 4;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_nbWebInfo = 2;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 46\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;


	/**createWebAppFromJson: readIntents:curwebintentinfo != NULL*/
	/**createWebAppFromJson: readIntents:curwebintentinfo->intentTitle != NULL */
	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_title = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 47\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_title = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_title = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 48\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:curwebintentinfo->intentHref != NULL */
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_title = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_href= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 49\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_href= TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_href= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 50\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:curwebintentinfo->intentDisposition != NULL*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_href= TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_disposition = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 51\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_disposition = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_disposition = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 52\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0*/
	/***createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: arrayJsonItem == NULL*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_disposition = TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_type= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 53\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/***createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: JSON_Item_GetType invalid*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_item_type= TRUE;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_type= FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 54\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/***createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: JSON_Array_GetSize 0*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Object_GetItem_allow_type_type = TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 55\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/***createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: APIMalloc NULL*/
	APIMalloc_failAfterCount = 5;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetSize_nb_mimeTypes = 1;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 56\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/***createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: JSON_Item_GetType*/
	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime = FALSE;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 57\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/****createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: JSON_Item_GetType:createMimeType:result == NULL*/
	APIMalloc_failAfterCount = 6;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_type_arrayMime = TRUE;
	SYSTEMUTIL_JSON_Array_GetItem_arrayMime_string = "text";/*"text/uri-list"*/
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 58\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;


	/****createWebAppFromJson: readIntents:curwebintentinfo->numIntentTypes > 0:
	readSubItemMimeArray: JSON_Item_GetType:createMimeType:scoot == NULL*/
	APIMalloc_failAfterCount = 7;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 59\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_ACQUIRED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 60\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	APIMalloc_failAfterCount = 7;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_arrayMime_string = "text/uri-list";
	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_NOT_ACQUIRED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 61\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	APIMalloc_failAfterCount = 8;
	APIMalloc_allow = FALSE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 62\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/**createWebAppFromJson: readIntents:success*/
	/*createWebAppFromJson: JSON_Item_Delete error*/
	APIMalloc_failAfterCount = 0;
	APIMalloc_allow = TRUE;
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Item_Delete_status = SYSTEMUTIL_STATUS_FAILED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 63\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*createWebAppFromJson: CTX_ContextDestroy error*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_JSON_Item_Delete_status = SYSTEMUTIL_STATUS_OK;
	SYSTEMUTIL_CTX_ContextDestroy_status = SYSTEMUTIL_STATUS_FAILED;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 64\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*AppInfoList_Create fails*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	SYSTEMUTIL_CTX_ContextDestroy_status = SYSTEMUTIL_STATUS_OK;
	AppInfoList_Create_status = ERROR;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 65\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*AppInfoList_AddElement fails*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	AppInfoList_Create_status = OK;
	AppInfoList_AddElement_status = ERROR;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 66\n");
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;

	/*success*/
	SYSTEMUTIL_JSON_Array_GetSize_count = 0;
	SYSTEMUTIL_JSON_Array_GetItem_count = 0;
	httpDSMocked.state = HTTP_DS_STATE_ACQUIRING_FILE;
	Test_updateHttpDataSourceOpenQueue(&httpDSMocked,5);
	AppCatalog_SendEvent_event = EV_APPCATALOG_PAGE_ACQUIRED;
	AppInfoList_AddElement_status = OK;
	printf("CUT_acm_ParamValid_HTTPDataSource_HandleSALReply handleArchiveFile --- test 67\n");
	status = HTTPDataSource_HandleSALReply((SalReplyData *)&fileRepData);
	CU_ASSERT_EQUAL(httpDSMocked.state, HTTP_DS_STATE_IDLE);
	CU_ASSERT_EQUAL(AppCatalog_SendEvent_event_received, TRUE);
	AppCatalog_SendEvent_event_received = FALSE;
	#endif

}


static void CUT_acm_ParamValid_HTTPDataSource_Shutdown(void)
{
	STATUS status = ERROR;
	HTTPDataSource* httpsource = NULL;

	UBYTE URI[128] = "http://10.201.73.4/PAIT.xml";
	AppCatalog *catalog = NULL;

	SalReplyData data = {0};

	catalog = (AppCatalog*)APIMalloc(sizeof(AppCatalog));
	memset(catalog, 0, sizeof(AppCatalog));

	status = HTTPDataSource_Create(&httpsource,URI);
	httpsource->catalog = catalog;

	status = HTTPDataSource_Open(httpsource, 5, 0);
	status = HTTPDataSource_Destroy(httpsource);

	printf("CUT_acm_ParamValid_HTTPDataSource_Shutdown --- test 1\n");
	// HttpDataSourceOpenQueue != NULL
	status = HTTPDATASource_shutdown();
	CU_ASSERT_EQUAL(status, OK);

	printf("CUT_acm_ParamValid_HTTPDataSource_Shutdown --- test 2\n");
	// HttpDataSourceOpenQueue =  NULL
	status = HTTPDATASource_shutdown();
	CU_ASSERT_EQUAL(status, OK);
}

static int Cunit_acm_init_suite( void )
{
    return ( 0 );
}



static int Cunit_acm_clean_suite( void )
{
    return ( 0 );
}


static void Cunit_acm_test_suite_ParamValidate( void )
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    test_handle = NULL;

	printf("Cunit_acm_test_suite_ParamValidate\n");

	suite_handle = CU_add_suite( "FuncParamValidation", Cunit_acm_init_suite, Cunit_acm_clean_suite );

	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_Create", CUT_acm_ParamValid_HTTPDataSource_Create);
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_Open", CUT_acm_ParamValid_HTTPDataSource_Open);
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_Destroy", CUT_acm_ParamValid_HTTPDataSource_Destroy);
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_Read", CUT_acm_ParamValid_HTTPDataSource_Read);

	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_HandleSALReply", CUT_acm_ParamValid_HTTPDataSource_HandleSALReply);
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_Shutdown", CUT_acm_ParamValid_HTTPDataSource_Shutdown);

	/*
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_GetCache", CUT_acm_ParamValid_HTTPDataSource_GetCache);
	test_handle  = CU_add_test(suite_handle, "ParamValid_HTTPDataSource_GetFilteredCache", CUT_acm_ParamValid_HTTPDataSource_GetFilteredCache);
	 */

}



