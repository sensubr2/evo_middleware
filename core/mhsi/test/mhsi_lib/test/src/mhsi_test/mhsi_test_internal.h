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
#include <time.h>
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

#define MHSI_CUNIT_OWN_PARTITION		0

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

void Test_MHSIServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info);


/* suite declarations */
CU_ErrorCode MHSI_CUNIT_SuiteInit(uint32_t suite_num);
CU_ErrorCode MHSI_CUNIT_SuiteTerm(uint32_t suite_num);
MHSI_CUNIT_STATUS Suite1_TestcaseTermCfg(void);
MHSI_API_STATUS Test_MHSIRunLevelShutdown(void);

/* suite init and clean-up declarations */
int SuiteCommonInitFunc(void);
int SuiteCommonCleanUpFunc(void);

int SuiteInit_Init_Func(void);
int SuiteInit_CleanUp_Func(void);

int Test_ServiceGroupList_SuiteInit(void);
int Test_ServiceGroupList_SuiteTerm(void);
/***********/
MHSI_CUNIT_STATUS   Suite1_TestcaseInitCfg(void);
MHSI_API_STATUS     Test_MHSIRunLevelRequestAndInit(void);
void                SuiteInit_TestCase_Init(void);
void                SuiteInit_TestCase_Term(void);

/* {{{ Test suit1 testcase declartion */
void SuiteInit_TestCase_ServiceLineup( void );
void SuiteInit_TestCase_SwitchLanguageToEnglish(void);
void SuiteInit_TestCase_ExtractEventInfo(void);
/* }}} */

/* {{{ Test suit2 testcase declartion */
CU_ErrorCode MHSI_CUNIT_ScheduleAquisition(uint32_t suite_num);
MHSI_API_STATUS TEST_SUITE_API_PrintScheduleInfo( void );
/* }}} */

/* {{{ Test suit3 testcase declartion */
void MHSI_CUNIT_LANG_CHANGE_TestCase_SwitchLanguage( void );
CU_ErrorCode MHSI_CUNIT_SuiteLanguageChange(uint32_t suite_num);
void MHSI_CUNIT_TestCase_SwitchLanguage(void);
void MHSI_CUNIT_TestCase_ImmediateLanguageChange(void);
/* }}} */

/* {{{ Test suit4 testcase declartion */
MHSI_API_STATUS TEST_SUITE_API_UpdateNewDBOnceAquisitionDone( void );
MHSI_API_STATUS TEST_SUITE_API_UpdateNewDBFiles( void );

CU_ErrorCode MHSI_CUNIT_UpdateDBFiles(uint32_t suite_num);
void MHSI_CUNIT_TestCase_AddNewVersionDBSection(void);
void MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone(void);
MHSI_API_STATUS TEST_SUITE_API_UpdateNewScheduleOnceAquisitionDone( void );
MHSI_API_STATUS TEST_SUITE_API_UpdateNewSchedule( void );
/* }}}*/

CU_ErrorCode MHSI_CUNIT_UpdateNewScheuleFiles(uint32_t suite_num);
void MHSI_CUNIT_TestCase_UpdateNewScheule(void);
void MHSI_CUNIT_TestCase_UpdateNewScheuleOnceAquisitionDone(void);

/* {{{ Test suite Interface API's */
MHSI_API_STATUS TEST_SUITE_API_UpdateScheduleInfo( MHSI_API_SCHEDULE_INFO* schedule_info,
											MHSI_API_SCHEDULE_INFO_NOTIFICATION NotificationType );
MHSI_API_STATUS TEST_SUITE_API_ServiceLineup( void );
MHSI_API_STATUS TEST_SUITE_API_ExtractEventInfo( void );
MHSI_API_STATUS TEST_SUITE_API_SwitchLanguageToEnglish( void );
MHSI_API_STATUS TEST_SUITE_API_SwitchLanguage( unsigned char *LangCode );
MHSI_API_STATUS TEST_SUITE_API_StateChangedToStop( void );
/* }}} */

int main(int argc, char *argv[]);

#endif /*__INC_MHSI_TEST_INTERNAL__*/
