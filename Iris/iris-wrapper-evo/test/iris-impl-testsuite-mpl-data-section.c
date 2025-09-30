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

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_T01_VerifyUserDefinedFilterBasicCase
    S1 : Register MpegSectionHandler with filter as E_IRIS_MPEG_SECTION_FILTER_TYPE_USER_DEFINED and ensure notification is received on valid section data
    S2 : UnRegister MpegSectionHandler and ensure that no further notifications received
*/
/* IRIS_TEST_END */

/* Unit under test */
#include "iris-mpl-data-section.h"

#include "iris-impl-types.h"
#include "iris-impl-api.h"

#include "iris-impl-test-suite.h"

#include "systemitc_api.h"      /* For SYSTEMITC_* */

#include "core-dbman-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define PLAYER_TEST_EVENT_TIMEOUT_MS        (2000u)
#define PLAYER_TEST_EVENT_LONG_TIMEOUT_MS   (15000u)

typedef enum _E_PLAYER_TEST_EVENT_TYPE
{
    E_PLAYER_TEST_EVENT_TYPE_NONE = 0,
    E_PLAYER_TEST_EVENT_TYPE_SWTSP_CB_CALLED,
} E_PLAYER_TEST_EVENT_TYPE;

typedef struct
{
    E_PLAYER_TEST_EVENT_TYPE type;

    union
    {
        int reserved;
    } u;
} PLAYER_TEST_EVENT;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;

static SYSTEMITC_API_QUEUE f_player_test_queue;

static int f_section_handler_call_count = 0;
static uint8_t* f_p_last_rcvd_sect_buf;
static uint32_t f_last_rcvd_sect_len;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_T01_VerifyUserDefinedFilterBasicCase(void);

static void Test_MplMpegSectionHandler(IRIS_MPL_TAG user_tag,
                                    uint8_t* p_section_buffer,
                                    uint32_t section_length);
static void CreateSection(uint8_t* p_section_buffer, uint32_t section_length);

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

    sys_stat = SYSTEMITC_API_CreateEventQueue(&f_player_test_queue);
    CU_ASSERT_EQUAL_FATAL(sys_stat, SYSTEMITC_OK);

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

static void TestTearDown(void)
{
    SYSTEM_STATUS sys_stat;
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);

    sys_stat = SYSTEMITC_API_DeleteEventQueue(&f_player_test_queue);
    CU_ASSERT_EQUAL(sys_stat, SYSTEMITC_OK);
}

/* Function to add all tests for Suite06 which verifies iris-mpl-live-swtsp-tspush.c */
CU_ErrorCode IRIS_IMPL_Suite_MplDataSection(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Test_01: Verify filtering using E_IRIS_MPEG_SECTION_FILTER_TYPE_USER_DEFINED
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_T01_VerifyUserDefinedFilterBasicCase),
            IRIS_IMPL_TEST_T01_VerifyUserDefinedFilterBasicCase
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
 * @brief Verify filtering using E_IRIS_MPEG_SECTION_FILTER_TYPE_USER_DEFINED.
 */
static void IRIS_IMPL_TEST_T01_VerifyUserDefinedFilterBasicCase(void)
{
    IRIS_MPL_STATUS mpl_stat;
    IRIS_MPL_TAG live_service_tag = (IRIS_MPL_TAG) 1;
    IRIS_MPL_MPEG_SECTION_FILTER_PARAMS filter_params = {0};
    uint8_t test_section_buff[1024] = {0};

    TEST_LOG_START();

    filter_params.filter_type = E_IRIS_MPEG_SECTION_FILTER_TYPE_USER_DEFINED;

    mpl_stat = IRIS_MPL_DATA_RegisterMpegSectionHandler(live_service_tag,
                                            &filter_params,
                                            Test_MplMpegSectionHandler,
                                            (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* If there is no valid section data, we will not get notification */
    CORE_DBMAN_MOCK_NotifySection(NULL, 0u);
    CU_ASSERT_EQUAL(f_section_handler_call_count, 0);

    CreateSection(test_section_buff, 384);
    CORE_DBMAN_MOCK_NotifySection(test_section_buff, sizeof(test_section_buff));
    CU_ASSERT_EQUAL(f_section_handler_call_count, 1);
    CU_ASSERT_EQUAL(f_p_last_rcvd_sect_buf, test_section_buff);
    CU_ASSERT_EQUAL(f_last_rcvd_sect_len, 384);

    mpl_stat = IRIS_MPL_DATA_UnRegisterMpegSectionHandler(live_service_tag,
                                            Test_MplMpegSectionHandler,
                                            (IRIS_MPL_TAG) NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /* After UnRegister, we should not get section notification */
    CORE_DBMAN_MOCK_NotifySection(test_section_buff, sizeof(test_section_buff));
    CU_ASSERT_EQUAL(f_section_handler_call_count, 1);

    TEST_LOG_END();
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void Test_MplMpegSectionHandler(IRIS_MPL_TAG user_tag,
                                    uint8_t* p_section_buffer,
                                    uint32_t section_length)
{
    TEST_LOG_MIL("Received SECTION at %p with length %u",
                p_section_buffer, section_length);

    f_p_last_rcvd_sect_buf = p_section_buffer;
    f_last_rcvd_sect_len = section_length;
    f_section_handler_call_count++;
}

/*---------------------------------------------------------------------------*/
static void CreateSection(uint8_t* p_section_buffer, uint32_t section_length)
{
    section_length -= 3;    /* TableID and SectionLen fields not included */

    /* SectionLength encoded as 12 bits */
    p_section_buffer[1] = (section_length >> 8) & 0x0F;
    p_section_buffer[2] = (section_length & 0xFF);
}

/* EOF */
