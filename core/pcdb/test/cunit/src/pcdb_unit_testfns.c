#include "Xdebug_ng.h"
#include "PcdbTestCommon.h"
#include "pcdbxcatalogconfig.h"
#include "Pcdb.h"
#include "pcdbif.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "pcdb_test.h"

XDEBUG_DEFINE_FILE("Pcdb_Unit_testFns.c", PCDB);

extern XCLIENT_ID pcdbClientID;
extern XCATHANDLE   PCDB_CatalogHandle;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
extern XCLIENT_notifyParams test_paylod;
extern PUBFUNC XSTATUS PCDB_Test_Plugin_CreateParamBags(pcdb_test_case_struct* pTestCase);
extern XSTATUS PCDB_Test_Plugin_RetrieveResults(pcdb_test_case_struct* pTestCase, XULONG Test_Case_ID);
extern XSTATUS PCDB_Test_Plugin_ExpandResults(pcdb_test_case_struct* pTestCase);
extern XSTATUS PCDB_Test_Plugin_CloseSearch(pcdb_test_case_struct* pTestCase);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PCDBTest_TestCase1(void);
PRVFUNC void PCDBTest_TestCase2(void);
PRVFUNC void PCDBTest_TestCase3(void);
PRVFUNC void PCDBTest_TestCase4(void);
PRVFUNC void PCDBTest_TestCase5(void);
PRVFUNC void PCDBTest_TestCase6(void);
PRVFUNC void PCDBTest_TestCase7(void);
PRVFUNC void PCDBTest_TestCase8(void);
PRVFUNC void PCDBTest_TestCase9(void);
PRVFUNC void PCDBTest_TestCase10(void);
PRVFUNC void PCDBTest_TestCase11(void);
PRVFUNC void PCDBTest_TestCase12(void);
PRVFUNC void PCDBTest_TestCase13(void);
PRVFUNC void PCDBTest_TestCase14(void);
PRVFUNC void PCDBTest_TestCase15(void);
PRVFUNC void PCDBTest_TestCase16(void);
PRVFUNC void PCDBTest_TestCase17(void);
PRVFUNC void PCDBTest_TestCase18(void);
PRVFUNC void PCDBTest_TestCase19(void);
PRVFUNC void PCDBTest_TestCase20(void);
PRVFUNC void PCDBTest_TestCase21(void);
PRVFUNC void PCDBTest_TestCase22(void);
PRVFUNC void PCDBTest_TestCase23(void);
PRVFUNC void PCDBTest_TestCase24(void);
PRVFUNC void PCDBTest_TestCase25(void);
PRVFUNC void PCDBTest_TestCase26(void);
PRVFUNC void PCDBTest_TestCase27(void);
PRVFUNC void PCDBTest_TestCase28(void);
PRVFUNC void PCDBTest_TestCase29(void);
PRVFUNC void PCDBTest_TestCase30(void);
PRVFUNC void PCDBTest_TestCase31(void);
PRVFUNC void PCDBTest_TestCase32(void);
PRVFUNC void PCDBTest_TestCase33(void);
PRVFUNC void PCDBTest_TestCase34(void);
PRVFUNC void PCDBTest_TestCase35(void);
PRVFUNC void PCDBTest_TestCase36(void);
PRVFUNC void PCDBTest_TestCase37(void);
PRVFUNC void PCDBTest_TestCase38(void);
PRVFUNC void PCDBTest_TestCase39(void);
PRVFUNC void PCDBTest_TestCase40(void);
PRVFUNC void PCDBTest_TestCase41(void);
PRVFUNC void PCDBTest_TestCase42(void);
PRVFUNC void PCDBTest_TestCase43(void);
PRVFUNC void PCDBTest_TestCase44(void);
PRVFUNC void PCDBTest_TestCase45(void);
PRVFUNC void PCDBTest_TestCase46(void);
PRVFUNC void PCDBTest_TestCase47(void);
PRVFUNC void PCDBTest_TestCase48(void);
PRVFUNC void PCDBTest_TestCase49(void);
PRVFUNC void PCDBTest_TestCase50(void);
PRVFUNC void PCDBTest_TestCase51(void);
PRVFUNC void PCDBTest_TestCase52(void);
PRVFUNC void PCDBTest_TestCase53(void);
PRVFUNC void PCDBTest_TestCase54(void);
PRVFUNC void PCDBTest_TestCase55(void);
PRVFUNC void PCDBTest_TestCase56(void);
PRVFUNC void PCDBTest_TestCase57(void);
PRVFUNC void PCDBTest_TestCase58(void);
PRVFUNC void PCDBTest_TestCase59(void);
PRVFUNC void PCDBTest_TestCase60(void);
PRVFUNC void PCDBTest_TestCase61(void);
PRVFUNC void PCDBTest_TestCase62(void);
PRVFUNC void PCDBTest_TestCase63(void);

CU_TestInfo Pcdb_Comp_Test_Suite[] = {
    { " [0.1] PCDB_TEST Case: 1", PCDBTest_TestCase1},
    { " [0.2] PCDB_TEST Case: 2", PCDBTest_TestCase2},
    { " [0.3] PCDB_TEST Case: 3", PCDBTest_TestCase3},
    { " [0.4] PCDB_TEST Case: 4", PCDBTest_TestCase4},
    { " [0.5] PCDB_TEST Case: 5", PCDBTest_TestCase5},
    { " [0.6] PCDB_TEST Case: 6", PCDBTest_TestCase6},
    { " [0.7] PCDB_TEST Case: 7", PCDBTest_TestCase7},
    { " [0.8] PCDB_TEST Case: 8", PCDBTest_TestCase8},
    { " [0.9] PCDB_TEST Case: 9", PCDBTest_TestCase9},
    { " [0.10] PCDB_TEST Case: 10", PCDBTest_TestCase10},
    { " [0.11] PCDB_TEST Case: 11", PCDBTest_TestCase11},
    { " [0.12] PCDB_TEST Case: 12", PCDBTest_TestCase12},
    { " [0.13] PCDB_TEST Case: 13", PCDBTest_TestCase13},
    { " [0.14] PCDB_TEST Case: 14", PCDBTest_TestCase14},
    { " [0.15] PCDB_TEST Case: 15", PCDBTest_TestCase15},
    { " [0.16] PCDB_TEST Case: 16", PCDBTest_TestCase16},
    { " [0.17] PCDB_TEST Case: 17", PCDBTest_TestCase17},
    { " [0.18] PCDB_TEST Case: 18", PCDBTest_TestCase18},
    { " [0.19] PCDB_TEST Case: 19", PCDBTest_TestCase19},
    { " [0.20] PCDB_TEST Case: 20", PCDBTest_TestCase20},
    { " [0.21] PCDB_TEST Case: 21", PCDBTest_TestCase21},
    { " [0.22] PCDB_TEST Case: 22", PCDBTest_TestCase22},
    { " [0.23] PCDB_TEST Case: 23", PCDBTest_TestCase23},
    { " [0.24] PCDB_TEST Case: 24", PCDBTest_TestCase24},
    { " [0.25] PCDB_TEST Case: 25", PCDBTest_TestCase25},
    { " [0.26] PCDB_TEST Case: 26", PCDBTest_TestCase26},
    { " [0.27] PCDB_TEST Case: 27", PCDBTest_TestCase27},
    { " [0.28] PCDB_TEST Case: 28", PCDBTest_TestCase28},
    { " [0.29] PCDB_TEST Case: 29", PCDBTest_TestCase29},
    { " [0.30] PCDB_TEST Case: 30", PCDBTest_TestCase30},
    { " [0.31] PCDB_TEST Case: 31", PCDBTest_TestCase31},
    { " [0.32] PCDB_TEST Case: 32", PCDBTest_TestCase32},
    { " [0.33] PCDB_TEST Case: 33", PCDBTest_TestCase33},
    { " [0.34] PCDB_TEST Case: 34", PCDBTest_TestCase34},
    { " [0.35] PCDB_TEST Case: 35", PCDBTest_TestCase35},
    { " [0.36] PCDB_TEST Case: 36", PCDBTest_TestCase36},
    { " [0.37] PCDB_TEST Case: 37", PCDBTest_TestCase37},
    { " [0.38] PCDB_TEST Case: 38", PCDBTest_TestCase38},
    { " [0.39] PCDB_TEST Case: 39", PCDBTest_TestCase39},
    { " [0.40] PCDB_TEST Case: 40", PCDBTest_TestCase40},
    { " [0.41] PCDB_TEST Case: 41", PCDBTest_TestCase41},
    { " [0.42] PCDB_TEST Case: 42", PCDBTest_TestCase42},
    { " [0.43] PCDB_TEST Case: 43", PCDBTest_TestCase43},
    { " [0.44] PCDB_TEST Case: 44", PCDBTest_TestCase44},
    { " [0.45] PCDB_TEST Case: 45", PCDBTest_TestCase45},
    { " [0.46] PCDB_TEST Case: 46", PCDBTest_TestCase46},
    { " [0.47] PCDB_TEST Case: 47", PCDBTest_TestCase47},
    { " [0.48] PCDB_TEST Case: 48", PCDBTest_TestCase48},
    { " [0.49] PCDB_TEST Case: 49", PCDBTest_TestCase49},
    { " [0.50] PCDB_TEST Case: 50", PCDBTest_TestCase50},
    { " [0.51] PCDB_TEST Case: 51", PCDBTest_TestCase51},
    { " [0.52] PCDB_TEST Case: 52", PCDBTest_TestCase52},
    { " [0.53] PCDB_TEST Case: 53", PCDBTest_TestCase53},
    { " [0.54] PCDB_TEST Case: 54", PCDBTest_TestCase54},
    { " [0.55] PCDB_TEST Case: 55", PCDBTest_TestCase55},
    { " [0.56] PCDB_TEST Case: 56", PCDBTest_TestCase56},
    { " [0.57] PCDB_TEST Case: 57", PCDBTest_TestCase57},
    { " [0.58] PCDB_TEST Case: 58", PCDBTest_TestCase58},
    { " [0.59] PCDB_TEST Case: 59", PCDBTest_TestCase59},
    { " [0.60] PCDB_TEST Case: 60", PCDBTest_TestCase60},
    { " [0.61] PCDB_TEST Case: 61", PCDBTest_TestCase61},
    { " [0.62] PCDB_TEST Case: 62", PCDBTest_TestCase62},
    { " [0.63] PCDB_TEST Case: 63", PCDBTest_TestCase63},
	CU_TEST_INFO_NULL
};

/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase1(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase1")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 1");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[0]));
    test_paylod.identifier = gXcatTestStruct[0].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	X_NDS_OS_Time_Delay(500);
    gpcdbTestStruct[0].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[0]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[0]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[0].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[0].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[0],0);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[0]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[0].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[0].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[0].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[0]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[0].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[0].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[0].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 1");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase2(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase2")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 2");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[1]));
    test_paylod.identifier = gXcatTestStruct[1].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[1].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[1]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[1]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[1].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[1].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[1],1);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[1]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[1].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[1].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[1].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[1]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[1].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[1].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[1].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 2");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase3(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase3")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 3");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[2]));
    test_paylod.identifier = gXcatTestStruct[2].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[2].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[2]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[2]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[2].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[2].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[2],2);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[2]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[2].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[2].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[2].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[2]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[2].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[2].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[2].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 3");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase4(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase4")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 4");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[3]));
    test_paylod.identifier = gXcatTestStruct[3].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[3].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[3]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[3]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[3].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[3].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[3],3);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[3]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[3].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[3].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[3].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[3]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[3].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[3].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[3].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 4");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase5(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase5")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 5");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[4]));
    test_paylod.identifier = gXcatTestStruct[4].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[4].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[4]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[4]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[4].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[4].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[4],4);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[4]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[4].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[4].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[4].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[4]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[4].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[4].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[4].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 5");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase6(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase6")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 6");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[5]));
    test_paylod.identifier = gXcatTestStruct[5].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[5].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[5]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[5]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[5].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[5].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[5],5);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[5]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[5].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[5].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[5].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[5]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[5].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[5].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[5].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 6");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase7(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase7")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 7");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[6]));
    test_paylod.identifier = gXcatTestStruct[6].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[6].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[6]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[6]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[6].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[6].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[6],6);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[6]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[6].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[6].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[6].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[6]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[6].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[6].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[6].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 7");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase8(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase8")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 8");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[7]));
    test_paylod.identifier = gXcatTestStruct[7].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[7].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[7]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[7]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[7].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[7].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[7],7);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[7]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[7].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[7].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[7].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[7]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[7].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[7].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[7].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 8");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase9(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase9")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 9");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[8]));
    test_paylod.identifier = gXcatTestStruct[8].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[8].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[8]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[8]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[8].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[8].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[8],8);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[8]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[8].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[8].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[8].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[8]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[8].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[8].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[8].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 9");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase10(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase10")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 10");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[9]));
    test_paylod.identifier = gXcatTestStruct[9].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[9].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[9]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[9]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[9].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[9].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[9],9);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[9]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[9].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[9].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[9].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[9]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[9].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[9].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[9].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 10");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase11(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase11")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 11");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[10]));
    test_paylod.identifier = gXcatTestStruct[10].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[10].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[10]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[10]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[10].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[10].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[10],10);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[10]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[10].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[10].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[10].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[10]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[10].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[10].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[10].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 11");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase12(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase12")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 12");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[11]));
    test_paylod.identifier = gXcatTestStruct[11].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[11].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[11]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[11]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[11].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[11].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[11],11);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[11]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[11].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[11].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[11].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[11]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[11].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[11].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[11].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 12");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase13(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase13")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 13");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[12]));
    test_paylod.identifier = gXcatTestStruct[12].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[12].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[12]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[12]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[12].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[12].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[12],12);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[12]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[12].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[12].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[12].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[12]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[12].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[12].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[12].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 13");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase14(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase14")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 14");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[13]));
    test_paylod.identifier = gXcatTestStruct[13].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[13].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[13]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[13]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[13].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[13].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[13],13);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[13]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[13].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[13].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[13].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[13]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[13].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[13].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[13].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 14");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase15(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase15")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 15");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[14]));
    test_paylod.identifier = gXcatTestStruct[14].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[14].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[14]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[14]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[14].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[14].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[14],14);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[14]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[14].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[14].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[14].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[14]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[14].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[14].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[14].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 15");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase16(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase16")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 16");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[15]));
    test_paylod.identifier = gXcatTestStruct[15].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[15].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[15]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[15]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[15].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[15].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[15],15);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[15]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[15].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[15].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[15].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[15]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[15].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[15].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[15].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 16");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase17(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase17")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 17");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[16]));
    test_paylod.identifier = gXcatTestStruct[16].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[16].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[16]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[16]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[16].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[16].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[16],16);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[16]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[16].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[16].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[16].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[16]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[16].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[16].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[16].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 17");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase18(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase18")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 18");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[17]));
    test_paylod.identifier = gXcatTestStruct[17].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[17].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[17]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[17]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[17].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[17].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[17],17);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[17]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[17].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[17].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[17].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[17]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[17].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[17].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[17].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 18");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase19(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase19")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 19");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[18]));
    test_paylod.identifier = gXcatTestStruct[18].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[18].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[18]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[18]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[18].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[18].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[18],18);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[18]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[18].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[18].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[18].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[18]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[18].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[18].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[18].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 19");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase20(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase20")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 20");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[19]));
    test_paylod.identifier = gXcatTestStruct[19].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[19].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[19]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[19]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[19].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[19].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[19],19);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[19]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[19].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[19].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[19].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[19]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[19].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[19].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[19].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 20");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase21(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase21")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 21");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[20]));
    test_paylod.identifier = gXcatTestStruct[20].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[20].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[20]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[20]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[20].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[20].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[20],20);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[20]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[20].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[20].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[20].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[20]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[20].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[20].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[20].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 21");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase22(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase22")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 22");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[21]));
    test_paylod.identifier = gXcatTestStruct[21].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[21].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[21]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[21]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[21].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[21].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[21],21);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[21]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[21].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[21].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[21].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[21]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[21].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[21].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[21].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 22");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase23(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase23")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 23");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[22]));
    test_paylod.identifier = gXcatTestStruct[22].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[22].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[22]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[22]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[22].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[22].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[22],22);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[22]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[22].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[22].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[22].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[22]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[22].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[22].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[22].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 23");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase24(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase24")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 24");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[23]));
    test_paylod.identifier = gXcatTestStruct[23].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[23].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[23]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[23]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[23].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[23].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[23],23);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[23]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[23].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[23].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[23].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[23]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[23].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[23].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[23].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 24");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase25(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase25")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 25");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[24]));
    test_paylod.identifier = gXcatTestStruct[24].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[24].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[24]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[24]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[24].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[24].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[24],24);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[24]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[24].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[24].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[24].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[24]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[24].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[24].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[24].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 25");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase26(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase26")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 26");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[25]));
    test_paylod.identifier = gXcatTestStruct[25].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[25].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[25]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[25]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[25].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[25].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[25],25);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[25]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[25].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[25].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[25].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[25]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[25].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[25].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[25].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 26");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase27(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase27")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 27");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[26]));
    test_paylod.identifier = gXcatTestStruct[26].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[26].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[26]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[26]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[26].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[26].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[26],26);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[26]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[26].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[26].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[26].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[26]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[26].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[26].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[26].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 27");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase28(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase28")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 28");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[27]));
    test_paylod.identifier = gXcatTestStruct[27].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[27].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[27]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[27]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[27].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[27].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[27],27);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[27]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[27].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[27].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[27].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[27]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[27].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[27].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[27].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 28");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase29(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase29")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 29");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[28]));
    test_paylod.identifier = gXcatTestStruct[28].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[28].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[28]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[28]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[28].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[28].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[28],28);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[28]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[28].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[28].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[28].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[28]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[28].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[28].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[28].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 29");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase30(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase30")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 30");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[29]));
    test_paylod.identifier = gXcatTestStruct[29].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[29].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[29]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[29]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[29].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[29].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[29],29);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[29]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[29].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[29].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[29].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[29]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[29].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[29].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[29].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 30");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase31(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase31")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 31");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[30]));
    test_paylod.identifier = gXcatTestStruct[30].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[30].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[30]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[30]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[30].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[30].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[30],30);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[30]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[30].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[30].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[30].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[30]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[30].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[30].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[30].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 31");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase32(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase32")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 32");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[31]));
    test_paylod.identifier = gXcatTestStruct[31].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[31].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[31]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[31]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[31].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[31].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[31],31);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[31]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[31].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[31].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[31].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[31]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[31].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[31].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[31].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 32");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase33(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase33")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 33");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[32]));
    test_paylod.identifier = gXcatTestStruct[32].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[32].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[32]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[32]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[32].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[32].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[32],32);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[32]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[32].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[32].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[32].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[32]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[32].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[32].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[32].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 33");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase34(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase34")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 34");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[33]));
    test_paylod.identifier = gXcatTestStruct[33].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[33].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[33]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[33]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[33].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[33].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[33],33);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[33]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[33].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[33].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[33].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[33]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[33].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[33].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[33].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 34");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase35(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase35")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 35");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[34]));
    test_paylod.identifier = gXcatTestStruct[34].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[34].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[34]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[34]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[34].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[34].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[34],34);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[34]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[34].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[34].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[34].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[34]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[34].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[34].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[34].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 35");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase36(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase36")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 36");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[35]));
    test_paylod.identifier = gXcatTestStruct[35].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[35].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[35]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[35]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[35].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[35].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[35],35);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[35]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[35].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[35].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[35].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[35]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[35].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[35].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[35].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 36");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase37(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase37")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 37");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[36]));
    test_paylod.identifier = gXcatTestStruct[36].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[36].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[36]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[36]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[36].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[36].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[36],36);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[36]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[36].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[36].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[36].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[36]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[36].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[36].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[36].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 37");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase38(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase38")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 38");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[37]));
    test_paylod.identifier = gXcatTestStruct[37].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[37].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[37]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[37]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[37].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[37].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[37],37);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[37]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[37].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[37].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[37].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[37]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[37].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[37].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[37].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 38");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase39(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase39")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 39");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[38]));
    test_paylod.identifier = gXcatTestStruct[38].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[38].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[38]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[38]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[38].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[38].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[38],38);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[38]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[38].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[38].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[38].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[38]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[38].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[38].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[38].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 39");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase40(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase40")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 40");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[39]));
    test_paylod.identifier = gXcatTestStruct[39].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[39].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[39]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[39]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[39].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[39].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[39],39);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[39]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[39].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[39].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[39].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[39]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[39].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[39].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[39].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 40");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase41(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase41")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 41");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[40]));
    test_paylod.identifier = gXcatTestStruct[40].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[40].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[40]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[40]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[40].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[40].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[40],40);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[40]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[40].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[40].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[40].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[40]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[40].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[40].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[40].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 41");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase42(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase42")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 42");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[41]));
    test_paylod.identifier = gXcatTestStruct[41].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[41].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[41]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[41]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[41].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[41].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[41],41);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[41]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[41].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[41].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[41].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[41]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[41].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[41].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[41].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 42");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase43(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase43")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 43");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[42]));
    test_paylod.identifier = gXcatTestStruct[42].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[42].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[42]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[42]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[42].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[42].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[42],42);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[42]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[42].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[42].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[42].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[42]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[42].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[42].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[42].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 43");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase44(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase44")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 44");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[43]));
    test_paylod.identifier = gXcatTestStruct[43].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[43].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[43]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[43]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[43].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[43].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[43],43);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[43]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[43].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[43].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[43].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[43]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[43].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[43].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[43].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 44");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase45(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase45")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 45");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[44]));
    test_paylod.identifier = gXcatTestStruct[44].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[44].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[44]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[44]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[44].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[44].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[44],44);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[44]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[44].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[44].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[44].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[44]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[44].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[44].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[44].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 45");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase46(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase46")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 46");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[45]));
    test_paylod.identifier = gXcatTestStruct[45].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[45].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[45]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[45]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[45].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[45].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[45],45);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[45]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[45].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[45].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[45].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[45]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[45].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[45].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[45].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 46");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase47(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase47")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 47");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[46]));
    test_paylod.identifier = gXcatTestStruct[46].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[46].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[46]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[46]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[46].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[46].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[46],46);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[46]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[46].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[46].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[46].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[46]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[46].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[46].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[46].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 47");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase48(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase48")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 48");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[47]));
    test_paylod.identifier = gXcatTestStruct[47].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[47].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[47]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[47]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[47].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[47].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[47],47);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[47]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[47].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[47].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[47].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[47]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[47].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[47].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[47].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 48");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase49(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase49")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 49");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[48]));
    test_paylod.identifier = gXcatTestStruct[48].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[48].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[48]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[48]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[48].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[48].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[48],48);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[48]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[48].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[48].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[48].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[48]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[48].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[48].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[48].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 49");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase50(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase50")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 50");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[49]));
    test_paylod.identifier = gXcatTestStruct[49].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[49].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[49]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[49]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[49].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[49].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[49],49);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[49]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[49].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[49].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[49].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[49]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[49].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[49].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[49].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 50");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase51(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase51")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 51");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[50]));
    test_paylod.identifier = gXcatTestStruct[50].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[50].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[50]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[50]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[50].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[50].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[50],50);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[50]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[50].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[50].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[50].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[50]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[50].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[50].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[50].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 51");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase52(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase52")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 52");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[51]));
    test_paylod.identifier = gXcatTestStruct[51].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[51].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[51]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[51]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[51].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[51].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[51],51);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[51]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[51].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[51].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[51].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[51]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[51].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[51].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[51].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 52");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase53(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase53")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 53");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[52]));
    test_paylod.identifier = gXcatTestStruct[52].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[52].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[52]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[52]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[52].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[52].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[52],52);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[52]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[52].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[52].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[52].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[52]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[52].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[52].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[52].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 53");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase54(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase54")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 54");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[53]));
    test_paylod.identifier = gXcatTestStruct[53].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[53].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[53]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[53]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[53].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[53].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[53],53);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[53]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[53].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[53].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[53].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[53]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[53].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[53].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[53].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 54");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase55(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase55")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 55");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[54]));
    test_paylod.identifier = gXcatTestStruct[54].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[54].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[54]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[54]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[54].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[54].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[54],54);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[54]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[54].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[54].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[54].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[54]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[54].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[54].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[54].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 55");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase56(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase56")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 56");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[55]));
    test_paylod.identifier = gXcatTestStruct[55].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[55].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[55]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[55]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[55].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[55].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[55],55);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[55]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[55].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[55].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[55].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[55]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[55].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[55].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[55].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 56");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase57(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase57")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 57");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[56]));
    test_paylod.identifier = gXcatTestStruct[56].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[56].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[56]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[56]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[56].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[56].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[56],56);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[56]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[56].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[56].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[56].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[56]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[56].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[56].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[56].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 57");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase58(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase58")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 58");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[57]));
    test_paylod.identifier = gXcatTestStruct[57].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[57].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[57]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[57]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[57].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[57].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[57],57);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[57]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[57].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[57].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[57].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[57]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[57].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[57].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[57].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 58");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase59(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase59")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 59");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[58]));
    test_paylod.identifier = gXcatTestStruct[58].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[58].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[58]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[58]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[58].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[58].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[58],58);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[58]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[58].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[58].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[58].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[58]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[58].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[58].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[58].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 59");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase60(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase60")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 60");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[59]));
    test_paylod.identifier = gXcatTestStruct[59].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[59].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[59]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[59]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[59].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[59].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[59],59);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[59]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[59].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[59].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[59].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[59]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[59].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[59].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[59].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 60");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase61(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase61")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 61");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[60]));
    test_paylod.identifier = gXcatTestStruct[60].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[60].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[60]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[60]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[60].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[60].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[60],60);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[60]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[60].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[60].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[60].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[60]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[60].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[60].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[60].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 61");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase62(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase62")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 62");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[61]));
    test_paylod.identifier = gXcatTestStruct[61].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[61].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[61]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[61]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[61].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[61].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[61],61);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[61]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[61].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[61].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[61].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[61]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[61].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[61].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[61].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 62");
}
/*---------------------------------------------------------------------------*/
PRVFUNC void PCDBTest_TestCase63(void)
{
    XDEBUG_DEFINE_FUNC("PCDBTest_TestCase63")
    XMSG PCDB_TestMsg;
//    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    XBOOL bComplete = XFALSE;
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 63");

    /* insert a record */
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(
    &(gXcatTestStruct[62]));
    test_paylod.identifier = gXcatTestStruct[62].prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
    gpcdbTestStruct[62].bsearchComplete = XFALSE;

    stat = PCDB_Test_Plugin_CreateParamBags(&gpcdbTestStruct[62]);
    PCDB_TestMsg.type = PCDB_TEST_EVENT_TEST_START;
    PCDB_TestMsg.msg_class = XTVSER_MSG_CLASS;
    PCDB_TestMsg.info.vfp[0] = (void *)(&(gpcdbTestStruct[62]));

    stat = X_NDS_OS_Send_MessageEx(pcdbTestHandle, &PCDB_TestMsg, sizeof(XMSG));

    /*wait till the test case is complete*/
    while(XFALSE == gpcdbTestStruct[62].bsearchComplete);

    if(XTRUE == gpcdbTestStruct[62].bsearchStopped)      {
        stat = PCDB_Test_Plugin_RetrieveResults(&gpcdbTestStruct[62],62);
        if(X_OK == stat) {
              PCDB_Test_Plugin_ExpandResults(&gpcdbTestStruct[62]);
           }
         if(X_OK == stat) {
              //printf("expand success: PASS\n");
              gpcdbTestStruct[62].bIsTestSuccess = XTRUE;
        }
        else {
                 printf("expand failed: fail\n");
                 gpcdbTestStruct[62].bIsTestSuccess = XFALSE;
         }
        }
          else {
                printf("not yet stopped : failed\n");
                gpcdbTestStruct[62].bIsTestSuccess = XFALSE;
            }
    PCDB_Test_Plugin_CloseSearch(&gpcdbTestStruct[62]);
    SQLITE_XCATALOG_SIM_RemoveEntry(
    gXcatTestStruct[62].prog_id);
    if(NULL != (void*)pcdbClientID)
    {
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_DELETED;
        test_paylod.identifier = gXcatTestStruct[62].prog_id;
        pcdb_notify_Func(pcdbClientID, &test_paylod); 
    }

    CU_ASSERT(gpcdbTestStruct[62].bIsTestSuccess);

    XDEBUG_LOW_REPORT_0(0u, "End :Test case : 63");
}

