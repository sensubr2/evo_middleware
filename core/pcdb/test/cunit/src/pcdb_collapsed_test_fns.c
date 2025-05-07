#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
//#include "pcdb_utils.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"

#define XCAT_NUMBER_ENTRIES 15

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
#define PCDB_MAX_TEST_CASES 10
#else
#define PCDB_MAX_TEST_CASES 7
#endif

XDEBUG_DEFINE_FILE("pcdb_collaspsed_test_fns.c", PCDB);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XCLIENT_notifyParams test_payload[XCAT_NUMBER_ENTRIES];
//extern XCLIENT_notifyParams test_paylod;
extern XCLIENT_ID pcdbClientID;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
extern XCATHANDLE   PCDB_CatalogHandle; 


PRVFUNC void PCDBTest_TestCaseCollapsed1(void);
PRVFUNC void PCDBTest_TestCaseCollapsed2(void);
PRVFUNC void PCDBTest_TestCaseCollapsed3(void);
PRVFUNC void PCDBTest_TestCaseCollapsed4(void);
PRVFUNC void PCDBTest_TestCaseCollapsed5(void);
PRVFUNC void PCDBTest_TestCaseCollapsed6(void);
PRVFUNC void PCDBTest_TestCaseCollapsed7(void);
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
PRVFUNC void PCDBTest_TestCaseStringGroup1(void);
PRVFUNC void PCDBTest_TestCaseStringGroup2(void);
PRVFUNC void PCDBTest_TestCaseStringGroup3(void);
#endif


CU_TestInfo Collapse_test_suite[] = {
    { " GRP_TC_1.group and DVR mixed sort order test", PCDBTest_TestCaseCollapsed1},
    { " GRP_TC_2.viewed and nonviewed child items in GROUP", PCDBTest_TestCaseCollapsed2},
    { " GRP_TC_3.GROUP Invalid_signup events test", PCDBTest_TestCaseCollapsed3},
    { " GRP_TC_4.Group_By_Series test", PCDBTest_TestCaseCollapsed4},
    { " GRP_TC_5.Group_By_Signup test", PCDBTest_TestCaseCollapsed5},
    { " SRT_TC_6.Sort_By_Expiration_Time test", PCDBTest_TestCaseCollapsed6},
    { " SRT_TC_7.Sort_By_Recorded_Duration test", PCDBTest_TestCaseCollapsed7},
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    { " GRP_SET_TC_1.Group set group test 1(Asc Time sort)", PCDBTest_TestCaseStringGroup1},
    { " GRP_SET_TC_2.Group set group test 2(Desc Time sort)", PCDBTest_TestCaseStringGroup2},
    { " GRP_SET_TC_2.Group set group expand (Desc Time sort)", PCDBTest_TestCaseStringGroup3},
#endif
	CU_TEST_INFO_NULL
};


CTLG_PARTIAL_ENTRY gXcatTestCollapsedStruct[XCAT_NUMBER_ENTRIES] = {
	{
	 "A",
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
     1234,
     3000,
     0,
     0,
     100,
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
     997,
     12345,
	 300,
	 1000,
	 12345
    },
    {
	 "B",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_RECORDING,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_EXPLICIT,
     0,
     1,
     0,
     0,
     0,
     0,  
     1234,
     3001,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     1,
     1,
     0,
     1,
     1,
     996,
     12345,
	 0,
	 900,
	 23456
	 },
     {
	 "C",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_TO_RECORD,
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
     1,
     1234,
     3002,
     0,
     0,
     300,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
     0,
     0,
     0,
     0,
     1,
     1,
     995,
     12345,
	 300,
	 800,
	 14245
    },
	{
	 "D",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3003,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     994,
     12345,
	 0,
	 700,
	 72123
    },
    {
	 "E",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_ENDING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_ALL,
     F_XBOOKING_TYPE_PUSH,
     0,  
     1,
     0,
     0,
     0,
     0,
     1234,
     3004,
     0,
     0,
     500,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
     0,  
     1,
     0,
     1,
     0,
     0,
     993,
     12345,
	 300,
	 600,
	 87541
    },
	{
	 "F",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3005,
     0,
     0,
     2250,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     992,
     12345,
	 200,
	 500,
	 62873
    },
	{
	 "G",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3006,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     991,
     12345,
	 0,
	 400,
	 54321
    },
	{
	 "H",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3007,
     0,
     0,
     1190,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     990,
     12345,
	 200,
	 300,
	 17273
    },
	{
	 "I",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3008,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     989,
     12345,
	 0,
	 200,
	 25254
    },
	{
	 "J",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3009,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     988,
     12345,
	 200,
	 100,
	 16723
    },
	{
	 "K",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3010,
     0,
     0,
     1150,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     987,
     12345,
	 0,
	 99,
	 16723
    },
	{
	 "L",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3011,
     0,
     0,
     1800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     986,
     12345,
	 200,
	 98,
	 16723
    },
	{
	 "M",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3012,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     985,
     12345,
	 0,
	 97,
	 16723
    },
	{
	 "N",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3013,
     0,
     0,
     1580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     984,
     12345,
	 200,
	 96,
	 16723
    },
	{
	 "O",
     "X-Men",
     E_XRECORD_BOOKING_STATUS_STARTING_RECORD,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
     0,
     0,
     E_XCONTENT_STATUS_PARTIAL,
     F_XBOOKING_TYPE_RECURRING,
     0,
     1,
     0,
     0,  
     0,
     1,
     1234,
     3014,
     0,
     0,
     1294901580,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
     XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     0,
     1,
     0,
     1,
     1,
     0,  
     0,
     983,
     12345,
	 0,
	 95,
	 16723
    }
};
XUCHAR group_strings[XCAT_NUMBER_ENTRIES][11] = {
    "GROUP_ID1",
    "",
    "GROUP_ID2",
    "",
    "GROUP_ID3",
    "GROUP_ID1",
    "",
    "GROUP_ID2",
    "",
    "",
    "GROUP_ID4",
    "GROUP_ID3",
    "",
    "GROUP_ID4",
    ""
};

/*XUCHAR group_strings[XCAT_NUMBER_ENTRIES][11] = {
        "GROUP_ID1",
        "GROUP_ID2",
        "GROUP_ID1",
        "GROUP_ID2",
        "GROUP_ID3",
        "GROUP_ID4",
        "GROUP_ID1",
        "GROUP_ID2",
        "GROUP_ID1",
        "GROUP_ID4",
        "GROUP_ID4",
        "GROUP_ID3",
        "GROUP_ID2",
        "GROUP_ID3",
        "GROUP_ID3",
};*/



void PCDB_Insert_Values(void)
{
	int test_case_id=0;

	for(test_case_id=0;test_case_id<XCAT_NUMBER_ENTRIES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestCollapsedStruct[test_case_id]));
	test_payload[test_case_id].reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
	test_payload[test_case_id].identifier = gXcatTestCollapsedStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &(test_payload[test_case_id]));
	}
	}
	X_NDS_OS_Time_Delay(1000);
}



PRVFUNC void PCDB_Delete_Values(void)
{
	int test_case_id=0;

	for(test_case_id=0;test_case_id<XCAT_NUMBER_ENTRIES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestCollapsedStruct[test_case_id].prog_id);
	test_payload[test_case_id].reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
	test_payload[test_case_id].identifier = gXcatTestCollapsedStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &(test_payload[test_case_id]));
	}
	}
    X_NDS_OS_Time_Delay(2000);
}


PUBFUNC XSTATUS PCDB_Test_start_Collapse(pcdb_test_case_struct* pTestCase)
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



PUBFUNC void PCDBTest_TestCaseCollapsed1(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed1")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed1");
	PCDB_Insert_Values();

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
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc(2*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_DO_COLLAPSE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,0);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed1 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");

}


PUBFUNC void PCDBTest_TestCaseCollapsed2(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed2")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed2");

	//PCDB_Insert_Values();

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
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc(2*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_DO_COLLAPSE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped)  {
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC2(&test_struct,1);
    }
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed2 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");

}

PUBFUNC void PCDBTest_TestCaseCollapsed3(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed3")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed3");

	//PCDB_Insert_Values();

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
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_DO_COLLAPSE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,2);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed3 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");

}

PUBFUNC void PCDBTest_TestCaseCollapsed4(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed4")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed4");

	//PCDB_Insert_Values();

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
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_GROUP_TYPE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = PCDB_GROUP_TYPE_SERIES_ID;

	//test_struct.pSearchParam->pParam_bag[2].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	//test_struct.pSearchParam->pParam_bag[2].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	//test_struct.pSearchParam->pParam_bag[2].type			 = PCDB_PARAM_TYPE_GROUP_NON_SIGNUPS;	
	//test_struct.pSearchParam->pParam_bag[2].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,3);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed4 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");

}

PUBFUNC void PCDBTest_TestCaseCollapsed5(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed5")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed5");

	//PCDB_Insert_Values();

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
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_GROUP_TYPE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = PCDB_GROUP_TYPE_SIGNUP_ID;

	//test_struct.pSearchParam->pParam_bag[2].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	//test_struct.pSearchParam->pParam_bag[2].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	//test_struct.pSearchParam->pParam_bag[2].type			 = PCDB_PARAM_TYPE_GROUP_NON_SIGNUPS;	
	//test_struct.pSearchParam->pParam_bag[2].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,4);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed5 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");

}

PUBFUNC void PCDBTest_TestCaseCollapsed6(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed6")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed6");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 5;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_DO_COLLAPSE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,5);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed6 success = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");

}

PUBFUNC void PCDBTest_TestCaseCollapsed7(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseCollapsed7")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseCollapsed7");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 8;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 2;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag[0].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[0].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[0].type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;		
	test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

	test_struct.pSearchParam->pParam_bag[1].lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag[1].mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag[1].type			 = PCDB_PARAM_TYPE_DO_COLLAPSE;	
	test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_Collapse(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
	// printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);


    if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,6);
	CU_ASSERT(test_struct.bIsTestSuccess);

	printf("PCDBTest_TestCaseCollapsed7 success = %u \n",test_struct.bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");

}
//#endif
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
PRVFUNC XSTATUS PCDB_Insert_Group_ID_Values(void) {
    XDATA      pData;
    XSTATUS     stat;
	int elem_id=0;
    
	PCDB_Insert_Values();

	for(elem_id=0;elem_id<XCAT_NUMBER_ENTRIES;elem_id++)
	{
	    pData.data = group_strings[elem_id];
        pData.length = strlen(group_strings[elem_id]);
        XCATALOG_SetPropData(
            PCDB_CatalogHandle,
            gXcatTestCollapsedStruct[elem_id].prog_handle,
            E_XCATALOG_PROP_GROUP_ID,&pData);
        
        if((XUCHAR)"" != group_strings[elem_id][0]) {
            SQLITE_XCATALOG_SIM_SetPropNumber(
                    gXcatTestCollapsedStruct[elem_id].prog_handle,
                    E_XCATALOG_PROP_GROUP_TYPE,
                    PCDB_GROUP_TYPE_PRESENTATION);      
		}
    	test_payload[elem_id].reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
    	test_payload[elem_id].identifier = 
                            gXcatTestCollapsedStruct[elem_id].prog_id;
    	test_payload[elem_id].result.unsigned_val = E_XCATALOG_PROP_GROUP_ID;
        if(NULL != (void*)pcdbClientID)                {
            pcdb_notify_Func(pcdbClientID, &(test_payload[elem_id]));
    	}
	}
    X_NDS_OS_Time_Delay(1000);

}

PRVFUNC void PCDBTest_TestCaseStringGroup1(void) {
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseStringGroup1")
    XSTATUS     stat;

    pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseStringGroup1");

    PCDB_Insert_Group_ID_Values();

    test_struct.pSearchParam    = NULL;
    test_struct.hPcdbSession    = PCDB_INVALID_SESSION_HANDLE;
    test_struct.bIsTestSuccess  = XFALSE;
    test_struct.bsearchComplete = XFALSE;
    test_struct.bsearchStopped  = XFALSE;
    test_struct.collapse_id     = 0;
    test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

    test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
    test_struct.pSearchParam->sort_criteria.num_sort_criterion      = 1;
    test_struct.pSearchParam->sort_criteria.criteria[0].field_type  = 2;
    test_struct.pSearchParam->sort_criteria.criteria[0].order_type  = 1;
    
    test_struct.pSearchParam->max_results_req   = 30;
    test_struct.pSearchParam->partial_threshold = 0;
    test_struct.pSearchParam->time_out_limit    = 0;
    test_struct.pSearchParam->num_of_params     = 3;
    test_struct.pSearchParam->resultLang        = 0;
    test_struct.pSearchParam->resultEncoding    = SYSTEMSTRING_ENCODING_UNDEF;
    test_struct.pSearchParam->is_Autorefresh    = XFALSE;
    test_struct.pSearchParam->is_RelSoreCalcEn  = XFALSE;
    test_struct.pSearchParam->is_unique_title   = XFALSE;

    test_struct.pSearchParam->pParam_bag                     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
    test_struct.pSearchParam->pParam_bag[0].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    test_struct.pSearchParam->pParam_bag[0].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[0].type             = PCDB_PARAM_TYPE_PARENTAL_RATING;     
    test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

    test_struct.pSearchParam->pParam_bag[1].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    test_struct.pSearchParam->pParam_bag[1].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;  
    test_struct.pSearchParam->pParam_bag[1].type             = PCDB_PARAM_TYPE_GROUP_SET_ID;
    test_struct.pSearchParam->pParam_bag[1].data.int_value   = 0;
/*    test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type = 
                                                               PCDB_STRING_TYPE_PLAIN_STRING;
    test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString = NULL;
    */

    test_struct.pSearchParam->pParam_bag[2].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    test_struct.pSearchParam->pParam_bag[2].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[2].type             = PCDB_PARAM_TYPE_GROUP_TYPE; 
    test_struct.pSearchParam->pParam_bag[2].data.int_value   = PCDB_GROUP_TYPE_PRESENTATION;

    //stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
    stat =  PCDB_Test_start_Collapse(&test_struct); 
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
    // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);

    if(XTRUE == test_struct.bsearchStopped) {
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,7);
    }
    CU_ASSERT(test_struct.bIsTestSuccess);

    printf("PCDBTest_TestCaseStringGroup1 success = %u \n",test_struct.bIsTestSuccess);
   // PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :PCDBTest_TestCaseStringGroup1");
}



PRVFUNC void PCDBTest_TestCaseStringGroup2(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseStringGroup2")
    XSTATUS     stat;

    pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseStringGroup1");

    test_struct.pSearchParam    = NULL;
    test_struct.hPcdbSession    = PCDB_INVALID_SESSION_HANDLE;
    test_struct.bIsTestSuccess  = XFALSE;
    test_struct.bsearchComplete = XFALSE;
    test_struct.bsearchStopped  = XFALSE;
    test_struct.collapse_id     = 0;
    test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

    test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
    test_struct.pSearchParam->sort_criteria.num_sort_criterion      = 1;
    test_struct.pSearchParam->sort_criteria.criteria[0].field_type  = 2;
    test_struct.pSearchParam->sort_criteria.criteria[0].order_type  = 2;
    
    test_struct.pSearchParam->max_results_req   = 30;
    test_struct.pSearchParam->partial_threshold = 0;
    test_struct.pSearchParam->time_out_limit    = 0;
    test_struct.pSearchParam->num_of_params     = 3;
    test_struct.pSearchParam->resultLang        = 0;
    test_struct.pSearchParam->resultEncoding    = SYSTEMSTRING_ENCODING_UNDEF;
    test_struct.pSearchParam->is_Autorefresh    = XFALSE;
    test_struct.pSearchParam->is_RelSoreCalcEn  = XFALSE;
    test_struct.pSearchParam->is_unique_title   = XFALSE;

    test_struct.pSearchParam->pParam_bag                     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
    test_struct.pSearchParam->pParam_bag[0].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    test_struct.pSearchParam->pParam_bag[0].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[0].type             = PCDB_PARAM_TYPE_PARENTAL_RATING;     
    test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

    test_struct.pSearchParam->pParam_bag[1].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    test_struct.pSearchParam->pParam_bag[1].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;  
    test_struct.pSearchParam->pParam_bag[1].type             = PCDB_PARAM_TYPE_GROUP_SET_ID;
    test_struct.pSearchParam->pParam_bag[1].data.int_value   = 0;
/*    test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type = 
                                                               PCDB_STRING_TYPE_PLAIN_STRING;
    test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString = NULL;
*/    
    test_struct.pSearchParam->pParam_bag[2].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    test_struct.pSearchParam->pParam_bag[2].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[2].type             = PCDB_PARAM_TYPE_GROUP_TYPE; 
    test_struct.pSearchParam->pParam_bag[2].data.int_value   = PCDB_GROUP_TYPE_PRESENTATION;

    //stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
    stat =  PCDB_Test_start_Collapse(&test_struct); 
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
    // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);

    if(XTRUE == test_struct.bsearchStopped) {
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,8);
    }
    CU_ASSERT(test_struct.bIsTestSuccess);

    printf("PCDBTest_TestCaseStringGroup2 success = %u \n",test_struct.bIsTestSuccess);
    //PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :PCDBTest_TestCaseStringGroup2");
}
PRVFUNC void PCDBTest_TestCaseStringGroup3(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseStringGroup3")
    XSTATUS     stat;

    pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseStringGroup3");

    test_struct.pSearchParam    = NULL;
    test_struct.hPcdbSession    = PCDB_INVALID_SESSION_HANDLE;
    test_struct.bIsTestSuccess  = XFALSE;
    test_struct.bsearchComplete = XFALSE;
    test_struct.bsearchStopped  = XFALSE;
    test_struct.collapse_id     = 0;
    test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

    test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
    test_struct.pSearchParam->sort_criteria.num_sort_criterion      = 1;
    test_struct.pSearchParam->sort_criteria.criteria[0].field_type  = 2;
    test_struct.pSearchParam->sort_criteria.criteria[0].order_type  = 2;
    
    test_struct.pSearchParam->max_results_req   = 30;
    test_struct.pSearchParam->partial_threshold = 0;
    test_struct.pSearchParam->time_out_limit    = 0;
    test_struct.pSearchParam->num_of_params     = 2;
    test_struct.pSearchParam->resultLang        = 0;
    test_struct.pSearchParam->resultEncoding    = SYSTEMSTRING_ENCODING_UNDEF;
    test_struct.pSearchParam->is_Autorefresh    = XFALSE;
    test_struct.pSearchParam->is_RelSoreCalcEn  = XFALSE;
    test_struct.pSearchParam->is_unique_title   = XFALSE;

    test_struct.pSearchParam->pParam_bag                     = PCDB_Malloc((test_struct.pSearchParam->num_of_params)*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
    test_struct.pSearchParam->pParam_bag[0].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    test_struct.pSearchParam->pParam_bag[0].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[0].type             = PCDB_PARAM_TYPE_PARENTAL_RATING;     
    test_struct.pSearchParam->pParam_bag[0].data.int_value   = 0;

    test_struct.pSearchParam->pParam_bag[1].lOperator        = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    test_struct.pSearchParam->pParam_bag[1].mOperator        = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;  
    test_struct.pSearchParam->pParam_bag[1].type             = PCDB_PARAM_TYPE_GROUP_SET_ID;
    test_struct.pSearchParam->pParam_bag[1].data.int_value   = 1;
/*    test_struct.pSearchParam->pParam_bag[1].data.string_data.string_type = 
                                                               PCDB_STRING_TYPE_PLAIN_STRING;
//    test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString = NULL;
    
    test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString = 
                                                                    PCDB_Malloc(10);
    strcpy(test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.pString,
            group_strings[0]);    
    test_struct.pSearchParam->pParam_bag[1].data.string_data.string.plain_string.string_len = 10;
    */
    
    //stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
    stat =  PCDB_Test_start_Collapse(&test_struct); 
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);
    // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);

    if(XTRUE == test_struct.bsearchStopped) {
        stat = PCDB_Test_Plugin_RetrieveResults_Collapsed_TC1(&test_struct,9);
    }
    CU_ASSERT(test_struct.bIsTestSuccess);

    printf("PCDBTest_TestCaseStringGroup3 success = %u \n",test_struct.bIsTestSuccess);
    //PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :PCDBTest_TestCaseStringGroup3");
}

#endif
