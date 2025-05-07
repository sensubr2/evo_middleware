/**********************************************************************************
*
*
*  File Name            : ip_test_internal.h
*  Authors              : Hemant Kumar and Deepika Kini
*  Description          : Contains the implementation of initialization,cleanup 
*                         and basic IP functionality  
**********************************************************************************/

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "CUnit.h"
#include "ip_test_internal.h"
#ifdef STB
#include "coresock.h"
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#endif

#define BACKLOG 5
#define DEST_ADDR_SIZE 50
/* All the fields are structured for proper initialization and cleanup */
typedef struct
{
uint16_t family;
uint16_t socktype;
uint16_t protocol;
uint16_t flag;
int32_t sock_desp;
int32_t new_sock_desp;
char *servername;
char *server_port;
char *send_data;
char *send_msg;
char recv_data[RECV_DATA_SIZE];
char recv_msg[RECV_MSG_SIZE];
struct sockaddr_storage client_addr;
struct addrinfo *p;
struct addrinfo hint_struct;
struct addrinfo *serv_info;
}teststruct;

teststruct testvalue={0};

/******************************************************************************
 *  Function Name : client_v6_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the client in IPV6 mode for TCP      
*****************************************************************************/
int client_v6_tcp_init()
{
	testvalue.servername="amserver.iv6lab.in.nds.com";
	testvalue.flag=NONPASSIVE;
	v6_tcp_init();
	return 0;
}

/******************************************************************************
 *  Function Name : server_v6_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the server in IPV6 mode for TCP     
*****************************************************************************/
int server_v6_tcp_init()
{
	testvalue.servername=NULL;
	testvalue.flag=AI_PASSIVE;
	v6_tcp_init();
	return 0;

}

/******************************************************************************
 *  Function Name : v6_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the parameters at both client and server 
 *           side in IPV6 mode for TCP   
*****************************************************************************/
int v6_tcp_init()
{
	testvalue.family=AF_INET6;
	testvalue.socktype=SOCK_STREAM;
	testvalue.protocol=IPPROTO_TCP;
	testvalue.send_data="send test message TCP";
	testvalue.server_port="7022";
	return 0;
}

/******************************************************************************
 *  Function Name : client_v4_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the parameters at the client side in
 *           IPV4 mode for TCP    
*****************************************************************************/
int	client_v4_tcp_init()
{
	testvalue.servername="amserver.iv6lab.in.nds.com";
	testvalue.flag=NONPASSIVE;
	v4_tcp_init();
	return 0;
}

/******************************************************************************
 *  Function Name : server_v4_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the server in IPV4 mode for TCP     
*****************************************************************************/
int server_v4_tcp_init()
{
	testvalue.servername=NULL;
	testvalue.flag=AI_PASSIVE;
	v4_tcp_init();
	return 0;

}

/******************************************************************************
 *  Function Name : v4_tcp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the parameters at both client and server 
 *           side in IPV4 mode for TCP   
*****************************************************************************/
int v4_tcp_init()
{
	testvalue.family=AF_INET;
	testvalue.socktype=SOCK_STREAM;
	testvalue.protocol=IPPROTO_TCP;
	testvalue.send_data="send test message TCP";
	testvalue.server_port="7022";
	return 0;
}

/******************************************************************************
 *  Function Name : client_v6_udp_init
 *****************************************************************************/
 /*!
 *  \brief : This function initializes the client in IPV6 mode for UDP      
*****************************************************************************/
int client_v6_udp_init(void)
{
	testvalue.servername="amserver.iv6lab.in.nds.com";
	testvalue.flag=NONPASSIVE;
	v6_udp_init();
	return 0;
}

/******************************************************************************
 *  Function Name : server_v6_udp_init
 *****************************************************************************/
 /*!
 *  \brief : This function initializes the server in IPV6 mode for UDP      
*****************************************************************************/
int server_v6_udp_init(void)
{
	testvalue.servername=NULL;
	testvalue.flag=AI_PASSIVE;
	v6_udp_init();
	return 0;

}

/******************************************************************************
 *  Function Name : v6_udp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the parameters at both client and server 
 *           side in IPV6 mode for UDP   
*****************************************************************************/
int v6_udp_init()
{
    testvalue.family=AF_INET6;
	testvalue.socktype=SOCK_DGRAM;
	testvalue.protocol=IPPROTO_UDP;
	testvalue.send_msg="send test message UDP";
	testvalue.server_port="7022";
	return 0;
}

/******************************************************************************
 *  Function Name : client_v4_udp_init
 *****************************************************************************/
 /*!
 *  \brief :  This function initializes the client in IPV4 mode for UDP       
*****************************************************************************/
int client_v4_udp_init(void)
{
	testvalue.servername="amserver.iv6lab.in.nds.com";
	testvalue.flag=NONPASSIVE;
	v4_udp_init();
	return 0;
}

/******************************************************************************
 *  Function Name : server_v4_udp_init
 *****************************************************************************/
 /*!
 *  \brief : This function initializes the server in IPV4 mode for UDP      
*****************************************************************************/
int server_v4_udp_init(void)
{
	testvalue.servername=NULL;
	testvalue.flag=AI_PASSIVE;
	v4_udp_init();
	return 0;
}

/******************************************************************************
 *  Function Name : v4_udp_init
 *****************************************************************************/
 /*!
 *  \brief  :This function initializes the parameters at both client and server 
 *           side in IPV4 mode for UDP   
*****************************************************************************/
int v4_udp_init()
{
	testvalue.family=AF_INET;
	testvalue.socktype=SOCK_DGRAM;
	testvalue.protocol=IPPROTO_UDP;
	testvalue.send_msg="send test message UDP";
	testvalue.server_port="7022";
	return 0;
}

/*Non Functional Init*/
/******************************************************************************
 *  Function Name : client_tcp_badhostname_init
 *****************************************************************************/
 /*! 
 *  \brief
 * For cases where the hostname does not exist and when the DNS server is down for IPV6 case
*****************************************************************************/
int client_tcp_badhostname_init(void)
{
	testvalue.servername="amserver123.iv6lab.in.nds.com";
	v6_tcp_init();
}

/******************************************************************************
 *  Function Name : client_tcp_serverdown_init
 *****************************************************************************/
 /*! 
 *  \brief
 * For cases where the hostname resolves to an IP address which does not exist
*****************************************************************************/
int client_tcp_serverdown_init(void)
{
	testvalue.servername="backupserver.iv6lab.in.nds.com";
	v6_tcp_init();
}

/******************************************************************************
 *  Function Name : general_cleanup
 *****************************************************************************/
 /*!
 *  \brief        Called after execution of suite to initiaize the variables 
*****************************************************************************/

int client_cleanup()
{
	memset(&testvalue,0,sizeof(testvalue));
	sleep(10);
	return 0;
}

int server_cleanup()
{
    memset(&testvalue,0,sizeof(testvalue));
	sleep(5);
	return 0;
}

/******************************************************************************
 *  Function Name :cu_getaddrinfo
 *****************************************************************************/
 /*!
 *  \brief : This function is used for hostname resolution        
*****************************************************************************/

void cu_getaddrinfo(void)
{
	int32_t ret_value;	
	testvalue.hint_struct.ai_family=testvalue.family;
   	testvalue.hint_struct.ai_socktype=testvalue.socktype;
   	testvalue.hint_struct.ai_protocol=testvalue.protocol; 
	testvalue.hint_struct.ai_flags=testvalue.flag;
   	ret_value = getaddrinfo(testvalue.servername,testvalue.server_port,&testvalue.hint_struct,&testvalue.serv_info);
	CU_ASSERT_EQUAL(ret_value,VALID_VALUE);	
}


/******************************************************************************
 *  Function Name : cu_socket_and_connect
 *****************************************************************************/
 /*!
 *  \brief   : This function combines the functionality of creating the socket 
 *             connecting as we need to try all the address(IPV4 and IPV6)  
 *             returned for the hostname for TCP 
*****************************************************************************/

void cu_socket_and_connect(void)
{
	int16_t ret_value = INVALID_VALUE;
  	for (testvalue.p=testvalue.serv_info;testvalue.p!=NULL;testvalue.p=testvalue.p->ai_next)
  	{
		testvalue.sock_desp=socket(testvalue.p->ai_family,testvalue.p->ai_socktype,testvalue.p->ai_protocol);  
     	if (INVALID_VALUE == testvalue.sock_desp)
	 	continue;
		ret_value=connect(testvalue.sock_desp,testvalue.p->ai_addr,testvalue.p->ai_addrlen);
     	if (INVALID_VALUE != ret_value)
	 	break;
	}
	testvalue.new_sock_desp = testvalue.sock_desp;
	CU_ASSERT_NOT_EQUAL(ret_value,INVALID_VALUE); 
}

/******************************************************************************
 *  Function Name : cu_socket
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion creates the socket      
*****************************************************************************/

void cu_socket(void)
{
   for (testvalue.p=testvalue.serv_info;testvalue.p!=NULL;testvalue.p=testvalue.p->ai_next)
 	{
		testvalue.sock_desp=socket(testvalue.p->ai_family,testvalue.p->ai_socktype,testvalue.p->ai_protocol);
		testvalue.new_sock_desp = testvalue.sock_desp;
	  	if (INVALID_VALUE != testvalue.sock_desp)
	  	{
			break;
        }
   	}	
 	CU_ASSERT_NOT_EQUAL(testvalue.sock_desp,INVALID_VALUE); 
}

/******************************************************************************
 *  Function Name : cu_setsockopt
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion sets the various options to the socket created      
*****************************************************************************/
void cu_setsockopt(void)
{
 	int16_t value;
 	int32_t optvalue;
 	value=setsockopt(testvalue.sock_desp,SOL_SOCKET,SO_REUSEADDR,&optvalue,sizeof(optvalue));
 	CU_ASSERT_NOT_EQUAL(value,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_getsockopt
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion gets the various options set to the socket      
*****************************************************************************/
void cu_getsockopt(void)
{
	int16_t value;
	int32_t optvalue;
	int32_t optsize = sizeof(optvalue);
	value=getsockopt(testvalue.sock_desp,SOL_SOCKET,SO_REUSEADDR,&optvalue,&optsize);
	CU_ASSERT_NOT_EQUAL(value,INVALID_VALUE);
}
/******************************************************************************
 *  Function Name : cu_send
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion is used to send the data to connected host 
*****************************************************************************/

void cu_send(void)
{
	int16_t bytes_sent;
	bytes_sent = send(testvalue.new_sock_desp,testvalue.send_data,strlen(testvalue.send_data),0);
 	CU_ASSERT_NOT_EQUAL(bytes_sent,INVALID_VALUE);
 }

/******************************************************************************
 *  Function Name : cu_receive
 *****************************************************************************/
 /*!
 *  \brief : This fucntion is used to receive the data from the connected host
*****************************************************************************/

void cu_receive(void)
{
	int16_t bytes_recv;
 	bytes_recv=recv(testvalue.new_sock_desp,testvalue.recv_data,sizeof(testvalue.recv_data),0);
 	testvalue.recv_data[bytes_recv]='\0';
 	CU_ASSERT_NOT_EQUAL(bytes_recv,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_sentto
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion is used to send the data to the host by using the 
 *            address of the remote host     
*****************************************************************************/

void cu_sendto(void)
{
	int16_t bytes_sent;

	if (NULL != testvalue.p)
	 	bytes_sent= sendto(testvalue.sock_desp,testvalue.send_msg,strlen(testvalue.send_msg),0,(struct sockaddr *)testvalue.p->ai_addr, testvalue.p->ai_addrlen);
 	CU_ASSERT_NOT_EQUAL(bytes_sent,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_receivefrom
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion is used to receive the data from the host and gets 
 *            the address of the remote host      
*****************************************************************************/

void cu_receivefrom(void)
{
	int16_t bytes_recv;
	int32_t len;

	if (NULL != testvalue.p)
	{
		len=testvalue.p->ai_addrlen;
		bytes_recv= recvfrom(testvalue.sock_desp,testvalue.recv_msg,sizeof(testvalue.recv_msg),0,(struct sockaddr *)testvalue.p->ai_addr,&len);
	}	
	testvalue.recv_msg[bytes_recv]='\0';
	CU_ASSERT_NOT_EQUAL(bytes_recv,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_bind
 *****************************************************************************/
 /*!
 *  \brief  : This function assigns the address specified by addr to the created 
 *            socket descriptor    
*****************************************************************************/

void cu_bind(void)
{
	int16_t ret_val;
	ret_val=bind(testvalue.sock_desp,testvalue.p->ai_addr,testvalue.p->ai_addrlen);
	CU_ASSERT_NOT_EQUAL(ret_val,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_accept
 *****************************************************************************/
 /*!
 *  \brief  : This function accepts the connection from the remote hosts      
*****************************************************************************/

void cu_accept(void)
{
	int32_t addr_len;
	addr_len = sizeof(testvalue.client_addr);
	testvalue.new_sock_desp=accept(testvalue.sock_desp,(struct sockaddr*)&testvalue.client_addr,&addr_len);
	CU_ASSERT_NOT_EQUAL(testvalue.new_sock_desp,INVALID_VALUE);
}

/******************************************************************************
 *  Function Name : cu_listen
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion mainly specifies the maximum number of pending 
 *            connections that can be queued at the server side     
*****************************************************************************/

void cu_listen(void)
{
    int16_t backlog = BACKLOG ;
    int16_t ret_value = INVALID_VALUE;
	testvalue.new_sock_desp = 0;
	ret_value=listen(testvalue.sock_desp,backlog);
	CU_ASSERT_NOT_EQUAL(ret_value,INVALID_VALUE);  
}

/******************************************************************************
 *  Function Name : cu_getsockname
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion returns the address to which the socket is bound 
*****************************************************************************/
void cu_getsockname(void)
{
	struct sockaddr_storage address;
	int16_t ret_status;
	int32_t length = sizeof(struct sockaddr_storage);
	const char *conv_ret = NULL;
	char dest_address[DEST_ADDR_SIZE];
	ret_status = getsockname(testvalue.sock_desp,(struct sockaddr*)&address,&length);
	CU_ASSERT_NOT_EQUAL(ret_status,INVALID_VALUE);

	if (AF_INET6 == address.ss_family)
	conv_ret = inet_ntop(address.ss_family,&(((struct sockaddr_in6*)&address)->sin6_addr),dest_address,DEST_ADDR_SIZE);
	else
	conv_ret = inet_ntop(address.ss_family,&(((struct sockaddr_in*)&address)->sin_addr),dest_address,DEST_ADDR_SIZE);
	CU_ASSERT_NOT_EQUAL(conv_ret,NULL);
}

/******************************************************************************
 *  Function Name : cu_freeaddrinfo
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion indicates the kernel to free the memory allocated
 *            during getaddrinfo 
*****************************************************************************/
void cu_freeaddrinfo(void)
{
	freeaddrinfo(testvalue.serv_info);
}

/******************************************************************************
 *  Function Name : cu_close
 *****************************************************************************/
 /*!
 *  \brief  : This fucntion closes the socket
*****************************************************************************/
void cu_close(void)
{
	if (0 != testvalue.sock_desp)
		close(testvalue.sock_desp);
	if (0 != testvalue.new_sock_desp)
		close(testvalue.new_sock_desp);
}
