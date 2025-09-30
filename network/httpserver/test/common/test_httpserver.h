#ifndef TEST_HTTPSERVER_H
#define TEST_HTTPSERVER_H

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
LINT_ERRORS_ONLY
#include <stdio.h>
LINT_RESTORE

#include <Basic.h>
#include <Automated.h>
#include <TestRun.h>

#include <diag_log.h>
#include <memman_api.h>
#include <systemutil_thread.h>
LINT_ERRORS_ONLY
#include <system_common.h>
LINT_RESTORE


extern DIAG_LOG_uiSegmentId_t          g_httpserver_diag_tests;
extern MEMMAN_API_MemoryPoolHandle *g_HTTPSERVER_TEST_mem_pool;
extern MEMMAN_API_MemoryPoolHandle *g_HTTPSERVER_mem_pool;
extern char * gbuffer;
extern char * gbuffer2;

#define TEST_PASSED 0
#define TEST_FAILED -1


#define HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); do{DIAG_LOG_FN_ENTRY(g_httpserver_diag_tests);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_PARAMS(msg)     do{DIAG_LOG_PARAMS(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_RETURN(msg)     do{DIAG_LOG_RETURN(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(g_httpserver_diag_tests, value);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_WARN(msg)       do{DIAG_LOG_WARN(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_ERROR(msg)      do{DIAG_LOG_ERROR(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_FATAL(msg)      do{DIAG_LOG_FATAL(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_INFO(msg)       do{DIAG_LOG_INFO(g_httpserver_diag_tests, msg);}while(0)
#define HTTPSERVER_TEST_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(g_httpserver_diag_tests, msg);}while(0)

extern DIAG_LOG_uiSegmentId_t          g_httpserver_diag_tests;

/* Overload my_printf with a DIAG_LOG function */
#if defined (DEBUG) || defined (RELEASE_DBG)
#  include <diag_common.h>
#  include <test_httpserver.h>
#  ifdef NO_VARIADIC_MACROS
#    define my_printf                   printf
#  else
#    define my_printf(format, ...)      HTTPSERVER_TEST_DIAG_LOG_INFO((format, ##__VA_ARGS__))
#  endif
#else
#  define my_printf                     printf
#endif

/** @brief add some test status codes */
#define HTTPSERVER_TEST_STATUS_OK        0U
#define HTTPSERVER_TEST_STATUS_ERROR     1U

#define GBUFFERSIZE  2048U
#define GBUFFERSIZE2 1024U


/* Macro */
#define  ASSERT_TRUE_FATAL(value)\
    {\
        bool condition = 0;\
        DIAG_LOG_INFO(g_httpserver_diag_tests,("assert(%s);", #value));\
        condition = (value);\
        if (!condition)\
        {\
                DIAG_LOG_ERROR(g_httpserver_diag_tests,("Fatal assertion failed: '%s'", #value));\
        }\
        (void) CU_assertImplementation(condition, __LINE__, ("ASSERT_TRUE_FATAL(" #value ")"), __FILE__,"", true);\
    }


#define  ASSERT_TRUE(value)\
    {\
        bool condition = 0;\
        DIAG_LOG_INFO(g_httpserver_diag_tests,("assert(%s);", #value));\
        condition = (value);\
        if (!condition)\
        {\
                DIAG_LOG_ERROR(g_httpserver_diag_tests,("Assertion failed: '%s'", #value));\
        }\
       (void) CU_assertImplementation(condition, __LINE__, ("ASSERT_TRUE(" #value ")"), __FILE__,"", false);\
    }

/* Alloc and free functions -----------------------------------------------*/
void * HTTPSERVER_TEST_UTIL_malloc( uint32_t size );
SYSTEM_STATUS HTTPSERVER_TEST_UTIL_free( void * ptr );
int HTTPSERVER_TEST_UTIL_PrintMsg(char *msg);
int HTTPSERVER_TEST_UTIL_PrintErrFunc(char *msg);
/*-------------------------------------------------------------------------*/

#endif /* TEST_HTTPSERVER_H*/
