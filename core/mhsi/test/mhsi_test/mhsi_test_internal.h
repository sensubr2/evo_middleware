/*****************************************************************************
 *  File name : mhsi_test_internal.h
 *  Purpose   : This file contains common declarations for MHSI Cunit.
 *
 *
 *****************************************************************************/

#ifndef __INC_MHSI_TEST_INTERNAL__
#define __INC_MHSI_TEST_INTERNAL__

/* ANSI */
#include "stdio.h"
#include "CUError.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

#include "apimhc.h"
#include "apimhsi_search.h"

#include "semaphore.h"

#define MHSI_CUNIT_LOG 1 /* BB: added for testing - to be removed */
#ifdef MHSI_CUNIT_LOG
#define MHSI_CUNIT_LOG_DECLARE_FN(function)     DIAG_DECLARE_FUNCTION(function)
#define MHSI_CUNIT_LOG_FN_ENTRY()               DIAG_LOG_FN_ENTRY(MHSI_CUNIT_LOG_ID)
#define MHSI_CUNIT_LOG_FN_EXIT(status)          DIAG_LOG_FN_EXIT(MHSI_CUNIT_LOG_ID, status)
#define MHSI_CUNIT_LOG_INFO(message)            DIAG_LOG_INFO(MHSI_CUNIT_LOG_ID, message)
#define MHSI_CUNIT_LOG_ERR(message)             DIAG_LOG_ERROR(MHSI_CUNIT_LOG_ID, message)
#else
#define MHSI_CUNIT_LOG_DECLARE_FN(function)
#define MHSI_CUNIT_LOG_FN_ENTRY()
#define MHSI_CUNIT_LOG_FN_EXIT(status)
#define MHSI_CUNIT_LOG_INFO(message)
#define MHSI_CUNIT_LOG_ERR(message)
#endif

#define MHSI_CUNIT_LOG_ID                       g_mhsi_cunit_logging_id
#define MHSI_CUNIT_STATUS_OK                    (0x00)
#define MHSI_CUNIT_STATUS_NOT_OK                (0x01)
#define MHSI_CUNIT_STATUS_ALREADY_INITIALIZED   (0x02)
#define MHSI_CUNIT_STATUS_UNINITILIZED          (0x03)


typedef uint32_t MHSI_CUNIT_STATUS;

typedef struct MHSI_CUNIT_TASK_CFG_PARAM
{
    uint32_t    task_priority;          /* mhsi cunit task priority */
    uint32_t    task_stack_size;        /* mhsi cunit stack size */
    uint32_t    max_payload_size;       /* mhsi cunit max payload size */
    uint16_t    application_pid;        /* application pid */
    uint8_t     application_id;         /* application id */
}MHSI_CUNIT_TASK_CFG_PARAM;


extern MHSI_API_STATE_CHANGE_CALLBACK  mhsi_test_state_change_callback;

#define MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num) snprintf(cunit_suite_no, sizeof(cunit_suite_no), "suite%d", suite_num);

#define MHSI_CUNIT_EVENT                    (0x48000000 + 0x35)
#define MHSI_CUNIT_TRIGGER_SUITE_EVENT      (0x48000000 + 0x36)

#define MHSI_CUNIT_TEMP_XCONNECTION         (02)    /* currently hardcoding the value, check for need to change later */
#define MHSI_CUNIT_LANGUAGE_PREF_1          "eng"   /* first preference language */
#define MHSI_CUNIT_LANGUAGE_PREF_2          "hin"   /* second preference language */
#define MHSI_CUNIT_SYSTEM_ALARM_IN_MSECS    (60000) /* 240000msecs = 240secs = 4mins */

#define TEST_SEARCH_GET_ITEMS             (100)         /* Number of search results to be displayed if available */
#define TEST_SEARCH_INDEX                 (0)
#define TEST_INPUT_TEXT_LENGTH            (0)           /* When search is performed based on date and time input text length should be 0  */
#define TEST_SEARCH_INFO_START_DATE_TIME  (1297177200)  /* Start Date and Time in EPOCH format to search events */

#define S2_TC7_UPDATE_NOTIFICATION_COUNT    (14)         /* Update Notification count for TestCase7 in Suite2 */
#define S2_TC8_UPDATE_NOTIFICATION_COUNT    (2)         /* Update Notification count for TestCase8 in Suite2 */
#define S2_TC9_UPDATE_NOTIFICATION_COUNT    (1)         /* Update Notification count for TestCase9 in Suite2 */
#define S2_TC18_UPDATE_NOTIFICATION_COUNT   (3)         /* Update Notification count for TestCase18 in Suite2 */
#define S2_TC19_UPDATE_NOTIFICATION_COUNT   (11)        /* Update Notification count for TestCase19 in Suite2 */
#define S2_TC20_UPDATE_NOTIFICATION_COUNT   (3)         /* Update Notification count for TestCase20 in Suite2 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 *
 *  For the definitions of each of these macros please look at the
 *  associated C-Unit header file definitions.
 *
 *  Note that these macro's replace the C-Unit definitions and are the only ones
 *  we have agreed to use from the C-Unit set of test macro's.
 *
 ******************************************************************************/
#define TEST_ASSERT_EQUAL(actual, expected)                                 \
    do{                                                                     \
        if((actual) != (expected))                                          \
        {                                                                   \
            /*printf("TEST_ASSERT_EQUAL: %s:%u\n\tCU_ASSERT_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);*/ \
            MHSI_CUNIT_LOG_ERR(("TEST_ASSERT_EQUAL [%s(0x%x), %s(0x%x)] FAILED", #actual, (actual), #expected, (expected))); \
        }                                                                   \
        CU_ASSERT_EQUAL((actual), (expected));                              \
    }while(0)

#define TEST_ASSERT_PTR_EQUAL(actual, expected)                             \
    do{                                                                     \
        if(actual != expected)                                              \
        {                                                                   \
            /*printf("TEST_ASSERT_PTR_EQUAL: %s:%u\n\tCU_ASSERT_PTR_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);*/ \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_PTR_EQUAL:[%s(0x%x), %s(0x%x)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_PTR_EQUAL(actual, expected);                              \
    }while(0)

#define TEST_ASSERT_NOT_EQUAL(actual, expected)                             \
    do{                                                                     \
        if(actual == expected)                                              \
        {                                                                   \
            /*printf("TEST_ASSERT_NOT_EQUAL: %s:%u\n\tCU_ASSERT_NOT_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);*/ \
            MHSI_CUNIT_LOG_ERR(("TEST_ASSERT_NOT_EQUAL:[%s(0x%x), %s(0x%x)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_NOT_EQUAL(actual, expected);                              \
    }while(0)

#define TEST_ASSERT_STRING_EQUAL(actual, expected)                          \
    do{                                                                     \
        if(strcmp((const char*)actual, (const char*)expected) != 0)         \
        {                                                                   \
            /*printf("TEST_ASSERT_STRING_EQUAL: %s:%u\n\tCU_ASSERT_STRING_EQUAL(%s(%s), %s(%s))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);*/ \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_STRING_EQUAL:[%s(%s), %s(%s)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_STRING_EQUAL(actual, expected);                           \
    }while(0)

#define TEST_ASSERT_NSTRING_EQUAL(actual, expected, count)                  \
    do{                                                                     \
        if(strncmp((const char*)actual, (const char*)expected, (size_t)count) != 0) \
        {                                                                   \
            /*printf("TEST_ASSERT_NSTRING_EQUAL: %s:%u\n\tCU_ASSERT_NOT_EQUAL(%s(%s), %s(%s))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);*/ \
            MHSI_CUNIT_LOG_INFO(("TEST_ASSERT_NSTRING_EQUAL:[%s(%s), %s(%s)]", #actual, actual, #expected, expected)); \
        }                                                                   \
        CU_ASSERT_NSTRING_EQUAL(actual, expected, count);                   \
    }while(0)

#define TEST_PASS(msg)                                                      \
    do                                                                      \
    {                                                                       \
        /*printf("TEST_PASS: %s:%u\n\tCU_PASS(%s)\n", __FILE__, __LINE__, msg);*/ \
        MHSI_CUNIT_LOG_INFO(("TEST_PASS:[%s]", msg));                       \
        CU_PASS(msg);                                                       \
    }while(0)

#define TEST_FAIL(msg)                                                      \
    do                                                                      \
    {                                                                       \
        /*printf("TEST_FAIL: %s:%u\n\tCU_FAIL(%s)\n", __FILE__, __LINE__, msg);*/ \
        MHSI_CUNIT_LOG_INFO(("TEST_FAIL:[%s]", msg));                       \
        CU_FAIL(msg);                                                       \
    }while(0)



extern uint32_t g_mhsi_cunit_logging_id;

typedef void(*TEST_SYS_ALARM_CALLBACK)(void);

typedef MHSI_CUNIT_STATUS (*TEST_MHSI_OPEN_MODULE_BY_NAME)(void);

/* Structures to pas acquisition info for Config Acquisition. */
typedef struct TEST_MHSI_ACQUISITION_CONFIG
{
    uint32_t pid;
    uint32_t max_depth_hours;
    uint32_t min_depth_hours;
    MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO *sched_acqu_info;
} TEST_MHSI_ACQUISITION_CONFIG;

typedef struct TEST_MHSI_START_PARAMS
{
   MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener;
   TEST_MHSI_ACQUISITION_CONFIG    *acqu_config;
   const char *                    preferred_si_language;
   MHSI_API_SERVICE_ACQUISITION_LISTENER  svc_acquisition_listener;
} TEST_MHSI_START_PARAMS;

typedef struct TEST_LAST_EVT_WITH_OFFSET_API_TAG
{
    bool is_test_enable;
    uint16_t offset;
    MHSI_API_EVENT_BASIC_INFO evt_basic_info;
}TEST_LAST_EVT_WITH_OFFSET_API;

typedef void (*TEST_MHSI_CUNIT_EVENT_INFO_EX_INIT)(void);

void MHSI_CUNIT_Run_Tests(void);
void MHSI_CUNIT_Set_Result_Format(char* test_suite_no);
void MHSI_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);
bool MHSI_CUNIT_AddTestSuite(uint32_t no_of_suites, uint32_t suite_from, uint32_t suite_to);
MHSI_CUNIT_STATUS MHSI_CUNIT_PostEventToMhsiCunitTask(  uint32_t event,
                                                        const void* payload,
                                                        uint32_t payload_length);

/* common declarations */
void Test_MHSIStateChangeCallback(MHSI_API_STATE mhsi_api_state);
void Test_MHSIScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info);
SYSTEM_STATUS Test_MHSISetSysAlarmAndCallback(TEST_SYS_ALARM_CALLBACK alarm_callback_func_ptr,
                                                uint32_t time_out_in_msecs);

void Test_MHSIServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info);

void S5_TC1_SysAlarmCallbackOnMhsiApiStart(void);
void S5_TC1_SysAlarmCallbackOnMhsiApiStop(void);
MHSI_CUNIT_STATUS Test_TakeActionOnCompleteNotification(void);
MHSI_CUNIT_STATUS Test_TakeActionOnStoppedNotification(void);
void Test_TakeActionOnTimeOutNotification(void);

MHSI_CUNIT_STATUS Test_MHSIMonitorModuleS2TC27Cfg(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameS2TC27Cfg1(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameS2TC27Cfg2(void * arg, uint32_t arg_num);
MHSI_API_STATUS Test_mhsi_partition_GetEventList(void);
void Test_Updates_AddServiceLineup(void);

/* suite declarations */
CU_ErrorCode MHSI_CUNIT_SuiteInit(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_SuiteQuery(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite4_SinglePath(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_SuiteRelSearch(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_ConfigAcqusition(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_ServiceInformation(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_SeriesInfo(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite4_DualPath(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_Partition(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_XsiServiceKey(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_PartialEventList(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_ShowEventList(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_RelSearch_AZ(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_RelSearch_AZAdult(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_ServiceList(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_UpdatesAndPartition(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_Test_SercviceGroupList(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_Test_PriceInfo(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_DepndcyNotfcn(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_SuiteRel_Search_AlternateEvents(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_PartialUpdates(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_LanguageChange(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_DynamicConfig(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_Miscellaneous(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_SuiteTerm(uint32_t suite_num);
CU_ErrorCode MHSI_CUINT_SuiteMissingSegments(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_Suite_EventInfoEx(uint32_t suite_num,
                                          char     *suite_name,
                                          TEST_MHSI_CUNIT_EVENT_INFO_EX_INIT suite_init);
MHSI_CUNIT_STATUS Suite1_TestcaseTermCfg(void);
MHSI_API_STATUS Test_MHSIRunLevelShutdown(void);
void SuiteMissingSegments_TestCase_FirstSegment_EventMissing(void);
void SuiteMissingSegments_TestCase_FirstSegment_StringMissing(void);
void SuiteMissingSegments_TestCase_ThirdSegment_EventMissing(void);
void SuiteMissingSegments_TestCase_ThirdSegment_StringMissing(void);
void SuiteMissingSegments_TestCase_LastSegment_EventMissing(void);
void SuiteMissingSegments_TestCase_LastSegment_StringMissing(void);
void SuiteMissingSegments_TestCase_GroupDBMissing(void);
MHSI_CUNIT_STATUS Test_MHSI_RootedClient_CreateSessionCfg(void);
MHSI_API_STATUS Test_MHSI_SchInfoListConfigAndStart(TEST_MHSI_START_PARAMS *params);
void* MOCK_MHC_MemMalloc(uint32_t size);
void MOCK_MHC_MemFree(void * ptr);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC2(void);

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC1(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC3(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC4(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC5(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC6(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC7(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_FirstSegmentCfg_TC1(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_FirstSegmentCfg_TC2(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_ThirdSegmentCfg_TC1(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_ThirdSegmentCfg_TC2(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_LastSegmentCfg_TC1(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_LastSegmentCfg_TC2(void);
MHSI_CUNIT_STATUS SuiteMissingSegments_GroupDBCfg(void);
void Suite4_Init_SinglePath(void);
void Suite4_Init_DualPath(void);

void TEST_example_CheckInfo( MHSI_API_OUTPUT_EVENT_EX *output_events );

void MHSI_Test_BB_RemoveSvcBinxmlSupport(uint32_t service_db_flag_bits,
                                         uint32_t service_group_db_flag_bits);
void MHSI_Test_BB_RestoreSvcBinxmlSupport(void);

void  TEST_TestCase_GetAllServiceInformation(void);
void  TEST_TestCase_GetOfferIDServiceInformation(void);
void  TEST_TestCase_GetURIServiceInformation(void);
void  TEST_TestCase_GetFlagsServiceInformation(void);
void TEST_TestCase_GetOfferIdURIServiceInformation(void);
void  TEST_TestCase_GetServiceInformationInMHSISuspend(void);
void  TEST_TestCase_GetServiceInformationInvalidID(void);
void  TEST_TestCase_GetServiceInformationInvalidInput(void);
void  TEST_TestCase_GetServiceInformationMemNotEnough(void);
void  TEST_TestCase_SvcListGetServiceQueryInformation(void);

void ServiceList_TestCase_StopMHSI(void);
void ServiceList_Config_RestartMHSI(void);
void  TEST_TestCase_SvcListGetAllServiceInformation(void);



/* testcase declarations */
void SuiteQuery_TestCase_GetEventInfo(void);
void Suite1_TestCase_1(void);
void Suite1_TestCase_2(void);
void Suite1_TestCase_3(void);

/* suite init and clean-up declarations */
int SuiteCommonInitFunc(void);
int SuiteCommonCleanUpFunc(void);

int SuiteInit_Init_Func(void);
int SuiteInit_CleanUp_Func(void);

int Test_ShowEventList_SuiteInit(void);
int Test_ShowEventList_SuiteTerm(void);

int Test_PriceInfo_SuiteInit(void);
int Test_PriceInfo_SuiteTerm(void);

int Test_ServiceGroupList_SuiteInit(void);
int Test_ServiceGroupList_SuiteTerm(void);
/***********/
MHSI_CUNIT_STATUS   Suite1_TestcaseInitCfg(void);
MHSI_CUNIT_STATUS   Test_MHSIInitCfg(void);
MHSI_CUNIT_STATUS Test_MHSITermCfg(void);
MHSI_CUNIT_STATUS Test_MHSIDestroyClientCfg(void);
MHSI_CUNIT_STATUS   Test_MHSICreateClientCfg(void);
MHSI_API_STATUS     Test_MHSIRunLevelRequestAndInit(void);
void                SuiteInit_TestCase_Init(void);
void                SuiteInit_TestCase_Term(void);

void                Suite2_TestCase_1(void);
void                Suite2_TestCase_2(void);
void                Suite2_TestCase_3(void);
void                Suite2_TestCase_4(void);
void                Suite2_TestCase_5(void);
void                Suite2_TestCase_6(void);
MHSI_CUNIT_STATUS   Suite2_Testcase1Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase8Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase9Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase15Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase16Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase18Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase19Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase21Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase22Cfg(void);
MHSI_CUNIT_STATUS   Suite2_Testcase27Cfg(void);



MHSI_CUNIT_STATUS   Test_MHSICreateSessionCfg(void);
MHSI_CUNIT_STATUS   Test_MHSIDeleteModuleCfg(void);
MHSI_CUNIT_STATUS   Test_MHSIAssignConnCfg(void);
MHSI_CUNIT_STATUS   Test_MHSIDestroySessionCfg(void);
MHSI_CUNIT_STATUS   Test_MHSIOpenModuleByNameCfgS2TC1(void);
MHSI_API_STATUS     Test_MHSISchInfoListDefaultConfigAndStart(const char* preferred_si_language);
void Test_MHSISearchStateCallback(MHSI_API_SEARCH_HANDLE search_handle,
                                             MHSI_API_SEARCH_STATUS search_status);
MHSI_API_STATUS Test_MHSIStartSearchInput(MHSI_QC_SEARCH_ELEM_BASIC_EVENT *basic_event_info,
                               MHSI_API_EVENT_OUTPUT *event_output_event,
                               MHSI_API_SEARCH_CRITERIA *search_criteria);
void Test_MHSISearchCriteria(MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria, MHSI_API_SEARCH_RESULT *search_results);



uint32_t Suite2_Init_Func(void);
uint32_t Suite2_CleanUp_Func(void);
MHSI_CUNIT_STATUS Common_TestcaseCfg(void);
MHSI_CUNIT_STATUS Relative_TestcaseCfg(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfg(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC8(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC9(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC15(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC16(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC18(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC19(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC21(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgS2TC22(void);
MHSI_CUNIT_STATUS ConfigAcquisition_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name);




MHSI_CUNIT_STATUS Test_MHSICloseModuleCfg(void);
void Suite2_TestCase_7(void);
void Suite2_TestCase_8(void);
void Suite2_TestCase_9(void);
void Suite2_TestCase_12(void);
void Suite2_TestCase_13(void);
void Suite2_TestCase_14(void);
void Suite2_TestCase_15(void);
void Suite2_TestCase_16(void);
void Suite2_TestCase_18(void);
void Suite2_TestCase_19(void);
void Suite2_TestCase_20(void);
void Suite2_TestCase_21(void);
void Suite2_TestCase_22(void);
void Suite2_TestCase_23(void);
void Suite2_TestCase_27(void);





MHSI_CUNIT_STATUS Test_MHSISetLangCode(uint8_t* preferred_si_language);
MHSI_CUNIT_STATUS Test_MHSIGetLangCode(uint8_t* preferred_si_language_code);
MHSI_CUNIT_STATUS Test_MHSILangCodeCompare(uint8_t* preferred_si_lang_code_comp);
MHSI_API_STATUS Test_MHSIGetEventInformationInput(MHSI_API_EVENT_INPUT_DATE_TIME *event_input_date, MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria);
void Test_mhsi_ConfigAcq_VerifyDepthAcquired(uint32_t depth,
                                             char    *dir_db_path,
                                             MHSI_API_SERVICE_REF *service_ref);
void Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(uint32_t depth,
                                                     char    *dir_db_path,
                                                     MHSI_API_SERVICE_REF *service_ref);
void Test_MHSISvcServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *service_acquisition_info);

#define MHSI_TEST_CONFIG_FILE        "mhsi_test.cfg"
/*!
 * Memory section name inside MHSI TEST config file
 */
#define MHSI_TEST_MEMORY_POOL_SECTION_NAME ("MHSI_TEST_MEMORY_CONFIGURATION")

#define MHSI_TEST_MEMORY_POOL_NAME         ("MHSI_TEST_POOL_NAME")

#define MHSI_TEST_MEMORY_POOL_SIZE         ("MHSI_TEST_POOL_SIZE")

/*!
 * Mem Pool pointer for MHSI Test. This pool will be used by MHSI Test.
 */

void* MHSI_Test_MemMalloc(uint32_t size);
void MHSI_Test_MemFree(void *ptr);

MHSI_API_STATUS MHSI_Test_CreateMemPool(void);

MHSI_API_STATUS MHSI_Test_DestroyMemPool(void);

#endif /*__INC_MHSI_TEST_INTERNAL__*/
