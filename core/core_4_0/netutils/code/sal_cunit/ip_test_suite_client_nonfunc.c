/**************************************************************************************
*
*
*  File Name            : ip_test_suite_client_nonfunc.c
*  Authors              : Hemant Kumar and Deepika Kini
*  Description          : Contains the various non functional testcases for the client
**************************************************************************************/
#include <stdio.h>
#include <string.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "ip_test_internal.h"
#include "semaphore.h"

static CU_TestInfo CU_hostname[] = {
	{ "TCP_getaddrinfo", cu_getaddrinfo },
	{ "TCP_socket_and_connect", cu_socket_and_connect},
	{ "TCP_send", cu_send },
	{ "TCP_receive", cu_receive},
	{ "TCP_close", cu_close},
};

CU_ErrorCode CUNIT_IP_Suite_TCP_BadHostName()
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCP_BadHostName";


    CU_SuiteInfo suite1[] = {
        { "Suite_TCP_BadHostName",client_tcp_badhostname_init, client_cleanup, CU_hostname },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_TCP_serverdown()
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCP_serverdown";


    CU_SuiteInfo suite1[] = {
        { "Suite_TCP_serverdown",client_tcp_serverdown_init, client_cleanup, CU_hostname },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}