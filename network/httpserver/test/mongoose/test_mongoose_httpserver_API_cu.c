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

#include "test_httpserver.h"
#include "test_mongoose_httpserver_API.h"

/*-------------Functions declaration-------------------------*/

static int HTTPSERVER_Test_Mongoose_initialise(void);

static int HTTPSERVER_Test_Mongoose_terminate(void);

int HTTPSERVER_Mongoose_RegisterSuite(void);

/*-------------Implementation--------------------------------------*/

static int HTTPSERVER_Test_Mongoose_initialise(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Mongoose_initialise"));
    my_printf(("\n\n"));
    my_printf((">>>>>>>>>>> MONGOOSE SUITE >>>>>>>>>>>>>\n"));
    my_printf(("\n\n"));

    return 0;
}

static int HTTPSERVER_Test_Mongoose_terminate(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Mongoose_terminate"));
    my_printf(("\n\n"));
    my_printf(("<<<<<<<<<<< MONGOOSE SUITE <<<<<<<<<<<<<<\n"));
    my_printf(("\n\n"));

    return 0;
}

int HTTPSERVER_Mongoose_RegisterSuite(void)
{
    CU_pSuite       l_suite_API_mongoose;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Mongoose_RegisterSuite"));

    /******** Mongoose backward compatibility ****************/
    /* Add Mongoose API Test Suite for API testing */
    l_suite_API_mongoose = CU_add_suite( "HTTPSERVER API Mongoose Test Suite",
                                         HTTPSERVER_Test_Mongoose_initialise,
                                         HTTPSERVER_Test_Mongoose_terminate);
    if (!l_suite_API_mongoose)
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_suite(\"HTTPSERVER API Mongoose test suite\") fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_mongoose,"1.0 HTTPSERVER API Mongoose Test Basic Coverage()",HTTPSERVER_API_Mongoose_Test_Basic_Coverage))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"1.0 HTTPSERVER API Mongoose Test Basic Coverage()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_mongoose,"1.1 HTTPSERVER API Mongoose Test mg_start_mg_stop()",HTTPSERVER_API_Mongoose_Test_mg_start_mg_stop))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"1.1 HTTPSERVER API Mongoose Test mg_start_mg_stop()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_mongoose,"1.2 HTTPSERVER API Mongoose Test mg_set_uri_callback()",HTTPSERVER_API_Mongoose_Test_mg_set_uri_callback))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"1.2 HTTPSERVER API Mongoose Test mg_set_uri_callback()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    if (!CU_add_test(l_suite_API_mongoose,"1.3 HTTPSERVER API Mongoose Test mg_getSocket mg_closeSocket()",HTTPSERVER_API_Mongoose_Test_Get_CloseSocket))
    {
        HTTPSERVER_TEST_DIAG_LOG_FATAL(("CU_add_test(\"1.3 HTTPSERVER API Mongoose Test mg_getSocket mg_closeSocket()\")"
                " fails: %s.\n",
                CU_get_error_msg()));
        return (int)CU_get_error();
    }

    return 0;
}

