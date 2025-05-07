/**********************************************************************************
*
*
*  File Name            : ip_test_suite_server.c
*  Authors              : Hemant Kumar and Deepika Kini
*  Description          : Contains the various functional testcases for the server  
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
	{ "TCP_socket", cu_socket},
	{ "TCP_setsockopt", cu_setsockopt},
	{ "TCP_getsockopt", cu_getsockopt},
    { "TCP_bind", cu_bind },
    { "TCP_listen", cu_listen },
    { "TCP_accept", cu_accept },
	{ "TCP_receive", cu_receive },
	{ "TCP_send", cu_send},
	{ "TCP_freeaddrinfo", cu_freeaddrinfo},
	{ "TCP_close", cu_close},
	CU_TEST_INFO_NULL,
};

static CU_TestInfo CU_UdpTest[] = {
	{ "UDP_getaddrinfo", cu_getaddrinfo },
	{ "UDP_socket", cu_socket},
	{ "UDP_setsockopt", cu_setsockopt},
    { "UDP_bind", cu_bind },
	{ "UDP_receivefrom", cu_receivefrom },
	{ "UDP_sendto", cu_sendto},
	{ "UDP_freeaddrinfo", cu_freeaddrinfo},
	{ "UDP_close", cu_close},
	CU_TEST_INFO_NULL,
};

CU_ErrorCode CUNIT_IP_Suite_TCPV6SR()/*server is in v6 mode and using tcp*/
{
    CU_ErrorCode error;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCPV6SR";


    CU_SuiteInfo suite1[] = {
        { "Suite_TCPV6SR",server_v6_tcp_init, server_cleanup, CU_TcpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_TCPV4SR()/*server is in v4 mode and using tcp*/
{
    CU_ErrorCode error;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="TCPV4SR";


    CU_SuiteInfo suite2[] = {
        { "Suite_TCPV4SR",server_v4_tcp_init, server_cleanup, CU_TcpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite2);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_UDPV6SR()/*server is in v6 mode and using udp*/
{
    CU_ErrorCode error;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="UDPV6SR";


    CU_SuiteInfo suite3[] = {
        { "Suite_UDPV6SR",server_v6_udp_init, server_cleanup, CU_UdpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite3);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_IP_Suite_UDPV4SR()/*server is in v4 mode and using udp*/ 
{
    CU_ErrorCode error;
    char cunit_suite_no[SUITE_NUMBER];
    char suite_name[SUITE_NAME]="UDPV4SR";


    CU_SuiteInfo suite4[] = {
        { "Suite_UDPV4SR",server_v4_udp_init, server_cleanup, CU_UdpTest },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite4);
    CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name);
    IP_Set_Result_Format(cunit_suite_no);
    return error;

}


