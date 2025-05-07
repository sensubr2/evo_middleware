#include "CppUTest/TestHarness.h"

#include "http_resp_internal.h"

typedef std::string STRING;

STRING http_string1 = "HTTP/1.1 200 OK\r\n";
STRING http_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http_string4 = "Content-Length: 255\r\n";
STRING http_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http_string6 = "Connection: Keep-Alive\r\n";
STRING http_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http1_string1 = "HTTP/1.1 200 OK\r\n";
STRING http1_string2 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http1_string3 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http1_string4 = "Content-Length: 13660\r\n";
STRING http1_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http1_string6 = "Connection: Keep-Alive\r\n";
STRING http1_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http2_string1 = "HTTP/1.1 200 OK\r\n";
STRING http2_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http2_string3 = "Content-Length: 255\r\n";
STRING http2_string4 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http2_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http2_string6 = "Connection: Keep-Alive\r\n";
STRING http2_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http3_string1 = "HTTP/1.1 200 OK\r\n";
STRING http3_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http3_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http3_string4 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http3_string5 = "Content-Length: 255\r\n";
STRING http3_string6 = "Connection: Keep-Alive\r\n";
STRING http3_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http4_string1 = "HTTP/1.1 200 OK\r\n";
STRING http4_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http4_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http4_string4 = "Content-Length: 255\r\n";
STRING http4_string5 = "Connection: Keep-Alive\r\n";
STRING http4_string6 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http4_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http5_string1 = "HTTP/1.1 200 OK\r\n";
STRING http5_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http5_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http5_string4 = "Content-Length: 255\r\n";
STRING http5_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http5_string6 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";
STRING http5_string7 = "Connection: Keep-Alive\r\n";

STRING http6_string1 = "HTTP/1.1 200 OK\r\n";
STRING http6_string2 = "Content-Length: 255\r\n";
STRING http6_string3 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http6_string4 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http6_string5 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http6_string6 = "Connection: Keep-Alive\r\n";
STRING http6_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http7_string1 = "HTTP/1.1 200 OK\r\n";
STRING http7_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http7_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http7_string4 = "Content-Length: 255\r\n";
STRING http7_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http7_string6 = "Connection: Keep-Alive\r\n";
STRING http7_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http8_string1 = "HTTP/1.1 200 OK\r\n";
STRING http8_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http8_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http8_string4 = "Connection: Keep-Alive\r\n";
STRING http8_string5 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";
STRING http8_string6 = "Content-Length: 255\r\n";
STRING http8_string7 = "Keep-Alive: timeout=5, max=100\r\n";

STRING http9_string1 = "HTTP/1.1 200 OK\r\n";
STRING http9_string2 = "Content-Length: 255\r\n";
STRING http9_string3 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http9_string4 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http9_string5 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http9_string6 = "Connection: Keep-Alive\r\n";
STRING http9_string7 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";

STRING http10_string1 = "HTTP/1.1 200 OK\r\n";
STRING http10_string2 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http10_string3 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http10_string4 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";
STRING http10_string5 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http10_string6 = "Content-Length: 255\r\n";
STRING http10_string7 = "Keep-Alive: timeout=5, max=100\r\n";

STRING http11_string1 = "HTTP/1.1 200 OK\r\n";
STRING http11_string2 = "Keep-Alive: timeout=5, max=100\r\n";
STRING http11_string3 = "Connection: Keep-Alive\r\n";
STRING http11_string4 = "Content-Type: text/html;charset=UTF-8\r\n\r\n";
STRING http11_string5 = "Date: Tue, 09 Oct 2012 09:52:46 GMT\r\n";
STRING http11_string6 = "Server: Apache/2.2.11 (Win32)\r\n";
STRING http11_string7 = "Content-Length: 255\r\n";

STRING http12_string1 = "HTTP/1.1 200 OK\r\n";
STRING http12_string2 = "Server: Apache\r\n";
STRING http12_string3 = "Cache-Control: max-age=300\r\n";
STRING http12_string4 = "Content-Type: application/xml;charset=UTF-8\r\n";
STRING http12_string5 = "Accept-Ranges: bytes\r\n";
STRING http12_string6 = "Date: Wed, 10 Oct 2012 12:08:08 GMT\r\n";
STRING http12_string7 = "Age: 1\r\n";
STRING http12_string8 = "Via: 1.1 varnish, 1.1 localhost.localdomain\r\n";
STRING http12_string9 = "X-Cache-Hits: 0\r\n";
STRING http12_string10 ="Content-Length: 1234\r\n";
                            
                 





	

static	STRING http_header  = http_string1 + http_string2 +http_string3 + http_string4 + http_string5 + http_string6 + http_string7;
static	STRING http1_header = http1_string1 + http1_string2 +http1_string3 + http1_string4 + http1_string5 + http1_string6 + http1_string7;
static	STRING http2_header = http2_string1 + http2_string2 +http2_string3 + http2_string4 + http2_string5 + http2_string6 + http2_string7;
static	STRING http3_header = http3_string1 + http3_string2 +http3_string3 + http3_string4 + http3_string5 + http3_string6 + http3_string7;
static	STRING http4_header = http4_string1 + http4_string2 +http4_string3 + http4_string4 + http4_string5 + http4_string6 + http4_string7;
static	STRING http5_header  = http5_string1 + http5_string2 +http5_string3 + http5_string4 + http5_string5 + http5_string6 + http5_string7;
static	STRING http6_header  = http6_string1 + http6_string2 +http6_string3 + http6_string4 + http6_string5 + http6_string6 + http6_string7;
static	STRING http7_header  = http7_string1 + http7_string2 +http7_string3 + http7_string4 + http7_string5 + http7_string6 + http7_string7;
static	STRING http8_header  = http8_string1 + http8_string2 +http8_string3 + http8_string4 + http8_string5 + http8_string6 + http8_string7;
static	STRING http9_header  = http9_string1 + http9_string2 +http9_string3 + http9_string4 + http9_string5 + http9_string6 + http9_string7;
static	STRING http10_header  = http10_string1 + http10_string2 +http10_string3 + http10_string4 + http10_string5 + http10_string6 + http10_string7;
static	STRING http11_header  = http11_string1 + http11_string2 +http11_string3 + http11_string4 + http11_string5 + http11_string6 + http11_string7;
static	STRING http12_header  = http12_string1 + http12_string2 +http12_string3 + http12_string4 + http12_string5 + http12_string6 + http12_string7 + http12_string8 + http12_string9 +http12_string10;

TEST_GROUP(HTTP_RESPONSE_TESTER)
{
};

TEST(HTTP_RESPONSE_TESTER,api_invocation)
{
	HTTP_DATA buffer;
	buffer.Header = (UBYTE *) http_header.c_str();
	buffer.Length = (ULONG) http_header.length();
	buffer.byte_count = 0;
	HTTP_RESPONSE_HEADER response_header;
	
	

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(&buffer, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);
	CHECK(response_header.status_code == 200);
    CHECK(response_header.connection_status == 1);
	CHECK(response_header.version_major == 1);
	CHECK(response_header.version_minor == 1);
}



TEST(HTTP_RESPONSE_TESTER,api_invocation_string1)
{
	UBYTE *header = (UBYTE *) http1_header.c_str();
	ULONG length = (ULONG) http1_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 13660);
	CHECK(response_header.status_code == 200);
}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string2)
{
	UBYTE *header = (UBYTE *) http2_header.c_str();
	ULONG length = (ULONG) http2_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation__string3)
{
	UBYTE *header = (UBYTE *) http3_header.c_str();
	ULONG length = (ULONG) http3_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string4)
{
	UBYTE *header = (UBYTE *) http4_header.c_str();
	ULONG length = (ULONG) http4_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string5)
{
	UBYTE *header = (UBYTE *) http5_header.c_str();
	ULONG length = (ULONG) http5_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string6)
{
	UBYTE *header = (UBYTE *) http6_header.c_str();
	ULONG length = (ULONG) http6_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string7)
{
	UBYTE *header = (UBYTE *) http7_header.c_str();
	ULONG length = (ULONG) http7_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string8)
{
	UBYTE *header = (UBYTE *) http8_header.c_str();
	ULONG length = (ULONG) http8_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);

}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string9)
{
	UBYTE *header = (UBYTE *) http9_header.c_str();
	ULONG length = (ULONG) http9_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);
}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string_string10)
{
	UBYTE *header = (UBYTE *) http10_header.c_str();
	ULONG length = (ULONG) http10_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);
}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string11)
{
	UBYTE *header = (UBYTE *) http11_header.c_str();
	ULONG length = (ULONG) http11_header.length();
	HTTP_RESPONSE_HEADER response_header;

	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 255);
}

TEST(HTTP_RESPONSE_TESTER,api_invocation_string12)
{
	UBYTE *header = (UBYTE *) http12_header.c_str();
	ULONG length = (ULONG) http12_header.length();
	HTTP_RESPONSE_HEADER response_header;
	CACHE_CONTROL_VALUE cache_control;


	memset(&response_header, 0 , sizeof(HTTP_RESPONSE_HEADER));
	STATUS api_status;
	api_status = PARSE_Http_Response(header, length, &response_header);

	CHECK(api_status == OK);

	CHECK(response_header.content_length.content_length == 1234);
    CHECK(response_header.cache_control_info.http_resp_cache_maxage == 300);
	length++;
}