#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
//#include "pcdb_utils.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"

XDEBUG_DEFINE_FILE("Pcdb_misc_testFns.c", PCDB);

PCDB_CLIENT_HANDLE hRDB_PcdbTestClientHandle = PCDB_INVALID_CLIENT_HANDLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS Pcdb_Test_DBStatNotify(PCDB_DB_STATUS dbStat);
PRVFUNC void PCDBTest_TestCaseMisc1(void);
PRVFUNC void PCDBTest_TestCaseMisc2(void);
PRVFUNC void PCDBTest_TestCaseMisc3(void);
PRVFUNC void PCDBTest_TestCaseMisc4(void);

CU_TestInfo PCDB_Misc_Test_info[] = {
    { " [0.1] PCDBMISC_TEST Case: Switch Mode from PVR to Live (safe removal)", PCDBTest_TestCaseMisc1},
	{ " [0.2] PCDBMISC_TEST Case: Populate Live DB", PCDBTest_TestCaseMisc2},
	{ " [0.3] PCDBMISC_TEST Case: Switch Mode from Live to PVR", PCDBTest_TestCaseMisc3},
	{ " [0.4] PCDBMISC_TEST Case: Populate after PCAT_XCAT_SyncComplete", PCDBTest_TestCaseMisc4},
	{ " [0.5] PCDBMISC_TEST Case: Switch Mode from PVR to Live (safe removal)", PCDBTest_TestCaseMisc1},
	{ " [0.6] PCDBMISC_TEST Case: Populate Live DB", PCDBTest_TestCaseMisc2},
	{ " [0.7] PCDBMISC_TEST Case: Switch Mode from Live to PVR", PCDBTest_TestCaseMisc3},
	{ " [0.8] PCDBMISC_TEST Case: Populate after PCAT_XCAT_SyncComplete", PCDBTest_TestCaseMisc4},
	CU_TEST_INFO_NULL
};

PRVFUNC XSTATUS Pcdb_Test_DBStatNotify(PCDB_DB_STATUS dbStat)
{
	XSTATUS	stat = X_OK;
    
    //gpcdbTestStruct[0].bIsTestSuccess = XTRUE;
    
	return stat;
}

PRVFUNC XSTATUS Pcdb_TestLiv_SearchStatusNotify (PCDB_SESSION_HANDLE session_handle,
								PCDB_SEARCH_STATUS  search_status,
								XULONG              num_results, 
								PCDB_CLIENT_USER_DATA user_data)
{   
    XDEBUG_DEFINE_FUNC(Pcdb_Test_SearchStatusNotify)

	XSTATUS             pcdbStat = X_ERROR;
    XULONG              numResults = 0;

/*	pcdb_test_case_struct* pTestCase = NULL;   
	pTestCase = (pcdb_test_case_struct *)user_data;
	XERR_CHECK_RAISE((session_handle == pTestCase->hPcdbSession),
                                                                pcdbStat, X_ERROR);
    pTestCase->Start_ClBk_Stat = search_status;
    */

    switch(search_status)
    {
        case PCDB_SEARCH_STATUS_INITIATED:
            printf("Initiated search: \n");	
	        break;
        case PCDB_SEARCH_STATUS_PARTIAL:
	        printf("Parital search:results available\n");	
	        break;
        case PCDB_SEARCH_STATUS_FAILED:
			printf("Failed search\n");
            break;
        case PCDB_SEARCH_STATUS_COMPLETED:
            printf("completed search: %d results available\n", num_results);
            break;
        case PCDB_SEARCH_STATUS_CLOSED:
            printf("Start_ClBk: Closed");
            break;
        default:
            break;
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbStat;
} 

PCDB_SESSION_HANDLE hLivTstPcdbSession = PCDB_INVALID_SESSION_HANDLE;

XSTATUS PCDB_LivTest_Plugin_CreateSession(void)
{

    XSTATUS             status = X_OK;
    XULONG              numCriteria = 0;
    XULONG              ulIdx = 0;

    /*create a pcdb Search Session*/
    status = PCDB_CreateSession (hRDB_PcdbTestClientHandle, 
                                 &hLivTstPcdbSession);
    
    if(X_OK != status) printf("ERRROORR in create sesion\n");
    XDEBUG_EXIT_POINT;
    return status;
}

XSTATUS PCDB_LivTest_Plugin_StartSearch(PCDB_SEARCH_PARAM*  pSearchParam)
{
    XSTATUS             status = X_OK;
    XSTATUS             pcdbStat;
    XULONG              numCriteria = 0;
    XULONG              ulIdx = 0;

    PCDB_Utils_ValidateParamBag(pSearchParam);
    pcdbStat = PCDB_StartSearch(hLivTstPcdbSession, 
                                pSearchParam, (XULONG)1131);
    if(X_OK != pcdbStat) printf("ERROR in start seaerch\b");

    XDEBUG_EXIT_POINT;
    return status;
}

XSTATUS PCDB_RDB_Test_Plugin_Init()
{
	XDEBUG_DEFINE_FUNC(PCDB_RDB_Test_Plugin_Init)
    XBOOL       pIs_db_ready = XFALSE;
    PCDB_CLIENT pcdbClient;
	PCDB_SESSION_HANDLE     hPcdbSession = PCDB_INVALID_SESSION_HANDLE;
    XSTATUS     stat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    
   while(X_OK == PCDB_IsDBReady(&pIs_db_ready))
        {
        if(XTRUE == pIs_db_ready)  {	break; }
		else { X_NDS_OS_Time_Delay(500);}
	}

            strcpy(pcdbClient.client_name,"PCDB_RDB_TEST");
            pcdbClient.pCb_notify_search_stat = Pcdb_TestLiv_SearchStatusNotify;
            pcdbClient.pCb_notify_search_stop= NULL;
            pcdbClient.pCb_notify_update = NULL;
			pcdbClient.pCb_notify_db_status = Pcdb_Test_DBStatNotify;
            pcdbClient.max_sessions = 1;
            stat = PCDB_RegisterClient(&pcdbClient, &hRDB_PcdbTestClientHandle);
            if(X_OK != stat)
            {
                /*there is no client slot*/
                stat = XSTATUS_CLIENT_SESSIONS_FULL;
            }

    return stat;
}

PRVFUNC void PCDBTest_TestCaseMisc1()
{
	XDEBUG_DEFINE_FUNC(PCDBTest_TestCaseMisc1)
    XSTATUS stat = X_OK;
    XDEBUG_LOW_REPORT_0(0u, "Terminating PCDB Test");

	stat = PCDB_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, NULL, 0);
    CU_ASSERT(stat == X_OK);

	while(PCDB_INVALID_CLIENT_HANDLE == hRDB_PcdbTestClientHandle);
    XDEBUG_LOW_REPORT_0(0u, "End Terminating PCDB Test");
}

PRVFUNC void PCDBTest_TestCaseMisc2()
{
	XDEBUG_DEFINE_FUNC(PCDBTest_TestCaseMisc2)
    XSTATUS stat = X_OK;
    PCDB_PARAMETER_BAG_PARAMETER    livParam_bag[5];
    PCDB_SEARCH_PARAM      livSrchParam;
    
    XDEBUG_LOW_REPORT_0(0u, "Start Populating live DB Test");

	stat = PCDB_PopulateLiveDatabase();

    memset(&livSrchParam,0,sizeof(PCDB_SEARCH_PARAM));
    memset(livParam_bag,0,(5* sizeof(PCDB_PARAMETER_BAG_PARAMETER)));
    /*-------------------------------------------*/
    livSrchParam.pParam_bag = livParam_bag;

    livParam_bag[0].type = PCDB_PARAM_TYPE_PROGRAM_ID;
    livParam_bag[0].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    livParam_bag[0].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    livParam_bag[0].data.int_value = 21;

    livParam_bag[1].type = PCDB_PARAM_TYPE_BOOKING_TYPE;
    livParam_bag[1].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    livParam_bag[1].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    livParam_bag[1].data.int_value = PCDB_BOOK_TYPE_REMINDER;

    livParam_bag[2].type = PCDB_PARAM_TYPE_BASE_BOOKING_TYPE;
    livParam_bag[2].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    livParam_bag[2].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    livParam_bag[2].data.int_value = PCDB_BASE_BOOKING_TYPE_EPG;

    livParam_bag[3].type = PCDB_PARAM_TYPE_LOGICAL_CHANNEL;
    livParam_bag[3].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    livParam_bag[3].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    livParam_bag[3].data.int_value = 12;

    livParam_bag[4].type = PCDB_PARAM_TYPE_REMINDER_STATUS;
    livParam_bag[4].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    livParam_bag[4].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    livParam_bag[4].data.int_value = E_PCDB_REMINDER_STATUS_TO_REMIND;

    livSrchParam.num_of_params = 5;
    livSrchParam.max_results_req = 30;
    
    if(X_OK != PCDB_LivTest_Plugin_CreateSession())    {
        printf("search create sessions failed\n");
    }
    else  {
        if(X_OK != PCDB_LivTest_Plugin_StartSearch(&livSrchParam)) 
            printf("Start search failed\n"); 
        else printf("search triggerred \n");
    }
    X_NDS_OS_Time_Delay(3000);
/*-------------------------------------------*/

	CU_ASSERT(stat == X_OK);
	XDEBUG_LOW_REPORT_0(0u, "End Populating live DB Test");	
}

PRVFUNC void PCDBTest_TestCaseMisc3()
{
    XDEBUG_DEFINE_FUNC(PCDBTest_TestCaseMisc3)
    XSTATUS stat = X_OK;
    XDEBUG_LOW_REPORT_0(0u, "Start Create Live DataBase Test");

    stat = PCDB_EnterMode(SYSTEM_MODE_LIVE_AND_DB, E_XMODE_ACTION_RUN, NULL, 0);
    CU_ASSERT(stat == X_OK);

    while(PCDB_INVALID_CLIENT_HANDLE == hRDB_PcdbTestClientHandle);
    XDEBUG_LOW_REPORT_0(0u, "End Create Live DataBase Test");
}

PRVFUNC void PCDBTest_TestCaseMisc4()
{
	XDEBUG_DEFINE_FUNC(PCDBTest_TestCaseMisc4)
	XSTATUS stat = X_OK;		
	XDEBUG_LOW_REPORT_0(0u, "Start Enter PVR mode from Live mode Test");

	/*Population of PVR DB on XINIT call*/
	PCDB_PCAT_XCAT_SyncComplete_Notify(XTRUE);

	CU_ASSERT(stat == X_OK);
	XDEBUG_LOW_REPORT_0(0u, "End Enter PVR mode from Live mode Test");	
}
