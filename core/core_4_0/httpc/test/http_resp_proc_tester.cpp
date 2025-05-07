#include "CppUTest/TestHarness.h"
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "httpresponseprocessor_int.h"


TEST_GROUP(HTTPSTATUSCODETOHTTRESULT)
{	
	HTTP_DATA buffer;
	HTTP_SESSION session;	
	HTT_RESULT result;
	
	void init(void)
	{
	memset(&session, 0 , sizeof(HTTP_SESSION));
	};
	
	HTT_RESULT invokeStatusCodeToHttResult(ULONG status_code)
	{
	 return ConvertHttpStatusCodeToHttResult(&session, status_code);
	};

}; 


TEST(HTTPSTATUSCODETOHTTRESULT,status_code_should_reset_bytecount)
{	
	init();
	result = invokeStatusCodeToHttResult(100);
	CHECK(session.header_buff_obj.curr_indx_to_buffer == 0);
}

TEST(HTTPSTATUSCODETOHTTRESULT,status_code_should__return_HTT_SERVER_ERROR)
{	
	init();
	result = invokeStatusCodeToHttResult(100);
	CHECK(result == HTT_SERVER_ERROR);
}

TEST_GROUP(PREPAREPAYLOADFORSENDINGRESULT)
{	
	HTTP_DATA buffer;
	HTTP_SESSION session;	
	HTT_RESULT result;
	OFS_PL_HTTP_RESULT payload;
	
	void initSession(HTTP_SESSION *session)
	{
	memset(session, 0 , sizeof(HTTP_SESSION));
	};

	void initpayload(OFS_PL_HTTP_RESULT *payload)
	{
	memset(payload, 0 , sizeof(OFS_PL_HTTP_RESULT));
	};
	
	void invokePreparePayloadForSendingResult(HTTP_SESSION *session,HTT_RESULT result,OFS_PL_HTTP_RESULT *payload_to_send)
	{
	  PreparePayloadForSendingResult(session,result,payload_to_send);
	};

}; 

TEST(PREPAREPAYLOADFORSENDINGRESULT,should_give_payload_hdr_tag_as_NULL)
{	
	
	initSession(&session);
	initpayload(&payload);
	invokePreparePayloadForSendingResult(&session,HTT_REQ_ABORTED_BY_CLIENT,&payload);
	CHECK(payload.hdr_tag == NULL);
}

TEST(PREPAREPAYLOADFORSENDINGRESULT,should_give_payload_hdr_size_as_zero)
{	
	
	initSession(&session);
	initpayload(&payload);
	invokePreparePayloadForSendingResult(&session,HTT_REQ_ABORTED_BY_CLIENT,&payload);
	CHECK(payload.hdr_size ==  0);
}



TEST(PREPAREPAYLOADFORSENDINGRESULT,should_give_payload_objct_tag_as_session_object_tag_20)
{	
	
	initSession(&session);
	session.obj_tag = 20;
	initpayload(&payload);
	invokePreparePayloadForSendingResult(&session,HTT_REQ_ABORTED_BY_CLIENT,&payload);
	CHECK(payload.object_tag ==  20);
}

TEST(PREPAREPAYLOADFORSENDINGRESULT,should_give_payload_result_as_passed_HTT_REQ_ABORTED_BY_CLIENT)
{	
	
	initSession(&session);
	initpayload(&payload);
	invokePreparePayloadForSendingResult(&session,HTT_REQ_ABORTED_BY_CLIENT,&payload);
	CHECK(payload.http_result == HTT_REQ_ABORTED_BY_CLIENT);
}

TEST(PREPAREPAYLOADFORSENDINGRESULT,should_give_payload_security_scheme_as_false)
{	
	
	initSession(&session);
	initpayload(&payload);
	invokePreparePayloadForSendingResult(&session,HTT_REQ_ABORTED_BY_CLIENT,&payload);
	CHECK(payload.security_scheme ==  FALSE);
}

TEST_GROUP(GETCONTENTSIZEFROMRESPONSEHEADER)
{
	HTTP_RESPONSE_HEADER resp_header;
	void init_resp_header()
	{
		memset(&resp_header,0,sizeof(HTTP_RESPONSE_HEADER));
		resp_header.content.size = 1024;
	};
	ULONG invoke_GetContentSizeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
	{
		return GetContentSizeFromResponseHeader(session_parsed_response);
	};
};

TEST(GETCONTENTSIZEFROMRESPONSEHEADER, should_return_size_as_1024)
{
	init_resp_header();
	CHECK(invoke_GetContentSizeFromResponseHeader(&resp_header) == 1024);
}


TEST_GROUP(GETLASTMODIFIEDFROMRESPONSEHEADER)
{
	HTTP_RESPONSE_HEADER resp_header;
	void init_resp_header()
	{
		memset(&resp_header,0,sizeof(HTTP_RESPONSE_HEADER));
		resp_header.content.time_stamp = 60;
	};
	ULONG invoke_GetLastModifiedFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
	{
		return GetLastModifiedFromResponseHeader(session_parsed_response);
	};
};

TEST(GETLASTMODIFIEDFROMRESPONSEHEADER, should_return_time_stamp_as_60)
{
	init_resp_header();
	CHECK(invoke_GetLastModifiedFromResponseHeader(&resp_header) == 60);
}

TEST_GROUP(GETOBJECTTYPEFROMRESPONSEHEADER)
{
	HTTP_RESPONSE_HEADER resp_header;
	void init_resp_header()
	{
		memset(&resp_header,0,sizeof(HTTP_RESPONSE_HEADER));
		resp_header.content_type.tag = "void";
	};
	void * invoke_GetObjectTypeFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
	{
		return GetObjectTypeFromResponseHeader(session_parsed_response);
	};
};

TEST(GETOBJECTTYPEFROMRESPONSEHEADER,should_return_object_type_Asvoid)
{
	init_resp_header();
	CHECK(strcmp((char *)invoke_GetObjectTypeFromResponseHeader(&resp_header),"void") == 0);
}

TEST_GROUP(GETNEWURLFROMRESPONSEHEADER)
{
	HTTP_RESPONSE_HEADER resp_header;
	void init_resp_header()
	{
		memset(&resp_header,0,sizeof(HTTP_RESPONSE_HEADER));
		resp_header.new_url.tag = "192.168.0.0";
	};
	void * invoke_GetNewUrlFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response)
	{
		return GetNewUrlFromResponseHeader(session_parsed_response);
	};

	BOOLEAN invoke_IsRedirectedUrlNotNullInThisParsedResponse(HTTP_RESPONSE_HEADER *session_parsed_response)
	{
		return IsRedirectedUrlNotNullInThisParsedResponse(session_parsed_response);
	};
};

TEST(GETNEWURLFROMRESPONSEHEADER,should_return_new_url_as_192_168_0_0)
{
	init_resp_header();
	CHECK(strcmp((char *)invoke_GetNewUrlFromResponseHeader(&resp_header),"192.168.0.0") == 0);
}

TEST(GETNEWURLFROMRESPONSEHEADER,should_return_IsRedirectedURLNullInThisParsedResponse_as_TRUE)
{
	init_resp_header();
	CHECK(invoke_IsRedirectedUrlNotNullInThisParsedResponse(&resp_header) == TRUE);
}


TEST_GROUP(INITPAYLOADTODEFAULT)
{
	OFS_PL_HTTP_RESULT payload_ofs;

	void init_ofs_payload()
	{
		memset(&payload_ofs,0,sizeof(OFS_PL_HTTP_RESULT));
	};

	void invoke_InitPayloadToDefault(OFS_PL_HTTP_RESULT *test_ofs_payload)
	{
		InitPayloadToDefault(test_ofs_payload);
	};
};

TEST(INITPAYLOADTODEFAULT,should_return_payload_hdr_size_as_zero)
{
	init_ofs_payload();
	invoke_InitPayloadToDefault(&payload_ofs);
	CHECK(payload_ofs.hdr_size == 0);
}

TEST(INITPAYLOADTODEFAULT,should_return_payload_hdr_tag_as_NULL)
{
	init_ofs_payload();
	invoke_InitPayloadToDefault(&payload_ofs);
	CHECK(payload_ofs.hdr_tag == NULL);
}

TEST_GROUP(DISCARDCONTINUEHEADERLENGTH)
{
	HTTP_SESSION session;

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
	};
	void invoke_discardContinueHeaderLength(HTTP_SESSION *test_session)
	{
		discardContinueHeaderLength(test_session);
	};
};

TEST(DISCARDCONTINUEHEADERLENGTH,should_set_http_continue_hdr_length_as_zero)
{
	init_socket_session();
	invoke_discardContinueHeaderLength(&session);
	CHECK(session.parsed_response.http_continue_hdr_length == 0);
}

TEST_GROUP(INITPAYLOADHEADERSIZE)
{
	OFS_PL_HTTP_RESULT payload_ofs;
	HTTP_SESSION session;

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.header_buff_obj.curr_indx_to_buffer = 10;
		session.parsed_response.http_continue_hdr_length = 2;
	};
	void init_ofs_payload()
	{
		memset(&payload_ofs,0,sizeof(OFS_PL_HTTP_RESULT));
	};
	void invoke_initpayloadHeaderSize(HTTP_SESSION *test_session, OFS_PL_HTTP_RESULT *test_payload)
	{
		initpayloadHeaderSize(test_session,test_payload);
	};
};

TEST(INITPAYLOADHEADERSIZE, should_check_payload_hdr_size)
{
	init_socket_session();
	init_ofs_payload();
	invoke_initpayloadHeaderSize(&session,&payload_ofs);
	CHECK(payload_ofs.hdr_size == 8);
}

TEST_GROUP(ALLOCATEMEMORYANDCOPYHEADER)
{
	HTTP_SESSION session;
	MEMORY_OBJECT memory;
	
	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.header_buff_obj.curr_indx_to_buffer = 40;
		session.header_buff_obj.hdr_mem_obj.ptr = (char *)malloc(40);
		strcpy((char *)session.header_buff_obj.hdr_mem_obj.ptr,"http://192.168.0.148");
		session.parsed_response.http_continue_hdr_length = 0;
	};
	void init_memory()
	{
		memset(&memory,0,sizeof(MEMORY_OBJECT));
	};
	STATUS invoke_AllocateMemoryAndCopyHeader(HTTP_SESSION *test_session, MEMORY_OBJECT *test_mem)
	{
		return AllocateMemoryAndCopyHeader(test_session,test_mem);
	};
};

TEST(ALLOCATEMEMORYANDCOPYHEADER,should_return_api_status_as_OK)
{
	init_session();
	init_memory();
	CHECK(invoke_AllocateMemoryAndCopyHeader(&session,&memory) == OK);
}

TEST(ALLOCATEMEMORYANDCOPYHEADER,should_copyparsed_headerinto_memory)
{
	init_session();
	init_memory();
	invoke_AllocateMemoryAndCopyHeader(&session,&memory);
	CHECK(strcmp((char *)session.header_buff_obj.hdr_mem_obj.ptr,"http://192.168.0.148") == 0);
}

TEST_GROUP(COPYHEADERTOOFSPAYLOAD)
{
	HTTP_SESSION session;
	OFS_PL_HTTP_RESULT payload_ofs;

	void init_socket_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.header_buff_obj.curr_indx_to_buffer = 40;
		session.header_buff_obj.hdr_mem_obj.ptr = (char *)malloc(40);
		strcpy((char *)session.header_buff_obj.hdr_mem_obj.ptr,"http://192.168.0.148");
		session.parsed_response.http_continue_hdr_length = 0;
	};
	void init_ofs_payload()
	{
		memset(&payload_ofs,0,sizeof(OFS_PL_HTTP_RESULT));
	};
	void invoke_CopyHeaderToOfsPayload(HTTP_SESSION *test_session,OFS_PL_HTTP_RESULT *test_ofs_payld)
	{
		CopyHeaderToOfsPayload(test_session,test_ofs_payld);
	};
};

TEST(COPYHEADERTOOFSPAYLOAD,should_set_acq_params_http_response_hdr_req_asFALSE)
{
	init_socket_session();
	init_ofs_payload();
	invoke_CopyHeaderToOfsPayload(&session,&payload_ofs);
	CHECK(session.acq_params.http_response_hdr_req == FALSE);
}
