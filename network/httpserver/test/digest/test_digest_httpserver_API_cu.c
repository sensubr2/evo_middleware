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
#include <test_digest_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Digest_initialise(void);

static int HTTPSERVER_Test_Digest_terminate(void);

int HTTPSERVER_Digest_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_Digest_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Digest_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> DIGEST SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_Digest_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Digest_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< DIGEST SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_Digest_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_Digest;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("l_suite_API_Digest"));

    /* Add Digest API Test Suite for API testing */
    l_suite_API_Digest = CU_add_suite( "HTTPSERVER API Digest Test Suite",
                                       HTTPSERVER_Test_Digest_initialise,
                                       HTTPSERVER_Test_Digest_terminate);
    if (!l_suite_API_Digest)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Digest test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Digest,"3.1 HTTPSERVER API Test Digest Authentication Sync()",HTTPSERVER_API_Test_Digest_Authentication_Sync))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"3.1 HTTPSERVER API Test Digest Authentication Sync()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Digest,"3.2 HTTPSERVER API Test Digest Authentication Async()",HTTPSERVER_API_Test_Digest_Authentication_Async))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"3.2 HTTPSERVER API Test Digest Authentication Async()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Digest,"3.3 HTTPSERVER API Test Digest Authentication Connection Close()",HTTPSERVER_API_Test_Digest_Authentication_Connection_Close))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"3.3 HTTPSERVER API Test Digest Authentication Connection Close()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_Digest,"3.4 HTTPSERVER API Test Digest Authentication Request With Authorization Header()",HTTPSERVER_API_Test_Digest_Authentication_Request_With_Authorization_Header))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"3.4 HTTPSERVER API Test Digest Authentication Request With Authorization Header()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

   if (!CU_add_test(l_suite_API_Digest,"3.5 HTTPSERVER API Test Digest Authentication And Alias()",HTTPSERVER_API_Test_Digest_Authentication_And_Alias))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"3.5 HTTPSERVER API Test Digest Authentication And Alias()\")"
            " fails: %s.\n",
            CU_get_error_msg()));
      return (int)CU_get_error();
   }

   return 0;
}


