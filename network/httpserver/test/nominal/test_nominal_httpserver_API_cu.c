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
#include <test_nominal_httpserver_API.h>

/*----------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Nominal_initialise(void);

static int HTTPSERVER_Test_Nominal_terminate(void);

int HTTPSERVER_Nominal_RegisterSuite(void);

/*----------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_Nominal_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Nominal_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> NOMINAL SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_Nominal_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Nominal_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< NOMINAL SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_Nominal_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_nominal;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Nominal_RegisterSuite"));

    /* Add Nominal API Test Suite for API testing */
    l_suite_API_nominal = CU_add_suite( "HTTPSERVER API Nominal Test Suite",
                                        HTTPSERVER_Test_Nominal_initialise,
                                        HTTPSERVER_Test_Nominal_terminate);
    if (!l_suite_API_nominal)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Nominal test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_nominal,"9.0 HTTPSERVER API Test Nominal Core Scenario()",HTTPSERVER_API_Test_Nominal_Core_Scenario))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"9.0 HTTPSERVER API Test Nominal Core Scenario()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_nominal,"9.1 HTTPSERVER API Test Nominal DIGEST Scenario()",HTTPSERVER_API_Test_Nominal_Digest_Scenario))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"9.1 HTTPSERVER API Test Nominal Digest Scenario()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}
