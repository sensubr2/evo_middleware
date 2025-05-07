#include "CppUTest/TestHarness.h"
extern "C"
{
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_resp_internal.h"
#include "http_sgw.h"

}


//#include "httpsm.h"
typedef std::string STRING;  /*Response String*/

STRING http_string1 = "HTTP/1.1 200 OK\r\n";
STRING http_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http_string4 = "Content-Length: 255\r\n";
STRING http_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http_string6 = "Connection: Keep-Alive\r\n";
STRING http_string7 = "WWW-Authenticate: Digest realm=\"default\", nonce=\"BCF9A70D10D0FA6EB1878BF939B7E180\", opaque=\"1\", algorithm=\"NDS\"\r\n";
STRING http_string8 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";            

static	STRING http_header = http_string1 + http_string2 +http_string3 + http_string4 + http_string5 + http_string6 + http_string7 +http_string8;



TEST_GROUP(HTTP_RESPONSE_TESTER)
{
	HEADER_BUFFER_OBJECT buffer;
	HTTP_RESPONSE_HEADER response_header;		
	STATUS api_status;	
	READSTATUS retval;
	RESPONSE_BUFFER_OBJECT header_buffer;
	HEADER_BUFFER_OBJECT hdr_object;

	void init(void)
	{
		buffer.hdr_mem_obj.ptr  = (UBYTE *) http_header.c_str();
		buffer.hdr_mem_obj.size = (ULONG) http_header.length();
		buffer.curr_indx_to_buffer = 0;
		memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	};


	void inithdrbuffer(void)
	{
		hdr_object.hdr_mem_obj.tag = NULL;
		hdr_object.hdr_mem_obj.ptr = NULL;
		hdr_object.curr_indx_to_buffer = 0;
		
		
	};
	void invokeparsingapi(void)
	{
		api_status = PARSE_Http_Response(&buffer, &response_header);
	};


};

TEST(HTTP_RESPONSE_TESTER,check_status_code)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.status_code == 200);

}

TEST(HTTP_RESPONSE_TESTER,check_version_major)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.version.major == 1);

}
TEST(HTTP_RESPONSE_TESTER,check_version_minor)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.version.minor == 1);

}
TEST(HTTP_RESPONSE_TESTER,check_content_length)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.content.size == 255);

}
#if 0
TEST(HTTP_RESPONSE_TESTER,check_year)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.objdate.Year == 2012);

}
TEST(HTTP_RESPONSE_TESTER,check_day)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.objdate.Day == 9);
	

}
TEST(HTTP_RESPONSE_TESTER,check_Hor)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.objdate.Hor == 9);
	

}
TEST(HTTP_RESPONSE_TESTER,check_Min)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.objdate.Min == 52);
	

}
TEST(HTTP_RESPONSE_TESTER,check_sec)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.objdate.Sec == 46);
}	
#endif

TEST(HTTP_RESPONSE_TESTER,check_maxreq)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.max_requests == 100);
}
TEST(HTTP_RESPONSE_TESTER,check_keepalive)
{	
	
	init();
	invokeparsingapi();
	CHECK(response_header.keep_alive.alive_status == 1);
}


TEST_GROUP(HTTP_AUTH_TESTER)
{	
	HEADER_BUFFER_OBJECT buffer;
	HTTP_RESPONSE_HEADER response_header;		
	STATUS api_status;
	READSTATUS retval;
	
	void init(void)
	{
		buffer.hdr_mem_obj.ptr  = (UBYTE *) http_header.c_str();
		buffer.hdr_mem_obj.size = (ULONG) http_header.length();
		buffer.curr_indx_to_buffer = 0;
		memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	};
	
	void invokeparsingapi(void)
	{
		api_status = PARSE_Http_Response(&buffer, &response_header);
	};

};


TEST(HTTP_AUTH_TESTER,check_for_realm)
{	
	
	init();
	invokeparsingapi();
	CHECK(strcmp((const char*)response_header.auth_details.attr.realm,"default") == 0);
}
TEST(HTTP_AUTH_TESTER,check_for_username)
{	
	
	init();
	invokeparsingapi();
	CHECK(strcmp((const char*)response_header.auth_details.attr.username,"") == 0);
}
TEST(HTTP_AUTH_TESTER,check_for_nonce)
{	
	
	init();
	invokeparsingapi();
	CHECK(strcmp((const char*)response_header.auth_details.attr.nonce,"BCF9A70D10D0FA6EB1878BF939B7E180") == 0);
}
TEST(HTTP_AUTH_TESTER,check_for_opaque)
{	
	
	init();
	invokeparsingapi();
	CHECK(strcmp((const char*)response_header.auth_details.attr.opaque,"1") == 0);
}
TEST(HTTP_AUTH_TESTER,check_for_algorithm)
{	
	
	init();
	invokeparsingapi();
	CHECK(strcmp((const char*)response_header.auth_details.attr.algorithm,"NDS") == 0);
}