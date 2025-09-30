/*
	Copyright (c) NDS Limited 2010

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef UPNP_TEST_LOGS_H
#define UPNP_TEST_LOGS_H


#define TEST_PASSED 0
#define TEST_FAILED -1

/**
 * \brief		Diag segment for all messages in this component library.
 */
extern DIAG_LOG_uiSegmentId_t 			g_upnp_diag_tests;

#define UPNP_TESTS_LOG_FN_ENTRY(funct_Name) DIAG_DECLARE_FUNCTION((funct_Name));\
DIAG_LOG_FN_ENTRY(g_upnp_diag_tests)
#define UPNP_TESTS_LOG_INFO(STR)              do {DIAG_LOG_INFO(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_FATAL(STR)             do {DIAG_LOG_FATAL(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_ERROR(STR)             do {DIAG_LOG_ERROR(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_EVENT(STR)             do {DIAG_LOG_EVENT(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_WARN(STR)              do {DIAG_LOG_WARN(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_RETURN(STR)            do {DIAG_LOG_RETURN(g_upnp_diag_tests ,STR);} while (0)
#define UPNP_TESTS_LOG_FN_EXIT(status) 		  do {DIAG_LOG_FN_EXIT(g_upnp_diag_tests,(status));} while (0)

#define  ASSERT_TRUE_FATAL(value)\
    {\
        bool condition = 0;\
        DIAG_LOG_INFO(g_upnp_diag_tests,("assert(%s);", #value));\
        condition = (value);\
        if (!condition)\
        {\
                DIAG_LOG_ERROR(g_upnp_diag_tests,("Fatal assertion failed: '%s'", #value));\
        }\
        (void) CU_assertImplementation(condition, __LINE__, ("ASSERT_TRUE_FATAL(" #value ")"), __FILE__,"", true);\
    }


#define  ASSERT_TRUE(value)\
    {\
        bool condition = 0;\
        DIAG_LOG_INFO(g_upnp_diag_tests,("assert(%s);", #value));\
        condition = (value);\
        if (!condition)\
        {\
                DIAG_LOG_ERROR(g_upnp_diag_tests,("Assertion failed: '%s'", #value));\
        }\
       (void) CU_assertImplementation(condition, __LINE__, ("ASSERT_TRUE(" #value ")"), __FILE__,"", false);\
    }

#endif
