#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
#include "pcdb_utils.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"

#define AGG_PLANNER_MAX_TEST_CASES 1

XDEBUG_DEFINE_FILE("pcdb_agg_planner_testfns.c", PCDB);

PCDB_CLIENT_HANDLE hOfflineCache_clientHandle = PCDB_INVALID_CLIENT_HANDLE;

XCLIENT_notifyParams test_payload[AGG_PLANNER_MAX_TEST_CASES];
extern XCLIENT_ID pcdbClientID;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
extern XCATHANDLE   PCDB_CatalogHandle; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PCDBTest_TestCaseOfflineCache1(void);


CU_TestInfo PCDB_Offline_Cache_Test_info[] = {
    { " [0.1] PCDB_OFFLINE_CACHE_TEST Case: 1", PCDBTest_TestCaseOfflineCache1},
	CU_TEST_INFO_NULL
};

CTLG_PARTIAL_ENTRY gOfflineCacheTestStruct[AGG_PLANNER_MAX_TEST_CASES] = {
	{"X-Men",
        "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
    E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
        0,
        0,
        0,
        0,
    1230,
     1111,
	 1100,
     0,
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
     0,
     1,
     1,
     1,
     1,
     1,
    1000,
        12345,
		0,
		400
    },

     
};

PUBFUNC XSTATUS PCDB_Test_start_offline_cache(pcdb_test_case_struct* pTestCase)
{
    XMSG                PCDB_TestMsg;
    XSTATUS             status = X_OK;
    
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)pTestCase;
    pTestCase->bsearchComplete = XFALSE;

    status = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));
    return status;
}

PUBFUNC void PCDBTest_TestCaseOfflineCache1(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseOfflineCache1")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;
	XUCHAR tmpstring[64];
	PCDB_STRING_DATA pStr = {0};
	XPROGRAM_ID program_id = 0;
	XULONG numElems = 1;
	XSHORT chNumber = 0;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseOfflineCache1");

	/* insert a record */
    test_payload[0].reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&gOfflineCacheTestStruct[0]);
    test_payload[0].identifier = gOfflineCacheTestStruct[0].prog_id; /*prog id is 1111*/
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_payload);
    }

    gpcdbTestStruct[0].bsearchComplete = XFALSE;

	stat = PCDB_CreateSession (hOfflineCache_clientHandle, 
                                 &(test_struct.hPcdbSession));

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;
	test_struct.pSearchParam->is_OfflineCacheEn = XTRUE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc(sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PROGRAM_ID;	
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 1111;


	PCDB_Test_start_offline_cache(&test_struct);
	
	/*wait for search to be completed*/
	while(XFALSE == test_struct.bsearchComplete);

	SQLITE_XCATALOG_SIM_RemoveEntry(gOfflineCacheTestStruct[0].prog_id);
	test_payload[0].reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	test_payload[0].identifier = gOfflineCacheTestStruct[0].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &(test_payload[0]));
	}

	stat = PCDB_GetResultProgramIds(test_struct.hPcdbSession, 0, 
                        &numElems, &program_id, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);	
	
	stat = PCDB_StartRetriveResultForProgId(test_struct.hPcdbSession,program_id,PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

	if(stat == X_OK)
	{
		pStr.string_type = PCDB_STRING_TYPE_PLAIN_STRING ;
        pStr.string.plain_string.string_len = 64;
        pStr.string.plain_string.pString = tmpstring;

		stat = PCDB_GetPropString(test_struct.hPcdbSession,program_id,E_PCDB_PROP_CHANNEL_NAME,&pStr);
		printf("Channel Name = %s\n", pStr.string.plain_string.pString);
		stat = PCDB_GetPropShort(test_struct.hPcdbSession,program_id,E_PCDB_PROP_LOGICAL_CHANNEL,&chNumber);
		printf("Channel Number = %d\n", chNumber);
	}


    CU_ASSERT(stat == X_OK);

	PCDB_Test_Plugin_CloseSearch(&test_struct);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");
}
