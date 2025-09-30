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
#include "rnc-ldai-tms-mock.h"
#include "test-dvb-pid.h"

#include "ca_core.h"

#include "systemitc_api.h"

#include "iris-impl-test-suite.h"
#include "iris-impl-test-xcon-mock.h"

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
static uint8_t pmt_buffer[] = {0x02,0xB0,0x17,0x00,0x34,0xC9,0x00,0x00,0xE5,0x3A,0xF0,0x00,0x91,0xE0,0x64,0xF0,0x00,0x92,0xE1,0xE0,0xF0,0x00,0x17,0xD1,0xDE,0x91};
static uint8_t pmt_buffer_with_diff_scd_tms[]={0x02,0xB0,0x17,0x00,0x34,0xCD,0x00,0x00,0xE5,0x3A,0xF0,0x00,0x91,0xE0,0x6E,0xF0,0x00,0x92,0xE1,0xEA,0xF0,0x00,0x26,0x26,0x42,0x79};
static uint8_t pmt_buffer_with_no_scd_tms[]={0x02,0xB0,0x0D,0x00,0x34,0xCF,0x00,0x00,0xE5,0x3A,0xF0,0x00,0x25,0xAF,0x67,0x1C};
/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCaseLive(void);
static void IRIS_IMPL_SCD_XCON_T02_VerifyBasicPositiveCaseNull(void);
static void IRIS_IMPL_SCD_XCON_T03_VerifyBasicPositiveCaseLiveAndNull(void);
static void IRIS_IMPL_SCD_XCON_T04_VerifyLiveAndNullstop(void);
static void IRIS_IMPL_SCD_XCON_T05_VerifyBasicPositiveCaseMultipleLiveAndNull(void);
static void IRIS_IMPL_SCD_XCON_T06_VerifyBasicPositiveCaseNullCreatedLater(void);
static void IRIS_IMPL_SCD_XCON_T07_VerifyNitUpdate(void);
static void IRIS_IMPL_SCD_XCON_T08_VerifyPMTUpdate(void);
static void IRIS_IMPL_SCD_XCON_T09_VerifyMutltiple_NULL_without_stop(void);
static int32_t GetTestEventTimeout(void);

static void Test_IrisMplDataSvcEventListenerCb(
                            const IRIS_MPL_DATA_SERVICE_EVENT* const p_event);
static IRIS_IMPL_STATUS Test_WaitIrisDataServEvent(DAI_MPL_TEST_EVENT *p_test_event);
static IRIS_IMPL_STATUS Test_VerifyNoPendingEvents(void);

static void Test_IrisMplDataPesHandler(IRIS_MPL_TAG         user_tag,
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

    impl_stat = RNC_TMS_MOCK_Init();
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

    impl_stat = RNC_TMS_MOCK_Term();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = Test_VerifyNoPendingEvents();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sys_stat = SYSTEMITC_API_DeleteEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL(sys_stat, SYSTEMITC_OK);

    API_MOCK_SetTmsPid(IRIS_TSPID_INVALID);
}

/* Function to add all tests which verifies iris-mpl-data-serv-mgr-simple.c */
CU_ErrorCode IRIS_IMPL_Suite_ScdSimple(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCaseLive),
            IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCaseLive
        },
        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T02_VerifyBasicPositiveCaseNull),
            IRIS_IMPL_SCD_XCON_T02_VerifyBasicPositiveCaseNull
        },
        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T03_VerifyBasicPositiveCaseLiveAndNull),
            IRIS_IMPL_SCD_XCON_T03_VerifyBasicPositiveCaseLiveAndNull
        },
        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T04_VerifyLiveAndNullstop),
            IRIS_IMPL_SCD_XCON_T04_VerifyLiveAndNullstop
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T05_VerifyBasicPositiveCaseMultipleLiveAndNull),
            IRIS_IMPL_SCD_XCON_T05_VerifyBasicPositiveCaseMultipleLiveAndNull
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T06_VerifyBasicPositiveCaseNullCreatedLater),
            IRIS_IMPL_SCD_XCON_T06_VerifyBasicPositiveCaseNullCreatedLater
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T07_VerifyNitUpdate),
            IRIS_IMPL_SCD_XCON_T07_VerifyNitUpdate
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T08_VerifyPMTUpdate),
            IRIS_IMPL_SCD_XCON_T08_VerifyPMTUpdate
        },

        {
            STRINGIZER(IRIS_IMPL_SCD_XCON_T09_VerifyMutltiple_NULL_without_stop),
            IRIS_IMPL_SCD_XCON_T09_VerifyMutltiple_NULL_without_stop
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
 * @brief Verifies scd riding on live xconnection
 */
static void IRIS_IMPL_SCD_XCON_T01_VerifyBasicPositiveCaseLive(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection = 0x01;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/* ========================================================================= */
/*                          TEST ENTRY FUNCTIONS                             */
/* ========================================================================= */
/**
 * @brief Verifies scd riding on NULL xconnection
 */
static void IRIS_IMPL_SCD_XCON_T02_VerifyBasicPositiveCaseNull(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection = 0x01;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    /*Create NULL xconnection*/

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection);
    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}
/* ========================================================================= */
/**
 * @brief Verifies scd riding on live and NULL xconnection
 * Scenario:
 * Start NULL xconnection
 * Ensure SCD is running
 * Start Live xconnection
 * Ensure NULL connection and SCD got stopped
 * Ensure SCD runs on Live
 * Stop Live xconnection
 * Ensure SCD restarted on null xconnection
 * Stop NULL xconnection
 * Ensure SCD and NULL got stopped
 */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T03_VerifyBasicPositiveCaseLiveAndNull(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live,xconnection_null;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*create NULL connection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection_null,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Wait for SCD to restart in NULL*/
    sleep(12);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);


    mpl_pes_filter_params.tspid = 100;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection_null);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/* ========================================================================= */
/*
 * @brief Verifies scd riding on live and NULL xconnection
 * Scenario:
 * Start NULL xconnection
 * Ensure SCD is running
 * Start Live xconnection
 * Ensure NULL connection and SCD got stopped
 * Ensure SCD runs on Live
 * Stop NULL xconnection
 * Ensure NULL got stopped
 * Stop Live xconnection
 * Ensure SCD and LIVE got stopped
 */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T04_VerifyLiveAndNullstop(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live,xconnection_null;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*create NULL connection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection_null,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection_null);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);


    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/* ========================================================================= */
/*
 * @brief Verifies scd riding on live and NULL xconnection
 * Scenario:
 * Start NULL xconnection
 * Ensure SCD is running
 * Start Live xconnection
 * Ensure NULL connection and SCD got stopped
 * Ensure SCD runs on Live
 * Stop Live xconnection
 * Start Live xconnection
 * Ensure NULL connection and SCD got stopped
 * Ensure SCD runs on Live
 * Stop Live xconnection
 * Ensure SCD restarted on null xconnection
 * Stop NULL xconnection
 * Ensure SCD and NULL got stopped*/
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T05_VerifyBasicPositiveCaseMultipleLiveAndNull(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live,xconnection_null;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*create NULL connection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection_null,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);


    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);


    mpl_pes_filter_params.tspid = 100;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);


    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);


    /*Wait for SCD to restart in NULL*/
    sleep(12);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);


    mpl_pes_filter_params.tspid = 100;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection_null);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/* ========================================================================= */
/*
 * @brief Verifies scd riding on live and NULL xconnection
 * Scenario:
 * Start Live xconnection
 * Ensure SCD is running
 * Start NULL xconnection
 * Ensure SCD runs on Live without stop
 * Stop Live xconnection
 * Ensure SCD restarted on null xconnection
 * Stop NULL xconnection
 * Ensure SCD and NULL got stopped */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T06_VerifyBasicPositiveCaseNullCreatedLater(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live,xconnection_null;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};

    TEST_LOG_START();

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    /*create NULL connection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection_null,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Wait for SCD to restart in NULL*/
    sleep(12);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);


    mpl_pes_filter_params.tspid = 100;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection_null);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    TEST_LOG_END();
}

/* ========================================================================= */
/*
 * @brief Verifies scd riding on live and NULL xconnection
 * Scenario:
 * NIT with two SCD service in TS 101,102
 * Remove 101 TS scd service info From NIT
 * Verify SCD gets stopped
 * Add NIT with TS101 SCD service
 * Ensure SCD Starts again
 * Remove TS101 and TS102 SCD service from NIT
 * Ensure SCD stopped
 * NIT with one SCD service in TS 101
 * Ensure SCD starts again */
/* ========================================================================= */
static void IRIS_IMPL_SCD_XCON_T07_VerifyNitUpdate(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live;
    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[2];
    DVB_NIT_INFO dvb_nit_info = {0};
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};
    int mock_open_filter_count = 0;

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count =  ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    /*Remove TS101 from NIT SCD list*/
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

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0);

    /* Add SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 5;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    sleep(1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /*Remove TS101 from NIT SCD list*/
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = 0;
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = NULL;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = 0;
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = NULL;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 6;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    sleep(1);
    /* Verify that SCD XCON stopped */
    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */

    /* Add SCD service to TSID 101 */
    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 7;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);


    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);


    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/* ========================================================================= */
/**
 * @brief Verifies PMT pid changes for SCD pid and TMS pid
 * Scenario:
 * Create live xconnection
 * Notify PMT with SCD pid 100 TMS Pid 480
 * Ensure TMS and SCD started
 * Notify PMT with SCD pid 110 TMS pid 490
 * Ensure TMS and SCD stopped for pid 100 and 480
 * Ensure TMS and SCD stopped for pid 110 and 490
 * Notify PMT without SCD pid and TMS pid
 * Ensure TMS and SCD stopped
 * Notify PMT with SCD pid 100 and TMS pid 480
 * Ensure TMS and SCD started
 */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T08_VerifyPMTUpdate(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection_live;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};
    int mock_open_filter_count = 0;
    TEST_LOG_START();

    /*Create Live xconnection*/
    IRIS_IMPL_TEST_MOCK_TriggerOnXconCreate(TRUE,&xconnection_live);

    IRIS_IMPL_TEST_MOCK_TriggerOnXconRun(xconnection_live);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer_with_diff_scd_tms);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_NEW_VERSION);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_3);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 1);

    mpl_stat = IRIS_MPL_DATA_UnRegisterMpegPesHandler(mpl_service_tag,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0);

    mpl_pes_filter_params.tspid = 110;
    mpl_pes_filter_params.pes_stream_id = 1;
    mpl_pes_filter_params.timeout_ms = 10000;
    mpl_stat = IRIS_MPL_DATA_RegisterMpegPesHandler(mpl_service_tag,
                                                    &mpl_pes_filter_params,
                                                    Test_IrisMplDataPesHandler,
                                                    (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer_with_no_scd_tms);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_NEW_VERSION);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_3);

    mock_open_filter_count = SHIM_MOCK_GetOpenFilterCount();
    CU_ASSERT_EQUAL(mock_open_filter_count, 0);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_NEW_VERSION);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_INFO_UPDATE);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnXconStop(xconnection_live);
    IRIS_IMPL_TEST_MOCK_TriggerOnXconDestroyed(xconnection_live);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);


    /* cleanup */
    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/* ========================================================================= */
/**
 * @brief Verifies multiple NULL connection if posted without stop
 * Scenario:
 * Create NULL xconnection
 * Ensure TMS and SCD started
 * Create NULL connection with same tsid/onid
 * Ensure TMS and SCD still continues
 * Create NULL connection with different tsid/onid
 * Ensure TMS and SCD stopped and Started for New
 * Stop NULL connection
 * Ensure TMS and SCD Stopped
 */
/* ========================================================================= */

static void IRIS_IMPL_SCD_XCON_T09_VerifyMutltiple_NULL_without_stop(void)

{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_IMPL_STATUS impl_stat;
    DAI_MPL_TEST_EVENT test_event;
    IRIS_MPL_TAG mpl_service_tag;
    IRIS_MPL_PES_FILTER_PARAMS mpl_pes_filter_params;
    XCONNECTION xconnection = 0x01;
    RNC_TMS_MOCK_NOTIFY_TMS_PARAMS notify_tms_params = {0};
    uint16_t ts101_scd_list[] = { 180 };
    DVB_NIT_TS_ENTRY nit_ts_list[1];
    DVB_NIT_INFO dvb_nit_info = {0};

    TEST_LOG_START();

    ReterieveD1Descriptor(true);

    nit_ts_list[0].tsid = 101;
    nit_ts_list[0].onid = 2176;
    nit_ts_list[0].scd_desc_0xd1.service_count = ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[0].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    nit_ts_list[1].tsid = 102;
    nit_ts_list[1].onid = 2176;
    nit_ts_list[1].scd_desc_0xd1.service_count =  ARRAY_SIZE(ts101_scd_list);
    nit_ts_list[1].scd_desc_0xd1.p_service_ids_list = ts101_scd_list;
    dvb_nit_info.network_id = 2176;
    dvb_nit_info.version_num = 3;
    dvb_nit_info.ts_count = 2;
    dvb_nit_info.p_ts_list = nit_ts_list;
    impl_stat = SetNitSectionInfo(&dvb_nit_info);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    impl_stat = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    sleep(1);
    /*Create NULL xconnection*/

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(FALSE,&xconnection,TEST_ONID,TEST_TSID,TEST_SERVICEID);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                            Test_IrisMplDataSvcEventListenerCb);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(TRUE,&xconnection,TEST_ONID,102,TEST_SERVICEID);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    CORE_DBMAN_MOCK_SetSectionBuffer((uint8_t*)pmt_buffer);
    CORE_DBMAN_MOCK_NotifySectionUpdate(SUB_TABLE_AVAILABLE);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_TUNED);
    mpl_service_tag = test_event.u.iris_data_serv.service_tag;

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_START);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    mpl_pes_filter_params.tspid = 100;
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

    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconRun(TRUE,&xconnection,TEST_ONID,102,TEST_SERVICEID);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_NOT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    /* NOTE: E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP will not get
     * notified as listener is already set to NULL */
    IRIS_IMPL_TEST_MOCK_TriggerOnNullXconStop(xconnection);

    impl_stat = Test_WaitIrisDataServEvent(&test_event);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);

    CU_ASSERT_EQUAL(test_event.u.iris_data_serv.event_type,
                    E_IRIS_MPL_DATA_SERVICE_EVENT_TYPE_SERVICE_STOP);

    impl_stat = RNC_TMS_MOCK_WaitForNotifyTMS(&notify_tms_params);
    CU_ASSERT_EQUAL(impl_stat, IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL(notify_tms_params.xconnection, (XCONNECTION) mpl_service_tag);
    CU_ASSERT_EQUAL(notify_tms_params.tms_status, TMS_STATUS_STOP);
    CU_ASSERT_EQUAL(notify_tms_params.tms_pid, TMS_STREAM_PID_1);

    /* We wait a little longer than read interval */
    f_pes_handler_call_count = 0;
    IRIS_IMPL_TEST_SleepMilli(250);
    CU_ASSERT_EQUAL(f_pes_handler_call_count, 0);

    mpl_stat = IRIS_MPL_DATA_SetDataServiceListener(E_IRIS_MPL_DATA_SVC_TYPE_SCD,
                                                    NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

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
static void Test_IrisMplDataSvcEventListenerCb(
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
static void Test_IrisMplDataPesHandler(IRIS_MPL_TAG         user_tag,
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
