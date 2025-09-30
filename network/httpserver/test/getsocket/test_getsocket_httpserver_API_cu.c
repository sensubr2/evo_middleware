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
#include <test_getsocket_httpserver_API.h>

/*--------------------functions declaration-------------------------*/
static int HTTPSERVER_Test_GetSocket_initialise(void);

static int HTTPSERVER_Test_GetSocket_terminate(void);

int HTTPSERVER_GetSocket_RegisterSuite(void);
/*--------------------functions implementation-------------------------*/
static int HTTPSERVER_Test_GetSocket_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_GetSocket_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> GETSOCKET SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_GetSocket_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_GetSocket_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< GETSOCKET SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_GetSocket_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_GetSocket;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("l_suite_API_GetSocket"));

    /* Add GetSocket API Test Suite for API testing */
    l_suite_API_GetSocket = CU_add_suite( "HTTPSERVER API Get Socket Test Suite",
                                          HTTPSERVER_Test_GetSocket_initialise,
                                          HTTPSERVER_Test_GetSocket_terminate);
    if (!l_suite_API_GetSocket)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Get Socket test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_GetSocket,"6.1 HTTPSERVER API Test Get Socket GET()",HTTPSERVER_API_Test_GetSocket_GET))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"6.1 HTTPSERVER API Test Get Socket GET()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }


    if (!CU_add_test(l_suite_API_GetSocket,"6.2 HTTPSERVER API Test Get Socket GET Connection Close()",HTTPSERVER_API_Test_GetSocket_GET_ConnectionClose))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"6.2 HTTPSERVER API Test Get Socket GET Connection Close()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}


