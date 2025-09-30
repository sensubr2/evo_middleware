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
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
TEST_TSPUSH_T01_TspushBasicPositiveCase
    S1 : Verifies basic LIVE flow with TSPUSH module in isolation
TEST_TSPUSH_T02_TspushVerifyResetApiFromTsHandler
    S1 : Verifies TSPUSH Reset() API can be called from inside IRIS_MPL_LIVE_TS_HANDLER()
TEST_TSPUSH_T03_TspushVerifyResetApiOutsideTsHandler
    S1 : Verifies that TSPUSH Reset() API can be called outside IRIS_MPL_LIVE_TS_HANDLER() also
*/
/* IRIS_TEST_END */

#include <unistd.h>

/* Unit under test */
#include "iris-mpl-live-swtsp-tspush.h"
#include "iris-mpl-live-injection-mgr.h"

#include "iris-mpl-live-tspush.h"

#include "iris-mpl-live-device.h"

#include "iris-impl-types.h"
#include "iris-impl-api.h"

#include "iris-impl-test-suite.h"

#include "systemitc_api.h"      /* For SYSTEMITC_* */

#include "cdi-mock.h"
#include "iris-impl-test-xcon-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
typedef enum _E_TEST_EVENT_TYPE
{
    E_TEST_EVENT_TYPE_NONE = 0,
    E_TEST_EVENT_TYPE_RESET_DONE_IN_TS_HANDLER,
} E_TEST_EVENT_TYPE;

typedef struct _RESET_DONE_IN_TS_HANDLER_EVENT
{
    IRIS_IMPL_STATUS result;
} RESET_DONE_IN_TS_HANDLER_EVENT;

typedef struct
{
    E_TEST_EVENT_TYPE type;

    union
    {
        RESET_DONE_IN_TS_HANDLER_EVENT reset_in_ts_handler;
    } u;
} TEST_EVENT;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;

static SYSTEMITC_API_QUEUE f_test_event_queue;

INJECTION_MGR_IF f_tspush_if = {0};
INJECTION_MGR_HANDLE f_injmgr_handle = INJECTION_MGR_HANDLE_INVALID;
static int f_tspush_handler_call_count = 0;
static int f_tspush_handler_bytes_processed = 0;
static bool f_do_reset_in_ts_handler = false;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void TEST_TSPUSH_T01_TspushBasicPositiveCase(void);

static void TEST_TSPUSH_T02_TspushVerifyResetApiFromTsHandler(void);

static void TEST_TSPUSH_T03_TspushVerifyResetApiOutsideTsHandler(void);

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
static void TEST_TSPUSH_T04_TspushVerifyScdViaLiveSharingRemux(void);
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

static IRIS_MPL_STATUS Test_TspushHandlerReset(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes);
static IRIS_IMPL_STATUS Test_CheckResetInTsHandler(IRIS_IMPL_STATUS expected_result);
static int32_t GetTestEventTimeout(void);
static IRIS_IMPL_STATUS Test_WaitForEvent(TEST_EVENT *p_test_event);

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
    IRIS_IMPL_STATUS iris_stat;

    sys_stat = SYSTEMITC_API_CreateEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL_FATAL(sys_stat, SYSTEMITC_OK);

    /* To get logging, we need IRIS_IMPL_API_InitSDK() */
    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

static void TestTearDown(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    sys_stat = SYSTEMITC_API_DeleteEventQueue(&f_test_event_queue);
    CU_ASSERT_EQUAL(sys_stat, SYSTEMITC_OK);
}

/* Function to add all tests for Suite06 which verifies iris-mpl-live-swtsp-tspush.c */
CU_ErrorCode IRIS_IMPL_Suite_SwtspTspush(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Test_01: SWTSP TSPUSH Construct and Destruct and basic injection.
         */
        {
            STRINGIZER(TEST_TSPUSH_T01_TspushBasicPositiveCase),
            TEST_TSPUSH_T01_TspushBasicPositiveCase
        },

        {
            STRINGIZER(TEST_TSPUSH_T02_TspushVerifyResetApiFromTsHandler),
            TEST_TSPUSH_T02_TspushVerifyResetApiFromTsHandler
        },

        {
            STRINGIZER(TEST_TSPUSH_T03_TspushVerifyResetApiOutsideTsHandler),
            TEST_TSPUSH_T03_TspushVerifyResetApiOutsideTsHandler
        },

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
        {
            STRINGIZER(TEST_TSPUSH_T04_TspushVerifyScdViaLiveSharingRemux),
            TEST_TSPUSH_T04_TspushVerifyScdViaLiveSharingRemux
        },
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */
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
 * @brief Verifies full positive case LIVE flow with TSPUSH in isolation.
 */
static void TEST_TSPUSH_T01_TspushBasicPositiveCase(void)
{
    IRIS_IMPL_STATUS stat;
    DAI_SESSION_HANDLE dummy_session_handle = (DAI_SESSION_HANDLE) 99;
    uint32_t loop_idx;
    CDI_MOCK_STATS cdi_stats;
    INJMGR_CONFIG_COMP_DATA comp_config = {0};
    INJECTION_MGR_IF tspush = {0};
    INJECTION_MGR_HANDLE injmgr_hdl = INJECTION_MGR_HANDLE_INVALID;
    E_IRIS_MPL_LIVE_COMP_STATUS comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_INVALID;

    TEST_LOG_START();

    CDI_MOCK_ResetStats();

    IRIS_MPL_LIVE_INJMGR_GetClassIF(&tspush);

    for (loop_idx = 0u; loop_idx < 2u; loop_idx++)
    {
        /* NOTE: IRIS_IMPL_API_InitSDK() performs tspush.Init() */

        stat = tspush.Create(dummy_session_handle, &injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        stat = tspush.Configure(injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        stat = tspush.Run(injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
        comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
        comp_config.comp_pid = 1001;
        comp_config.pcr_pid = IRIS_TSPID_INVALID;
        stat = tspush.ConfigComponent(injmgr_hdl, &comp_config);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
        comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
        comp_config.comp_pid = 1002;
        comp_config.pcr_pid = IRIS_TSPID_INVALID;
        stat = tspush.ConfigComponent(injmgr_hdl, &comp_config);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        stat = tspush.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        stat = tspush.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

        if (loop_idx == 0u)
        {
            /* We wait a little longer than Initial Buffering period (200ms) */
            IRIS_IMPL_TEST_SleepMilli(400);

            CDI_MOCK_GetStats(&cdi_stats);
            CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
            CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
        }

        stat = tspush.Stop(injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        if (loop_idx == 0u)
        {
            /* verify that no further data is being read and written after Stop().
             * Even though we do read and write together without processing any
             * action requests such as Stop(), we cannot expect bytes_read to be
             * equal to bytes_written as Stop() will read and free any data in
             * demux output buffer */
            CDI_MOCK_ResetStats();

            /* We wait a little longer than polling interval */
            IRIS_IMPL_TEST_SleepMilli(200);

            CDI_MOCK_GetStats(&cdi_stats);
            CU_ASSERT_EQUAL(cdi_stats.demuxoutput_bytes_read, 0);
            CU_ASSERT_EQUAL(cdi_stats.chunkinput_bytes_written, 0);
        }

        stat = tspush.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

        stat = tspush.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
        CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

        stat = tspush.Free(injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        stat = tspush.Destroy(injmgr_hdl);
        CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

        /* NOTE: IRIS_IMPL_API_TermSDK() performs tspush.Term() */
    }

    TEST_LOG_END();
}

/**
 * @brief Verifies full positive case LIVE flow with TSPUSH in isolation.
 */
static void TEST_TSPUSH_T02_TspushVerifyResetApiFromTsHandler(void)
{
    IRIS_IMPL_STATUS stat;
    DAI_SESSION_HANDLE dummy_session_handle = (DAI_SESSION_HANDLE) 99;
    CDI_MOCK_STATS cdi_stats;
    INJMGR_CONFIG_COMP_DATA comp_config = {0};
    E_IRIS_MPL_LIVE_COMP_STATUS comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_INVALID;
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_FAILURE;

    TEST_LOG_START();

    CDI_MOCK_ResetStats();

    IRIS_MPL_LIVE_INJMGR_GetClassIF(&f_tspush_if);

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(Test_TspushHandlerReset);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    stat = f_tspush_if.Create(dummy_session_handle, &f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = f_tspush_if.Configure(f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = f_tspush_if.Run(f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    comp_config.comp_pid = 1001;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = f_tspush_if.ConfigComponent(f_injmgr_handle, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    comp_config.comp_pid = 1002;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = f_tspush_if.ConfigComponent(f_injmgr_handle, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = f_tspush_if.EnableComponent(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = f_tspush_if.EnableComponent(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    stat = Test_CheckResetInTsHandler(/* expected_result= */ IRIS_IMPL_STATUS_OK);
    CU_ASSERT_EQUAL_FATAL(stat, IRIS_IMPL_STATUS_OK);

    /* verify that some data is being read and written after Reset */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    stat = f_tspush_if.Stop(f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    /* verify that no further data is being read and written after Stop() */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than polling interval */
    IRIS_IMPL_TEST_SleepMilli(200);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_EQUAL(cdi_stats.demuxoutput_bytes_read, 0);
    CU_ASSERT_EQUAL(cdi_stats.chunkinput_bytes_written, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_call_count, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_bytes_processed, 0);

    stat = f_tspush_if.DisableComponent(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    stat = f_tspush_if.DisableComponent(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = f_tspush_if.GetCompStatus(f_injmgr_handle, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = f_tspush_if.Free(f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = f_tspush_if.Destroy(f_injmgr_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

/**
 * @brief Verifies full positive case LIVE flow with TSPUSH in isolation.
 */
static void TEST_TSPUSH_T03_TspushVerifyResetApiOutsideTsHandler(void)
{
    IRIS_IMPL_STATUS stat;
    DAI_SESSION_HANDLE dummy_session_handle = (DAI_SESSION_HANDLE) 99;
    CDI_MOCK_STATS cdi_stats;
    INJMGR_CONFIG_COMP_DATA comp_config = {0};
    INJECTION_MGR_IF tspush_if = {0};
    INJECTION_MGR_HANDLE injmgr_hdl = INJECTION_MGR_HANDLE_INVALID;
    E_IRIS_MPL_LIVE_COMP_STATUS comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_INVALID;
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_FAILURE;

    TEST_LOG_START();

    CDI_MOCK_ResetStats();

    IRIS_MPL_LIVE_INJMGR_GetClassIF(&tspush_if);

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(Test_TspushHandlerReset);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    stat = tspush_if.Create(dummy_session_handle, &injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush_if.Configure(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush_if.Run(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    comp_config.comp_pid = 1001;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = tspush_if.ConfigComponent(injmgr_hdl, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    comp_config.comp_pid = 1002;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = tspush_if.ConfigComponent(injmgr_hdl, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush_if.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush_if.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    stat = tspush_if.Reset(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    /* verify that some data is being read and written after Reset */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);
    CU_ASSERT_TRUE(f_tspush_handler_call_count > 0);

    stat = tspush_if.Stop(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    /* verify that no further data is being read and written after Stop() */
    CDI_MOCK_ResetStats();
    f_tspush_handler_call_count = 0;
    f_tspush_handler_bytes_processed = 0;

    /* We wait a little longer than polling interval */
    IRIS_IMPL_TEST_SleepMilli(200);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_EQUAL(cdi_stats.demuxoutput_bytes_read, 0);
    CU_ASSERT_EQUAL(cdi_stats.chunkinput_bytes_written, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_call_count, 0);
    CU_ASSERT_EQUAL(f_tspush_handler_bytes_processed, 0);

    stat = tspush_if.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    stat = tspush_if.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush_if.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush_if.Free(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush_if.Destroy(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    mpl_stat = IRIS_MPL_LIVE_SetTsDataProcessHandler(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_END();
}

#ifdef IRIS_DATA_VIA_LIVE_SHARING_REMUX
/**
 * @brief Verifies SCD via live sharing remux data collection.
 */
static void TEST_TSPUSH_T04_TspushVerifyScdViaLiveSharingRemux(void)
{
    IRIS_IMPL_STATUS stat;
    DAI_SESSION_HANDLE dummy_session_handle = (DAI_SESSION_HANDLE) 99;
    CDI_MOCK_STATS cdi_stats;
    INJMGR_CONFIG_COMP_DATA comp_config = {0};
    INJECTION_MGR_IF tspush = {0};
    INJECTION_MGR_HANDLE injmgr_hdl = INJECTION_MGR_HANDLE_INVALID;
    E_IRIS_MPL_LIVE_COMP_STATUS comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_INVALID;
    IRIS_MPL_TAG service_tag = 0x100;
    int filter_device_handle = 0;
    uint8_t scd_byte[5*188];
    uint32_t actual_bytes_read = 0;

    TEST_LOG_START();

    CDI_MOCK_ResetStats();

    IRIS_MPL_LIVE_INJMGR_GetClassIF(&tspush);

    /* NOTE: IRIS_IMPL_API_InitSDK() performs tspush.Init() */

    CDI_MOCK_SetScdViaLiveSharingRemux (1);
    IRIS_IMPL_TEST_MOCK_SetLiveSubstitutionAvailable (1);

    stat = tspush.Create(dummy_session_handle, &injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush.Configure(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush.Run(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_VIDEO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_VIDEO_MPEG4_AVC;
    comp_config.comp_pid = 1001;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = tspush.ConfigComponent(injmgr_hdl, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_config.comp_type = E_IRIS_MPL_COMP_TYPE_AUDIO;
    comp_config.comp_encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3;
    comp_config.comp_pid = 1002;
    comp_config.pcr_pid = IRIS_TSPID_INVALID;
    stat = tspush.ConfigComponent(injmgr_hdl, &comp_config);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = IRIS_MPL_LIVE_DEVICE_ConfigureSCDPES(
                                        service_tag,
                                        2056,
                                        &filter_device_handle);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = tspush.EnableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    /* We wait a little longer than Initial Buffering period (200ms) */
    IRIS_IMPL_TEST_SleepMilli(400);

    CDI_MOCK_GetStats(&cdi_stats);
    CU_ASSERT_TRUE(cdi_stats.demuxoutput_bytes_read > 0);
    CU_ASSERT_TRUE(cdi_stats.chunkinput_bytes_written > 0);

    stat = tspush.Stop(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    /* In loop 0, we Stop only after Initial Buffering done. Here we can
     * expect bytes_read to be equal to bytes_written as we do read and
     * write together without processing any action requests such as Stop */
    CDI_MOCK_GetStats(&cdi_stats);

    stat = IRIS_MPL_LIVE_DEVICE_ReadSCDPES(
                                    (5*188),
                                    scd_byte,
                                    &actual_bytes_read);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);
    printf ("\nactual_bytes_read %u\n", actual_bytes_read);

    CU_ASSERT_TRUE(actual_bytes_read > 0);

    stat = tspush.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING);

    stat = tspush.DisableComponent(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_VIDEO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    comp_status = tspush.GetCompStatus(injmgr_hdl, E_IRIS_MPL_COMP_TYPE_AUDIO);
    CU_ASSERT_EQUAL(comp_status, E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED);

    stat = IRIS_MPL_LIVE_DEVICE_CloseSCDPES(service_tag);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush.Free(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    stat = tspush.Destroy(injmgr_hdl);
    CU_ASSERT_EQUAL(stat, IRIS_IMPL_STATUS_OK);

    CDI_MOCK_SetScdViaLiveSharingRemux (0);
    IRIS_IMPL_TEST_MOCK_SetLiveSubstitutionAvailable (0);

    /* NOTE: IRIS_IMPL_API_TermSDK() performs tspush.Term() */

    TEST_LOG_END();
}
#endif /* IRIS_DATA_VIA_LIVE_SHARING_REMUX */

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static IRIS_MPL_STATUS Test_TspushHandlerReset(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes)
{
    TEST_EVENT test_event;

    f_tspush_handler_call_count++;
    f_tspush_handler_bytes_processed +=
                (p_live_src_buf->buffer_size + p_live_src_buf->buffer_size_aux);

    if (f_do_reset_in_ts_handler)
    {
        IRIS_IMPL_STATUS wrap_stat = f_tspush_if.Reset(f_injmgr_handle);
        if (!IRIS_SYSTEM_STATUS_IS_OK(wrap_stat))
        {
            TEST_LOG_FATAL("INJECTION_MGR_IF::Reset() FAILED");
        }

        test_event.type = E_TEST_EVENT_TYPE_RESET_DONE_IN_TS_HANDLER;
        test_event.u.reset_in_ts_handler.result = wrap_stat;
        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_test_event_queue,
                                        test_event.type,
                                        &test_event, sizeof(test_event))))
        {
            TEST_LOG_FATAL("SYSTEMITC_API_PostEvent(RESET_DONE_IN_TS_HANDLER) FAILED");
        }

        f_do_reset_in_ts_handler = false;
    }

    *p_injected_bytes = 0u;

    return IRIS_MPL_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Test_CheckResetInTsHandler(IRIS_IMPL_STATUS expected_result)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    TEST_EVENT test_event = {0};

    f_do_reset_in_ts_handler = true;

    if (!IRIS_SYSTEM_STATUS_IS_OK(Test_WaitForEvent(&test_event)))
    {
        TEST_LOG_ERROR("Test_WaitForEvent(RESET_DONE_IN_TS_HANDLER) FAILED");
    }
    else if (E_TEST_EVENT_TYPE_RESET_DONE_IN_TS_HANDLER != test_event.type)
    {
        TEST_LOG_ERROR("test_event.type: expected %d, actual %d",
                    E_TEST_EVENT_TYPE_RESET_DONE_IN_TS_HANDLER,
                    test_event.type);
    }
    else if (expected_result != test_event.u.reset_in_ts_handler.result)
    {
        TEST_LOG_ERROR("reset_in_ts_handler.result: expected 0x%08X, actual 0x%08X",
                    expected_result, test_event.u.reset_in_ts_handler.result);
    }
    else
    {
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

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
static IRIS_IMPL_STATUS Test_WaitForEvent(TEST_EVENT *p_test_event)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS sys_stat;
    uintptr_t event_type;
    size_t payload_size = sizeof(TEST_EVENT);

    sys_stat = SYSTEMITC_API_PendEvent(&f_test_event_queue, GetTestEventTimeout());
    if (SYSTEM_STATUS_IS_OK(sys_stat))
    {
        sys_stat = SYSTEMITC_API_ReadEvent(&f_test_event_queue, &event_type,
                                    (void*) p_test_event, &payload_size);
        if (!SYSTEM_STATUS_IS_OK(sys_stat))
        {
            TEST_LOG_WARN("SYSTEMITC_API_ReadEvent failed with status 0x%X", sys_stat);
        }
        else
        {
            ret_stat = IRIS_IMPL_STATUS_OK;
        }
    }
    else
    {
        TEST_LOG_WARN("SYSTEMITC_API_PendEvent failed with status 0x%X", sys_stat);
    }

    return ret_stat;
}

/* EOF */
