#include "CppUTest/TestHarness.h"
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_session_internal.h"
#include "httpresponseprocessor_int.h"
#include "http_socket.h"
#include "httpsm.h"
#include "socket_mock.h"
#include "ip_stack_type.h"

extern "C" SOCKET_STATUS InitWinSocket(SOCKET_OBJECT *socket_obj);
extern "C" IP_STACK_TYPE g_ip_stack_type;
extern "C" void setSocketClosedByPeer(BOOLEAN value);

extern "C" STRATEGY_RET_STATUS Prepare_for_connect_socket_test_strategy(HTTP_SESSION *current_socket_session, void *strategy_args)
{
    SOCKET_OBJECT *current_session_socket_object = &current_socket_session->http_socket_object.socket_obj;
	InitFakeSocket(current_session_socket_object);
	current_socket_session->state = IDLE;
	current_socket_session->parsed_response.max_requests  = 2;
    return BREAK_WITH_SUCCESS;
}

TEST_GROUP(INITIALIZEHTTPSOCKET)
{
	HTTP_SOCKET_OBJECT test_sock_obj;
	SOCKET_STATUS status;

	void init_socket_object()
	{
		memset(&test_sock_obj,0,sizeof(HTTP_SOCKET_OBJECT));
		test_sock_obj.socket_obj.socket_type  = LinuxIPV4;
	};

	SOCKET_STATUS invoke_InitializeHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return InitializeHttpSocket(sock_obj);
	};
};

TEST(INITIALIZEHTTPSOCKET,should_return_SOCKET_STATUS)
{
	init_socket_object();
	status = invoke_InitializeHttpSocket(&test_sock_obj);
	CHECK(status ==OK);
}


TEST(INITIALIZEHTTPSOCKET,should_return_socket_number_as_invalid)
{	
	init_socket_object();
	status = invoke_InitializeHttpSocket(&test_sock_obj);
	
}

TEST(INITIALIZEHTTPSOCKET,should_return_sec_sock_ref_as_NULL)
{
	init_socket_object();
	status = invoke_InitializeHttpSocket(&test_sock_obj);
	CHECK(test_sock_obj.socket_obj.sec_sock_ref == NULL);
}

TEST(INITIALIZEHTTPSOCKET,should_return_last_error_as_0)
{
	init_socket_object();
	status = invoke_InitializeHttpSocket(&test_sock_obj);
	CHECK(test_sock_obj.socket_obj.last_error == 0);
}

TEST_GROUP(CREATEHTTPSOCKET)
{
	HTTP_SOCKET_OBJECT test_sock_obj;
	SOCKET_STATUS status;

	void init_socket_object()
	{
		memset(&test_sock_obj,0,sizeof(HTTP_SOCKET_OBJECT));
		test_sock_obj.socket_obj.socket_type  = LinuxIPV4;
	};

	SOCKET_STATUS invoke_CreateHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return CreateHttpSocket(sock_obj);
	};
};

TEST(CREATEHTTPSOCKET,Should_return_api_status_as_OK)
{
	init_socket_object();
	status = invoke_CreateHttpSocket(&test_sock_obj);
	CHECK(status == OK);
}

TEST(CREATEHTTPSOCKET,Should_return_close_sock_pending_TRUE)
{
	init_socket_object();
	status = invoke_CreateHttpSocket(&test_sock_obj);
	CHECK(test_sock_obj.close_sock_pending == TRUE);
}

TEST_GROUP(CONNECTHTTPSOCKET)
{
	HTTP_SESSION session;
	HTTP_SOCKET_OBJECT test_sock_obj;
	SOCKET_STATUS status;

	void init_socket_object()
	{
		memset(&test_sock_obj,0,sizeof(HTTP_SOCKET_OBJECT));
		test_sock_obj.socket_obj.socket_type  = LinuxIPV4;
	};

	SOCKET_STATUS invoke_CreateHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return CreateHttpSocket(sock_obj);
	};

	SOCKET_STATUS invoke_ConnectHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return ConnectHttpSocket(sock_obj);
	};	
	
};

TEST(CONNECTHTTPSOCKET,should_return_api_status_as_OK)
{
	init_socket_object();
	status = invoke_CreateHttpSocket(&test_sock_obj);
	status = invoke_ConnectHttpSocket(&test_sock_obj);
	CHECK(status == OK);
}

TEST(CONNECTHTTPSOCKET,should_return_close_sock_pending_as_FALSE)
{
	init_socket_object();
	status = invoke_CreateHttpSocket(&test_sock_obj);
	status = invoke_ConnectHttpSocket(&test_sock_obj);
	CHECK(test_sock_obj.close_sock_pending == FALSE);
}

TEST(CONNECTHTTPSOCKET,should_return_sock_connect_in_progress_as_TRUE)
{
	init_socket_object();
	status = invoke_CreateHttpSocket(&test_sock_obj);
	status = invoke_ConnectHttpSocket(&test_sock_obj);
	CHECK(test_sock_obj.sock_connect_in_progress == TRUE);
}

TEST_GROUP(CONNECTADDRESSESFROMCURRENTINDX)
{
	HTTP_SESSION session;
	
	SOCKET_STATUS status;

	void init_socket_object()
	{
		memset(&session.http_socket_object,0,sizeof(HTTP_SOCKET_OBJECT));
		session.http_socket_object.socket_obj.socket_type  = LinuxIPV4;
		session.http_socket_object.current_address_index = 1;
        session.http_socket_object.max_number_of_addresses = 3;
	};

	SOCKET_STATUS invoke_CreateHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return CreateHttpSocket(sock_obj);
	};

	SOCKET_STATUS invoke_ConnectHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return ConnectHttpSocket(sock_obj);
	};

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		
	};
	
	STATUS invoke_ConnectAddressesFromCurrentIndx(HTTP_SESSION *test_session)
	{
		return ConnectAddressesFromCurrentIndx(test_session);
	};

	

};

TEST(CONNECTADDRESSESFROMCURRENTINDX,should_return_api_status_as_OK)
{
	init_socket_session();
	init_socket_object();
	status = invoke_ConnectAddressesFromCurrentIndx(&session);
	CHECK(status == OK);
}


TEST_GROUP(CLOSESOCKANDTRYREMAININGADDRESSES)
{
	HTTP_SESSION session;
	
	SOCKET_STATUS status;

	void init_socket_object()
	{
		memset(&session.http_socket_object,0,sizeof(HTTP_SOCKET_OBJECT));
		session.http_socket_object.socket_obj.socket_type  = LinuxIPV4;
		session.http_socket_object.current_address_index = 1;
        session.http_socket_object.max_number_of_addresses = 3;
		InitWinSocket(&session.http_socket_object.socket_obj);
	};

	SOCKET_STATUS invoke_CreateHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return CreateHttpSocket(sock_obj);
	};

	SOCKET_STATUS invoke_ConnectHttpSocket(HTTP_SOCKET_OBJECT *sock_obj)
	{
		return ConnectHttpSocket(sock_obj);
	};

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		
	};
	
	STATUS invoke_ConnectAddressesFromCurrentIndx(HTTP_SESSION *test_session)
	{
		return ConnectAddressesFromCurrentIndx(test_session);
	};

	STATUS invoke_CloseSockAndTryRemainingAddresses(HTTP_SESSION *test_session)
	{
		return CloseSockAndTryRemainingAddresses(test_session);
	};

};

TEST(CLOSESOCKANDTRYREMAININGADDRESSES,should_return_api_status_as_OK)
{
	init_socket_session();
	init_socket_object();
	status = invoke_CloseSockAndTryRemainingAddresses(&session);
	CHECK(status == OK);
}

TEST_GROUP(INITIALIZEANDCONNECTSOCKETSESSION)
{
	HTTP_SESSION session;
	ADDR_OBJECT test_addr;
	STATUS status;
	void init_socket_object()
	{
		memset(&session.http_socket_object,0,sizeof(HTTP_SOCKET_OBJECT));
		session.http_socket_object.socket_obj.socket_type  = LinuxIPV4;
		session.http_socket_object.current_address_index = 1;
        session.http_socket_object.max_number_of_addresses = 3;
		InitWinSocket(&session.http_socket_object.socket_obj);
	};

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
	};

	void init_addr_object()
	{
		memset(&test_addr,0,sizeof(ADDR_OBJECT));
	};

	STATUS invoke_InitializeAndConnectSocketSession(ADDR_OBJECT *test_addr_obj, BOOLEAN secure, BOOLEAN streaming, SOCKET_TYPE sock_type, UBYTE count, HTTP_SESSION *test_session)
	{
		return InitializeAndConnectSocketSession(test_addr_obj, secure, streaming, sock_type, count, test_session);
	};
};

TEST(INITIALIZEANDCONNECTSOCKETSESSION,should_return_api_status_as_OK)
{
	init_socket_session();
	init_socket_object();
	init_addr_object();
	status = invoke_InitializeAndConnectSocketSession(&test_addr,FALSE,TRUE,LinuxIPV4,1,&session);
	CHECK(status == OK);
}

TEST_GROUP(GETDISCONNECTEDSOCKETSESSION)
{
	HTTP_SESSION *test_session;

	HTTP_SESSION * invoke_GetDisconnectedSocketSession()
	{
		return GetDisconnectedSocketSession();
	};
};

TEST(GETDISCONNECTEDSOCKETSESSION,should_return_status_as_not_NULL)
{
	test_session = invoke_GetDisconnectedSocketSession();
	CHECK_FALSE(test_session == NULL);
}
//
//TEST_GROUP(FINDSOCKETSESSIONWITHEXISTINGCONNECTIONANDLOADADDRESS)
//{
//	HTTP_SESSION *session;
//	ADDR_OBJECT test_addr;
//	void *strategy_args;
//
//	void init_addr_object()
//	{
//		memset(&test_addr,0,sizeof(ADDR_OBJECT));
//	};
//
//	HTTP_SESSION* invoke_FindSocketSessionWithExistingConnectionAndLoadAddress(ADDR_OBJECT *test_addr, UBYTE num)
//	{	
//		setSocketClosedByPeer(FALSE);
//		SocketSessionIterator(Prepare_for_connect_socket_test_strategy,strategy_args);
//		return FindSocketSessionWithExistingConnectionAndLoadAddress(test_addr,num);
//	};
//};
//
//TEST(FINDSOCKETSESSIONWITHEXISTINGCONNECTIONANDLOADADDRESS,should_not_return_null)
//{
//	init_addr_object();
//	session = invoke_FindSocketSessionWithExistingConnectionAndLoadAddress(&test_addr,2);
//	CHECK_FALSE(session == NULL);
//}
//


TEST_GROUP(CONNECTSOCKETSESSION)
{
	HTTP_SESSION *session;
	ADDR_OBJECT test_addr;
	STATUS status;

	STRATEGY_RET_STATUS ret;
	void init_socket_object()
	{
		memset(&session->http_socket_object,0,sizeof(HTTP_SOCKET_OBJECT));
		session->http_socket_object.socket_obj.socket_type  = LinuxIPV4;
		session->http_socket_object.current_address_index = 1;
        session->http_socket_object.max_number_of_addresses = 3;
		
	};

	void init_HTTP_SESSION()
	{
		session = (HTTP_SESSION *)(malloc(sizeof(HTTP_SESSION)));
		memset(session,0,sizeof(HTTP_SESSION));
		
	};

	void init_addr_object()
	{
		memset(&test_addr,0,sizeof(ADDR_OBJECT));
		test_addr.address_type = IP_V4;
	};

	STATUS invoke_ConnectSocketSession(HTTP_SESSION **session,ADDR_OBJECT *test_addr_obj,UBYTE add_cnt,
						BOOLEAN secure,BOOLEAN streaming)
	{
		g_ip_stack_type = LinuxIPStack;
		return ConnectSocketSession(session,test_addr_obj,add_cnt,secure,streaming);
	};

};

TEST(CONNECTSOCKETSESSION,should_return_a_NON_NULL_session)
{
	init_HTTP_SESSION();
	init_addr_object();
	init_socket_object();
	
	status = invoke_ConnectSocketSession(&session,&test_addr,2,FALSE,FALSE);
	CHECK(status == OK);
}
