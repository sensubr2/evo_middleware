/******************************************************************************
*
*
*  File Name            : ip_test_internal.h
*  Authors              : Hemant Kumar and Deepika Kini
******************************************************************************/

#include <stdint.h>
#include "CUnit.h"
#include "CUError.h"

#define CUNIT_IP_SUITE_REGISTER(cunit_suite_no,suite_name) snprintf(cunit_suite_no,sizeof(cunit_suite_no),"suite%s",suite_name);

#define IP_CUNIT_TRIGGER_SUITE (0x48000000 + 0x36)

#define CU_AUTOMATED 1

#define INVALID_VALUE -1

#define VALID_VALUE 0

#define NONPASSIVE 0

#define SUITE_NUMBER 25

#define SUITE_NAME 20

#define RECV_DATA_SIZE 32

#define RECV_MSG_SIZE 32

typedef int32_t IP_RET_STATUS ;

int v6_tcp_init(void);
int v4_tcp_init(void);
int v6_udp_init(void);
int v4_udp_init(void);
int client_cleanup(void);
int server_cleanup(void);

int server_v6_tcp_init(void);
int server_v4_tcp_init(void);
int server_v6_udp_init(void);
int server_v4_udp_init(void);

int client_v6_tcp_init(void);
int client_v4_tcp_init(void);
int client_v6_udp_init(void);
int client_v4_udp_init(void);

/*For non functional cases*/
int client_tcp_badhostname_init(void);
int client_tcp_serverdown_init(void);

void cu_getaddrinfo(void);
void cu_socket_and_connect(void);/* For TCP since we have to try all address returned in getaddrinfo*/
void cu_socket(void); /* for UDP */

void cu_setsockopt(void);	
void cu_getsockopt(void);
void cu_getsockname(void);

void cu_bind(void);
void cu_listen(void);
void cu_accept(void);

void cu_send(void);
void cu_receive(void);

void cu_sendto(void);
void cu_receivefrom(void);

void cu_freeaddrinfo(void);
void cu_close(void);

CU_ErrorCode CUNIT_IP_Suite_TCPV6CL(void);
CU_ErrorCode CUNIT_IP_Suite_TCPV4CL(void);
CU_ErrorCode CUNIT_IP_Suite_UDPV6CL(void);
CU_ErrorCode CUNIT_IP_Suite_UDPV4CL(void);
CU_ErrorCode CUNIT_IP_Suite_TCPV6SR(void);
CU_ErrorCode CUNIT_IP_Suite_TCPV4SR(void);
CU_ErrorCode CUNIT_IP_Suite_UDPV6SR(void);
CU_ErrorCode CUNIT_IP_Suite_UDPV4SR(void);


void IP_CUNIT_Init (void);
void IP_CUNIT_Trigger(void);
void IP_CUNIT_Task(void *payload);
void IP_Test_Harness_cunit_application(uint16_t mode, uint16_t suite_from, uint16_t suite_to);
void IP_Run_Tests();
void IP_Set_Result_Format(char * test_suite_no);

IP_RET_STATUS addTestSuite_IP_Client_Harness(uint16_t n_suites, uint16_t suite_from, uint16_t suite_to);
IP_RET_STATUS addTestSuite_IP_Server_Harness(uint16_t n_suites, uint16_t suite_from, uint16_t suite_to);
