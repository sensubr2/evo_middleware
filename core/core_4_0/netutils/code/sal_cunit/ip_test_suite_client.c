/*********************************************************************************
*
*
*  File Name            : ip_test_suite_client.c
*  Authors              : Hemant Kumar and Deepika Kini
*  Description          : Contains the various functional testcases for the client
**********************************************************************************/

#include <stdio.h>
#include <string.h>
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "ip_test_internal.h"
#include "semaphore.h"


static CU_TestInfo CU_TcpTest[] = {
	{ "TCP_getaddrinfo", cu_getaddrinfo },
	{ "TCP_socket_and_connect", cu_socket_and_connect},
	{ "TCP_getsockname",cu_getsockname}, 
	{ "TCP_send", cu_send },
	{ "TCP_receive", cu_receive},
	{ "TCP_freeaddrinfo", cu_freeaddrinfo},
	{ "TCP_close", cu_close},
	CU_TEST_INFO_NULL,
};

static CU_TestInfo CU_UdpTest[] = {
	{ "UDP_getaddrinfo", cu_getaddrinfo },
	{ "UDP_socket", cu_socket},
	{ "UDP_sendto", cu_sendto },
	{ "UDP_receivefrom", cu_receivefrom },
	{ "UDP_freeaddrinfo", cu_freeaddrinfo},
	{ "UDP_close", cu_close},
	CU_TEST_INFO_NULL,
};

CU_ErrorCode CUNIT_IP_Suite_TCPV6CL()/*client is in v6 mode and using tcp*/
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCPV6CL";


    CU_SuiteInfo suite1[] = {
        { "Suite_TCPV6CL",client_v6_tcp_init, client_cleanup, CU_TcpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_TCPV4CL()/*client is in v4 mode and using tcp*/
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCPV4CL";


    CU_SuiteInfo suite2[] = {
        { "Suite_TCPV4CL",client_v4_tcp_init, client_cleanup, CU_TcpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite2);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_UDPV6CL()/*client is in v6 mode and using udp*/
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="UDPV6CL";


    CU_SuiteInfo suite3[] = {
        { "Suite_UDPV6CL",client_v6_udp_init, client_cleanup, CU_UdpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite3);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_UDPV4CL()/*client is in v4 mode and using udp*/ 
{
    CU_ErrorCode error=0;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="UDPV4CL";


    CU_SuiteInfo suite4[] = {
        { "Suite_UDPV4CL",client_v4_udp_init, client_cleanup, CU_UdpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite4);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

