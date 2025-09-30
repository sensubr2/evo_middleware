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

#include <test_httpserver.h>
#include <test_alias_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Alias_initialise(void);

static int HTTPSERVER_Test_Alias_terminate(void);

int HTTPSERVER_Alias_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_Alias_initialise(void)
{
    return 0;
}

static int HTTPSERVER_Test_Alias_terminate(void)
{
    return 0;
}

int HTTPSERVER_Alias_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_Alias;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("l_suite_API_Alias"));

    /* Add Alias API Test Suite for API testing */
    l_suite_API_Alias = CU_add_suite( "HTTPSERVER API Alias Test Suite",
                                         HTTPSERVER_Test_Alias_initialise,
                                         HTTPSERVER_Test_Alias_terminate);
    if (!l_suite_API_Alias)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Alias test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Alias,"8.1 HTTPSERVER API Test Alias GET()",HTTPSERVER_API_Test_Alias_GET))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"8.1 HTTPSERVER API Test Alias GET()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Alias,"8.2 HTTPSERVER API Test Alias POST()",HTTPSERVER_API_Test_Alias_POST))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"8.2 HTTPSERVER API Test Alias POST()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Alias,"8.3 HTTPSERVER API Test Alias And Callback()",HTTPSERVER_API_Test_Alias_And_Callback))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"8.3 HTTPSERVER API Test Alias And Callback()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Alias,"8.4 HTTPSERVER API Test Alias And Callback With Pattern()",HTTPSERVER_API_Test_Alias_And_Callback_With_Pattern))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"8.4 HTTPSERVER API Test Alias Callback With Pattern()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Alias,"8.5 HTTPSERVER API Test Alias HEAD()",HTTPSERVER_API_Test_Alias_HEAD))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"8.5 HTTPSERVER API Test Alias HEAD()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}


