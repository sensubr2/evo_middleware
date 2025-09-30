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
#include <test_security_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Security_initialise(void);

static int HTTPSERVER_Test_Security_terminate(void);

int HTTPSERVER_Security_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_Security_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Security_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> SECURITY SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_Security_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Security_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< SECURITY SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_Security_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_Security;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("l_suite_API_Security"));

    /* Add Download API Test Suite for API testing */
    l_suite_API_Security = CU_add_suite( "HTTPSERVER API Security Test Suite",
                                         HTTPSERVER_Test_Security_initialise,
                                         HTTPSERVER_Test_Security_terminate);
    if (!l_suite_API_Security)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Security test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.1 HTTPSERVER API Test Security Big Url()",HTTPSERVER_API_Test_Security_Big_Url))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.1 HTTPSERVER API Test Security Big Url()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.2 HTTPSERVER API Test Security Tricky Url()",HTTPSERVER_API_Test_Security_Tricky_Url))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.2 HTTPSERVER API Test Security Tricky Url()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.3 HTTPSERVER API Test Security Very Long Header()",HTTPSERVER_API_Test_Security_Very_Long_Header))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.3 HTTPSERVER API Test Security Very Long Header()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.4 HTTPSERVER API Test Security All Official Headers()",HTTPSERVER_API_Test_Security_All_Official_Headers))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.4 HTTPSERVER API Test Security All Official Headers()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.5 HTTPSERVER API Test Security Very Large Post Payload()",HTTPSERVER_API_Test_Security_Very_Large_Post_Payload))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.5 HTTPSERVER API Test Security Very Large Post Payload()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.6 HTTPSERVER API Test Security Slow Post Payload()",HTTPSERVER_API_Test_Security_Slow_Post_Payload))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.6 HTTPSERVER API Test Security Slow Post Payload()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Security,"7.7 HTTPSERVER API Test Security Other Method Request()",HTTPSERVER_API_Test_Security_Other_Method_Request))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"7.7 HTTPSERVER API Test Security Other Method Request()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}


