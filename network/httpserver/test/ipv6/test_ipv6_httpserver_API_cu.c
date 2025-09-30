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
#include <test_ipv6_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_IPV6_initialise(void);

static int HTTPSERVER_Test_IPV6_terminate(void);

int HTTPSERVER_IPV6_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_IPV6_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_IPV6_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> IPV6 SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_IPV6_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_IPV6_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< IPV6 SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_IPV6_RegisterSuite(void)
{
   CU_pSuite       l_suite_API_IPV6;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("l_suite_API_IPV6"));

   /* Add IPV6 API Test Suite for API testing */
   l_suite_API_IPV6 = CU_add_suite( "HTTPSERVER API IPV6 Test Suite",
                                    HTTPSERVER_Test_IPV6_initialise,
                                    HTTPSERVER_Test_IPV6_terminate);
   if (!l_suite_API_IPV6)
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API IPV6 test suite\") fails: %s.\n",
            CU_get_error_msg()));
      return (int)CU_get_error();
   }

   if (!CU_add_test(l_suite_API_IPV6,"10.1 HTTPSERVER API Test IPV6 GET()",HTTPSERVER_API_Test_IPV6_GET))
   {
      HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"10.1 HTTPSERVER API Test IPV6 GET()\")"
            " fails: %s.\n",
            CU_get_error_msg()));
      return (int)CU_get_error();
   }

   return 0;
}


