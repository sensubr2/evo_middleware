/*#include "pcdb_test.h"

#include "PcdbTestCommon.h"
#include "pcdbxcatalogconfig.h"
#include "Pcdb.h"
#include "pcdbif.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "pcdb_extif.h"
#include "Xdebug_ng.h"
*/
#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
//#include "pcdb_utils.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "xdebug_ng.h"
#include "PcdbTestCommon.h"

#define XCAT_MAX_TEST_CASES 10

XDEBUG_DEFINE_FILE("Pcdb_Unit_sort_testFns.c", PCDB);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PCDBTest_TestCaseSort1(void);
PRVFUNC void PCDBTest_TestCaseSort2(void);
PRVFUNC void PCDBTest_TestCaseSort3(void);
PRVFUNC void PCDBTest_TestCaseSort4(void);
PRVFUNC void PCDBTest_TestCaseSort5(void);
PRVFUNC void PCDBTest_TestCaseSort6(void);
PRVFUNC void PCDBTest_TestCaseSort7(void);
PRVFUNC void PCDBTest_TestCaseSort8(void);
PRVFUNC void PCDBTest_TestCaseSort9(void);
PUBFUNC void PCDBTest_TestCaseSort10(void);
PUBFUNC XSTATUS PCDB_Test_Plugin_CreateParamBags(pcdb_test_case_struct* pTestCase);


extern XCLIENT_ID pcdbClientID;
extern XCATHANDLE   PCDB_CatalogHandle;  
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
extern XCLIENT_notifyParams test_paylod;


CU_TestInfo PCDB_Sort_Test_info[] = {
    { " [0.1] PCDBSORT_TEST Case: 1", PCDBTest_TestCaseSort1},
	{ " [0.2] PCDBSORT_TEST Case: 2", PCDBTest_TestCaseSort2},
	{ " [0.3] PCDBSORT_TEST Case: 3", PCDBTest_TestCaseSort3},
	{ " [0.4] PCDBSORT_TEST Case: 4", PCDBTest_TestCaseSort4},
	{ " [0.5] PCDBSORT_TEST Case: 5", PCDBTest_TestCaseSort5},
	{ " [0.6] PCDBSORT_TEST Case: 6", PCDBTest_TestCaseSort6},
	{ " [0.7] PCDBSORT_TEST Case: 7", PCDBTest_TestCaseSort7},
	{ " [0.8] PCDBSORT_TEST Case: 8", PCDBTest_TestCaseSort8},
	{ " [0.9] PCDBSORT_TEST Case: 9", PCDBTest_TestCaseSort9},
	{ " [0.10] PCDBSORT_TEST Case: 10", PCDBTest_TestCaseSort10},
	CU_TEST_INFO_NULL
};

XULONG SORT_RESULT_PROGRAMIDS[XCAT_MAX_TEST_CASES][10] = {
	{ 1235 , 1234 , 1238 , 1239 , 1237 , 1236 , 1233 , 1231 , 1230 , 1232 } ,
	{ 1235 , 1234 , 1238 , 1239 , 1237 , 1236 , 1233 , 1231 , 1232 , 1230 } ,
	{ 1235 , 1234 , 1238 , 1239 , 1237 , 1236 , 1233 , 1232 , 1230 , 1231 } ,
	{ 1235 , 1234 , 1238 , 1239 , 1237 , 1236 , 1233 , 1230 , 1231 , 1232 } ,
	{ 1237 , 1233 , 1239 , 1231 , 1235 , 1234 , 1238 , 1236 , 1230 , 1232 } ,
	{ 1233 , 1237 , 1231 , 1239 , 1232 , 1234 , 1235 , 1236 , 1230 , 1238 } ,
	{ 1233 , 1237 , 1231 , 1239 , 1234 , 1235 , 1236 , 1232 , 1230 , 1238 } ,
	{ 1233 , 1237 , 1231 , 1239 , 1230 , 1232 , 1234 , 1235 , 1236 , 1238 } ,
	{ 1239 , 1237 , 1233 , 1231 , 1232 , 1235 , 1234 , 1236 , 1238 , 1230 } ,
	{ 1233 , 1237 , 1231 , 1239 , 1232 , 1234 , 1235 , 1236 , 1230 , 1238 }
};

CTLG_PARTIAL_ENTRY gXcatTestSortStruct[XCAT_MAX_TEST_CASES] = {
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
     1234,
    1230,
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

     {"X-Men",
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
    1231,
        100,
        0,
     1295011800,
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
    1010,
        12345,
		0,
		500
    },

     {"X-Men",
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
    1232,
        109,
     0,
     1295011879,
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
    1005,
        12345,
		0,
		300
    },

     {"The Shawshank Redemption",
     "The Shawshank Redemption",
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
    1233,
        100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
     1,
        0,  
        0,
    1002,
        12345,
		0,
		200
    },

     {"Goodfellas",
     "Goodfellas",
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
    1234,
        200,
        0,
     1295011879,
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
    1900,
        12345,
		0,
		100
    },

     {"3 Idiots",
     "3 Idiots",
    E_XRECORD_BOOKING_STATUS_ENDED,
     E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
     0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
    F_XBOOKING_TYPE_SERIES,
        0,
     1,
        0,
        0,  
        0,
        0,
     1234,
    1235,
        200,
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
        0,  
     1,
     1,
    1801,
        12345,
		0,
		100
    },

     {"Shutter Island",
     "Shutter Island",
     E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
        0,
        0,
    1,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    1236,
        200,
        0,
        1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
     1,
     1,
     1,
        0,  
        0,
        1,
    1907,
        12345,
		0,
		100
    },

     {"Roman Holiday",
     "Roman Holiday",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
        0,
    E_XCONTENT_STATUS_PARTIAL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
     0,
     0,
     1234,
    1237,
     100,
        0,
     1295011700,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_SD,
     1,
        0,
        0,
     1,
        0,
        0,
        0,
    1056,
        12345,
		0,
		200
    },

     {"In the Name of the Father",
     "In the Name of the Father",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
     E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
        0,
        0,
    1,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    1238,
        1100,
        0,  
     1295011879,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
        0,
        1,
     1,
     1,
     1,
     1,
     0,
    1180,
        12345,
		0,
		400
    },

     {"Ratatouille",
     "Ratatouille",
    E_XRECORD_BOOKING_STATUS_ILLEGAL,
    E_XDOWNLOAD_BOOKING_STATUS_ENDED,
     E_XREMINDER_BOOKING_STATUS_ILLEGAL,
     0,
    1,
        0,
        0,
     E_XCONTENT_STATUS_ALL,
        F_XBOOKING_TYPE_EXPLICIT,
        0,  
    0,
    1,
     1,
        0,
        0,
     1234,
    1239,
        100,
        0,
     1295011800,
     60000,
     ((1 << PCDB_XCAT_GENRE_SHIFT) | (2)),
     0,
    XSTREAM_DEFINITION_TYPE_VIDEO_HD,
     1,
        0,
        0,
        0,
     1,
        0,
     1,
    1523,
        12345,
		0,
		500
    },


};

#if 0
pcdb_test_case_struct gpcdbTestStruct[XCAT_MAX_TEST_CASES] = {
	 NULL, PCDB_INVALID_SESSION_HANDLE, PCDB_SEARCH_STATUS_UNDEF,
        0,  XFALSE,  XFALSE,  XFALSE,
        {
            "X-Men",
            0,
            0,
            1000,
            0,
            0,
            0,
            0,
            0,
            1,
            0,
            (PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE),
			2,
			1,
			1,
			2,
			2,
            SEARCH_NUM_FIELD_PARENTAL_RATING}
    };


#endif

PRVFUNC void PCDB_Insert_Values(void)
{
	int test_case_id=0;
	test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;

	for(test_case_id=0;test_case_id<XCAT_MAX_TEST_CASES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
                                &(gXcatTestSortStruct[test_case_id]));
    test_paylod.identifier = gXcatTestSortStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
	}
	X_NDS_OS_Time_Delay(2000);
	}
    
}


PRVFUNC void PCDB_Delete_Values(void)
{
	int test_case_id=0;
	test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;

	for(test_case_id=0;test_case_id<XCAT_MAX_TEST_CASES;test_case_id++)
	{
    SQLITE_XCATALOG_SIM_RemoveEntry(gXcatTestSortStruct[test_case_id].prog_id);
    test_paylod.identifier = gXcatTestSortStruct[test_case_id].prog_id;
    if(NULL != (void*)pcdbClientID)                {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
	}
	}
    X_NDS_OS_Time_Delay(2000);
}


PUBFUNC XSTATUS PCDB_Test_start_sort(pcdb_test_case_struct* pTestCase)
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



/* Test Case 1 : Sort based on PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC and PCDB_RESULT_SORT_FIELD_START_TIME ASC */

PUBFUNC void PCDBTest_TestCaseSort1(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort1")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort1");

	PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,0);

    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
    //PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");

}

/* Test Case 2 : Sort based on PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC and PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER ASC */

PUBFUNC void PCDBTest_TestCaseSort2(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort2")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort2");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 4;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,1);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");

}

/* Test Case 3 : Sort based on PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC and PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME ASC */

PUBFUNC void PCDBTest_TestCaseSort3(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort3")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort3");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 5;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,2);
   CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");

}

/* Test Case 4 : Sort based on PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC and PCDB_RESULT_SORT_FIELD_EVENT_GROUP ASC */

PUBFUNC void PCDBTest_TestCaseSort4(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort4")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort4");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 6;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,3);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");

}



/* Test Case 5 : Sort based on PCDB_RESULT_SORT_FIELD_START_TIME ASC and PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC */

PUBFUNC void PCDBTest_TestCaseSort5(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort5")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort5");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,4);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");

}


/* Test Case 6 : Sort based on PCDB_RESULT_SORT_FIELD_START_TIME ASC and PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER ASC */

PUBFUNC void PCDBTest_TestCaseSort6(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort6")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort6");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 4;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,5);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");

}

/* Test Case 7 : Sort based on PCDB_RESULT_SORT_FIELD_START_TIME ASC and PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME ASC */

PUBFUNC void PCDBTest_TestCaseSort7(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort7")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort7");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 5;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,6);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");

}


/* Test Case 8 : Sort based on PCDB_RESULT_SORT_FIELD_START_TIME ASC and PCDB_RESULT_SORT_FIELD_EVENT_GROUP ASC */

PUBFUNC void PCDBTest_TestCaseSort8(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort8")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort8");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 6;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,7);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");

}


/* Test Case 9 : Sort based on PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER ASC and PCDB_RESULT_SORT_FIELD_RESULT_NAME ASC */

PUBFUNC void PCDBTest_TestCaseSort9(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort9")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort9");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 4;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,8);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	//PCDB_Delete_Values();
	PCDB_Test_Plugin_CloseSearch(&test_struct);
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");

}


/* Test Case 10 : Sort based on PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER ASC and PCDB_RESULT_SORT_FIELD_START_TIME ASC */

PUBFUNC void PCDBTest_TestCaseSort10(void)	
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCaseSort10")
    XSTATUS stat;
	pcdb_test_case_struct test_struct;

    XDEBUG_LOW_REPORT_0(0u, "Start :PCDBTest_TestCaseSort10");

	//PCDB_Insert_Values();

	test_struct.pSearchParam	= NULL;
	test_struct.hPcdbSession	= PCDB_INVALID_SESSION_HANDLE;
	test_struct.bIsTestSuccess	= XFALSE;
	test_struct.bsearchComplete = XFALSE;
	test_struct.bsearchStopped  = XFALSE;
	test_struct.collapse_id		= 0;
	test_struct.Start_ClBk_Stat = PCDB_SEARCH_STATUS_UNDEF;

	test_struct.pSearchParam =  PCDB_Malloc(1 *sizeof(PCDB_SEARCH_PARAM));
	test_struct.pSearchParam->sort_criteria.num_sort_criterion		= 2;
	test_struct.pSearchParam->sort_criteria.criteria[0].field_type	= 4;
	test_struct.pSearchParam->sort_criteria.criteria[0].order_type	= 1;
	test_struct.pSearchParam->sort_criteria.criteria[1].field_type	= 2;
	test_struct.pSearchParam->sort_criteria.criteria[1].order_type	= 1;
	
	test_struct.pSearchParam->max_results_req	= 30;
	test_struct.pSearchParam->partial_threshold	= 0;
	test_struct.pSearchParam->time_out_limit	= 0;
	test_struct.pSearchParam->num_of_params		= 1;
	test_struct.pSearchParam->resultLang		= 0;
	test_struct.pSearchParam->resultEncoding	= SYSTEMSTRING_ENCODING_UNDEF;
	test_struct.pSearchParam->is_Autorefresh	= XFALSE;
	test_struct.pSearchParam->is_RelSoreCalcEn	= XFALSE;
	test_struct.pSearchParam->is_unique_title	= XFALSE;

	test_struct.pSearchParam->pParam_bag				 = PCDB_Malloc(1*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
	test_struct.pSearchParam->pParam_bag->lOperator		 = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
	test_struct.pSearchParam->pParam_bag->mOperator		 = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;	
	test_struct.pSearchParam->pParam_bag->type			 = PCDB_PARAM_TYPE_PARENTAL_RATING;	
	test_struct.pSearchParam->pParam_bag->data.int_value = 0;

	//stat = PCDB_Test_Plugin_CreateParamBags(&(gpcdbTestStruct[0]));
    //stat = PCDB_Test_start_sort(&(gpcdbTestStruct[0]));
	stat =  PCDB_Test_start_sort(&test_struct);	
//    CU_ASSERT(stat == XSTATUS_OK);

    /*wait till the test case is complete*/
    while(XFALSE == test_struct.bsearchComplete);

	if(XTRUE == test_struct.bsearchStopped) 
        stat = PCDB_Test_Plugin_RetrieveResults_Sort(&test_struct,9);
    CU_ASSERT(test_struct.bIsTestSuccess);
   // printf("gpcdbTestStruct[0].bIsTestSuccess = %u \n",gpcdbTestStruct[0].bIsTestSuccess);
	printf("test_struct.bIsTestSuccess = %u \n",test_struct.bIsTestSuccess);
	PCDB_Test_Plugin_CloseSearch(&test_struct);
	PCDB_Delete_Values();
    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 10");

}