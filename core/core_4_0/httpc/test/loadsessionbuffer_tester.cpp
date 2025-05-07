#include "CppUTest/TestHarness.h"

#include "httpresponseprocessor_int.h"
#include "socket_mock.h"

extern "C" {

#include "ofs_communicator_fake.h"
}

#define PAYLOAD_BUFFER_SIZE 30000

extern "C" void CopyRemainingDataAndMoveState(SOCKET_SESSION *p_session,  HTTP_PL_READ_OBJECT *payload);
extern "C" STATUS ReadResponseFromSocket(SOCKET_SESSION *p_session);
typedef std::string SESSION_BUFFER_STRING; /*session buffer string*/
typedef std::string SESSION_3XX_BUFFER_STRING; /*session buffer string*/
typedef std::string SESSION_4XX_BUFFER_STRING; /*session buffer string*/

const SESSION_BUFFER_STRING session_buffer[] = 
{
 "HTTP/1.1 200 OK\r\n",
 "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n",
 "Server: Apache/2.2.11 (Win32)\r\n",
 "Content-Length: 3000\r\n",
 "Keep-Alive: timeout=5, max=100\r\n",
 "Connection: Keep-Alive\r\n",
 "WWW-Authenticate: Digest realm=\"default\", nonce=\"BCF9A70D10D0FA6EB1878BF939B7E180\", opaque=\"1\", algorithm=\"NDS\"\r\n",
 "Content-Type: text/html;charset=UTF-8\r\n\r\n",
};
const SESSION_BUFFER_STRING session_buffer2[] = 
{
"HTTP/1.1 302 Found\r\n",
"Date: Wed, 05 Dec 2012 06:00:36 GMT\r\n",
"Server: Apache/2.2.3 (Red Hat)\r\n",
"Location: http://10.201.248.66/PdlSubHD_mutiaudio.nff?cardid=2BA\r\n",
"Content-Length: 317\r\n",
"Connection: close\r\n",
"Content-Type: text/html; charset=iso-8859-1\r\n"
};
void InitialiseSessionBuffer()
{
    InitFakeSocketMember();
}

 const SESSION_BUFFER_STRING http_header_string1 = "HTTP/1.1 200 OK\r\n";
 const SESSION_BUFFER_STRING http_header_string2 = "Date: Tue, 10 Oct 2012 09:52:46 GMT\r\n";
 const SESSION_BUFFER_STRING http_header_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
 const SESSION_BUFFER_STRING http_header_string4 = "Content-Length: 30000\r\n";
 const SESSION_BUFFER_STRING http_header_string5 = "Keep-Alive: timeout=5, max=100\r\n";
 const SESSION_BUFFER_STRING http_header_string6 = "Connection: Keep-Alive\r\n";
 const SESSION_BUFFER_STRING http_header_string7 = "WWW-Authenticate: Digest realm=\"default\", nonce=\"BCF9A70D10D0FA6EB1878BF939B7E180\", opaque=\"1\", algorithm=\"NDS\"\r\n";
 //const SESSION_BUFFER_STRING http_header_string7 = "0123456789";
 const SESSION_BUFFER_STRING http_header_string8 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";
 const SESSION_BUFFER_STRING http_header_string9 = "123456789\n";
 //const SESSION_BUFFER_STRING http_header_string9 =  "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\r\n";
 const SESSION_BUFFER_STRING http_header_string10 = "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB\r\n";
 const SESSION_BUFFER_STRING http_header_string11 = "ccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc\r\n";
 const SESSION_BUFFER_STRING http_header_string12 = "ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd\r\n";
 

 const SESSION_3XX_BUFFER_STRING http_3xx_header_string1 = "HTTP/1.1 302 Found\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string2 = "Date: Wed, 05 Dec 2012 06:00:36 GMT\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string3 = "Server: Apache/2.2.3 (Red Hat)\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string4 = "Location: http://10.201.248.66/PdlSubHD_mutiaudio.nff?cardid=2BA\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string5 = "Content-Length: 317\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string6 = "Connection: close\r\n";
 const SESSION_3XX_BUFFER_STRING http_3xx_header_string7 = "Content-Type: text/html; charset=iso-8859-1\r\n";


 const SESSION_4XX_BUFFER_STRING http_4xx_header_string1 = "HTTP/1.1 404 content not found \r\n";
 const SESSION_4XX_BUFFER_STRING http_4xx_header_string2 = "Date: Wed, 05 Dec 2012 06:00:36 GMT\r\n";
 const SESSION_4XX_BUFFER_STRING http_4xx_header_string3 = "Server: Apache/2.2.3 (Red Hat)\r\n";
 const SESSION_4XX_BUFFER_STRING http_4xx_header_string4 = "Content-Length: 317\r\n";
 const SESSION_4XX_BUFFER_STRING http_4xx_header_string5 = "Connection: close\r\n";
 const SESSION_4XX_BUFFER_STRING http_4xx_header_string6 = "Content-Type: text/html; charset=iso-8859-1\r\n";
 
SESSION_BUFFER_STRING session_buffer_sting = http_header_string1 + http_header_string2 +  http_header_string3 + http_header_string4 + http_header_string5 + http_header_string6 
	//+ http_header_string7 
	+ http_header_string8;

SESSION_3XX_BUFFER_STRING session_3XX_buffer_sting = http_3xx_header_string1 + http_3xx_header_string2 +  http_3xx_header_string3 + http_3xx_header_string4 + http_3xx_header_string5 + http_3xx_header_string6 + http_3xx_header_string7;

SESSION_4XX_BUFFER_STRING session_4XX_buffer_sting = http_4xx_header_string1 + http_4xx_header_string2 +  http_4xx_header_string3 + http_4xx_header_string4 + http_4xx_header_string5 + http_4xx_header_string6;

TEST_GROUP(LoadSessionBufferShould)
{
	SOCKET_SESSION current_socket_session;
	SOCKET_OBJECT *fake_socket;
	HTTP_PL_READ_OBJECT payload;
	UBYTE http_payload[PAYLOAD_BUFFER_SIZE];
	
	void init(void)
	{
		int index;
		for(index = 0; index <= 3000; index++)
			session_buffer_sting += http_header_string9;
		printf("\nSocket buffer len: %d\n", session_buffer_sting.size());
		memset(&current_socket_session, 0, sizeof current_socket_session);
		memset(http_payload, 0, PAYLOAD_BUFFER_SIZE);
		fake_socket = &(current_socket_session.http_socket_object.socket_obj);
		InitialiseSessionBuffer();
		InitFakeSocket(fake_socket);
		InitResponseHandlerToDefault(&(current_socket_session.response_handler));
		AddRecvSessionBuffer((char*)session_buffer_sting.c_str(), session_buffer_sting.length(), fake_socket->socket_number);
	}

	void InvokeApi(void)
	{		
		ReadResponseFromSocket (&current_socket_session);
	}

	void InvokeAPI_2(void)
	{
		payload.object_tag = (OBJ_TAG) http_payload;
		payload.ptr_object = http_payload;
		payload.object_size = PAYLOAD_BUFFER_SIZE;
		payload.action_status = ACTIVATE_READ; 
 		CopyRemainingDataAndMoveState(&current_socket_session, &payload);
	}
	
};

TEST_GROUP(TestLoadSessionBufferwithRedirectionURL)
{
	SOCKET_SESSION current_socket_session;
	SOCKET_OBJECT *fake_socket;
	
	void init(void)
	{
		memset(&current_socket_session, 0, sizeof current_socket_session);
		fake_socket = &(current_socket_session.http_socket_object.socket_obj);
		InitialiseSessionBuffer();
		InitFakeSocket(fake_socket);
		InitResponseHandlerToDefault(&(current_socket_session.response_handler));
		AddRecvSessionBuffer((char*)session_3XX_buffer_sting.c_str(), session_3XX_buffer_sting.length(), fake_socket->socket_number);
	}

	void InvokeApi(void)
	{		
		ReadResponseFromSocket (&current_socket_session);
	}

};

TEST_GROUP(TestLoadSessionBufferwith4XX)
{
	SOCKET_SESSION current_socket_session;
	SOCKET_OBJECT *fake_socket;
	
	void init(void)
	{
		memset(&current_socket_session, 0, sizeof current_socket_session);
		fake_socket = &(current_socket_session.http_socket_object.socket_obj);
		InitialiseSessionBuffer();
		InitFakeSocket(fake_socket);
		InitResponseHandlerToDefault(&(current_socket_session.response_handler));
		AddRecvSessionBuffer((char*)session_4XX_buffer_sting.c_str(), session_4XX_buffer_sting.length(), fake_socket->socket_number);
	}

	void InvokeApi(void)
	{		
		ReadResponseFromSocket (&current_socket_session);
	}

};

TEST(LoadSessionBufferShould, HaveHeaderSetInFakeSocketInItsBuffer)
{
 	char *header;
 	init();
	InvokeApi();

	//header = strstr(current_socket_session.header_buff_obj.hdr_mem_obj.memory_ptr, http_header_string1.c_str());
	printf ("\n *************ReadResponseFromSocket *************\n");
	printf (" %s \n", current_socket_session.header_buff_obj.hdr_mem_obj.memory_ptr);
	printf ("\n *************ReadResponseFromSocket *************\n");
	CHECK(NULL != current_socket_session.header_buff_obj.hdr_mem_obj.memory_ptr);
}

#if 0
TEST(LoadSessionBufferShould, HaveStausCodeSetInItsBuffer)
{
 	char *header;
 	init();
	InvokeApi();
	CHECK(current_socket_session.parsed_response.status_code == 200);
}

TEST(LoadSessionBufferShould, HaveContentLengthSetInFakeSocketInItsBuffer)
{
 	char *header;
 	init();
	InvokeApi();

	CHECK(current_socket_session.parsed_response.content.size == 255);
}

TEST(LoadSessionBufferShould, HaveStateSetInFakeSocketInItsBuffer)
{
 	char *header;
 	init();
	InvokeApi();

	CHECK(current_socket_session.state == OBJECT_LENGTH_KNOWN);
}


TEST(LoadSessionBufferShould, HaveThePostedEventSet)
{
 	char *header;
 	init();
	InvokeApi();

	CHECK(OFS_EV_HTTP_RESULT == getrecentpostedevent());
}

TEST(LoadSessionBufferShould, HaveThePayloadSizeforPostedEventSet)
{
 	char *header;
 	init();
	InvokeApi();

	printf("Payload: %s", GetRecentPayload());

	CHECK(sizeof(OFS_PL_HTTP_RESULT)  == GetPayloadSize());
}

#else

TEST(LoadSessionBufferShould, HaveThePayloadforPostedEventSet)
{
 	char *header;
 	init();
	InvokeApi();

	printf ("\n\nsize: %d: strlen: %d\n data: \n%s \n",
		current_socket_session.header_buff_obj.hdr_mem_obj.memory_size,
		strlen((const char *)current_socket_session.header_buff_obj.hdr_mem_obj.memory_ptr),
		current_socket_session.header_buff_obj.hdr_mem_obj.memory_ptr);
	printf("\n\nhttp_payload: %s", http_payload);

	InvokeAPI_2();

	printf("\n\n================:-0 ==========\nhttp_payload: \n%s\n length: %d\n=====================\n\n", 
		http_payload, strlen((const char*)http_payload));

	CHECK(IDLE  == current_socket_session.state);
}

#endif

#if 0
TEST_GROUP(TestLoadSessionBufferwithRedirectionURL)
{
	SOCKET_SESSION current_socket_session;
	SOCKET_OBJECT *fake_socket;
	
	void init(void)
	{
		memset(&current_socket_session, 0, sizeof current_socket_session);
		fake_socket = &(current_socket_session.http_socket_object.socket_obj);
		InitialiseSessionBuffer();
		InitFakeSocket(fake_socket);
		InitResponseHandlerToDefault(&(current_socket_session.response_handler));
		AddRecvSessionBuffer((char*)session_3XX_buffer_sting.c_str(), session_3XX_buffer_sting.length(), fake_socket->socket_number);
	}

	void InvokeApi(void)
	{		
		ReadResponseFromSocket (&current_socket_session);
	}

};

TEST_GROUP(TestLoadSessionBufferwith4XX)
{
	SOCKET_SESSION current_socket_session;
	SOCKET_OBJECT *fake_socket;
	HTTP_PL_READ_OBJECT payload;
	
	void init(void)
	{
		memset(&current_socket_session, 0, sizeof current_socket_session);
		fake_socket = &(current_socket_session.http_socket_object.socket_obj);
		InitialiseSessionBuffer();
		InitFakeSocket(fake_socket);
		InitResponseHandlerToDefault(&(current_socket_session.response_handler));
		AddRecvSessionBuffer((char*)session_4XX_buffer_sting.c_str(), session_4XX_buffer_sting.length(), fake_socket->socket_number);
	}

	void InvokeApi(void)
	{		
		ReadResponseFromSocket (&current_socket_session);
	}
};

TEST(TestLoadSessionBufferwithRedirectionURL, TestRedirectionHandling)
{
 	char *header;
 	init();
	InvokeApi();
	CHECK(current_socket_session.parsed_response.status_code == 302);
}

TEST(TestLoadSessionBufferwith4XX, Test4XXResponse)
{
 	char *header;
 	init();
	InvokeApi();
	CHECK(current_socket_session.parsed_response.status_code == 404);
}

#endif
