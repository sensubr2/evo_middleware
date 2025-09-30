/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           :
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#include <unistd.h>     /* For sleep() */

/* Unit under test */
#include "iris-mpl-data-service.h"
#include "iris-mpl-data-pes.h"

#include "iris-impl-types.h"
#include "iris-impl-api.h"


#include "core-xcon-resmon-mock.h"
#include "api_4_0_mock.h"
#include "core-rtc-mock.h"
#include "core-dbman-mock.h"
#include "hdi-cdi-shim-mock.h"
#include "test-dvb-pid.h"

#include "ca_core.h"

#include "systemitc_api.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
typedef enum _E_MPL_TEST_EVENT_TYPE
{
    E_MPL_TEST_EVENT_TYPE_NONE = 0,
    E_MPL_TEST_EVENT_TYPE_IRIS_DATA_SERV_LISTENER_CALLED,
    E_MPL_TEST_EVENT_TYPE_LAST
} E_MPL_TEST_EVENT_TYPE;

typedef struct
{
    E_MPL_TEST_EVENT_TYPE type;
    union
    {
        IRIS_MPL_DATA_SERVICE_EVENT iris_data_serv;
    } u;
} DAI_MPL_TEST_EVENT;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;

static SYSTEMITC_API_QUEUE f_test_event_queue;

static int f_pes_handler_call_count = 0;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCase(void);
static void IRIS_IMPL_SCD_XCON_T02_VerifyResmonRelease(void);
static void IRIS_IMPL_SCD_XCON_T03_VerifyNitUpdateServiceMovedTS(void);
static void IRIS_IMPL_SCD_XCON_T04_VerifyNitUpdateServiceRemoved(void);
static void IRIS_IMPL_SCD_XCON_T05_VerifyNitUpdateServiceAdded(void);
static void IRIS_IMPL_SCD_XCON_T06_VerifyServiceFailureHandling(void);
static void IRIS_IMPL_SCD_XCON_T07_VerifyPmtScdPidUpdateHandling(void);
static void IRIS_IMPL_SCD_XCON_T08_VerifyMpegPesHandlerRegUnregErrors(void);

static int32_t GetTestEventTimeout(void);

void Test_IrisMplDataSvcEventListenerCb(
                            const IRIS_MPL_DATA_SERVICE_EVENT* const p_event);
static IRIS_IMPL_STATUS Test_WaitIrisDataServEvent(DAI_MPL_TEST_EVENT *p_test_event);
static IRIS_IMPL_STATUS Test_VerifyNoPendingEvents(void);

void Test_IrisMplDataPesHandler(IRIS_MPL_TAG         user_tag,
                                IRIS_MPL_DATA_CHUNK* p_pes_chunk,
                                uint32_t*            p_bytes_processed);

static const char* Test_IrisDataServEventToStr(
                                E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE event_type);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

    {
        ret = 0;
    }

    TEST_LOG_SUITE_END(f_p_suite_name);

    return ret;
}

static void TestSetUp(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS impl_stat;
    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[1];
    DVB_NIT_INFO dvb_nit_info = {0};

    sys_stat = SYSTEMITC_API_CreateEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL_FATAL(sys_stat, SYSTEMITC_OK);

    impl_stat = CORE_XCON_MOCK_Init();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    f_pes_handler_call_count = 0;

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    API_MOCK_SetTmsPid(IRIS_TSPID_INVALID);
}

static void TestTearDown(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS impl_stat;

    impl_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_Term();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_VerifyNoPendingEvents();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sys_stat = SYSTEMITC_API_DeleteEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL(sys_stat, SYSTEMITC_OK);

    API_MOCK_SetTmsPid(IRIS_TSPID_INVALID);
}

/* Function to add all tests which verifies iris-wrapper-pts-utils.c */
CU_ErrorCode IRIS_IMPL_Suite_ScdXcon(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCase),
            IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCase
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T02_VerifyResmonRelease),
            IRIS_IMPL_SCD_XCON_T02_VerifyResmonRelease
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T03_VerifyNitUpdateServiceMovedTS),
            IRIS_IMPL_SCD_XCON_T03_VerifyNitUpdateServiceMovedTS
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T04_VerifyNitUpdateServiceRemoved),
            IRIS_IMPL_SCD_XCON_T04_VerifyNitUpdateServiceRemoved
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T05_VerifyNitUpdateServiceAdded),
            IRIS_IMPL_SCD_XCON_T05_VerifyNitUpdateServiceAdded
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T06_VerifyServiceFailureHandling),
            IRIS_IMPL_SCD_XCON_T06_VerifyServiceFailureHandling
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T07_VerifyPmtScdPidUpdateHandling),
            IRIS_IMPL_SCD_XCON_T07_VerifyPmtScdPidUpdateHandling,
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T08_VerifyMpegPesHandlerRegUnregErrors),
            IRIS_IMPL_SCD_XCON_T08_VerifyMpegPesHandlerRegUnregErrors,
        },

    };

    /* Store suite name for future reference */
    f_p_suite_name = p_suite_info->pName;

    p_suite_info->pInitFunc = SuiteSetUp;
    p_suite_info->pCleanupFunc = SuiteTearDown;

    p_suite_info->pSetUpFunc = TestSetUp;
    p_suite_info->pTearDownFunc = TestTearDown;

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/* ========================================================================= */
/*                          TEST ENTRY FUNCTIONS                             */
/* ========================================================================= */
/**
 * @brief Verifies basic positive case of SCD XCON lifecycle
 */
static void IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCase(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/**
 * @brief Verifies handling of RESMON_RELEASE event from CORE
 */
static void IRIS_IMPL_SCD_XCON_T02_VerifyResmonRelease(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);

    CORE_XCON_MOCK_SetOpportunities(0, NULL);
    CORE_XCON_MOCK_TriggerResmonRelease();

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies scenario where already tuned service without SCD service gets a service via NIT update
 */
static void IRIS_IMPL_SCD_XCON_T03_VerifyNitUpdateServiceMovedTS(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[2];
    DVB_NIT_INFO dvb_nit_info = {0};

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[2];

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = 0;
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = NULL;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    xcon_opportunities[1].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[1].service_ref.original_network_id = 2176;
    xcon_opportunities[1].service_ref.transport_stream_id = 102;
    xcon_opportunities[1].service_ref.service_id = 101;
    xcon_opportunities[1].sharing_xconnection = 1;
    xcon_opportunities[1].sharing_xcon_type = XCONNTYPE_NULL_CONSUMER;
    CORE_XCON_MOCK_SetOpportunities(2, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    /* Add SCD service to TSID 102 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 4;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that active SCD is not disturbed */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    impl_stat = Test_VerifyNoPendingEvents();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Remove SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = 0;
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = NULL;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 4;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that SCD XCON stopped */
    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that SCD re-crated on new TS */
    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies scenario where already tuned service without SCD service gets a service via NIT update
 */
static void IRIS_IMPL_SCD_XCON_T04_VerifyNitUpdateServiceRemoved(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[1];
    DVB_NIT_INFO dvb_nit_info = {0};

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    /* Remove SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = 0;
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = NULL;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 4;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that SCD XCON stopped */
    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies scenario where already tuned service without SCD service gets a service via NIT update
 */
static void IRIS_IMPL_SCD_XCON_T05_VerifyNitUpdateServiceAdded(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[1];
    DVB_NIT_INFO dvb_nit_info = {0};

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = 0;
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = NULL;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_SleepMilli(250);
    impl_stat = Test_VerifyNoPendingEvents();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    /* Add SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 4;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies behavior when service failure notified by IRIS-CLIENT
 */
static void IRIS_IMPL_SCD_XCON_T06_VerifyServiceFailureHandling(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    uint16_t ts101_scd_list[] = { 180 };
    uint16_t ts101_2_scd_list[] = { 180, 181 };
    DVB_NIT_TS_ENTRY nit_ts_list[2];
    DVB_NIT_INFO dvb_nit_info = {0};

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[2];

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    IRIS_MPL_DATA_NotifyDataProcessingStatus(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                mpl_service_tag,
                                E_IRIS_MPL_DATA_PROCESS_STATUS_PID_NOT_FOUND);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* wait and verify that retry happens for same opportunity */
    IRIS_IMPL_TEST_SleepMilli(100);
    CORE_RTC_MOCK_WaitAndTriggerTimer();

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);


    IRIS_MPL_DATA_NotifyDataProcessingStatus(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                mpl_service_tag,
                                E_IRIS_MPL_DATA_PROCESS_STATUS_PES_ERROR);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* wait and verify that retry happens for same opportunity */
    IRIS_IMPL_TEST_SleepMilli(100);
    CORE_RTC_MOCK_WaitAndTriggerTimer();

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;


    /* Add another SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_2_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_2_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 1;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    IRIS_MPL_DATA_NotifyDataProcessingStatus(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                            mpl_service_tag,
                            E_IRIS_MPL_DATA_PROCESS_STATUS_PAYLOAD_DATA_ERROR);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that SCD switched to other service */
    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;


    /* Add SCD service to TSID 102 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_2_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_2_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 4;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    IRIS_IMPL_TEST_SleepMilli(250);     /* wait a while for update to be processed */

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    xcon_opportunities[1].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[1].service_ref.original_network_id = 2176;
    xcon_opportunities[1].service_ref.transport_stream_id = 102;
    xcon_opportunities[1].service_ref.service_id = 101;
    xcon_opportunities[1].sharing_xconnection = 1;
    xcon_opportunities[1].sharing_xcon_type = XCONNTYPE_NULL_CONSUMER;
    CORE_XCON_MOCK_SetOpportunities(2, xcon_opportunities);

    IRIS_MPL_DATA_NotifyDataProcessingStatus(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                        mpl_service_tag,
                        E_IRIS_MPL_DATA_PROCESS_STATUS_MPEG_PES_HANDLER_ERROR);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that SCD switched to other available TS */
    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;


    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/**
 * @brief Verifies basic positive case of SCD XCON lifecycle
 */
static void IRIS_IMPL_SCD_XCON_T07_VerifyPmtScdPidUpdateHandling(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    int mock_open_filter_count = 0;

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0)

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 1)

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_NEW_VERSION);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE);

    mpl_stat = IRIS_MPL_DATA_UnRegisterMpegPesHandler(mpl_service_tag,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* verify data filtering stopped (wait a little longer than read interval) */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0)

    mpl_pes_filter_params.tspid = 257;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 1)

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0)

    TEST_LOG_END();
}

/**
 * @brief Verifies functions IRIS_MPL_DATA_RegisterMpegPesHandler() and
 *         IRIS_MPL_DATA_UnregisterMpegPesHandler() edge/error case handling
 */
static void IRIS_IMPL_SCD_XCON_T08_VerifyMpegPesHandlerRegUnregErrors(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;

    SVM_XCON_RESMON_OPPORTUNITY xcon_opportunities[1];

    TEST_LOG_START();

    xcon_opportunities[0].strategy = SVM_XCON_RESMON_ALLOC_STRATEGY_SHARED;
    xcon_opportunities[0].service_ref.original_network_id = 2176;
    xcon_opportunities[0].service_ref.transport_stream_id = 101;
    xcon_opportunities[0].service_ref.service_id = 101;
    xcon_opportunities[0].sharing_xconnection = 2;
    xcon_opportunities[0].sharing_xcon_type = XCONNTYPE_LIVE_VIEWING;
    CORE_XCON_MOCK_SetOpportunities(1, xcon_opportunities);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdConfigure();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = CORE_XCON_MOCK_WaitForScdRunning();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;


    /* Try to unregister NULL listener and verify failure with INVALID_PARAM */
    mpl_stat = IRIS_MPL_DATA_UnRegisterMpegPesHandler(mpl_service_tag,
                                                    NULL,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    /* Try to unregister not registered listener and verify failure with INVALID_PARAM */
    mpl_stat = IRIS_MPL_DATA_UnRegisterMpegPesHandler(mpl_service_tag,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    /* Try NULL listener and verify failure with INVALID_PARAM */
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    NULL,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    mpl_pes_filter_params.tspid = 256;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* We wait a little longer than read interval */
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_TRUE(f_pes_handler_call_count > 0);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    impl_stat = CORE_XCON_MOCK_WaitForScdStop();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* Verify that PES Handler request after XCON stopped gets REJECTED */
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    impl_stat = CORE_XCON_MOCK_WaitForScdFree();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static int32_t GetTestEventTimeout(void)
{
    if (TEST_IsDebuggerAttached())
    {
        return SYSTEMITC_API_PEND_FOREVER;
    }
    else
    {
        return TEST_EVENT_WAIT_TIMEOUT_MS;
    }
}

/*---------------------------------------------------------------------------*/
void Test_IrisMplDataSvcEventListenerCb(
                            const IRIS_MPL_DATA_SERVICE_EVENT* const p_event)
{
    DAI_MPL_TEST_EVENT test_event;

    TEST_LOG_MIL("Received IRIS_DATA_SERVICE event type %d (%s)", p_event->event_type,
                Test_IrisDataServEventToStr(p_event->event_type));

    test_event.type = E_MPL_TEST_EVENT_TYPE_IRIS_DATA_SERV_LISTENER_CALLED;
    test_event.u.iris_data_serv = *p_event;
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_test_event_queue, test_event.type,
                                                  &test_event, sizeof(test_event))))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PostEvent() failed");
    }
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_WaitIrisDataServEvent(DAI_MPL_TEST_EVENT *p_test_event)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    uintptr_t event_type;
    size_t payload_size = sizeof(DAI_MPL_TEST_EVENT);

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PendEvent(&f_test_event_queue, GetTestEventTimeout())))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() failed");
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&f_test_event_queue,
                                                       &event_type,
                                                       (void*) p_test_event,
                                                       &payload_size)))
    {
        TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() failed");
    }
    else if (E_MPL_TEST_EVENT_TYPE_IRIS_DATA_SERV_LISTENER_CALLED != p_test_event->type)
    {
        TEST_LOG_ERROR("Received E_MPL_TEST_EVENT_TYPE %d but expected %d",
                        p_test_event->type,
                        E_MPL_TEST_EVENT_TYPE_IRIS_DATA_SERV_LISTENER_CALLED);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_VerifyNoPendingEvents(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SYSTEM_STATUS call_stat = SYSTEMITC_NOT_OK;
    uintptr_t event_type;
    DAI_MPL_TEST_EVENT test_event = {0};
    size_t payload_size = sizeof(DAI_MPL_TEST_EVENT);
    uint32_t timeout_ms = 0u;

    /* If there are any events not processed by test, return ERROR */
    while (true)
    {
        call_stat = SYSTEMITC_API_PendEvent(&f_test_event_queue, timeout_ms);
        if (SYSTEM_STATUS_IS_OK(call_stat))
        {
            ret_stat = IRIS_IMPL_STATUS_FAILED;

            call_stat = SYSTEMITC_API_ReadEvent(&f_test_event_queue, &event_type,
                                                &test_event, &payload_size);
            if (!SYSTEM_STATUS_IS_OK(call_stat))
            {
                TEST_LOG_ERROR("SYSTEMITC_API_ReadEvent() FAILED, status 0x%08X", call_stat);
            }
            else
            {
                TEST_LOG_ERROR("Unprocessed event of type %d", test_event.type);
            }
        }
        else
        {
            if (SYSTEMITC_TIMEOUT != call_stat)
            {
                TEST_LOG_ERROR("SYSTEMITC_API_PendEvent() FAILED, status 0x%08X", call_stat);
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }

            break;
        }
    }

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
void Test_IrisMplDataPesHandler(IRIS_MPL_TAG         user_tag,
                                IRIS_MPL_DATA_CHUNK* p_pes_chunk,
                                uint32_t*            p_bytes_processed)
{
    f_pes_handler_call_count++;
}

/*---------------------------------------------------------------------------*/
static const char* Test_IrisDataServEventToStr(
                                E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE event_type)
{
    switch(event_type)
    {
        case E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_UNDEF:
            return "UNDEF";
        case E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED:
            return "SERVICE_TUNED";
        case E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE:
            return "SERV_INFO_UPDATE";
        case E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP:
            return "SERVICE_STOP";
        case E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_LAST:
            return "LAST";
    }

    return "UNKNOWN";
}


/* EOF */
