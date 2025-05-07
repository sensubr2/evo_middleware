/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "Xdebug_ng.h"
#include "X37_ctlg.h"
#include "ctlg_tr_iface.h"
#include "PcdbTestCommon.h"
#include "PcdbXCatalogConfig.h"
#include "Pcdb.h"
#include "pcdbif.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "pcdb_gsaplugin_test.h"
#include "pcdb_timer_stub.h"
#include "pcdb_db.h"
#include "pcdb_client.h"
#include "sqlite_xcatalog_sim.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PcdbUnit.c", PCDB)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PCDBTest_InitPCDB(void);
PRVFUNC void PCDBTest_CreateDatabse(void);
PRVFUNC void  PCDBTest_CreateDBempty(void);

 /*****************************************************************************\
  \externs
\*****************************************************************************/
extern FILE* hpcdbLogFile;
//extern FILE* hSQLITE_QUERY_File;
extern CU_TestInfo Pcdb_Comp_Test_Suite[];
extern CU_TestInfo GSA_Plugin_test_suite[];
extern CU_TestInfo PCDB_Sort_Test_info[];
extern CU_TestInfo RMD_test_suite[];
extern CU_TestInfo PCDB_Misc_Test_info[];
extern CU_TestInfo Collapse_test_suite[];
extern CU_TestInfo PCDB_Offline_Cache_Test_info[];

extern XCATHANDLE   PCDB_CatalogHandle;    
extern PCDB_DATABASE_MGMT    PCDBDb;

extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XCLIENT_ID pcdbClientID;

extern XSTATUS PCDB_RMD_test_Plugin_register(void);

extern CU_SuiteInfo Pcdb_Update_Test_Suite[];
extern CU_SuiteInfo Pcdb_Transcode_Test_Suite[];
extern CU_SuiteInfo Pcdb_Tagging_Test_Suite[];

/*****************************************************************************\
  \locals
\*****************************************************************************/
CU_TestInfo Pcdb_Comp_INIT_Test_Suite[] = {
    { " [0.1] PCDB_TEST Init Pcdb", PCDBTest_InitPCDB},
    { " [0.2] PCDB_TEST Run Pcdb", PCDBTest_CreateDatabse},
    { " [0.3] PCDB_TEST INIT from 0 cat entries", PCDBTest_CreateDBempty},
	CU_TEST_INFO_NULL
};

static CU_SuiteInfo Pcdb_INIT_Test_Suite[] = {
  			{ "PCDB Init Test Suite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, Pcdb_Comp_INIT_Test_Suite 
			},CU_SUITE_INFO_NULL};
static CU_SuiteInfo Pcdb_Test_Suite[] = {
			{ "PCDB Test Suite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, Pcdb_Comp_Test_Suite 
			},CU_SUITE_INFO_NULL};
static CU_SuiteInfo Pcdb_Sort_Test_Suite[] = {
  			{ "PCDB Sort Test Suite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, PCDB_Sort_Test_info 
			},CU_SUITE_INFO_NULL};			
/*static CU_SuiteInfo Pcdb_GSA_Test_Suite[] = {			
			{ "PCDB GSA Test Suite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, GSA_Plugin_test_suite 
			},CU_SUITE_INFO_NULL	};*/
static CU_SuiteInfo PCDB_RMD_Test_Suite[]={
            { "PCDB RMD TestSuite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, RMD_test_suite 
			},CU_SUITE_INFO_NULL};

static CU_SuiteInfo PCDB_Misc_Test_Suite[]={
			{ "PCDB MISC Test Suite", PCDB_TEST_NULL,
				PCDB_TEST_NULL, PCDB_Misc_Test_info
			},CU_SUITE_INFO_NULL};
static CU_SuiteInfo PCDB_Collapse_Test_Suite[]={
            { "PCDB Collapse TestSuite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, Collapse_test_suite 
			},CU_SUITE_INFO_NULL};
static CU_SuiteInfo PCDB_OfflineCache_Test_Suite[]={
            { "PCDB Offline Cache Aggregated Planner TestSuite", PCDB_TEST_NULL, 
			  	PCDB_TEST_NULL, PCDB_Offline_Cache_Test_info 
			},CU_SUITE_INFO_NULL};

CTLG_UPDATE_ENTRY catEntry[2] = {
{
    "X-Men",
    "X-Men returns to kill the 3 idiots",
    123020,
    18,
    0,
    6553569,
    0x35,
    0x10,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
    XFALSE,
    XFALSE,
    XFALSE,
    F_XBOOKING_TYPE_EXPLICIT,
    XFALSE,
    E_XEVENT_STAT_RECORD,
    0,
    E_XRECORD_BOOKING_STATUS_TO_RECORD,  
    0,
    XFALSE, 
    XFALSE, 
    XFALSE,
    XFALSE,
    XTRUE,
    XFALSE,
    192020,
    11230,
    600000,
    0,
    12345
},
{
    "X-Men",
    "X-Men returns to kill the 3 idiots",
    123020,
    18,
    0,
    6553569,
    0x35,
    0x10,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
    XFALSE,
    XFALSE,
    XFALSE,
    F_XBOOKING_TYPE_EXPLICIT,
    XFALSE,
    E_XEVENT_STAT_REMIND,
    0,
    0,  
    E_XREMINDER_BOOKING_STATUS_TO_REMIND,
    XFALSE, 
    XFALSE, 
    XFALSE,
    XFALSE,
    XFALSE,
    XTRUE,
    192020,
    11230,
    600000,
    0,
    12345
}   };

XUCHAR updateindex = 0;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XUCHAR _XDEBUG_XUTIL_idx=0xFFu;

/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PRVFUNC void PCDB_InitTestResources(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_InitResources")
	XDEBUG_LOW_REPORT_0(0u, "Start Resource Init Test");
	TEST_RESOURCE_Initialize(20,400);
	XUD_RES_TestsInitialize();
	XCAT_RES_TestsInitialize();
	XDEBUG_LOW_REPORT_0(0u, "End Resource Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_FreeTestResources(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_FreeResources")
	XCAT_RES_TestsFree();
	XUD_RES_TestsFree();
	TEST_RESOURCE_Free();
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDB_InitTestStubs(void)
{
	XDEBUG_DEFINE_FUNC("PCDBTest_InitStubs")

	XDEBUG_LOW_REPORT_0(0u, "Start Stub Init Test");
	X37_CLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	P37_CLIENT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XINIT_INT_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XI64API_TEST_SUPPORT_SetStubType(E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION);
	XDEBUG_LOW_REPORT_0(0u, "End Stub Init Test");
}


/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_InitPCDB(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_InitPCDB")
    SYSTEM_STATUS   stat;
    XSTATUS pcdbStat =X_ERROR;
    DBENGINE_API_DbContext* DbHandle;
    XDEBUG_LOW_REPORT_0(0u, "Start PCDB Init Test");

    stat = DBENGINE_API_Open("catalog.db", &DbHandle);
    stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE pvr_tbl", NULL, NULL, NULL);
	stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE live_tbl", NULL, NULL, NULL);
    stat = DBENGINE_API_Close(DbHandle);
    stat = DBENGINE_API_Open("update_catalog.db", &DbHandle);
	stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE ctlgtblupdate", NULL, NULL, NULL);
    stat = DBENGINE_API_Close(DbHandle);
	stat = DBENGINE_API_Open("SQL_ctlg.db", &DbHandle);
	stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE ctlg", NULL, NULL, NULL);
    stat = DBENGINE_API_Close(DbHandle);
/*	stat = DBENGINE_API_Open("SQL_pctlg.db", &DbHandle);
	stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE pctlg", NULL, NULL, NULL);
    stat = DBENGINE_API_Close(DbHandle);*/
	stat = DBENGINE_API_Open("user_tag.db", &DbHandle);
	stat = DBENGINE_API_Exec(DbHandle, "DROP TABLE tag", NULL, NULL, NULL);
    stat = DBENGINE_API_Close(DbHandle);

    pcdbStat = PCDB_Init();
    CU_ASSERT(pcdbStat == X_OK);
    XDEBUG_LOW_REPORT_0(0u, "End PCDB Init Test");
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_CreateDatabse()
{
    XDEBUG_DEFINE_FUNC("PCDBTest:Create Datatbase Test")
    XSTATUS stat = X_OK;

    XDEBUG_LOW_REPORT_0(0u, "Start Create DataBase Test");

    stat = PCDB_EnterMode(SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, NULL, 0);
    CU_ASSERT(stat == X_OK);

	/* Init XCatalog and XClient */
	stat = PCDB_InitPvrResources();
	/*Create(open) a DB*/
	if((pcdb_state == E_PCDB_INT_ST_INITIALIZED) || 
	   (pcdb_state == E_PCDB_INT_ST_DB_KILLED))
	{
		stat = PCDB_CreateDB();
		if(stat == XSTATUS_OK){
			pcdb_state = E_PCDB_INT_ST_DB_CREATED;
		}
	}
	if((pcdb_state == E_PCDB_INT_ST_DB_CREATED) || 
	   (pcdb_state == E_PCDB_INT_ST_LIVSCHEMA_FLUSHED))
	{
		stat = PCDB_CreateSchema(currentPcdbMode);
		if(XSTATUS_OK == stat){
			stat = PCDB_CreateUpdateCtlgSchema();
		}
		if(stat == XSTATUS_OK) {
			pcdb_state = E_PCDB_INT_ST_PVRSCHEMA_READY;
		}
	}
	if(stat == XSTATUS_OK) {
		/*Notify registered clients about the current DB status - Populating PVR DB*/
		pcdb_state = E_PCDB_INT_ST_POPULATING_PVR_DB;
		PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATING_PVR_DB);
		/*Populate PVR DB*/
	PCDB_PopulatePvrDatabase();
		/*Notify registered clients about the current DB status - Populated PVR DB*/
		pcdb_state = E_PCDB_INT_ST_POPULATED_PVR_DB;
		PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATED_PVR_DB);
		/*Register for XClient notifications after populate*/
		stat = PCDB_XClientNotifyRegister(&PCDB_ClientId);
	}

    while(PCDB_INVALID_CLIENT_HANDLE == hPcdbTestClientHandle);
    XDEBUG_LOW_REPORT_0(0u, "End Create DataBase Test");
}

PRVFUNC void PCDBTest_CreateDBempty(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest:Create Datatbase with empty database")

    XSTATUS stat = X_OK;
    XCLIENT_notifyParams cunit_test_paylod;
    
    XDEBUG_LOW_REPORT_0(0u, "Start :Create Datatbase with 0 entries");

    /*if(X_OK != PCDB_RemoveAllEntries(PCDBDb.dbHandle)) 
    {
        XDEBUG_LOW_REPORT_0(0u, "Error Removing PCDB Database entries");
    }
    SQLITE_XCATALOG_SIM_RemoveEntry(192020);*/

    cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
    cunit_test_paylod.identifier = 192020;
    if(NULL != (void*)pcdbClientID)                {
           pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
    }
    X_NDS_OS_Time_Delay(1000);
    //PCDB_SetDB_Stat(PCDBDb.dbHandle);

    cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_UpdateEntry(&(catEntry[updateindex]));
    cunit_test_paylod.identifier = catEntry[updateindex].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
    }
    X_NDS_OS_Time_Delay(2000);

    while(PCDB_INVALID_CLIENT_HANDLE == hPcdbTestClientHandle);
    XDEBUG_LOW_REPORT_0(0u, "End PCDBTest:Create Datatbase with 0 entries");
}

PUBFUNC void PCDBTest_UpdateDBentry(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest:Update an entry")
#if 0
    XSTATUS stat = X_OK;
    XCLIENT_notifyParams cunit_test_paylod;

    if(updateindex == 0)    {
        updateindex = 1;
    }
    else {
        updateindex = 0;
    }
    cunit_test_paylod.reason = E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED;
	cunit_test_paylod.result.unsigned_val = E_XCATALOG_PROP_STRATEGY_RECORD;
    SQLITE_XCATALOG_SIM_UpdateEntry(&(catEntry[updateindex]));
    cunit_test_paylod.identifier = catEntry[updateindex].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &cunit_test_paylod);
    }
    X_NDS_OS_Time_Delay(2000);

    while(PCDB_INVALID_CLIENT_HANDLE == hPcdbTestClientHandle);
    XDEBUG_LOW_REPORT_0(0u, "End PCDBTest:update entry");
    #endif
}


/*---------------------------------------------------------------------------*/

void main(void)
{
	XDEBUG_DEFINE_FUNC(main)
	CU_ErrorCode err;
	int noOfTestFail = 0;
	XSTATUS stat = XSTATUS_OK;
#ifdef __PCDB_HIGH_DBG_ON_
    #ifdef AUTOMATED_TEST
    hpcdbLogFile = fopen(".\\AUTOMATED_Test\\pcdb_Automated_log.log", "w+");
    #else
    hpcdbLogFile = fopen(".\\High_Debug\\pcdb_log.log", "w+");
    #endif
#endif

    //hSQLITE_QUERY_File = fopen(".\\pcdb_QUERY_log.log", "w+");

	XDEBUG_Init();
	XDEBUG_Start();
	XINIT_XTV_Init();
	XINIT_XTV_Run();
    
    /* timer stub init*/
    PCDB_Timer_Stub_INIT();
	
	PCDB_InitTestResources();
	PCDB_InitTestStubs();


	/******************** START: Test PCDB INIT******************************/

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}
    CU_register_suites(Pcdb_INIT_Test_Suite); 
	CU_set_output_filename("Pcdb_INIT_test"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /*create the test thread */
	PCDB_Test_session_start();	

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB INIT TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();
	/******************** END: Test PCDB INIT ******************************/
#ifdef XTVSER_FEATURE_XTAG
#if 1
	/******************** START: Test PCDB TAGGING Tests ******************************/

    /* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(Pcdb_Tagging_Test_Suite); 
	CU_set_output_filename("Pcdb_Tagging_Test_Suite"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB TAGGING TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB TAGGING Tests ******************************/

#endif
#endif
#if 0
	/******************** START: Test PCDB TRANSCODE Tests ******************************/

    //stat = PCDB_RMD_test_Plugin_Init();

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(Pcdb_Transcode_Test_Suite); 
	CU_set_output_filename("Pcdb_Transcode_Test_Suite"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB TRANSCODE TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB TRANSCODE Tests ******************************/
#endif
#if 0
/******************** START: Test PCDB UPDATE ******************************/

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(Pcdb_Update_Test_Suite); 
	CU_set_output_filename("Pcdb_Update_Test_Suite"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB UPDATE TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB UPDATE ******************************/
#endif
#if 0
	/******************** START: Test PCDB UNIT Tests******************************/
	/* initialize the CUnit test registry */

    err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(Pcdb_Test_Suite); 
	CU_set_output_filename("Pcdb_UNIT_test"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB UNIT TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB UNIT Tests******************************/
#endif
#if 0
    /******************** START: Test PCDB SORT UNIT Tests******************************/
	/* initialize the CUnit test registry */

    err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(Pcdb_Sort_Test_Suite); 
	CU_set_output_filename("Pcdb_SORT_UNIT_test"); //ConfigureOutput(); 
	CU_list_tests_to_file();	

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB SORT UNIT TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB SORT Tests******************************/
#endif
#if 0
	/******************** START: Test PCDB Collapse******************************/

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(PCDB_Collapse_Test_Suite); 
	CU_set_output_filename("Pcdb_COLLAPSE_tests"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB COLLAPSE TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB COLLAPSE ******************************/
#endif
#if 0
	/******************** START: Test PCDB RMD Tests******************************/

    stat = PCDB_RMD_test_Plugin_Init();

	/* initialize the CUnit test registry */
	err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(PCDB_RMD_Test_Suite); 
	CU_set_output_filename("Pcdb_RMD_Test"); //ConfigureOutput(); 
	CU_list_tests_to_file();

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB RMD TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB RMD Tests******************************/
#endif
#if 1
	/******************** START: Test PCDB MISC UNIT Tests******************************/
	/* initialize the CUnit test registry */

	stat = PCDB_RDB_Test_Plugin_Init();

    err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(PCDB_Misc_Test_Suite); 
	CU_set_output_filename("Pcdb_MISC_UNIT_test"); //ConfigureOutput(); 
	CU_list_tests_to_file();	

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB MISC UNIT TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB MISC Tests******************************/
	/******************** START: Test PCDB OFFLINE CACHE UNIT Tests******************************/
	/* initialize the CUnit test registry */

    err = CU_initialize_registry();
	if(CUE_SUCCESS != err){
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry failed \n");
	}
	else {
		XDEBUG_LOW_REPORT_0(0u,"PCDB SORT Test : CU_initialize_registry Success \n");
	}

    CU_register_suites(PCDB_OfflineCache_Test_Suite); 
	CU_set_output_filename("Pcdb_OFFLINE_CACHE_UNIT_test"); //ConfigureOutput(); 
	CU_list_tests_to_file();	

    /* run all test cases*/
	CU_automated_run_tests();

	noOfTestFail = CU_get_number_of_tests_failed();
    /* get number of failed tests BEFORE cleaning the registry */
	printf("\n");
	printf("************************************************************\n");
	printf("*********** %d/%d PCDB OFFLINE CACHE TEST(S) FAILED ****************\n", noOfTestFail, CU_get_number_of_tests_run());
	printf("************************************************************\n");

	CU_cleanup_registry();

	/******************** END: Test PCDB OFFLINE CACHE Tests******************************/


#endif
	XINIT_XTV_Term();

#ifndef PCDB_GCOV
	while(1);
#endif
	PCDB_FreeTestResources();
	PCDB_Term();

}


