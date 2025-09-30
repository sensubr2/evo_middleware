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
#include <test_common_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Common_initialise(void);

static int HTTPSERVER_Test_Common_terminate(void);

int HTTPSERVER_Common_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_Common_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Common_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> COMMON SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_Common_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Common_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< COMMON SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_Common_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_Common;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Common_RegisterSuite"));

    /* Add Common API Test Suite for API testing */
    l_suite_API_Common = CU_add_suite( "HTTPSERVER API Common Test Suite",
                                       HTTPSERVER_Test_Common_initialise,
                                       HTTPSERVER_Test_Common_terminate);
    if (!l_suite_API_Common)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Common test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.0 HTTPSERVER API Test Common Basic Coverage()",HTTPSERVER_API_Test_Common_Basic_Coverage))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.0 HTTPSERVER API Test Common Basic Coverage()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.1 HTTPSERVER API Test Common Nominal Scenario()",HTTPSERVER_API_Test_Common_Nominal_Scenario))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.1 HTTPSERVER API Test Common Nominal Scenario()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.2 HTTPSERVER API Test Common Digest Authentication()",HTTPSERVER_API_Test_Common_Digest_Authentication))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.2 HTTPSERVER API Test Common Digest Authentication()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.3 HTTPSERVER API Test Common Usual Use Cases()",HTTPSERVER_API_Test_Common_Usual_Use_Cases))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.3 HTTPSERVER API Test Common_Usual Use Cases()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.4 HTTPSERVER API Test Common Get Close Socket Scenario()",HTTPSERVER_API_Test_Common_GetCloseSocket_Scenario))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.4 HTTPSERVER API Test Common Get Close Socket Scenario()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.5 HTTPSERVER API Test Common POST Scenario()",HTTPSERVER_API_Test_Common_POST_Scenario))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.5 HTTPSERVER API Test Common POST Scenario()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.6 HTTPSERVER API Test Common Register Unregister()",HTTPSERVER_API_Test_Common_Register_Unregister))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.6 HTTPSERVER API Test Common Register Unregister()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.7 HTTPSERVER API Test Get DOC_ROOT()",HTTPSERVER_API_Test_GetDocRoot))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.7 HTTPSERVER API Test Get DOC_ROOT()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.8 HTTPSERVER API Test Get DOC_ROOT Lib not initialized()",HTTPSERVER_API_Test_GetDocRoot_LibNotInitialized))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.8 HTTPSERVER API Test Get DOC_ROOT Lib not initialized()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Common,"2.9 HTTPSERVER API Test Get DOC_ROOT Invalid Param()",HTTPSERVER_API_Test_GetDocRoot_InvalidParam))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"2.9 HTTPSERVER API Test Get DOC_ROOT Invalid Param()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}


